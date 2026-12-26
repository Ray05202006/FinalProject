import TwistedFables.Proofs.Drawing

/-!
# Buying, unlocking and drawing
-/

namespace TwistedFables.Rules
open State

/-- Nobody is offered a card without having the energy for it. -/
theorem what_is_offered_can_be_paid (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .buy)
    (some_ : value ≠ 0) : ∃ shop price, shopOf p value = some shop ∧ s.price p shop = some price ∧
      price ≤ (s.player p).energy := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, Menu.legalBuy, some_, false_or, decide_eq_true_eq] at h
  cases h1 : shopOf p value with
  | none => simp [h1] at h
  | some shop =>
    cases h2 : s.price p shop with
    | none => simp [h1, Menu.canBuy, h2] at h
    | some price => exact ⟨shop, price, rfl, h2, by simpa [h1, Menu.canBuy, h2] using h⟩

/-- The printed price, as long as no opponent has a net in force. -/
theorem without_nets_a_card_costs_what_is_printed (s : State) (p : Pid) (shop : Shop) (card : Card)
    (top : (s.pile shop.zone).getLast? = some card) (noNets : ∀ q, s.Opposes q p → (s.things q).effects = []) :
    s.price p shop = some card.cost := by
  unfold State.price
  rw [top]
  have : ∀ players : List Pid, (∀ q ∈ players, s.surcharge q shop = 0) → (players.map fun q => s.surcharge q shop).sum = 0 := by
    intro players none
    induction players with
    | nil => rfl
    | cons q rest ih =>
      rw [List.map_cons, List.sum_cons, none q List.mem_cons_self, ih fun r m => none r (List.mem_cons_of_mem _ m)]
  have := this (pids.filter fun q => s.Opposes q p) fun q mem => by
    simp [State.surcharge, noNets q (by simpa using (List.mem_filter.mp mem).2)]
  simp [this]

/-- 花費對應數量能量將該牌放入棄牌堆: a basic card costs its price in energy, moves from the supply to the
discard pile, and nothing else moves. -/
theorem buying_a_basic_card (s : State) (p : Pid) (kind : Fin 10) (price : Nat)
    (offered : s.price p (.basic kind) = some price) (top : (s.pile (.supply kind)).getLast? = some (basicCard kind))
    (limit : (s.player p).energy ≤ 25) :
    let t := (Menu.purchase p (.basic kind)).after s
    (t.player p).energy = (s.player p).energy - price ∧ t.pile (.discard p) = s.pile (.discard p) ++ [basicCard kind] ∧
      t.pile (.supply kind) = (s.pile (.supply kind)).dropLast ∧
      ∀ zone, zone ≠ .supply kind → zone ≠ .discard p → t.pile zone = s.pile zone := by
  have plain : (basicCard kind).isPoison = false ∧ basicCard kind ≠ .fire := by
    have : ∀ k, (basicCard k).isPoison = false ∧ basicCard k ≠ .fire := by decide
    exact this kind
  -- the state after paying
  let u := Rule.after (do spend p .energy price; didSomethingElse) s
  have paid : (u.player p).energy = (s.player p).energy - price := by
    simp [u, spend, setCount, didSomethingElse, Rule.after, Op.apply, State.update, Player.count, Counter.limit]
    omega
  have run : (Menu.purchase p (.basic kind)).after s = (discardTop p (.supply kind)).after u := by
    unfold Menu.purchase Rule.after
    simp only [↓Rule.run_table_bind, offered, Option.getD_some]
    rfl
  dsimp only
  rw [run, discardTop_plain u p _ (basicCard kind) top plain.1 (.inl plain.2)]
  obtain ⟨h1, h2, h3, h4⟩ := takeTop_run u (.supply kind) (.discard p) (by simp) (basicCard kind) top rfl
  exact ⟨by rw [h1]; exact paid, h2, h3, h4⟩

/-! ## 解鎖蛻變牌 -/

