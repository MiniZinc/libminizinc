/***
!Test
solvers: [gecode]
extra_files:
- set_literal_ranges.dzn
expected: !Result
  solution: !Solution
    _output_item: |-
      {1,3..1000,50000..50100}
      {1..5,10,11,21,22,31,32}
      {-infinity..3,5,6}
      1..3 {}
      {0.0..<0.5,1.0,2.0..3.0}
      {1.0,2.5} {1.5} {0.0<..<1.0}
      {0.0..<1.0,2.0<..3.0}
      {1.0<..<2.0} false false true
      {1,4..6,10..12} [{1.5,2.0..<3.0}, {}]
***/

% Set literals may contain ranges if all members are number literals or ranges of number literals.
% Ranges of three or more integers are printed as ranges.
set of int: a = {1, 3..1000, 50000..50100};
set of int: b = {5, 1..3, 2..4, 10..<12, 20<..22, 30<..<33, 7..6};
set of int: c = {-infinity..3, 5, 6};
set of int: d = {3, 1, 2, 2};
set of int: e = {5..1};
set of float: f = {1.0, 2.0..3.0, 0.0..<0.5};
set of float: g = {1, 2.5};
set of float: h = {1.5};
set of float: i = {0.0<..<1.0};
set of float: j = 0.0..3.0 diff 1.0..2.0;
set of float: k = 1.0<..<2.0;
set of int: s;
array [1..2] of set of float: t;
output [
  "\(a)\n\(b)\n\(c)\n\(d) \(e)\n\(f)\n\(g) \(h) \(i)\n\(j)\n",
  "\(k) \(1.0 in k) \(2.0 in k) \(1.5 in k)\n",
  "\(s) \(t)",
];
