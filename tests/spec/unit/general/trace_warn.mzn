/***
--- !Test
solvers: [gecode]
options:
  -Werror: true
expected: !Error
  type: MiniZincError
--- !Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    x: 3
***/

% trace_warn reports its message as a compiler warning, which -Werror turns into an error.
% Without -Werror, the model is compiled and solved as usual.
function int: checked(int: v) =
  if v <= 3 then v else let { constraint trace_warn("bounds", "value \(v) is out of range") } in 3 endif;
var 1..checked(5): x;
solve maximize x;
