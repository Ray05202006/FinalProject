import TwistedFables.Good

/-!
# The rules, as theorems

Everything here can be read without its proof: the text between `theorem` and `:=` is a
rule of the game, and Lean has checked that it follows from the definitions, for every
state, every number and every effect of a character. `Audit.lean` lists these theorems
and makes sure that no proof is missing.
-/

namespace TwistedFables.State

/-! ## Damage and life -/

theorem loseLife_player_other (s : State) (p q : Pid) (amount : Nat) (other : q ≠ p) :
    (s.loseLife p amount).player q = s.player q := by
  unfold loseLife
  dsimp only
  split
  · rfl
  · split
    · rw [defeat_player]; simp [update, other]
    · simp [update, other]

theorem loseLife_life (s : State) (p : Pid) (amount : Nat) (open_ : s.winner = none)
    (hurtable : (s.player p).untouchable = false) :
    ((s.loseLife p amount).player p).life = (s.player p).life - amount := by
  unfold loseLife
  dsimp only
  split
  · next h => simp [open_, hurtable] at h; omega
  · split
    · rw [defeat_player]; simp [update]; omega
    · simp [update]

/-- 「失去」生命時直接消耗生命值: the defense of everybody stays as it is. -/
theorem losing_life_ignores_defense (s : State) (p q : Pid) (amount : Nat) :
    ((s.loseLife p amount).player q).defense = (s.player q).defense := by
  obtain ⟨_, _, _, h⟩ := (weakened_loseLife s p amount).player q
  rw [h]

theorem takeDamage_player (s : State) (source target : Pid) (amount reduction : Nat) :
    (s.takeDamage source target amount reduction).player =
      ((s.update target fun me => { me with
          defense := me.defense - min (s.hit source target amount reduction) (s.player target).defense }).loseLife
        target (s.hit source target amount reduction
          - min (s.hit source target amount reduction) (s.player target).defense)).player := by
  unfold takeDamage
  dsimp only
  split <;> rfl

/-- 受到「傷害」時先消耗防禦值. -/
theorem damage_takes_defense_first (s : State) (source target : Pid) (amount reduction : Nat) :
    ((s.takeDamage source target amount reduction).player target).defense =
      (s.player target).defense - s.hit source target amount reduction := by
  rw [takeDamage_player, losing_life_ignores_defense]
  simp [update]
  omega

/-- 防禦值用完才消耗生命值: life pays only what the defense could not. -/
theorem damage_takes_the_rest_from_life (s : State) (source target : Pid) (amount reduction : Nat)
    (open_ : s.winner = none) :
    ((s.takeDamage source target amount reduction).player target).life =
      (s.player target).life - (s.hit source target amount reduction - (s.player target).defense) := by
  rw [takeDamage_player]
  by_cases h : (s.player target).untouchable
  · have : s.hit source target amount reduction = 0 := by simp [hit, h]
    simp [this, loseLife, update]
  · rw [loseLife_life]
    · simp [update]; omega
    · exact open_
    · simpa [update] using h

/-- No point of damage gets lost or counts twice: defense and life together shrink by
exactly the damage, or by everything that was there. -/
theorem damage_is_paid_exactly_once (s : State) (source target : Pid) (amount reduction : Nat)
    (open_ : s.winner = none) :
    let before := s.player target
    let after := (s.takeDamage source target amount reduction).player target
    (after.defense + after.life) + min (s.hit source target amount reduction) (before.defense + before.life) =
      before.defense + before.life := by
  dsimp only
  rw [damage_takes_defense_first, damage_takes_the_rest_from_life _ _ _ _ _ open_]
  omega

theorem damage_hurts_only_the_target (s : State) (source target q : Pid) (amount reduction : Nat)
    (other : q ≠ target) : (s.takeDamage source target amount reduction).player q = s.player q := by
  rw [takeDamage_player, loseLife_player_other _ _ _ _ other]
  simp [update, other]

/-- Effects of the target can only make damage smaller. -/
theorem damage_never_grows (s : State) (source target : Pid) (amount reduction : Nat) :
    s.hit source target amount reduction ≤ amount := by
  unfold hit; split
  · omega
  · split <;> omega

