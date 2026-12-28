import TwistedFables.Proofs.Effects

/-!
# Moving
-/

namespace TwistedFables.Rules
open State

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- 必須移動X格，除非移動後會重疊或是到達場地邊緣. The enemy on the way does not matter: 你可以穿過對手. -/
theorem a_move_goes_the_full_distance (s : State) (p : Pid) (side : Side) (distance : Nat) (some_ : 0 < distance)
    (free : s.CanStand p (s.player p).lane (side.step (s.player p).cell distance)) :
    (s.landing p side distance : Int) = side.step (s.player p).cell distance := by
  cases distance with
  | zero => omega
  | succ d =>
    unfold landing
    dsimp only
    rw [ite_eq_left free]
    have := free.1
    unfold OnBoard at this
    omega

/-- Otherwise it goes as far as it can: every cell that would have been farther is off the board or
taken. -/
theorem a_move_goes_as_far_as_possible (s : State) (p : Pid) (side : Side) (distance : Nat) :
    ∃ gone, gone ≤ distance ∧ (s.landing p side distance : Int) = side.step (s.player p).cell gone ∧
      ∀ farther, gone < farther → farther ≤ distance →
        ¬ s.CanStand p (s.player p).lane (side.step (s.player p).cell farther) := by
  induction distance with
  | zero => exact ⟨0, by omega, by cases side <;> simp [landing, Side.step], by omega⟩
  | succ d ih =>
    unfold landing
    dsimp only
    split
    · next h =>
      exact ⟨d + 1, by omega, by have := h.1; unfold OnBoard at this; omega, by omega⟩
    · next h =>
      obtain ⟨gone, le, at_, blocked⟩ := ih
      refine ⟨gone, by omega, at_, fun farther lt le' => ?_⟩
      by_cases e : farther = d + 1
      · subst e; exact h
      · exact blocked farther lt (by omega)

/-- The own cell is always free for oneself. -/
theorem landing_is_free (h : Reachable setup luck s) (p : Pid) (alive : s.Alive p) (side : Side) (distance : Nat) :
    s.CanStand p (s.player p).lane (s.landing p side distance) := by
  have good := reachable_good h
  induction distance with
  | zero =>
    refine ⟨by have := good.onBoard p; unfold OnBoard landing; omega, ?_⟩
    rintro ⟨q, _, other, alive', lane, cell⟩
    refine good.apart q p other alive' alive lane ?_
    simpa [landing] using cell
  | succ d ih =>
    unfold landing
    dsimp only
    split
    · next h =>
      have on := h.1
      unfold OnBoard at on
      rw [Int.toNat_of_nonneg on.1]; exact h
    · exact ih

/-- The move action puts the player there, and nobody else moves. -/
theorem move_action_lands (h : Reachable setup luck s) (p q : Pid) (alive : s.Alive p) (side : Side) (distance : Nat) :
    (((moveAction p side distance).after s).player q).cell =
      if q = p then s.landing p side distance else (s.player q).cell := by
  have placed := (place_player s p q _ (landing_is_free h p alive side distance)).1
  have rest : (moveAction p side distance).after s = (if s.GoesPast p (s.landing p side distance) then
      (do passed p; passed (s.foe p) : Rule Unit) else pure ()).after ((place p (s.landing p side distance)).after s) := by
    unfold moveAction Rule.after
    simp only [↓Rule.run_table_bind, Rule.run_bind]
  have uses : (if s.GoesPast p (s.landing p side distance) then
      (do passed p; passed (s.foe p) : Rule Unit) else pure ()).Uses Harmless := by follow_ops
  rw [rest, ((uses.body _).2 q).2.2.2.2.1, placed]
  simp

/-- A move that is blocked on a side does nothing at all. -/
theorem a_blocked_move_changes_nothing (s : State) (p : Pid) (side : Side) (distance : Nat)
    (blocked : s.landing p side distance = (s.player p).cell) : (moveAction p side distance).after s = s := by
  have stays : ¬ s.GoesPast p (s.player p).cell := by unfold State.GoesPast; dsimp only; omega
  unfold moveAction place Rule.after
  simp [blocked, stays]

