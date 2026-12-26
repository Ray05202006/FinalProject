import TwistedFables.Proofs.Discarding

/-!
# 遺跡模式

That there is never more than one relic beside a cell is in `Rules/Table.lean`.
-/

namespace TwistedFables.Rules.Relics
open State TwistedFables.Relics

/-- 一回合一次: once a relic has been used, the menu offers none until the next turn begins. -/
theorem one_relic_each_turn (s : State) (p : Pid) (used : s.relicUsed) : ¬ CanUse s p := fun can => can.2.1 used

/-- 從手牌捨棄一張技能牌觸發你所在位置的遺跡牌: every relic that is offered lies beside the player's own cell, except for
a mermaid with 神秘共鳴, and there is a skill card in the hand to give for it. -/
theorem a_relic_needs_the_place_and_a_skill_card (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .pickRelic)
    (noResonance : ¬ s.Has p .mysticResonance) :
    ∃ cell, cellAt value = some cell ∧ cell.val = (s.player p).cell ∧ s.pile (.beside cell) ≠ [] ∧
      ∃ card ∈ s.hand p, card.isSkill := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalPick] at h
  cases c : cellAt value with
  | none => simp [c] at h
  | some cell =>
    simp only [c, Option.any_some, decide_eq_true_eq] at h
    obtain ⟨near, i, _, give⟩ := h
    refine ⟨cell, rfl, near.2.resolve_right fun r => noResonance r.1, near.1, ?_⟩
    unfold CanGive at give
    cases g : (s.hand p)[i]? with
    | none => simp [g] at give
    | some card => rw [g] at give; exact ⟨card, List.mem_of_getElem? g, give.1⟩

/-- X is the level of the skill card that was given. His Command: 獲得X點能量. 枯渴聖杯: 恢復X點生命. Both stop at the
limit. -/
theorem command_and_grail (s : State) (p : Pid) (x : Nat) (alive : s.Alive p) (isOpen : s.winner = none) :
    (((trigger p .command x).after s).player p).energy = min 25 ((s.player p).energy + x) ∧
      (((trigger p .thirst x).after s).player p).life = min (s.player p).maxLife ((s.player p).life + x) := by
  constructor
  · simp [trigger, gain, setCount, Rule.after, Op.apply, State.update, Player.count, Counter.limit]
  · show ((Op.apply s (.life p ((s.player p).life + x))).player p).life = _
    rw [life_player s p p _ isOpen alive]; simp

/-- 尋寶鑰匙: 抽X張牌，再從手牌棄掉X-1張. -/
theorem the_key_leaves_one_more_card (s : State) (p : Pid) (x : Nat) :
    let t := (trigger p .treasures x).after s
    let there := (s.pile (.deck p)).length + (s.pile (.discard p)).length
    (t.hand p).length = (s.hand p).length + min x there ∧
      t.coming = if 1 < x then s.coming ++ [⟨p, .discard (x - 1)⟩] else s.coming := by
  have run : (trigger p .treasures x).after s =
      (if 1 < x then later p (.discard (x - 1)) else pure () : Rule Unit).after ((draw p x).after s) := by
    show (draw p x >>= fun _ => _).after s = _
    rw [after_bind]
  have drawn := draw_run p x s
  dsimp only at drawn ⊢
  rw [run]
  split
  · refine ⟨drawn.1, ?_⟩
    rw [later_run]; simp only [drawn.2.2.2.2.1]
  · exact ⟨drawn.1, drawn.2.2.2.2.1⟩

/-- 夢境導航儀: only basic cards and skill cards of the level or below, and only what is really in the deck. -/
theorem the_navigator_finds_only_what_is_there (s : State) (p : Pid) (level : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.seek level)) (some_ : value ≠ 0) :
    ∃ card, cardOf value = some card ∧ (card.isBasic ∨ card.isSkill) ∧ card.level ≤ level ∧ card ∈ s.pile (.deck p) := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalSeek, some_, false_or, decide_eq_true_eq] at h
  cases c : cardOf value <;> simp_all

/-- 傑克的魔豆: 然後抽相同數量的牌. When the player stops, there are as many new cards as were removed. -/
theorem the_beans_replace_what_was_sold (s : State) (p : Pid) (count removed : Nat) :
    (sell p count removed 0).after s = (draw p removed).after s := by
  unfold sell Rule.after; simp