/-- They do nothing against damage that a player does to themselves. -/
theorem damage_to_oneself_is_not_reduced (s : State) (p : Pid) (amount reduction : Nat)
    (hurtable : (s.player p).untouchable = false) : s.hit p p amount reduction = amount := by
  simp [hit, hurtable]

theorem untouchable_loses_nothing (s : State) (source p : Pid) (amount reduction : Nat)
    (safe : (s.player p).untouchable = true) :
    s.loseLife p amount = s ∧ (s.takeDamage source p amount reduction).player p = s.player p := by
  have h : s.hit source p amount reduction = 0 := by simp [hit, safe]
  constructor
  · simp [loseLife, safe]
  · rw [takeDamage_player, h]; simp [loseLife, update]

/-- 恢復生命時不會超過其生命值上限. -/
theorem healing_stops_at_the_limit (s : State) (p : Pid) (amount : Nat) (alive : s.Alive p) :
    ((s.heal p amount).player p).life = min (s.player p).maxLife ((s.player p).life + amount) := by
  simp [heal, alive, update]

/-- 防禦不能超過該角色防禦值上限. -/
theorem defense_stops_at_the_limit (s : State) (p : Pid) (amount : Nat) :
    ((s.gainDefense p amount).player p).defense =
      min (s.player p).maxDefense ((s.player p).defense + amount) := by
  simp [gainDefense, update]

/-- Whoever falls to the ultimate gate and is still in the game has the ultimate. -/
theorem ultimate_comes_at_the_gate (s : State) (p : Pid) (amount : Nat) (open_ : s.winner = none)
    (hurtable : (s.player p).untouchable = false) (some_ : 0 < amount)
    (alive : amount < (s.player p).life) (low : (s.player p).life - amount ≤ (s.player p).gate) :
    ((s.loseLife p amount).player p).ultimateTaken = true := by
  unfold loseLife
  dsimp only
  rw [ite_eq_right (by simp [open_, hurtable]; omega), ite_eq_right (by omega)]
  simp [update]
  omega

/-! ## Movement -/

theorem weakened_arrive (s : State) (toll : Toll) (p : Pid) : Weakened s (s.arrive toll p) := by
  unfold arrive
  generalize (s.opponents p).filter _ = owners
  induction owners generalizing s with
  | nil => exact .refl s
  | cons q rest next =>
    refine .trans ?_ (next _)
    exact .trans (b := s.tell [.arrived q p]) ⟨rfl, rfl, (Weakened.refl s).player⟩ (weakened_loseLife _ _ _)

theorem Weakened.place {s s' : State} (w : Weakened s s') (p : Pid) :
    (s'.player p).cell = (s.player p).cell ∧ (s'.player p).lane = (s.player p).lane := by
  obtain ⟨_, _, _, h⟩ := w.player p
  simp [h]

/-- Somebody who is put on a free cell of the board stands there, and nobody else moves. -/
theorem moveTo_places (s : State) (toll : Toll) (p q : Pid) (cell : Int) :
    ((s.moveTo toll p cell).player q).cell =
        (if q = p ∧ s.OnBoard cell then cell.toNat else (s.player q).cell) ∧
      ((s.moveTo toll p cell).player q).lane = (s.player q).lane := by
  unfold moveTo
  split
  · next h =>
    have := (weakened_arrive (s.update p fun me => { me with cell := cell.toNat }) toll p).place q
    rw [this.1, this.2]
    by_cases e : q = p <;> simp [update, e, h.1]
  · next h =>
    refine ⟨?_, rfl⟩
    split
    · next e =>
      obtain ⟨rfl, on⟩ := e
      simp only [on, true_and, ne_eq, Classical.not_not] at h
      omega
    · rfl

theorem walkTo_player (s : State) (toll : Toll) (p : Pid) (cell : Int) (byAction : Bool) :
    (s.walkTo toll p cell byAction).player = (s.moveTo toll p cell).player := by
  unfold walkTo
  dsimp only
  split <;> rfl

