include "fzn_sort.mzn";
include "fzn_sort_reif.mzn";

predicate fzn_sort(array [int] of var int: xs, array [int] of var int: ys);

/** @group globals.sort
  Requires that the multiset of values in \a xs are the same as the
  multiset of values in \a ys but \a ys is in sorted order.
*/
predicate sort(array [$$E] of var $$T: xs, array [$$E] of var $$T: ys) =
  assert(
    index_sets_agree(xs, ys),
    "sort: xs and ys must have identical index sets",
    fzn_sort(index2int(enum2int(xs)), index2int(enum2int(ys))),
  );