/-- 向任意方向移動X格: the player chooses the way unless both are blocked, and gets the energy in any case. -/
theorem the_way_is_a_choice_unless_both_are_blocked (s : State) (p : Pid) (move : s.use.slot = .move) :
    let cells := s.use.o + s.use.bonus
    (resolveAction p).after s = if 0 < cells ∧ ¬ s.Blocked p cells
      then (later p (.moveDirection cells)).after ((gain p .energy s.use.energy).after s)
      else (gain p .energy s.use.energy).after s := by
  unfold resolveAction Rule.after
  simp only [↓Rule.run_table_bind, Rule.run_bind, move]
  split <;> rfl

/-- 擊退: the distance grows by the full number of cells, or up to the edge of the board, and the player
who pushes stays. -/
theorem knock_back_opens_the_distance (h : Reachable setup luck s) (p : Pid) (alive : s.Alive p)
    (foeAlive : s.Alive (s.foe p)) (lane : s.SameLane p (s.foe p)) (distance : Nat) :
    let foe := s.foe p
    let after := (knockBack p distance).after s
    (after.player p).cell = (s.player p).cell ∧
      ((s.player p).cell < (s.player foe).cell →
        (after.player foe).cell = min (s.cells - 1) ((s.player foe).cell + distance)) ∧
      ((s.player foe).cell < (s.player p).cell → (after.player foe).cell = (s.player foe).cell - distance) := by
  have good := reachable_good h
  have onP := good.onBoard p
  have onFoe := good.onBoard (s.foe p)
  have other : s.foe p ≠ p := fun e => good.foes p (by show (s.player (s.foe p)).team = _; rw [e])
  have apart := good.apart p (s.foe p) other.symm alive foeAlive lane
  -- nobody else is in the lane
  have alone : ∀ q, q ≠ s.foe p → s.Alive q → (s.player q).lane = (s.player (s.foe p)).lane → q = p := by
    intro q qf hq lq
    refine Classical.byContradiction fun qp => ?_
    by_cases t : (s.player q).team = (s.player p).team
    · exact good.partners q p qp hq alive t (lq.trans lane.symm)
    · exact good.partners q _ qf hq foeAlive (two_teams t (good.foes p)) lq
  have run : (knockBack p distance).after s = (place (s.foe p) ((s.toward p (s.foe p)).step (s.player (s.foe p)).cell
    (min distance (s.roomBehind p)))).after s := rfl
  dsimp only
  rw [run]
  have can : s.CanStand (s.foe p) (s.player (s.foe p)).lane ((s.toward p (s.foe p)).step (s.player (s.foe p)).cell
      (min distance (s.roomBehind p))) := by
    unfold State.CanStand
    have : s.OnBoard ((s.toward p (s.foe p)).step (s.player (s.foe p)).cell (min distance (s.roomBehind p))) := by
      unfold State.OnBoard State.roomBehind State.toward
      split <;> simp only [Side.step] <;> omega
    refine ⟨this, ?_⟩
    rintro ⟨q, _, qf, hq, lq, cq⟩
    have := alone q qf hq lq
    subst this
    unfold State.OnBoard at *
    revert this cq
    unfold State.toward State.roomBehind
    split <;> simp only [Side.step] <;> omega
  rw [(place_player s _ p _ can).1, (place_player s _ (s.foe p) _ can).1]
  simp only [other.symm, ite_false, ite_true, true_and]
  unfold State.roomBehind State.toward
  constructor
  · intro lt; simp only [lt, ite_true, Side.step]; omega
  · intro lt
    have : ¬ (s.player p).cell < (s.player (s.foe p)).cell := by omega
    simp only [this, ite_false, Side.step]; omega

