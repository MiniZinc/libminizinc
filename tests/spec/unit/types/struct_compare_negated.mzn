/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
  solution: !Solution
    x: 3
    y: 3
***/

% A negated lexicographic struct comparison (used to be negated twice, giving no solutions or a
% flattening error)
var 0..3: x;
var 0..3: y;
constraint not ((x,) < (y,));
constraint y = 3;
constraint x >= y;
