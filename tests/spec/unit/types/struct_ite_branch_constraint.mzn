/***
!Test
solvers: [gecode]
expected: !Result
  status: OPTIMAL_SOLUTION
  solution: !Solution
    c: true
    x: 3
***/

% The constraint in the `let' of a branch of a struct if-then-else with a var condition must hold
% when the branch is selected (it used to be dropped)
var bool: c;
var 0..3: x;
var tuple(var 0..5): t = if c then let { constraint x > 2 } in (1,) else (1,) endif;
constraint c;
solve minimize x;
