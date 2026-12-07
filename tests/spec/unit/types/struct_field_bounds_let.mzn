/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    t_int: [1, 2]
    rec_int: [3, 5]
    rec_float: [1.0, 2.0]
    rec_set: !!set {1, 2, 3}
    array_elem: [3, 5]
    param: [3, 5]
***/

% The bounds of a var field of a tuple or record were unknown (and for float
% and set fields crashed) when computed in a par declaration of a let, which
% is evaluated without flattening the field access.
var 1..2: r;
var 3..5: q;
var 1.0..2.0: f;
var set of 1..3: s;
tuple(var int, var int): t = (r, 2);
record(tuple(var int, var int): p, var float: f, var set of int: s): rec = (p: (r, q), f: f, s: s);
array [1..2] of var tuple(var int, var int): a = [(r, q), (q, r)];

function array [int] of int: first_bounds(tuple(var int, var int): idx) =
  let { int: l = lb(idx.1); int: u = ub(idx.1) } in [l, u];

array [int] of var int: t_int :: output = let { int: l = lb(t.1); int: u = ub(t.1) } in [l, u];
array [int] of var int: rec_int :: output =
  let { int: l = lb(rec.p.2); int: u = ub(rec.p.2) } in [l, u];
array [int] of var float: rec_float :: output =
  let { float: l = lb(rec.f); float: u = ub(rec.f) } in [l, u];
var set of int: rec_set :: output = let { set of int: u = ub(rec.s) } in u;
array [int] of var int: array_elem :: output =
  let { int: l = lb(a[2].1); int: u = ub(a[2].1) } in [l, u];
array [int] of var int: param :: output = first_bounds((q, r));
