/***
!Test
solvers: [gecode]
expected: !Error
  type: TypeError
  regex: .*set literals cannot contain sets.*
***/

% A set literal in braces is not a range, even though both become set values when parsed.
set of int: s = {{1, 2}, 3..5};
