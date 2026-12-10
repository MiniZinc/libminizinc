/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      [false, true] true [true]
***/

% A set of bool could not be coerced to an array
set of bool: s = {false, true};
function array [int] of $X: g($X: x, array [$T] of $X: y) = [z | z in array1d(y) where z = x];
output ["\(set2array(s)) \(exists(s)) \(g(true, s))"];
