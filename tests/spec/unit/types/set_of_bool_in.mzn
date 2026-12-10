/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      true false true false true
***/

% There was no overload of in for a bool and a set of bool
set of bool: s = {true};
opt bool: o = <>;
var bool: v;
var bool: w;
constraint not (v in s);
constraint w xor (v in {});
output ["\(true in s) \(false in s) \(o in s) \(v) \(w)"];
