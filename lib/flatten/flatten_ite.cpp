/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <minizinc/ast.hh>
#include <minizinc/flat_exp.hh>
#include <minizinc/flatten_internal.hh>
#include <minizinc/memory.hh>

#include <vector>

namespace MiniZinc {

// Collect the top-level conjuncts of \a start into \a conjuncts (cleared first).
// The caller passes a reusable buffer so that repeated calls (e.g. once per
// if-then-else branch) do not each allocate a fresh vector.
void get_conjuncts(Expression* start, std::vector<Expression*>& conjuncts) {
  conjuncts.clear();
  auto* startBo = Expression::dynamicCast<BinOp>(start);
  if (startBo == nullptr || startBo->op() != BOT_AND) {
    // Common case: not a conjunction, so `start` is the single conjunct.
    // Avoids allocating the traversal stack entirely.
    conjuncts.push_back(start);
    return;
  }
  std::vector<Expression*> conj_stack;
  conj_stack.push_back(start);
  while (!conj_stack.empty()) {
    Expression* e = conj_stack.back();
    conj_stack.pop_back();
    if (auto* bo = Expression::dynamicCast<BinOp>(e)) {
      if (bo->op() == BOT_AND) {
        conj_stack.push_back(bo->rhs());
        conj_stack.push_back(bo->lhs());
      } else {
        conjuncts.push_back(e);
      }
    } else {
      conjuncts.push_back(e);
    }
  }
}

void classify_conjunct(EnvI& env, Expression* e, IdMap<int>& eq_occurrences,
                       IdMap<std::pair<Expression*, Expression*>>& eq_branches,
                       std::vector<Expression*>& other_branches) {
  if (auto* bo = Expression::dynamicCast<BinOp>(e)) {
    if (bo->op() == BOT_EQ && Expression::type(bo->lhs()).dim() == 0 &&
        !Expression::type(bo->lhs()).structBT()) {
      auto* ident = Expression::dynamicCast<Id>(bo->lhs());
      auto* other = bo->rhs();
      if (ident == nullptr || ident == env.constants.absent) {
        ident = Expression::dynamicCast<Id>(bo->rhs());
        other = bo->lhs();
      }
      if (ident != nullptr && ident != env.constants.absent &&
          eq_branches.find(ident) == eq_branches.end()) {
        auto it = eq_occurrences.find(ident);
        if (it == eq_occurrences.end()) {
          eq_occurrences.insert(ident, 1);
        } else {
          eq_occurrences.get(ident)++;
        }
        eq_branches.insert(ident, std::make_pair(other, bo));
        return;
      }
    }
  }
  other_branches.push_back(e);
}

// Create a result variable for every non-struct field (recursively) of the struct type `ty`,
// recording the path of field indices that leads to it and its type. Returns the struct of
// result variables. (A struct without fields, such as `tuple()`, creates no result variables.)
Ref<Expression> ite_struct_split(EnvI& env, Type ty, std::vector<unsigned int>& path,
                                 std::vector<Ref<Expression>>& results,
                                 std::vector<std::vector<unsigned int>>& paths,
                                 std::vector<Type>& fieldTypes) {
  StructType* st = env.getStructType(ty);
  std::vector<Ref<Expression>> tupleResult(st->size());
  for (unsigned int i = 0; i < st->size(); ++i) {
    Type field = (*st)[i];
    path.push_back(i);
    if (field.structBT()) {
      tupleResult[i] = ite_struct_split(env, field, path, results, paths, fieldTypes);
    } else {
      auto ti = make<TypeInst>(Location().introduce(), field, nullptr);
      Ref<VarDecl> fieldRes = new_vardecl(env, Ctx(), ti, nullptr, nullptr, nullptr);
      tupleResult[i] = fieldRes->id();
      results.emplace_back(fieldRes);
      paths.push_back(path);
      fieldTypes.push_back(field);
    }
    path.pop_back();
  }
  Ref<ArrayLit> tuple = ArrayLit::constructTuple(Location().introduce(), raw(tupleResult));
  tuple->type(ty);
  return tuple;
}

// Select the field at `path` from the flattened struct `e`
Ref<Expression> select_struct_field(EnvI& env, Expression* e,
                                    const std::vector<unsigned int>& path) {
  Ref<Expression> cur = e;
  for (auto idx : path) {
    Ref<ArrayLit> al = eval_array_lit(env, cur);
    cur = (*al)[idx];
  }
  return cur;
}

EE flatten_ite(EnvI& env, const Ctx& ctx, Expression* e, VarDecl* r, VarDecl* b) {
  CallStackItem _csi(env, e);
  ITE* ite = Expression::cast<ITE>(e);

  // The conditions of each branch of the if-then-else
  std::vector<Ref<Expression>> conditions;
  // Whether the right hand side of each branch is defined
  std::vector<std::vector<Ref<Expression>>> defined;
  // The right hand side of each branch
  std::vector<std::vector<Ref<Expression>>> branches;
  // Whether all branches are fixed
  std::vector<bool> allBranchesPar;

  // Compute bounds of result as union bounds of all branches
  std::vector<std::vector<IntBounds>> r_bounds_int;
  std::vector<bool> r_bounds_valid_int;
  std::vector<std::vector<Ref<IntSetVal>>> r_bounds_set;
  std::vector<bool> r_bounds_valid_set;
  std::vector<std::vector<FloatBounds>> r_bounds_float;
  std::vector<bool> r_bounds_valid_float;

  bool allConditionsPar = true;
  bool allDefined = true;

  // The result variables of each generated conditional
  std::vector<Ref<Expression>> results;
  Ref<Expression> tupleResult;
  // The then-expressions of each generated conditional
  std::vector<std::vector<Ref<Expression>>> e_then;
  // The else-expressions of each generated conditional
  std::vector<Ref<Expression>> e_else;
  // For a struct result: the path to the field of each result variable, the field types, and the
  // definedness of each (whole) branch. A struct branch is flattened as a whole, so that its
  // definedness (and any constraints in it) is kept even if no field depends on it, or if the
  // struct has no fields at all.
  bool isStructIte = false;
  std::vector<std::vector<unsigned int>> structPaths;
  std::vector<Type> structFieldTypes;
  std::vector<Ref<Expression>> structDefined;

  bool noOtherBranches = true;
  if (ite->type() == Type::varbool() && ctx.b == C_ROOT && r == env.constants.varTrue) {
    // Check if all branches are of the form x1=e1 /\ ... /\ xn=en
    IdMap<int> eq_occurrences;
    std::vector<IdMap<std::pair<Expression*, Expression*>>> eq_branches(ite->size() + 1);
    std::vector<std::vector<Expression*>> other_branches(ite->size() + 1);
    std::vector<Expression*> conjuncts;  // reused across all branches
    for (unsigned int i = 0; i < ite->size(); i++) {
      get_conjuncts(ite->thenExpr(i), conjuncts);
      for (auto* c : conjuncts) {
        classify_conjunct(env, c, eq_occurrences, eq_branches[i], other_branches[i]);
      }
      noOtherBranches = noOtherBranches && other_branches[i].empty();
    }
    {
      get_conjuncts(ite->elseExpr(), conjuncts);
      for (auto* c : conjuncts) {
        classify_conjunct(env, c, eq_occurrences, eq_branches[ite->size()],
                          other_branches[ite->size()]);
      }
      noOtherBranches = noOtherBranches && other_branches[ite->size()].empty();
    }
    for (auto& [ident, count] : eq_occurrences) {
      if (count >= static_cast<int>(ite->size())) {
        // Any identifier that occurs in all or all but one branch gets its own conditional
        results.emplace_back(ident->decl());
        e_then.emplace_back();
        for (unsigned int i = 0; i < ite->size(); i++) {
          auto it = eq_branches[i].find(ident);
          if (it == eq_branches[i].end()) {
            // not found, simply push x=x
            e_then.back().emplace_back(ident);
          } else {
            e_then.back().emplace_back(it->second.first);
          }
        }
        {
          auto it = eq_branches[ite->size()].find(ident);
          if (it == eq_branches[ite->size()].end()) {
            // not found, simply push x=x
            e_else.emplace_back(ident);
          } else {
            e_else.emplace_back(it->second.first);
          }
        }
      } else {
        // All other identifiers are put in the vector of "other" branches
        for (unsigned int i = 0; i <= ite->size(); i++) {
          auto it = eq_branches[i].find(ident);
          if (it != eq_branches[i].end()) {
            other_branches[i].push_back(it->second.second);
            noOtherBranches = false;
            eq_branches[i].remove(ident);
          }
        }
      }
    }
    if (!noOtherBranches) {
      results.emplace_back(r);
      e_then.emplace_back();
      for (unsigned int i = 0; i < ite->size(); i++) {
        if (eq_branches[i].empty()) {
          e_then.back().emplace_back(ite->thenExpr(i));
        } else if (other_branches[i].empty()) {
          e_then.back().emplace_back(env.constants.literalTrue);
        } else if (other_branches[i].size() == 1) {
          e_then.back().emplace_back(other_branches[i][0]);
        } else {
          auto al = make<ArrayLit>(Location().introduce(), other_branches[i]);
          al->type(Type::varbool(1));
          Ref<Call> forall = Call::a(Location().introduce(), env.constants.ids.forall, {al});
          forall->decl(env.model->matchFn(env, forall, false));
          forall->type(forall->decl()->rtype(env, {al}, nullptr, false));
          e_then.back().emplace_back(forall);
        }
      }
      {
        if (eq_branches[ite->size()].empty()) {
          e_else.emplace_back(ite->elseExpr());
        } else if (other_branches[ite->size()].empty()) {
          e_else.emplace_back(env.constants.literalTrue);
        } else if (other_branches[ite->size()].size() == 1) {
          e_else.emplace_back(other_branches[ite->size()][0]);
        } else {
          auto al = make<ArrayLit>(Location().introduce(), other_branches[ite->size()]);
          al->type(Type::varbool(1));
          Ref<Call> forall = Call::a(Location().introduce(), env.constants.ids.forall, {al});
          forall->decl(env.model->matchFn(env, forall, false));
          forall->type(forall->decl()->rtype(env, {al}, nullptr, false));
          e_else.emplace_back(forall);
        }
      }
    }
  } else if (ite->type().istuple() || ite->type().isrecord()) {
    noOtherBranches = false;
    isStructIte = true;
    std::vector<unsigned int> path;
    tupleResult = ite_struct_split(env, ite->type(), path, results, structPaths, structFieldTypes);
  } else {
    noOtherBranches = false;
    results.emplace_back(r);
    e_then.emplace_back();
    for (unsigned int i = 0; i < ite->size(); i++) {
      e_then.back().emplace_back(ite->thenExpr(i));
    }
    e_else.emplace_back(ite->elseExpr());
  }
  allBranchesPar.resize(results.size());
  r_bounds_valid_int.resize(results.size());
  r_bounds_int.resize(results.size());
  r_bounds_valid_float.resize(results.size());
  r_bounds_float.resize(results.size());
  r_bounds_valid_set.resize(results.size());
  r_bounds_set.resize(results.size());
  defined.resize(results.size());
  branches.resize(results.size());
  for (unsigned int i = 0; i < results.size(); i++) {
    allBranchesPar[i] = true;
    r_bounds_valid_int[i] = true;
    r_bounds_valid_float[i] = true;
    r_bounds_valid_set[i] = true;
  }

  Ctx cmix;
  cmix.b = C_MIX;
  cmix.i = C_MIX;
  cmix.neg = ctx.neg;

  // The type of the expression for result j in branch k (k == ite->size() for the else branch)
  auto branchType = [&](unsigned int j, unsigned int k) {
    if (isStructIte) {
      return structFieldTypes[j];
    }
    return Expression::type(k < ite->size() ? e_then[j][k] : e_else[j]);
  };
  // Flatten branch k (k == ite->size() for the else branch) for all results
  auto flattenBranch = [&](unsigned int k) {
    std::vector<EE> ret(results.size());
    if (isStructIte) {
      Expression* be = k < ite->size() ? ite->thenExpr(k) : ite->elseExpr();
      // The definedness of the branch is only used positively (as the consequent of its
      // condition) when the conditional itself is in a root or positive context. Flattening the
      // branch in a positive context then allows it to introduce free variables (e.g. a call
      // to a function returning a struct of fresh variables), as it is sound to do so.
      Ctx cbranch = cmix;
      if (ctx.b == C_ROOT || ctx.b == C_POS) {
        cbranch.b = C_POS;
      }
      EE eb = flat_exp(env, cbranch, be, nullptr, cbranch.partialityVar(env));
      assert(eb.b != nullptr);
      structDefined.push_back(eb.b);
      allDefined = allDefined && (eb.b == env.constants.literalTrue);
      for (unsigned int j = 0; j < results.size(); j++) {
        ret[j].r = select_struct_field(env, eb.r, structPaths[j]);
        ret[j].b = env.constants.literalTrue;
      }
    } else {
      for (unsigned int j = 0; j < results.size(); j++) {
        ret[j] = flat_exp(env, cmix, k < ite->size() ? e_then[j][k] : e_else[j], nullptr,
                          cmix.partialityVar(env));
      }
    }
    return ret;
  };

  bool foundTrueBranch = false;
  for (unsigned int i = 0; i < ite->size() && !foundTrueBranch; i++) {
    bool cond = true;
    EE e_if;
    Ctx cmix_not_negated;
    cmix_not_negated.b = C_MIX;
    cmix_not_negated.i = C_MIX;
    e_if = flat_exp(env, cmix_not_negated, ite->ifExpr(i), nullptr, env.constants.varTrue);
    if (Expression::type(e_if.r) == Type::parbool()) {
      {
        cond = eval_bool(env, e_if.r);
      }
      if (cond) {
        if (allConditionsPar) {
          // no var conditions before this one, so we can simply emit
          // the then branch
          return flat_exp(env, ctx, ite->thenExpr(i), r, b);
        }
        // had var conditions, so we have to take them into account
        // and emit new conditional clause
        // add another condition and definedness variable
        conditions.emplace_back(env.constants.literalTrue);
        std::vector<EE> ethens = flattenBranch(i);
        for (unsigned int j = 0; j < results.size(); j++) {
          EE& ethen = ethens[j];
          assert(ethen.b != nullptr);
          defined[j].push_back(ethen.b);
          allDefined = allDefined && (ethen.b == env.constants.literalTrue);
          branches[j].push_back(ethen.r);
          if (Expression::type(ethen.r).isvar()) {
            allBranchesPar[j] = false;
          }
        }
        foundTrueBranch = true;
      } else {
        conditions.emplace_back(env.constants.literalFalse);
        if (isStructIte) {
          structDefined.emplace_back(env.constants.literalTrue);
        }
        for (unsigned int j = 0; j < results.size(); j++) {
          defined[j].emplace_back(env.constants.literalTrue);
          branches[j].emplace_back(create_dummy_value(env, branchType(j, i)));
        }
      }
    } else {
      allConditionsPar = false;
      // add current condition and definedness variable
      conditions.push_back(e_if.r);

      // flatten the then branch
      std::vector<EE> ethens = flattenBranch(i);
      for (unsigned int j = 0; j < results.size(); j++) {
        EE& ethen = ethens[j];

        assert(ethen.b != nullptr);
        defined[j].push_back(ethen.b);
        allDefined = allDefined && (ethen.b == env.constants.literalTrue);
        branches[j].push_back(ethen.r);
        if (Expression::type(ethen.r).isvar()) {
          allBranchesPar[j] = false;
        }
      }
    }
    // update bounds

    if (cond) {
      for (unsigned int j = 0; j < results.size(); j++) {
        if (r_bounds_valid_int[j] && branchType(j, i).isint()) {
          IntBounds ib_then = compute_int_bounds(env, branches[j][i]);
          if (ib_then.valid) {
            r_bounds_int[j].push_back(ib_then);
          }
          r_bounds_valid_int[j] = r_bounds_valid_int[j] && ib_then.valid;
        } else if (r_bounds_valid_set[j] && branchType(j, i).isIntSet()) {
          Ref<IntSetVal> isv = compute_intset_bounds(env, branches[j][i]);
          if (isv != nullptr) {
            r_bounds_set[j].push_back(isv);
          }
          r_bounds_valid_set[j] = r_bounds_valid_set[j] && (isv != nullptr);
        } else if (r_bounds_valid_float[j] && branchType(j, i).isfloat()) {
          FloatBounds fb_then = compute_float_bounds(env, branches[j][i]);
          if (fb_then.valid) {
            r_bounds_float[j].push_back(fb_then);
          }
          r_bounds_valid_float[j] = r_bounds_valid_float[j] && fb_then.valid;
        }
      }
    }
  }

  if (allConditionsPar) {
    // no var condition, and all par conditions were false,
    // so simply emit else branch
    return flat_exp(env, ctx, ite->elseExpr(), r, b);
  }

  for (auto& result : results) {
    if (result == nullptr) {
      // need to introduce new result variable
      auto ti = make<TypeInst>(Location().introduce(), ite->type(), nullptr);
      result = new_vardecl(env, Ctx(), ti, nullptr, nullptr, nullptr);
    }
  }

  if (conditions.back() != env.constants.literalTrue) {
    // The last condition wasn't fixed to true, we need to look at the else branch
    conditions.emplace_back(env.constants.literalTrue);

    // flatten else branch
    std::vector<EE> eelses = flattenBranch(ite->size());
    for (unsigned int j = 0; j < results.size(); j++) {
      EE& eelse = eelses[j];
      assert(eelse.b != nullptr);
      defined[j].push_back(eelse.b);
      allDefined = allDefined && (eelse.b == env.constants.literalTrue);
      branches[j].push_back(eelse.r);
      if (Expression::type(eelse.r).isvar()) {
        allBranchesPar[j] = false;
      }

      if (r_bounds_valid_int[j] && branchType(j, ite->size()).isint()) {
        IntBounds ib_else = compute_int_bounds(env, eelse.r);
        if (ib_else.valid) {
          r_bounds_int[j].push_back(ib_else);
        }
        r_bounds_valid_int[j] = r_bounds_valid_int[j] && ib_else.valid;
      } else if (r_bounds_valid_set[j] && branchType(j, ite->size()).isIntSet()) {
        Ref<IntSetVal> isv = compute_intset_bounds(env, eelse.r);
        if (isv != nullptr) {
          r_bounds_set[j].push_back(isv);
        }
        r_bounds_valid_set[j] = r_bounds_valid_set[j] && (isv != nullptr);
      } else if (r_bounds_valid_float[j] && branchType(j, ite->size()).isfloat()) {
        FloatBounds fb_else = compute_float_bounds(env, eelse.r);
        if (fb_else.valid) {
          r_bounds_float[j].push_back(fb_else);
        }
        r_bounds_valid_float[j] = r_bounds_valid_float[j] && fb_else.valid;
      }
    }
  }

  // update domain of result variable with bounds from all branches
  for (unsigned int j = 0; j < results.size(); j++) {
    auto* nr = Expression::cast<VarDecl>(results[j]);
    if (r_bounds_valid_int[j] && nr->type().isint()) {
      IntVal lb = IntVal::infinity();
      IntVal ub = -IntVal::infinity();
      for (auto& i : r_bounds_int[j]) {
        lb = std::min(lb, i.l);
        ub = std::max(ub, i.u);
      }
      if (lb.isFinite() || ub.isFinite()) {
        auto nr_in = make<BinOp>(Location().introduce(), nr->id(), BOT_IN,
                                 make<SetLit>(Location().introduce(), IntSetVal::a(lb, ub)));
        nr_in->type(Type::varbool());
        (void)flat_exp(env, Ctx(), nr_in, env.constants.varTrue, env.constants.varTrue);
      }
    } else if (r_bounds_valid_set[j] && nr->type().isIntSet()) {
      Ref<IntSetVal> isv_branches = IntSetVal::a();
      for (auto& i : r_bounds_set[j]) {
        IntSetRanges i0(isv_branches);
        IntSetRanges i1(i);
        Ranges::Union<IntVal, IntSetRanges, IntSetRanges> u(i0, i1);
        isv_branches = IntSetVal::ai(u);
      }
      // All branches may be empty or absent, in which case the union is empty. For an opt set
      // result, this is flattened into a domain (which only applies if the set occurs).
      if (isv_branches->empty() || isv_branches->min().isFinite() ||
          isv_branches->max().isFinite()) {
        auto nr_in = make<BinOp>(Location().introduce(), nr->id(), BOT_SUBSET,
                                 make<SetLit>(Location().introduce(), isv_branches));
        nr_in->type(Type::varbool());
        (void)flat_exp(env, Ctx(), nr_in, env.constants.varTrue, env.constants.varTrue);
      }
    } else if (r_bounds_valid_float[j] && nr->type().isfloat()) {
      FloatVal lb = FloatVal::infinity();
      FloatVal ub = -FloatVal::infinity();
      for (auto& i : r_bounds_float[j]) {
        lb = std::min(lb, i.l);
        ub = std::max(ub, i.u);
      }
      if (lb.isFinite() || ub.isFinite()) {
        auto nr_in = make<BinOp>(Location().introduce(), nr->id(), BOT_IN,
                                 make<SetLit>(Location().introduce(), FloatSetVal::a(lb, ub)));
        nr_in->type(Type::varbool());
        (void)flat_exp(env, Ctx(), nr_in, env.constants.varTrue, env.constants.varTrue);
      }
    }
  }

  // Create ite predicate calls
  Ref<Expression> al_cond;
  {
    al_cond = make<ArrayLit>(Location().introduce(), conditions);
    Expression::type(al_cond, Type::varbool(1));
  }
  for (unsigned int j = 0; j < results.size(); j++) {
    Ref<Expression> ite_pred;
    {
      auto al_branches = make<ArrayLit>(Location().introduce(), branches[j]);
      Type branches_t = Type::arrType(env, Type::bot(1), Expression::type(results[j]));
      if (!allBranchesPar[j]) {
        branches_t.mkVar(env);
      }
      branches_t.ti(allBranchesPar[j] ? Type::TI_PAR : Type::TI_VAR);
      al_branches->type(branches_t);
      ite_pred = Call::a(Expression::loc(ite).introduce(), ASTString("if_then_else"),
                         {al_cond, al_branches, Expression::cast<VarDecl>(results[j])->id()});
      Expression::cast<Call>(ite_pred)->decl(
          env.model->matchFn(env, Expression::cast<Call>(ite_pred), false));
      Expression::type(Expression::cast<Call>(ite_pred), Type::varbool());
      make_defined_var(env, Expression::cast<VarDecl>(results[j]),
                       Expression::cast<Call>(ite_pred));
    }
    (void)flat_exp(env, Ctx(), ite_pred, env.constants.varTrue, env.constants.varTrue);
  }
  EE ret;
  if (noOtherBranches) {
    ret.r = env.constants.varTrue->id();
  } else if (ite->type().istuple() || ite->type().isrecord()) {
    ret.r = bind(env, ctx, r, tupleResult);
  } else {
    ret.r = Expression::cast<VarDecl>(results.back())->id();
  }
  if (allDefined) {
    bind(env, Ctx(), b, env.constants.literalTrue);
    ret.b = env.constants.literalTrue;
  } else {
    // Otherwise, constraint linking conditions, b and the definedness variables
    Ref<Expression> ite_defined_pred;
    Ref<VarDecl> new_b;
    {
      if (b == nullptr) {
        auto csi_name = make<StringLit>(Location().introduce(), "b");
        CallStackItem _csi(env, csi_name);
        auto ti = make<TypeInst>(Location().introduce(), Type::varbool());
        new_b = new_vardecl(env, Ctx(), ti, nullptr, nullptr, nullptr);
        b = new_b;
      }
      ret.b = b->id();

      std::vector<Ref<Expression>> defined_conjunctions(conditions.size());
      for (unsigned int i = 0; i < conditions.size(); i++) {
        std::vector<Expression*> def_i;
        for (auto& j : defined) {
          assert(j.size() > i);
          if (j[i] != env.constants.literalTrue) {
            def_i.push_back(j[i]);
          }
        }
        if (isStructIte) {
          assert(structDefined.size() > i);
          if (structDefined[i] != env.constants.literalTrue) {
            def_i.push_back(structDefined[i]);
          }
        }
        if (def_i.empty()) {
          defined_conjunctions[i] = env.constants.literalTrue;
        } else if (def_i.size() == 1) {
          defined_conjunctions[i] = def_i[0];
        } else {
          auto al = make<ArrayLit>(Location().introduce(), def_i);
          al->type(Type::varbool(1));
          Ref<Call> forall = Call::a(Location().introduce(), env.constants.ids.forall, {al});
          forall->decl(env.model->matchFn(env, forall, false));
          forall->type(forall->decl()->rtype(env, {al}, nullptr, false));
          defined_conjunctions[i] = forall;
        }
      }
      auto al_defined = make<ArrayLit>(Location().introduce(), defined_conjunctions);
      al_defined->type(Type::varbool(1));
      ite_defined_pred =
          Call::a(Expression::loc(ite).introduce(), ASTString("if_then_else_partiality"),
                  {al_cond, al_defined, b->id()});
      Expression::cast<Call>(ite_defined_pred)
          ->decl(env.model->matchFn(env, Expression::cast<Call>(ite_defined_pred), false));
      Expression::type(ite_defined_pred, Type::varbool());
    }
    (void)flat_exp(env, Ctx(), ite_defined_pred, env.constants.varTrue, env.constants.varTrue);
  }

  return ret;
}

}  // namespace MiniZinc
