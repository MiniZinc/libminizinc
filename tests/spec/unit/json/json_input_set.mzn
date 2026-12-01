/***
!Test
extra_files:
- json_input_set.json
expected: !Result
  solution: !Solution
    _output_item: 'x = {1..4,6,9..11}, y = {1.0,2.0..4.0,6.0,9.0..11.0}'
***/

set of int: x;
set of float: y;

output ["x = \(x), y = \(y)"];