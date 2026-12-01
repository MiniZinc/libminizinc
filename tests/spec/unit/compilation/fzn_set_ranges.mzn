/***
--- !Test
type: compile
solvers: [gecode]
options:
  --fzn-set-ranges: true
expected: !FlatZinc fzn_set_ranges.fzn
--- !Test
type: compile
solvers: [gecode]
expected: !FlatZinc fzn_set_ranges_elements.fzn
***/

% With --fzn-set-ranges (or "supportsFznSetRanges" in the solver configuration), set literals in
% the FlatZinc contain ranges. Otherwise they list all elements.
var {1, 3..8, 20..22}: x;
var set of {1, 3..8, 20..22}: y;
constraint card(y) = 2;
