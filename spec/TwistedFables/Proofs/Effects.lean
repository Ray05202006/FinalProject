import TwistedFables.Proofs.Turns

/-!
# What single rules do to the numbers

`Life` says which numbers a rule leaves alone. From it follow the theorems about damage and moving.
-/

namespace TwistedFables
open State Rule

/-! ## Losing life -/

/-- Operations that change neither life, limits nor defense, nor where somebody stands. -/
def Harmless : Op → Prop
  | .life _ _ | .limitLife _ _ | .defense _ _ | .raiseDefense _ | .stand _ _ | .face | .swapLanes _ | .joinFoe _ => False
  | _ => True

/-- The numbers of a player that such operations leave alone. -/
def Body (s t : State) : Prop :=
  t.cells = s.cells ∧ ∀ p, (t.player p).life = (s.player p).life ∧ (t.player p).maxLife = (s.player p).maxLife ∧
    (t.player p).defense = (s.player p).defense ∧ (t.player p).maxDefense = (s.player p).maxDefense ∧
    (t.player p).cell = (s.player p).cell ∧ (t.player p).lane = (s.player p).lane ∧
    (t.player p).foe = (s.player p).foe ∧ (t.player p).team = (s.player p).team

theorem Body.refl (s : State) : Body s s := ⟨rfl, fun _ => ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩⟩

theorem Body.trans {a b c : State} (ab : Body a b) (bc : Body b c) : Body a c :=
  ⟨bc.1.trans ab.1, fun p => by have := ab.2 p; have := bc.2 p; simp_all⟩

