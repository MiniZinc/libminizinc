/***
!Test
solvers: [gecode, chuffed]
expected: !Result
  solution: !Solution
    b: true
***/

include "sliding_sum.mzn";

var bool: b ::output = sliding_sum(1, 2, 2, []);
