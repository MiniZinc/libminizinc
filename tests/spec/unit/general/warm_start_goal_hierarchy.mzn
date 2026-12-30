/***
!Test
solvers: [xpress]
expected: !Result
  solution: !Solution
    x: 10
    y: 0
***/

include "experimental.mzn";

var 0..10: x;
var 0..10: y;

constraint x + y >= 5;

solve :: warm_start([x, y], [0, 5])
      :: goal_hierarchy([int_max_goal(x), int_min_goal(y)])
      satisfy;
