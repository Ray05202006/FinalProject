import TwistedFables.Proofs.Cards
import TwistedFables.Proofs.Effects

/-!
# Drawing
-/

namespace TwistedFables
open State Rule

theorem after_bind {α β : Type} (rule : Rule α) (f : α → Rule β) (s : State) :
    (rule >>= f).after s = (f (rule.run s).1).after (rule.after s) := by
  unfold Rule.after; rw [run_bind]

theorem forM_cons {β : Type} (f : β → Rule Unit) (b : β) (rest : List β) (s : State) :
    ((b :: rest).forM f).after s = (rest.forM f).after ((f b).after s) := after_bind (f b) (fun _ => rest.forM f) s

/-- When only one player has something to do, the round goes past everybody else. -/
theorem forM_single {f : Pid → Rule Unit} (a : Pid) (s : State)
    (others : ∀ t, t = s ∨ t = (f a).after s → ∀ q, q ≠ a → (f q).after t = t) :
    (pids.forM f).after s = (f a).after s := by
  have none : ∀ players : List Pid, a ∉ players → (players.forM f).after ((f a).after s) = (f a).after s := by
    intro players
    induction players with
    | nil => intro _; rfl
    | cons q rest ih =>
      intro no
      simp only [List.mem_cons, not_or] at no
      rw [forM_cons, others _ (.inr rfl) q fun e => no.1 e.symm]; exact ih no.2
  have all : ∀ players : List Pid, a ∈ players → players.Nodup → (players.forM f).after s = (f a).after s := by
    intro players
    induction players with
    | nil => intro h; cases h
    | cons q rest ih =>
      intro mem nodup
      rw [forM_cons]
      rw [List.nodup_cons] at nodup
      by_cases e : q = a
      · subst e; exact none rest nodup.1
      · rw [others s (.inl rfl) q e]; exact ih (by simpa [Ne.symm e] using mem) nodup.2
  exact all pids (mem_pids a) (by decide)

/-- The state apart from the cards of two zones and the luck used. -/
def Except (zones : List Zone) (s t : State) : Prop :=
  t.player = s.player ∧ t.agenda = s.agenda ∧ t.coming = s.coming ∧ t.use = s.use ∧ t.incoming = s.incoming ∧
    ∀ zone, zone ∉ zones → t.pile zone = s.pile zone

theorem Except.refl (zones : List Zone) (s : State) : Except zones s s := ⟨rfl, rfl, rfl, rfl, rfl, fun _ _ => rfl⟩

theorem Except.trans {zones : List Zone} {a b c : State} (ab : Except zones a b) (bc : Except zones b c) :
    Except zones a c := by
  obtain ⟨a1, a2, a3, a4, a5, a6⟩ := ab
  obtain ⟨b1, b2, b3, b4, b5, b6⟩ := bc
  exact ⟨b1.trans a1, b2.trans a2, b3.trans a3, b4.trans a4, b5.trans a5, fun z h => (b6 z h).trans (a6 z h)⟩

theorem Except.mono {zones more : List Zone} {s t : State} (h : Except zones s t) (sub : ∀ z ∈ zones, z ∈ more) :
    Except more s t := by
  obtain ⟨a1, a2, a3, a4, a5, a6⟩ := h
  exact ⟨a1, a2, a3, a4, a5, fun z h => a6 z fun m => h (sub z m)⟩

theorem moveCard_except (s : State) (source target : Zone) (index : Nat) :
    Except [source, target] s (Op.apply s (.moveCard source index target)) := by
  simp only [Op.apply]
  repeat' split
  all_goals first | exact .refl _ _ | skip
  refine ⟨rfl, rfl, rfl, rfl, rfl, fun zone h => ?_⟩
  simp only [List.mem_cons, List.not_mem_nil, or_false, not_or] at h
  simp [setPile, h.1, h.2]

