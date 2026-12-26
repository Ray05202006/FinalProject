import TwistedFables.Proofs.Cards

/-!
# Places with rules of their own

What is removed stays removed, matches are never removed, metamorphosis cards stay in force, and some
places hold a single card.
-/

namespace TwistedFables
open State

/-- A place for one card. -/
def Zone.isSingle : Zone → Bool
  | .cache _ _ | .beside _ => true
  | _ => false

/-- A place that a card never leaves. -/
def Zone.isFinal : Zone → Bool
  | .removed | .morphs _ => true
  | _ => false

structure Placed (s : State) : Prop where
  matches_ : Card.fire ∉ s.pile .removed
  single : ∀ zone : Zone, zone.isSingle → (s.pile zone).length ≤ 1
  awake : ∀ p, (s.things p).awake → 0 < (s.things p).awaken

theorem moved_pile (s : State) (source target zone : Zone) (index : Nat) (card : Card) (h : (s.pile source)[index]? = some card)
    (may : s.mayMove source card target) (other : zone ≠ source) :
    (Op.apply s (.moveCard source index target)).pile zone =
      if zone = target then s.pile target ++ [card] else s.pile zone := by
  simp only [Op.apply, h, may, ite_true, setPile, other, ite_false]
  split
  · next e => subst e; simp [other]
  · rfl

