import TwistedFables.Proofs.Always

/-!
# Where the players stand, their limits, and who has won

`Good` lists what is true about them in every state of every game.
-/

namespace TwistedFables
open State

structure Good (s : State) : Prop where
  board : 3 ≤ s.cells
  onBoard : ∀ p, (s.player p).cell < s.cells
  life : ∀ p, (s.player p).life ≤ (s.player p).maxLife
  defense : ∀ p, (s.player p).defense ≤ (s.player p).maxDefense
  foes : ∀ p, (s.player (s.player p).foe).team ≠ (s.player p).team
  apart : ∀ p q, p ≠ q → s.Alive p → s.Alive q → s.SameLane p q → (s.player p).cell ≠ (s.player q).cell
  partners : ∀ p q, p ≠ q → s.Alive p → s.Alive q → (s.player p).team = (s.player q).team → ¬ s.SameLane p q
  standing : ∃ p, s.Alive p
  winner : ∀ team, s.winner = some team ↔ ∀ p, s.Alive p → (s.player p).team = team

theorem mem_pids (p : Pid) : p ∈ pids := by revert p; decide

/-- A change that leaves places, teams and who is alive as they are. -/
theorem Good.of_same {s t : State} (good : Good s) (cells : t.cells = s.cells) (winner : t.winner = s.winner)
    (same : ∀ p, (t.player p).team = (s.player p).team ∧ (t.player p).lane = (s.player p).lane ∧
      (t.player p).cell = (s.player p).cell ∧ (t.player p).foe = (s.player p).foe ∧
      (0 < (t.player p).life ↔ 0 < (s.player p).life) ∧ (t.player p).life ≤ (t.player p).maxLife ∧
      (t.player p).defense ≤ (t.player p).maxDefense) : Good t := by
  have alive : ∀ p, t.Alive p ↔ s.Alive p := fun p => (same p).2.2.2.2.1
  exact {
    board := cells ▸ good.board
    onBoard := by have := good.onBoard; grind
    life := by grind
    defense := by grind
    foes := by have := good.foes; grind
    apart := by have := good.apart; grind [SameLane]
    partners := by have := good.partners; grind [SameLane]
    standing := by have := good.standing; grind
    winner := by have := good.winner; grind }

theorem Good.update {s : State} (good : Good s) (p : Pid) (change : Player → Player)
    (same : (change (s.player p)).team = (s.player p).team ∧ (change (s.player p)).lane = (s.player p).lane ∧
      (change (s.player p)).cell = (s.player p).cell ∧ (change (s.player p)).foe = (s.player p).foe ∧
      (0 < (change (s.player p)).life ↔ 0 < (s.player p).life) ∧
      (change (s.player p)).life ≤ (change (s.player p)).maxLife ∧
      (change (s.player p)).defense ≤ (change (s.player p)).maxDefense) : Good (s.update p change) := by
  refine good.of_same rfl rfl fun q => ?_
  have := good.life q
  have := good.defense q
  by_cases h : q = p
  · subst h; simpa [State.update] using same
  · simp [State.update, *]

/-! ## Defeat and victory -/

theorem mem_left {s : State} {p : Pid} : p ∈ (pids.filter fun p => s.Alive p) ↔ s.Alive p := by
  simp [mem_pids]

/-- The winner is found correctly as long as somebody is left. -/
theorem lastTeam_eq_some {s : State} (standing : ∃ p, s.Alive p) (team : Fin 2) :
    s.lastTeam = some team ↔ ∀ p, s.Alive p → (s.player p).team = team := by
  unfold lastTeam
  split
  · next h =>
    obtain ⟨p, hp⟩ := standing
    have := mem_left.mpr hp
    rw [h] at this; cases this
  · next p rest h =>
    have hp : s.Alive p := mem_left.mp (h ▸ List.mem_cons_self)
    split
    · next only =>
      exact ⟨fun e q hq => by cases e; exact only q (mem_pids q) hq, fun o => by rw [o p hp]⟩
    · next only =>
      exact ⟨nofun, fun o => absurd (fun q _ hq => (o q hq).trans (o p hp).symm) only⟩

