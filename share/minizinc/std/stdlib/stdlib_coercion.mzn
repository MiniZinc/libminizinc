/***
  @groupdef stdlib.builtins.coercion Coercions

  These functions implement coercions, or channeling, between different types.
*/

/** @group stdlib.builtins.coercion Return \( \lceil{ \a x} \rceil \) */
function int: ceil(float: x);
/** @group stdlib.builtins.coercion Return \( \lfloor{ \a x} \rfloor \) */
function int: floor(float: x);
/** @group stdlib.builtins.coercion Return \a x rounded to nearest integer */
function int: round(float: x);

/** @group stdlib.builtins.coercion Return \( \lceil{ \a x} \rceil \) */
function var int: ceil(
  var float: x,
)
  :: promise_total =
  let {
    var ceil(lb(x))..ceil(ub(x)): r;
    constraint float_ceil(x, r);
  } in r;

/** @group stdlib.builtins.coercion Return \( \lfloor{ \a x} \rfloor \) */
function var int: floor(
  var float: x,
)
  :: promise_total =
  let {
    var floor(lb(x))..floor(ub(x)): r;
    constraint float_floor(x, r);
  } in r;

/** @group stdlib.builtins.coercion Return \a x rounded to nearest integer */
function var int: round(
  var float: x,
)
  :: promise_total =
  let {
    var floor(lb(x))..ceil(ub(x)): r;
    constraint float_round(x, r);
  } in r;

/** @group stdlib.builtins.coercion Return Boolean \a x coerced to an integer  */
function int: bool2int(bool: x);

/** @group stdlib.builtins.coercion Return Boolean \a x coerced to an integer  */
function opt int: bool2int(opt bool: x) = if occurs(x) then bool2int(deopt(x)) else <> endif;

/** @group stdlib.builtins.coercion Return optional 0/1 integer that is absent iff \a x
  is absent, and 1 iff \a x occurs and is true. */
function var opt int: bool2int(
  var opt bool: x,
)
  :: promise_total =
  let {
    var opt 0..1: xi;
    constraint absent(xi) = absent(x);
    constraint deopt(xi) = bool2int(deopt(x));
  } in xi;

/** @group stdlib.builtins.coercion Return Boolean \a x coerced to a float  */
function float: bool2float(bool: x) = if x then 1.0 else 0.0 endif;
/** @group stdlib.builtins.coercion Return Boolean \a x coerced to a float  */
function opt float: bool2float(opt bool: x) = if occurs(x) then bool2float(deopt(x)) else <> endif;

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of floats  */
function array [$T] of float: bool2float(array [$T] of bool: x) :: promise_total =
  let {
    array [int] of bool: xx = array1d(x);
  } in arrayXd(x, [bool2float(xx[i]) | i in index_set(xx)]);
/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of floats  */
function array [$T] of var float: bool2float(array [$T] of var bool: x) :: promise_total =
  let {
    array [int] of var bool: xx = array1d(x);
  } in arrayXd(x, [bool2float(xx[i]) | i in index_set(xx)]);
