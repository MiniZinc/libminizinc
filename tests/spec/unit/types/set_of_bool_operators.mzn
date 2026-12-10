/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      {false,true} {true} {false} {false} {true} 1
***/

% The set operators failed with an evaluation error on sets of bool
set of bool: s = {true};
set of bool: u = {false, true};
output [show(s union {false}), " ", show(s intersect u), " ", show(u diff s), " ",
        show(u symdiff s), " ", show(s union {}), " ", show(card(u diff s))];
