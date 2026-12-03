/***
!Test
solvers: [gecode]
expected: !Result
  status: OPTIMAL_SOLUTION
  solution: !Solution
    b: false
    i: 3
***/

% A struct comparison in a non-root context must take into account whether its operands are
% defined (an array access with a variable index used to be treated as always defined)
array[1..3] of tuple(int): a = [(1,), (2,), (1,)];
var 0..5: i;
var bool: b;
constraint b \/ a[i] = (1,);
constraint not b;
solve maximize i;
