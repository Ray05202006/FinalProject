import TwistedFables.Proofs.Turns

/-!
# The steps of a turn

A turn consists of 開始, 清理, 行動, 結束 and what comes with them. These steps are never planned by a
card, and all of them belong to the player whose turn it is.
-/

namespace TwistedFables
open State Rule

/-- The steps of a turn, and not those of a card. -/
def Task.ofTurn (task : Task) : Prop := 20 ≤ task.rank

instance (task : Task) : Decidable task.ofTurn := inferInstanceAs (Decidable (_ ≤ _))

/-- What no step of a card can touch. -/
def SameTurn (s t : State) : Prop := t.turnPlayer = s.turnPlayer ∧ t.seat = s.seat ∧ t.turnNumber = s.turnNumber

theorem plans_same_turn {α : Type} {Kind : Task → Prop} (notStart : ¬ Kind .startTurn) (notCleanUp : ¬ Kind .cleanUp)
    {rule : Rule α} (plans : rule.Plans Kind) (s : State) : SameTurn s (rule.after s) := by
  refine plans.leads (fun _ => ⟨rfl, rfl, rfl⟩) ?_ ?_ s
  · rintro a b c ⟨h1, h2, h3⟩ ⟨k1, k2, k3⟩; exact ⟨k1.trans h1, k2.trans h2, k3.trans h3⟩
  · intro op kind s
    cases op with
    | startTurn => exact absurd kind notCleanUp
    | nextSeat => exact absurd kind notStart
    | moveCard => simp only [Op.apply]; (repeat' split) <;> exact ⟨rfl, rfl, rfl⟩
    | life =>
      simp only [Op.apply]
      repeat' split
      all_goals exact ⟨rfl, rfl, rfl⟩
    | limitLife | stand | swapLanes | joinFoe => simp only [Op.apply]; split <;> exact ⟨rfl, rfl, rfl⟩
    | _ => exact ⟨rfl, rfl, rfl⟩

/-- The steps that a turn waits for. There is never more than one of them, and it comes last. -/
def Task.closes : Task → Bool
  | .startTurn | .menu | .focus | .endTurn | .nextTurn => true
  | _ => false

/-- An agenda in the turn of `p`: steps of cards, steps of this turn, and at the end the one that the
turn waits for, or the beginning of the next turn. -/
def Orderly (agenda : List Step) (p : Pid) : Prop :=
  (∃ q before, agenda = before ++ [⟨q, .startTurn⟩] ∧ ∀ step ∈ before, ¬ step.task.ofTurn) ∨
    ∃ before last, agenda = before ++ last ∧ last.length ≤ 1 ∧
      (∀ step ∈ before, step.task.closes = false ∧ (step.task.ofTurn → step.who = p)) ∧
      ∀ step ∈ last, step.who = p ∧ step.task.closes ∧ step.task ≠ .startTurn

theorem closes_ofTurn {task : Task} (h : task.closes) : task.ofTurn := by
  cases task <;> first | exact absurd (show false = true from h) (by decide) | decide

theorem not_closes {task : Task} (h : ¬ task.ofTurn) : task.closes = false :=
  Bool.eq_false_iff.mpr fun c => h (closes_ofTurn c)

/-- Steps of cards may come in front. -/
theorem Orderly.add {agenda planned : List Step} {p : Pid} (h : Orderly agenda p)
    (small : ∀ step ∈ planned, ¬ step.task.ofTurn) : Orderly (planned ++ agenda) p := by
  rcases h with ⟨q, before, rfl, few⟩ | ⟨before, last, rfl, one, few, end_⟩
  · refine .inl ⟨q, planned ++ before, (List.append_assoc ..).symm, fun step mem => ?_⟩
    rcases List.mem_append.mp mem with m | m
    · exact small _ m
    · exact few _ m
  · refine .inr ⟨planned ++ before, last, (List.append_assoc ..).symm, one, fun step mem => ?_, end_⟩
    rcases List.mem_append.mp mem with m | m
    · exact ⟨not_closes (small _ m), fun h => absurd h (small _ m)⟩
    · exact few _ m

theorem Orderly.empty (p : Pid) : Orderly [] p := .inr ⟨[], [], rfl, by simp, by simp, by simp⟩

/-- A step that a turn waits for is alone on the agenda. -/
theorem Orderly.alone {step : Step} {rest : List Step} {p : Pid} (h : Orderly (step :: rest) p) (closes : step.task.closes) :
    rest = [] ∧ (step.task ≠ .startTurn → step.who = p) := by
  rcases h with ⟨q, before, h, few⟩ | ⟨before, last, h, one, few, end_⟩
  · cases before with
    | nil => obtain ⟨rfl, rfl⟩ := List.cons.inj h; exact ⟨rfl, fun h => absurd rfl h⟩
    | cons first more =>
      obtain ⟨rfl, _⟩ := List.cons.inj h
      exact absurd (closes_ofTurn closes) (few _ List.mem_cons_self)
  · cases before with
    | nil =>
      rw [List.nil_append] at h
      subst h
      have : rest = [] := by cases rest <;> simp_all
      exact ⟨this, fun _ => (end_ _ List.mem_cons_self).1⟩
    | cons first more =>
      obtain ⟨rfl, _⟩ := List.cons.inj h
      have := (few _ List.mem_cons_self).1
      rw [this] at closes; cases closes

theorem Orderly.tail {step : Step} {rest : List Step} {p : Pid} (h : Orderly (step :: rest) p) : Orderly rest p := by
  rcases h with ⟨q, before, h, few⟩ | ⟨before, last, h, one, few, end_⟩
  · cases before with
    | nil => obtain ⟨rfl, rfl⟩ := List.cons.inj h; exact .empty p
    | cons first more =>
      obtain ⟨rfl, rfl⟩ := List.cons.inj h
      exact .inl ⟨q, more, rfl, fun s m => few s (List.mem_cons_of_mem _ m)⟩
  · cases before with
    | nil =>
      rw [List.nil_append] at h
      subst h
      have : rest = [] := by cases rest <;> simp_all
      rw [this]; exact .empty p
    | cons first more =>
      obtain ⟨rfl, rfl⟩ := List.cons.inj h
      exact .inr ⟨more, last, rfl, one, fun s m => few s (List.mem_cons_of_mem _ m), end_⟩

theorem Orderly.one {step : Step} {p : Pid} (who : step.who = p) (closes : step.task.closes) (h : step.task ≠ .startTurn) :
    Orderly [step] p := .inr ⟨[], [step], rfl, by simp, by simp, by simp [who, closes, h]⟩

/-! ## Every step keeps the order -/

def State.Orderly (s : State) : Prop := TwistedFables.Orderly s.agenda s.turnPlayer

/-- A rule that plans only steps of cards. -/
theorem carry_small {rule : Rule Unit} (plans : rule.Plans fun task => ¬ task.ofTurn) (s : State) (rest : List Step)
    (h : TwistedFables.Orderly rest s.turnPlayer) : (s.carry rest rule).Orderly := by
  obtain ⟨planned, kinds, agenda, _⟩ := carry_agenda plans s rest
  have turn : (s.carry rest rule).turnPlayer = s.turnPlayer :=
    (plans_same_turn (by decide) (by decide) plans { s with agenda := rest, coming := [] }).1
  unfold State.Orderly
  rw [agenda, turn]
  exact h.add kinds

theorem not_ofTurn {task : Task} (h : Nat.blt task.rank 20) : ¬ task.ofTurn := by
  have : task.rank < 20 := Nat.le_of_ble_eq_true h
  unfold Task.ofTurn; omega

theorem Task.small {task : Task} (closes : task.closes = false) (asks : task.isAutomatic = false) : task.rank < 20 := by
  cases task <;> first
    | exact absurd (show true = false from closes) (by decide)
    | exact absurd (show true = false from asks) (by decide)
    | exact Nat.le_of_ble_eq_true rfl

theorem below_small {task : Task} (h : task.rank < 20) (small : Task) (below : task.Below small) : ¬ small.ofTurn := by
  unfold Task.ofTurn Task.Below at *; omega

theorem choose_small (p : Pid) (task : Task) (value : Int) (closes : task.closes = false)
    (asks : task.isAutomatic = false) : (choose p task value).Plans fun task => ¬ task.ofTurn := by
  by_cases goesOn : task.goesOn
  · cases task <;> first | exact absurd (show false = true from goesOn) (by decide) | skip
    all_goals dsimp only [choose]; follow <;> exact not_ofTurn rfl
  · exact (choose_plans p task value (by rintro rfl; cases closes) (absurd · goesOn)).mono (below_small (Task.small closes asks))

theorem perform_small (p : Pid) (task : Task) (closes : task.closes = false) :
    (perform p task).Plans fun task => ¬ task.ofTurn := by
  by_cases small : task.rank < 20
  · exact (perform_plans p task).mono (below_small small)
  · cases task <;> first | exact absurd (Nat.le_of_ble_eq_true rfl) small | skip
    all_goals first | exact absurd (show true = false from closes) (by decide) | skip
    all_goals dsimp only [perform]; follow <;> exact not_ofTurn rfl

/-- A rule that ends by planning certain steps. -/
theorem carry_front {front rear : Rule Unit} (plans : front.Plans fun task => ¬ task.ofTurn) (s : State)
    (tail : List Step) (run : ∀ u, rear.after u = { u with coming := u.coming ++ tail })
    (h : TwistedFables.Orderly tail s.turnPlayer) : (s.carry [] (front >>= fun _ => rear)).Orderly := by
  obtain ⟨planned, kinds, agenda, isComing⟩ := carry_agenda plans s []
  have turn : (front.after { s with agenda := [], coming := [] }).turnPlayer = s.turnPlayer :=
    (plans_same_turn (by decide) (by decide) plans _).1
  have together : (front >>= fun _ => rear).after { s with agenda := [], coming := [] } =
      rear.after (front.after { s with agenda := [], coming := [] }) := by
    unfold Rule.after; rw [run_bind]
  unfold State.Orderly State.carry at *
  rw [together, run]
  rw [List.append_nil, isComing] at agenda
  show TwistedFables.Orderly (((front.after _).coming ++ tail) ++ (front.after _).agenda) (front.after _).turnPlayer
  have none : (front.after { s with agenda := [], coming := [] }).agenda = [] := by
    exact List.append_right_eq_self.mp agenda
  rw [turn, none, List.append_nil]
  exact h.add (by rw [← isComing]; exact kinds)

theorem lastingEffects_small (p : Pid) : (lastingEffects p).Plans fun task => ¬ task.ofTurn := by
  follow <;> exact not_ofTurn rfl
theorem putAway_small (p : Pid) : (putAway p).Plans fun task => ¬ task.ofTurn := by
  follow <;> exact not_ofTurn rfl
theorem begin_small (p : Pid) (action : Action) : (Menu.begin p action).Plans fun task => ¬ task.ofTurn := by
  follow <;> exact not_ofTurn rfl

theorem choose_orderly {s : State} {step : Step} {rest : List Step} (h : s.Orderly) (agenda : s.agenda = step :: rest)
    (asks : step.task.isAutomatic = false) (value : Int) : (s.carry rest (choose step.who step.task value)).Orderly := by
  unfold State.Orderly at h
  rw [agenda] at h
  by_cases closes : step.task.closes = false
  · exact carry_small (choose_small _ _ _ closes asks) s rest h.tail
  have closes : step.task.closes = true := by simpa using closes
  obtain ⟨rfl, who⟩ := h.alone closes
  obtain ⟨who', task⟩ := step
  have small : (pure () : Rule Unit).Plans fun task => ¬ task.ofTurn := trivial
  cases task <;> first
    | exact absurd (show false = true from closes) (by decide)
    | exact absurd (show true = false from asks) (by decide)
    | skip
  · -- the menu
    have who : who' = s.turnPlayer := who (by simp)
    subst who
    dsimp only [choose, Menu.choose]
    cases Action.of value with
    | none => exact carry_front small s [⟨s.turnPlayer, .menu⟩] (fun _ => rfl) (.one rfl rfl (by simp))
    | some action =>
      refine carry_front (begin_small _ action) s [⟨s.turnPlayer, Menu.after (some action)⟩] (fun _ => rfl) ?_
      cases action <;> exact .one rfl rfl (by simp [Menu.after])
  · -- 專注
    have who : who' = s.turnPlayer := who (by simp)
    subst who
    dsimp only [choose, Menu.focus]
    split
    · exact carry_front small s [⟨s.turnPlayer, .menu⟩] (fun _ => rfl) (.one rfl rfl (by simp))
    · exact carry_front (front := remove _ value) (remove_plans ..) s [⟨s.turnPlayer, .endTurn⟩] (fun _ => rfl)
        (.one rfl rfl (by simp))

theorem perform_orderly {s : State} {step : Step} {rest : List Step} (h : s.Orderly) (agenda : s.agenda = step :: rest)
    (acts : step.task.isAutomatic) : (s.carry rest (perform step.who step.task)).Orderly := by
  unfold State.Orderly at h
  rw [agenda] at h
  by_cases closes : step.task.closes = false
  · exact carry_small (perform_small _ _ closes) s rest h.tail
  have closes : step.task.closes = true := by simpa using closes
  obtain ⟨rfl, who⟩ := h.alone closes
  obtain ⟨p, task⟩ := step
  cases task <;> first
    | exact absurd (show false = true from closes) (by decide)
    | exact absurd (show false = true from acts) (by decide)
    | skip
  · -- a turn begins
    show ((Op.apply s (.startTurn p)).carry [] (lastingEffects p >>= fun _ => do later p .cleanUp; later p .menu)).Orderly
    refine carry_front (lastingEffects_small p) _ [⟨p, .cleanUp⟩, ⟨p, .menu⟩] (fun u => ?_) ?_
    · show { u with coming := (u.coming ++ [_]) ++ [_] } = _
      rw [List.append_assoc]; rfl
    · exact .inr ⟨[⟨p, .cleanUp⟩], [⟨p, .menu⟩], rfl, by simp, by simp [Op.apply, Task.closes],
        by simp [Op.apply, Task.closes]⟩
  · -- and ends
    have who : p = s.turnPlayer := who (by simp)
    subst who
    refine carry_front (putAway_small _) s [⟨s.turnPlayer, .drawPhase⟩, ⟨s.turnPlayer, .afterDraw⟩, ⟨s.turnPlayer, .nextTurn⟩] (fun u => ?_) ?_
    · show { u with coming := ((u.coming ++ [_]) ++ [_]) ++ [_] } = _
      rw [List.append_assoc, List.append_assoc]; rfl
    · exact .inr ⟨[⟨s.turnPlayer, .drawPhase⟩, ⟨s.turnPlayer, .afterDraw⟩], [⟨s.turnPlayer, .nextTurn⟩], rfl, by simp, by simp [Task.closes],
        by simp [Task.closes]⟩
  · -- the next one comes
    obtain ⟨_, _, agenda', isComing⟩ := carry_agenda (Kind := fun _ => True) (rule := nextTurn p)
      ((perform_plans p .nextTurn).mono fun _ _ => trivial) s []
    rw [isComing, (nextTurn_run _ p).1] at agenda'
    unfold State.Orderly
    show TwistedFables.Orderly (s.carry [] (nextTurn p)).agenda _
    rw [agenda']
    exact .inl ⟨_, [], rfl, by simp⟩

theorem orderly_start (setup : Setup) (luck : Nat → Nat) : (setup.newGame luck).Orderly := by
  refine carry_small (by unfold Setup.deal; follow) (setup.table luck) _ (.inl ⟨_, _, rfl, ?_⟩)
  intro step mem
  simp only [List.mem_append, List.mem_map] at mem
  rcases mem with (⟨_, _, rfl⟩ | ⟨_, _, rfl⟩) | ⟨_, _, rfl⟩ <;> exact not_ofTurn rfl

/-- In every state of every game. -/
theorem reachable_orderly {setup : Setup} {luck : Nat → Nat} {s : State} (h : Reachable setup luck s) : s.Orderly := by
  induction h with
  | start => exact orderly_start setup luck
  | answer before waits goesOn value offered ih =>
    unfold State.answer
    split
    · exact ih
    · next step rest agenda =>
      have waits := waits.resolve_left (by simpa [isOver] using goesOn)
      rw [agenda] at waits
      exact choose_orderly ih agenda waits.2.1 value
  | advance before moves ih =>
    unfold State.advance
    split
    · exact .one rfl rfl (by simp)
    · next step rest agenda =>
      have all := ih
      unfold State.Orderly at all
      rw [agenda] at all
      split
      · exact carry_small (leaveOut_plans _ _) _ _ all.tail
      · split
        · exact carry_small (settle_plans (not_ofTurn rfl)) _ _ ih
        · split
          · next acts => exact perform_orderly ih agenda acts
          · next asks =>
            split
            · exact all.tail
            · exact choose_orderly ih agenda (by simpa using asks) _

end TwistedFables
