/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    x: 0
***/

function bool: check(
    tuple(var int): t,
) =
    let {
        int: lo = lb(t.1);
        int: hi = ub(t.1);
        constraint assert(lo..hi = 0..3, "expected 0..3, got " ++ show(lo..hi));
    } in true;
var 0..3: x;
constraint check((x,));
solve minimize x;
