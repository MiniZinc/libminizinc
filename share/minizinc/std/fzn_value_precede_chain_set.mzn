include "value_precede.mzn";

predicate fzn_value_precede_chain_set(array [int] of int: order, array [int] of var set of int: xs) =
  if length(order) = 0 \/ length(xs) = 0 then
    true
  else
    forall (i in min(index_set(order)) + 1..max(index_set(order))) (
      value_precede(order[i - 1], order[i], xs)
    )
  endif;
