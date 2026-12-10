/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
***/

include "seq_precede_chain.mzn";

array [1..0] of var int: empty_ints;
array [1..0] of var set of int: empty_sets;
array [1..2] of var set of {}: empty_domain;
array [1..4] of var set of -1..2: mixed = [{}, {-1, 1}, {}, {2}];

constraint seq_precede_chain(empty_ints);
constraint seq_precede_chain(empty_sets);
constraint seq_precede_chain(empty_domain);
constraint seq_precede_chain(mixed);
