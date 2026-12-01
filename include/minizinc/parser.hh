/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#pragma once

// This is a workaround for a bug in flex that only shows up
// with the Microsoft C++ compiler
#ifdef _MSC_VER
#define YY_NO_UNISTD_H
#ifdef __cplusplus
extern "C" int isatty(int);
#endif
#endif

// The Microsoft C++ compiler marks certain functions as deprecated,
// so let's take the alternative definitions
#ifdef _MSC_VER
#define strdup _strdup
#define fileno _fileno
#endif

#ifdef _MSC_VER
#pragma warning(disable : 4065)
#endif

namespace MiniZinc {
class ParserLocation;
}
#define YYLTYPE MiniZinc::ParserLocation
#define YYLTYPE_IS_DECLARED 1
#define YYLTYPE_IS_TRIVIAL 0

#include <minizinc/astexception.hh>
#include <minizinc/file_utils.hh>
#include <minizinc/library_bundle.hh>
#include <minizinc/model.hh>
#include <minizinc/parser.tab.hh>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <locale.h>  // _create_locale, _free_locale
#else
#include <locale.h>  // newlocale, freelocale
#endif

#ifdef __APPLE__
#include <xlocale.h>  // locale_t
#endif

namespace MiniZinc {

struct ParseWorkItem {
  Model* m;
  IncludeI* ii;
  std::string dirName;
  std::string fileName;
  bool isSTDLib;
  bool isModelString;
  ParseWorkItem(Model* m0, IncludeI* ii0, std::string dirName0, std::string fileName0,
                bool isSTDLib0 = false, bool isModelString0 = false)
      : m(m0),
        ii(ii0),
        dirName(std::move(dirName0)),
        fileName(std::move(fileName0)),
        isSTDLib(isSTDLib0),
        isModelString(isModelString0) {}
};

/// %State of the %MiniZinc parser
class ParserState {
public:
  ParserState(const std::string& f, const std::string& b, EnvI& env0, std::ostream& err0,
              const std::vector<std::string>& includePaths0, std::vector<ParseWorkItem>& files0,
              std::map<std::string, Model*>& seenModels0, LibraryBundleCache& bundles0,
              MiniZinc::Model* model0, std::vector<Ref<Call>>& dataFileCalls0, bool isDatafile0,
              bool isFlatZinc0, bool isSTDLib0, bool parseDocComments0,
              unsigned int lineOffset0 = 0)
      : filename(f.c_str()),
        lineOffset(lineOffset0),
        buf(b.c_str()),
        pos(0),
        length(static_cast<unsigned int>(b.size())),
        lineStartPos(0),
        nTokenNextStart(1),
        hadNewline(false),
        includePaths(includePaths0),
        files(files0),
        seenModels(seenModels0),
        bundles(bundles0),
        model(model0),
        dataFileCalls(dataFileCalls0),
        isDatafile(isDatafile0),
        isFlatZinc(isFlatZinc0),
        isSTDLib(isSTDLib0),
        parseDocComments(parseDocComments0),
        hadError(false),
        futureKeyword(nullptr),
        env(env0),
        err(err0) {
#ifdef _WIN32
    cLocale = _create_locale(LC_ALL, "C");
#else
    cLocale = newlocale(LC_ALL_MASK, "C", nullptr);
#endif
  }

  ~ParserState() {
    if (cLocale != nullptr) {
#ifdef _WIN32
      _free_locale(cLocale);
#else
      freelocale(cLocale);
#endif
    }
  }

  const char* filename;
  /// Number to add to line numbers (non-zero for files parsed out of a library bundle)
  unsigned int lineOffset;

  void* yyscanner;
  const char* buf;
  unsigned int pos, length;

  int lineStartPos;
  int nTokenNextStart;
  bool hadNewline;

  const std::vector<std::string>& includePaths;
  std::vector<ParseWorkItem>& files;
  std::map<std::string, Model*>& seenModels;
  /// The library bundles read by this parse
  LibraryBundleCache& bundles;
  MiniZinc::Model* model;
  /// Where calls found in a data file are recorded for the type checker
  std::vector<Ref<Call>>& dataFileCalls;
  /// Owns the nodes of the current item: the value stack of the parser holds raw pointers until a
  /// parent node or the model owns them, and nodes of a failed parse are freed with it
  NodeOwner owned;