/-- Moving all cards of a pile puts them on top of another one. -/
theorem moveAll_run (s : State) (source target : Zone) (other : source ≠ target)
    (may : ∀ (t : State) card, t.mayMove source card target) :
    let t := (moveAll source target).after s
    t.pile source = [] ∧ t.pile target = s.pile target ++ s.pile source ∧ Except [source, target] s t := by
  have go : ∀ (cards : List Card) (s : State), s.pile source = cards →
      let t := (cards.forM fun _ => moveCard source 0 target).after s
      t.pile source = [] ∧ t.pile target = s.pile target ++ cards ∧ Except [source, target] s t := by
    intro cards
    induction cards with
    | nil => intro s h; exact ⟨h, by simp [Rule.after], .refl _ _⟩
    | cons card rest ih =>
      intro s h
      have first : (moveCard source 0 target).after s = Op.apply s (.moveCard source 0 target) := rfl
      have top : (s.pile source)[0]? = some card := by rw [h]; rfl
      have left : (Op.apply s (.moveCard source 0 target)).pile source = rest := by
        simp [Op.apply, may, setPile, other, h]
      have added : (Op.apply s (.moveCard source 0 target)).pile target = s.pile target ++ [card] := by
        simp [Op.apply, top, may, setPile, other.symm]
      dsimp only
      rw [forM_cons, first]
      obtain ⟨h1, h2, h3⟩ := ih _ left
      exact ⟨h1, by rw [h2, added, List.append_assoc]; rfl, (moveCard_except ..).trans h3⟩
  exact go _ s rfl

/-- 每當你需要抽取卡牌但牌庫為空時，將棄牌區洗入牌庫中. No card gets lost, and there is one unless both are empty. -/
theorem readyDeck_run (s : State) (p : Pid) :
    let r := (readyDeck p).run s
    (r.2.pile (.deck p)).length + (r.2.pile (.discard p)).length =
        (s.pile (.deck p)).length + (s.pile (.discard p)).length ∧
      (r.1 = true ↔ r.2.pile (.deck p) ≠ []) ∧
      (r.2.pile (.deck p) = [] → (s.pile (.deck p)).length + (s.pile (.discard p)).length = 0) ∧
      Except [.deck p, .discard p] s r.2 := by
  unfold readyDeck
  simp only [↓run_table_bind, run_bind, run_ite, run_pure]
  split
  · next empty =>
    obtain ⟨h1, h2, h3⟩ := moveAll_run s (.discard p) (.deck p) (by simp) fun _ _ => rfl
    unfold Rule.after at h1 h2 h3
    generalize ((moveAll (.discard p) (.deck p)).run s).2 = t at h1 h2 h3
    have perm := mix_perm (fun n => t.luck (t.drawn + n)) (t.pile (.deck p)) ((t.pile (.deck p)).length - 1)
    have deck : ((shuffle (.deck p)).run t).2.pile (.deck p) =
        mix (fun n => t.luck (t.drawn + n)) (t.pile (.deck p)) ((t.pile (.deck p)).length - 1) := by
      show (if _ = _ then _ else _) = _; simp
    have rest : ∀ zone, zone ≠ .deck p → ((shuffle (.deck p)).run t).2.pile zone = t.pile zone := by
      intro zone h; show (if zone = _ then _ else _) = _; simp [h]
    have same : (((shuffle (.deck p)).run t).2.pile (.deck p)).length = (s.pile (.discard p)).length := by
      rw [deck, perm.length_eq, h2, empty]; rfl
    refine ⟨?_, by simp, fun none => ?_, ?_⟩
    · rw [same, rest _ (by simp), h1, empty]; simp
    · rw [none] at same; rw [empty, ← same]; rfl
    · refine (h3.mono (by simp)).trans ⟨rfl, rfl, rfl, rfl, rfl, fun zone h => rest zone ?_⟩
      rintro rfl; simp at h
  · next some_ =>
    exact ⟨rfl, by simp, fun h => absurd h some_, .refl _ _⟩

