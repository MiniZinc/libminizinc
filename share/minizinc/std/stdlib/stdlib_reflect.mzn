/***
  @groupdef stdlib.reflect Reflection operations

  These functions return information about declared or inferred variable
  bounds and domains.
*/

/** @group stdlib.reflect Return lower bound of \a x */
function $$E: lb(var $$E: x);
/** @group stdlib.reflect Return upper bound of \a x */
function $$E: ub(var $$E: x);
/** @group stdlib.reflect Return lower bound of \a x */
function $$E: lb(var opt $$E: x);
/** @group stdlib.reflect Return upper bound of \a x */
function $$E: ub(var opt $$E: x);
/** @group stdlib.reflect Return lower bound of \a x */
function bool: lb(var bool: x) = lb(bool2int(x)) = 1;
/** @group stdlib.reflect Return upper bound of \a x */
function bool: ub(var bool: x) = ub(bool2int(x)) = 1;
/** @group stdlib.reflect Return lower bound of \a x */
function bool: lb(var opt bool: x) = lb(bool2int(x)) = 1;
/** @group stdlib.reflect Return upper bound of \a x */
function bool: ub(var opt bool: x) = ub(bool2int(x)) = 1;
/** @group stdlib.reflect Return lower bound of \a x */
function float: lb(var float: x);
/** @group stdlib.reflect Return upper bound of \a x */
function float: ub(var float: x);
/** @group stdlib.reflect Return lower bound of \a x */
function float: lb(var opt float: x);
/** @group stdlib.reflect Return upper bound of \a x */
function float: ub(var opt float: x);
/** @group stdlib.reflect Return lower bound of \a x */
function set of $$E: lb(var set of $$E: x);
/** @group stdlib.reflect Return upper bound of \a x */
function set of $$E: ub(var set of $$E: x);
/** @group stdlib.reflect Return lower bound of \a x */
function set of bool: lb(set of bool: x) = x;
/** @group stdlib.reflect Return upper bound of \a x */
function set of bool: ub(set of bool: x) = x;
/** @group stdlib.reflect Return lower bound of \a x (the elements that \a x contains if it occurs) */
function set of $$E: lb(var opt set of $$E: x);
/** @group stdlib.reflect Return upper bound of \a x (the elements that \a x may contain if it occurs) */
function set of $$E: ub(var opt set of $$E: x);
/** @group stdlib.reflect Return array of lower bounds of the elements in array \a x */
function array [$U] of $$E: lb(array [$U] of var $$E: x) = arrayXd(x, [lb(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of upper bounds of the elements in array \a x */
function array [$U] of $$E: ub(array [$U] of var $$E: x) = arrayXd(x, [ub(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of lower bounds of the elements in array \a x */
function array [$U] of bool: lb(array [$U] of var bool: x) = arrayXd(x, [lb(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of upper bounds of the elements in array \a x */
function array [$U] of bool: ub(array [$U] of var bool: x) = arrayXd(x, [ub(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of lower bounds of the elements in array \a x */
function array [$U] of float: lb(array [$U] of var float: x) =
  arrayXd(x, [lb(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of upper bounds of the elements in array \a x */
function array [$U] of float: ub(array [$U] of var float: x) =
  arrayXd(x, [ub(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of lower bounds of the elements in array \a x */
function array [$U] of set of $$E: lb(array [$U] of var set of $$E: x) =
  arrayXd(x, [lb(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of upper bounds of the elements in array \a x */
function array [$U] of set of $$E: ub(array [$U] of var set of $$E: x) =
  arrayXd(x, [ub(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of lower bounds of the elements in array \a x */
function array [$U] of set of $$E: lb(array [$U] of var opt set of $$E: x) =
  arrayXd(x, [lb(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return array of upper bounds of the elements in array \a x */
function array [$U] of set of $$E: ub(array [$U] of var opt set of $$E: x) =
  arrayXd(x, [ub(xx) | xx in array1d(x)]);
/** @group stdlib.reflect Return minimum of all lower bounds of the elements in array \a x */
function $$E: lb_array(array [$U] of var $$E: x);
/** @group stdlib.reflect Return minimum of all lower bounds of the elements in array \a x */
function $$E: lb_array(array [$U] of var opt $$E: x);
/** @group stdlib.reflect Return maximum of all upper bounds of the elements in array \a x */
function $$E: ub_array(array [$U] of var $$E: x);
/** @group stdlib.reflect Return maximum of all upper bounds of the elements in array \a x */
function $$E: ub_array(array [$U] of var opt $$E: x);
/** @group stdlib.reflect Return minimum of all lower bounds of the elements in array \a x */
function float: lb_array(array [$U] of var float: x);
/** @group stdlib.reflect Return minimum of all lower bounds of the elements in array \a x */
function float: lb_array(array [$U] of var opt float: x);
/** @group stdlib.reflect Return maximum of all upper bounds of the elements in array \a x */
function float: ub_array(array [$U] of var float: x);
/** @group stdlib.reflect Return maximum of all upper bounds of the elements in array \a x */
function float: ub_array(array [$U] of var opt float: x);
/** @group stdlib.reflect Return intersection of all lower bounds of the elements in array \a x */
function set of $$E: lb_array(array [$U] of var set of $$E: x);
/** @group stdlib.reflect Return union of all upper bounds of the elements in array \a x */
function set of $$E: ub_array(array [$U] of var set of $$E: x);
/** @group stdlib.reflect Return intersection of all lower bounds of the elements in array \a x */
function set of $$E: lb_array(array [$U] of var opt set of $$E: x);
/** @group stdlib.reflect Return union of all upper bounds of the elements in array \a x */
function set of $$E: ub_array(array [$U] of var opt set of $$E: x);
/** @group stdlib.reflect Return domain of \a x */
function set of $$E: dom(var $$E: x);
/** @group stdlib.reflect Return domain of \a x */
function set of $$E: dom(var opt $$E: x);
function set of bool: dom(var bool: b) =
  if is_fixed(b) then if fix(b) then {true} else {false} endif else {false, true} endif;

/** @group stdlib.reflect Return union of all domains of the elements in array \a x */
function set of $$E: dom_array(array [$T] of var $$E: x);
/** @group stdlib.reflect Return union of all domains of the elements in array \a x */
function set of $$E: dom_array(array [$T] of var opt $$E: x);
/** @group stdlib.reflect Return union of all domains of the elements in array \a x, ignoring absent elements */
function set of $$E: dom_array_occurring(array [$T] of var opt $$E: x) =
  array_union([if is_fixed(xi) /\ absent(fix(xi)) then {} else dom(xi) endif | xi in x]);
/** @group stdlib.reflect Return approximation of union of all domains of the elements in array \a x */
function set of $$E: dom_bounds_array(array [$T] of var $$E: x);
/** @group stdlib.reflect Return approximation of union of all domains of the elements in array \a x */
function set of $$E: dom_bounds_array(array [$T] of var opt $$E: x);
/** @group stdlib.reflect Return cardinality of the domain of \a x */
function int: dom_size(var int: x) = card(dom(x));

/** @group stdlib.reflect Test if variable \a x has declared, finite bounds */
function par bool: has_bounds(var $$E: x);
/** @group stdlib.reflect Test if variable \a x has declared, finite bounds */
function par bool: has_bounds(var float: x);
/** @group stdlib.reflect Test if variable \a x has a declared, finite upper bound */
function par bool: has_ub_set(var set of $$E: x);
/** @group stdlib.reflect Test if variable \a x has a declared, finite upper bound */
function par bool: has_ub_set(var opt set of $$E: x);

/** @group stdlib.reflect Check if the value of \a x is fixed at this point
  in evaluation. If it is fixed, return its value, otherwise abort. */
function $T: fix(var $T: x);
/** @group stdlib.reflect Check if the value of \a x is fixed at this point
  in evaluation. If it is fixed, return its value, otherwise abort. */
function opt $T: fix(var opt $T: x);
function $T: fix($T: x) = x;
function opt $T: fix(opt $T: x) = x;
/** @group stdlib.reflect Check if the value of every element of the array \a x is fixed
at this point in evaluation. If all are fixed, return an array of their values, otherwise abort. */
function array [$U] of $T: fix(array [$U] of var $T: x);
/** @group stdlib.reflect Check if the value of every element of the array \a x is fixed
at this point in evaluation. If all are fixed, return an array of their values, otherwise abort. */
function array [$U] of opt $T: fix(array [$U] of var opt $T: x);
/** @group stdlib.reflect Test if \a x is fixed */
function bool: is_fixed(any $T: x);
/** @group stdlib.reflect Test if every element of array \a x is fixed */
function bool: is_fixed(array [$U] of any $T: x);

/** @group stdlib.reflect Test if \a x is annotated \a a */
function bool: has_ann(any $T: x, ann: a);

/** @group stdlib.reflect Annotate declaration of \a x with annotation \a a */
function bool: annotate(any $T: x, ann: a);

/** @group stdlib.reflect Test if \a x and \a y are the same variable */
function bool: is_same(any $T: x, any $U: y);
