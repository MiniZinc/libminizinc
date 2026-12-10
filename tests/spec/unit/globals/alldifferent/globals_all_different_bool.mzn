/***
!Test
solvers: [gecode]
options:
  all_solutions: true
expected: !Result
  status: ALL_SOLUTIONS
  solution: !SolutionSet
  - !Solution
    q: false
    r: true
  - !Solution
    q: true
    r: false
***/

include "all_different.mzn";

var bool: q;
var bool: r;
constraint all_different([q, r]);

solve satisfy;
