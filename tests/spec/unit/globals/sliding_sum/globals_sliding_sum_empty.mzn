/***
!Test
solvers: [gecode, chuffed]
expected: !Result
  status: SATISFIED
***/

include "sliding_sum.mzn";

constraint sliding_sum(1, 2, 2, []);
