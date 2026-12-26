import TwistedFables.Proofs.Discarding

/-!
# 白雪公主
-/

namespace TwistedFables.Rules.SnowWhite
open State TwistedFables.SnowWhite

/-- What a poison card costs: 0, 1 or 2 life by its level, and one more for each 至純之毒 in force. -/
def cost (s : State) (snowWhite : Pid) (card : Card) : Nat := card.level - 1 + s.morphs snowWhite .purestPoison

/-- 中毒牌: 進入棄牌堆時失去0/1/2點生命. In whatever way the card gets there, a player loses exactly that, and
the defense does not help. This is for a single Snow White on the other side. -/
theorem poison_costs_life_when_it_is_discarded (s : State) (p snowWhite : Pid) (source : Zone) (index : Nat) (card : Card)
    (there : (s.pile source)[index]? = some card) (poison : card.isPoison)
    (isOpen : s.winner = none) (hurtable : (s.things p).untouchable = false)
    (limit : (s.player p).life ≤ (s.player p).maxLife)
    (opposes : s.Opposes snowWhite p) (is : (s.player snowWhite).character = .snowWhite)
    (single : ∀ q, q ≠ snowWhite → s.Opposes q p → (s.player q).character ≠ .snowWhite) :
    (((discard p source index).after s).player p).life = (s.player p).life - cost s snowWhite card := by
  obtain ⟨player, winner⟩ := thrown_player s p source index
  have opposes' : ∀ q, (s.thrown p source index).Opposes q p ↔ s.Opposes q p := by
    intro q; unfold State.Opposes State.Alive; rw [player]
  rw [discard_run s p source index card there, react_poison _ p snowWhite source card poison ((opposes' _).mpr opposes)
    (by rw [player]; exact is) (fun q other h => by rw [player]; exact single q other ((opposes' q).mp h)), thrown_morphs]
  have := (loseLife_player (s.thrown p source index) p p (cost s snowWhite card) (winner.trans isOpen)
    (by unfold State.things; rw [player]; exact hurtable) (by rw [player]; exact limit)).1
  simpa [player, cost] using this

/-- 七蛇之怒: 對手失去X點生命，X等於他棄牌堆中中毒牌的數量, out of the life and not the defense. -/
theorem wrath_of_seven_serpents (s : State) (p : Pid) (isOpen : s.winner = none)
    (hurtable : (s.things (s.foe p)).untouchable = false)
    (limit : (s.player (s.foe p)).life ≤ (s.player (s.foe p)).maxLife) :
    let foe := s.foe p
    let t := (SnowWhite.ultimate p 1).after s
    (t.player foe).life = (s.player foe).life - (s.pile (.discard foe)).countP Card.isPoison ∧
      (t.player foe).defense = (s.player foe).defense := by
  have run : (SnowWhite.ultimate p 1).after s = (loseLife (s.foe p) ((s.pile (.discard (s.foe p))).countP Card.isPoison)).after s := by
    show (loseLife _ _ >>= fun _ => pure ()).after s = _
    rw [after_bind]; rfl
  dsimp only
  rw [run]
  have := loseLife_player s (s.foe p) (s.foe p) ((s.pile (.discard (s.foe p))).countP Card.isPoison) isOpen hurtable limit
  exact ⟨by simpa using this.1, this.2.2.1⟩

/-- 水晶之棺 asks only after an attack that did at least two points of damage. -/
theorem crystal_coffin_needs_two_points_of_damage (s : State) (p : Pid) (weak : s.use.dealt < 2) :
    (SnowWhite.afterUse p).after s = s := by
  unfold SnowWhite.afterUse Rule.after
  simp only [↓Rule.run_table_bind, Rule.run_ite, Rule.run_pure]
  rw [ite_eq_right (by omega)]

/-- 玷污的恩惠: at most O cards are handed out, and never more than there are. -/
theorem no_more_poison_than_there_is (s : State) (p : Pid) (most : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.handOutPoison most)) :
    0 ≤ value ∧ value ≤ most ∧ value ≤ (s.pile (.box p)).length := by
  have h := (List.mem_filter.mp offered).2
  simpa [legal, legalHandOut] using h

end TwistedFables.Rules.SnowWhite
