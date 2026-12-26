import TwistedFables.Proofs.Agenda

/-!
# Turns, decisions, and what players know

The game never gets stuck, turns pass on in the right order, and what is hidden from a player has no
influence on what this player may do.
-/

namespace TwistedFables.Rules
open State

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-! ## The game goes on until somebody has won -/

/-- From every state the game comes to a decision, or to its end, after finitely many steps. No cards
can set each other off for ever, whatever they are. -/
theorem the_game_always_comes_to_a_decision (h : Reachable setup luck s) : ∃ t, Runs s t ∧ t.Waits :=
  comes_to_a_decision h

/-- A decision offers everything that is allowed, and nothing else. -/
theorem whatever_is_allowed_is_offered (p : Pid) (task : Task) (value : Int) :
    value ∈ offeredIn s p task ↔ legal s p task value :=
  ⟨fun offered => (List.mem_filter.mp offered).2, allowed_is_candidate s p task value⟩

theorem ending_the_turn_is_always_offered (p : Pid) : (10 : Int) ∈ offeredIn s p .menu :=
  (whatever_is_allowed_is_offered p .menu 10).mpr rfl

/-- And whoever has to decide then has something to choose. -/
theorem a_decision_always_has_a_choice (waits : s.Waits) (goesOn : ¬ s.isOver) : s.offered ≠ [] := by
  have waits := waits.resolve_left goesOn
  unfold State.offered
  split at waits
  · exact absurd waits id
  · next step rest agenda =>
    obtain ⟨_, _, waits⟩ := waits
    split at waits
    · next menu =>
      unfold State.offeredFor
      rw [menu]
      exact List.ne_nil_of_mem (ending_the_turn_is_always_offered _)
    · intro none; rw [none] at waits; simp at waits

/-- Whatever a player chooses from what is offered, the game goes on to the next decision. -/
theorem every_choice_leads_on (h : Reachable setup luck s) (waits : s.Waits) (goesOn : ¬ s.isOver) (value : Int)
    (offered : value ∈ s.offered) : ∃ t, Runs (s.answer value) t ∧ t.Waits :=
  comes_to_a_decision (.answer h waits goesOn value offered)

/-! ## Whose turn it is -/

/-- 行動階段: only the player whose turn it is gets the menu, and nothing else is waiting then. -/
theorem only_the_turn_player_gets_the_menu (h : Reachable setup luck s) (p : Pid) (rest : List Step)
    (menu : s.agenda = ⟨p, .menu⟩ :: rest) : p = s.turnPlayer ∧ rest = [] := by
  have := reachable_orderly h
  unfold State.Orderly at this
  rw [menu] at this
  obtain ⟨alone, who⟩ := this.alone rfl
  exact ⟨who (by simp), alone⟩

/-- No card can begin or end a turn: every such step on the agenda belongs to the player whose turn it
is, except for the beginning of the next turn. -/
theorem no_card_touches_the_turn (h : Reachable setup luck s) (step : Step) (planned : step ∈ s.agenda)
    (ofTurn : step.task.ofTurn) : step.task = .startTurn ∨ step.who = s.turnPlayer := by
  have := reachable_orderly h
  rcases this with ⟨q, before, h, few⟩ | ⟨before, last, h, _, few, end_⟩ <;>
    rw [h] at planned <;> rcases List.mem_append.mp planned with m | m
  · exact absurd ofTurn (few _ m)
  · rw [List.mem_singleton.mp m]; exact .inl rfl
  · exact .inr ((few _ m).2 ofTurn)
  · exact .inr (end_ _ m).1

/-- After a turn comes the next seat. Only 無休止的派對 gives Alice another turn of her own first. -/
theorem the_turn_passes_to_the_next_seat (s : State) (p : Pid) (party : ¬ (s.things p).party) :
    ((nextTurn p).after s).seat = (s.seat + 1) % s.seats ∧
      ((nextTurn p).after s).coming = s.coming ++ [⟨s.playerFor ((s.seat + 1) % s.seats), .startTurn⟩] := by
  obtain ⟨planned, _, _, seat⟩ := nextTurn_run s p
  simp only [State.next, party, Bool.false_eq_true, and_false, ite_false] at planned seat
  exact ⟨seat, planned⟩

