import Lean
import TwistedFables.Rules.Table
import TwistedFables.Rules.Turns
import TwistedFables.Rules.Damage
import TwistedFables.Rules.Moving
import TwistedFables.Rules.Buying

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

/-- The rules that are proven, as a reader looks them up in the files of `Rules/`. -/
def rules : List Name := [
  -- at every moment of every game
  ``Rules.cards_never_appear_or_disappear,
  ``Rules.every_rule_keeps_the_cards,
  ``Rules.energy_and_tokens_stay_within_their_limits,
  ``Rules.life_and_defense_stay_within_their_limits,
  ``Rules.nobody_shares_a_cell,
  ``Rules.nobody_leaves_the_board,
  ``Rules.partners_never_share_a_lane,
  ``Rules.the_enemy_is_an_opponent,
  ``Rules.winner_exactly_when_one_team_is_left,
  ``Rules.somebody_is_always_left,
  ``Rules.defeated_players_stay_defeated,
  ``Rules.the_winner_stays_the_winner,
  ``Rules.the_ultimate_comes_only_once,
  ``Rules.everybody_stays_who_they_are,
  -- turns and decisions
  ``Rules.the_game_always_comes_to_a_decision,
  ``Rules.a_decision_always_has_a_choice,
  ``Rules.every_choice_leads_on,
  ``Rules.ending_the_turn_is_always_offered,
  ``Rules.only_the_turn_player_gets_the_menu,
  ``Rules.no_card_touches_the_turn,
  ``Rules.the_turn_passes_to_the_next_seat,
  ``Rules.the_party_gives_another_turn,
  ``Rules.the_defeated_are_skipped,
  ``Rules.teams_take_turns,
  ``Rules.hidden_cards_do_not_influence_the_choices,
  ``Rules.of_other_hands_only_the_size_is_known,
  ``Rules.the_order_of_the_own_deck_is_unknown,
  -- energy and buying
  ``Rules.what_is_offered_can_be_paid,
  ``Rules.without_nets_a_card_costs_what_is_printed,
  ``Rules.buying_a_basic_card,
  ``Rules.no_metamorphosis_card_stays_on_top,
  -- damage and life
  ``Rules.damage_takes_defense_first,
  ``Rules.damage_takes_the_rest_from_life,
  ``Rules.damage_is_paid_exactly_once,
  ``Rules.damage_hurts_only_the_target,
  ``Rules.damage_never_grows,
  ``Rules.damage_to_oneself_is_not_reduced,
  ``Rules.losing_life_ignores_defense,
  ``Rules.losing_life_takes_exactly_the_amount,
  ``Rules.untouchable_loses_nothing,
  ``Rules.healing_stops_at_the_limit,
  ``Rules.healing_does_not_bring_back,
  ``Rules.defense_stops_at_the_limit,
  ``Rules.ultimate_comes_at_the_gate,
  -- movement
  ``Rules.a_move_goes_the_full_distance,
  ``Rules.a_move_goes_as_far_as_possible,
  ``Rules.landing_is_free,
  ``Rules.move_action_lands,
  ``Rules.knock_back_opens_the_distance,
  ``Rules.moving_is_free_without_effects,
  ``Rules.partners_switch_lanes_together,
  ``Rules.nobody_switches_onto_an_opponent,
  ``Rules.the_last_two_meet]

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
