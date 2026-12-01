/***
!Test
solvers: [gecode]
options:
  all_solutions: true
expected: !Result
  solution: !SolutionSet
  - !Solution
    x: [null, null]
    y: null
  - !Solution
    x: [false, null]
    y: 1
  - !Solution
    x: [true, null]
    y: 1
  - !Solution
    x: [false, false]
    y: 1
  - !Solution
    x: [true, false]
    y: 1
  - !Solution
    x: [true, true]
    y: 1
  - !Solution
    x: [null, false]
    y: 2
  - !Solution
    x: [null, true]
    y: 2
  - !Solution
    x: [false, true]
    y: 2
***/

include "globals.mzn";

array [1..2] of var opt bool: x;
var opt 1..2: y :: output = arg_max_weak(x);
