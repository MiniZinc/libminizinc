/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/* This (main) file coordinates flattening and solving.
 * The corresponding modules are flexibly plugged in
 * as derived classes, prospectively from DLLs.
 * A flattening module should provide MinZinc::GetFlattener()
 * A solving module should provide an object of a class derived from SolverFactory.
 * Need to get more flexible for multi-pass & multi-solving stuff  TODO
 */

#include <minizinc/file_utils.hh>
#include <minizinc/flatten_internal.hh>
#include <minizinc/json_parser.hh>
#include <minizinc/library_bundle.hh>
#include <minizinc/parser.hh>
#include <minizinc/prettyprinter.hh>

#include <cstring>
#include <fstream>
#include <memory>
#include <regex>

int mzn_yylex_init(void** scanner);
void mzn_yyset_extra(void* user_defined, void* yyscanner);
int mzn_yylex_destroy(void* scanner);

namespace MiniZinc {
// Temporary: goes away with the bison parser.
// `getenv` is not declared `noexcept`, so the check fires even though the lambda
// is; suppressed as in `Location::nonalloc` and friends in ast.cpp.
bool use_tree_sitter_parser = []() noexcept {  // NOLINT(bugprone-throwing-static-initialization)
  const char* e = getenv("MZN_TREE_SITTER_PARSER");
  return e != nullptr && e[0] != '\0' && std::strcmp(e, "0") != 0 && std::strcmp(e, "false") != 0;
}();
}  // namespace MiniZinc

namespace {
void run_parser(MiniZinc::ParserState& pp) {
  if (MiniZinc::use_tree_sitter_parser) {
    MiniZinc::parse_tree_sitter(pp);
  } else {
    mzn_yylex_init(&pp.yyscanner);
    mzn_yyset_extra(&pp, pp.yyscanner);
    mzn_yyparse(&pp);
    if (pp.yyscanner != nullptr) {
      mzn_yylex_destroy(pp.yyscanner);
    }
  }
  // A failed parse may have seen the keyword in syntax that is not supported yet.
  if (pp.futureKeyword != nullptr && !pp.hadError) {
    pp.addWarning(MiniZinc::Location(pp.futureKeywordLoc),
                  std::string("`") + pp.futureKeyword +
                      "' will become a reserved word in a future version of MiniZinc; rename "
                      "this identifier");
  }
}
}  // namespace

namespace MiniZinc {

namespace {
/// Record literals in data files may omit the optional fields of the declared record type. This
/// adds the missing fields as absent values (as the JSON parser does for JSON objects), guided by
/// the (not yet type checked) type-insts of the declarations in the model.
class DataRecordCompleter {
private:
  std::unordered_map<ASTString, TypeInst*> _decls;
  std::unordered_map<ASTString, TypeInst*> _aliases;

  /// Follow type-inst synonyms. Array type-insts are only resolved when \a elem is true, i.e.,
  /// when looking at the type-inst of their elements.
  TypeInst* resolve(TypeInst* ti, bool elem) const {
    std::unordered_set<ASTString> visited;
    while (ti != nullptr && (elem || !ti->isarray()) && ti->domain() != nullptr &&
           Expression::isa<Id>(ti->domain())) {
      auto it = _aliases.find(Expression::cast<Id>(ti->domain())->str());
      if (it == _aliases.end() || !visited.insert(it->first).second) {
        break;
      }
      ti = it->second;
    }
    return ti;
  }

  /// Collect the field declarations of record type-inst \a ti (following type-inst synonyms and
  /// record merges with ++). Returns false if \a ti is not known to be a record type-inst.
  bool collectFields(TypeInst* ti, std::vector<VarDecl*>& fields) const {
    ti = resolve(ti, true);
    if (ti == nullptr || ti->domain() == nullptr) {
      return false;
    }
    if (auto* bo = Expression::dynamicCast<BinOp>(ti->domain())) {
      return bo->op() == BOT_PLUSPLUS && Expression::isa<TypeInst>(bo->lhs()) &&
             Expression::isa<TypeInst>(bo->rhs()) &&
             collectFields(Expression::cast<TypeInst>(bo->lhs()), fields) &&
             collectFields(Expression::cast<TypeInst>(bo->rhs()), fields);
    }
    if (ti->type().bt() != Type::BT_RECORD || !Expression::isa<ArrayLit>(ti->domain())) {
      return false;
    }
    auto* dom = Expression::cast<ArrayLit>(ti->domain());
    for (unsigned int i = 0; i < dom->size(); ++i) {
      auto* fieldDef = Expression::dynamicCast<VarDecl>((*dom)[i]);
      if (fieldDef == nullptr) {
        return false;
      }
      fields.push_back(fieldDef);
    }
    return true;
  }