/-- 必須移動X格，除非移動後會重疊或是到達場地邊緣. The enemy on the way does not matter: 你可以穿過對手. -/
theorem a_move_goes_the_full_distance (s : State) (p : Pid) (side : Side) (distance : Nat)
    (some_ : 0 < distance)
    (onBoard : s.OnBoard (side.step (s.player p).cell distance))
    (free : ¬ s.Taken p (s.player p).lane (side.step (s.player p).cell distance).toNat) :
    (s.landing p side distance : Int) = side.step (s.player p).cell distance := by
  cases distance with
  | zero => omega
  | succ d =>
    unfold landing
    dsimp only
    rw [ite_eq_left ⟨onBoard, free⟩]
    unfold OnBoard at onBoard
    omega

/-- Otherwise it goes as far as it can: every cell that would have been farther is off the
board or taken. -/
theorem a_move_goes_as_far_as_possible (s : State) (p : Pid) (side : Side) (distance : Nat) :
    ∃ gone, gone ≤ distance ∧ (s.landing p side distance : Int) = side.step (s.player p).cell gone ∧
      ∀ farther, gone < farther → farther ≤ distance →
        ¬ s.OnBoard (side.step (s.player p).cell farther) ∨
          s.Taken p (s.player p).lane (side.step (s.player p).cell farther).toNat := by
  induction distance with
  | zero => exact ⟨0, by omega, by cases side <;> simp [landing, Side.step], by omega⟩
  | succ d ih =>
    unfold landing
    dsimp only
    split
    · next h => exact ⟨d + 1, by omega, by have := h.1; unfold OnBoard at this; omega, by omega⟩
    · next h =>
      obtain ⟨gone, le, at_, blocked⟩ := ih
      refine ⟨gone, by omega, at_, fun farther lt le' => ?_⟩
      by_cases e : farther = d + 1
      · subst e
        by_cases on : s.OnBoard (side.step (s.player p).cell (d + 1))
        · exact .inr (Classical.byContradiction fun free => h ⟨on, free⟩)
        · exact .inl on
      · exact blocked farther lt (by omega)

/-- The move action puts the player there, and nobody else moves. -/
theorem move_action_lands {s : State} (good : Good s) (toll : Toll) (p q : Pid) (inside : p < s.count)
    (side : Side) (distance : Nat) :
    ((s.moveAction toll p side distance).player q).cell =
      if q = p then s.landing p side distance else (s.player q).cell := by
  have on : s.OnBoard (s.landing p side distance) := by
    have own := good.onBoard p inside
    induction distance with
    | zero => unfold landing OnBoard; omega
    | succ d ih =>
      unfold landing
      dsimp only
      split
      · next h => have := h.1; unfold OnBoard at *; omega
      · exact ih
  unfold moveAction
  rw [walkTo_player, (moveTo_places _ _ _ _ _).1]
  simp [on]

/-- Being knocked back opens the distance by the full number of cells, or up to the edge of
the board. -/
theorem knock_back_opens_the_distance {s : State} (good : Good s) (toll : Toll) (p : Pid) (inside : p < s.count)
    (distance : Nat) :
    let foe := (s.player p).foe
    let after := s.knockBack toll p distance
    (after.player p).cell = (s.player p).cell ∧
      ((s.player p).cell < (s.player foe).cell →
        (after.player foe).cell = min (s.cells - 1) ((s.player foe).cell + distance)) ∧
      ((s.player foe).cell ≤ (s.player p).cell →
        (after.player foe).cell = (s.player foe).cell - distance) := by
  dsimp only
  have foe := good.foes p inside
  have other : p ≠ (s.player p).foe := fun e => foe.2 (by rw [← e])
  have := good.onBoard _ foe.1
  unfold knockBack awayFrom
  dsimp only
  split
  all_goals
    simp only [(moveTo_places _ _ _ _ _).1, other, false_and, ite_false, true_and, Int.toNat_natCast]
    rw [ite_eq_left (by unfold OnBoard; omega)]
    split at * <;> simp_all <;> omega