/** @group stdlib.builtins.coercion Return Boolean \a x coerced to an integer  */
function var int: bool2int(var bool: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of integers  */
function array [$T] of var int: bool2int(array [$T] of var bool: x);
/** @group stdlib.builtins.coercion Return Boolean \a x coerced to a float  */
function var float: bool2float(var bool: x) = int2float(bool2int(x));
/** @group stdlib.builtins.coercion Return integer \a x coerced to a float  */
function float: int2float(int: x);
/** @group stdlib.builtins.coercion Return integer \a x coerced to a float  */
function opt float: int2float(opt int: x) = if occurs(x) then int2float(deopt(x)) else <> endif;
/** @group stdlib.builtins.coercion Return integer \a x coerced to a float  */
function var float: int2float(var int: x) :: promise_total :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return set of integers \a x coerced to a set of floats  */
function set of float: int2float(set of int: x);
/** @group stdlib.builtins.coercion Return set of integers \a x coerced to a set of floats  */
function opt set of float: int2float(opt set of int: x) =
  if occurs(x) then int2float(deopt(x)) else <> endif;

/** @group stdlib.builtins.coercion Return optional 0/1 float that is absent iff \a x
  is absent, and 1 iff \a x occurs and is true. */
function var opt float: bool2float(
  var opt bool: x,
)
  :: promise_total =
  let {
    var opt 0.0..1.0: xi;
    constraint absent(xi) = absent(x);
    constraint deopt(xi) = bool2float(deopt(x));
  } in xi;
/** @group stdlib.builtins.coercion Return optional 0/1 integer that is absent iff \a x
  is absent, and 1 iff \a x occurs and is true. */
function var opt float: int2float(var opt int: x) :: promise_total =
  let {
    var opt int2float(lb(x))..int2float(ub(x)): xi;
    constraint absent(xi) = absent(x);
    constraint deopt(xi) = int2float(deopt(x));
  } in xi;

function set of int: bool2int(set of bool: b) =
  if b = {false, true} then
    {0, 1}
  elseif b = {false} then
    {0}
  elseif b = {true} then
    {1}
  else
    {}
  endif;

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of integers  */
function array [$T] of int: bool2int(array [$T] of bool: x) :: promise_total =
  let {
    array [int] of bool: xx = array1d(x);
  } in arrayXd(x, [bool2int(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of sets of Booleans \a x coerced to an array of sets of integers  */
function array [$T] of set of int: bool2int(array [$T] of set of bool: x) :: promise_total =
  let {
    array [int] of set of bool: xx = array1d(x);
  } in arrayXd(x, [bool2int(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of integers  */
function array [$T] of var int: bool2int(array [$T] of var bool: x) :: promise_total =
  let {
    array [int] of var bool: xx = array1d(x);
  } in arrayXd(x, [bool2int(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of integers  */
function array [$T] of opt int: bool2int(array [$T] of opt bool: x) =
  let {
    array [int] of opt bool: xx = array1d(x);
  } in arrayXd(x, [bool2int(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of integers  */
function array [$T] of var opt int: bool2int(array [$T] of var opt bool: x) :: promise_total =
  let {
    array [int] of var opt bool: xx = array1d(x);
  } in arrayXd(x, [bool2int(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of floats  */
function array [$T] of opt float: bool2float(array [$T] of opt bool: x) =
  let {
    array [int] of opt bool: xx = array1d(x);
  } in arrayXd(x, [bool2float(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of Booleans \a x coerced to an array of floats  */
function array [$T] of var opt float: bool2float(array [$T] of var opt bool: x) :: promise_total =
  let {
    array [int] of var opt bool: xx = array1d(x);
  } in arrayXd(x, [bool2float(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of integers \a x coerced to an array of floats  */
function array [$T] of float: int2float(array [$T] of int: x) :: promise_total =
  let {
    array [int] of int: xx = array1d(x);
  } in arrayXd(x, [int2float(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of integers \a x coerced to an array of floats  */
function array [$T] of opt float: int2float(array [$T] of opt int: x) :: promise_total =
  let {
    array [int] of opt int: xx = array1d(x);
  } in arrayXd(x, [int2float(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of integers \a x coerced to an array of floats  */
function array [$T] of var float: int2float(array [$T] of var int: x) :: promise_total =
  let {
    array [int] of var int: xx = array1d(x);
  } in arrayXd(x, [int2float(xx[i]) | i in index_set(xx)]);

/** @group stdlib.builtins.coercion Return array of optional integers \a x coerced to an array of optional floats  */
function array [$T] of var opt float: int2float(array [$T] of var opt int: x) :: promise_total =
  let {
    array [int] of var opt int: xx = array1d(x);
  } in arrayXd(x, [int2float(xx[i]) | i in index_set(xx)]);

% Only supported for set of int and set of bool:
% function array[int] of $T: set2array(set of $T);
/** @group stdlib.builtins.coercion Return a set of integers \a x coerced to an array of integers  */
function array [int] of $$E: set2array(set of $$E: x);
/** @group stdlib.builtins.coercion Return a set of Booleans \a x coerced to an array of Booleans  */
function array [int] of bool: set2array(set of bool: x);

/** @group stdlib.debug If \a x is defined and not absent, return \a x, otherwise return \a y. */
function $T: 'default'(opt $T: x, $T: y);
/** @group stdlib.debug If \a x is defined and not absent, return \a x, otherwise return \a y. */
function opt $T: 'default'(opt $T: x, opt $T: y);
/** @group stdlib.debug If \a x is defined and not absent, return \a x, otherwise return \a y. */
function var $T: 'default'(var opt $T: x, var $T: y);
/** @group stdlib.debug If \a x is defined and not absent, return \a x, otherwise return \a y. */
function var opt $T: 'default'(var opt $T: x, var opt $T: y);

/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function array [$U] of $T: 'default'(array [$U] of $T: x, array [$U] of $T: y);
/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function array [$U] of opt $T: 'default'(array [$U] of opt $T: x, array [$U] of opt $T: y);
/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function array [$U] of var $T: 'default'(array [$U] of var $T: x, array [$U] of var $T: y);
/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function array [$U] of var opt $T: 'default'(
  array [$U] of var opt $T: x,
  array [$U] of var opt $T: y,
);

/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function set of $$E: 'default'(set of $$E: x, set of $$E: y);
/** @group stdlib.debug If \a x is defined, return \a x, otherwise return \a y. */
function var set of $$E: 'default'(var set of $$E: x, var set of $$E: y);

/** @group stdlib.debug If \a x is define amd mpt absent, return \a x, otherwise return \a y. */
function set of $T: 'default'(opt set of $T: x, set of $T: y);
/** @group stdlib.debug If \a x is define amd mpt absent, return \a x, otherwise return \a y. */
function opt set of $T: 'default'(opt set of $T: x, opt set of $T: y);

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function int: enum2int($$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function var int: enum2int(var $$E: x) :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function opt int: enum2int(opt $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function var opt int: enum2int(var opt $$E: x) :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function opt set of int: enum2int(opt set of $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function set of int: enum2int(set of $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function var set of int: enum2int(var set of $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function var opt set of int: enum2int(var opt set of $$E: x) :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of int: enum2int(array [$X] of $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of var int: enum2int(array [$X] of var $$E: x) :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of opt int: enum2int(array [$X] of opt $$E: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of var opt int: enum2int(array [$X] of var opt $$E: x)
  :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of opt set of int: enum2int(array [$X] of opt set of $$E: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of set of int: enum2int(array [$X] of set of $$E: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of var set of int: enum2int(array [$X] of var set of $$E: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return the underlying integer representation of \a x */
function array [$X] of var opt set of int: enum2int(array [$X] of var opt set of $$E: x)
  :: mzn_internal_representation;

/** @group stdlib.builtins.coercion Return x with its index set coerced to integers */
function array [int] of any $T: index2int(array [$$E] of any $T: x) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return x with its index sets coerced to integers */
function array [int, int] of any $T: index2int(array [$$E, $$F] of any $T: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return x with its index sets coerced to integers */
function array [int, int, int] of any $T: index2int(array [$$E, $$F, $$G] of any $T: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return x with its index sets coerced to integers */
function array [int, int, int, int] of any $T: index2int(array [$$E, $$F, $$G, $$H] of any $T: x)
  :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return x with its index sets coerced to integers */
function array [int, int, int, int, int] of any $T: index2int(
  array [$$E, $$F, $$G, $$H, $$I] of any $T: x,
) :: mzn_internal_representation;
/** @group stdlib.builtins.coercion Return x with its index sets coerced to integers */
function array [int, int, int, int, int, int] of any $T: index2int(
  array [$$E, $$F, $$G, $$H, $$I, $$J] of any $T: x,
) :: mzn_internal_representation;
