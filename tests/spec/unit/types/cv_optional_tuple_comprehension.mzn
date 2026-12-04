/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
***/

array[1..2] of var 1..2: x;
array[int] of opt tuple(int): trailing =
  [if i = 1 then (7,) else <> endif | i in 1..length(x)];
array[int] of opt tuple(int): leading =
  [if i = 1 then <> else (7,) endif | i in 1..length(x)];

constraint assert(absent(trailing[2]) /\ deopt(trailing[1]).1 = 7, "wrong trailing elements");
constraint assert(absent(leading[1]) /\ deopt(leading[2]).1 = 7, "wrong leading elements");
solve satisfy;