  static bool isArrayXd(const ASTString& id) {
    const auto& ids = Constants::constants().ids;
    if (id == "arrayNd") {
      return true;
    }
    for (int i = 1; i <= 6; ++i) {
      if (id == ids.arrayNd(i)) {
        return true;
      }
    }
    return false;
  }

  /// Complete the record literals in \a e, which is a value for type-inst \a ti (or for its
  /// elements if \a elem is true)
  Ref<Expression> complete(Expression* e, TypeInst* ti, bool elem) {
    ti = resolve(ti, elem);
    if (e == nullptr || ti == nullptr) {
      return e;
    }
    if (!elem && ti->isarray()) {
      if (auto* al = Expression::dynamicCast<ArrayLit>(e)) {
        if (!al->isTuple()) {
          al->mapElements([&](Expression* e) { return complete(e, ti, true); });
        }
      } else if (auto* c = Expression::dynamicCast<Call>(e)) {
        // arrayNd(..., [elements])
        if (c->argCount() > 0 && isArrayXd(c->id())) {
          unsigned int last = c->argCount() - 1;
          c->arg(last, complete(c->arg(last), ti, false));
        }
      }
      return e;
    }
    auto* al = Expression::dynamicCast<ArrayLit>(e);
    if (al == nullptr || !al->isTuple()) {
      return e;
    }
    if (Expression::type(al).bt() != Type::BT_RECORD) {
      // Tuple literal
      if (ti->type().bt() == Type::BT_TUPLE && ti->domain() != nullptr &&
          Expression::isa<ArrayLit>(ti->domain())) {
        auto* dom = Expression::cast<ArrayLit>(ti->domain());
        if (dom->size() == al->size()) {
          for (unsigned int i = 0; i < al->size(); ++i) {
            al->set(i, complete((*al)[i], Expression::cast<TypeInst>((*dom)[i]), false));
          }
        }
      }
      return e;
    }
    std::vector<VarDecl*> fieldDefs;
    if (!collectFields(ti, fieldDefs)) {
      return e;
    }
    std::vector<Ref<Expression>> fields(al->size());
    for (unsigned int i = 0; i < al->size(); ++i) {
      fields[i] = (*al)[i];
    }
    bool addedField = false;
    for (auto* fieldDef : fieldDefs) {
      VarDecl* field = nullptr;
      for (const auto& f : fields) {
        auto* vd = Expression::dynamicCast<VarDecl>(f.get());
        if (vd != nullptr && vd->id()->str() == fieldDef->id()->str()) {
          field = vd;
          break;
        }
      }
      if (field != nullptr) {
        field->e(complete(field->e(), fieldDef->ti(), false));
      } else if (fieldDef->ti()->type().isOpt() || resolve(fieldDef->ti(), false)->type().isOpt()) {
        fields.emplace_back(make<VarDecl>(Expression::loc(al).introduce(),
                                          make<TypeInst>(Expression::loc(al).introduce(), Type()),
                                          fieldDef->id()->str(), Constants::constants().absent));
        addedField = true;
      }
    }
    if (!addedField) {
      return e;
    }
    auto completed = ArrayLit::constructTuple(Expression::loc(al), raw(fields));
    completed->type(Expression::type(al));
    return completed;
  }

public:
  DataRecordCompleter(Model* m) {
    class Collector : public ItemVisitor {
    private:
      std::unordered_map<ASTString, TypeInst*>& _decls;
      std::unordered_map<ASTString, TypeInst*>& _aliases;

    public:
      Collector(std::unordered_map<ASTString, TypeInst*>& decls,
                std::unordered_map<ASTString, TypeInst*>& aliases)
          : _decls(decls), _aliases(aliases) {}
      void vVarDeclI(VarDeclI* vdi) {
        VarDecl* vd = vdi->e();
        if (vd->isTypeAlias()) {
          _aliases.emplace(vd->id()->str(), Expression::cast<TypeInst>(vd->e()));
        } else {
          _decls.emplace(vd->id()->str(), vd->ti());
        }
      }
    } collector(_decls, _aliases);
    iter_items(collector, m);
  }
  /// Complete the record literals in the data file assignment \a ai
  void run(AssignI* ai) {
    auto it = _decls.find(ai->id());
    if (it != _decls.end()) {
      ai->e(complete(ai->e(), it->second, false));
    }
  }
};
}  // namespace

std::string ParserState::canonicalFilename(const std::string& f) const {
  if (FileUtils::is_absolute(f) || std::string(filename).empty()) {
    return f;
  }
  for (const auto& ip : includePaths) {
    const LibraryBundle* bundle = bundles.get(ip);
    if (bundle != nullptr) {
      if (bundle->entry(f) != nullptr) {
        return bundle->qualifiedName(f);
      }
      continue;
    }
    std::string fullname = FileUtils::file_path(FileUtils::join_path(ip, f));
    if (FileUtils::file_exists(fullname)) {
      return fullname;
    }
  }
  std::string fullname =
      FileUtils::file_path(FileUtils::join_path(FileUtils::dir_name(filename), f));
  if (FileUtils::file_exists(fullname)) {
    return fullname;
  }
  return f;
}

namespace {
/// A member of a set literal that is a number or a range of numbers, with open bounds for `..<`,
/// `<..` and `<..<`
struct LiteralRange {
  bool isFloat = false;
  FloatVal min;
  FloatVal max;
  IntVal imin;
  IntVal imax;
  bool minOpen = false;
  bool maxOpen = false;
};

/// Read the number literal \a e into \a i or \a f, returning whether it is one
bool number_literal(Expression* e, IntVal& i, FloatVal& f, bool& isFloat) {
  if (Expression::isa<IntLit>(e)) {
    i = IntLit::v(Expression::cast<IntLit>(e));
    f = i;
    isFloat = false;
    return true;
  }
  if (Expression::isa<FloatLit>(e)) {
    f = FloatLit::v(Expression::cast<FloatLit>(e));
    isFloat = true;
    return true;
  }
  return false;
}

/// Read the member \a e of a set literal into \a r, returning whether it is a number or a range of
/// numbers
bool literal_range(Expression* e, LiteralRange& r) {
  if (e == nullptr) {
    return false;
  }
  if (number_literal(e, r.imin, r.min, r.isFloat)) {
    r.imax = r.imin;
    r.max = r.min;
    return true;
  }
  // The parser turns a range of integer literals into a set, but a set in braces is not a range
  if (auto* sl = Expression::dynamicCast<SetLit>(e)) {
    IntSetVal* isv = sl->isv();
    if (isv == nullptr || sl->braced() || sl->type().bt() != Type::BT_INT) {
      return false;
    }
    if (isv->empty()) {
      r.imin = 1;
      r.imax = 0;
    } else {
      r.imin = isv->min();
      r.imax = isv->max();
    }
    r.min = r.imin;
    r.max = r.imax;
    return true;
  }
  Expression* lhs = nullptr;
  Expression* rhs = nullptr;
  if (auto* bo = Expression::dynamicCast<BinOp>(e)) {
    if (bo->op() != BOT_DOTDOT) {
      return false;
    }
    lhs = bo->lhs();
    rhs = bo->rhs();
  } else if (auto* c = Expression::dynamicCast<Call>(e)) {
    if (c->argCount() != 2) {
      return false;
    }
    if (c->id() == "'..<'") {
      r.maxOpen = true;
    } else if (c->id() == "'<..'") {
      r.minOpen = true;
    } else if (c->id() == "'<..<'") {
      r.minOpen = true;
      r.maxOpen = true;
    } else {
      return false;
    }
    lhs = c->arg(0);
    rhs = c->arg(1);
  } else {
    return false;
  }
  bool lhsFloat = false;
  bool rhsFloat = false;
  if (!number_literal(lhs, r.imin, r.min, lhsFloat) ||
      !number_literal(rhs, r.imax, r.max, rhsFloat)) {
    return false;
  }
  r.isFloat = lhsFloat || rhsFloat;
  return true;
}
}  // namespace

Ref<SetLit> make_set_literal(const Location& loc, const std::vector<Expression*>& members) {
  std::vector<LiteralRange> ranges(members.size());
  bool isFloat = false;
  bool literal = !members.empty();
  for (size_t i = 0; literal && i < members.size(); i++) {
    literal = literal_range(members[i], ranges[i]);
    isFloat = isFloat || ranges[i].isFloat;
  }
  if (!literal) {
    return make<SetLit>(loc, members);
  }
  Ref<SetLit> sl;
  if (isFloat) {
    std::vector<FloatSetVal::Range> fr;
    fr.reserve(ranges.size());
    for (const auto& r : ranges) {
      fr.emplace_back(r.minOpen ? next_float(r.min, true) : r.min,
                      r.maxOpen ? next_float(r.max, false) : r.max);
    }
    sl = make<SetLit>(loc, FloatSetVal::aUnion(std::move(fr)));
  } else {
    std::vector<IntSetVal::Range> ir;
    ir.reserve(ranges.size());
    for (const auto& r : ranges) {
      ir.emplace_back(r.minOpen ? r.imin.plus(1) : r.imin, r.maxOpen ? r.imax.minus(1) : r.imax);
    }
    sl = make<SetLit>(loc, IntSetVal::aUnion(std::move(ir)));
  }
  sl->braced(true);
  return sl;
}

namespace {
/// The filenames directly included by globals.mzn, looked up in \a stdPath (the
/// include path of the standard library, which may be a library bundle)
std::unordered_set<std::string> global_includes(const std::string& stdPath,
                                                LibraryBundleCache& bundles) {
  // Read globals file. If it cannot be found, act as if there are no bad files.
  std::string content;
  const LibraryBundle* bundle = bundles.get(stdPath);
  if (bundle != nullptr) {
    const auto* e = bundle->entry("globals.mzn");
    if (e == nullptr) {
      return {};
    }
    content.assign(e->data, e->size);
  } else {
    if (!FileUtils::file_exists(stdPath + "/globals.mzn")) {
      return {};
    }
    std::ifstream ifs(FileUtils::to_path(FileUtils::file_path(stdPath + "/globals.mzn")));
    content.assign((std::istreambuf_iterator<char>(ifs)), (std::istreambuf_iterator<char>()));
  }

  // Regular expression to find include items (assumes no include statements in comments)
  std::regex include_item("include[[:space:]]+\"([^\"]+)\"", std::regex_constants::egrep);

  // Collect all files directly included in globals.mzn
  std::unordered_set<std::string> files;
  for (auto inc = std::sregex_token_iterator(content.begin(), content.end(), include_item, 1);
       inc != std::sregex_token_iterator(); ++inc) {
    files.emplace(inc->str());
  }
  return files;
}
}  // namespace

void ParserState::addWarning(const Location& loc, const std::string& msg) {
  env.addWarning(loc, msg, false);
}

void parse(Env& env, Model*& model, const std::vector<std::string>& filenames,
           const std::vector<std::string>& datafiles, const std::string& modelString,
           const std::string& modelStringName, const std::vector<std::string>& ip,
           bool checkGlobalOverrides, bool isFlatZinc, bool ignoreStdlib, bool parseDocComments,
           bool verbose, std::ostream& err) {
  std::vector<std::string> includePaths;
  includePaths.reserve(ip.size());
  for (const auto& i : ip) {
    includePaths.push_back(i);
  }

  std::vector<ParseWorkItem> files;
  std::map<std::string, Model*> seenModels;
  // Owned by this parse, so no bundle stays resident once it returns
  LibraryBundleCache bundles;
  std::unordered_set<std::string> globalInc;
  if (checkGlobalOverrides && !includePaths.empty()) {
    globalInc = global_includes(includePaths.back(), bundles);
  }

  std::error_code ec;
  std::string workingDir = FileUtils::to_utf8(std::filesystem::current_path(ec));

  if (!filenames.empty()) {
    auto rootFileName = FileUtils::file_path(filenames[0], workingDir);
    model->setFilename(rootFileName);
    files.emplace_back(model, nullptr, "", rootFileName);

    for (unsigned int i = 1; i < filenames.size(); i++) {
      auto fullName = FileUtils::file_path(filenames[i], workingDir);
      bool isFzn = (fullName.compare(fullName.length() - 4, 4, ".fzn") == 0);
      if (isFzn) {
        files.emplace_back(model, nullptr, "", fullName);
      } else {
        auto* includedModel = new Model;
        includedModel->setFilename(fullName);
        files.emplace_back(includedModel, nullptr, "", fullName);
        seenModels.insert(std::pair<std::string, Model*>(fullName, includedModel));
        Location loc(ASTString(filenames[i]), 0, 0, 0, 0);
        auto inc = make<IncludeI>(loc, includedModel->filename());
        inc->m(includedModel, true);
        model->addItem(inc);
      }
    }
    if (!modelString.empty()) {
      auto* includedModel = new Model;
      includedModel->setFilename(modelStringName);
      files.emplace_back(includedModel, nullptr, modelString, modelStringName, false, true);
      seenModels.insert(std::pair<std::string, Model*>(modelStringName, includedModel));
      Location loc(ASTString(modelStringName), 0, 0, 0, 0);
      auto inc = make<IncludeI>(loc, includedModel->filename());
      inc->m(includedModel, true);
      model->addItem(inc);
    }
  } else if (!modelString.empty()) {
    model->setFilename(modelStringName);
    files.emplace_back(model, nullptr, modelString, modelStringName, false, true);
  }

  auto include_file = [&](const std::string& libname, bool builtin) {
    auto* lib = new Model;
    std::string fullname;
    for (const auto& ip : includePaths) {
      const LibraryBundle* bundle = bundles.get(ip);
      if (bundle != nullptr) {
        if (bundle->entry(libname) != nullptr) {
          fullname = bundle->qualifiedName(libname);
          break;
        }
        continue;
      }
      std::string n = FileUtils::file_path(FileUtils::join_path(ip, libname));
      if (FileUtils::file_exists(n)) {
        fullname = n;
        break;
      }
    }
    lib->setFilename(fullname);
    files.emplace_back(lib, nullptr, "./", fullname, builtin);
    seenModels.insert(std::pair<std::string, Model*>(fullname, lib));
    Location libloc(ASTString(model->filename()), 0, 0, 0, 0);
    auto libinc = make<IncludeI>(libloc, ASTString(libname));
    libinc->m(lib, true);
    model->addItem(libinc);
  };

  // TODO: It should be possible to use just flatzinc builtins instead of stdlib when parsing
  // FlatZinc if (!isFlatZinc) {
  if (!ignoreStdlib) {
    include_file("solver_redefinitions.mzn", false);
    include_file("stdlib.mzn", true);  // Added last, so it is processed first
  }
  // } else {
  //   include_file("flatzincbuiltins.mzn", true);
  // }

  while (!files.empty()) {
    ParseWorkItem& np = files.back();
    std::string parentPath = np.dirName;
    Model* m = np.m;
    bool isModelString = np.isModelString;
    bool isSTDLib = np.isSTDLib;
    IncludeI* np_ii = np.ii;
    std::string f(np.fileName);
    files.pop_back();

    std::string s;
    std::string fullname;
    std::string basename;
    unsigned int lineOffset = 0;
    bool isFzn;
    if (!isModelString) {
      for (Model* p = m->parent(); p != nullptr; p = p->parent()) {
        if (p->filename() == f) {
          std::vector<ASTString> cycle;
          for (Model* pe = m; pe != nullptr; pe = pe->parent()) {
            cycle.push_back(pe->filename());
          }
          throw CyclicIncludeError(cycle);
        }
      }
      const LibraryBundle* bundle = nullptr;
      const LibraryBundle::Entry* bundled = bundles.lookup(f, &bundle);
      bool found = false;
      if (bundled != nullptr) {
        // File is part of a library bundle rather than a file of its own
        fullname = bundled->location;
        basename = FileUtils::base_name(f);
        lineOffset = bundled->lineOffset;
        found = true;
      } else if (FileUtils::is_absolute(f)) {
        fullname = f;
        basename = FileUtils::base_name(fullname);
        found = FileUtils::file_exists(fullname);
      }
      if (found &&
          FileUtils::file_path(FileUtils::dir_name(fullname)) != FileUtils::file_path(workingDir) &&
          FileUtils::file_exists(FileUtils::join_path(workingDir, basename))) {
        std::ostringstream w;
        w << "file \"" << basename
          << "\" included from library, but also exists in current working directory.";
        env.envi().addWarning(w.str());
      } else if (found && globalInc.find(basename) != globalInc.end() &&
                 f.find(includePaths.back()) == std::string::npos) {
        std::ostringstream w;
        w << "included file \"" << basename
          << "\" overrides a global constraint file from the standard library. This is "
             "deprecated. For a solver-specific redefinition of a global constraint, override "
             "\"fzn_<global>.mzn\" instead.";
        env.envi().addWarning(w.str());
      }
      for (const auto& includePath : includePaths) {
        std::string deprecatedName;
        std::string deprecatedFullPath;
        const LibraryBundle* deprecatedBundle = bundles.get(includePath);
        if (deprecatedBundle != nullptr) {
          std::string key = basename + ".deprecated.mzn";
          if (deprecatedBundle->entry(key) == nullptr) {
            continue;
          }
          deprecatedName = deprecatedBundle->qualifiedName(key);
          deprecatedFullPath = deprecatedName;
        } else {
          deprecatedName = FileUtils::join_path(includePath, basename) + ".deprecated.mzn";
          if (!FileUtils::file_exists(deprecatedName)) {
            continue;
          }
          deprecatedFullPath = FileUtils::file_path(deprecatedName);
        }
        std::string deprecatedDirName = FileUtils::dir_name(deprecatedFullPath);
        auto* includedModel = new Model;
        includedModel->setFilename(deprecatedName);
        files.emplace_back(includedModel, nullptr, "", deprecatedName, isSTDLib, false);
        seenModels.insert(std::pair<std::string, Model*>(deprecatedName, includedModel));
        Location loc(ASTString(deprecatedName), 0, 0, 0, 0);
        auto inc = make<IncludeI>(loc, includedModel->filename());
        inc->m(includedModel, true);
        m->addItem(inc);
        files.emplace_back(includedModel, inc, deprecatedDirName, deprecatedFullPath, isSTDLib,
                           false);
      }
      if (!found) {
        if (np_ii != nullptr) {
          throw IncludeError(env.envi(), np_ii->loc(), "Cannot open file '" + f + "'.");
        }
        throw Error("Cannot open file '" + f + "'.");
      }
      if (verbose) {
        if (bundled != nullptr) {
          // Bracketed, so that the bundle and the file inside it do not read as
          // one path. `f` is "<bundle path>/<file>", so the file starts just
          // past the bundle's own path.
          std::cerr << "processing file '" << bundle->path() << "' ["
                    << (f.c_str() + bundle->path().size() + 1) << "]\n";
        } else {
          std::cerr << "processing file '" << fullname << "'\n";
        }
      }
      if (bundled != nullptr) {
        s.assign(bundled->data, bundled->size);
      } else {
        s = FileUtils::read_file_contents(fullname);
      }

      if (m->filepath().empty()) {
        // For bundled files this is the qualified name, so that include paths
        // can still be stripped off it
        m->setFilepath(bundled != nullptr ? f : fullname);
      }
      isFzn = (fullname.compare(fullname.length() - 4, 4, ".fzn") == 0);
    } else {
      isFzn = false;
      fullname = f;
      s = parentPath;
    }
    ParserState pp(fullname, s, env.envi(), err, includePaths, files, seenModels, bundles, m,
                   env.envi().dataFileCalls, false, isFzn, isSTDLib, parseDocComments, lineOffset);
    run_parser(pp);
    if (pp.hadError) {
      throw MultipleErrors<SyntaxError>(pp.syntaxErrors);
    }
  }

  std::unique_ptr<DataRecordCompleter> recordCompleter;
  for (const auto& f : datafiles) {
    if (f.size() >= 6 && f.substr(f.size() - 5, std::string::npos) == ".json") {
      JSONParser jp(env.envi());
      jp.parse(model, f, true);
    } else if (f.size() >= 6 && f.substr(0, 6) == "json:/") {
      JSONParser jp(env.envi());
      jp.parseFromString(model, f.substr(6), true);
    } else {
      std::string s;
      if (f.size() > 5 && f.substr(0, 5) == "cmd:/") {
        s = f.substr(5);
      } else {
        if (!FileUtils::file_exists(f)) {
          throw Error("Cannot open data file '" + f + "'.");
        }
        if (verbose) {
          std::cerr << "processing data file '" << f << "'\n";
        }
        s = FileUtils::read_file_contents(f);
      }

      if (recordCompleter == nullptr) {
        recordCompleter = std::make_unique<DataRecordCompleter>(model);
      }
      unsigned int firstItem = model->size();
      ParserState pp(f, s, env.envi(), err, includePaths, files, seenModels, bundles, model,
                     env.envi().dataFileCalls, true, false, false, parseDocComments);
      run_parser(pp);
      if (pp.hadError) {
        throw MultipleErrors<SyntaxError>(pp.syntaxErrors);
      }
      for (unsigned int i = firstItem; i < model->size(); ++i) {
        if (auto* ai = (*model)[i]->dynamicCast<AssignI>()) {
          recordCompleter->run(ai);
        }
      }
    }
  }
}

Model* parse(Env& env, const std::vector<std::string>& filenames,
             const std::vector<std::string>& datafiles, const std::string& textModel,
             const std::string& textModelName, const std::vector<std::string>& includePaths,
             bool checkGlobalOverrides, bool isFlatZinc, bool ignoreStdlib, bool parseDocComments,
             bool verbose, std::ostream& err) {
  if (filenames.empty() && textModel.empty()) {
    throw Error("No model given.");
  }

  Model* model;
  model = new Model();
  try {
    parse(env, model, filenames, datafiles, textModel, textModelName, includePaths,
          checkGlobalOverrides, isFlatZinc, ignoreStdlib, parseDocComments, verbose, err);
  } catch (Exception& /*e*/) {
    env.envi().dataFileCalls.clear();
    delete model;
    throw;
  }
  return model;
}

Model* parse_data(Env& env, Model* model, const std::vector<std::string>& datafiles,
                  const std::vector<std::string>& includePaths, bool isFlatZinc, bool ignoreStdlib,
                  bool parseDocComments, bool verbose, std::ostream& err) {
  std::vector<std::string> filenames;
  parse(env, model, filenames, datafiles, "", "", includePaths, false, isFlatZinc, ignoreStdlib,
        parseDocComments, verbose, err);
  return model;
}

Model* parse_from_string(Env& env, const std::string& text, const std::string& filename,
                         const std::vector<std::string>& includePaths, bool isFlatZinc,
                         bool ignoreStdlib, bool parseDocComments, bool verbose,
                         std::ostream& err) {
  std::vector<std::string> filenames;
  std::vector<std::string> datafiles;
  Model* model;
  model = new Model();
  try {
    parse(env, model, filenames, datafiles, text, filename, includePaths, false, isFlatZinc,
          ignoreStdlib, parseDocComments, verbose, err);
  } catch (Exception& /*e*/) {
    env.envi().dataFileCalls.clear();
    delete model;
    throw;
  }
  return model;
}

}  // namespace MiniZinc
