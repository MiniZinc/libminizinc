/***
--- !Test
solvers: [gecode]
options:
  -G: std
  -D: width = 0; rows = 1;
expected: !Result
  status: SATISFIED
--- !Test
solvers: [gecode]
options:
  -G: std
  -D: width = 0; rows = 0;
expected: !Result
  status: UNSATISFIABLE
--- !Test
solvers: [gecode]
options:
  -G: std
  -D: width = 1; rows = 0;
expected: !Result
  status: UNSATISFIABLE
***/

include "table.mzn";

int: width;
int: rows;
array [1..width] of var 1..2: xs;
array [1..rows, 1..width] of int: tuples = array2d(1..rows, 1..width, []);

constraint table(xs, tuples);
