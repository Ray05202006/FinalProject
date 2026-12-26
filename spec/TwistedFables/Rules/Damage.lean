import TwistedFables.Proofs.Effects

/-!
# Damage and life

These hold in every state of every game (`Reachable`), as long as nobody has won. After that the
numbers do not change any more.
-/

namespace TwistedFables.Rules
open State

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- 受到「傷害」時先消耗防禦值. -/
theorem damage_takes_defense_first (h : Reachable setup luck s) (isOpen : s.winner = none) (target source : Pid) :
    (((takeDamage target source).after s).player target).defense =
      (s.player target).defense - s.arriving target := by
  have good := reachable_good h
  simpa using (takeDamage_player s target source target isOpen (good.life _) (good.defense _)).2.1

/-- 防禦值用完才消耗生命值: life pays only what the defense could not. -/
theorem damage_takes_the_rest_from_life (h : Reachable setup luck s) (isOpen : s.winner = none) (target source : Pid) :
    (((takeDamage target source).after s).player target).life =
      (s.player target).life - (s.arriving target - (s.player target).defense) := by
  have good := reachable_good h
  simpa using (takeDamage_player s target source target isOpen (good.life _) (good.defense _)).1

/-- No point of damage gets lost or counts twice: defense and life together shrink by exactly the
damage, or by everything that was there. -/
theorem damage_is_paid_exactly_once (h : Reachable setup luck s) (isOpen : s.winner = none) (target source : Pid) :
    let before := s.player target
    let after := ((takeDamage target source).after s).player target
    (after.defense + after.life) + min (s.arriving target) (before.defense + before.life) =
      before.defense + before.life := by
  dsimp only
  rw [damage_takes_defense_first h isOpen, damage_takes_the_rest_from_life h isOpen]
  omega

/-- Nobody but the target loses life or defense, and nobody is moved. -/
theorem damage_hurts_only_the_target (h : Reachable setup luck s) (isOpen : s.winner = none) (target source q : Pid) :
    let before := s.player q
    let after := ((takeDamage target source).after s).player q
    (q ≠ target → after.life = before.life ∧ after.defense = before.defense) ∧
      after.cell = before.cell ∧ after.lane = before.lane := by
  have good := reachable_good h
  have := takeDamage_player s target source q isOpen (good.life _) (good.defense _)
  exact ⟨fun other => ⟨by simpa [other] using this.1, by simpa [other] using this.2.1⟩, this.2.2.1, this.2.2.2.1⟩

/-- What the target has against damage can only make it smaller. -/
theorem damage_never_grows (s : State) (target source : Pid) (amount : Nat) :
    ((announceDamage target source amount).after s).incoming ≤ amount := by
  unfold announceDamage Rule.after
  simp only [↓Rule.run_table_bind, Rule.run_ite, Rule.run_bind]
  repeat' split
  all_goals first | exact Nat.sub_le _ _ | exact Nat.le_refl _

/-- And it does nothing against damage that somebody does to themselves. -/
theorem damage_to_oneself_is_not_reduced (s : State) (p : Pid) (amount : Nat) :
    ((announceDamage p p amount).after s).incoming = amount := by
  unfold announceDamage Rule.after
  simp only [↓Rule.run_table_bind, ite_true]
  rfl

/-- 「失去」生命時直接消耗生命值: the defense of everybody stays as it is. -/
theorem losing_life_ignores_defense (s : State) (p q : Pid) (amount : Nat) :
    (((loseLife p amount).after s).player q).defense = (s.player q).defense :=
  (loseLife_place s p q amount).1

theorem losing_life_takes_exactly_the_amount (h : Reachable setup luck s) (isOpen : s.winner = none) (p : Pid)
    (amount : Nat) (hurtable : (s.things p).untouchable = false) :
    (((loseLife p amount).after s).player p).life = (s.player p).life - amount := by
  simpa using (loseLife_player s p p amount isOpen hurtable ((reachable_good h).life p)).1

/-- 炙熱的竹刀: 不會承受傷害也不會失去生命. -/
theorem untouchable_loses_nothing (h : Reachable setup luck s) (isOpen : s.winner = none) (p source : Pid) (amount : Nat)
    (safe : (s.things p).untouchable) :
    (loseLife p amount).after s = s ∧ (((takeDamage p source).after s).player p).life = (s.player p).life ∧
      (((takeDamage p source).after s).player p).defense = (s.player p).defense := by
  refine ⟨by unfold Rule.after; rw [loseLife_nothing s p amount (.inl safe)], ?_, ?_⟩
  · rw [damage_takes_the_rest_from_life h isOpen]; simp [arriving, safe]
  · rw [damage_takes_defense_first h isOpen]; simp [arriving, safe]

/-- 恢復生命時不會超過其生命值上限. -/
theorem healing_stops_at_the_limit (s : State) (p : Pid) (amount : Nat) (alive : s.Alive p) :
    (((heal p amount).after s).player p).life = min (s.player p).maxLife ((s.player p).life + amount) := by
  have some_ : ¬ (s.player p).life + amount = 0 := by unfold State.Alive at alive; omega
  show ((Op.apply s (.life p ((s.player p).life + amount))).player p).life = _
  rw [life_state s p _ alive some_]; simp [State.update]

/-- A defeated player is not healed. -/
theorem healing_does_not_bring_back (s : State) (p : Pid) (amount : Nat) (defeated : ¬ s.Alive p) :
    (heal p amount).after s = s := by
  show Op.apply s (.life p _) = s
  simp [Op.apply, defeated]

/-- 防禦不能超過該角色防禦值上限. -/
theorem defense_stops_at_the_limit (s : State) (p : Pid) (amount : Nat) :
    (((gainDefense p amount).after s).player p).defense =
      min (s.player p).maxDefense ((s.player p).defense + amount) := by
  show ((Op.apply s (.defense p _)).player p).defense = _
  simp [Op.apply, State.update]

/-- 當玩家生命低於或等於必殺閥值時可以祕密的立即選擇一枚加入手牌: whoever falls to the gate, is still in the
game and has not had an ultimate yet is asked at once, before anything else goes on. -/
theorem ultimate_comes_at_the_gate (s : State) (isOpen : s.winner = none) (p : Pid) (amount : Nat)
    (hurtable : (s.things p).untouchable = false) (some_ : 0 < amount) (survives : amount < (s.player p).life)
    (low : (s.player p).life - amount ≤ (s.player p).gate) (first : (s.player p).ultimateTaken = false) :
    ((loseLife p amount).after s).coming = s.coming ++ [⟨p, .takeUltimate⟩] ∧
      (((loseLife p amount).after s).player p).ultimateTaken := by
  have alive : s.Alive p := by unfold State.Alive; omega
  have untouchable : ¬ (s.player p).things.untouchable = true := by
    simpa [State.things] using hurtable
  have left : ¬ (s.player p).life - amount = 0 := by omega
  unfold loseLife Rule.after
  simp only [↓Rule.run_table_bind, ↓Rule.run_op_bind, Rule.run_bind, Rule.run_ite, Rule.run_pure]
  rw [ite_eq_right (by simp [untouchable, isOpen]; omega)]
  simp only [left, low, first, ite_false, ite_true, true_and, Bool.false_eq_true, not_false_eq_true]
  constructor
  · show (Op.apply s (.life p _)).coming ++ _ = _
    rw [life_state s p _ alive left]; rfl
  · rw [life_state s p _ alive left]; simp [Op.apply, State.update, later]

end TwistedFables.Rules
