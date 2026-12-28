import TwistedFables.Proofs.Discarding

/-!
# 小紅帽
-/

namespace TwistedFables.Rules.RedHood
open State TwistedFables.RedHood

/-- 兜帽系統: 可以捨棄至多一張技能牌來將傷害減少X. The damage shrinks by exactly the level of the card. -/
theorem the_hood_reduces_the_damage_by_the_level (s : State) (p : Pid) (value : Int) :
    ((hood p value).after s).incoming = s.incoming - levelOf s p value := by
  have run : (hood p value).after s =
      Op.apply ((discardSkill p value).after s) (.incoming (((discardSkill p value).after s).incoming - levelOf s p value)) := by
    unfold hood Rule.after discardSkill
    simp only [↓Rule.run_table_bind, Rule.run_bind, Rule.run_ite, Rule.run_pure]
    split <;> rfl
  have uses : (discardSkill p value).Uses Aside := by follow_ops
  rw [run]
  show ((discardSkill p value).after s).incoming - _ = _
  rw [(uses.aside s).1]

/-- She is asked about damage from an enemy as long as some of it is left, and never about damage of 0. -/
theorem the_hood_is_for_damage_that_is_left (s : State) (p source : Pid) (amount : Nat) (red : (s.player p).character = .redHood)
    (hood : s.Has p .hoodSystem) (enemy : (s.player source).team ≠ (s.player p).team) :
    ((announceDamage p source amount).after s).coming =
      s.coming ++ (if s.reduction p < amount then [⟨p, .hood⟩] else []) ++ [⟨p, .takeDamage source⟩] := by
  unfold announceDamage Rule.after
  simp only [↓Rule.run_table_bind, enemy, ite_false, hood, true_and, red, reduceCtorEq, false_and]
  split <;> simp [later, Rule.run_bind, Op.apply]

/-- Only one skill card can be given for it, or none. Every card that is offered has a level. -/
theorem the_hood_asks_for_a_skill_card (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .hood) :
    value = 0 ∨ ∃ card, s.handCard p value = some card ∧ card.isSkill := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSkillCard, decide_eq_true_eq] at h
  cases c : s.handCard p value <;> simp_all

/-- 變異感應: whatever is offered, the enemy is in range in the end. -/
theorem mutant_sense_always_reaches (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .sense) :
    s.InRange p ((s.use.card.range s.use.o).getD 0 + levelOf s p value) := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSense, decide_eq_true_eq] at h
  exact h.2

/-- More range adds nothing when the enemy is in range already. -/
theorem more_range_adds_nothing_in_range (s : State) (p : Pid) (range more amount : Nat) (reaches : s.InRange p range) :
    (strike p (range + more) amount).after s = (strike p range amount).after s := by
  have farther : s.InRange p (range + more) := ⟨reaches.1, Nat.le_add_right_of_le reaches.2⟩
  rw [strike_run, strike_run, ite_eq_left farther, ite_eq_left reaches]

/-- So she is asked about it only when the enemy is out of range, or when a relic can still make use of the
card that she discards. -/
theorem mutant_sense_is_for_an_enemy_out_of_range (s : State) (p : Pid) (skill : s.use.kind = .skill)
    (slot : s.use.slot ≠ .defense) :
    ((RedHood.beforeUse p).after s).coming = s.coming ++
      (if s.Has p .mutantSense ∧ (¬ s.InRange p ((s.use.card.range s.use.o).getD 0) ∨ GainsByDiscarding s p)
        then [⟨p, .sense⟩] else []) ++
      (if s.Has p .overloadBurn then [⟨p, .overload⟩] else []) := by
  unfold RedHood.beforeUse Rule.after
  simp only [↓Rule.run_table_bind, skill, slot, ne_eq, not_false_eq_true, and_self, ite_true]
  split <;> split <;> simp [later, Op.apply]

/-- Without a relic that can, one skill card is never asked for in range. -/
theorem without_relics_nothing_comes_back (s : State) (p : Pid) (none : ∀ cell, s.pile (.beside cell) = []) :
    ¬ GainsByDiscarding s p := by
  simp [GainsByDiscarding, State.MayRecycle, none]

/-- 緊急屏障 and its higher levels: 如果防禦不為0，對射程X內的對手造成2X點傷害. Without defense nothing comes of them. -/
theorem shields_strike_back_only_with_defense_left (s : State) (p : Pid) (effect : Effect) :
    (lasting p effect).after s =
      if 0 < (s.player p).defense ∧ s.InRange p effect.card.level
      then { s with coming := s.coming ++ [⟨s.foe p, .damage p (2 * effect.card.level)⟩] } else s := by
  unfold lasting
  show (if 0 < (s.player p).defense then strike p effect.card.level (2 * effect.card.level) else pure () : Rule Unit).after s = _
  by_cases h : 0 < (s.player p).defense
  · simp only [h, ite_true, true_and]; exact strike_run ..
  · simp only [h, ite_false, false_and]; rfl

/-- 板載緩存: a card that was stored in this turn cannot be taken back in the same turn. -/
theorem the_cache_keeps_a_card_until_the_next_turn (s : State) (p : Pid) (index : Nat) (copy : Fin 3)
    (is : copyAt s p index = some copy) (full : s.pile (.cache p copy) ≠ []) (now : copy ∈ (s.things p).stored) :
    canUseCache s p index = false := by
  simp [canUseCache, is, full, now]

/-- 系統入侵 repeats an action or a skill, never an ultimate, whoever used it. -/
theorem an_ultimate_cannot_be_repeated (s : State) (p q : Pid) (card : Card) :
    ¬ ((TwistedFables.ultimate p card).after s).CanRepeat q := by
  have run : ∃ t, (TwistedFables.ultimate p card).after s = Op.apply t (.previous fun u => { u with kind := .none }) := by
    unfold TwistedFables.ultimate Rule.after
    split <;> first | exact ⟨_, congrArg Prod.snd (Rule.run_bind ..)⟩ | exact ⟨s, rfl⟩
  obtain ⟨t, h⟩ := run
  rw [h]
  simp [State.CanRepeat, Op.apply]

end TwistedFables.Rules.RedHood
