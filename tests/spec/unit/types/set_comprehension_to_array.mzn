/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      6 [2.0]
***/

% A set comprehension passed for an array parameter was not coerced to an array
function array [int] of $X: g($X: x, array [$T] of $X: y) = [z | z in array1d(y) where z = x];
output ["\(sum({i | i in 1..3})) \(g(2.0, {i | i in 1..3}))"];
