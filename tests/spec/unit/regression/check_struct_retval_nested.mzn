/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    n: 1
***/

% Regression test for GitHub #1122
% Checking the type-inst of a nested struct return value used to read freed tuple elements
function array[int] of tuple(int, array[int] of tuple(1..2, int)): f() =
    [(2, [(k, k) | k in 1 .. 2])];

int: n :: add_to_output = length(f());
