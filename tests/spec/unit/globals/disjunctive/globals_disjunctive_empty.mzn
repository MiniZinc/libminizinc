/***
!Test
solvers: [gecode, chuffed]
expected: !Result
  status: SATISFIED
***/

include "disjunctive.mzn";

constraint disjunctive([], []);
