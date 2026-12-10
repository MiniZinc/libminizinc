%-----------------------------------------------------------------------------%
% Requires that the array 'x' is in increasing order (duplicates are allowed).
%-----------------------------------------------------------------------------%

predicate fzn_increasing_set_reif(array [int] of var set of int: xs, var bool: b) =
  if length(xs) > 1 then
    b <-> forall (i in index_set(xs) diff {min(index_set(xs))}) (xs[i - 1] <= xs[i])
  else
    b
  endif;
