import TwistedFables.Step

/-!
# What is true in every state of every game

`Good` lists it, and `reachable_good` proves it: the start is good, and every step that
is allowed leads from a good state to a good one.
-/

namespace TwistedFables.State

structure Good (s : State) : Prop where
  board : 3 ≤ s.cells
  teams : ∀ p, p < s.count → (s.player p).team ≤ 1
  lanes : ∀ p, p < s.count → (s.player p).lane ≤ 1
  onBoard : ∀ p, p < s.count → (s.player p).cell < s.cells
  lifeLimit : ∀ p, p < s.count → (s.player p).life ≤ (s.player p).maxLife
  defenseLimit : ∀ p, p < s.count → (s.player p).defense ≤ (s.player p).maxDefense
  foes : ∀ p, p < s.count →
    (s.player p).foe < s.count ∧ (s.player (s.player p).foe).team ≠ (s.player p).team
  apart : ∀ p q, p < s.count → q < s.count → p ≠ q → s.Alive p → s.Alive q →
    s.SameLane p q → (s.player p).cell ≠ (s.player q).cell
  partners : ∀ p q, p < s.count → q < s.count → p ≠ q → s.Alive p → s.Alive q →
    (s.player p).team = (s.player q).team → ¬ s.SameLane p q
  standing : ∃ p, p < s.count ∧ s.Alive p
  winner : ∀ team, s.winner = some team ↔ s.OnlyTeamLeft team

/-! ## Losing life -/