theorem unlock_shortens (s : State) (p : Pid) (slot : Slot) (card : Card) (morph : card.isMorph)
    (top : (s.pile (.skills p slot)).getLast? = some card) :
    ((unlock p slot).after s).pile (.skills p slot) = (s.pile (.skills p slot)).dropLast := by
  have one : ∀ (target : Zone) (rest : Unit → Rule Unit), .skills p slot ≠ target →
      s.mayMove (.skills p slot) card target → (rest ()).Uses NoCards →
      ((takeTop (.skills p slot) target >>= rest).after s).pile (.skills p slot) = (s.pile (.skills p slot)).dropLast := by
    intro target rest other mayMove uses
    unfold Rule.after
    rw [Rule.run_bind]
    have := uses.noCards ((takeTop (.skills p slot) target).after s)
    unfold Rule.after at this
    rw [this]
    exact (takeTop_run s _ target other card top mayMove).2.2.1
  have notFire : s.mayMove (.skills p slot) card .removed := by cases card <;> simp_all [State.mayMove, Card.isMorph]
  unfold unlock
  rw [show ∀ f : State → Rule Unit, (Rule.table >>= f).after s = (f s).after s from fun _ => rfl]
  simp only [top]
  split
  · exact one .removed _ (by simp) notFire (by follow_ops)
  · exact one .removed _ (by simp) notFire (by follow_ops)
  · exact one .removed _ (by simp) notFire (by follow_ops)
  · exact one (.morphs p) _ (by simp) rfl (by follow_ops)
  · next h => cases card <;> simp_all [Card.isMorph]

theorem unlock_rests (s : State) (p : Pid) (slot : Slot)
    (top : ((s.pile (.skills p slot)).getLast?).any Card.isMorph = false) : (unlock p slot).after s = s := by
  unfold unlock Rule.after
  simp only [↓Rule.run_table_bind]
  split <;> simp_all [Card.isMorph]

/-- 出現蛻變牌會自動解鎖: whoever takes a skill card from a supply, the next card on top is never a
metamorphosis card. -/
theorem no_metamorphosis_card_stays_on_top (s : State) (p : Pid) (slot : Slot) (target : Zone) :
    ((((takeSkill p slot target).after s).pile (.skills p slot)).getLast?).any Card.isMorph = false := by
  have all : ∀ (list : List Card) (s : State), (s.pile (.skills p slot)).length ≤ list.length →
      ((((list.forM fun _ => unlock p slot).after s).pile (.skills p slot)).getLast?).any Card.isMorph = false := by
    intro list
    induction list with
    | nil =>
      intro s short
      have : s.pile (.skills p slot) = [] := List.length_eq_zero_iff.mp (Nat.le_zero.mp short)
      show ((s.pile _).getLast?).any _ = false
      rw [this]; rfl
    | cons card rest ih =>
      intro s short
      have run : (((card :: rest).forM fun _ => unlock p slot).after s) =
          (rest.forM fun _ => unlock p slot).after ((unlock p slot).after s) := by
        unfold Rule.after; exact congrArg Prod.snd (Rule.run_bind ..)
      rw [run]
      by_cases morph : ((s.pile (.skills p slot)).getLast?).any Card.isMorph = true
      · cases top : (s.pile (.skills p slot)).getLast? with
        | none => simp [top] at morph
        | some first =>
          refine ih _ ?_
          rw [unlock_shortens s p slot first (by simpa [top] using morph) top, List.length_dropLast]
          simp only [List.length_cons] at short; omega
      · have still := unlock_rests s p slot (by simpa using morph)
        rw [still]
        -- nothing more happens
        have : ∀ l : List Card, (l.forM fun _ => unlock p slot).after s = s := by
          intro l
          induction l with
          | nil => rfl
          | cons _ more ih' =>
            have : (((‹Card› :: more).forM fun _ => unlock p slot).after s) =
                (more.forM fun _ => unlock p slot).after ((unlock p slot).after s) := by
              unfold Rule.after; exact congrArg Prod.snd (Rule.run_bind ..)
            rw [this, still]; exact ih'
        rw [this]; simpa using morph
  exact all _ _ (Nat.le_refl _)

/-! ## 抽牌 -/

/-- 每當你需要抽取卡牌但牌庫為空時，將棄牌區洗入牌庫中: drawing brings as many cards as asked for, or all that
are left in the deck and the discard pile together, and touches nothing of anybody else. -/
theorem drawing_brings_as_many_cards_as_there_are (s : State) (p : Pid) (count : Nat) :
    let t := (draw p count).after s
    let there := (s.pile (.deck p)).length + (s.pile (.discard p)).length
    (t.hand p).length = (s.hand p).length + min count there ∧ t.player = s.player ∧
      ∀ zone, zone ∉ [Zone.deck p, .discard p, .hand p] → t.pile zone = s.pile zone :=
  have h := draw_run p count s
  ⟨h.1, h.2.2.1, h.2.2.2.2.2.2.2⟩

end TwistedFables.Rules
