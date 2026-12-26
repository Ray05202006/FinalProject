import TwistedFables.Proofs.Discarding

/-!
# 輝夜姬

That she loses nothing while 炙熱的竹刀 is in force is in `Rules/Damage.lean`.
-/

namespace TwistedFables.Rules.Kaguya
open State TwistedFables.Kaguya

/-- 炙熱的竹刀: 直到你下個回合開始時. The next turn takes the protection away and makes 懲戒時刻 and 靈性本能
usable again. -/
theorem the_next_turn_ends_the_protection (s : State) (p : Pid) :
    let mine := ((Kaguya.turnStart p).after s).things p
    mine.untouchable = false ∧ mine.judged = false ∧ mine.instinct = false := by
  simp [Kaguya.turnStart, TwistedFables.things, Rule.after, Op.apply, State.update, State.things, Things.settled]

/-- 懲戒時刻: 每回合限一次，將一張防禦牌當作一張相同等級的攻擊牌來使用. While it can still be used a defense card
is worth its own level as an attack card, and after the first one no other can be used like that. -/
theorem a_defense_card_attacks_once_each_turn (s : State) (p : Pid) (level : Nat) :
    (s.MayJudge p → s.basicLevel p (.basic .defense level) .attack = some level) ∧
      ((noteJudged p (some (.basic .defense level)) .attack).after s).basicLevel p (.basic .defense level) .attack = none := by
  constructor
  · intro may; simp [State.basicLevel, State.Fits, may]
  · have : ¬ ((noteJudged p (some (.basic .defense level)) .attack).after s).MayJudge p := by
      simp [noteJudged, isDefense, TwistedFables.things, Rule.after, Op.apply, State.update, State.MayJudge, State.things,
        Things.settled]
    simp [State.basicLevel, State.Fits, this]

/-- 從手牌捨棄至多1張攻擊牌來對對手造成X點傷害，之後抽取1張牌: the damage is the level of the card. -/
theorem retaliation_does_the_level_of_the_card (s : State) (p : Pid) (value : Int) (card : Card) (some_ : 0 < value)
    (is : s.handCard p value = some card) (basic : ∃ slot level, card = .basic slot level) :
    ((retaliate p value).after s).coming = s.coming ++ [⟨s.foe p, .damage p card.level⟩, ⟨p, .draw 1⟩] := by
  have at_ : (s.pile (.hand p))[value.toNat - 1]? = some card := by
    unfold State.handCard at is; rwa [ite_eq_left some_] at is
  have plain : card.isPoison = false ∧ card ≠ .fire := by obtain ⟨_, _, rfl⟩ := basic; exact ⟨rfl, by simp⟩
  have zero : value ≠ 0 := by omega
  have thrown := discard_plain s p _ _ card at_ plain.1 plain.2
  obtain ⟨player, _⟩ := thrown_player s p (.hand p) (value.toNat - 1)
  have coming : (s.thrown p (.hand p) (value.toNat - 1)).coming = s.coming := (moveCard_except ..).2.2.1
  unfold Rule.after at thrown ⊢
  unfold retaliate
  simp only [zero, ite_false]
  simp only [↓Rule.run_table_bind, is, Rule.run_bind, thrown]
  show ((s.thrown p _ _).coming ++ [_]) ++ [_] = _
  rw [coming, List.append_assoc]
  simp only [State.foe, player]; rfl

/-- 逃脫: 你可以失去1點生命來移除你手牌或棄牌堆中的一張牌. She never pays with her last life, and matches
cannot be chosen. -/
theorem removing_a_card_never_takes_the_last_life (s : State) (p : Pid) (value : Int)
    (offered : value ∈ offeredIn s p .purge) (some_ : value ≠ 0) :
    1 < (s.player p).life ∧ ∃ card, s.chosen p value = some card ∧ card ≠ .fire := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalPurge, some_, false_or, decide_eq_true_eq] at h
  refine ⟨h.1, ?_⟩
  have can := h.2
  unfold State.CanRemove at can
  split at can
  · exact absurd can id
  · next card e => exact ⟨card, e, can⟩

/-- 注定的審判: 如果對手的防禦低於你的防禦，他失去X點生命，X等於你的防禦與他的防禦之間的差值. If he has at least as much
defense, nothing happens. -/
theorem inevitable_judgment_takes_the_difference (s : State) (p : Pid) (o : Nat) (who : Character)
    (lane : s.SameLane p (s.foe p)) (isOpen : s.winner = none) (hurtable : (s.things (s.foe p)).untouchable = false)
    (limit : (s.player (s.foe p)).life ≤ (s.player (s.foe p)).maxLife) :
    (((lasting p ⟨.ultimate who 2, o⟩).after s).player (s.foe p)).life =
      (s.player (s.foe p)).life - ((s.player p).defense - (s.player (s.foe p)).defense) := by
  have run : (lasting p ⟨.ultimate who 2, o⟩).after s =
      (loseLife (s.foe p) ((s.player p).defense - (s.player (s.foe p)).defense)).after s := by
    unfold lasting Rule.after
    simp only [↓Rule.run_table_bind, lane, ite_true]
    exact congrArg Prod.snd (Rule.run_bind ..)
  rw [run]
  simpa using (loseLife_player s (s.foe p) (s.foe p) _ isOpen hurtable limit).1

end TwistedFables.Rules.Kaguya
