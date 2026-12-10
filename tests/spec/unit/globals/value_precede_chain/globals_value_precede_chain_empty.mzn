/***
!Test
solvers: [gecode, chuffed]
expected: !Result
  status: SATISFIED
***/

include "value_precede_chain.mzn";

array [1..1] of var 0..3: ints;
array [1..1] of var opt 0..3: opts;
array [1..1] of var set of 0..3: sets;

constraint value_precede_chain([1, 2], ints[1..0]);
constraint value_precede_chain([3, 2], opts[1..0]);
constraint value_precede_chain([1, 2], sets[1..0]);

constraint value_precede_chain([], ints);
constraint value_precede_chain([], opts);
constraint value_precede_chain([], sets);