/-- 無休止的派對: 立即開始一個你的新回合. -/
theorem the_party_gives_another_turn (s : State) (p : Pid) (alive : s.Alive p) (party : (s.things p).party) :
    ((nextTurn p).after s).seat = s.seat ∧ ((nextTurn p).after s).coming = s.coming ++ [⟨p, .startTurn⟩] := by
  obtain ⟨planned, _, _, seat⟩ := nextTurn_run s p
  simp only [State.next, alive, party, and_self, ite_true] at planned seat
  exact ⟨seat, planned⟩

/-- 只剩一個玩家的隊伍其僅剩的玩家代替被戰敗的玩家進行回合. As long as nobody has won, the player who comes
next is still in the game and is on the team of the seat; who sits there plays, if still in the game. -/
theorem the_defeated_are_skipped (h : Reachable setup luck s) (isOpen : s.winner = none) (seat : Nat) :
    s.Alive (s.playerFor seat) ∧ (s.player (s.playerFor seat)).team = (s.player (s.seated seat)).team ∧
      (s.Alive (s.seated seat) → s.playerFor seat = s.seated seat) := by
  have := playerFor_plays (reachable_good h) isOpen seat
  refine ⟨this.1, this.2, fun alive => ?_⟩
  unfold playerFor; simp [alive]

/-- Who sits next to each other plays against each other, so that the teams take turns. -/
theorem teams_take_turns (h : Reachable setup luck s) (seat : Nat) :
    (s.player (s.seated (seat + 1))).team ≠ (s.player (s.seated seat)).team := by
  have lasts := lasts_law.follows h.fromStart
  have start : Lasts (setup.table luck) s := (lasts_law.carry _ _ _).trans lasts
  have seats : s.seats = setup.seats := by unfold State.seats; rw [start.teams]; rfl
  have team : ∀ p, (s.player p).team = if p.val % 2 = 0 then 0 else 1 := by
    intro p; rw [start.team]
    show (setup.player p).team = _
    simp only [Setup.player]; split <;> rfl
  rw [team, team]
  unfold State.seated
  rw [seats]
  generalize s.first.val = first
  have : setup.seats = 2 ∨ setup.seats = 4 := by unfold Setup.seats; split <;> simp
  have parity : ∀ n, (Fin.ofNat 4 (n % setup.seats)).val % 2 = n % 2 := by
    intro n; show n % setup.seats % 4 % 2 = _; rcases this with e | e <;> rw [e] <;> omega
  rw [parity, parity]
  by_cases e : (first + seat) % 2 = 0
  · have : ¬ (first + (seat + 1)) % 2 = 0 := by omega
    simp [e, this]
  · have : (first + (seat + 1)) % 2 = 0 := by omega
    simp [e, this]

/-! ## What is hidden -/

/-- 手牌 of the others, the order of every deck, which ultimates somebody took and what luck will bring have
no influence on what is offered: it is the same in every state that looks the same to the player. -/
theorem hidden_cards_do_not_influence_the_choices (s t : State) (step : Step)
    (looksTheSame : s.view step.who = t.view step.who) : s.offeredFor step = t.offeredFor step := by
  unfold State.offeredFor; rw [looksTheSame]

/-- What "looks the same" means for the piles: from another player's hand and deck only the number of
cards is known. -/
theorem of_other_hands_only_the_size_is_known (s : State) (p q : Pid) (other : q ≠ p) :
    (s.view p).pile (.hand q) = List.replicate (s.hand q).length .unknown ∧
      (s.view p).pile (.deck q) = List.replicate (s.pile (.deck q)).length .unknown := by
  constructor <;> simp [State.view, viewPile, other, hide, State.hand, List.map_const']

/-- And the player's own deck is known only as a set of cards, not in its order. -/
theorem the_order_of_the_own_deck_is_unknown (s t : State) (p : Pid)
    (same : (s.pile (.deck p)).Perm (t.pile (.deck p))) : (s.view p).pile (.deck p) = (t.view p).pile (.deck p) := by
  simp only [State.view, viewPile, ite_true]
  unfold sorted
  congr 1; funext card; rw [same.count_eq]

end TwistedFables.Rules