/-- `s'` is `s` after some players have lost life, and nothing else about them changed. -/
structure Weakened (s s' : State) : Prop where
  count : s'.count = s.count
  cells : s'.cells = s.cells
  player : ∀ p, ∃ life ultimateTaken, life ≤ (s.player p).life ∧
    s'.player p = { s.player p with life, ultimateTaken }

theorem Weakened.refl (s : State) : Weakened s s :=
  ⟨rfl, rfl, fun p => ⟨(s.player p).life, (s.player p).ultimateTaken, Nat.le_refl _, rfl⟩⟩

theorem Weakened.trans {a b c : State} (ab : Weakened a b) (bc : Weakened b c) : Weakened a c := by
  refine ⟨bc.count.trans ab.count, bc.cells.trans ab.cells, fun p => ?_⟩
  obtain ⟨l, u, hl, h⟩ := ab.player p
  obtain ⟨l', u', hl', h'⟩ := bc.player p
  refine ⟨l', u', ?_, ?_⟩
  · rw [h] at hl'; exact Nat.le_trans hl' hl
  · rw [h', h]

theorem weakened_defeat (s : State) (p : Pid) : Weakened s (s.defeat p) := by
  unfold defeat
  split <;> exact ⟨rfl, rfl, (Weakened.refl s).player⟩

theorem weakened_loseLife (s : State) (p : Pid) (amount : Nat) : Weakened s (s.loseLife p amount) := by
  unfold loseLife
  dsimp only
  split
  · exact .refl s
  · split
    · refine .trans (b := s.update p fun me => { me with life := 0 }) ⟨rfl, rfl, fun q => ?_⟩
        (weakened_defeat _ p)
      by_cases h : q = p
      · exact ⟨0, (s.player q).ultimateTaken, Nat.zero_le _, by simp [update, h]⟩
      · exact ⟨(s.player q).life, (s.player q).ultimateTaken, Nat.le_refl _, by simp [update, h]⟩
    · refine ⟨rfl, rfl, fun q => ?_⟩
      by_cases h : q = p
      · subst h
        exact ⟨_, (s.player q).ultimateTaken || decide ((s.player q).life - amount ≤ (s.player q).gate),
          Nat.sub_le _ amount, by simp only [update, ite_true]⟩
      · exact ⟨(s.player q).life, (s.player q).ultimateTaken, Nat.le_refl _, by simp [update, h]⟩

theorem mem_living_filter {s : State} {p : Pid} :
    p ∈ (s.pids.filter fun p => s.Alive p) ↔ p < s.count ∧ s.Alive p := by
  simp [pids]

/-- The winner is found correctly as long as somebody is left. -/
theorem lastTeam_eq_some {s : State} (standing : ∃ p, p < s.count ∧ s.Alive p) (team : Nat) :
    s.lastTeam = some team ↔ s.OnlyTeamLeft team := by
  unfold lastTeam
  split
  · next h =>
    obtain ⟨p, hp⟩ := standing
    have := mem_living_filter.mpr hp
    rw [h] at this; cases this
  · next p rest h =>
    have hp : p < s.count ∧ s.Alive p := mem_living_filter.mp (h ▸ List.mem_cons_self)
    split
    · next only =>
      constructor
      · intro e; cases e; exact only
      · intro o; rw [o p hp.1 hp.2]
    · next only =>
      constructor
      · intro e; cases e
      · intro o; exact absurd (o p hp.1 hp.2 ▸ o) only

@[simp] theorem update_count (s : State) (p : Pid) (f : Player → Player) : (s.update p f).count = s.count := rfl
@[simp] theorem update_cells (s : State) (p : Pid) (f : Player → Player) : (s.update p f).cells = s.cells := rfl
@[simp] theorem update_winner (s : State) (p : Pid) (f : Player → Player) : (s.update p f).winner = s.winner := rfl

theorem defeat_winner (s : State) (p : Pid) (open_ : s.winner = none) :
    (s.defeat p).winner = s.lastTeam := by
  unfold defeat
  split
  · next h => rw [h]
  · next h => rw [h]; exact open_

theorem defeat_player (s : State) (p : Pid) : (s.defeat p).player = s.player := by
  unfold defeat; split <;> rfl

theorem defeat_count (s : State) (p : Pid) : (s.defeat p).count = s.count := by
  unfold defeat; split <;> rfl

/-- Everything that does not depend on who has won. -/
theorem good_of_weakened {s s' : State} (good : Good s) (w : Weakened s s')
    (standing : ∃ p, p < s'.count ∧ s'.Alive p)
    (winner : ∀ team, s'.winner = some team ↔ s'.OnlyTeamLeft team) : Good s' := by
  have hc := w.count
  have key : ∀ p, (s'.player p).team = (s.player p).team ∧ (s'.player p).lane = (s.player p).lane ∧
      (s'.player p).cell = (s.player p).cell ∧ (s'.player p).foe = (s.player p).foe ∧
      (s'.player p).maxLife = (s.player p).maxLife ∧ (s'.player p).defense = (s.player p).defense ∧
      (s'.player p).maxDefense = (s.player p).maxDefense ∧ (s'.player p).life ≤ (s.player p).life := by
    intro p
    obtain ⟨l, u, hl, h⟩ := w.player p
    simp [h, hl]
  have alive : ∀ p, s'.Alive p → s.Alive p := fun p h => Nat.lt_of_lt_of_le h (key p).2.2.2.2.2.2.2
  exact {
    board := w.cells ▸ good.board
    teams := by have := good.teams; grind
    lanes := by have := good.lanes; grind
    onBoard := by have := good.onBoard; have := w.cells; grind
    lifeLimit := by have := good.lifeLimit; grind
    defenseLimit := by have := good.defenseLimit; grind
    foes := by have := good.foes; grind
    apart := by have := good.apart; grind [SameLane]
    partners := by have := good.partners; grind [SameLane]
    standing, winner }

theorem good_loseLife {s : State} (good : Good s) (p : Pid) (amount : Nat) : Good (s.loseLife p amount) := by
  refine good_of_weakened good (weakened_loseLife s p amount) ?_ ?_
  all_goals unfold loseLife; dsimp only; split
  · exact good.standing
  · next guard =>
    split
    · -- somebody of another team is left, because the game was still open
      have open_ : ∀ team, ¬ s.OnlyTeamLeft team := by
        intro team h; have := (good.winner team).mpr h; simp [this] at guard
      have := open_ (s.player p).team
      simp only [OnlyTeamLeft, Classical.not_forall] at this
      obtain ⟨q, hq, alive, other⟩ := this
      refine ⟨q, by rw [defeat_count]; exact hq, ?_⟩
      have : q ≠ p := fun h => other (h ▸ rfl)
      simpa [Alive, defeat_player, update, this] using alive
    · next more =>
      obtain ⟨q, hq, alive⟩ := good.standing
      refine ⟨q, hq, ?_⟩
      by_cases h : q = p
      · subst h; simp [Alive, update]; omega
      · simpa [Alive, update, h] using alive
  · exact good.winner
  · next guard =>
    split
    · have open_ : s.winner = none := by
        cases h : s.winner <;> simp_all
      have others : ∀ team, ¬ s.OnlyTeamLeft team := by
        intro team h; have := (good.winner team).mpr h; simp [this] at open_
      intro team
      rw [defeat_winner (s.update p fun me => { me with life := 0 }) p open_, lastTeam_eq_some]
      · simp [OnlyTeamLeft, Alive, defeat_player, defeat_count]
      · have := others (s.player p).team
        simp only [OnlyTeamLeft, Classical.not_forall] at this
        obtain ⟨q, hq, alive, other⟩ := this
        have : q ≠ p := fun h => other (h ▸ rfl)
        exact ⟨q, hq, by simpa [Alive, update, this] using alive⟩
    · next more =>
      intro team
      have := good.winner team
      have same : ∀ q, ((s.update p fun me => { me with
          life := me.life - amount
          ultimateTaken := me.ultimateTaken || decide (me.life - amount ≤ me.gate) }).Alive q ↔ s.Alive q) := by
        intro q
        by_cases h : q = p
        · subst h; simp [Alive, update]; omega
        · simp [Alive, update, h]
      have teams : ∀ q, ((s.update p fun me => { me with
          life := me.life - amount
          ultimateTaken := me.ultimateTaken || decide (me.life - amount ≤ me.gate) }).player q).team = (s.player q).team := by
        intro q; by_cases h : q = p <;> simp [update, h]
      simp only [OnlyTeamLeft, same, teams]
      exact this

/-! ## Steps that change numbers of one player -/

/-- A change to one player that leaves the place, the team and being alive as they are. -/
theorem good_update {s : State} (good : Good s) (p : Pid) (change : Player → Player)
    (team : ∀ me, (change me).team = me.team) (lane : ∀ me, (change me).lane = me.lane)
    (cell : ∀ me, (change me).cell = me.cell) (foe : ∀ me, (change me).foe = me.foe)
    (alive : 0 < (change (s.player p)).life ↔ 0 < (s.player p).life)
    (life : p < s.count → (change (s.player p)).life ≤ (change (s.player p)).maxLife)
    (defense : p < s.count → (change (s.player p)).defense ≤ (change (s.player p)).maxDefense) :
    Good (s.update p change) := by
  have key : ∀ q, ((s.update p change).player q).team = (s.player q).team ∧
      ((s.update p change).player q).lane = (s.player q).lane ∧
      ((s.update p change).player q).cell = (s.player q).cell ∧
      ((s.update p change).player q).foe = (s.player q).foe ∧
      ((s.update p change).Alive q ↔ s.Alive q) := by
    intro q
    by_cases h : q = p
    · subst h; simp [update, Alive, team, lane, cell, foe, alive]
    · simp [update, Alive, h]
  have hteam q := (key q).1
  have hlane q := (key q).2.1
  have hcell q := (key q).2.2.1
  have hfoe q := (key q).2.2.2.1
  have halive q := (key q).2.2.2.2
  exact {
    board := good.board
    teams := by simpa only [hteam, update_count, update_cells] using good.teams
    lanes := by simpa only [hlane, update_count, update_cells] using good.lanes
    onBoard := by simpa only [hcell, update_count, update_cells] using good.onBoard
    lifeLimit := by
      intro q hq
      by_cases h : q = p
      · subst h; simpa [update] using life hq
      · simpa [update, h] using good.lifeLimit q hq
    defenseLimit := by
      intro q hq
      by_cases h : q = p
      · subst h; simpa [update] using defense hq
      · simpa [update, h] using good.defenseLimit q hq
    foes := by simpa only [hfoe, hteam, update_count] using good.foes
    apart := by simpa only [SameLane, hlane, hcell, halive, update_count] using good.apart
    partners := by simpa only [SameLane, hlane, hteam, halive, update_count] using good.partners
    standing := by simpa only [halive, update_count] using good.standing
    winner := by simpa only [OnlyTeamLeft, hteam, halive, update_count, update_winner] using good.winner }

theorem good_tell {s : State} (good : Good s) (notices : List Notice) : Good (s.tell notices) :=
  { good with }

theorem good_silent {s : State} (good : Good s) : Good { s with told := [] } := { good with }

theorem good_ite {c : Prop} [Decidable c] {a b : State} (ha : c → Good a) (hb : ¬ c → Good b) :
    Good (if c then a else b) := by
  split
  · exact ha ‹_›
  · exact hb ‹_›

theorem good_heal {s : State} (good : Good s) (p : Pid) (inside : p < s.count) (amount : Nat) : Good (s.heal p amount) := by
  unfold heal
  split
  · next alive =>
    unfold Alive at alive
    apply good_update good <;> simp
    · have := good.lifeLimit p inside; omega
    · omega
    · exact good.defenseLimit p
  · exact good

theorem good_gainDefense {s : State} (good : Good s) (p : Pid) (amount : Nat) :
    Good (s.gainDefense p amount) := by
  apply good_update good <;> simp
  · exact good.lifeLimit p
  · omega

theorem good_cleanUp {s : State} (good : Good s) (p : Pid) : Good (s.cleanUp p) := by
  apply good_update good <;> simp
  exact good.lifeLimit p

theorem good_setUntouchable {s : State} (good : Good s) (p : Pid) (untouchable : Bool) :
    Good (s.setUntouchable p untouchable) := by
  apply good_update good <;> simp
  · exact good.lifeLimit p
  · exact good.defenseLimit p

theorem good_setLimits {s : State} (good : Good s) (p : Pid) (maxLife maxDefense : Nat)
    (some_ : 0 < maxLife) (enough : (s.player p).defense ≤ maxDefense) :
    Good (s.setLimits p maxLife maxDefense) := by
  apply good_update good <;> simp <;> omega

theorem good_takeDamage {s : State} (good : Good s) (source target : Pid) (amount reduction : Nat) :
    Good (s.takeDamage source target amount reduction) := by
  have : ∀ absorbed, Good (s.update target fun me => { me with defense := me.defense - absorbed }) := by
    intro absorbed
    apply good_update good <;> simp
    · exact good.lifeLimit target
    · intro h; have := good.defenseLimit target h; omega
  unfold takeDamage
  dsimp only
  exact good_ite (fun _ => good_tell (good_loseLife (this _) _ _) _) (fun _ => good_loseLife (this _) _ _)

/-! ## Movement -/

theorem good_arrive {s : State} (good : Good s) (toll : Toll) (p : Pid) : Good (s.arrive toll p) := by
  unfold arrive
  generalize (s.opponents p).filter _ = owners
  induction owners generalizing s with
  | nil => exact good
  | cons q rest next => exact next (good_loseLife (good_tell good _) _ _)

/-- Standing on another cell of the same lane is fine when nobody else is there. -/
theorem good_stand {s : State} (good : Good s) (p : Pid) (cell : Nat) (inside : cell < s.cells)
    (free : s.Alive p → ¬ s.Taken p (s.player p).lane cell) :
    Good (s.update p fun me => { me with cell }) := by
  have hcell : ∀ q, ((s.update p fun me => { me with cell }).player q).cell =
      if q = p then cell else (s.player q).cell := by intro q; by_cases h : q = p <;> simp [update, h]
  have rest : ∀ q, (s.update p fun me => { me with cell }).player q =
      { s.player q with cell := if q = p then cell else (s.player q).cell } := by
    intro q; by_cases h : q = p <;> simp [update, h]
  have halive : ∀ q, (s.update p fun me => { me with cell }).Alive q ↔ s.Alive q := by
    intro q; simp [Alive, rest]
  exact {
    board := good.board
    teams := by simpa [rest] using good.teams
    lanes := by simpa [rest] using good.lanes
    onBoard := by
      intro q hq; rw [hcell]
      split
      · exact inside
      · exact good.onBoard q hq
    lifeLimit := by simpa [rest] using good.lifeLimit
    defenseLimit := by simpa [rest] using good.defenseLimit
    foes := by simpa [rest] using good.foes
    apart := by
      intro a b ha hb hab la lb lane
      rw [halive] at la lb
      simp only [SameLane, rest] at lane
      rw [hcell, hcell]
      by_cases ea : a = p
      · subst ea
        have : b ≠ a := Ne.symm hab
        simp only [ite_true, this, ite_false]
        exact fun e => free la ⟨b, hb, this, lb, lane.symm, e.symm⟩
      · by_cases eb : b = p
        · subst eb
          simp only [ea, ite_true, ite_false]
          exact fun e => free lb ⟨a, ha, ea, la, lane, e⟩
        · simpa only [ea, eb, ite_false] using good.apart a b ha hb hab la lb lane
    partners := by
      intro a b ha hb hab la lb
      rw [halive] at la lb
      simpa [SameLane, rest] using good.partners a b ha hb hab la lb
    standing := by simpa [halive] using good.standing
    winner := by simpa only [OnlyTeamLeft, rest, halive, update_count, update_winner] using good.winner }

theorem good_moveTo {s : State} (good : Good s) (toll : Toll) (p : Pid) (cell : Int)
    (free : s.Alive p → s.OnBoard cell → ¬ s.Taken p (s.player p).lane cell.toNat) :
    Good (s.moveTo toll p cell) := by
  unfold moveTo
  refine good_ite (fun h => good_arrive (good_stand good p _ ?_ fun a => free a h.1) _ _) fun _ => good
  have := h.1; unfold OnBoard at this; omega

theorem good_walkTo {s : State} (good : Good s) (toll : Toll) (p : Pid) (cell : Int) (byAction : Bool)
    (free : s.Alive p → s.OnBoard cell → ¬ s.Taken p (s.player p).lane cell.toNat) :
    Good (s.walkTo toll p cell byAction) :=
  good_ite (fun _ => good_tell (good_moveTo good toll p cell free) _) fun _ => good_moveTo good toll p cell free

/-- Nobody else stands on the cell of a player who is in the game. -/
theorem own_cell_free {s : State} (good : Good s) (p : Pid) (inside : p < s.count) (alive : s.Alive p) :
    ¬ s.Taken p (s.player p).lane (s.player p).cell := by
  rintro ⟨q, hq, other, alive', lane, cell⟩
  exact good.apart q p hq inside other alive' alive lane cell

theorem landing_free {s : State} (good : Good s) (p : Pid) (inside : p < s.count) (alive : s.Alive p)
    (side : Side) (distance : Nat) : ¬ s.Taken p (s.player p).lane (s.landing p side distance) := by
  induction distance with
  | zero => exact own_cell_free good p inside alive
  | succ d ih =>
    unfold landing
    dsimp only
    split
    · next h => exact h.2
    · exact ih

theorem good_moveAction {s : State} (good : Good s) (toll : Toll) (p : Pid) (inside : p < s.count)
    (alive : s.Alive p) (side : Side) (distance : Nat) : Good (s.moveAction toll p side distance) :=
  good_walkTo good _ _ _ _ fun _ _ => by simpa using landing_free good p inside alive side distance

/-- The only opponent in the lane of `p` is the enemy, so nobody is behind the enemy. -/
theorem good_knockBack {s : State} (good : Good s) (toll : Toll) (p : Pid) (inside : p < s.count)
    (alive : s.Alive p) (lane : s.SameLane p (s.player p).foe) (distance : Nat) :
    Good (s.knockBack toll p distance) := by
  have foe := good.foes p inside
  have apart : s.Alive (s.player p).foe → (s.player p).cell ≠ (s.player (s.player p).foe).cell :=
    fun h => good.apart p _ inside foe.1 (fun e => foe.2 (by rw [← e])) alive h lane
  have alone : s.Alive (s.player p).foe → ∀ q, q < s.count → q ≠ (s.player p).foe → s.Alive q →
      (s.player q).lane = (s.player (s.player p).foe).lane → q = p := by
    intro foeAlive q hq other alive' lane'
    have t1 := good.teams p inside
    have t2 := good.teams q hq
    have t3 := good.teams _ foe.1
    apply Classical.byContradiction
    intro notP
    by_cases t : (s.player q).team = (s.player p).team
    · exact good.partners q p hq inside notP alive' alive t (lane'.trans lane.symm)
    · exact good.partners q _ hq foe.1 other alive' foeAlive (by omega) lane'
  unfold knockBack awayFrom
  dsimp only
  split
  all_goals
    apply good_moveTo good
    intro foeAlive _
    rintro ⟨q, hq, other, alive', lane', cell⟩
    have := alone foeAlive q hq other alive' lane'
    subst this
    have := apart foeAlive
    have := good.onBoard q hq
    have := good.onBoard _ foe.1
    simp only [Int.toNat_natCast] at cell
    split at * <;> simp_all <;> omega

/-! ## Two lanes -/

theorem mem_opponents {s : State} {p q : Pid} :
    q ∈ s.opponents p ↔ q < s.count ∧ (s.player q).team ≠ (s.player p).team ∧ s.Alive q := by
  simp [opponents, pids]

theorem foeOf_valid {s : State} (good : Good s) (p : Pid) (inside : p < s.count) :
    s.foeOf p < s.count ∧ (s.player (s.foeOf p)).team ≠ (s.player p).team := by
  unfold foeOf
  split
  · next q h =>
    have := mem_opponents.mp (List.mem_of_find?_eq_some h)
    exact ⟨this.1, this.2.1⟩
  · cases h : s.opponents p with
    | nil => exact good.foes p inside
    | cons q rest =>
      have := mem_opponents.mp (h ▸ List.mem_cons_self : q ∈ s.opponents p)
      exact ⟨this.1, this.2.1⟩

theorem good_face {s : State} (good : Good s) : Good s.face := by
  have rest : ∀ q, s.face.player q =
      { s.player q with foe := if q < s.count then s.foeOf q else (s.player q).foe } := by
    intro q; by_cases h : q < s.count <;> simp [face, h]
  have hcount : s.face.count = s.count := rfl
  have halive : ∀ q, s.face.Alive q ↔ s.Alive q := by intro q; simp [Alive, rest]
  exact {
    board := good.board
    teams := by simpa [rest, hcount] using good.teams
    lanes := by simpa [rest, hcount] using good.lanes
    onBoard := by
      intro p hp
      show (s.face.player p).cell < s.cells
      simpa [rest] using good.onBoard p hp
    lifeLimit := by simpa [rest, hcount] using good.lifeLimit
    defenseLimit := by simpa [rest, hcount] using good.defenseLimit
    foes := by
      intro p hp
      have hp : p < s.count := hp
      simpa [rest, hcount, hp] using foeOf_valid good p hp
    apart := by simpa [SameLane, rest, halive, hcount] using good.apart
    partners := by simpa [SameLane, rest, halive, hcount] using good.partners
    standing := by simpa [halive, hcount] using good.standing
    winner := by
      intro team
      have : s.face.winner = some team ↔ s.OnlyTeamLeft team := good.winner team
      simpa only [OnlyTeamLeft, rest, halive, hcount] using this }

theorem good_meet {s : State} (good : Good s) (toll : Toll) : Good (s.meet toll) := by
  unfold meet
  have := good_face good
  generalize s.face = s' at this
  generalize s.pids = players
  induction players generalizing s' with
  | nil => exact this
  | cons p rest next => exact next _ (good_ite (fun _ => good_arrive this toll p) fun _ => this)

theorem good_swapLanes {s : State} (good : Good s) (team : Nat) (can : s.CanSwitchLane team) :
    Good (s.swapLanes team) := by
  have halive : ∀ q, (s.swapLanes team).Alive q ↔ s.Alive q := fun _ => .rfl
  have hteam : ∀ q, ((s.swapLanes team).player q).team = (s.player q).team := fun _ => rfl
  have hlane : ∀ q, ((s.swapLanes team).player q).lane =
      if (s.player q).team = team then otherLane (s.player q).lane else (s.player q).lane := fun _ => rfl
  obtain ⟨_, _, free⟩ := can
  exact {
    board := good.board
    teams := good.teams
    lanes := by
      intro p hp
      have := good.lanes p hp
      rw [hlane]; unfold otherLane; split <;> omega
    onBoard := good.onBoard
    lifeLimit := good.lifeLimit
    defenseLimit := good.defenseLimit
    foes := good.foes
    apart := by
      intro p q hp hq other lp lq lane
      show (s.player p).cell ≠ (s.player q).cell
      have hlp := good.lanes p hp
      have hlq := good.lanes q hq
      unfold SameLane at lane
      rw [hlane, hlane] at lane
      by_cases tp : (s.player p).team = team <;> by_cases tq : (s.player q).team = team <;>
        simp only [tp, tq, ite_true, ite_false] at lane
      · have := good.partners p q hp hq other lp lq (tp.trans tq.symm)
        unfold SameLane at this
        unfold otherLane at lane
        omega
      · exact fun e => free p hp ⟨lp, tp⟩ ⟨q, hq, lq, tq, lane.symm, e.symm⟩
      · exact fun e => free q hq ⟨lq, tq⟩ ⟨p, hp, lp, tp, lane, e⟩
      · exact good.apart p q hp hq other lp lq lane
    partners := by
      intro p q hp hq other lp lq same
      have hlp := good.lanes p hp
      have hlq := good.lanes q hq
      have old := good.partners p q hp hq other lp lq same
      have same : (s.player p).team = (s.player q).team := same
      unfold SameLane at *
      rw [hlane, hlane, same]
      unfold otherLane
      split <;> omega
    standing := good.standing
    winner := good.winner }

theorem good_switchLane {s : State} (good : Good s) (toll : Toll) (team : Nat)
    (can : s.CanSwitchLane team) : Good (s.switchLane toll team) :=
  good_meet (good_swapLanes good team can) toll

theorem detour_lt {cells : Nat} (board : 3 ≤ cells) (team cell : Nat) : detour cells team cell < cells := by
  unfold detour startingCell
  dsimp only
  grind

theorem detour_ne {cells : Nat} (board : 3 ≤ cells) (team cell : Nat) : detour cells team cell ≠ cell := by
  unfold detour startingCell
  dsimp only
  grind

theorem unique_of_length_one {s : State} {team p q : Nat} (one : (s.living team).length = 1)
    (hp : p < s.count ∧ (s.player p).team = team ∧ s.Alive p)
    (hq : q < s.count ∧ (s.player q).team = team ∧ s.Alive q) : p = q := by
  have mem : ∀ r, r < s.count ∧ (s.player r).team = team ∧ s.Alive r → r ∈ s.living team := by
    intro r h; simp [living, pids, h]
  obtain ⟨r, h⟩ := List.length_eq_one_iff.mp one
  have a := mem p hp
  have b := mem q hq
  rw [h, List.mem_singleton] at a b
  rw [a, b]

/-- When a player has to regroup, only that player and the enemy are left. -/
theorem only_two_left {s : State} (good : Good s) (p : Pid) (must : s.MustRegroup p) (q : Pid)
    (inside : q < s.count) (alive : s.Alive q) : q = p ∨ q = (s.player p).foe := by
  obtain ⟨hp, aliveP, ⟨one0, one1⟩, foeAlive, _, _⟩ := must
  have foe := good.foes p hp
  have := good.teams p hp
  have := good.teams q inside
  have := good.teams _ foe.1
  by_cases t : (s.player q).team = 0 <;> by_cases t' : (s.player p).team = 0
  · exact .inl (unique_of_length_one one0 ⟨inside, t, alive⟩ ⟨hp, t', aliveP⟩)
  · exact .inr (unique_of_length_one one0 ⟨inside, t, alive⟩ ⟨foe.1, by omega, foeAlive⟩)
  · exact .inr (unique_of_length_one one1 ⟨inside, by omega, alive⟩ ⟨foe.1, by omega, foeAlive⟩)
  · exact .inl (unique_of_length_one one1 ⟨inside, by omega, alive⟩ ⟨hp, by omega, aliveP⟩)

theorem joinFoe_apart {s : State} (good : Good s) (p : Pid) (inside : p < s.count) :
    ((s.joinFoe p).player p).cell ≠ ((s.joinFoe p).player (s.player p).foe).cell ∧
      ((s.joinFoe p).player p).cell < s.cells := by
  have foe := good.foes p inside
  have other : (s.player p).foe ≠ p := fun e => foe.2 (by rw [e])
  have := detour_lt good.board (s.player p).team (s.player p).cell
  have := detour_ne good.board (s.player p).team (s.player p).cell
  have := good.onBoard p inside
  simp only [joinFoe, update, ite_true, other, ite_false]
  split
  · next e => exact ⟨e ▸ ‹_›, ‹_›⟩
  · exact ⟨‹_›, ‹_›⟩

theorem good_joinFoe {s : State} (good : Good s) (p : Pid) (must : s.MustRegroup p) : Good (s.joinFoe p) := by
  have inside := must.1
  have foe := good.foes p inside
  have other : (s.player p).foe ≠ p := fun e => foe.2 (by rw [e])
  have cells := joinFoe_apart good p inside
  have only := only_two_left good p must
  have same : ∀ q, ((s.joinFoe p).player q).team = (s.player q).team ∧
      ((s.joinFoe p).player q).foe = (s.player q).foe ∧ ((s.joinFoe p).Alive q ↔ s.Alive q) ∧
      ((s.joinFoe p).player q).life = (s.player q).life ∧
      ((s.joinFoe p).player q).maxLife = (s.player q).maxLife ∧
      ((s.joinFoe p).player q).defense = (s.player q).defense ∧
      ((s.joinFoe p).player q).maxDefense = (s.player q).maxDefense := by
    intro q; by_cases h : q = p <;> simp [joinFoe, update, Alive, h]
  have lane : ((s.joinFoe p).player p).lane = (s.player (s.player p).foe).lane := by simp [joinFoe, update]
  have rest : ∀ q, q ≠ p → (s.joinFoe p).player q = s.player q := by intro q h; simp [joinFoe, update, h]
  exact {
    board := good.board
    teams := by intro q hq; rw [(same q).1]; exact good.teams q hq
    lanes := by
      intro q hq
      by_cases h : q = p
      · rw [h, lane]; exact good.lanes _ foe.1
      · rw [rest q h]; exact good.lanes q hq
    onBoard := by
      intro q hq
      by_cases h : q = p
      · rw [h]; exact cells.2
      · rw [rest q h]; exact good.onBoard q hq
    lifeLimit := by intro q hq; have := good.lifeLimit q hq; have := same q; omega
    defenseLimit := by intro q hq; have := good.defenseLimit q hq; have := same q; omega
    foes := by
      intro q hq
      have := good.foes q hq
      rw [(same q).2.1, (same _).1, (same q).1]
      exact this
    apart := by
      intro a b ha hb hab la lb _
      rcases only a ha ((same a).2.2.1.mp la) with ea | ea <;>
        rcases only b hb ((same b).2.2.1.mp lb) with eb | eb
      · exact absurd (ea.trans eb.symm) hab
      · rw [ea, eb]; exact cells.1
      · rw [ea, eb]; exact cells.1.symm
      · exact absurd (ea.trans eb.symm) hab
    partners := by
      intro a b ha hb hab la lb team
      rw [(same a).1, (same b).1] at team
      rcases only a ha ((same a).2.2.1.mp la) with ea | ea <;>
        rcases only b hb ((same b).2.2.1.mp lb) with eb | eb
      · exact absurd (ea.trans eb.symm) hab
      · rw [ea, eb] at team; exact absurd team.symm foe.2
      · rw [ea, eb] at team; exact absurd team foe.2
      · exact absurd (ea.trans eb.symm) hab
    standing := ⟨p, inside, (same p).2.2.1.mpr must.2.1⟩
    winner := by
      intro t
      have : (s.joinFoe p).winner = some t ↔ s.OnlyTeamLeft t := good.winner t
      rw [this]
      constructor
      · intro h q hq la; rw [(same q).1]; exact h q hq ((same q).2.2.1.mp la)
      · intro h q hq la; rw [← (same q).1]; exact h q hq ((same q).2.2.1.mpr la) }

theorem good_regroup {s : State} (good : Good s) (toll : Toll) (p : Pid) (must : s.MustRegroup p) :
    Good (s.regroup toll p) :=
  good_meet (good_joinFoe good p must) toll

/-! ## Whole games -/

theorem good_apply {s : State} (good : Good s) (toll : Toll) (step : Step) (allowed : s.Allowed step) :
    Good (s.apply toll step) := by
  have quiet := good_silent good
  unfold apply
  cases step <;> simp only [run, Allowed] at allowed ⊢
  case loseLife => exact good_loseLife quiet _ _
  case takeDamage => exact good_takeDamage quiet _ _ _ _
  case heal => exact good_heal quiet _ allowed _
  case gainDefense => exact good_gainDefense quiet _ _
  case cleanUp => exact good_cleanUp quiet _
  case setLimits => exact good_setLimits quiet _ _ _ allowed.2.1 allowed.2.2
  case setUntouchable => exact good_setUntouchable quiet _ _
  case move => exact good_moveAction quiet _ _ allowed.1 allowed.2 _ _
  case glide => exact good_walkTo quiet _ _ _ _ fun _ => allowed.2
  case place => exact good_moveTo quiet _ _ _ fun _ => allowed.2
  case knockBack => exact good_knockBack quiet _ _ allowed.1 allowed.2.1 allowed.2.2 _
  case switchLane => exact good_switchLane quiet _ _ allowed
  case regroup => exact good_regroup quiet _ _ allowed
  case face => exact good_face quiet

theorem good_newGame (count : Nat) (limits : Pid → Limits) (size : count = 2 ∨ count = 4)
    (healthy : ∀ p, 0 < (limits p).life) : Good (newGame count limits) := by
  exact {
    board := by simp only [newGame]; split <;> omega
    teams := by intro p _; simp only [newGame]; omega
    lanes := by intro p h; simp only [newGame] at *; omega
    onBoard := by
      intro p _
      have : (newGame count limits).cells = 9 ∨ (newGame count limits).cells = 11 := by
        simp only [newGame]; split <;> simp
      show startingCell (newGame count limits).cells _ < (newGame count limits).cells
      generalize (newGame count limits).cells = cells at *
      unfold startingCell
      split <;> omega
    lifeLimit := by simp [newGame]
    defenseLimit := by simp [newGame]
    foes := by
      intro p (h : p < count)
      show p / 2 * 2 + (1 - p % 2) < count ∧ (p / 2 * 2 + (1 - p % 2)) % 2 ≠ p % 2
      omega
    apart := by
      intro p q _ _ other _ _ lane
      simp only [newGame, SameLane, startingCell] at *
      grind
    partners := by
      intro p q _ _ other _ _ team
      simp only [newGame, SameLane] at *
      omega
    standing := ⟨0, by simp only [newGame]; omega, healthy 0⟩
    winner := by
      intro team
      simp only [newGame, OnlyTeamLeft, Alive]
      refine ⟨nofun, fun h => ?_⟩
      have := h 0 (by omega) (healthy 0)
      have := h 1 (by omega) (healthy 1)
      omega }

theorem reachable_good {s : State} (reachable : Reachable s) : Good s := by
  induction reachable with
  | start count limits size healthy => exact good_newGame count limits size healthy
  | step toll step _ allowed good => exact good_apply good toll step allowed

end TwistedFables.State
