import TwistedFables.Proofs.Drawing

/-!
# Discarding from the hand

A discarded card moves to the discard pile. Two kinds of cards have consequences, and every other card
has none.
-/

namespace TwistedFables
open State Rule

/-- The card at a place of a pile moves on top of the discard pile. -/
def State.thrown (s : State) (owner : Pid) (source : Zone) (index : Nat) : State :=
  Op.apply s (.moveCard source index (.discard owner))

/-- What the opponents do about a discarded card. -/
def react (owner : Pid) (source : Zone) (card : Card) : Rule Unit :=
  pids.forM fun q => do
    let s ← table
    if s.Opposes q owner then
      if card.isPoison ∧ (s.player q).character = .snowWhite then
        let _ ← loseLife owner (card.level - 1 + s.morphs q .purestPoison)
      if card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl then
        gain q .energy (s.matchEnergy q)

theorem discard_run (s : State) (owner : Pid) (source : Zone) (index : Nat) (card : Card)
    (h : (s.pile source)[index]? = some card) :
    (discard owner source index).after s = (react owner source card).after (s.thrown owner source index) := by
  unfold discard Rule.after
  simp only [↓run_table_bind, h]
  rfl

theorem react_nothing (s : State) (owner : Pid) (source : Zone) (card : Card) (harmless : card.isPoison = false)
    (quiet : ¬ (card = .fire ∧ source = .hand owner)) : (react owner source card).after s = s := by
  unfold react
  generalize pids = players
  induction players with
  | nil => rfl
  | cons q rest ih =>
    rw [forM_cons]
    have no : ¬ (card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl) :=
      fun h => quiet ⟨h.1, h.2.1⟩
    have one : (Rule.after (do
        let s ← table
        if s.Opposes q owner then
          if card.isPoison ∧ (s.player q).character = .snowWhite then
            let _ ← loseLife owner (card.level - 1 + s.morphs q .purestPoison)
          if card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl then
            gain q .energy (s.matchEnergy q)) s) = s := by
      unfold Rule.after
      simp only [↓run_table_bind, harmless, Bool.false_eq_true, false_and, ite_false, no, run_pure, ite_self]
    rw [one]; exact ih

/-- A poison card is answered by the opposing Snow White, and by nobody else. -/
theorem react_poison (s : State) (owner snowWhite : Pid) (source : Zone) (card : Card) (poison : card.isPoison)
    (opposes : s.Opposes snowWhite owner) (is : (s.player snowWhite).character = .snowWhite)
    (single : ∀ q, q ≠ snowWhite → s.Opposes q owner → (s.player q).character ≠ .snowWhite) :
    (react owner source card).after s = (loseLife owner (card.level - 1 + s.morphs snowWhite .purestPoison)).after s := by
  have notFire : card ≠ .fire := by rintro rfl; cases poison
  let one (q : Pid) : Rule Unit := do
    let s ← table
    if s.Opposes q owner then
      if card.isPoison ∧ (s.player q).character = .snowWhite then
        let _ ← loseLife owner (card.level - 1 + s.morphs q .purestPoison)
      if card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl then
        gain q .energy (s.matchEnergy q)
  have others : ∀ (t : State) (q : Pid), (t.Opposes q owner → (t.player q).character ≠ .snowWhite) → (one q).after t = t := by
    intro t q h
    unfold one Rule.after
    simp only [↓run_table_bind, notFire, false_and, ite_false]
    split
    · next o => simp only [h o, and_false, ite_false]; rfl
    · rfl
  have run : (one snowWhite).after s = (loseLife owner (card.level - 1 + s.morphs snowWhite .purestPoison)).after s := by
    unfold one Rule.after
    simp only [↓run_table_bind, opposes, poison, is, notFire, false_and, ite_false, ite_true, and_self]
    exact congrArg Prod.snd (run_bind ..)
  have := forM_single (f := one) snowWhite s fun t which q other => others t q fun h => by
    rcases which with rfl | e
    · exact single q other h
    · rw [run] at e
      have lasts := lasts_law.rule (loseLife owner (card.level - 1 + s.morphs snowWhite .purestPoison)) s
      rw [← e] at lasts
      rw [lasts.character]
      refine single q other ⟨?_, Classical.byContradiction fun dead => lasts.defeated q dead h.2⟩
      have := h.1
      rwa [lasts.team, lasts.team] at this
  exact this.trans run

/-- What is in force stays where it is when a card is thrown away. -/
theorem thrown_morphs (s : State) (owner q : Pid) (source : Zone) (index : Nat) (card : Card) :
    (s.thrown owner source index).morphs q card = s.morphs q card := by
  unfold thrown State.morphs
  cases h : (s.pile source)[index]? with
  | none => simp [Op.apply, h]
  | some moved =>
    by_cases may : s.mayMove source moved (.discard owner) = true
    · have : source ≠ .morphs q := by rintro rfl; simp [State.mayMove] at may
      simp [Op.apply, h, may, setPile, this.symm]
    · simp [Op.apply, h, may]