/-- Moving costs no life unless an opponent has an effect that takes some. -/
theorem moving_is_free_without_effects (s : State) (p q : Pid) (cell : Int) :
    ((s.moveTo (fun _ _ => 0) p cell).player q).life = (s.player q).life := by
  have still : ∀ (s : State), (s.arrive (fun _ _ => 0) p).player = s.player := by
    intro s
    unfold arrive
    generalize (s.opponents p).filter _ = owners
    induction owners generalizing s with
    | nil => rfl
    | cons r rest next =>
      rw [List.foldl_cons, next]
      simp [loseLife, tell]
  unfold moveTo
  split
  · rw [still]; by_cases e : q = p <;> simp [update, e]
  · rfl

/-! ## Two lanes -/

theorem weakened_meet (s : State) (toll : Toll) : Weakened s.face (s.meet toll) := by
  unfold meet
  generalize s.face = start
  generalize s.pids = players
  induction players generalizing start with
  | nil => exact .refl _
  | cons p rest next =>
    refine .trans ?_ (next _)
    dsimp only
    split
    · exact weakened_arrive _ _ _
    · exact .refl _

theorem face_place (s : State) (p : Pid) :
    (s.face.player p).cell = (s.player p).cell ∧ (s.face.player p).lane = (s.player p).lane := by
  by_cases h : p < s.count <;> simp [face, h]

/-- 將你放置到另外一個軌道相同的位置，隊友進行相同操作. The other team stays. -/
theorem partners_switch_lanes_together (s : State) (toll : Toll) (team : Nat) (p : Pid) :
    let after := (s.switchLane toll team).player p
    after.cell = (s.player p).cell ∧
      after.lane = if (s.player p).team = team then otherLane (s.player p).lane else (s.player p).lane := by
  dsimp only
  unfold switchLane
  have := (weakened_meet (s.swapLanes team) toll).place p
  rw [this.1, this.2, (face_place _ p).1, (face_place _ p).2]
  simp [swapLanes]

/-- 當雙方只剩下一個玩家時將移到同一個戰鬥軌道, and not onto the same cell. -/
theorem the_last_two_meet {s : State} (good : Good s) (toll : Toll) (p : Pid) (must : s.MustRegroup p) :
    let after := s.regroup toll p
    after.SameLane p (s.player p).foe ∧
      (after.player p).cell ≠ (after.player (s.player p).foe).cell := by
  dsimp only
  have foe := good.foes p must.1
  have other : (s.player p).foe ≠ p := fun e => foe.2 (by rw [e])
  unfold regroup SameLane
  have me := (weakened_meet (s.joinFoe p) toll).place p
  have it := (weakened_meet (s.joinFoe p) toll).place (s.player p).foe
  rw [me.1, me.2, it.1, it.2, (face_place _ _).1, (face_place _ _).2, (face_place _ _).1, (face_place _ _).2]
  exact ⟨by simp [joinFoe, update, other], (joinFoe_apart good p must.1).1⟩

/-! ## Whole games

These hold in every state that a game can come to, with any characters and any cards. -/

/-- 任何數值不會<0 needs no theorem, because these are natural numbers. -/
theorem life_and_defense_stay_within_their_limits {s : State} (reachable : Reachable s) (p : Pid)
    (inside : p < s.count) :
    (s.player p).life ≤ (s.player p).maxLife ∧ (s.player p).defense ≤ (s.player p).maxDefense :=
  ⟨(reachable_good reachable).lifeLimit p inside, (reachable_good reachable).defenseLimit p inside⟩

/-- 玩家之間不能重疊. -/
theorem nobody_shares_a_cell {s : State} (reachable : Reachable s) (p q : Pid) (hp : p < s.count)
    (hq : q < s.count) (other : p ≠ q) (aliveP : s.Alive p) (aliveQ : s.Alive q) (lane : s.SameLane p q) :
    (s.player p).cell ≠ (s.player q).cell :=
  (reachable_good reachable).apart p q hp hq other aliveP aliveQ lane

theorem nobody_leaves_the_board {s : State} (reachable : Reachable s) (p : Pid) (inside : p < s.count) :
    (s.player p).cell < s.cells :=
  (reachable_good reachable).onBoard p inside

