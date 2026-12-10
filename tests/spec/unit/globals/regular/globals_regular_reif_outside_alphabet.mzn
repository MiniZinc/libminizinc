/***
!Test
solvers: [gecode]
options:
  all_solutions: true
expected: !Result
  status: ALL_SOLUTIONS
  solution: !SolutionSet
  - !Solution
    x: [A, A]
    r: false
  - !Solution
    x: [A, B]
    r: true
  - !Solution
    x: [A, C]
    r: false
  - !Solution
    x: [B, A]
    r: false
  - !Solution
    x: [B, B]
    r: true
  - !Solution
    x: [B, C]
    r: false
  - !Solution
    x: [C, A]
    r: false
  - !Solution
    x: [C, B]
    r: false
  - !Solution
    x: [C, C]
    r: false
***/

include "globals.mzn";
enum V = {A, B, C};
enum Q = {S0, S1};
array[1..2] of var V: x;
var bool: r;
array[Q, A..B] of opt Q: d = [| S0, S1 | S0, S1 |];
constraint r <-> regular(x, d, S0, {S1});
solve satisfy;
output ["\(x) \(r)\n"];
