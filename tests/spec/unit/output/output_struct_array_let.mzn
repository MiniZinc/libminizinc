/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    x: [[false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0], [false, 0]]
    y: [{a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}, {a: false, c: 0}]
***/

% The arrays are defined by a let, so the output model reads them from flat arrays with a different
% name. The type of the flat arrays lost the tuple or record type of their elements (crash).
array [int] of tuple(var bool, var int): x :: output =
  let { int: k = 1 } in [let { var bool: b; var 0..3: v } in (b, v) | i in 1..11];
array [int] of record(var bool: a, var int: c): y :: output =
  let { int: k = 1 } in [let { var bool: b; var 0..3: v } in (a: b, c: v) | i in 1..11];
solve satisfy;
