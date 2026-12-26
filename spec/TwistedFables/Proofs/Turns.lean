import TwistedFables.Proofs.Progress

/-!
# Turns follow each other for ever
-/

namespace TwistedFables
open State Rule

/-- Operations that only move cards. -/
def OnlyCards : Op → Prop
  | .moveCard _ _ _ | .shuffle _ => True
  | _ => False

/-- Only the cards have moved. -/
def CardsMoved (s t : State) : Prop := ∃ pile drawn, t = { s with pile, drawn }

theorem Rule.Uses.cardsMoved {α : Type} {rule : Rule α} (h : rule.Uses OnlyCards) (s : State) :
    CardsMoved s (rule.after s) := by
  refine h.leads (fun s => ⟨s.pile, s.drawn, rfl⟩) ?_ ?_ s
  · rintro a b c ⟨p, d, rfl⟩ ⟨p', d', rfl⟩; exact ⟨p', d', rfl⟩
  · intro op h s
    cases op with
    | moveCard => simp only [Op.apply]; (repeat' split) <;> exact ⟨_, _, rfl⟩
    | shuffle => exact ⟨_, _, rfl⟩
    | _ => exact absurd h id

theorem refill_moves_cards : Relics.refill.Uses OnlyCards := by follow_ops

/-- As long as nobody has won, both teams have somebody who can play. -/
theorem both_teams_play {s : State} (good : Good s) (isOpen : s.winner = none) (team : Fin 2) :
    ∃ p, s.Alive p ∧ (s.player p).team = team := by
  have := mt (good.winner (otherLane team)).mpr (by rw [isOpen]; nofun)
  refine Classical.byContradiction fun none => this fun p alive => ?_
  have : (s.player p).team ≠ team := fun e => none ⟨p, alive, e⟩
  exact (other_lane this.symm).symm

/-- 只剩一個玩家的隊伍其僅剩的玩家代替被戰敗的玩家進行回合. -/
theorem playerFor_plays {s : State} (good : Good s) (isOpen : s.winner = none) (seat : Nat) :
    s.Alive (s.playerFor seat) ∧ (s.player (s.playerFor seat)).team = (s.player (s.seated seat)).team := by
  unfold playerFor
  dsimp only
  split
  · next h => exact ⟨h, rfl⟩
  · obtain ⟨q, alive, team⟩ := both_teams_play good isOpen (s.player (s.seated seat)).team
    cases h : pids.find? fun q => (s.player q).team = (s.player (s.seated seat)).team ∧ s.Alive q with
    | none => rw [List.find?_eq_none] at h; simpa [team, alive] using h q (mem_pids q)
    | some r => have := List.find?_some h; simp only [decide_eq_true_eq] at this; exact ⟨this.2, this.1⟩

/-- Who comes after a turn of `p`. -/
def State.next (s : State) (p : Pid) : Pid :=
  if s.Alive p ∧ (s.things p).party then p else s.playerFor ((s.seat + 1) % s.seats)

theorem nextTurn_run (s : State) (p : Pid) :
    ((nextTurn p).after s).coming = s.coming ++ [⟨s.next p, .startTurn⟩] ∧ ((nextTurn p).after s).winner = s.winner ∧
      (∀ q, ((nextTurn p).after s).Alive q ↔ s.Alive q) ∧
      ((nextTurn p).after s).seat = if s.Alive p ∧ (s.things p).party then s.seat else (s.seat + 1) % s.seats := by
  unfold nextTurn State.next Rule.after
  rw [run_bind]
  obtain ⟨pile, drawn, h⟩ := refill_moves_cards.cardsMoved s
  unfold Rule.after at h
  rw [h]
  simp only [↓run_table_bind]
  have alive : ({ s with pile, drawn } : State).Alive p ↔ s.Alive p := .rfl
  by_cases a : s.Alive p <;> by_cases b : (s.things p).party = true
  all_goals
    simp only [State.Alive, State.things] at a b ⊢
    simp only [a, b, ite_true, ite_false, and_self, and_true, and_false, Bool.false_eq_true]
    refine ⟨rfl, rfl, fun q => ?_, rfl⟩
    try exact Iff.rfl
  all_goals
    show 0 < (if q = p then _ else s.player q).life ↔ _
    split <;> exact Iff.rfl

/-! ## From one decision to the next -/

variable {setup : Setup} {luck : Nat → Nat}

theorem list_finishes {s : State} (h : Reachable setup luck s) (planned rest : List Step)
    (agenda : s.agenda = planned ++ rest) : Finishes s rest :=
  finishes_all (Kind := fun _ => True)
    (fun t runs step rest _ agenda =>
      step_finishes setup luck t.left step.task t step rest (runs.reachable h) (Nat.le_refl _) rfl agenda)
    planned rest (fun _ _ => trivial) s (.refl s) agenda

/-- Between two cards everybody finds the enemy, and then the step begins, unless its player has
been defeated. -/
theorem finds_the_enemy (left : Nat) {s : State} (h : Reachable setup luck s) (enough : s.left ≤ left)
    {step : Step} {rest : List Step} (between : step.task.endsCard) (agenda : s.agenda = step :: rest) :
    ∃ t, Runs s t ∧ (t.Waits ∨ (t.agenda = step :: rest ∧ (t.Settled ∨ (¬ t.Alive step.who ∧ step.task ≠ .nextTurn)))) := by
  induction left using Nat.strongRecOn generalizing s with
  | ind left fewer =>
  by_cases waits : s.Waits
  · exact ⟨s, .refl s, .inl waits⟩
  by_cases dead : ¬ s.Alive step.who ∧ step.task ≠ .nextTurn
  · exact ⟨s, .refl s, .inr ⟨agenda, .inr dead⟩⟩
  by_cases settled : s.Settled
  · exact ⟨s, .refl s, .inr ⟨agenda, .inl settled⟩⟩
  have run : s.advance = s.carry (step :: rest) settle := by
    unfold State.advance; rw [agenda]
    simp only [dead, between, settled, not_false_eq_true, and_self, ite_true, ite_false]
  have reachable := Reachable.advance h waits
  obtain ⟨planned, _, agenda', isComing⟩ :=
    carry_agenda (settle_plans (Kind := fun task => task = .takeUltimate) rfl) s (step :: rest)
  have start : Good { s with agenda := step :: rest, coming := [] } := good_invariant.agenda _ _ _ (reachable_good h)
  rcases settle_settles start with done | over
  · rcases (settle_pays { s with agenda := step :: rest, coming := [] }).2 with none | less
    · rw [none] at isComing
      rw [isComing, ← run] at agenda'
      exact ⟨s.advance, .step waits (.refl _), .inr ⟨agenda', .inl (by rw [run]; exact done)⟩⟩
    · rw [← run] at agenda'
      obtain ⟨t, runs, waits' | agenda⟩ := list_finishes reachable planned _ agenda'
      · exact ⟨t, .step waits runs, .inl waits'⟩
      · have : s.advance.left < s.left := by rw [run]; exact less
        have := runs.lasts.left_le
        obtain ⟨u, runs', end_⟩ := fewer t.left (by omega) (runs.reachable reachable) (Nat.le_refl _) agenda
        exact ⟨u, .step waits (runs.trans runs'), end_⟩
  · exact ⟨s.advance, .step waits (.refl _), .inl (.inl (by rw [run]; exact over))⟩

/-- The game never stands still and never runs in circles: after finitely many steps somebody has to
decide, or somebody has won. -/
theorem comes_to_a_decision {s : State} (h : Reachable setup luck s) : ∃ t, Runs s t ∧ t.Waits := by
  suffices ∀ n, ∀ s, Reachable setup luck s → s.standing ≤ n → ∃ t, Runs s t ∧ t.Waits from this _ s h (Nat.le_refl _)
  intro n
  induction n using Nat.strongRecOn with
  | ind n fewer =>
  intro s h enough
  -- it is enough to come to a state in which somebody more has been defeated
  have lost : ∀ {t u : State} (q : Pid), Runs s t → t.Alive q → Runs t u → ¬ u.Alive q → ∃ v, Runs s v ∧ v.Waits := by
    intro t u q runs alive runs' dead
    have := runs'.lasts.standing_lt q alive dead
    have := runs.lasts.standing_le
    obtain ⟨v, runs'', waits⟩ := fewer u.standing (by omega) u ((runs.trans runs').reachable h) (Nat.le_refl _)
    exact ⟨v, (runs.trans runs').trans runs'', waits⟩
  -- what is on the agenda comes first
  obtain ⟨a, sa, waits | empty⟩ := list_finishes h s.agenda [] (by simp)
  · exact ⟨a, sa, waits⟩
  by_cases wa : a.Waits
  · exact ⟨a, sa, wa⟩
  have hb : a.advance.agenda = [⟨a.turnPlayer, .nextTurn⟩] := by unfold State.advance; rw [empty]
  have sb := sa.trans (.step wa (.refl _))
  -- the next turn
  obtain ⟨c, bc, wc | ⟨hc, settled⟩⟩ := finds_the_enemy _ (sb.reachable h) (Nat.le_refl _) rfl hb
  · exact ⟨c, sb.trans bc, wc⟩
  have sc := sb.trans bc
  by_cases wc : c.Waits
  · exact ⟨c, sc, wc⟩
  have good := reachable_good (sc.reachable h)
  have isOpen : c.winner = none := by
    cases e : c.winner with
    | none => rfl
    | some team => exact absurd (.inl (by simp [isOver, e])) wc
  have settled : c.Settled := settled.resolve_right fun h => h.2 rfl
  have turn := nextTurn_run { c with agenda := [], coming := [] } a.turnPlayer
  have alive : c.Alive (c.next a.turnPlayer) := by
    unfold State.next
    split
    · next h => exact h.1
    · exact (playerFor_plays good isOpen _).1
  have run : c.advance = c.carry [] (nextTurn a.turnPlayer) := by
    unfold State.advance; rw [hc]; simp [settled, perform, Task.isAutomatic]
  have hd : c.advance.agenda = [⟨c.next a.turnPlayer, .startTurn⟩] := by
    rw [run]
    show ((nextTurn _).after _).coming ++ ((nextTurn _).after _).agenda = _
    obtain ⟨_, _, h, k⟩ := carry_agenda (Kind := fun _ => True) (rule := nextTurn a.turnPlayer)
      (Plans.mono (perform_plans a.turnPlayer .nextTurn) fun _ _ => trivial) c []
    rw [k] at h
    exact h.trans (by rw [turn.1]; rfl)
  have aliveD : c.advance.Alive (c.next a.turnPlayer) := by rw [run]; exact (turn.2.2.1 _).mpr alive
  generalize c.next a.turnPlayer = q at hd aliveD
  have sd := sc.trans (.step wc (.refl _))
  generalize c.advance = d at hd aliveD sd
  obtain ⟨e, de, we | ⟨he, settledE⟩⟩ := finds_the_enemy _ (sd.reachable h) (Nat.le_refl _) rfl hd
  · exact ⟨e, sd.trans de, we⟩
  rcases settledE with settledE | dead
  case inr => exact lost q sd aliveD de dead.1
  have se := sd.trans de
  by_cases we : e.Waits
  · exact ⟨e, se, we⟩
  by_cases aliveE : e.Alive q
  case neg => exact lost q sd aliveD de aliveE
  -- the turn begins, and its menu comes last
  have run : e.advance = e.carry [] (startTurn q) := by
    unfold State.advance; rw [he]; simp [settledE, aliveE, perform, Task.isAutomatic]
  obtain ⟨planned, hf⟩ : ∃ planned, e.advance.agenda = planned ++ [⟨q, .menu⟩] := by
    obtain ⟨_, _, h, k⟩ := carry_agenda (Kind := fun _ => True) (rule := startTurn q)
      (Plans.mono (perform_plans q .startTurn) fun _ _ => trivial) e []
    rw [k, ← run, List.append_nil] at h
    refine ⟨((lastingEffects q).after (Op.apply { e with agenda := [], coming := [] } (.startTurn q))).coming ++ [⟨q, .cleanUp⟩],
      h.trans ?_⟩
    unfold startTurn Rule.after
    rw [run_op_bind, run_bind]
    show (_ ++ [_]) ++ [_] = _
    rfl
  have sf := se.trans (.step we (.refl _))
  have ef := de.trans (.step we (.refl _))
  generalize e.advance = f at hf sf ef
  obtain ⟨g, fg, wg | hg⟩ := list_finishes (sf.reachable h) planned _ hf
  · exact ⟨g, sf.trans fg, wg⟩
  have sg := sf.trans fg
  obtain ⟨i, gi, wi | ⟨hi, settledI⟩⟩ := finds_the_enemy _ (sg.reachable h) (Nat.le_refl _) rfl hg
  · exact ⟨i, sg.trans gi, wi⟩
  by_cases aliveI : i.Alive q
  · refine ⟨i, sg.trans gi, .inr ?_⟩
    rw [hi]
    exact ⟨aliveI, rfl, by simpa using settledI.resolve_right fun h => h.1 aliveI⟩
  · exact lost q sd aliveD (ef.trans (fg.trans gi)) aliveI

end TwistedFables
