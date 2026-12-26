import TwistedFables.Proofs.Discarding

/-!
# 花木蘭
-/

namespace TwistedFables.Rules.Mulan
open State TwistedFables.Mulan

/-- 可以捨棄至多一張防禦牌來將傷害減少X並獲得X點氣: the damage that a card stops comes back as ki. -/
theorem a_defense_card_turns_damage_into_ki (s : State) (p : Pid) (value : Int) (card : Card) (some_ : 0 < value)
    (is : s.handCard p value = some card) (basic : ∃ slot level, card = .basic slot level) :
    let t := (kiGuard p value).after s
    t.incoming = s.incoming - card.level ∧ (t.player p).ki = min 12 ((s.player p).ki + card.level) := by
  have at_ : (s.pile (.hand p))[value.toNat - 1]? = some card := by
    unfold State.handCard at is; rwa [ite_eq_left some_] at is
  have plain : card.isPoison = false ∧ card ≠ .fire := by obtain ⟨_, _, rfl⟩ := basic; exact ⟨rfl, by simp⟩
  have run : (kiGuard p value).after s = (gain p .ki card.level).after
      (Op.apply (s.thrown p (.hand p) (value.toNat - 1)) (.incoming (s.incoming - card.level))) := by
    rw [← discard_plain s p _ _ card at_ plain.1 plain.2]
    have zero : value ≠ 0 := by omega
    unfold kiGuard Rule.after
    simp only [zero, ite_false]
    simp only [↓Rule.run_table_bind, is, Rule.run_bind]
    rfl
  dsimp only
  rw [run]
  obtain ⟨player, _⟩ := thrown_player s p (.hand p) (value.toNat - 1)
  constructor
  · rfl
  · simp [gain, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit, player]

/-- 氣慣全身, 長驅直入: every point of ki that is spent adds one, and nobody can spend more than there is. -/
theorem ki_is_worth_one_point_each (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .spendKi)
    (limit : (s.player p).ki ≤ 12) :
    let t := (spendKi p value).after s
    (t.player p).ki + value.toNat = (s.player p).ki ∧ t.use.bonus = s.use.bonus + value.toNat ∧ value ≤ 3 := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSpendKi, decide_eq_true_eq] at h
  refine ⟨?_, ?_, h.2.1⟩
  · simp [spendKi, spend, setCount, use, Rule.after, Op.apply, State.update, Player.count, Counter.limit]
    omega
  · simp [spendKi, spend, setCount, use, Rule.after, Op.apply, State.update]

/-- 雷霆一擊: 立即花費你所有的氣來獲得傷害X，X等於你花費的氣的量. -/
theorem thunder_strike_uses_all_ki (s : State) (p : Pid) (inRange : s.InRange p 1) :
    let t := (Mulan.ultimate p 3).after s
    t.coming = s.coming ++ [⟨s.foe p, .damage p (s.player p).ki⟩] ∧ (t.player p).ki = 0 := by
  have run : (Mulan.ultimate p 3).after s = (spend p .ki (s.player p).ki).after ((strike p 1 (s.player p).ki).after s) := by
    show (strike p 1 (s.player p).ki >>= fun _ => spend p .ki (s.player p).ki).after s = _
    rw [after_bind]
  dsimp only
  rw [run, strike_run, ite_eq_left inRange]
  constructor
  · simp [spend, setCount, Rule.after, Op.apply, State.update]
  · simp [spend, setCount, Rule.after, Op.apply, State.update, Player.count]

/-- 暴風前夕: 這張蛻變牌的效果可以累積. -/
theorem calm_before_the_storm_adds_up (s : State) (p : Pid) :
    (((Mulan.turnStart p).after s).player p).ki = min 12 ((s.player p).ki + s.morphs p .calmBeforeStorm) := by
  simp [Mulan.turnStart, gain, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit]

/-- 如果對手位於戰鬥軌道邊緣的格子，你可以從他手牌中隨機棄掉一張牌, and only then. -/
theorem the_random_discard_needs_an_enemy_at_the_edge (s : State) (p : Pid) (value : Int)
    (offered : value ∈ offeredIn s p .discardAtEdge) (some_ : value ≠ 0) : s.AtEdge (s.foe p) ∧ s.hand (s.foe p) ≠ [] := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalDiscardAtEdge, some_, false_or, decide_eq_true_eq] at h
  exact h.2

/-- 你可以將對手放置到你的另一個相鄰的格子: he ends up next to her, on the other side. -/
theorem the_enemy_changes_to_the_other_side (s : State) (p : Pid) (value : Int)
    (offered : value ∈ offeredIn s p .switchSide) (some_ : value ≠ 0) :
    ((((switchSide p value).after s).player (s.foe p)).cell : Int) = (s.otherSide p).step (s.player p).cell 1 := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSwitchSide, some_, false_or, decide_eq_true_eq] at h
  have can := h.2
  have run : (switchSide p value).after s =
      (place (s.foe p) ((s.otherSide p).step (s.player p).cell 1)).after s := by
    unfold switchSide Rule.after; simp only [some_, ite_false]; rfl
  have on := can.2.1
  unfold State.OnBoard at on
  rw [run, (place_player s (s.foe p) (s.foe p) _ (by have := can.2; rwa [← can.1] at this)).1]
  simp only [ite_true]; omega

end TwistedFables.Rules.Mulan
