/***
!Test
solvers: [gecode]
expected: !Error
  type: TypeError
  message: "initialisation value for `p' has invalid type-inst: expected `tuple()', actual `var tuple()'"
type: compile
***/

% `var tuple()' does not coerce to `tuple()'
var tuple(): t = ();
tuple(): p = t;
