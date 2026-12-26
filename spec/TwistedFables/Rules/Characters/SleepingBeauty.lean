import TwistedFables.Proofs.Discarding

/-!
# 睡美人

That she is never awake without a token is in `Rules/Table.lean`, because it holds in every state of
every game.
-/

namespace TwistedFables.Rules.SleepingBeauty
open State TwistedFables.SleepingBeauty

/-- 咒蔓-穿刺: 你可以同時對自己造成至多X點傷害. Whatever is offered, she survives it. -/
theorem hurting_herself_never_defeats_her (s : State) (p : Pid) (most : Nat) (value : Int)
    (alive : s.Alive p) (offered : value ∈ offeredIn s p (.hurtSelf most)) :
    0 < (s.player p).life - (value.toNat - (s.player p).defense) := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalHurtSelf, decide_eq_true_eq] at h
  unfold State.Alive at alive
  omega

/-- 放血療法: 失去2/4/6點生命 instead of a basic card, but never the last ones, and once each turn. -/
theorem bleeding_never_takes_the_last_life (s : State) (p : Pid) (value : Int) (pays : value < 0)
    (offered : value ∈ offeredIn s p (.playBasic 0)) :
    2 * value.natAbs < (s.player p).life ∧ (s.things p).bled = false := by
  have h := (List.mem_filter.mp offered).2
  have none : s.handCard p value = none := by unfold State.handCard; rw [ite_eq_right (by omega)]
  have zero : value ≠ 0 := by omega
  simp only [legal, Menu.legalPlay, zero, pays, none, State.CanBleed, true_and, false_or, decide_eq_true_eq] at h
  have h := h.resolve_right (by simp)
  exact ⟨by omega, by simpa using h.2.2.1⟩

/-- 每當你的生命因承受傷害而減少時，獲得與減少數量相同的覺醒標記: asleep, she gets one token for each point of life,
up to six, and with six she wakes up. -/
theorem losing_life_asleep_brings_tokens (s : State) (p source : Pid) (lost : Nat)
    (is : (s.player p).character = .sleepingBeauty) (asleep : (s.things p).awake = false)
    (few : (s.things p).awaken ≤ 6) :
    let mine := ((hurt p source lost).after s).things p
    mine.awaken = min 6 ((s.things p).awaken + lost) ∧ mine.awake = decide (6 ≤ (s.things p).awaken + lost) := by
  obtain ⟨tokens, count⟩ : ∃ n, n = max (s.things p).awaken (min 6 ((s.things p).awaken + lost)) := ⟨_, rfl⟩
  let cards := min (s.things p).daydream lost
  have run : (hurt p source lost).after s = (draw p cards).after
      (Op.apply (Op.apply s (.things p fun t => { t with awaken := tokens, awake := decide (6 ≤ tokens) }))
        (.things p fun t => { t with daydream := t.daydream - cards })) := by
    unfold hurt Rule.after
    simp only [↓Rule.run_table_bind, is, asleep, Bool.false_eq_true, ite_false, ← count]
    rfl
  dsimp only
  unfold State.things at *
  rw [run, (draw_run p cards _).2.2.1]
  simp only [Op.apply, State.update, ite_true, Things.settled] at count ⊢
  constructor
  · omega
  · rw [Bool.eq_iff_iff]
    simp only [Bool.and_eq_true, decide_eq_true_eq]
    omega

/-- 血脈重鑄: 花費所有的覺醒TOKEN，每花費一個覺醒TOKEN恢復1點生命. After that she is asleep. -/
theorem bloodline_turns_every_token_into_life (s : State) (p : Pid) (alive : s.Alive p) :
    let t := (SleepingBeauty.ultimate p 3).after s
    (t.player p).life = min (s.player p).maxLife ((s.player p).life + (s.things p).awaken) ∧
      (t.things p).awaken = 0 ∧ (t.things p).awake = false := by
  have some_ : (s.player p).life + (s.things p).awaken ≠ 0 := by unfold State.Alive at alive; omega
  have run : (SleepingBeauty.ultimate p 3).after s = (spendTokens p (s.things p).awaken).after
      (Op.apply s (.life p ((s.player p).life + (s.things p).awaken))) := rfl
  dsimp only
  rw [run, life_state s p _ alive some_]
  simp [spendTokens, TwistedFables.things, Rule.after, Op.apply, State.update, State.things, Things.settled]

/-- 醉夢: 接下來的O＋⬖次攻擊行動每一次都會獲得傷害+X. A skill that is used up adds nothing any more. -/
theorem a_burst_ends_after_its_attacks (bursts : List Burst) (used : ∀ burst ∈ bursts, burst.times = 0) :
    rise bursts = 0 := by
  unfold rise
  rw [List.filter_eq_nil_iff.mpr fun burst mem => by simp [used burst mem]]
  rfl

end TwistedFables.Rules.SleepingBeauty