/-- 任何效果都不能移除火柴牌, and that holds for the relics that remove cards. -/
theorem no_relic_removes_a_match (s : State) (p : Pid) (count removed level : Nat) (value : Int) (some_ : value ≠ 0)
    (offered : value ∈ offeredIn s p (.trim count) ∨ value ∈ offeredIn s p (.sell count removed) ∨
      value ∈ offeredIn s p (.relicRemove level)) :
    ∃ card, s.chosen p value = some card ∧ card ≠ .fire := by
  have can : s.CanRemove p value := by
    rcases offered with h | h | h <;> have h := (List.mem_filter.mp h).2
    · simpa [legal, legalRemove, some_] using h
    · simp only [legal, legalSell, some_, false_or, decide_eq_true_eq] at h; exact h.2
    · simp only [legal, legalFlame, some_, false_or, decide_eq_true_eq] at h; exact h.1
  unfold State.CanRemove at can
  split at can
  · exact absurd can id
  · next card e => exact ⟨card, e, can⟩

/-- 火焰祭壇, one of our own relics: 射程X，傷害X. -/
theorem the_altar_reaches_as_far_as_it_burns (s : State) (p : Pid) (x : Nat) :
    (trigger p .altar x).after s =
      if s.InRange p x then { s with coming := s.coming ++ [⟨s.foe p, .damage p x⟩] } else s := by
  show (strike p x x).after s = _
  exact strike_run ..

/-- Without 遺跡模式 nothing is dealt. -/
theorem no_relics_without_the_mode (s : State) (off : s.relics = false) : refill.after s = s := by
  unfold refill Rule.after; simp [off]

