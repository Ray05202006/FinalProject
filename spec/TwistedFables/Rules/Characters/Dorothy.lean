import TwistedFables.Proofs.Discarding
import TwistedFables.Rules.Moving

/-!
# 桃樂絲
-/

namespace TwistedFables.Rules.Dorothy
open State TwistedFables.Dorothy

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- 將對手擊退O格, 獲得傷害+Y，Y為無法後退的格子數量: the cells that the enemy really goes and the extra damage are O
together, wherever the two stand. -/
theorem the_edge_turns_pushing_into_damage (h : Reachable setup luck s) (p : Pid) (alive : s.Alive p)
    (foeAlive : s.Alive (s.foe p)) (lane : s.SameLane p (s.foe p)) (o : Nat) :
    ((knockBack p o).after s).distance p (s.foe p) + (o - s.roomBehind p) = s.distance p (s.foe p) + o := by
  have good := reachable_good h
  have apart := good.apart p (s.foe p) (fun e => good.foes p (congrArg (fun q => (s.player q).team) e.symm)) alive foeAlive lane
  have onP := good.onBoard p
  have onFoe := good.onBoard (s.foe p)
  obtain ⟨own, right, left⟩ := knock_back_opens_the_distance h p alive foeAlive lane o
  unfold State.distance State.roomBehind State.toward
  dsimp only at own right left ⊢
  rcases Nat.lt_or_gt_of_ne apart with lt | gt
  · have := right lt
    simp only [own, this, lt, ite_true]
    omega
  · have := left gt
    simp only [own, this, Nat.not_lt.mpr (Nat.le_of_lt gt), ite_false]
    omega

/-- The attack itself: the enemy is pushed first, and then gets X+O and that extra damage. -/
theorem first_the_push_and_then_the_damage (s : State) (p : Pid) (u : Use) (slot : u.slot = .attack)
    (inRange : s.InRange p 1) :
    ((Dorothy.skill p u).after s).coming =
      s.coming ++ [⟨p, .pushBack u.o⟩, ⟨s.foe p, .damage p (u.level + u.o + (u.o - s.roomBehind p))⟩] := by
  have run : (Dorothy.skill p u).after s =
      (strike p 1 (u.level + u.o + (u.o - s.roomBehind p))).after ((later p (.pushBack u.o)).after s) := by
    unfold Dorothy.skill Rule.after
    simp only [↓Rule.run_table_bind, slot]
    exact congrArg Prod.snd (Rule.run_bind ..)
  rw [run, strike_run, ite_eq_left (by exact inRange)]
  simp [later_run]; rfl

/-- 只打出技能牌而不為他打出基本牌 is for a skill right after a skill. Whatever else she does breaks it. -/
theorem anything_else_breaks_the_combo (s : State) (p : Pid) : ¬ (didSomethingElse.after s).CanSkipBasic p := by
  simp [didSomethingElse, Rule.after, Op.apply, State.CanSkipBasic]

theorem only_a_skill_starts_a_combo (s : State) (p : Pid) (can : s.CanSkipBasic p) : s.previous.kind = .skill := by
  unfold State.CanSkipBasic at can
  simp_all

/-- 完成一次連擊並獲得一個連擊TOKEN, one more for each 無所遁形, and one more for each 超越機器 when the second skill is of
a higher level. -/
theorem what_a_combo_brings (s : State) (p : Pid) (higher : Bool) :
    (((gainCombo p higher).after s).player p).combo = min 12 ((s.player p).combo +
      (1 + s.morphs p .nowhereToHide + if higher then s.morphs p .beyondMachine else 0)) := by
  simp [gainCombo, gain, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit]

/-- 花費X個連擊TOKEN: no ultimate is offered to her without a token. -/
theorem no_ultimate_without_combo_tokens (s : State) (p : Pid) (value : Int) (number : Nat)
    (offered : value ∈ offeredIn s p .chooseUltimate) (is : s.handCard p value = some (.ultimate .dorothy number)) :
    0 < (s.player p).combo := by
  have h := (List.mem_filter.mp offered).2
  have some_ : value ≠ 0 := by rintro rfl; simp [State.handCard] at is
  simp only [legal, Menu.legalUltimate, some_, is, false_or, decide_eq_true_eq, Option.any_some] at h
  simpa [Dorothy.canUseUltimate] using h.2.2.2

/-- 獅子: 花費X個連擊TOKEN，獲得傷害X並獲得X點能量. -/
theorem the_lion_pays_for_everything (s : State) (p : Pid) (value : Int) (card : Card)
    (offered : value ∈ offeredIn s p (.spendCombo card)) (is : card = .ultimate .dorothy 1) (inRange : s.InRange p 1)
    (limit : (s.player p).combo ≤ 12) :
    let t := (spendCombo p card value).after s
    (t.player p).combo + value.toNat = (s.player p).combo ∧
      (t.player p).energy = min 25 ((s.player p).energy + value.toNat) ∧
      t.coming = s.coming ++ [⟨s.foe p, .damage p value.toNat⟩] := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSpend, decide_eq_true_eq] at h
  subst is
  let u := (spend p .combo value.toNat).after s
  have there : u.InRange p 1 ∧ u.foe p = s.foe p := by
    have same : ∀ q, (u.player q).cell = (s.player q).cell ∧ (u.player q).lane = (s.player q).lane ∧
        (u.player q).foe = (s.player q).foe := by
      intro q
      have body := (show (spend p .combo value.toNat).Uses Harmless by follow_ops).body s
      have := body.2 q
      exact ⟨this.2.2.2.2.1, this.2.2.2.2.2.1, this.2.2.2.2.2.2.1⟩
    refine ⟨?_, (same p).2.2⟩
    unfold State.InRange State.SameLane State.distance State.foe at *
    rw [(same p).2.2, (same p).2.1, (same p).1, (same _).2.1, (same _).1]; exact inRange
  have run : (spendCombo p (.ultimate .dorothy 1) value).after s =
      (gain p .energy value.toNat).after ((strike p 1 value.toNat).after u) := by
    show (spend p .combo value.toNat >>= fun _ => strike p 1 value.toNat >>= fun _ => gain p .energy value.toNat).after s = _
    rw [after_bind, after_bind]
  dsimp only
  rw [run, strike_run, ite_eq_left there.1, there.2]
  refine ⟨?_, ?_, ?_⟩
  · simp [u, gain, spend, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit]; omega
  · simp [u, gain, spend, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit]
  · simp [u, gain, spend, setCount, Rule.after, Op.apply, State.update]

/-- 從手牌中棄掉至多X張基本牌來抽取多一張的牌（沒有棄牌就不抽牌）: when she stops after `gone` cards. -/
theorem one_card_more_than_she_gave (s : State) (p : Pid) (count gone : Nat) :
    (Dorothy.swap p count gone 0).after s = if 0 < gone then (draw p (gone + 1)).after s else s := by
  unfold Dorothy.swap Rule.after
  by_cases h : 0 < gone <;> simp [h]

end TwistedFables.Rules.Dorothy
