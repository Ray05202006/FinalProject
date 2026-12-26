import TwistedFables.Proofs.Always

/-!
# No card appears or disappears

Every operation that touches a card takes it from one place and puts it on another, or changes the
order of one pile.
-/

namespace TwistedFables
open State

/-- How many copies of a card there are, in all places together. -/
def State.copies (s : State) (card : Card) : Nat := (Zone.all.map fun zone => (s.pile zone).count card).sum

theorem Zone.all_nodup : Zone.all.Nodup := by decide +kernel

theorem Zone.mem_all (zone : Zone) : zone ∈ Zone.all := by
  cases zone with
  | hand p | deck p | discard p | play p | lasting p | morphs p | ultimates p | box p => revert p; decide +kernel
  | skills p slot => revert p; cases slot <;> decide +kernel
  | cache p copy => revert p copy; decide +kernel
  | supply kind => revert kind; decide +kernel
  | beside cell => revert cell; decide +kernel
  | removed | revealed | relicDeck | relicDiscard => decide +kernel

/-- Changing one number of a sum. -/
theorem sum_change {α : Type} [DecidableEq α] (f : α → Nat) (a : α) (n : Nat) (list : List α) (nodup : list.Nodup)
    (mem : a ∈ list) : (list.map fun b => if b = a then n else f b).sum + f a = (list.map f).sum + n := by
  induction list with
  | nil => simp at mem
  | cons b rest ih =>
    simp only [List.nodup_cons] at nodup
    simp only [List.map_cons, List.sum_cons]
    by_cases h : b = a
    · subst h
      have : (rest.map fun c => if c = b then n else f c) = rest.map f := by
        apply List.map_congr_left
        intro c hc
        have : c ≠ b := fun e => nodup.1 (e ▸ hc)
        simp [this]
      rw [this]; simp; omega
    · have := ih nodup.2 (by simpa [Ne.symm h] using mem)
      simp [h]; omega

theorem copies_setPile (s : State) (zone : Zone) (cards : List Card) (card : Card) :
    (s.setPile zone cards).copies card + (s.pile zone).count card = s.copies card + cards.count card := by
  have := sum_change (fun z => (s.pile z).count card) zone (cards.count card) Zone.all Zone.all_nodup (Zone.mem_all zone)
  unfold State.copies
  rw [← this]
  congr 2
  apply List.map_congr_left
  intro z _
  simp only [setPile]
  split <;> rfl

theorem swap_perm (cards : List Card) (i j : Nat) : (swap cards i j).Perm cards := by
  unfold swap
  split
  · next a b ha hb =>
    obtain ⟨hi, rfl⟩ := List.getElem?_eq_some_iff.mp ha
    obtain ⟨hj, rfl⟩ := List.getElem?_eq_some_iff.mp hb
    exact List.set_set_perm hi hj
  · exact .refl _

/-- Shuffling keeps the cards, whatever luck does. -/
theorem mix_perm (luck : Nat → Nat) (cards : List Card) (i : Nat) : (mix luck cards i).Perm cards := by
  induction i generalizing luck cards with
  | zero => exact .refl _
  | succ i ih => exact (ih _ _).trans (swap_perm _ _ _)

theorem taken_perm (cards : List Card) (i : Nat) (inside : i < cards.length) :
    (cards[i] :: cards.eraseIdx i).Perm cards := by
  induction cards generalizing i with
  | nil => simp at inside
  | cons card rest ih =>
    cases i with
    | zero => exact .refl _
    | succ i => exact (List.Perm.swap _ _ _).trans ((ih i (by simpa using inside)).cons card)

theorem copies_of_pile {s t : State} (h : t.pile = s.pile) (card : Card) : t.copies card = s.copies card := by
  unfold State.copies; rw [h]

theorem Op.copies (op : Op) (s : State) (card : Card) : (op.apply s).copies card = s.copies card := by
  cases op with
  | moveCard source index target =>
    unfold Op.apply
    dsimp only
    split
    · rfl
    · next moved h =>
      obtain ⟨inside, rfl⟩ := List.getElem?_eq_some_iff.mp h
      have h1 := copies_setPile s source ((s.pile source).eraseIdx index) card
      have h2 := copies_setPile (s.setPile source ((s.pile source).eraseIdx index)) target
        ((s.setPile source ((s.pile source).eraseIdx index)).pile target ++ [(s.pile source)[index]]) card
      have h3 := (taken_perm _ _ inside).count_eq card
      simp only [List.count_append, List.count_cons, List.count_nil] at h2 h3
      split
      · omega
      · rfl
  | shuffle zone =>
    have h1 := copies_setPile s zone (mix (fun n => s.luck (s.drawn + n)) (s.pile zone) ((s.pile zone).length - 1)) card
    rw [(mix_perm _ _ _).count_eq] at h1
    show (s.setPile zone _).copies card = _
    omega
  | life p value =>
    apply copies_of_pile
    unfold Op.apply
    dsimp only
    repeat' split
    all_goals rfl
  | limitLife p limit => apply copies_of_pile; unfold Op.apply; dsimp only; split <;> rfl
  | stand p cell => apply copies_of_pile; unfold Op.apply; dsimp only; split <;> rfl
  | swapLanes team => apply copies_of_pile; unfold Op.apply; dsimp only; split <;> rfl
  | joinFoe p => apply copies_of_pile; unfold Op.apply; dsimp only; split <;> rfl
  | _ => rfl

theorem copies_invariant (setup : Setup) (luck : Nat → Nat) :
    Invariant fun s => ∀ card, s.copies card = (setup.table luck).copies card :=
  ⟨fun op s h card => (op.copies s card).trans (h card), fun _ _ _ h => h⟩

end TwistedFables
