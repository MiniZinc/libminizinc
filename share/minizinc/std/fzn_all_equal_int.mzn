%-----------------------------------------------------------------------------%
% Constrains the array of objects 'xs' to be all equal.
%-----------------------------------------------------------------------------%

predicate fzn_all_equal_int(array [int] of var int: xs) =
  forall (i in index_set(xs) where i > min(index_set(xs))) (xs[i] = xs[min(index_set(xs))]);
