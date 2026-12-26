import TwistedFables.Proofs.Discarding
import TwistedFables.Proofs.Limits

/-!
# 美人魚
-/

namespace TwistedFables.Rules.Mermaid
open State TwistedFables.Mermaid

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- There are at most four tentacles, and all of them are on the board, in every state of every game. -/
theorem tentacles_stay_on_the_board (h : Reachable setup luck s) (p : Pid) :
    (s.player p).tentacles.length ≤ 4 ∧ ∀ cell ∈ (s.player p).tentacles, cell < s.cells :=
  have w := within_invariant.always (within_start setup luck) h p
  ⟨w.tentacles, w.onBoard⟩

/-- 淨化之潮: 當對手因任何原因進入到一個觸手所在的格子時，他失去X點生命，X等於這個格子上觸手的數量. This is for
the only opponent in the lane of whoever is put on another cell, whatever put them there. -/
theorem entering_a_cell_costs_life_for_every_tentacle (s : State) (p mermaid : Pid) (cell : Nat)
    (tide : s.Has mermaid .purifyingTide) (can : s.CanStand p (s.player p).lane cell) (moved : cell ≠ (s.player p).cell)
    (opposes : s.Opposes mermaid p) (lane : s.SameLane mermaid p)
    (single : ∀ q, q ≠ mermaid → s.Opposes q p → ¬ s.SameLane q p)
    (isOpen : s.winner = none) (hurtable : (s.things p).untouchable = false)
    (limit : (s.player p).life ≤ (s.player p).maxLife) :
    (((place p cell).after s).player p).life = (s.player p).life - (s.player mermaid).tentacles.count cell := by
  let t := Op.apply s (.stand p cell)
  have stood : ∀ q, t.player q = if q = p then { s.player q with cell } else s.player q := by
    intro q; simp only [t, Op.apply, can, ite_true]; rfl
  have run : (place p cell).after s = (arrive p).after t := by
    unfold place Rule.after
    have : (cell : Int) ≠ (s.player p).cell := by omega
    simp only [↓Rule.run_table_bind, can, this, ne_eq, not_false_eq_true, and_self, ite_true, Int.toNat_natCast]
    rfl
  have pile : t.pile = s.pile := by simp only [t, Op.apply, can, ite_true]; rfl
  have opposes' : ∀ q, t.Opposes q p ↔ s.Opposes q p := by
    intro q; unfold State.Opposes State.Alive; rw [stood q, stood p]
    by_cases e : q = p <;> simp [e]
  have lane' : ∀ q, t.SameLane q p ↔ s.SameLane q p := by
    intro q; unfold State.SameLane; rw [stood q, stood p]
    by_cases e : q = p <;> simp [e]
  have other : mermaid ≠ p := fun e => opposes.1 (by rw [e])
  have toll : t.toll mermaid p = (s.player mermaid).tentacles.count cell := by
    have : t.Has mermaid .purifyingTide := by unfold State.Has; rw [pile]; exact tide
    simp [State.toll, this, State.tentaclesAt, stood, other]
  rw [run, arrive_run t p mermaid ((opposes' _).mpr opposes) ((lane' _).mpr lane)
    (fun q o h h' => single q o ((opposes' q).mp h) ((lane' q).mp h')), toll]
  have := (loseLife_player t p p ((s.player mermaid).tentacles.count cell) (by simp only [t, Op.apply, can, ite_true]; exact isOpen)
    (by unfold State.things at *; rw [stood]; simpa using hurtable) (by rw [stood]; simpa using limit)).1
  simpa [stood] using this

/-- 至少移動1格, at most O, and never off the board. -/
theorem a_tentacle_moves_at_least_one_cell (s : State) (p : Pid) (distance which : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.moveTentacle distance which)) :
    1 ≤ value.natAbs ∧ value.natAbs ≤ distance ∧
      ∃ cell, (s.player p).tentacles[which]? = some cell ∧ s.OnBoard (cell + value) := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalMove, decide_eq_true_eq] at h
  refine ⟨by omega, h.2.1, ?_⟩
  cases c : (s.player p).tentacles[which]? <;> simp_all