theorem lastTeam_eq_none {s : State} (standing : ∃ p, s.Alive p) (none : s.lastTeam = none) (team : Fin 2) :
    ¬ ∀ p, s.Alive p → (s.player p).team = team := by
  rw [← lastTeam_eq_some standing, none]; nofun

theorem Good.defeat {s : State} (good : Good s) (p : Pid) (alive : s.Alive p) (isOpen : s.winner = none) :
    Good (Op.apply s (.life p 0)) := by
  have others : ¬ ∀ q, s.Alive q → (s.player q).team = (s.player p).team := by
    rw [← good.winner, isOpen]; nofun
  have left : ∃ q, q ≠ p ∧ s.Alive q := by
    refine Classical.byContradiction fun no => others fun q hq => ?_
    by_cases e : q = p
    · rw [e]
    · exact absurd ⟨q, e, hq⟩ no
  let t := s.update p fun me => { me with life := 0 }
  have alive' : ∀ q, t.Alive q ↔ q ≠ p ∧ s.Alive q := by
    intro q; by_cases e : q = p <;> simp [t, State.Alive, State.update, e]
  have same : ∀ q, (t.player q).team = (s.player q).team ∧ (t.player q).lane = (s.player q).lane ∧
      (t.player q).cell = (s.player q).cell ∧ (t.player q).foe = (s.player q).foe ∧
      (t.player q).life ≤ (t.player q).maxLife ∧ (t.player q).defense ≤ (t.player q).maxDefense := by
    intro q
    have := good.life q
    have := good.defense q
    by_cases e : q = p <;> simp [t, State.update, e] <;> grind
  have standing : ∃ q, t.Alive q := by obtain ⟨q, hq⟩ := left; exact ⟨q, (alive' q).mpr hq⟩
  have result : ∀ (u : State), u.cells = s.cells → u.player = t.player →
      (∀ team, u.winner = some team ↔ ∀ q, t.Alive q → (t.player q).team = team) → Good u := by
    intro u cells player winner
    have alive'' : ∀ q, u.Alive q ↔ q ≠ p ∧ s.Alive q := by intro q; rw [← alive']; simp [State.Alive, player]
    have same' := same
    rw [← player] at same'
    exact {
      board := cells ▸ good.board
      onBoard := by have := good.onBoard; grind
      life := by grind
      defense := by grind
      foes := by have := good.foes; grind
      apart := by have := good.apart; grind [SameLane]
      partners := by have := good.partners; grind [SameLane]
      standing := by grind
      winner := by intro team; rw [winner]; simp only [alive', alive'', player] }
  have run : Op.apply s (.life p 0) = match t.lastTeam with
      | some team => { t with winner := some team }
      | none => { t with lastFallen := some p } := by
    simp only [Op.apply, alive, isOpen, not_true, ite_false, ite_true, Option.isSome_none, Bool.false_eq_true]
    rfl
  rw [run]
  split
  · next team h => exact result _ rfl rfl fun other => by rw [← lastTeam_eq_some standing, h]
  · next h =>
    refine result _ rfl rfl fun other => ?_
    rw [← lastTeam_eq_some standing, h]
    show s.winner = _ ↔ _
    rw [isOpen]

/-! ## Moving -/

/-- Standing on another cell of the same lane is fine when nobody else is there. -/
theorem Good.stand {s : State} (good : Good s) (p : Pid) (cell : Nat)
    (can : s.CanStand p (s.player p).lane cell) : Good (s.update p fun me => { me with cell }) := by
  have rest : ∀ q, (s.update p fun me => { me with cell }).player q =
      { s.player q with cell := if q = p then cell else (s.player q).cell } := by
    intro q; by_cases h : q = p <;> simp [State.update, h]
  have alive : ∀ q, (s.update p fun me => { me with cell }).Alive q ↔ s.Alive q := by
    intro q; simp [State.Alive, rest]
  have free : ∀ q, q ≠ p → s.Alive q → s.SameLane q p → (s.player q).cell ≠ cell := by
    intro q other hq lane e
    exact can.2 ⟨q, mem_pids q, other, hq, lane, by simpa using e⟩
  have inside : cell < s.cells := by have := can.1; unfold OnBoard at this; omega
  exact {
    board := good.board
    onBoard := by
      intro q; rw [rest]; dsimp only
      split
      · exact inside
      · exact good.onBoard q
    life := by simpa [rest] using good.life
    defense := by simpa [rest] using good.defense
    foes := by simpa [rest] using good.foes
    apart := by
      have := good.apart
      simp only [alive, SameLane, rest] at *
      grind
    partners := by simpa [alive, SameLane, rest] using good.partners
    standing := by simpa [alive] using good.standing
    winner := by
      intro team
      simp only [alive, rest]
      exact good.winner team }

theorem foeOf_opposes {s : State} (good : Good s) (p : Pid) :
    (s.player (s.foeOf p)).team ≠ (s.player p).team := by
  unfold foeOf
  split
  · next q h => have := List.find?_some h; simp only [decide_eq_true_eq] at this; exact this.1.1
  · cases h : pids.find? fun q => s.Opposes q p with
    | none => exact good.foes p
    | some q => have := List.find?_some h; simp only [decide_eq_true_eq] at this; exact this.1

theorem Good.face {s : State} (good : Good s) : Good (Op.apply s .face) :=
  { board := good.board
    onBoard := good.onBoard
    life := good.life
    defense := good.defense
    foes := foeOf_opposes good
    apart := good.apart
    partners := good.partners
    standing := good.standing
    winner := good.winner }

/-! ## Two lanes -/

theorem other_lane {a b : Fin 2} (h : a ≠ b) : otherLane a = b := by revert a b; decide
theorem otherLane_ne (a : Fin 2) : otherLane a ≠ a := by revert a; decide
theorem otherLane_inj {a b : Fin 2} (h : otherLane a = otherLane b) : a = b := by revert a b; decide
theorem two_teams {a b c : Fin 2} (h : a ≠ b) (k : c ≠ b) : a = c := by revert a b c; decide

theorem Good.swapLanes {s : State} (good : Good s) (team : Fin 2) (can : s.CanSwitchLane team) :
    Good (Op.apply s (.swapLanes team)) := by
  simp only [Op.apply, can, ite_true]
  have free := can.2.2
  exact {
    board := good.board
    onBoard := good.onBoard
    life := good.life
    defense := good.defense
    foes := good.foes
    apart := by
      intro p q other lp lq lane
      show (s.player p).cell ≠ (s.player q).cell
      replace lane : (if (s.player p).team = team then otherLane (s.player p).lane else (s.player p).lane) =
        (if (s.player q).team = team then otherLane (s.player q).lane else (s.player q).lane) := lane
      by_cases tp : (s.player p).team = team <;> by_cases tq : (s.player q).team = team <;>
        simp only [tp, tq, ite_true, ite_false] at lane
      · exact good.apart p q other lp lq (otherLane_inj lane)
      · exact fun e => free p (mem_pids p) ⟨lp, tp⟩ ⟨q, mem_pids q, lq, tq, lane.symm, e.symm⟩
      · exact fun e => free q (mem_pids q) ⟨lq, tq⟩ ⟨p, mem_pids p, lp, tp, lane, e⟩
      · exact good.apart p q other lp lq lane
    partners := by
      intro p q other lp lq same
      replace same : (s.player p).team = (s.player q).team := same
      have old := good.partners p q other lp lq same
      show ¬ (if (s.player p).team = team then otherLane (s.player p).lane else (s.player p).lane) =
        (if (s.player q).team = team then otherLane (s.player q).lane else (s.player q).lane)
      rw [same]
      split
      · exact fun e => old (otherLane_inj e)
      · exact old
    standing := good.standing
    winner := good.winner }

theorem detour_lt {cells : Nat} (board : 3 ≤ cells) (team : Fin 2) (cell : Nat) : detour cells team cell < cells := by
  unfold detour startingCell
  dsimp only
  grind

theorem detour_ne {cells : Nat} (board : 3 ≤ cells) (team : Fin 2) (cell : Nat) : detour cells team cell ≠ cell := by
  unfold detour startingCell
  dsimp only
  grind

/-- When a player has to regroup, only that player and the enemy are left. -/
theorem only_two_left {s : State} (p : Pid) (must : s.MustRegroup p) (q : Pid) (alive : s.Alive q) :
    q = p ∨ q = s.foe p := by
  obtain ⟨aliveP, ⟨one0, one1⟩, ⟨other, foeAlive⟩, _, _⟩ := must
  have one : ∀ team, (s.living team).length = 1 := by
    intro team
    match team with
    | 0 => exact one0
    | 1 => exact one1
  have unique : ∀ a b, s.Alive a → s.Alive b → (s.player a).team = (s.player b).team → a = b := by
    intro a b ha hb same
    obtain ⟨r, h⟩ := List.length_eq_one_iff.mp (one (s.player b).team)
    have ma : a ∈ s.living (s.player b).team := by simp [living, mem_pids, ha, same]
    have mb : b ∈ s.living (s.player b).team := by simp [living, mem_pids, hb]
    rw [h, List.mem_singleton] at ma mb
    rw [ma, mb]
  by_cases t : (s.player q).team = (s.player p).team
  · exact .inl (unique _ _ alive aliveP t)
  · exact .inr (unique _ _ alive foeAlive (two_teams t other))

theorem Good.joinFoe {s : State} (good : Good s) (p : Pid) (must : s.MustRegroup p) :
    Good (Op.apply s (.joinFoe p)) := by
  have other : s.foe p ≠ p := fun e => must.2.2.1.1 (by rw [e])
  have only := only_two_left p must
  have onBoard := good.onBoard
  have lt := detour_lt good.board (s.player p).team (s.player p).cell
  have ne := detour_ne good.board (s.player p).team (s.player p).cell
  simp only [Op.apply, must, ite_true]
  generalize ht : s.update p _ = t
  have hp : t.player p = { s.player p with
      lane := (s.player (s.foe p)).lane
      cell := if (s.player p).cell = (s.player (s.foe p)).cell
        then detour s.cells (s.player p).team (s.player p).cell else (s.player p).cell } := by
    rw [← ht]; simp [State.update]
  have hq : ∀ q, q ≠ p → t.player q = s.player q := by intro q h; rw [← ht]; simp [State.update, h]
  have cells : t.cells = s.cells := by rw [← ht]; rfl
  have winner : t.winner = s.winner := by rw [← ht]; rfl
  have alive : ∀ q, t.Alive q ↔ s.Alive q := by
    intro q; by_cases h : q = p
    · subst h; simp [State.Alive, hp]
    · simp [State.Alive, hq q h]
  have team : ∀ q, (t.player q).team = (s.player q).team := by
    intro q; by_cases h : q = p
    · subst h; rw [hp]
    · rw [hq q h]
  have gap : (t.player p).cell ≠ (t.player (s.foe p)).cell := by
    rw [hq _ other, hp]; dsimp only; split <;> omega
  exact {
    board := cells ▸ good.board
    onBoard := by
      intro q; rw [cells]
      by_cases h : q = p
      · subst h; rw [hp]; dsimp only; split
        · exact lt
        · exact onBoard _
      · rw [hq q h]; exact onBoard q
    life := by
      intro q; by_cases h : q = p
      · subst h; rw [hp]; exact good.life _
      · rw [hq q h]; exact good.life q
    defense := by
      intro q; by_cases h : q = p
      · subst h; rw [hp]; exact good.defense _
      · rw [hq q h]; exact good.defense q
    foes := by
      intro q
      have : (t.player q).foe = (s.player q).foe := by
        by_cases h : q = p
        · subst h; rw [hp]
        · rw [hq q h]
      rw [this, team, team]; exact good.foes q
    apart := by
      intro a b ab la lb _
      rcases only a ((alive a).mp la) with ea | ea <;> rcases only b ((alive b).mp lb) with eb | eb <;>
        subst_vars
      · exact absurd rfl ab
      · exact gap
      · exact gap.symm
      · exact absurd rfl ab
    partners := by
      intro a b ab la lb same
      rw [team, team] at same
      have foes := good.foes p
      rcases only a ((alive a).mp la) with ea | ea <;> rcases only b ((alive b).mp lb) with eb | eb <;>
        subst_vars
      · exact absurd rfl ab
      · exact absurd same.symm foes
      · exact absurd same foes
      · exact absurd rfl ab
    standing := ⟨p, (alive p).mpr must.1⟩
    winner := by intro x; rw [winner]; simp only [alive, team]; exact good.winner x }

/-! ## Every operation -/

theorem Good.op (op : Op) (s : State) (good : Good s) : Good (op.apply s) := by
  have life := good.life
  have defense := good.defense
  have plain : ∀ t : State, t.cells = s.cells → t.winner = s.winner → t.player = s.player → Good t := by
    intro t cells winner player
    exact good.of_same cells winner fun p => by rw [player]; exact ⟨rfl, rfl, rfl, rfl, .rfl, life p, defense p⟩
  cases op with
  | moveCard source index target => unfold Op.apply; dsimp only; (repeat' split) <;> exact plain _ rfl rfl rfl
  | life p value =>
    by_cases alive : s.Alive p
    · by_cases zero : value = 0
      · subst zero
        cases h : s.winner with
        | none => exact good.defeat p alive h
        | some team => simpa [Op.apply, alive, h] using good
      · simp only [Op.apply, alive, zero, not_true, ite_false]
        have := life p
        unfold State.Alive at alive
        refine good.update p _ ?_; simp; have := defense p; omega
    · simpa [Op.apply, alive] using good
  | limitLife p limit =>
    simp only [Op.apply]
    split
    · exact good
    · refine good.update p _ ?_; simp; have := defense p; omega
  | takeUltimate p => unfold Op.apply; refine good.update p _ ?_; simp [life p, defense p]
  | defense p value => unfold Op.apply; refine good.update p _ ?_; simp [life p]; omega
  | raiseDefense p => unfold Op.apply; refine good.update p _ ?_; simp [life p]; have := defense p; omega
  | count p counter value => unfold Op.apply; refine good.update p _ ?_; cases counter <;> simp [life p, defense p]
  | stand p cell =>
    simp only [Op.apply]
    split
    · next can => exact good.stand p cell can
    · exact good
  | face => exact good.face
  | swapLanes team =>
    by_cases can : s.CanSwitchLane team
    · exact good.swapLanes team can
    · simpa [Op.apply, can] using good
  | joinFoe p =>
    by_cases must : s.MustRegroup p
    · exact good.joinFoe p must
    · simpa [Op.apply, must] using good
  | tentacle p which cell =>
    unfold Op.apply
    refine good.update p _ ?_
    split
    · simp [life p, defense p]
    · split
      · simp [life p, defense p]
      · split <;> simp [life p, defense p]
  | liftTentacles p => unfold Op.apply; refine good.update p _ ?_; simp [life p, defense p]
  | addToken p => unfold Op.apply; refine good.update p _ ?_; split <;> simp [life p, defense p]
  | token p which change => unfold Op.apply; refine good.update p _ ?_; simp [life p, defense p]
  | things p change => unfold Op.apply; refine good.update p _ ?_; simp [life p, defense p]
  | _ => exact plain _ rfl rfl rfl

theorem good_invariant : Invariant Good :=
  ⟨Good.op, fun _ _ _ good => good.of_same rfl rfl fun p => ⟨rfl, rfl, rfl, rfl, .rfl, good.life p, good.defense p⟩⟩

theorem Character.life_pos (who : Character) : 0 < who.values.life := by cases who <;> decide

theorem good_start (setup : Setup) (luck : Nat → Nat) : Good (setup.table luck) := by
  have player : ∀ p, (setup.table luck).player p = setup.player p := fun _ => rfl
  have life := Character.life_pos
  have start : ∀ team, startingCell setup.cells team < setup.cells := by
    intro team; unfold Setup.cells startingCell; grind
  have alive : ∀ p, (setup.table luck).Alive p ↔ p.val < setup.seats := by
    intro p; simp only [State.Alive, player, Setup.player]; split <;> simp [*]
  have lane : ∀ p : Pid, p.val < setup.seats → (setup.player p).lane = if p.val < 2 then 0 else 1 := by
    intro p h; simp [Setup.player, h]
  have team : ∀ p : Pid, (setup.player p).team = if p.val % 2 = 0 then 0 else 1 := by
    intro p; simp only [Setup.player]; split <;> rfl
  have foe : ∀ p : Pid, (setup.player p).foe = if p.val % 2 = 0 then p + 1 else p - 1 := by
    intro p; simp only [Setup.player]; split <;> rfl
  have cell : ∀ p : Pid, p.val < setup.seats → (setup.player p).cell = startingCell setup.cells (setup.player p).team := by
    intro p h; rw [team]; simp [Setup.player, h]
  exact {
    board := by show 3 ≤ setup.cells; unfold Setup.cells; split <;> omega
    onBoard := by
      intro p; rw [player]
      by_cases h : p.val < setup.seats
      · rw [cell p h]; exact start _
      · simp only [Setup.player, h, ite_false]; show 0 < setup.cells; unfold Setup.cells; split <;> omega
    life := by intro p; rw [player]; simp only [Setup.player]; split <;> simp
    defense := by intro p; rw [player]; simp only [Setup.player]; split <;> simp
    foes := by simp only [player, foe, team]; decide
    apart := by
      intro p q other lp lq same
      rw [alive] at lp lq
      simp only [SameLane, player, lane p lp, lane q lq] at same
      rw [player, player, cell p lp, cell q lq, team, team]
      have : startingCell setup.cells 0 ≠ startingCell setup.cells 1 := by
        unfold startingCell Setup.cells; cases setup.teams <;> decide
      have two : ∀ p q : Pid, p ≠ q → (if p.val < 2 then 0 else 1 : Fin 2) = (if q.val < 2 then 0 else 1) →
          (p.val % 2 = 0 ↔ ¬ q.val % 2 = 0) := by decide
      have := two p q other same
      by_cases h : q.val % 2 = 0 <;> simp_all [eq_comm]
    partners := by
      intro p q other lp lq same
      rw [alive] at lp lq
      simp only [SameLane, player, lane p lp, lane q lq, team] at *
      have two : ∀ p q : Pid, p ≠ q → (if p.val % 2 = 0 then 0 else 1 : Fin 2) = (if q.val % 2 = 0 then 0 else 1) →
          ¬ (if p.val < 2 then 0 else 1 : Fin 2) = (if q.val < 2 then 0 else 1) := by decide
      exact two p q other same
    standing := ⟨0, (alive 0).mpr (by unfold Setup.seats; split <;> decide)⟩
    winner := by
      intro t
      refine ⟨nofun, fun h => ?_⟩
      have h0 := h 0 ((alive 0).mpr (by unfold Setup.seats; split <;> decide))
      have h1 := h 1 ((alive 1).mpr (by unfold Setup.seats; split <;> decide))
      rw [player, team] at h0 h1
      simp at h0 h1
      rw [← h0] at h1; exact absurd h1 (by decide) }

/-- In every state of every game. -/
theorem reachable_good {setup : Setup} {luck : Nat → Nat} {s : State} (h : Reachable setup luck s) : Good s :=
  good_invariant.always (good_start setup luck) h

end TwistedFables
