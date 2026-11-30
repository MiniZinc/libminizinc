/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
  solution: !Solution
    va: 1
    vb: 1
    vc: 1
    vd: 1
    ve: true
***/

% Regression test for GitHub issue #1119: four or more initial fields of the same type

array[int] of record(0..3: a, 0..3: b, 0..3: c, 0..3: d): T = [(a: 1, b: 1, c: 1, d: 1)];
var 0..3: va;
var 0..3: vb;
var 0..3: vc;
var 0..3: vd;
constraint (a: va, b: vb, c: vc, d: vd) in T;

array[int] of record(0..3: a, 0..3: b, 0..3: c, 0..3: d, bool: e): U =
  [(a: 1, b: 1, c: 1, d: 1, e: true)];
var bool: ve;
constraint (a: va, b: vb, c: vc, d: vd, e: ve) in U;