theorem Placed.op (op : Op) (s : State) (placed : Placed s) : Placed (op.apply s) := by
  have cards : ∀ t : State, t.pile = s.pile → (∀ p, (t.player p).things = (s.player p).things) → Placed t := by
    intro t pile things
    exact ⟨pile ▸ placed.matches_, pile ▸ placed.single, fun p => by
      have := placed.awake p
      unfold State.things at *; rwa [things]⟩
  have update : ∀ (p : Pid) (change : Player → Player), (∀ me, (change me).things = me.things) → Placed (s.update p change) := by
    intro p change h
    refine cards _ rfl fun q => ?_
    by_cases e : q = p <;> simp [State.update, e, h]
  cases op with
  | moveCard source index target =>
    cases h : (s.pile source)[index]? with
    | none => simpa [Op.apply, h] using placed
    | some card =>
      by_cases may : s.mayMove source card target = true
      case neg => simpa [Op.apply, h, may] using placed
      have player : (Op.apply s (.moveCard source index target)).player = s.player := by
        simp only [Op.apply, h, may, ite_true]; rfl
      refine ⟨?_, fun zone one => ?_, by unfold State.things; rw [player]; exact placed.awake⟩
      · have source' : Zone.removed ≠ source := by rintro rfl; simp [State.mayMove] at may
        rw [moved_pile s source target .removed index card h may source']
        split
        · next e =>
          subst e
          have : card ≠ .fire := by rintro rfl; simp [State.mayMove] at may
          rw [List.mem_append, List.mem_singleton]
          rintro (m | m)
          · exact placed.matches_ m
          · exact this m.symm
        · exact placed.matches_
      · by_cases e : zone = source
        · subst e
          have old := placed.single zone one
          -- a card has left, and it could only come back to an empty place
          by_cases same : zone = target
          · subst same
            have : (s.pile zone).isEmpty = true := by
              cases zone <;> simp_all [State.mayMove, Zone.isSingle]
            rw [List.isEmpty_iff.mp this] at h; simp at h
          · simp only [Op.apply, h, may, ite_true, setPile, same, ite_false]
            exact Nat.le_trans (List.length_eraseIdx_le _ _) old
        · rw [moved_pile s source target zone index card h may e]
          split
          · next t =>
            subst t
            have : (s.pile zone).isEmpty = true := by
              cases source <;> cases zone <;> simp_all [State.mayMove, Zone.isSingle]
            rw [List.isEmpty_iff.mp this]; simp
          · exact placed.single zone one
  | shuffle zone =>
    have perm := mix_perm (fun n => s.luck (s.drawn + n)) (s.pile zone) ((s.pile zone).length - 1)
    refine ⟨?_, fun z one => ?_, placed.awake⟩
    · show Card.fire ∉ (if Zone.removed = zone then _ else _)
      split
      · next e => rw [perm.mem_iff]; exact e ▸ placed.matches_
      · exact placed.matches_
    · show (if z = zone then _ else _ : List Card).length ≤ 1
      split
      · next e => rw [perm.length_eq]; exact placed.single zone (e ▸ one)
      · exact placed.single z one
  | things p change =>
    refine ⟨placed.matches_, placed.single, fun q => ?_⟩
    show ((if q = p then _ else _ : Player).things).awake = true → _ < ((if q = p then _ else _ : Player).things).awaken
    split
    · intro h; simp only [Things.settled, Bool.and_eq_true, decide_eq_true_eq] at h ⊢; exact h.2
    · exact placed.awake q
  | life p value =>
    simp only [Op.apply]
    repeat' split
    all_goals first | exact placed | exact update _ _ fun _ => rfl | skip
    all_goals
      have := update p (fun me => { me with life := 0 }) fun _ => rfl
      exact { this with }
  | limitLife p | stand p | joinFoe p => simp only [Op.apply]; split <;> first | exact placed | exact update _ _ fun _ => rfl
  | takeUltimate p | defense p | raiseDefense p | liftTentacles p | token p => unfold Op.apply; exact update p _ fun _ => rfl
  | count p counter => unfold Op.apply; exact update p _ fun _ => by cases counter <;> rfl
  | tentacle p => unfold Op.apply; refine update p _ fun _ => ?_; repeat' split
                  all_goals rfl
  | addToken p => unfold Op.apply; refine update p _ fun _ => ?_; split <;> rfl
  | swapLanes => simp only [Op.apply]; split <;> first | exact placed | exact cards _ rfl fun _ => rfl
  | _ => exact cards _ rfl fun _ => rfl

theorem placed_invariant : Invariant Placed := ⟨Placed.op, fun _ _ _ h => { h with }⟩

theorem placed_start (setup : Setup) (luck : Nat → Nat) : Placed (setup.table luck) := by
  refine ⟨by simp [Setup.table, Setup.pile], fun zone one => ?_, fun p h => ?_⟩
  · cases zone <;> simp_all [Setup.table, Setup.pile, Zone.isSingle]
  · have : (setup.player p).things.awake = true := h
    simp only [Setup.player] at this
    split at this <;> simp at this

/-- No card leaves a place that is final. -/
def Settles (s t : State) : Prop := ∀ zone : Zone, zone.isFinal → ∀ card, (s.pile zone).count card ≤ (t.pile zone).count card

theorem settles_op (op : Op) (s : State) : Settles s (op.apply s) := by
  have same : ∀ t : State, t.pile = s.pile → Settles s t := by
    intro t h zone _ card; rw [h]; exact Nat.le_refl _
  intro zone final card
  cases op with
  | moveCard source index target =>
    cases h : (s.pile source)[index]? with
    | none => simp [Op.apply, h]
    | some moved =>
      by_cases may : s.mayMove source moved target = true
      case neg => simp [Op.apply, h, may]
      have other : zone ≠ source := by
        rintro rfl; cases zone <;> simp_all [State.mayMove, Zone.isFinal]
      rw [moved_pile s source target zone index moved h may other]
      split
      · next e => subst e; rw [List.count_append]; omega
      · exact Nat.le_refl _
  | shuffle z =>
    show _ ≤ (if zone = z then _ else _ : List Card).count card
    split
    · next e => rw [(mix_perm _ _ _).count_eq, e]; exact Nat.le_refl _
    · exact Nat.le_refl _
  | life =>
    refine same _ ?_ zone final card
    simp only [Op.apply]
    repeat' split
    all_goals rfl
  | limitLife | stand | swapLanes | joinFoe =>
    refine same _ ?_ zone final card
    simp only [Op.apply]; split <;> rfl
  | _ => exact Nat.le_refl _

theorem settles_law : Law Settles :=
  ⟨fun _ _ _ _ => Nat.le_refl _, fun ab bc z h c => Nat.le_trans (ab z h c) (bc z h c), settles_op,
    fun _ _ _ _ _ _ => Nat.le_refl _⟩

end TwistedFables