/-- Moving costs no life unless a mermaid has 淨化之潮. -/
theorem moving_is_free_without_effects (s : State) (p q : Pid) (cell : Int)
    (free : ∀ mermaid, ¬ s.Has mermaid .purifyingTide) :
    (((place p cell).after s).player q).life = (s.player q).life := by
  have none : ∀ cell, (arrive p).after (Op.apply s (.stand p cell)) = Op.apply s (.stand p cell) := by
    intro cell
    refine arrive_free _ p fun q => ?_
    unfold State.toll
    have : ¬ (Op.apply s (.stand p cell)).Has q .purifyingTide := by
      simp only [Op.apply]; split <;> exact free q
    simp [this]
  unfold place Rule.after
  simp only [↓Rule.run_table_bind, Rule.run_ite, Rule.run_pure]
  split
  · simp only [↓Rule.run_op_bind]
    have none := none cell.toNat
    unfold Rule.after at none
    rw [none]
    simp only [Op.apply]
    split
    · by_cases e : q = p <;> simp [State.update, e]
    · rfl
  · rfl

/-! ## Two lanes -/

theorem meet_stays (s : State) (p : Pid) :
    ((meet.after s).player p).cell = (s.player p).cell ∧ ((meet.after s).player p).lane = (s.player p).lane := by
  have : Stays (Op.apply s .face) (meet.after s) := by
    refine Rule.leads_forM Stays Stays.refl Stays.trans (fun p s => ?_) _ _
    refine Rule.leads_table Stays (fun s => ?_) s
    split
    · exact arrive_stays _ _
    · exact .refl s
  exact ⟨(this p).1, (this p).2.1⟩

/-- 將你放置到另外一個軌道相同的位置（隊友進行相同操作）. The other team stays. -/
theorem partners_switch_lanes_together (s : State) (team : Fin 2) (can : s.CanSwitchLane team) (p : Pid) :
    let after := ((switchLane team).after s).player p
    after.cell = (s.player p).cell ∧
      after.lane = if (s.player p).team = team then otherLane (s.player p).lane else (s.player p).lane := by
  have run : (switchLane team).after s = meet.after (Op.apply s (.swapLanes team)) := rfl
  dsimp only
  rw [run, (meet_stays _ p).1, (meet_stays _ p).2]
  simp only [Op.apply, can, ite_true, true_and]

/-- 若轉換軌道後會與對手隊伍角色重疊則不能轉換軌道. -/
theorem nobody_switches_onto_an_opponent (s : State) (team : Fin 2) (can : s.CanSwitchLane team) (p q : Pid)
    (alive : s.Alive p) (own : (s.player p).team = team) (alive' : s.Alive q) (other : (s.player q).team ≠ team)
    (lane : (s.player q).lane = otherLane (s.player p).lane) : (s.player q).cell ≠ (s.player p).cell :=
  fun cell => can.2.2 p (mem_pids p) ⟨alive, own⟩ ⟨q, mem_pids q, alive', other, lane, cell⟩

/-- 當雙方只剩下一個玩家時將移到同一個戰鬥軌道, and not onto the same cell. -/
theorem the_last_two_meet (h : Reachable setup luck s) (p : Pid) (must : s.MustRegroup p) :
    let after := (regroup p).after s
    after.SameLane p (s.foe p) ∧ (after.player p).cell ≠ (after.player (s.foe p)).cell := by
  have good := reachable_good h
  have joined := good.op (.joinFoe p) s
  have other : s.foe p ≠ p := fun e => must.2.2.1.1 (by rw [e])
  have run : (regroup p).after s = meet.after (Op.apply s (.joinFoe p)) := rfl
  have lane : (Op.apply s (.joinFoe p)).SameLane p (s.foe p) := by
    simp [Op.apply, must, State.SameLane, State.update, other]
  have alive : ∀ q, (Op.apply s (.joinFoe p)).Alive q ↔ s.Alive q := by
    intro q; simp only [Op.apply, must, ite_true, State.Alive, State.update]; split <;> rfl
  dsimp only
  unfold State.SameLane
  rw [run, (meet_stays _ _).1, (meet_stays _ _).1, (meet_stays _ _).2, (meet_stays _ _).2]
  exact ⟨lane, joined.apart p _ other.symm ((alive p).mpr must.1) ((alive _).mpr must.2.2.1.2) lane⟩

end TwistedFables.Rules
