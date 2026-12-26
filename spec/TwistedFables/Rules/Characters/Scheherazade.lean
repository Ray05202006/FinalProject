import TwistedFables.Proofs.Discarding

/-!
# 山魯佐德
-/

namespace TwistedFables.Rules.Scheherazade
open State TwistedFables.Scheherazade

/-- 移動到另一個供應牌庫: a token never stays where it is, and it goes only to a supply that an opponent can still buy
from. -/
theorem a_token_always_goes_somewhere_else (s : State) (p : Pid) (which : Nat) (where_ : Where) (value : Int)
    (offered : value ∈ offeredIn s p (.placeToken which where_)) :
    ∃ shop token, shopAt s p value = some shop ∧ IsOpen s shop ∧ (s.player p).tokens[which]? = some token ∧
      token.shop ≠ some shop := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalPlaceToken] at h
  cases a : shopAt s p value with
  | none => simp [a] at h
  | some shop =>
    cases b : (s.player p).tokens[which]? with
    | none => simp [a, b] at h
    | some token =>
      simp only [a, b, Option.any_some, Bool.and_eq_true, decide_eq_true_eq] at h
      exact ⟨shop, token, rfl, h.1.1, rfl, h.1.2⟩

/-- 將所有的命運TOKEN移動到其他供應牌庫上（移動之前沒有命運TOKEN的牌庫）. -/
theorem at_the_start_of_a_turn_tokens_go_to_new_supplies (s : State) (p : Pid) (which : Nat) (value : Int) (shop : Shop)
    (offered : value ∈ offeredIn s p (.placeToken which .emptyBefore)) (is : shopAt s p value = some shop) :
    ∀ token ∈ (s.player p).tokens, token.before ≠ some shop := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalPlaceToken, is, Option.any_some, Bool.and_eq_true] at h
  simpa using h.2

/-- 該供應牌庫上每有一枚命運TOKEN則他必須額外花費1點能量, while a net is in force, and nothing without. Several nets count
once. -/
theorem a_net_costs_one_energy_for_each_token (s : State) (p : Pid) (shop : Shop) (net : Effect)
    (inForce : net ∈ (s.things p).effects) (skill : net.card.isSkill) (slot : net.card.slot = .defense) :
    s.surcharge p shop = (s.player p).tokens.countP fun token => token.shop = some shop := by
  unfold State.surcharge
  rw [ite_eq_left (List.any_eq_true.mpr ⟨net, inForce, by simp [skill, slot]⟩)]
  rfl

theorem no_net_no_surcharge (s : State) (p : Pid) (shop : Shop) (none_ : (s.things p).effects = []) :
    s.surcharge p shop = 0 := by simp [State.surcharge, none_]

/-- What happens to one token at the start of her turn. -/
def turnBlue (p : Pid) (which : Nat) : Rule Unit := do
  Op.token p which fun t => { t with red := false, before := t.shop }
  later p (.placeToken which .emptyBefore)

/-- One token after the other. A token that is still red afterwards was red before and had no turn. -/
theorem blue_again (p : Pid) (list : List Nat) (s : State) :
    let t := (list.forM (turnBlue p)).after s
    (∀ i token, (t.player p).tokens[i]? = some token → token.red = true →
      i ∉ list ∧ ∃ old, (s.player p).tokens[i]? = some old ∧ old.red = true) ∧
      (t.player p).tokens.length = (s.player p).tokens.length ∧ t.winner = s.winner ∧
      ∀ q, q ≠ p → t.player q = s.player q := by
  induction list generalizing s with
  | nil => exact ⟨fun i token h red => ⟨by simp, token, h, red⟩, rfl, rfl, fun _ _ => rfl⟩
  | cons which rest ih =>
    dsimp only
    rw [forM_cons]
    let u := (turnBlue p which).after s
    have tokens : (u.player p).tokens =
        (s.player p).tokens.modify which fun t => { t with red := false, before := t.shop } := by
      simp [u, turnBlue, later, Rule.after, Op.apply, State.update]
    obtain ⟨red, length, winner, player⟩ := ih u
    refine ⟨fun i token h isRed => ?_, by rw [length, tokens, List.length_modify], winner, fun q other => ?_⟩
    · obtain ⟨no, old, h', oldRed⟩ := red i token h isRed
      rw [tokens, List.getElem?_modify] at h'
      by_cases e : which = i
      · subst e
        cases c : (s.player p).tokens[which]? <;> simp [c] at h'
        subst h'; simp at oldRed
      · simp [e] at h'
        exact ⟨by simpa [Ne.symm e] using no, old, h', oldRed⟩
    · rw [player q other]
      simp [u, turnBlue, later, Rule.after, Op.apply, State.update, other]

/-- Operations that leave the destiny tokens alone. -/
def NoTokens : Op → Prop
  | .addToken _ | .token _ _ _ => False
  | _ => True

