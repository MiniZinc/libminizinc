/***
!Test
solvers: [gecode]
expected: !Result
  solution: !Solution
    y: [1, 1]
    s: 2
    s_let: 2
    s_record: 2
    s_nested: 2
    s_cv: 2
***/

% A flattened comprehension of tuples or records with a var field made every
% field var: [(y[k], 3) | k in 1..2] became an array of tuple(var int, var int).
% Re-matching a call on that type found no overload ("undeclared function or
% predicate"), or silently called an overload for the all-var type.
array [1..2] of var 1..2: y;

function int: f(array [int] of tuple(var int, int): x) = length(x);
int: s :: output = f([(y[k], 3) | k in 1..2]);
int: s_let :: output =
  let { array [int] of tuple(var int, int): a = [(y[k], 3) | k in 1..2] } in f(a);

function int: h(array [int] of record(var int: a, int: b): x) = length(x);
int: s_record :: output = h([(a: y[k], b: k) | k in 1..2]);

function int: n(array [int] of tuple(tuple(var int, int), int): x) = length(x);
int: s_nested :: output = n([((y[k], 3), k) | k in 1..2]);

var int: s_cv :: output;
constraint let { int: c = f([(y[k] + 0, k) | k in 1..2]) } in s_cv = c;

% The overload for the declared type must be chosen, not the all-var one
predicate p(array [int] of tuple(var int, int): x) = x[1].1 = 1 /\ x[2].1 = 1;
predicate p(array [int] of tuple(var int, var int): x) = x[1].1 = 2 /\ x[2].1 = 2;
constraint p([(y[k], 3) | k in 1..2]);
