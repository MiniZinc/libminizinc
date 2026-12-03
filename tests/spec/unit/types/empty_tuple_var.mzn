/***
!Test
solvers: [gecode]
expected: !Result
  status: OPTIMAL_SOLUTION
  solution: !Solution
    _output_item: |-
      ()|()|(1,)|((), 1)|3
***/

% `var tuple()' is distinct from `tuple()': the same single value, but var definedness
var bool: c;
var 0..5: x;
tuple(): p = ();
var tuple(): u = p;  % par coerces to var
var tuple(): t = if c then let { constraint x > 2 } in () else () endif;
tuple(int): q = (1,) ++ t;  % no var fields, so a par tuple
any: r = (t, 1);
constraint c;
solve minimize x;

output [show(p), "|", show(u), "|", show(q), "|", show(r), "|", show(x)];