/-- 同一隊玩家永遠不會出現在同一軌道上. -/
theorem partners_never_share_a_lane {s : State} (reachable : Reachable s) (p q : Pid) (hp : p < s.count)
    (hq : q < s.count) (other : p ≠ q) (aliveP : s.Alive p) (aliveQ : s.Alive q)
    (team : (s.player p).team = (s.player q).team) : ¬ s.SameLane p q :=
  (reachable_good reachable).partners p q hp hq other aliveP aliveQ team

/-- 直至一方生命值歸零: there is a winner exactly when one team is left. -/
theorem winner_exactly_when_one_team_is_left {s : State} (reachable : Reachable s) (team : Nat) :
    s.winner = some team ↔ ∀ p, p < s.count → s.Alive p → (s.player p).team = team :=
  (reachable_good reachable).winner team

/-- So a game never ends in a draw. -/
theorem somebody_is_always_left {s : State} (reachable : Reachable s) : ∃ p, p < s.count ∧ s.Alive p :=
  (reachable_good reachable).standing

theorem loseLife_over (s : State) (p : Pid) (amount : Nat) (over : s.winner ≠ none) :
    s.loseLife p amount = s := by
  have : s.winner.isSome = true := by cases h : s.winner <;> simp_all
  simp [loseLife, this]

