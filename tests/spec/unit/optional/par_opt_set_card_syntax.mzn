/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    x: !!set {1, 2}
    y: null
    z: !!set {2, 3}
***/

% A cardinality bound on a par opt set was a syntax error, with or without par
opt set(2..3) of 1..3: x :: output = {1, 2};
opt set(2..3) of 1..3: y :: output = <>;
par opt set(2..3) of 1..3: z :: output = {2, 3};