/-- 結束階段時將所有空白的遺跡格補齊: afterwards a cell of the board is empty only when there is no relic left in the
deck or its discard pile. -/
theorem every_cell_gets_a_relic (s : State) (on : s.relics) (cell : Fin 11) (board : cell.val < s.cells) :
    let t := refill.after s
    t.pile (.beside cell) ≠ [] ∨ (t.pile .relicDeck = [] ∧ t.pile .relicDiscard = []) := by
  let one (cell : Fin 11) : Rule Unit := do
    let s ← table
    if cell.val < s.cells ∧ s.pile (.beside cell) = [] then
      if s.pile .relicDeck = [] then
        moveAll .relicDiscard .relicDeck
        shuffle .relicDeck
      takeTop .relicDeck (.beside cell)
  let Out (t : State) : Prop := t.pile .relicDeck = [] ∧ t.pile .relicDiscard = []
  -- what one cell does
  have step : ∀ (c : Fin 11) (t : State), let u := (one c).after t
      u.cells = t.cells ∧ (c.val < t.cells → u.pile (.beside c) ≠ [] ∨ Out u) ∧
        (∀ d, t.pile (.beside d) ≠ [] → u.pile (.beside d) ≠ []) ∧ (Out t → Out u) := by
    intro c t
    have cells : ((one c).after t).cells = t.cells := by
      obtain ⟨_, _, h⟩ := (show (one c).Uses OnlyCards by follow_ops).cardsMoved t
      rw [h]
    by_cases empty : c.val < t.cells ∧ t.pile (.beside c) = []
    case neg =>
      have still : (one c).after t = t := by
        unfold one Rule.after; simp only [↓Rule.run_table_bind, empty, ite_false, Rule.run_pure]
      rw [still]
      exact ⟨rfl, fun inside => .inl fun h => empty ⟨inside, h⟩, fun _ h => h, fun h => h⟩
    -- the deck is made ready, and then its top card is laid down
    let ready : Rule Unit := do
      if t.pile .relicDeck = [] then
        moveAll .relicDiscard .relicDeck
        shuffle .relicDeck
    let v := ready.after t
    have run : (one c).after t = (takeTop .relicDeck (.beside c)).after v := by
      unfold one
      show (if _ then _ else _ : Rule Unit).after t = _
      simp only [empty, and_self, ite_true]
      have := after_bind ready (fun _ => takeTop .relicDeck (.beside c)) t
      by_cases none : t.pile .relicDeck = []
      · rw [ite_eq_left none, ← this]; unfold ready; rw [ite_eq_left none]; simp only [after_bind]
      · rw [ite_eq_right none, ← this]; unfold ready; rw [ite_eq_right none]; rfl
    have made : (∀ d, v.pile (.beside d) = t.pile (.beside d)) ∧ (v.pile .relicDeck = [] → v.pile .relicDiscard = []) ∧
        (Out t → Out v) := by
      by_cases none : t.pile .relicDeck = []
      · obtain ⟨h1, h2, h3⟩ := moveAll_run t .relicDiscard .relicDeck (by simp) fun _ _ => rfl
        generalize e : (moveAll .relicDiscard .relicDeck).after t = w at h1 h2 h3
        have shuffled : v = (shuffle .relicDeck).after w := by
          show (if _ then _ else _ : Rule Unit).after t = _
          rw [ite_eq_left none, after_bind, e]
        have rest : ∀ zone, zone ≠ .relicDeck → v.pile zone = w.pile zone := by
          intro zone h; rw [shuffled]; show (if zone = _ then _ else _) = _; simp [h]
        refine ⟨fun d => by rw [rest _ (by simp), h3.2.2.2.2.2 _ (by simp)], fun _ => by rw [rest _ (by simp), h1], ?_⟩
        intro out
        refine ⟨?_, by rw [rest _ (by simp), h1]⟩
        have : w.pile .relicDeck = [] := by rw [h2, out.1, out.2]; rfl
        rw [shuffled]
        simp [shuffle, Rule.after, Op.apply, setPile, this, mix]
      · have still : v = t := by
          show (if _ then _ else _ : Rule Unit).after t = _
          rw [ite_eq_right none]; rfl
        rw [still]; exact ⟨fun _ => rfl, fun h => absurd h none, fun h => h⟩
    obtain ⟨beside, dry, out⟩ := made
    refine ⟨cells, ?_⟩
    rw [run]
    cases top : (v.pile .relicDeck).getLast? with
    | none =>
      have none : v.pile .relicDeck = [] := by simpa using top
      have still : (takeTop .relicDeck (.beside c)).after v = v := by
        show Op.apply v (.moveCard .relicDeck _ _) = v
        simp [Op.apply, none]
      rw [still]
      exact ⟨fun _ => .inr ⟨none, dry none⟩, fun d h => by rw [beside]; exact h, out⟩
    | some card =>
      obtain ⟨_, h2, _, h4⟩ := takeTop_run v .relicDeck (.beside c) (by simp) card top
        (by simp [State.mayMove, beside, empty.2])
      refine ⟨fun _ => .inl (by rw [h2]; simp), fun d h => ?_, fun h => ?_⟩
      · by_cases e : d = c
        · subst e; exact absurd empty.2 h
        · rw [h4 _ (by simp) (by simpa using e), beside]; exact h
      · have := (out h).1; simp [this] at top
  have all : ∀ (list : List (Fin 11)) (t : State), let u := (list.forM one).after t
      u.cells = t.cells ∧ (∀ c ∈ list, c.val < t.cells → u.pile (.beside c) ≠ [] ∨ Out u) ∧
        (∀ d, t.pile (.beside d) ≠ [] → u.pile (.beside d) ≠ []) ∧ (Out t → Out u) := by
    intro list
    induction list with
    | nil => intro t; exact ⟨rfl, by simp, fun _ h => h, fun h => h⟩
    | cons c rest ih =>
      intro t
      dsimp only
      rw [forM_cons]
      obtain ⟨cells, filled, stay, out⟩ := step c t
      obtain ⟨cells', filled', stay', out'⟩ := ih ((one c).after t)
      refine ⟨cells'.trans cells, fun d mem inside => ?_, fun d h => stay' d (stay d h), fun h => out' (out h)⟩
      rcases List.mem_cons.mp mem with rfl | mem
      · exact (filled inside).elim (fun h => .inl (stay' _ h)) fun h => .inr (out' h)
      · exact filled' d mem (by rw [cells]; exact inside)
  have run : refill.after s = ((List.finRange 11).forM one).after s := by
    unfold refill Rule.after
    simp only [↓Rule.run_table_bind, on, ite_true]
    rfl
  dsimp only
  rw [run]
  exact (all _ s).2.1 cell (List.mem_finRange cell) board

end TwistedFables.Rules.Relics
