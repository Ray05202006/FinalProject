import Lean
import TwistedFables.Rules

/-!
# No proof is missing

Compiling this file fails when a rule from the list below has disappeared, or when
anything in the specification rests on more than the three axioms of Lean itself. That
is the case for a proof with `sorry`, for an `axiom` of our own, and for
`native_decide`, which trusts the compiler. It also fails when compiled code would not
be what the theorems are about, because the comparison with C runs compiled code.
-/

open Lean Elab Command

namespace TwistedFables

/-- The rules that are proven, as a reader looks them up in `Rules.lean`. -/
def rules : List Name := [
  -- damage and life
  ``State.damage_takes_defense_first,
  ``State.damage_takes_the_rest_from_life,
  ``State.damage_is_paid_exactly_once,
  ``State.damage_hurts_only_the_target,
  ``State.damage_never_grows,
  ``State.damage_to_oneself_is_not_reduced,
  ``State.losing_life_ignores_defense,
  ``State.untouchable_loses_nothing,
  ``State.healing_stops_at_the_limit,
  ``State.defense_stops_at_the_limit,
  ``State.ultimate_comes_at_the_gate,
  -- movement
  ``State.a_move_goes_the_full_distance,
  ``State.a_move_goes_as_far_as_possible,
  ``State.move_action_lands,
  ``State.knock_back_opens_the_distance,
  ``State.moving_is_free_without_effects,
  ``State.partners_switch_lanes_together,
  ``State.the_last_two_meet,
  -- whole games
  ``State.life_and_defense_stay_within_their_limits,
  ``State.nobody_shares_a_cell,
  ``State.nobody_leaves_the_board,
  ``State.partners_never_share_a_lane,
  ``State.winner_exactly_when_one_team_is_left,
  ``State.somebody_is_always_left,
  ``State.defeated_players_stay_defeated,
  ``State.the_winner_stays_the_winner,
  ``State.the_ultimate_comes_only_once]

def trusted : List Name := [``propext, ``Classical.choice, ``Quot.sound]

run_cmd
  let env ← getEnv
  let mut proven := 0
  for (module, content) in env.header.moduleNames.zip env.header.moduleData do
    unless (`TwistedFables).isPrefixOf module do continue
    for info in content.constants do
      let name := info.name
      if name.isInternalDetail then continue
      for used in ← collectAxioms name do
        unless trusted.contains used do throwError "{name} rests on {used}"
      if info.isUnsafe || info.isPartial then throwError "{name} is unsafe or partial"
      if isExtern env name then throwError "{name} runs other code than what is proven"
      if let some other := Compiler.getImplementedBy? env name then
        unless other == name ++ `_impl do throwError "{name} runs {other}, not what is proven"
      if info matches .thmInfo _ then proven := proven + 1
  if proven = 0 then throwError "the specification was not found"
  for rule in rules do
    unless (env.find? rule) matches some (.thmInfo _) do throwError "{rule} is not a theorem"
  logInfo m!"{rules.length} rules proven, no axiom but {trusted}"

end TwistedFables
