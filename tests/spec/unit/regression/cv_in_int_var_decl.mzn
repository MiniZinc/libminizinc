/***
!Test
solvers: [gecode]
expected: !Result
  status: SATISFIED
***/

% Check that the cv flag is correctly set for lo and propated to the let
% If not, then the lb will return -infinity as the unflattened let will be passed to lb
any: y = let {
  int: lo = lb(let { var 1..3: x :: promise_total; } in x);
  constraint assert(lo == 1, "lb of x should be 1");
} in 1;
