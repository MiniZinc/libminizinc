/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      true false true false {true} true false [true, true]
***/

% min and max of Booleans failed with a missing builtin or returned var int,
% and the bounds of a var bool or a set of bool were integers
var bool: v;
var bool: w;
constraint max(v, w);
constraint not min(v, w);
bool: u = ub(v);
bool: l = lb(v);
array [int] of bool: ua = ub([v, w]);
set of bool: s = ub({true});
output ["\(max([true, false])) \(min([true, false])) \(max(true, false)) \(min(true, false)) ",
        "\(s) \(u) \(l) \(ua)"];