/-- 你可以將自己放置到一個觸手所在的格子並獲得防禦X. -/
theorem riding_a_tentacle_leads_to_its_cell (s : State) (p : Pid) (defense : Nat) (value : Int) (cell : Nat)
    (is : tentacleAt s p value = some cell) (offered : value ∈ offeredIn s p (.rideTentacle defense)) :
    (((ride p defense value).after s).player p).cell = cell := by
  have h := (List.mem_filter.mp offered).2
  have some_ : value ≠ 0 := by rintro rfl; simp [tentacleAt] at is
  simp only [legal, legalRide, some_, false_or, is, decide_eq_true_eq] at h
  have can : s.CanStand p (s.player p).lane cell := of_decide_eq_true h
  have run : (ride p defense value).after s = (gainDefense p defense).after ((place p cell).after s) := by
    unfold ride Rule.after
    simp only [↓Rule.run_table_bind, is, Rule.run_bind]
  have placed := (place_player s p p cell can).1
  rw [run]
  have : ∀ t : State, (((gainDefense p defense).after t).player p).cell = (t.player p).cell := by
    intro t; simp [gainDefense, Rule.after, Op.apply, State.update]
  rw [this, placed]; simp

/-- Her ultimate goes to the metamorphosis area instead of the hand. -/
theorem laid_down (s : State) (p : Pid) (index : Nat) (card : Card) (is : (s.pile (.ultimates p))[index]? = some card) :
    let t := Op.apply s (.moveCard (.ultimates p) index (.morphs p))
    t.player = s.player ∧ t.pile (.morphs p) = s.pile (.morphs p) ++ [card] := by
  simp [Op.apply, is, State.mayMove, setPile]

/-- 遠古甦醒: 將戰鬥軌道上當前所有觸手移到你的角色卡上. After that every damage from an opponent is smaller by their
number, for the rest of the game. -/
theorem the_awakening_takes_the_tentacles_off_the_board (s : State) (p : Pid) (index : Nat)
    (is : (s.pile (.ultimates p))[index]? = some .ancientAwakening) :
    let t := (Mermaid.takeUltimate p index).after s
    (t.player p).tentacles = [] ∧ (s.player p).tentacles.length ≤ t.reduction p ∧ t.Awakened p := by
  obtain ⟨player, morphs⟩ := laid_down s p index _ is
  let u := Op.apply s (.moveCard (.ultimates p) index (.morphs p))
  have run : (Mermaid.takeUltimate p index).after s = Op.apply
      (Op.apply u (.things p fun t => { t with carried := (u.player p).tentacles.length })) (.liftTentacles p) := by
    unfold Mermaid.takeUltimate Rule.after
    simp only [↓Rule.run_table_bind, is]
    rfl
  dsimp only
  rw [run]
  refine ⟨by simp [Op.apply, State.update], ?_, ?_⟩
  · unfold State.reduction
    refine Nat.le_trans ?_ (Nat.le_add_left ..)
    simp [Op.apply, State.update, State.things, Things.settled, u, is, State.mayMove, setPile]
  · show Card.ancientAwakening ∈ u.pile (.morphs p)
    rw [morphs]; simp

/-- 人魚復興: 你的生命值上限減少至18. -/
theorem the_revival_lowers_the_limit (s : State) (p : Pid) (index : Nat)
    (is : (s.pile (.ultimates p))[index]? = some .revival) :
    let t := (Mermaid.takeUltimate p index).after s
    (t.player p).maxLife = 18 ∧ (t.player p).life ≤ 18 := by
  let u := Op.apply s (.moveCard (.ultimates p) index (.morphs p))
  have run : (Mermaid.takeUltimate p index).after s = Op.apply u (.limitLife p 18) := by
    unfold Mermaid.takeUltimate Rule.after
    simp only [↓Rule.run_table_bind, is]
    rfl
  dsimp only
  rw [run]
  simp [Op.apply, State.update]; omega

end TwistedFables.Rules.Mermaid
