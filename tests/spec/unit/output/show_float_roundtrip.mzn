/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    _output_item: |-
      0.30000000000000004 0.3333333333333333 0.1 2.0 1e+300 2.9999999999999996
***/

% show prints floats with as many digits as needed to read back as the same value
output [show(0.1 + 0.2), " ", show(1.0 / 3.0), " ", show(0.1), " ", show(2.0), " ", show(1e300),
        " ", show(2.9999999999999996)];