/-- What no step undoes: a defeat, a victory, and that somebody has had the ultimate. -/
structure Lasts (s s' : State) : Prop where
  defeated : ∀ p, ¬ s.Alive p → ¬ s'.Alive p
  winner : ∀ team, s.winner = some team → s'.winner = some team
  ultimate : ∀ p, (s.player p).ultimateTaken → (s'.player p).ultimateTaken

theorem Lasts.refl (s : State) : Lasts s s := ⟨fun _ h => h, fun _ h => h, fun _ h => h⟩

theorem Lasts.trans {a b c : State} (ab : Lasts a b) (bc : Lasts b c) : Lasts a c :=
  ⟨fun p h => bc.defeated p (ab.defeated p h), fun t h => bc.winner t (ab.winner t h),
    fun p h => bc.ultimate p (ab.ultimate p h)⟩

theorem lasts_ite {c : Prop} [Decidable c] {s a b : State} (ha : Lasts s a) (hb : Lasts s b) :
    Lasts s (if c then a else b) := by
  split
  · exact ha
  · exact hb

theorem lasts_update (s : State) (p : Pid) (change : Player → Player)
    (life : (s.player p).life = 0 → (change (s.player p)).life = 0)
    (ultimate : (s.player p).ultimateTaken → (change (s.player p)).ultimateTaken) :
    Lasts s (s.update p change) := by
  refine ⟨fun q h => ?_, fun _ h => h, fun q h => ?_⟩
  · by_cases e : q = p
    · subst e; simp [Alive, update] at *; exact life h
    · simpa [Alive, update, e] using h
  · by_cases e : q = p
    · subst e; simpa [update] using ultimate h
    · simpa [update, e] using h

theorem lasts_tell (s : State) (notices : List Notice) : Lasts s (s.tell notices) :=
  ⟨fun _ h => h, fun _ h => h, fun _ h => h⟩

theorem lasts_loseLife (s : State) (p : Pid) (amount : Nat) : Lasts s (s.loseLife p amount) := by
  refine ⟨fun q h => ?_, fun team h => ?_, fun q h => ?_⟩
  · obtain ⟨_, _, le, e⟩ := (weakened_loseLife s p amount).player q
    simp only [Alive, e] at *
    omega
  · rw [loseLife_over s p amount (by simp [h])]; exact h
  · by_cases e : q = p
    · subst e
      unfold loseLife
      dsimp only
      split
      · exact h
      · split
        · rw [defeat_player]; simpa [update] using h
        · simp [update, h]
    · rw [loseLife_player_other _ _ _ _ e]; exact h

theorem lasts_arrive (s : State) (toll : Toll) (p : Pid) : Lasts s (s.arrive toll p) := by
  unfold arrive
  generalize (s.opponents p).filter _ = owners
  induction owners generalizing s with
  | nil => exact .refl s
  | cons q rest next => exact ((lasts_tell s _).trans (lasts_loseLife _ _ _)).trans (next _)

theorem lasts_moveTo (s : State) (toll : Toll) (p : Pid) (cell : Int) : Lasts s (s.moveTo toll p cell) :=
  lasts_ite ((lasts_update s p _ id id).trans (lasts_arrive _ _ _)) (.refl s)

theorem lasts_walkTo (s : State) (toll : Toll) (p : Pid) (cell : Int) (byAction : Bool) :
    Lasts s (s.walkTo toll p cell byAction) :=
  lasts_ite ((lasts_moveTo s toll p cell).trans (lasts_tell _ _)) (lasts_moveTo s toll p cell)

theorem lasts_face (s : State) : Lasts s s.face := by
  have h : ∀ p, (s.face.player p).life = (s.player p).life ∧
      (s.face.player p).ultimateTaken = (s.player p).ultimateTaken := by
    intro p; by_cases h : p < s.count <;> simp [face, h]
  exact ⟨fun p l => by simpa [Alive, h] using l, fun _ w => w, fun p u => by rw [(h p).2]; exact u⟩

theorem lasts_meet (s : State) (toll : Toll) : Lasts s (s.meet toll) := by
  refine (lasts_face s).trans ?_
  unfold meet
  generalize s.face = start
  generalize s.pids = players
  induction players generalizing start with
  | nil => exact .refl _
  | cons p rest next => exact (lasts_ite (lasts_arrive _ _ _) (.refl _)).trans (next _)

theorem lasts_apply (s : State) (toll : Toll) (step : Step) : Lasts s (s.apply toll step) := by
  refine .trans (b := { s with told := [] }) ⟨fun _ h => h, fun _ h => h, fun _ h => h⟩ ?_
  unfold apply
  generalize { s with told := [] } = s
  cases step <;> simp only [run]
  case loseLife p amount => exact lasts_loseLife s p amount
  case takeDamage source target amount reduction =>
    have := (lasts_update s target (fun me => { me with
      defense := me.defense - min (s.hit source target amount reduction) (s.player target).defense }) id id).trans
      (lasts_loseLife _ target (s.hit source target amount reduction
        - min (s.hit source target amount reduction) (s.player target).defense))
    exact lasts_ite (this.trans (lasts_tell _ _)) this
  case heal p amount =>
    unfold heal
    split
    · next alive => exact lasts_update s p _ (fun h => by simp [Alive, h] at alive) id
    · exact .refl s
  case gainDefense p amount => exact lasts_update s p _ id id
  case cleanUp p => exact lasts_update s p _ id id
  case setLimits p maxLife maxDefense => exact lasts_update s p _ (fun h => by simp [h]) id
  case setUntouchable p untouchable => exact lasts_update s p _ id id
  case move p side distance => exact lasts_walkTo s toll p _ true
  case glide p cell => exact lasts_walkTo s toll p cell false
  case place p cell => exact lasts_moveTo s toll p cell
  case knockBack p distance =>
    unfold knockBack
    dsimp only
    split <;> exact lasts_moveTo s toll _ _
  case switchLane team => 
    exact .trans (b := s.swapLanes team) ⟨fun _ h => h, fun _ h => h, fun _ h => h⟩ (lasts_meet _ toll)
  case regroup p => exact (lasts_update s p _ id id).trans (lasts_meet _ toll)
  case face => exact lasts_face s

theorem defeated_players_stay_defeated (s : State) (toll : Toll) (step : Step) (p : Pid)
    (defeated : ¬ s.Alive p) : ¬ (s.apply toll step).Alive p :=
  (lasts_apply s toll step).defeated p defeated

theorem the_winner_stays_the_winner (s : State) (toll : Toll) (step : Step) (team : Nat)
    (won : s.winner = some team) : (s.apply toll step).winner = some team :=
  (lasts_apply s toll step).winner team won

/-- 整局只有一次: the mark that the ultimate has come never goes away. -/
theorem the_ultimate_comes_only_once (s : State) (toll : Toll) (step : Step) (p : Pid)
    (taken : (s.player p).ultimateTaken) : ((s.apply toll step).player p).ultimateTaken :=
  (lasts_apply s toll step).ultimate p taken

end TwistedFables.State
