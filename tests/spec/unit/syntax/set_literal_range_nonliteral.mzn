/***
!Test
solvers: [gecode]
expected: !Error
  type: TypeError
  regex: .*a set literal can only contain ranges if all its members are number literals or ranges of number literals.*
***/

int: n = 3;
set of int: s = {1, n..5};
