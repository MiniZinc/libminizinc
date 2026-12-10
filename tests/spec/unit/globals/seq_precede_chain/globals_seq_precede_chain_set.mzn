/***
!Test
solvers: [gecode]
options:
  all_solutions: true
expected: !Result
  status: ALL_SOLUTIONS
  solution: !SolutionSet
  - !Solution
    x: [!!set {}, !!set {}]
  - !Solution
    x: [!!set {}, !!set {-1}]
  - !Solution
    x: [!!set {-1}, !!set {}]
  - !Solution
    x: [!!set {-1}, !!set {-1}]
***/

include "seq_precede_chain.mzn";

array [1..2] of var set of -1..-1: x;

constraint seq_precede_chain(x);
