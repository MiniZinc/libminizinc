%-----------------------------------------------------------------------------%
% Constrains the elements of the array 'xs' that occur to be all equal.
%-----------------------------------------------------------------------------%

predicate fzn_all_equal_int_opt(array [int] of var opt int: xs) =
  if length(xs) <= 1 then
    true
  else
    let {
      % The common value of the elements that occur (if any occurs)
      var int: v =
        if lb_array(xs) = -infinity then
          % Without a finite lower bound, the absent elements default to the smallest element value
          let { var int: d = min (x in xs) (deopt(x)) } in max (x in xs) (x default d)
        else
          max (x in xs) (x default lb_array(xs))
        endif;
    } in forall (x in xs) (occurs(x) -> deopt(x) = v)
  endif;