theorem harmless_body (op : Op) (h : Harmless op) (s : State) : Body s (op.apply s) := by
  have update : ∀ (p : Pid) (change : Player → Player), (∀ me, (change me).life = me.life ∧ (change me).maxLife = me.maxLife ∧
      (change me).defense = me.defense ∧ (change me).maxDefense = me.maxDefense ∧ (change me).cell = me.cell ∧
      (change me).lane = me.lane ∧ (change me).foe = me.foe ∧ (change me).team = me.team) → Body s (s.update p change) := by
    intro p change h
    refine ⟨rfl, fun q => ?_⟩
    by_cases e : q = p <;> simp [State.update, e, h]
  cases op with
  | life | limitLife | defense | raiseDefense | stand | face | swapLanes | joinFoe => exact absurd h id
  | moveCard => simp only [Op.apply]; (repeat' split) <;> exact .refl _
  | takeUltimate | liftTentacles | token | things => unfold Op.apply; exact update _ _ fun me => by simp
  | count p counter value => unfold Op.apply; exact update _ _ fun me => by cases counter <;> simp
  | tentacle => unfold Op.apply; refine update _ _ fun me => ?_; repeat' split
                all_goals simp
  | addToken => unfold Op.apply; refine update _ _ fun me => ?_; split <;> simp
  | _ => exact .refl _

theorem Rule.Uses.body {α : Type} {rule : Rule α} (h : rule.Uses Harmless) (s : State) : Body s (rule.after s) :=
  h.leads Body.refl Body.trans harmless_body s

theorem fall_harmless (p : Pid) : (fall p).Uses Harmless := by follow_ops

/-- Setting the life changes the life and nothing else about the players. -/
theorem life_player (s : State) (p q : Pid) (value : Nat) (isOpen : s.winner = none) (alive : s.Alive p) :
    (Op.apply s (.life p value)).player q =
      if q = p then { s.player q with life := min (s.player p).maxLife value } else s.player q := by
  simp only [Op.apply, alive, isOpen, not_true, ite_false, Option.isSome_none, Bool.false_eq_true]
  split
  · next h => split <;> by_cases e : q = p <;> simp [State.update, e, h]
  · by_cases e : q = p <;> simp [State.update, e]

/-- The same for a life above 0, even when the game is over. -/
theorem life_state (s : State) (p : Pid) (value : Nat) (alive : s.Alive p) (some_ : value ≠ 0) :
    Op.apply s (.life p value) = s.update p fun me => { me with life := min me.maxLife value } := by
  simp only [Op.apply, alive, some_, not_true, ite_false]

theorem loseLife_nothing (s : State) (p : Pid) (amount : Nat)
    (h : (s.things p).untouchable ∨ amount = 0 ∨ (s.player p).life = 0 ∨ s.winner.isSome) :
    (loseLife p amount).run s = (0, s) := by
  unfold loseLife
  simp only [↓run_table_bind, run_ite, run_pure]
  exact ite_eq_left h

theorem loseLife_something (s : State) (p : Pid) (amount : Nat)
    (h : ¬ ((s.things p).untouchable ∨ amount = 0 ∨ (s.player p).life = 0 ∨ s.winner.isSome)) :
    Body (Op.apply s (.life p ((s.player p).life - amount))) ((loseLife p amount).after s) ∧
      ((loseLife p amount).run s).1 = (s.player p).life - ((s.player p).life - amount) := by
  have h' : ¬ ((s.player p).things.untouchable ∨ amount = 0 ∨ (s.player p).life = 0 ∨ s.winner.isSome) := h
  unfold loseLife Rule.after
  simp only [↓run_table_bind, ↓run_op_bind, run_bind, run_op, run_ite, run_pure, h', ite_false]
  generalize Op.apply s (.life p ((s.player p).life - amount)) = t
  repeat' split
  all_goals refine ⟨?_, rfl⟩
  · exact (fall_harmless p).body t
  · exact .refl t
  · exact Rule.Uses.body (rule := do Op.takeUltimate p; later p .takeUltimate) ⟨trivial, trivial, trivial⟩ t
  · exact .refl t

/-- Losing life changes only the life of that player, by exactly the amount. -/
theorem loseLife_player (s : State) (p q : Pid) (amount : Nat) (isOpen : s.winner = none)
    (hurtable : (s.things p).untouchable = false) (limit : (s.player p).life ≤ (s.player p).maxLife) :
    let me := s.player q
    let after := ((loseLife p amount).after s).player q
    after.life = (if q = p then me.life - amount else me.life) ∧ after.maxLife = me.maxLife ∧
      after.defense = me.defense ∧ after.maxDefense = me.maxDefense ∧ after.cell = me.cell ∧ after.lane = me.lane ∧
      after.foe = me.foe ∧ after.team = me.team := by
  dsimp only
  by_cases h : (s.things p).untouchable ∨ amount = 0 ∨ (s.player p).life = 0 ∨ s.winner.isSome
  · have : (loseLife p amount).after s = s := by unfold Rule.after; rw [loseLife_nothing s p amount h]
    rw [this]
    refine ⟨?_, rfl, rfl, rfl, rfl, rfl, rfl, rfl⟩
    split
    · next e => subst e; simp only [hurtable, isOpen, Option.isSome_none, Bool.false_eq_true, false_or, or_false] at h; omega
    · rfl
  · have body := (loseLife_something s p amount h).1.2 q
    have alive : s.Alive p := by simp only [not_or] at h; unfold State.Alive; omega
    rw [life_player s p q _ isOpen alive] at body
    by_cases e : q = p
    · subst e
      simp only [ite_true] at body ⊢
      obtain ⟨h1, h2, h3, h4, h5, h6, h7, h8⟩ := body
      exact ⟨by omega, h2, h3, h4, h5, h6, h7, h8⟩
    · simpa only [e, ite_false] using body

/-- Losing life leaves everything about the players but life alone, in every state. -/
theorem loseLife_place (s : State) (p q : Pid) (amount : Nat) :
    let me := s.player q
    let after := ((loseLife p amount).after s).player q
    after.defense = me.defense ∧ after.cell = me.cell ∧ after.lane = me.lane ∧ after.foe = me.foe := by
  dsimp only
  by_cases h : (s.things p).untouchable ∨ amount = 0 ∨ (s.player p).life = 0 ∨ s.winner.isSome
  · have : (loseLife p amount).after s = s := by unfold Rule.after; rw [loseLife_nothing s p amount h]
    rw [this]; exact ⟨rfl, rfl, rfl, rfl⟩
  · have body := (loseLife_something s p amount h).1.2 q
    have alive : s.Alive p := by simp only [not_or] at h; unfold State.Alive; omega
    have isOpen : s.winner = none := by simp only [not_or] at h; simpa using h.2.2.2
    rw [life_player s p q _ isOpen alive] at body
    by_cases e : q = p <;> simp_all

/-! ## Taking damage -/

/-- The damage that arrives. -/
def State.arriving (s : State) (target : Pid) : Nat := if (s.things target).untouchable then 0 else s.incoming

theorem hurt_harmless (p source : Pid) (lost : Nat) : (hurt p source lost).Uses Harmless := by follow_ops

/-- 先消耗防禦值，防禦值用完才消耗生命值. -/
theorem payDamage_player (s : State) (target source q : Pid) (amount : Nat) (isOpen : s.winner = none)
    (hurtable : (s.things target).untouchable = false ∨ amount = 0)
    (life : (s.player target).life ≤ (s.player target).maxLife)
    (defense : (s.player target).defense ≤ (s.player target).maxDefense) :
    let me := s.player q
    let after := ((payDamage target source amount).after s).player q
    after.life = (if q = target then me.life - (amount - me.defense) else me.life) ∧
      after.defense = (if q = target then me.defense - amount else me.defense) ∧
      after.cell = me.cell ∧ after.lane = me.lane ∧ after.foe = me.foe ∧ after.team = me.team := by
  let me := s.player target
  let paid := Op.apply s (.defense target (me.defense - amount))
  have run : Body ((loseLife target (amount - me.defense)).after paid) ((payDamage target source amount).after s) := by
    unfold payDamage Rule.after
    simp only [↓run_table_bind, ↓run_op_bind, run_bind, run_ite, run_pure]
    split
    · exact (hurt_harmless _ _ _).body _
    · exact .refl _
  have paidPlayer : paid.player q = if q = target then { me with defense := me.defense - amount } else s.player q := by
    show (if q = target then _ else _) = _
    split
    · next e =>
      subst e; show { me with defense := min me.maxDefense (me.defense - amount) } = _
      have defense : me.defense ≤ me.maxDefense := defense
      rw [Nat.min_eq_right (by omega)]
    · rfl
  have paidTarget : paid.player target = { me with defense := min me.maxDefense (me.defense - amount) } := by
    show (if target = target then _ else _) = _; simp [me]
  have lost := loseLife_player paid target q (amount - me.defense) isOpen
  have after := run.2 q
  rcases hurtable with hurtable | zero
  · have lost := lost (by unfold State.things; rw [paidTarget]; exact hurtable) (by rw [paidTarget]; exact life)
    dsimp only at lost ⊢
    rw [paidPlayer] at lost
    by_cases e : q = target
    · subst e; simp only [ite_true] at lost ⊢; simp_all [me]
    · simp only [e, ite_false] at lost ⊢; simp_all
  · subst zero
    have : (loseLife target (0 - me.defense)).after paid = paid := by
      unfold Rule.after; rw [loseLife_nothing _ _ _ (.inr (.inl (by omega)))]
    rw [this, paidPlayer] at after
    by_cases e : q = target
    · subst e; simp only [ite_true] at after ⊢; simp_all [me]
    · simp only [e, ite_false] at after ⊢; simp_all

theorem takeDamage_player (s : State) (target source q : Pid) (isOpen : s.winner = none)
    (life : (s.player target).life ≤ (s.player target).maxLife)
    (defense : (s.player target).defense ≤ (s.player target).maxDefense) :
    let me := s.player q
    let after := ((takeDamage target source).after s).player q
    after.life = (if q = target then me.life - (s.arriving target - me.defense) else me.life) ∧
      after.defense = (if q = target then me.defense - s.arriving target else me.defense) ∧
      after.cell = me.cell ∧ after.lane = me.lane ∧ after.foe = me.foe ∧ after.team = me.team := by
  have hurtable : (s.things target).untouchable = false ∨ s.arriving target = 0 := by
    unfold arriving; split <;> simp_all
  unfold takeDamage Rule.after
  simp only [↓run_table_bind, run_ite]
  split
  · exact payDamage_player { s with use := { s.use with dealt := s.use.dealt + s.arriving target } } target source q
      (s.arriving target) isOpen hurtable life defense
  · exact payDamage_player s target source q (s.arriving target) isOpen hurtable life defense

/-! ## Moving -/

/-- What stays when somebody only loses life. -/
def Stays (s t : State) : Prop := ∀ p, (t.player p).cell = (s.player p).cell ∧ (t.player p).lane = (s.player p).lane ∧
  (t.player p).foe = (s.player p).foe ∧ (t.player p).defense = (s.player p).defense

theorem Stays.refl (s : State) : Stays s s := fun _ => ⟨rfl, rfl, rfl, rfl⟩
theorem Stays.trans {a b c : State} (ab : Stays a b) (bc : Stays b c) : Stays a c := fun p =>
  ⟨(bc p).1.trans (ab p).1, (bc p).2.1.trans (ab p).2.1, (bc p).2.2.1.trans (ab p).2.2.1, (bc p).2.2.2.trans (ab p).2.2.2⟩

theorem arrive_stays (p : Pid) (s : State) : Stays s ((arrive p).after s) := by
  unfold arrive
  refine leads_forM Stays Stays.refl Stays.trans (fun q s => ?_) _ s
  refine leads_table Stays (fun s => ?_) s
  split
  · refine leads_bind Stays Stays.trans (fun s r => ?_) (fun _ => leads_pure Stays Stays.refl _) s
    obtain ⟨h1, h2, h3, h4⟩ := loseLife_place s p r (State.toll _ q p)
    exact ⟨h2, h3, h4, h1⟩
  · exact .refl s

/-- Somebody who is put on a free cell of the board stands there, and nobody else moves. -/
theorem place_player (s : State) (p q : Pid) (cell : Int) (can : s.CanStand p (s.player p).lane cell) :
    (((place p cell).after s).player q).cell = (if q = p then cell.toNat else (s.player q).cell) ∧
      (((place p cell).after s).player q).lane = (s.player q).lane := by
  have on := can.1
  unfold OnBoard at on
  unfold place Rule.after
  simp only [↓run_table_bind, run_ite, run_pure, can, true_and]
  split
  · have arrived := arrive_stays p (Op.apply s (.stand p cell.toNat)) q
    have can' : s.CanStand p (s.player p).lane (cell.toNat : Int) := by rw [Int.toNat_of_nonneg on.1]; exact can
    have stood : (Op.apply s (.stand p cell.toNat)).player q =
        if q = p then { s.player q with cell := cell.toNat } else s.player q := by
      simp only [Op.apply, can', ite_true]; rfl
    rw [stood] at arrived
    simp only [↓run_op_bind]
    refine ⟨arrived.1.trans ?_, arrived.2.1.trans ?_⟩ <;> split <;> rfl
  · next same =>
    have same : cell = (s.player p).cell := Classical.not_not.mp same
    refine ⟨?_, rfl⟩
    split
    · next e => subst e; dsimp only; omega
    · rfl

/-- Moving costs no life unless an opponent has an effect that takes some. -/
theorem arrive_free (s : State) (p : Pid) (free : ∀ q, s.toll q p = 0) : (arrive p).after s = s := by
  unfold arrive
  generalize pids = players
  induction players with
  | nil => rfl
  | cons q rest ih =>
    unfold Rule.after at *
    show (Rule.run (do (_ : Rule Unit); List.forM rest _) s).2 = s
    rw [run_bind]
    simp only [↓run_table_bind, run_ite]
    split
    · rw [run_bind, loseLife_nothing s p _ (.inr (.inl (free q)))]; exact ih
    · exact ih

/-! ## Cards that move -/

theorem last_index {α : Type} {list : List α} {a : α} (h : list.getLast? = some a) : list[list.length - 1]? = some a := by
  rw [← h, List.getLast?_eq_getElem?]

theorem erase_last {α : Type} (list : List α) : list.eraseIdx (list.length - 1) = list.dropLast := by
  induction list with
  | nil => rfl
  | cons a rest ih =>
    cases rest with
    | nil => rfl
    | cons b more =>
      show (a :: b :: more).eraseIdx (more.length + 1) = _
      rw [List.eraseIdx_cons_succ, List.dropLast_cons_of_ne_nil (by simp), ← ih]; rfl

/-- Taking the top card of a pile. -/
theorem takeTop_run (s : State) (source target : Zone) (other : source ≠ target) (card : Card)
    (top : (s.pile source).getLast? = some card) (mayMove : s.mayMove source card target) :
    let t := (takeTop source target).after s
    t.player = s.player ∧ t.pile target = s.pile target ++ [card] ∧ t.pile source = (s.pile source).dropLast ∧
      ∀ zone, zone ≠ source → zone ≠ target → t.pile zone = s.pile zone := by
  have run : (takeTop source target).after s = Op.apply s (.moveCard source ((s.pile source).length - 1) target) := rfl
  dsimp only
  rw [run]
  simp only [Op.apply, last_index top, mayMove, ite_true, erase_last]
  refine ⟨rfl, ?_, ?_, ?_⟩
  · simp [setPile, other.symm]
  · simp [setPile, other]
  · intro zone h h'; simp [setPile, h, h']

/-- Discarding a card that nobody reacts to only moves it. -/
theorem discardTop_plain (s : State) (owner : Pid) (source : Zone) (card : Card)
    (top : (s.pile source).getLast? = some card) (harmless : card.isPoison = false)
    (quiet : card ≠ .fire ∨ source ≠ .hand owner) :
    (discardTop owner source).after s = (takeTop source (.discard owner)).after s := by
  have quiet : ¬ (card = .fire ∧ source = .hand owner) := by
    rintro ⟨a, b⟩; rcases quiet with h | h <;> contradiction
  unfold discardTop discard Rule.after
  simp only [↓run_table_bind, last_index top, run_bind]
  show (Rule.run _ _).2 = _
  have : ∀ (players : List Pid) (t : State), (Rule.run (players.forM fun q => do
      let s ← table
      if s.Opposes q owner then
        if card.isPoison ∧ (s.player q).character = .snowWhite then
          let _ ← loseLife owner (card.level - 1 + s.morphs q .purestPoison)
        if card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl then
          gain q .energy (s.matchEnergy q)) t).2 = t := by
    intro players
    induction players with
    | nil => intro t; rfl
    | cons q rest ih =>
      intro t
      show (Rule.run (do (_ : Rule Unit); List.forM rest _) t).2 = t
      rw [run_bind]
      have no : ¬ (card = .fire ∧ source = .hand owner ∧ (t.player q).character = .matchGirl) :=
        fun h => quiet ⟨h.1, h.2.1⟩
      simp only [↓run_table_bind, harmless, Bool.false_eq_true, false_and, ite_false, no, run_pure, ite_self]
      simp only [harmless, Bool.false_eq_true, false_and, ite_false] at ih
      exact ih t
  exact this pids _

/-- Operations that touch no card. -/
def NoCards : Op → Prop
  | .moveCard _ _ _ | .shuffle _ => False
  | _ => True

theorem Rule.Uses.noCards {α : Type} {rule : Rule α} (h : rule.Uses NoCards) (s : State) :
    (rule.after s).pile = s.pile := by
  refine h.leads (Leads := fun s t => t.pile = s.pile) (fun _ => rfl) (fun ab bc => bc.trans ab) ?_ s
  intro op kind s
  cases op with
  | moveCard | shuffle => exact absurd kind id
  | life =>
    simp only [Op.apply]
    repeat' split
    all_goals rfl
  | limitLife | stand | swapLanes | joinFoe => simp only [Op.apply]; split <;> rfl
  | _ => rfl

end TwistedFables
