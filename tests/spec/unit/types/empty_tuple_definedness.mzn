/***
!Test
solvers: [gecode]
expected: !Result
  status: OPTIMAL_SOLUTION
  solution: !Solution
    i1: 3
    i2: 3
    i3: 0
    b5: false
***/

% An access to an array of empty tuples is only defined if the index is in the index set,
% even though there are no fields to access
array[1..3] of tuple(): a = [(), (), ()];

var 0..5: i1;
var tuple(): y = a[i1];

var 0..5: i2;
var bool: b2;
constraint b2 \/ a[i2] <= ();
constraint not b2;

var 0..5: i3;
constraint not (a[i3] = ());

var 0..5: i5;
var bool: b5;
constraint b5 <-> a[i5] < ();

solve maximize i1 + i2 - i3 + bool2int(b5);
