/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      (1..3,) ({A, B, C}, 0..1) (1..2, 1..1, 2..3) (1..1, 1..1, 1..1, 1..2)
      (1..1, 1..1, 1..1, 1..1, 1..2) (1..1, 1..1, 1..1, 1..1, 1..1, {A, B, C})
      (1..2,) (3..5,) (0..1,) (1..4,)
      (1..2,) (1..2,) (1..2,) (1..2,) (1..2,) (1..2,) (1..2,) (1..2,)
      (1..2, {A, B, C}) (1..1, 1..2, 1..1, {A, B, C}) {A, B, C}
***/

% index_sets returns the index sets of an array of any dimension (up to 6) and element type
enum E = {A, B, C};
array [1..3] of int: a1 = [1, 2, 3];
array [E, 0..1] of int: a2 = array2d(E, 0..1, [i | i in 1..6]);
array [1..2, 1..1, 2..3] of int: a3 = array3d(1..2, 1..1, 2..3, [i | i in 1..4]);
array [1..1, 1..1, 1..1, 1..2] of float: a4 = array4d(1..1, 1..1, 1..1, 1..2, [1.0, 2.0]);
array [1..1, 1..1, 1..1, 1..1, 1..2] of string: a5 = array5d(1..1, 1..1, 1..1, 1..1, 1..2, ["a", "b"]);
array [1..1, 1..1, 1..1, 1..1, 1..1, E] of bool: a6 = array6d(1..1, 1..1, 1..1, 1..1, 1..1, E, [true, false, true]);
array [int] of int: l = [5, 6];

array [1..2] of var opt 0..3: voi;
array [1..2] of var opt set of 1..3: vos;
array [1..2] of opt tuple(int, bool): ot = [(1, true), <>];
array [1..2] of record(int: a, string: s): pr = [(a: 1, s: "x"), (a: 2, s: "y")];
array [1..2] of record(var 0..1: a, var opt 0..1: o): vr;
array [1..2] of tuple(int, record(var 0..1: x, opt bool: y)): mixed = [(1, (x: voi[1] default 0 mod 2, y: <>)), (2, (x: 0, y: true))];
array [1..2] of ann: an = [promise_total, no_output];
array [1..2, E] of tuple(var 0..1, tuple(var set of 1..2, array [1..2] of var bool)): vt2;
array [1..1, 1..2, 1..1, E] of record(var 0..1: a, var set of 1..2: s): vr4;

% Index sets can be used in declarations and in functions that are flattened
array [index_sets(vt2).2] of var 0..1: byE;
function var int: dims2(array [$$X, $$Y] of any $T: x) = let { any: s = index_sets(x) } in card(s.1) * 10 + card(s.2);
constraint dims2(vt2) = 23;

output [
  show(index_sets(a1)), " ", show(index_sets(a2)), " ", show(index_sets(a3)), " ", show(index_sets(a4)), "\n",
  show(index_sets(a5)), " ", show(index_sets(a6)), "\n",
  show(index_sets(l)), " ", show(index_sets([i: i | i in 3..5])), " ", show(index_sets(a2[A, ..])), " ",
  show(index_sets(l ++ l)), "\n",
  show(index_sets(voi)), " ", show(index_sets(vos)), " ", show(index_sets(ot)), " ", show(index_sets(pr)), " ",
  show(index_sets(vr)), " ", show(index_sets(mixed)), " ", show(index_sets(an)), " ",
  show(index_sets([vt2[i, A] | i in 1..2])), "\n",
  show(index_sets(vt2)), " ", show(index_sets(vr4)), " ", show(index_set(byE))
];
