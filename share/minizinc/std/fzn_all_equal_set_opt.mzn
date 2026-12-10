%-----------------------------------------------------------------------------%
% Constrains the elements of the array 'xs' that occur to be all equal.
%-----------------------------------------------------------------------------%

predicate fzn_all_equal_set_opt(array [int] of var opt set of int: xs) =
  let {
    % The common value of the elements that occur (the empty set if none occurs)
    var set of int: v = array_union([if occurs(x) then deopt(x) else {} endif | x in xs]);
  } in forall (x in xs) (occurs(x) -> deopt(x) = v);