theorem thrown_player (s : State) (owner : Pid) (source : Zone) (index : Nat) :
    (s.thrown owner source index).player = s.player ∧ (s.thrown owner source index).winner = s.winner := by
  unfold thrown
  simp only [Op.apply]
  repeat' split
  all_goals exact ⟨rfl, rfl⟩

/-- A skill, a basic card or an ultimate is simply discarded. -/
theorem discard_plain (s : State) (owner : Pid) (source : Zone) (index : Nat) (card : Card)
    (h : (s.pile source)[index]? = some card) (harmless : card.isPoison = false) (quiet : card ≠ .fire) :
    (discard owner source index).after s = s.thrown owner source index := by
  rw [discard_run s owner source index card h, react_nothing _ _ _ _ harmless fun h => quiet h.1]

/-- Reactions change life, energy and what comes of a defeat, but not the damage that is being answered,
the use in progress, or anything of the opponents but their energy. -/
def Aside : Op → Prop
  | .incoming _ | .use _ | .previous _ | .defense _ _ | .shown _ | .startTurn _ => False
  | _ => True

theorem Rule.Uses.aside {α : Type} {rule : Rule α} (h : rule.Uses Aside) (s : State) :
    (rule.after s).incoming = s.incoming ∧ (rule.after s).use = s.use ∧ (rule.after s).previous = s.previous ∧
      (rule.after s).shown = s.shown := by
  refine h.leads (Leads := fun s t => t.incoming = s.incoming ∧ t.use = s.use ∧ t.previous = s.previous ∧ t.shown = s.shown)
    (fun _ => ⟨rfl, rfl, rfl, rfl⟩) (fun ab bc => ⟨bc.1.trans ab.1, bc.2.1.trans ab.2.1, bc.2.2.1.trans ab.2.2.1, bc.2.2.2.trans ab.2.2.2⟩) ?_ s
  intro op kind s
  cases op with
  | incoming | use | previous | defense | shown | startTurn => exact absurd kind id
  | moveCard =>
    simp only [Op.apply]
    repeat' split
    all_goals exact ⟨rfl, rfl, rfl, rfl⟩
  | life =>
    simp only [Op.apply]
    repeat' split
    all_goals exact ⟨rfl, rfl, rfl, rfl⟩
  | limitLife | stand | swapLanes | joinFoe => simp only [Op.apply]; split <;> exact ⟨rfl, rfl, rfl, rfl⟩
  | _ => exact ⟨rfl, rfl, rfl, rfl⟩

theorem discard_aside (owner : Pid) (source : Zone) (index : Nat) : (discard owner source index).Uses Aside := by
  follow_ops

/-- When a single opponent is in the lane, this is all that arriving on a cell does. -/
theorem arrive_run (s : State) (p foe : Pid) (opposes : s.Opposes foe p) (lane : s.SameLane foe p)
    (single : ∀ q, q ≠ foe → s.Opposes q p → ¬ s.SameLane q p) :
    (arrive p).after s = (loseLife p (s.toll foe p)).after s := by
  let one (q : Pid) : Rule Unit := do
    let s ← table
    if s.Opposes q p ∧ s.SameLane q p then
      let _ ← loseLife p (s.toll q p)
  have others : ∀ (t : State) (q : Pid), ¬ (t.Opposes q p ∧ t.SameLane q p) → (one q).after t = t := by
    intro t q h
    unfold one Rule.after
    simp only [↓run_table_bind, h, ite_false, run_pure]
  have run : (one foe).after s = (loseLife p (s.toll foe p)).after s := by
    unfold one Rule.after
    simp only [↓run_table_bind, opposes, lane, and_self, ite_true]
    exact congrArg Prod.snd (run_bind ..)
  have := forM_single (f := one) foe s fun t which q other => others t q fun h => by
    rcases which with rfl | e
    · exact single q other h.1 h.2
    · rw [run] at e
      have lasts := lasts_law.rule (loseLife p (s.toll foe p)) s
      have place := loseLife_place s p
      rw [← e] at lasts
      have o := h.1.1
      rw [lasts.team, lasts.team] at o
      refine single q other ⟨o, Classical.byContradiction fun dead => lasts.defeated q dead h.1.2⟩ ?_
      have := h.2
      unfold State.SameLane at *
      rw [e, (place q _).2.2.1, (place p _).2.2.1] at this
      exact this
  exact this.trans run

/-! ## What stands in the coming steps -/

/-- 射程X 傷害Y: nothing at all happens out of range, and in range the enemy gets exactly that damage. -/
theorem strike_run (s : State) (p : Pid) (range amount : Nat) :
    (strike p range amount).after s = if s.InRange p range
      then { s with coming := s.coming ++ [⟨s.foe p, .damage p amount⟩] } else s := by
  unfold strike Rule.after
  simp only [↓run_table_bind, run_ite, run_pure]
  split <;> rfl

theorem later_run (s : State) (p : Pid) (task : Task) :
    (later p task).after s = { s with coming := s.coming ++ [⟨p, task⟩] } := rfl

end TwistedFables