theorem no_tokens {rule : Rule Unit} (h : rule.Uses NoTokens) (s : State) (p : Pid) :
    ((rule.after s).player p).tokens = (s.player p).tokens := by
  refine h.leads (Leads := fun s t => (t.player p).tokens = (s.player p).tokens) (fun _ => rfl)
    (fun ab bc => bc.trans ab) ?_ s
  intro op kind s
  have update : ∀ (q : Pid) (change : Player → Player), (∀ me, (change me).tokens = me.tokens) →
      ((s.update q change).player p).tokens = (s.player p).tokens := by
    intro q change h
    by_cases e : p = q <;> simp [State.update, e, h]
  cases op with
  | addToken | token => exact absurd kind id
  | tentacle => unfold Op.apply; refine update _ _ fun me => ?_; repeat' split
                all_goals rfl
  | count _ counter => unfold Op.apply; exact update _ _ fun me => by cases counter <;> rfl
  | face => rfl
  | life q value =>
    have fallen := update q (fun me => { me with life := 0 }) fun _ => rfl
    simp only [Op.apply]; (repeat' split) <;> first | rfl | exact fallen | exact update q (fun me => _) fun _ => rfl
  | swapLanes => simp only [Op.apply]; split <;> rfl
  | _ => simp only [Op.apply] <;> (repeat' split) <;> first | rfl | exact update _ _ fun _ => rfl

/-- 位於相同軌道的對手為每一枚紅色命運TOKEN失去1點生命. 之後將所有的紅色命運TOKEN翻轉至藍色. -/
theorem red_tokens_cost_life_and_turn_blue (s : State) (p : Pid) (opened : (s.things p).opened) (other : s.foe p ≠ p)
    (lane : s.SameLane p (s.foe p)) (isOpen : s.winner = none) (hurtable : (s.things (s.foe p)).untouchable = false)
    (limit : (s.player (s.foe p)).life ≤ (s.player (s.foe p)).maxLife) :
    let t := (Scheherazade.turnStart p).after s
    (t.player (s.foe p)).life = (s.player (s.foe p)).life - (s.player p).tokens.countP Token.red ∧
      ∀ token ∈ (t.player p).tokens, token.red = false := by
  let u := ((List.range (s.player p).tokens.length).forM (turnBlue p)).after s
  obtain ⟨red, length, winner, player⟩ := blue_again p (List.range (s.player p).tokens.length) s
  let rule : Rule Unit := do let _ ← loseLife (s.foe p) ((s.player p).tokens.countP Token.red)
  have run : (Scheherazade.turnStart p).after s = rule.after u := by
    unfold Scheherazade.turnStart
    show (if ¬ (s.things p).opened then _ else _ : Rule Unit).after s = _
    simp only [opened, not_true, ite_false, lane, ite_true]
    exact after_bind _ _ s
  have lost := (loseLife_player u (s.foe p) (s.foe p) ((s.player p).tokens.countP Token.red) (winner.trans isOpen)
    (by unfold State.things at *; rw [player _ other]; exact hurtable) (by rw [player _ other]; exact limit)).1
  dsimp only
  rw [run]
  constructor
  · rw [player _ other, ite_eq_left rfl] at lost
    rw [show rule.after u = _ from after_bind _ _ u]
    exact lost
  · rw [no_tokens (show rule.Uses NoTokens by follow_ops)]
    intro token mem
    obtain ⟨i, inside, at_⟩ := List.getElem_of_mem mem
    cases isRed : token.red with
    | false => rfl
    | true =>
      refine absurd ?_ (red i token (by rw [List.getElem?_eq_getElem inside, at_]) isRed).1
      rw [length] at inside
      exact List.mem_range.mpr inside

/-- 改寫欲望: 當對手購買一張牌時，該牌庫上每有一枚命運TOKEN，對手失去1點生命. -/
theorem buying_from_a_marked_supply_costs_life (s : State) (p foe : Pid) (shop : Shop) (has : s.Has p .rewrittenDesire)
    (isOpen : s.winner = none) (hurtable : (s.things foe).untouchable = false)
    (limit : (s.player foe).life ≤ (s.player foe).maxLife) :
    (((enemyBought p foe shop).after s).player foe).life = (s.player foe).life - s.tokensOn p shop := by
  have run : ∃ rest : Rule Unit, rest.Uses Harmless ∧
      (enemyBought p foe shop).after s = rest.after ((loseLife foe (s.tokensOn p shop)).after s) := by
    refine ⟨do if let some which := tokenOn (← table) p shop true then paint p which false, by follow_ops, ?_⟩
    unfold enemyBought Rule.after
    simp only [↓Rule.run_table_bind, has, ite_true, Rule.run_bind]
    rfl
  obtain ⟨rest, harmless, run⟩ := run
  rw [run, ((harmless.body _).2 foe).1]
  simpa using (loseLife_player s foe foe _ isOpen hurtable limit).1

/-- 系統刪除, 無法自拔: 選擇一個帶有命運TOKEN的供應牌庫. -/
theorem only_a_marked_supply_can_be_erased (s : State) (p : Pid) (card : Card) (value : Int)
    (offered : value ∈ offeredIn s p (.eraseSupply card)) : ∃ shop, shopAt s p value = some shop ∧ 0 < s.tokensOn p shop := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalErase] at h
  cases a : shopAt s p value with
  | none => simp [a] at h
  | some shop => exact ⟨shop, rfl, by simpa [a] using h⟩

end TwistedFables.Rules.Scheherazade
