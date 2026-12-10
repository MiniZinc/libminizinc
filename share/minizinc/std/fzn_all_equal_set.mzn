%-----------------------------------------------------------------------------%
% Constrains the array of objects 'xs' to be all equal.
%-----------------------------------------------------------------------------%

predicate fzn_all_equal_set(array [int] of var set of int: xs) =
  forall (i in index_set(xs) where i > min(index_set(xs))) (xs[i] = xs[min(index_set(xs))]);