/-- Drawing brings as many cards as asked for, as long as deck and discard pile have them. -/
theorem draw_run (p : Pid) (count : Nat) (s : State) :
    let t := (draw p count).after s
    let there := (s.pile (.deck p)).length + (s.pile (.discard p)).length
    (t.hand p).length = (s.hand p).length + min count there ∧
      (t.pile (.deck p)).length + (t.pile (.discard p)).length = there - count ∧
      Except [.deck p, .discard p, .hand p] s t := by
  unfold draw
  suffices ∀ (list : List Nat) (s : State), let t := (list.forM fun _ => do
        if ← readyDeck p then takeTop (.deck p) (.hand p)).after s
      let there := (s.pile (.deck p)).length + (s.pile (.discard p)).length
      (t.hand p).length = (s.hand p).length + min list.length there ∧
        (t.pile (.deck p)).length + (t.pile (.discard p)).length = there - list.length ∧
        Except [.deck p, .discard p, .hand p] s t by
    simpa using this (List.range count) s
  intro list
  induction list with
  | nil => intro s; exact ⟨by simp [Rule.after], by simp [Rule.after], .refl _ _⟩
  | cons n rest ih =>
    intro s
    dsimp only
    rw [forM_cons, after_bind]
    obtain ⟨h1, h2, h3, h4⟩ := readyDeck_run s p
    have hand : ((readyDeck p).after s).hand p = s.hand p := h4.2.2.2.2.2 _ (by simp)
    unfold Rule.after at *
    generalize (readyDeck p).run s = r at h1 h2 h3 h4 hand
    by_cases some_ : r.2.pile (.deck p) = []
    · have no : r.1 = false := by simpa [some_] using h2
      have zero := h3 some_
      simp only [no, Bool.false_eq_true, ite_false]
      obtain ⟨i1, i2, i3⟩ := ih r.2
      rw [h1, zero] at i1 i2
      refine ⟨?_, ?_, (h4.mono (by simp)).trans i3⟩
      · refine i1.trans ?_; rw [hand, zero]; simp
      · refine i2.trans ?_; rw [zero]; simp
    · have yes : r.1 = true := h2.mpr some_
      simp only [yes, ite_true]
      obtain ⟨card, top⟩ : ∃ card, (r.2.pile (.deck p)).getLast? = some card := by
        cases e : (r.2.pile (.deck p)).getLast? with
        | none => exact absurd (List.getLast?_eq_none_iff.mp e) some_
        | some card => exact ⟨card, rfl⟩
      obtain ⟨t1, t2, t3, t4⟩ := takeTop_run r.2 (.deck p) (.hand p) (by simp) card top rfl
      have except : Except [.deck p, .hand p] r.2 ((takeTop (.deck p) (.hand p)).after r.2) := moveCard_except ..
      unfold Rule.after at t1 t2 t3 t4 except
      generalize ((takeTop (.deck p) (.hand p)).run r.2).2 = u at t1 t2 t3 t4 except
      obtain ⟨i1, i2, i3⟩ := ih u
      have deck := t3
      have discard : u.pile (.discard p) = r.2.pile (.discard p) := t4 _ (by simp) (by simp)
      have pos : 0 < (r.2.pile (.deck p)).length := List.length_pos_iff.mpr some_
      have size : (u.pile (.deck p)).length + (u.pile (.discard p)).length + 1 =
          (s.pile (.deck p)).length + (s.pile (.discard p)).length := by
        rw [deck, discard, List.length_dropLast]; omega
      have hand' : (u.hand p).length = (s.hand p).length + 1 := by
        unfold State.hand at *; rw [t2, List.length_append, hand]; rfl
      refine ⟨?_, ?_, (h4.mono (by simp)).trans ((except.mono (by simp)).trans i3)⟩
      · refine i1.trans ?_; rw [hand']; simp only [List.length_cons]; omega
      · refine i2.trans ?_; simp only [List.length_cons]; omega

end TwistedFables
