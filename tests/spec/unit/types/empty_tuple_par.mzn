/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
  solution: !Solution
    _output_item: |-
      ()|((),)|(1, ())|[(), ()]|(1,)|true|<>|()
***/

% The empty tuple: type `tuple()', single value `()'
tuple(): t = ();
tuple(tuple()): u = ((),);
tuple(int, tuple()): v = (1, ());
array[1..2] of tuple(): a = [(), ()];
tuple(int): w = (1,) ++ () ++ ();
bool: cmp = (() = ()) /\ (() <= ()) /\ not (() < ()) /\ not (() != ());
opt tuple(): o1 = <>;
opt tuple(): o2 = ();

output [
  show(t), "|", show(u), "|", show(v), "|", show(a), "|", show(w), "|", show(cmp), "|",
  show(o1), "|", show(o2),
];
