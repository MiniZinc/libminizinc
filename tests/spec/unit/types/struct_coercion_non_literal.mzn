/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      (2.0,) [(1.0,), (2.0,)] (4.0,) (a: 1, b: 2.0) (a: 1, b: 2.0) (2.0, 3.0)
***/

% A tuple or record that is not a literal was not coerced to a type with float fields
tuple(int): i = (2,);
tuple(float): t = i;
array [1..2] of tuple(int): ai = [(1,), (2,)];
array [1..2] of tuple(float): af = ai;
function tuple(float): f(tuple(float): x) = x;
tuple(float): fr = f((4,) ++ ());
record(int: a, float: b): m1 = (a: 1) ++ (b: 2);
record(int: a, float: b): m2 = let { record(int: b): r = (b: 2) } in (a: 1, b: r.b);
var 2..2: v;
tuple(var int, int): vi = (v, 3);
tuple(var float, float): vf = vi;
output ["\(t) \(af) \(fr) \(m1) \(m2) \(vf)"];
