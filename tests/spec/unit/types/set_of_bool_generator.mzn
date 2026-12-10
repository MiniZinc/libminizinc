/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      [false, true] {false} true
***/

% A set of bool was rejected as a generator expression
set of bool: s = {false, true};
output ["\([b | b in s]) \({not b | b in s where b}) \(forall (b in s) (b \/ not b))"];
