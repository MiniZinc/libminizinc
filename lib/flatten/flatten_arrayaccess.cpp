/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <minizinc/ast.hh>
#include <minizinc/eval_par.hh>
#include <minizinc/flat_exp.hh>
#include <minizinc/flatten_internal.hh>
#include <minizinc/memory.hh>

#include <cassert>
#include <vector>

namespace MiniZinc {

EE flatten_arrayaccess(EnvI& env, const Ctx& ctx, Expression* e, VarDecl* r, VarDecl* b) {
  CallStackItem _csi(env, e);
  EE ret;
  auto* aa = Expression::cast<ArrayAccess>(e);
  Ref<Expression> aa_ka = aa;

  Ctx nctx = ctx;
  nctx.b = +nctx.b;
  nctx.neg = false;
  // An access uses one element, whose own uses give its context. With a variable index, the
  // element constraint uses the whole array.
  EE eev = Expression::isa<Id>(aa->v()) && Expression::type(aa->v()).isvar()
               ? flatten_id(env, nctx, aa->v(), nullptr, nctx.partialityVar(env), false, true)
               : flat_exp(env, nctx, aa->v(), nullptr, nctx.partialityVar(env));
  std::vector<EE> ees;

start_flatten_arrayaccess:
  for (unsigned int i = 0; i < aa->idx().size(); i++) {
    Expression* tmp = follow_id_to_decl(aa->idx()[i]);
    if (auto* vd = Expression::dynamicCast<VarDecl>(tmp)) {
      tmp = vd->id();
    }
    if (Expression::type(tmp).isPar()) {
      ArrayLit* al;
      if (Expression::isa<ArrayLit>(eev.r)) {
        al = Expression::cast<ArrayLit>(eev.r);
      } else {
        Id* id = Expression::cast<Id>(eev.r);
        if (id->decl() == nullptr) {
          throw InternalError("undefined identifier");
        }
        if (id->decl()->e() == nullptr) {
          throw InternalError("array without initialiser not supported");
        }
        Expression* id_e = follow_id(id);
        if (Expression::isa<ArrayLit>(id_e)) {
          al = Expression::cast<ArrayLit>(id_e);
        } else {
          throw InternalError("builtin function returning array not supported");
        }
      }

      bool allAbsent = true;
      bool anyAbsent = false;
      std::vector<Ref<Expression>> elems;
      std::vector<IntVal> idx(aa->idx().size());
      std::vector<std::pair<int, int>> dims;
      std::vector<Expression*> newaccess;
      std::vector<unsigned int> nonpar;
      std::vector<size_t> stack;
      for (unsigned int j = 0; j < aa->idx().size(); j++) {
        Expression* tmp = follow_id_to_decl(aa->idx()[j]);
        if (auto* vd = Expression::dynamicCast<VarDecl>(tmp)) {
          tmp = vd->id();
        }
        if (Expression::type(tmp).isPar()) {
          auto v = eval_par(env, tmp);
          if (v == env.constants.absent) {
            anyAbsent = true;
            idx[j] = al->min(j);
          } else {
            allAbsent = false;
            idx[j] = IntLit::v(Expression::cast<IntLit>(v));
          }
        } else {
          allAbsent = false;
          idx[j] = al->min(j);
          stack.push_back(nonpar.size());
          nonpar.push_back(j);
          dims.emplace_back(al->min(j), al->max(j));
          newaccess.push_back(aa->idx()[j]);
        }
      }
      if (stack.empty()) {
        ArrayAccessSucess success;
        Ref<Expression> ka;
        if (allAbsent) {
          ka = env.constants.absent;
        } else {
          ka = eval_arrayaccess(env, al, idx, success);
          if (anyAbsent) {
            ka = env.constants.absent;
          }
          if (!success() && env.inMaybePartial == 0) {
            ResultUndefinedError warning(env, Expression::loc(al), success.errorMessage(env, al));
          }
        }
        ees.emplace_back(nullptr, env.constants.boollit(success()));
        ees.emplace_back(nullptr, eev.b);
        if (aa->type().isbool() && !aa->type().isOpt()) {
          ret.b = bind(env, Ctx(), b, env.constants.literalTrue);
          ees.emplace_back(nullptr, ka);
          ret.r = conj(env, r, ctx, ees);
        } else {
          ret.b = conj(env, b, ctx, ees);
          ret.r = bind(env, ctx, r, ka);
        }
        return ret;
      }
      while (!stack.empty()) {
        auto cur = stack.back();
        if (cur == nonpar.size() - 1) {
          stack.pop_back();
          for (int i = al->min(nonpar[cur]); i <= al->max(nonpar[cur]); i++) {
            idx[nonpar[cur]] = i;
            ArrayAccessSucess success;
            Ref<Expression> al_idx = eval_arrayaccess(env, al, idx, success);
            if (!success()) {
              if (env.inMaybePartial == 0) {
                ResultUndefinedError warning(env, Expression::loc(al),
                                             success.errorMessage(env, al));
              }
              ees.emplace_back(nullptr, env.constants.literalFalse);
              ees.emplace_back(nullptr, eev.b);
              if (aa->type().isbool() && !aa->type().isOpt()) {
                ret.b = bind(env, Ctx(), b, env.constants.literalTrue);
                ret.r = conj(env, r, ctx, ees);
              } else {
                ret.b = conj(env, b, ctx, ees);
                ret.r = bind(env, ctx, r, al_idx);
              }
              return ret;
            }
            elems.emplace_back(al_idx);
          }
        } else {
          if (idx[nonpar[cur]].toInt() == al->max(nonpar[cur])) {
            idx[nonpar[cur]] = al->min(nonpar[cur]);
            stack.pop_back();
          } else {
            idx[nonpar[cur]]++;
            for (size_t j = cur + 1; j < nonpar.size(); j++) {
              stack.push_back(j);
            }
          }
        }
      }
      {
        Ref<Expression> newal = make<ArrayLit>(Expression::loc(al), elems, dims);
        Expression::type(
            newal, Type::arrType(env, Type::partop(static_cast<int>(dims.size())), al->type()));
        eev.r = newal.get();
        auto n_aa = make<ArrayAccess>(Expression::loc(aa), newal, newaccess);
        n_aa->type(aa->type());
        aa = n_aa;
        aa_ka = aa;
      }
    }
  }

  if (aa->idx().size() == 1 && Expression::isa<ArrayAccess>(aa->idx()[0])) {
    auto* aa_inner = Expression::cast<ArrayAccess>(aa->idx()[0]);
    ArrayLit* al;
    if (Expression::isa<ArrayLit>(eev.r)) {
      al = Expression::cast<ArrayLit>(eev.r);
    } else {
      Id* id = Expression::cast<Id>(eev.r);
      if (id->decl() == nullptr) {
        throw InternalError("undefined identifier");
      }
      if (id->decl()->e() == nullptr) {
        throw InternalError("array without initialiser not supported");
      }
      al = Expression::cast<ArrayLit>(follow_id(id));
    }
    if (Expression::type(aa_inner->v()).isPar()) {
      Ref<Expression> ka_al_inner = flat_cv_exp(env, ctx, aa_inner->v());
      auto* al_inner = Expression::cast<ArrayLit>(ka_al_inner);
      std::vector<Expression*> composed_e(al_inner->size());
      for (unsigned int i = 0; i < al_inner->size(); i++) {
        IntVal inner_idx = eval_int(env, (*al_inner)[i]);
        if (inner_idx < al->min(0) || inner_idx > al->max(0)) {
          goto flatten_arrayaccess;
        }
        composed_e[i] = (*al)[static_cast<int>(inner_idx.toInt()) - al->min(0)];
      }
      std::vector<std::pair<int, int>> dims(al_inner->dims());
      for (unsigned int i = 0; i < al_inner->dims(); i++) {
        dims[i] = std::make_pair(al_inner->min(i), al_inner->max(i));
      }
      {
        Ref<Expression> newal = make<ArrayLit>(Expression::loc(al), composed_e, dims);
        Type t = al->type();
        // The composed array has the dimensions of the inner index array. If the type carries
        // (index and element) enum information, it has to be rebuilt for the new dimensions.
        unsigned int arrayEnumId = t.typeId();
        t.typeId(0);
        t.dim(static_cast<int>(dims.size()));
        if (arrayEnumId != 0) {
          std::vector<unsigned int> enumIds(dims.size() + 1, 0);
          enumIds.back() = env.getArrayEnum(arrayEnumId).back();
          t.typeId(env.registerArrayEnum(enumIds));
        }
        Expression::type(newal, t);
        eev.r = newal.get();
        auto n_aa = make<ArrayAccess>(Expression::loc(aa), newal, aa_inner->idx());
        n_aa->type(aa->type());
        aa = n_aa;
        aa_ka = aa;
        goto start_flatten_arrayaccess;
      }
    }
  }
flatten_arrayaccess:
  Ctx dimctx = ctx;
  dimctx.i = C_MIX;
  dimctx.neg = false;
  for (unsigned int i = 0; i < aa->idx().size(); i++) {
    Expression* tmp = follow_id_to_decl(aa->idx()[i]);
    if (auto* vd = Expression::dynamicCast<VarDecl>(tmp)) {
      tmp = vd->id();
    }
    ees.push_back(flat_exp(env, dimctx, tmp, nullptr, dimctx.partialityVar(env)));
  }
  ees.emplace_back(nullptr, eev.b);

  bool parAccess = true;
  for (unsigned int i = 0; i < aa->idx().size(); i++) {
    if (!Expression::type(ees[i].r).isPar()) {
      parAccess = false;
      break;
    }
  }

  if (parAccess) {
    ArrayLit* al;
    if (Expression::isa<ArrayLit>(eev.r)) {
      al = Expression::cast<ArrayLit>(eev.r);
    } else {
      Id* id = Expression::cast<Id>(eev.r);
      if (id->decl() == nullptr) {
        throw InternalError("undefined identifier");
      }
      if (id->decl()->e() == nullptr) {
        throw InternalError("array without initialiser not supported");
      }
      al = Expression::cast<ArrayLit>(follow_id(id));
    }
    Ref<Expression> ka;
    ArrayAccessSucess success;
    bool allAbsent = true;
    bool anyAbsent = false;
    {
      std::vector<IntVal> dims(aa->idx().size());
      for (unsigned int i = aa->idx().size(); (i--) != 0U;) {
        auto v = eval_par(env, ees[i].r);
        if (v == env.constants.absent) {
          anyAbsent = true;
          dims[i] = al->min(i);
        } else {
          allAbsent = false;
          dims[i] = IntLit::v(Expression::cast<IntLit>(v));
        }
      }
      if (allAbsent) {
        ka = env.constants.absent;
      } else {
        ka = eval_arrayaccess(env, al, dims, success);
        if (anyAbsent) {
          ka = env.constants.absent;
        }
      }
    }
    if (!success() && env.inMaybePartial == 0) {
      ResultUndefinedError warning(env, Expression::loc(al), success.errorMessage(env, al));
    }
    ees.emplace_back(nullptr, env.constants.boollit(success()));
    if (aa->type().isbool() && !aa->type().isOpt()) {
      ret.b = bind(env, Ctx(), b, env.constants.literalTrue);
      ees.emplace_back(nullptr, ka);
      ret.r = conj(env, r, ctx, ees);
    } else {
      ret.b = conj(env, b, ctx, ees);
      ret.r = bind(env, ctx, r, ka);
    }
  } else if (aa->type().structBT()) {
    // x[i], where x is an array of tuples, and i is an index variable
    // Strategy: create/flatten a seperate array access for each field, combine to new tuple literal
    assert(Expression::type(eev.r).bt() == aa->type().bt());

    std::vector<Expression*> idx(aa->idx().size());
    for (size_t i = 0; i < aa->idx().size(); ++i) {
      idx[i] = ees[i].r;
    }

    StructType* res_st = env.getStructType(aa->type());

    if (res_st->size() == 0) {
      // The empty tuple has no fields whose access would restrict the index, so the access is
      // defined if the index is in the index set
      ArrayLit* al = Expression::isa<ArrayLit>(eev.r)
                         ? Expression::cast<ArrayLit>(eev.r)
                         : Expression::cast<ArrayLit>(follow_id(eev.r));
      std::vector<Ref<Expression>> inIndexSet;
      for (unsigned int i = 0; i < aa->idx().size(); ++i) {
        if (Expression::type(idx[i]).isPar()) {
          continue;
        }
        auto range = make<SetLit>(Location().introduce(), IntSetVal::a(al->min(i), al->max(i)));
        auto in = make<BinOp>(Location().introduce(), idx[i], BOT_IN, range);
        in->type(Type::varbool());
        inIndexSet.emplace_back(in);
      }
      for (auto& in : inIndexSet) {
        if (b == env.constants.varTrue) {
          (void)flat_exp(env, Ctx(), in, env.constants.varTrue, env.constants.varTrue);
        } else {
          Ctx dctx;
          dctx.b = C_MIX;
          EE defined;
          defined.b = flat_exp(env, dctx, in, nullptr, env.constants.varTrue).r;
          ees.push_back(defined);
        }
      }
    }

    // Construct field based array access expressions
    std::vector<Ref<Expression>> field_aa(res_st->size());
    {
      std::vector<Ref<Expression>> field_al = field_slices(env, eev.r);
      assert(res_st->size() == field_al.size());
      for (unsigned int i = 0; i < res_st->size(); ++i) {
        field_aa[i] = make<ArrayAccess>(Expression::loc(aa).introduce(), field_al[i], idx);
        Expression::type(field_aa[i], (*res_st)[i]);
      }
    }
    // Flatten field based array access expressions
    // WARNING: Expressions stored in field_res, rely on being also in ees to be kept alive
    std::vector<Expression*> field_res(res_st->size());
    for (unsigned int i = 0; i < res_st->size(); ++i) {
      // TODO: Does the context need to be changed? Are 'r' and 'b' correct?
      auto il = IntLit::a(i);
      CallStackItem _csi(env, il);
      EE ee = flat_exp(env, ctx, field_aa[i], nullptr, b);
      field_res[i] = ee.r;
      ees.push_back(ee);
    }
    {
      Ref<ArrayLit> tuple_lit = ArrayLit::constructTuple(Location().introduce(), field_res);
      tuple_lit->type(aa->type());
      ret.r = bind(env, ctx, r, tuple_lit);
      ret.b = conj(env, b, ctx, ees);
    }
  } else {
    std::vector<Expression*> args(aa->idx().size() + 1);
    for (unsigned int i = aa->idx().size(); (i--) != 0U;) {
      args[i] = ees[i].r;
    }
    args[aa->idx().size()] = eev.r;
    Ref<Expression> ka;
    {
      Ref<Call> cc = Call::a(Expression::loc(e).introduce(), env.constants.ids.element, args);
      cc->type(aa->type());
      FunctionI* fi = nullptr;
      try {
        fi = env.model->matchFn(env, cc->id(), args, false);
      } catch (TypeError&) {
        // Actual array is bottom, but previously had a type so use that version
        args[aa->idx().size()] = aa->v();
        fi = env.model->matchFn(env, cc->id(), args, false);
        args[aa->idx().size()] = eev.r;
      }
      if (fi == nullptr) {
        throw FlatteningError(env, Expression::loc(cc), "cannot find matching declaration");
      }
      assert(fi);
      assert(env.isSubtype(fi->rtype(env, args, nullptr, false), cc->type(), false));
      cc->decl(fi);
      ka = std::move(cc);
    }
    Ctx elemctx = ctx;
    elemctx.neg = false;
    EE ee = flat_exp(env, elemctx, ka, nullptr, elemctx.partialityVar(env));
    ees.push_back(ee);
    if (aa->type().isbool() && !aa->type().isOpt()) {
      ee.b = ee.r;
      ees.push_back(ee);
      ret.r = conj(env, r, ctx, ees);
      ret.b = bind(env, ctx, b, env.constants.boollit(!ctx.neg));
    } else {
      ret.r = bind(env, ctx, r, ee.r);
      ret.b = conj(env, b, ctx, ees);
    }
  }
  return ret;
}

}  // namespace MiniZinc
