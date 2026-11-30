/***
--- !Test
type: compile
solvers: [chuffed]
expected: !FlatZinc blackbox_ann_params.fzn
***/

% The arguments of a source annotation can name top-level parameters. The
% compiler must evaluate them, also if a propagator is used more than once.

include "experimental/blackbox.mzn";

string: s = "a" ++ "b";
array[1..2] of int: d = [3, 4];
list of string: t = [show(d[1])];
set of int: S = {1, 2};
int: n = 2;
set of int: R = 1..n;

array[1..2] of var 1..10: x;

predicate foo(list of var int: xs) ::minizinc_bounds_propagator
  ::blackbox_exec("bounds.py", [s] ++ t ++ [show(a) | a in S]);
predicate bar(list of var int: xs) ::minizinc_value_propagator
  ::blackbox_dll("bb.so", [show(a) | a in R]);

constraint foo(x);
constraint foo([x[2], x[1]]);
constraint bar(x);

solve satisfy;
