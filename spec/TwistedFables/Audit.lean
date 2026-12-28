import Lean
import TwistedFables.Rules.Table
import TwistedFables.Rules.Turns
import TwistedFables.Rules.Damage
import TwistedFables.Rules.Moving
import TwistedFables.Rules.Cards
import TwistedFables.Rules.Relics
import TwistedFables.Rules.Characters.RedHood
import TwistedFables.Rules.Characters.SnowWhite
import TwistedFables.Rules.Characters.SleepingBeauty
import TwistedFables.Rules.Characters.Alice
import TwistedFables.Rules.Characters.Mulan
import TwistedFables.Rules.Characters.Kaguya
import TwistedFables.Rules.Characters.Mermaid
import TwistedFables.Rules.Characters.MatchGirl
import TwistedFables.Rules.Characters.Dorothy
import TwistedFables.Rules.Characters.Scheherazade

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
  ``Rules.no_match_is_ever_removed,
  ``Rules.one_card_on_a_cache_and_one_relic_beside_a_cell,
  ``Rules.nobody_is_awake_without_a_token,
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
  ``Rules.removed_cards_never_come_back,
  ``Rules.metamorphosis_cards_stay_in_force,
  ``Rules.everybody_stays_who_they_are,
  -- turns and decisions
  ``Rules.the_game_always_comes_to_a_decision,
  ``Rules.a_decision_always_has_a_choice,
  ``Rules.every_choice_leads_on,
  ``Rules.whatever_is_allowed_is_offered,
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
  ``Rules.drawing_brings_as_many_cards_as_there_are,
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
  ``Rules.a_blocked_move_changes_nothing,
  ``Rules.the_way_is_a_choice_unless_both_are_blocked,
  ``Rules.knock_back_opens_the_distance,
  ``Rules.moving_is_free_without_effects,
  ``Rules.partners_switch_lanes_together,
  ``Rules.nobody_switches_onto_an_opponent,
  ``Rules.the_last_two_meet,
  -- 小紅帽
  ``Rules.RedHood.the_hood_reduces_the_damage_by_the_level,
  ``Rules.RedHood.the_hood_is_for_damage_that_is_left,
  ``Rules.RedHood.the_hood_asks_for_a_skill_card,
  ``Rules.RedHood.mutant_sense_always_reaches,
  ``Rules.RedHood.more_range_adds_nothing_in_range,
  ``Rules.RedHood.mutant_sense_is_for_an_enemy_out_of_range,
  ``Rules.RedHood.without_relics_nothing_comes_back,
  ``Rules.RedHood.shields_strike_back_only_with_defense_left,
  ``Rules.RedHood.the_cache_keeps_a_card_until_the_next_turn,
  ``Rules.RedHood.an_ultimate_cannot_be_repeated,
  -- 白雪公主
  ``Rules.SnowWhite.poison_costs_life_when_it_is_discarded,
  ``Rules.SnowWhite.wrath_of_seven_serpents,
  ``Rules.SnowWhite.crystal_coffin_needs_two_points_of_damage,
  ``Rules.SnowWhite.no_more_poison_than_there_is,
  -- 睡美人
  ``Rules.SleepingBeauty.hurting_herself_never_defeats_her,
  ``Rules.SleepingBeauty.bleeding_never_takes_the_last_life,
  ``Rules.SleepingBeauty.losing_life_asleep_brings_tokens,
  ``Rules.SleepingBeauty.bloodline_turns_every_token_into_life,
  ``Rules.SleepingBeauty.a_burst_ends_after_its_attacks,
  -- 愛麗絲
  ``Rules.Alice.every_turn_brings_a_new_identity,
  ``Rules.Alice.she_can_always_change,
  ``Rules.Alice.an_identity_gives_as_much_as_it_takes,
  ``Rules.Alice.no_more_than_three_parties_in_a_row,
  ``Rules.Alice.no_card_is_shown_twice,
  ``Rules.Alice.every_shown_card_saves_the_enemy_damage,
  ``Rules.Alice.without_o_cards_save_nothing,
  ``Rules.Alice.cards_are_shown_when_they_save_something,
  -- 花木蘭
  ``Rules.Mulan.a_defense_card_turns_damage_into_ki,
  ``Rules.Mulan.ki_is_worth_one_point_each,
  ``Rules.Mulan.thunder_strike_uses_all_ki,
  ``Rules.Mulan.calm_before_the_storm_adds_up,
  ``Rules.Mulan.the_random_discard_needs_an_enemy_at_the_edge,
  ``Rules.Mulan.the_enemy_changes_to_the_other_side,
  -- 輝夜姬
  ``Rules.Kaguya.the_next_turn_ends_the_protection,
  ``Rules.Kaguya.a_defense_card_attacks_once_each_turn,
  ``Rules.Kaguya.retaliation_does_the_level_of_the_card,
  ``Rules.Kaguya.removing_a_card_never_takes_the_last_life,
  ``Rules.Kaguya.inevitable_judgment_takes_the_difference,
  -- 美人魚
  ``Rules.Mermaid.tentacles_stay_on_the_board,
  ``Rules.Mermaid.entering_a_cell_costs_life_for_every_tentacle,
  ``Rules.Mermaid.a_tentacle_moves_at_least_one_cell,
  ``Rules.Mermaid.riding_a_tentacle_leads_to_its_cell,
  ``Rules.Mermaid.the_awakening_takes_the_tentacles_off_the_board,
  ``Rules.Mermaid.the_revival_lowers_the_limit,
  -- 火柴女孩
  ``Rules.MatchGirl.there_are_always_twelve_matches,
  ``Rules.MatchGirl.a_match_in_the_enemys_hand_brings_her_energy,
  ``Rules.MatchGirl.every_extra_damage_costs_three_energy,
  ``Rules.MatchGirl.she_never_trades_her_last_life,
  ``Rules.MatchGirl.no_more_matches_than_there_are,
  ``Rules.MatchGirl.hells_fire_does_half_her_energy,
  -- 桃樂絲
  ``Rules.Dorothy.the_edge_turns_pushing_into_damage,
  ``Rules.Dorothy.first_the_push_and_then_the_damage,
  ``Rules.Dorothy.anything_else_breaks_the_combo,
  ``Rules.Dorothy.only_a_skill_starts_a_combo,
  ``Rules.Dorothy.what_a_combo_brings,
  ``Rules.Dorothy.no_ultimate_without_combo_tokens,
  ``Rules.Dorothy.the_lion_pays_for_everything,
  ``Rules.Dorothy.one_card_more_than_she_gave,
  -- 山魯佐德
  ``Rules.Scheherazade.a_token_always_goes_somewhere_else,
  ``Rules.Scheherazade.at_the_start_of_a_turn_tokens_go_to_new_supplies,
  ``Rules.Scheherazade.a_net_costs_one_energy_for_each_token,
  ``Rules.Scheherazade.no_net_no_surcharge,
  ``Rules.Scheherazade.red_tokens_cost_life_and_turn_blue,
  ``Rules.Scheherazade.buying_from_a_marked_supply_costs_life,
  ``Rules.Scheherazade.only_a_marked_supply_can_be_erased,
  -- 遺跡模式
  ``Rules.Relics.one_relic_each_turn,
  ``Rules.Relics.a_relic_needs_the_place_and_a_skill_card,
  ``Rules.Relics.command_and_grail,
  ``Rules.Relics.the_key_leaves_one_more_card,
  ``Rules.Relics.the_navigator_finds_only_what_is_there,
  ``Rules.Relics.the_beans_replace_what_was_sold,
  ``Rules.Relics.no_relic_removes_a_match,
  ``Rules.Relics.the_altar_reaches_as_far_as_it_burns,
  ``Rules.Relics.no_relics_without_the_mode,
  ``Rules.Relics.every_cell_gets_a_relic]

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
