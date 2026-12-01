/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#pragma once

#include <minizinc/flattener.hh>
#include <minizinc/solver.hh>

namespace MiniZinc {

class FZNSolverOptions : public SolverInstanceBase::Options {
public:
  std::string fznSolver;
  std::string backend;
  std::vector<std::string> fznFlags;
  int numSols = 1;
  std::string parallel;
  int solverTimeLimitMilliseconds = 0;
  int cleanupTimeLimitMilliseconds = 1000;
  bool fznSigint = false;
  /// Number of (optimal) solutions to output
  bool numOptimal = true;
  bool allOptimal = false;

  bool fznNeedsPaths = false;
  /// Whether the solver accepts ranges in FlatZinc set literals
  bool fznSetRanges = false;
  bool fznOutputPassthrough = false;

  /// Interactive solver: share the user's terminal stdin with the solver and
  /// scan its stdout for solution blocks delimited by the markers below, which
  /// are routed through solns2out; all other output is echoed verbatim.
  bool interactive = false;
  std::string interactiveBegin = "%%%mzn-sol-begin";
  std::string interactiveEnd = "%%%mzn-sol-end";

  /// Whether solver accepts input in traditional FlatZinc or JSON
  enum FZNFormat { FF_FZN, FF_JSON };
  FZNFormat fznFormat = FF_FZN;

  bool supportsA = false;
  bool supportsN = false;
  bool supportsF = false;
  bool supportsP = false;
  bool supportsS = false;
  bool supportsR = false;
  bool supportsV = false;
  bool supportsT = false;
  bool supportsI = false;
  bool supportsNO = false;
  bool supportsAO = false;
  bool supportsCpprofiler = false;
  std::vector<MZNFZNSolverFlag> fznSolverFlags;
};

class FZNSolverInstance : public SolverInstanceBase {
private:
  std::string _fznSolver;

protected:
  Model* _fzn;
  Model* _ozn;

public:
  FZNSolverInstance(Env& env, std::ostream& log, SolverInstanceBase::Options* opt);

  ~FZNSolverInstance() override;

  Status next() override { return SolverInstance::ERROR; }

  Status solve() override;

  void processFlatZinc() override;

  void resetSolver() override;

protected:
  static Ref<Expression> getSolutionValue(Id* id);
};

class FZNSolverFactory : public SolverFactory {
protected:
  SolverInstanceBase* doCreateSI(Env& env, std::ostream& log,
                                 SolverInstanceBase::Options* opt) override;

public:
  FZNSolverFactory();
  SolverInstanceBase::Options* createOptions() override;
  std::string getDescription(SolverInstanceBase::Options* opt = nullptr) override;
  std::string getVersion(SolverInstanceBase::Options* opt = nullptr) override;
  std::string getId() override;
  bool processOption(SolverInstanceBase::Options* opt, int& i, std::vector<std::string>& argv,
                     const std::string& workingDir = std::string()) override;
  void printHelp(std::ostream& os) override;
  static void setAcceptedFlags(SolverInstanceBase::Options* opt,
                               const std::vector<MZNFZNSolverFlag>& flags,
                               const SolverConfig::InputType& inputType);
};

}  // namespace MiniZinc
