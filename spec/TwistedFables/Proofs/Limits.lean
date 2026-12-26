import TwistedFables.Proofs.Always

/-!
# What is limited by the tokens in the box

能量上限為25點, 12 tokens for ki, 12 for combos, 4 tentacles and 6 destiny tokens for each player.
-/

namespace TwistedFables
open State

structure Within (s : State) (p : Pid) : Prop where
  energy : (s.player p).energy ≤ 25
  ki : (s.player p).ki ≤ 12
  combo : (s.player p).combo ≤ 12
  tentacles : (s.player p).tentacles.length ≤ 4
  onBoard : ∀ cell ∈ (s.player p).tentacles, cell < s.cells
  tokens : (s.player p).tokens.length ≤ 6

theorem Within.op (op : Op) (s : State) (within : ∀ p, Within s p) (q : Pid) : Within (op.apply s) q := by
  have old := within q
  have board : 0 < 4 := by decide
  -- a change to one player concerns only that player
  have update : ∀ (p : Pid) (change : Player → Player),
      (∀ r, r = p → (change (s.player r)).energy ≤ 25 ∧ (change (s.player r)).ki ≤ 12 ∧ (change (s.player r)).combo ≤ 12 ∧
        (change (s.player r)).tentacles.length ≤ 4 ∧ (∀ cell ∈ (change (s.player r)).tentacles, cell < s.cells) ∧
        (change (s.player r)).tokens.length ≤ 6) → Within (s.update p change) q := by
    intro p change h
    by_cases e : q = p
    · obtain ⟨h1, h2, h3, h4, h5, h6⟩ := h q e
      constructor <;> simp only [State.update, e, ite_true] <;> rw [e] at h1 h2 h3 h4 h5 h6 <;> assumption
    · constructor <;> simp [State.update, e, old.energy, old.ki, old.combo, old.tentacles, old.tokens]
      exact old.onBoard
  have same : ∀ (p : Pid) (change : Player → Player),
      (∀ me : Player, (change me).energy = me.energy ∧ (change me).ki = me.ki ∧ (change me).combo = me.combo ∧
        (change me).tentacles = me.tentacles ∧ (change me).tokens.length = me.tokens.length) →
      Within (s.update p change) q := by
    intro p change h
    refine update p change fun r _ => ?_
    have w := within r
    obtain ⟨h1, h2, h3, h4, h5⟩ := h (s.player r)
    rw [h1, h2, h3, h4, h5]
    exact ⟨w.energy, w.ki, w.combo, w.tentacles, w.onBoard, w.tokens⟩
  cases op with
  | moveCard source index target => simp only [Op.apply]; (repeat' split) <;> exact { old with }
  | life p value =>
    simp only [Op.apply]
    split
    · exact old
    · split
      · split
        · exact old
        · have := same p (fun me => { me with life := 0 }) (by simp)
          split <;> exact { this with }
      · exact same p _ fun _ => by simp
  | limitLife p limit => simp only [Op.apply]; split <;> first | exact old | exact same p _ fun _ => by simp
  | takeUltimate p | defense p value | raiseDefense p | things p change => unfold Op.apply; exact same p _ fun _ => by simp
  | token p which change => unfold Op.apply; exact same p _ fun _ => by simp
  | count p counter value =>
    unfold Op.apply
    refine update p _ fun r _ => ?_
    have w := within r
    cases counter <;> simp [w.energy, w.ki, w.combo, w.tentacles, w.tokens, Counter.limit] <;>
      first | omega | exact w.onBoard | (refine ⟨by omega, w.onBoard⟩)
  | stand p cell => simp only [Op.apply]; split <;> first | exact same p _ fun _ => by simp | exact old
  | swapLanes team => simp only [Op.apply]; split <;> exact { old with }
  | joinFoe p => simp only [Op.apply]; split <;> first | exact same p _ fun _ => by simp | exact old
  | tentacle p which cell =>
    unfold Op.apply
    refine update p _ fun r _ => ?_
    have w := within r
    have on := w.onBoard
    have four := w.tentacles
    split
    · exact ⟨w.energy, w.ki, w.combo, w.tentacles, w.onBoard, w.tokens⟩
    · next inside =>
      have inside : cell < s.cells := Classical.not_not.mp inside
      split
      · refine ⟨w.energy, w.ki, w.combo, by simpa using four, fun c hc => ?_, w.tokens⟩
        rcases List.mem_or_eq_of_mem_set hc with h | h
        · exact on c h
        · exact h ▸ inside
      · split
        · next more =>
          refine ⟨w.energy, w.ki, w.combo, by simp only [List.length_append, List.length_singleton]; exact more, fun c hc => ?_, w.tokens⟩
          rcases List.mem_append.mp hc with h | h
          · exact on c h
          · rw [List.mem_singleton.mp h]; exact inside
        · exact ⟨w.energy, w.ki, w.combo, w.tentacles, w.onBoard, w.tokens⟩
  | liftTentacles p =>
    unfold Op.apply
    refine update p _ fun r _ => ?_
    have w := within r
    exact ⟨w.energy, w.ki, w.combo, by simp, by simp, w.tokens⟩
  | addToken p =>
    unfold Op.apply
    refine update p _ fun r _ => ?_
    have w := within r
    split
    · next more => exact ⟨w.energy, w.ki, w.combo, w.tentacles, w.onBoard, by simp only [List.length_append, List.length_singleton]; exact more⟩
    · exact ⟨w.energy, w.ki, w.combo, w.tentacles, w.onBoard, w.tokens⟩
  | _ => exact { old with }

theorem within_invariant : Invariant fun s => ∀ p, Within s p :=
  ⟨Within.op, fun _ _ _ h p => { h p with }⟩

theorem within_start (setup : Setup) (luck : Nat → Nat) (p : Pid) : Within (setup.table luck) p := by
  have : 0 < setup.cells := by unfold Setup.cells; split <;> decide
  have start : ∀ team, startingCell setup.cells team < setup.cells := by
    intro team; unfold Setup.cells startingCell; grind
  have player : (setup.table luck).player p = setup.player p := rfl
  by_cases seated : p.val < setup.seats
  · by_cases mermaid : setup.character p = .mermaid <;>
      constructor <;> simp [player, Setup.player, seated, mermaid] <;> exact start _
  · constructor <;> simp [player, Setup.player, seated]

end TwistedFables
