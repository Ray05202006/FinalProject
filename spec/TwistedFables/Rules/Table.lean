import TwistedFables.Proofs.Cards
import TwistedFables.Proofs.Board
import TwistedFables.Proofs.Limits
import TwistedFables.Proofs.Lasting
import TwistedFables.Proofs.Places

/-!
# What is true at every moment of every game

For every choice of characters, a duel or 2v2, with relics or without, whatever the players decide and
whatever luck brings. The text between `theorem` and `:=` can be read without the proof.
-/

namespace TwistedFables.Rules
open State

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- 每張牌永遠在恰好一個地方: in every state of every game there are exactly as many copies of each card
in all places together as there were when the cards were dealt. No card, relic, poison or match is ever
copied, lost or made up; removed cards lie in a place of their own. -/
theorem cards_never_appear_or_disappear (h : Reachable setup luck s) (card : Card) : s.copies card = (setup.table luck).copies card :=
  (copies_invariant setup luck).always (fun _ => rfl) h card

/-- The same for any single rule or card, from any state. -/
theorem every_rule_keeps_the_cards {α : Type} (rule : Rule α) (s : State) (card : Card) :
    (rule.after s).copies card = s.copies card :=
  rule.keeps (Holds := fun t => t.copies card = s.copies card) (fun op t h => (op.copies t card).trans h) s rfl

/-- 任何效果都不能移除火柴牌. -/
theorem no_match_is_ever_removed (h : Reachable setup luck s) : Card.fire ∉ s.pile .removed :=
  (placed_invariant.always (placed_start setup luck) h).matches_

/-- 每張板載緩存只能存放至多一張, and never more than one relic lies beside a cell. -/
theorem one_card_on_a_cache_and_one_relic_beside_a_cell (h : Reachable setup luck s) (p : Pid) (copy : Fin 3)
    (cell : Fin 11) : (s.pile (.cache p copy)).length ≤ 1 ∧ (s.pile (.beside cell)).length ≤ 1 :=
  have placed := placed_invariant.always (placed_start setup luck) h
  ⟨placed.single _ rfl, placed.single _ rfl⟩

/-- 花費所有覺醒標記後，進入沉睡狀態. -/
theorem nobody_is_awake_without_a_token (h : Reachable setup luck s) (p : Pid) (awake : (s.things p).awake) :
    0 < (s.things p).awaken :=
  (placed_invariant.always (placed_start setup luck) h).awake p awake

/-- 能量上限為25點. The box holds 12 ki tokens and 12 combo tokens for each player. -/
theorem energy_and_tokens_stay_within_their_limits (h : Reachable setup luck s) (p : Pid) :
    (s.player p).energy ≤ 25 ∧ (s.player p).ki ≤ 12 ∧ (s.player p).combo ≤ 12 ∧ (s.player p).tokens.length ≤ 6 :=
  have w := within_invariant.always (within_start setup luck) h p
  ⟨w.energy, w.ki, w.combo, w.tokens⟩

/-- 恢復生命時不會超過其生命值上限, 防禦不能超過該角色防禦值上限. 任何數值不會<0 needs no theorem, because
these are natural numbers. -/
theorem life_and_defense_stay_within_their_limits (h : Reachable setup luck s) (p : Pid) :
    (s.player p).life ≤ (s.player p).maxLife ∧ (s.player p).defense ≤ (s.player p).maxDefense :=
  ⟨(reachable_good h).life p, (reachable_good h).defense p⟩

/-- 玩家之間不能重疊. -/
theorem nobody_shares_a_cell (h : Reachable setup luck s) (p q : Pid) (other : p ≠ q) (aliveP : s.Alive p)
    (aliveQ : s.Alive q) (lane : s.SameLane p q) : (s.player p).cell ≠ (s.player q).cell :=
  (reachable_good h).apart p q other aliveP aliveQ lane

theorem nobody_leaves_the_board (h : Reachable setup luck s) (p : Pid) : (s.player p).cell < s.cells :=
  (reachable_good h).onBoard p

/-- 同一隊玩家永遠不會出現在同一軌道上. -/
theorem partners_never_share_a_lane (h : Reachable setup luck s) (p q : Pid) (other : p ≠ q) (aliveP : s.Alive p)
    (aliveQ : s.Alive q) (team : (s.player p).team = (s.player q).team) : ¬ s.SameLane p q :=
  (reachable_good h).partners p q other aliveP aliveQ team

/-- "The enemy" of a card is never a partner. -/
theorem the_enemy_is_an_opponent (h : Reachable setup luck s) (p : Pid) :
    (s.player (s.foe p)).team ≠ (s.player p).team :=
  (reachable_good h).foes p

/-- 直至一方生命值歸零: there is a winner exactly when one team is left. -/
theorem winner_exactly_when_one_team_is_left (h : Reachable setup luck s) (team : Fin 2) :
    s.winner = some team ↔ ∀ p, s.Alive p → (s.player p).team = team :=
  (reachable_good h).winner team

/-- So a game never ends in a draw. -/
theorem somebody_is_always_left (h : Reachable setup luck s) : ∃ p, s.Alive p := (reachable_good h).standing

/-! ## However the game goes on -/

variable {t : State}

theorem defeated_players_stay_defeated (h : Follows s t) (p : Pid) (defeated : ¬ s.Alive p) : ¬ t.Alive p :=
  (lasts_law.follows h).defeated p defeated

theorem the_winner_stays_the_winner (h : Follows s t) (team : Fin 2) (won : s.winner = some team) :
    t.winner = some team :=
  (lasts_law.follows h).winner team won

/-- 整局只有一次: the mark that the ultimate has come never goes away. -/
theorem the_ultimate_comes_only_once (h : Follows s t) (p : Pid) (taken : (s.player p).ultimateTaken) :
    (t.player p).ultimateTaken :=
  (lasts_law.follows h).ultimate p taken

/-- 移出遊戲: a removed card never comes back. -/
theorem removed_cards_never_come_back (h : Follows s t) (card : Card) :
    (s.pile .removed).count card ≤ (t.pile .removed).count card :=
  settles_law.follows h .removed rfl card

/-- 蛻變牌 (and the ultimates that the mermaid lays there) stay in force until the end of the game. -/
theorem metamorphosis_cards_stay_in_force (h : Follows s t) (p : Pid) (card : Card) : s.morphs p card ≤ t.morphs p card :=
  settles_law.follows h (.morphs p) rfl card

/-- Nobody changes sides or characters. -/
theorem everybody_stays_who_they_are (h : Follows s t) (p : Pid) :
    (t.player p).character = (s.player p).character ∧ (t.player p).team = (s.player p).team :=
  ⟨(lasts_law.follows h).character p, (lasts_law.follows h).team p⟩

end TwistedFables.Rules
