/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      [3, <>, 3, 3] [1..2, <>, 1..2] [2, <>, 3] [1..1, <>, 2..2] [-7, <>, -7]
***/

% Test the all_equal global constraint on optional integers and optional sets.

include "all_equal.mzn";

array [1..4] of var opt 1..5: x;
array [1..3] of var opt set of 1..3: s;
array [1..3] of var opt 2..3: y;
array [1..3] of var opt set of 1..2: t;
array [1..3] of var opt int: u;

constraint all_equal([<>, <>]);
constraint all_equal([1, <>, 1]);
constraint not all_equal([1, <>, 2]);
constraint all_equal([{1}, <>, {1}]);
constraint not all_equal([{1}, <>, {2}]);

constraint all_equal(x);
constraint deopt(x[1]) = 3 /\ occurs(x[1]) /\ absent(x[2]) /\ occurs(x[3]) /\ occurs(x[4]);

constraint all_equal(s);
constraint deopt(s[1]) = {1, 2} /\ occurs(s[1]) /\ absent(s[2]) /\ occurs(s[3]);

constraint not all_equal(y);
constraint deopt(y[1]) = 2 /\ occurs(y[1]) /\ absent(y[2]);

constraint not all_equal(t);
constraint deopt(t[1]) = {1} /\ occurs(t[1]) /\ absent(t[2]) /\ card(deopt(t[3])) = 1;

constraint all_equal(u);
constraint deopt(u[1]) = -7 /\ occurs(u[1]) /\ absent(u[2]) /\ occurs(u[3]);

output ["\(x) \(s) \(y) \(t) \(u)"];
