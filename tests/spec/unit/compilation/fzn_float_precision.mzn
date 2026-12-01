/***
--- !Test
type: compile
solvers: [gecode]
expected: !FlatZinc fzn_float_precision.fzn
***/

% Floats in FlatZinc are printed with as many digits as needed to read back as the same value, so
% the upper bound of a half-open range is not rounded up to the excluded value.
var 0.0..<3.0: x;
var (0.1 + 0.2)..1.0: y;
