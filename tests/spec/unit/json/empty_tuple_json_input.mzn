/***
!Test
extra_files:
- empty_tuple_json_input.json
solvers: [gecode]
expected: !Result
  solution: !Solution
    t: []
    v: [1, []]
***/

tuple(): t ::output;
tuple(int, tuple()): v ::output;
