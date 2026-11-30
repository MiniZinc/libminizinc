/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    d: 1
    j: true
***/

% Regression test for #1124: the optimiser unifies `c` with `h` and redirects
% the identifier of `c` while the item of `c` is still in an occurrence set.
% The set was ordered by the resolved name, so the redirect broke its order,
% an erase missed the item of `f`, and the optimiser later read that item.

var 0..3: d;
var bool: a = i \/ j;
var bool: b = c /\ g;
var bool: c = (d = 2);
var bool: e = (d = 3);
var 0..1: f = bool2int(h);
var bool: g;
var bool: h = (d = 2);
var bool: i = e /\ c;
var bool: j;
var bool: k = (d = 1);
constraint a;
constraint a = k;
constraint b = c;
