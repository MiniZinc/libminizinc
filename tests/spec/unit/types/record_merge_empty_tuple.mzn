/***
!Test
solvers: [gecode]
expected: !Result
  status: OPTIMAL_SOLUTION
  solution: !Solution
    _output_item: |-
      (a: 1)|(a: 1, b: 2)|(a: 3)|(a: 4)|2|3
***/

% The empty tuple is the identity of record merging, for values and for type expressions
any: p = (a: 1) ++ ();
any: q = () ++ (a: 1) ++ (b: 2);
type R = record(int: a);
R ++ tuple(): s = (a: 3);
tuple() ++ record(int: a): t = (a: 4);

% A var tuple() operand keeps its definedness: the access is only defined for i in 1..3
array[1..3] of tuple(): arr = [(), (), ()];
var 0..5: i;
var 0..3: x;
var bool: b;
constraint b \/ ((a: x) ++ arr[i]).a = 2;
constraint not b;
solve maximize i;

output [show(p), "|", show(q), "|", show(s), "|", show(t), "|", show(x), "|", show(i)];
