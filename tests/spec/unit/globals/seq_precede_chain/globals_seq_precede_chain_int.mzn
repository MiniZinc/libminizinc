/***
!Test
solvers: [gecode, chuffed]
options:
  all_solutions: true
expected: !Result
  status: ALL_SOLUTIONS
  solution: !SolutionSet
  - !Solution
    x: [-2, -2]
  - !Solution
    x: [-2, -1]
  - !Solution
    x: [-1, -2]
  - !Solution
    x: [-1, -1]
***/

include "seq_precede_chain.mzn";

array [1..2] of var -2..-1: x;

constraint seq_precede_chain(x);
constraint seq_precede_chain([-1, 1, 0, 2]);
