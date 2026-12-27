import TwistedFables.Proofs.Discarding

/-!
# 愛麗絲
-/

namespace TwistedFables.Rules.Alice
open State TwistedFables.Alice

/-- 每一回合開始時，必須變為當前不同的身份: there is always an identity to choose, never the present one, and the
one that is chosen is the one she gets. -/
theorem every_turn_brings_a_new_identity (s : State) (p : Pid) (value : Int)
    (offered : value ∈ offeredIn s p .chooseIdentity) :
    let after := ((chooseIdentity p value).after s).things p
    after.identity ≠ (s.things p).identity ∧ after.identity ≠ none := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalIdentity, decide_eq_true_eq] at h
  have run : (((chooseIdentity p value).after s).things p).identity = identityOf value := by
    simp [chooseIdentity, TwistedFables.things, Rule.after, Op.apply, State.update, State.things, Things.settled]
  dsimp only
  rw [run]
  exact ⟨h.2, h.1⟩

theorem she_can_always_change (s : State) (p : Pid) : 2 ≤ (offeredIn s p .chooseIdentity).length := by
  have : offeredIn s p .chooseIdentity = [1, 2, 3].filter fun v => legalIdentity s p v := rfl
  rw [this]
  cases h : (s.things p).identity with
  | none => simp [legalIdentity, identityOf, h]
  | some identity => cases identity <;> simp [legalIdentity, identityOf, h]

/-- 紅心皇后, 瘋帽子, 柴郡貓: each identity makes one kind of card better by 1 and another one worse by 1, and
nothing else. -/
theorem an_identity_gives_as_much_as_it_takes (identity : Option Identity) :
    identityBonus identity .attack + identityBonus identity .defense + identityBonus identity .move = 0 := by
  cases identity with
  | none => rfl
  | some identity => cases identity <;> rfl

/-- 無休止的派對: 連續使用不能超過三次. -/
theorem no_more_than_three_parties_in_a_row (s : State) (p : Pid) (value : Int)
    (offered : value ∈ offeredIn s p .chooseUltimate) (is : s.handCard p value = some (.ultimate .alice 1)) :
    (s.things p).parties < 3 ∧ (s.things p).party = false := by
  have h := (List.mem_filter.mp offered).2
  have some_ : value ≠ 0 := by rintro rfl; simp [State.handCard] at is
  simp only [legal, Menu.legalUltimate, some_, is, false_or, decide_eq_true_eq, Option.any_some] at h
  have h := h.2.2.2
  simp [Alice.canUseUltimate] at h
  exact ⟨h.2, h.1⟩

/-- 開啟牌局: the enemy shows cards one after the other, and never the same one twice. -/
theorem no_card_is_shown_twice (s : State) (p : Pid) (count last : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.showCard count last)) (some_ : value ≠ 0) :
    last < value ∧ ∃ card, s.handCard p value = some card ∧ s.IsBasicFor p card := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalShow, some_, false_or, decide_eq_true_eq] at h
  cases c : s.handCard p value <;> simp_all

/-- 每有一張他不能或不願意展示，你獲得傷害+O: each card that is shown makes the attack weaker by O. -/
theorem every_shown_card_saves_the_enemy_damage (s : State) (p : Pid) (inRange : s.InRange p s.use.level)
    (few : s.shown.length ≤ 2 + s.use.level) :
    ∃ before, ((strikeAfterShowing p).after s).coming = before ++ [⟨s.foe p, .damage p
      (s.use.level + (2 + s.use.level) * s.use.o - s.shown.length * s.use.o)⟩] := by
  have become : ∀ t : State, ∃ more, (mayBecome p .redQueen).after t = { t with coming := t.coming ++ more } := by
    intro t
    unfold mayBecome Rule.after
    simp only [↓Rule.run_table_bind, Rule.run_ite, Rule.run_pure]
    split
    · exact ⟨[⟨p, .become .redQueen⟩], rfl⟩
    · exact ⟨[], by simp⟩
  obtain ⟨more, h⟩ := become ((later p .copyShown).after s)
  have run : (strikeAfterShowing p).after s =
      (strike p s.use.level (s.use.level + (2 + s.use.level - s.shown.length) * s.use.o)).after
        ((mayBecome p .redQueen).after ((later p .copyShown).after s)) := by
    show (later p .copyShown >>= fun _ => mayBecome p .redQueen >>= fun _ => strike _ _ _).after s = _
    rw [after_bind, after_bind]
  rw [run, h, strike_run, ite_eq_left (by exact inRange)]
  refine ⟨((later p .copyShown).after s).coming ++ more, ?_⟩
  have : s.shown.length * s.use.o ≤ (2 + s.use.level) * s.use.o := Nat.mul_le_mul_right _ few
  rw [Nat.add_sub_assoc this, ← Nat.sub_mul]
  rfl

/-- With O = 0 the attack does its level, whatever the enemy shows. -/
theorem without_o_cards_save_nothing (s : State) (p : Pid) (inRange : s.InRange p s.use.level)
    (few : s.shown.length ≤ 2 + s.use.level) (none : s.use.o = 0) :
    ∃ before, ((strikeAfterShowing p).after s).coming = before ++ [⟨s.foe p, .damage p s.use.level⟩] := by
  simpa [none] using every_shown_card_saves_the_enemy_damage s p inRange few

/-- So the enemy is asked for them only when O is more than 0. -/
theorem cards_are_shown_when_they_save_something (s : State) (p : Pid) (u : Use) (attack : u.slot = .attack) :
    ((Alice.skill p u).after s).coming =
      s.coming ++ (if 0 < u.o then [⟨s.foe p, .showCard (2 + u.level) 0⟩] else []) ++ [⟨p, .aliceStrike⟩] := by
  unfold Alice.skill Rule.after
  simp only [attack, Rule.run_bind]
  split <;> simp [later, Rule.run_bind, Op.apply] <;> rfl

end TwistedFables.Rules.Alice
