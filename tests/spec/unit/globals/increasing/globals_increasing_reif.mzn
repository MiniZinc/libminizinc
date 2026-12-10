/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    ordered: [true, true, true, true]
***/
include "increasing.mzn";

array [1..0] of var bool: bools;
array [1..0] of var 0..2: ints;
array [1..0] of var 0.0..2.0: floats;
array [1..0] of var set of 0..2: sets;

array [1..4] of var bool: ordered;
constraint ordered = [
  increasing(bools),
  increasing(ints),
  increasing(floats),
  increasing(sets),
];