  bool isDatafile;
  bool isFlatZinc;
  bool isSTDLib;
  bool parseDocComments;
  bool hadError;
  /// The first identifier that will become a reserved word, if any
  const char* futureKeyword;
  ParserLocation futureKeywordLoc;
  std::vector<SyntaxError> syntaxErrors;
  EnvI& env;
  std::ostream& err;

  /// Record a warning, so that it is subject to the usual warning handling
  /// (e.g. -Werror, --disable-warnings) rather than printed immediately
  void addWarning(const Location& loc, const std::string& msg);

  std::string stringBuffer;

#ifdef _WIN32
  _locale_t cLocale;
#else
  locale_t cLocale;
#endif

  std::string getCurrentLine(int firstCol, int lastCol) const {
    std::stringstream ss;
    const char* eol_c = strchr(buf + lineStartPos, '\n');
    if (eol_c != nullptr) {
      if (eol_c == buf + lineStartPos) {
        return "";
      }
      ss << std::string(buf + lineStartPos, eol_c - (buf + lineStartPos));
    } else {
      ss << buf + lineStartPos;
    }
    ss << '\n';
    for (int i = 0; i < firstCol - 1; i++) {
      ss << " ";
    }
    for (int i = firstCol; i <= lastCol; i++) {
      ss << "^";
    }
    return ss.str();
  }
  /// Same, but locating the line from a byte offset into `buf` rather than from
  /// the lexer's running position (which the tree-sitter parser does not keep).
  std::string getCurrentLine(unsigned int errByte, int firstCol, int lastCol) const {
    unsigned int ls = std::min(errByte, length);
    while (ls > 0 && buf[ls - 1] != '\n') {
      ls--;
    }
    std::stringstream ss;
    const char* eol_c = strchr(buf + ls, '\n');
    if (eol_c == buf + ls) {
      return "";
    }
    if (eol_c != nullptr) {
      ss << std::string(buf + ls, eol_c - (buf + ls));
    } else {
      ss << buf + ls;
    }
    ss << '\n';
    for (int i = 0; i < firstCol - 1; i++) {
      ss << " ";
    }
    for (int i = firstCol; i <= lastCol; i++) {
      ss << "^";
    }
    return ss.str();
  }
  void printCurrentLine(int firstCol, int lastCol) {
    err << getCurrentLine(firstCol, lastCol) << '\n';
  }

  unsigned int fillBuffer(char* lexBuf, unsigned int lexBufSize) {
    if (pos >= length) {
      return 0;
    }
    unsigned int num = std::min(length - pos, lexBufSize);
    memcpy(lexBuf, buf + pos, num);
    pos += num;
    return num;
  }

  std::string canonicalFilename(const std::string& f) const;
};

/// Parse `pp.buf` with tree-feller using tree-sitter grammar tables.
/// Syntax errors accumulate in `pp.syntaxErrors`.
void parse_tree_sitter(ParserState& pp);

/// Construct the set literal `{ members }`. When every member is a number literal or a range of
/// number literals (`a..b`, `a..<b`, `a<..b` or `a<..<b`), the result holds its set value directly,
/// marked as braced(); otherwise it holds the members.
Ref<SetLit> make_set_literal(const Location& loc, const std::vector<Expression*>& members);

/// Selects the tree-sitter grammars instead of bison.
/// Temporary: goes away with the bison parser.
extern bool use_tree_sitter_parser;

/// Parse a model. When \a checkGlobalOverrides is set, warn about files that
/// override a global constraint file of the standard library (the last entry of
/// \a includePaths); those should override fzn_<name> instead.
Model* parse(Env& env, const std::vector<std::string>& filenames,
             const std::vector<std::string>& datafiles, const std::string& textModel,
             const std::string& textModelName, const std::vector<std::string>& includePaths,
             bool checkGlobalOverrides, bool isFlatZinc, bool ignoreStdlib, bool parseDocComments,
             bool verbose, std::ostream& err);

Model* parse_from_string(Env& env, const std::string& text, const std::string& filename,
                         const std::vector<std::string>& includePaths, bool isFlatZinc,
                         bool ignoreStdlib, bool parseDocComments, bool verbose, std::ostream& err);

Model* parse_data(Env& env, Model* m, const std::vector<std::string>& datafiles,
                  const std::vector<std::string>& includePaths, bool isFlatZinc, bool ignoreStdlib,
                  bool parseDocComments, bool verbose, std::ostream& err);

}  // namespace MiniZinc
