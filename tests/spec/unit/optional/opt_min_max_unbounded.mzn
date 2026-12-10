/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      4 -2 4 -2 1.5 1.5 1.5 1.5 <>
***/

% min and max of optional variables without a finite bound made an absent
% element impossible
array [1..3] of var opt int: x;
constraint occurs(x[1]) /\ deopt(x[1]) = 4 /\ absent(x[2]) /\ occurs(x[3]) /\ deopt(x[3]) = -2;
% Not part of the output, since Gecode prints the value of the absent element
% (the lower bound of an unbounded float) in a form that cannot be parsed back
array [1..2] of var opt float: f :: no_output;
constraint occurs(f[1]) /\ deopt(f[1]) = 1.5 /\ absent(f[2]);
array [1..2] of var opt int: a;
constraint absent(a[1]) /\ absent(a[2]);

var int: x_max = max(x);
var int: x_min = min(x);
var opt int: x_max_weak = max_weak(x);
var opt int: x_min_weak = min_weak(x);
var float: f_max = max(f);
var float: f_min = min(f);
var opt float: f_max_weak = max_weak(f);
var opt float: f_min_weak = min_weak(f);
var opt int: a_max_weak = max_weak(a);

output ["\(x_max) \(x_min) \(x_max_weak) \(x_min_weak) \(f_max) \(f_min) \(f_max_weak) ",
        "\(f_min_weak) \(a_max_weak)"];
