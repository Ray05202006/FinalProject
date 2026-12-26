import TwistedFables.Proofs.Always

/-!
# What nothing undoes

A defeat, a victory, that somebody has had the ultimate, who plays what and in which team.
-/

namespace TwistedFables
open State

structure Lasts (s t : State) : Prop where
  cells : t.cells = s.cells
  teams : t.teams = s.teams
  first : t.first = s.first
  relics : t.relics = s.relics
  luck : t.luck = s.luck
  character : ∀ p, (t.player p).character = (s.player p).character
  team : ∀ p, (t.player p).team = (s.player p).team
  defeated : ∀ p, ¬ s.Alive p → ¬ t.Alive p
  winner : ∀ team, s.winner = some team → t.winner = some team
  ultimate : ∀ p, (s.player p).ultimateTaken → (t.player p).ultimateTaken
  turns : s.turnNumber ≤ t.turnNumber

theorem Lasts.refl (s : State) : Lasts s s :=
  ⟨rfl, rfl, rfl, rfl, rfl, fun _ => rfl, fun _ => rfl, fun _ h => h, fun _ h => h, fun _ h => h, Nat.le_refl _⟩

theorem Lasts.trans {a b c : State} (ab : Lasts a b) (bc : Lasts b c) : Lasts a c :=
  ⟨bc.cells.trans ab.cells, bc.teams.trans ab.teams, bc.first.trans ab.first, bc.relics.trans ab.relics,
    bc.luck.trans ab.luck, fun p => (bc.character p).trans (ab.character p), fun p => (bc.team p).trans (ab.team p),
    fun p h => bc.defeated p (ab.defeated p h), fun t h => bc.winner t (ab.winner t h),
    fun p h => bc.ultimate p (ab.ultimate p h), Nat.le_trans ab.turns bc.turns⟩

theorem Lasts.op (op : Op) (s : State) : Lasts s (op.apply s) := by
  have update : ∀ (p : Pid) (change : Player → Player),
      (∀ me : Player, me = s.player p → (change me).character = me.character ∧ (change me).team = me.team ∧ (me.life = 0 → (change me).life = 0) ∧
        (me.ultimateTaken → (change me).ultimateTaken)) → Lasts s (s.update p change) := by
    intro p change h
    have h := h (s.player p) rfl
    refine { Lasts.refl s with character := ?_, team := ?_, defeated := ?_, ultimate := ?_ } <;> intro q <;>
      by_cases e : q = p <;> simp_all [State.update, State.Alive]
  cases op with
  | moveCard source index target => simp only [Op.apply]; (repeat' split) <;> exact { Lasts.refl s with }
  | life p value =>
    simp only [Op.apply]
    split
    · exact .refl s
    · next alive =>
      split
      · split
        · exact .refl s
        · next isOpen =>
          have := update p (fun me => { me with life := 0 }) (by simp)
          have none : s.winner = none := by cases h : s.winner <;> simp_all
          split
          · exact { this with winner := by simp [none] }
          · exact { this with }
      · refine update p _ fun me h => ?_
        have : me.life ≠ 0 := by rw [h]; unfold State.Alive at alive; omega
        simp [this]
  | limitLife p limit => simp only [Op.apply]; split <;> first | exact .refl s | exact update p _ (by simp +contextual)
  | takeUltimate p | defense p value | raiseDefense p | things p change | token p which change | liftTentacles p =>
    unfold Op.apply; exact update p _ (by simp)
  | count p counter value => unfold Op.apply; exact update p _ (by cases counter <;> simp)
  | stand p cell => simp only [Op.apply]; split <;> first | exact update p _ (by simp) | exact .refl s
  | swapLanes team => simp only [Op.apply]; split <;> exact { Lasts.refl s with }
  | joinFoe p => simp only [Op.apply]; split <;> first | exact update p _ (by simp) | exact .refl s
  | tentacle p which cell => unfold Op.apply; exact update p _ (by intro me _; (repeat' split) <;> simp)
  | addToken p => unfold Op.apply; exact update p _ (by intro me _; split <;> simp)
  | startTurn p => exact { Lasts.refl s with turns := Nat.le_succ _ }
  | _ => exact { Lasts.refl s with }

theorem lasts_law : Law Lasts := ⟨.refl, .trans, .op, fun s _ _ => { Lasts.refl s with }⟩

end TwistedFables
