import TwistedFables.Game

/-!
# Nothing that is allowed is forgotten

A decision offers the allowed values between two limits. Every allowed value lies between them.
-/

namespace TwistedFables
open State

theorem inside_of_some {α : Type} {list : List α} {i : Nat} {a : α} (h : list[i]? = some a) : i < list.length :=
  (List.getElem?_eq_some_iff.mp h).1

theorem handCard_inside {s : State} {p : Pid} {value : Int} {card : Card} (h : s.handCard p value = some card) :
    1 ≤ value ∧ value ≤ (s.hand p).length := by
  unfold handCard at h
  split at h
  · have := inside_of_some h; omega
  · cases h

theorem handCard_any {s : State} {p : Pid} {value : Int} {test : Card → Bool} (h : (s.handCard p value).any test = true) :
    1 ≤ value ∧ value ≤ (s.hand p).length := by
  cases c : s.handCard p value with
  | none => simp [c] at h
  | some card => exact handCard_inside c

theorem chosen_inside {s : State} {p : Pid} {value : Int} {card : Card} (h : s.chosen p value = some card) :
    -((s.pile (.discard p)).length : Int) ≤ value ∧ value ≤ (s.hand p).length := by
  unfold chosen spot at h
  split at h
  · cases h
  · split at h <;> have := inside_of_some h <;> dsimp only at this <;> simp only [State.hand] <;> omega

theorem canRemove_inside {s : State} {p : Pid} {value : Int} (h : s.CanRemove p value) :
    -((s.pile (.discard p)).length : Int) ≤ value ∧ value ≤ (s.hand p).length := by
  unfold State.CanRemove at h
  split at h
  · exact absurd h id
  · next c => exact chosen_inside c

theorem of_any {α : Type} {option : Option α} {test : α → Bool} (h : option.any test = true) : ∃ a, option = some a := by
  cases option with
  | none => simp at h
  | some a => exact ⟨a, rfl⟩

theorem place_inside {α : Type} {list : List α} {value : Int} {test : α → Bool} (some_ : 0 < value)
    (h : (list[value.toNat - 1]?).any test = true) : 0 ≤ value ∧ value ≤ list.length := by
  obtain ⟨_, e⟩ := of_any h
  have := inside_of_some e; omega

theorem shopOf_inside {p : Pid} {value : Int} {shop : Shop} (h : shopOf p value = some shop) : -3 ≤ value ∧ value ≤ 10 := by
  unfold shopOf at h
  split at h
  · omega
  · split at h <;> first | omega | cases h

theorem shopAt_inside {s : State} {p : Pid} {value : Int} {shop : Shop} (h : Scheherazade.shopAt s p value = some shop) :
    -6 ≤ value ∧ value ≤ 10 := by
  unfold Scheherazade.shopAt at h
  split at h
  · omega
  · dsimp only at h; split at h <;> first | omega | cases h

theorem tentacleAt_inside {s : State} {p : Pid} {value : Int} {cell : Nat} (h : Mermaid.tentacleAt s p value = some cell) :
    0 ≤ value ∧ value ≤ (s.player p).tentacles.length := by
  unfold Mermaid.tentacleAt at h
  split at h
  · have := inside_of_some h; omega
  · cases h

theorem span_holds (s : State) (p : Pid) (task : Task) (value : Int) (h : legal s p task value = true) :
    (span s p task).1 ≤ value ∧ value ≤ (span s p task).2 := by
  cases task
  all_goals simp only [legal, Bool.false_eq_true] at h
  all_goals simp only [decide_eq_true_eq, Menu.legal, Menu.legalFocus, Menu.legalPlay,
    Menu.legalDirection, Menu.legalSkill, Menu.legalPay, Menu.legalUltimate, Menu.legalTake, Menu.legalBuy, Menu.legalPoison,
    Menu.legalMorph, Menu.legalDiscard, Menu.legalKnockBack, Menu.legalBeside, Menu.legalMoveEnemy, Menu.legalKeep,
    Menu.legalSwitch, Menu.legalApply, Menu.legalCombo, Relics.legalPick, Relics.legalUse, Relics.legalFlame, Relics.legalRecall,
    Relics.legalOwnDiscard, Relics.legalRemove, Relics.legalSeek, Relics.legalSell, RedHood.legalSkillCard,
    RedHood.legalSense, RedHood.legalDevour, SnowWhite.legalHandOut, SnowWhite.legalBury, SnowWhite.legalBrew,
    SleepingBeauty.legalHurtSelf, SleepingBeauty.legalSpendAwaken, SleepingBeauty.legalBloodGift,
    SleepingBeauty.legalWakeUp, Alice.legalIdentity, Alice.legalShow, Alice.legalCopy, Alice.legalBasicCard,
    Alice.legalGain, Alice.legalGlide, Mulan.legalSpendKi, Mulan.legalKiDraw, Mulan.legalSwitchSide, Mulan.legalRedraw,
    Mulan.legalKiGuard, Mulan.legalDiscardAtEdge, Kaguya.legalPurge, Kaguya.legalRetaliate, Kaguya.legalPullBeside,
    Kaguya.legalStack, Mermaid.legalPlace, Mermaid.legalRide, Mermaid.legalPick, Mermaid.legalMove, Mermaid.legalFuel,
    MatchGirl.legalBoost, MatchGirl.legalTrade, MatchGirl.legalRecycle, MatchGirl.legalDrift, MatchGirl.legalCurse,
    Dorothy.legalPack, Dorothy.legalSwap, Dorothy.legalExecute, Dorothy.legalSpend, Scheherazade.legalPlaceToken,
    Scheherazade.legalFlip, Scheherazade.legalMoveToken, Scheherazade.legalErase] at h
  all_goals dsimp only [span]
  all_goals try omega
  -- a card of the hand
  all_goals try
    rcases h with h | h
    · omega
    · have := handCard_any h; omega
  all_goals try (have := handCard_any h; omega)
  all_goals try
    rcases h with h | h
    · omega
    · first | exact canRemove_inside h | exact canRemove_inside h.2 | exact canRemove_inside h.1
  case menu =>
    have : value < 0 ∨ 13 ≤ value ∨ (0 ≤ value ∧ value ≤ 12) := by omega
    rcases this with low | high | inside
    · simp [Action.of, low] at h
    · have : Action.of value = none := by
        unfold Action.of
        rw [ite_eq_right (by omega)]
        exact List.getElem?_eq_none (by simp only [Action.all, List.length_cons, List.length_nil]; omega)
      simp [this] at h
    · exact inside
  case playBasic =>
    rcases h with h | ⟨_, bleed⟩ | h
    · omega
    · have := bleed.2.1; omega
    · have := handCard_any h; omega
  case payBasic index =>
    split at h
    · rw [decide_eq_true_eq] at h; omega
    · rw [decide_eq_true_eq] at h
      rcases h with h | ⟨_, bleed, _⟩ | ⟨_, h⟩
      · omega
      · have := bleed.2.1; omega
      · obtain ⟨_, e⟩ := of_any h
        obtain ⟨_, e, _⟩ := Option.bind_eq_some_iff.mp e
        have := handCard_inside e; omega
  case chooseSkill =>
    rcases h with h | ⟨some_, can⟩
    · omega
    · exact place_inside some_ can.1
  case buy =>
    rcases h with h | h
    · omega
    · exact shopOf_inside (of_any h).choose_spec
  case useMorph =>
    rcases h with h | ⟨_, h | h⟩
    · omega
    · cases c : RedHood.copyAt s p (value.toNat - 1) with
      | none => simp [RedHood.canUseCache, c] at h
      | some copy =>
        unfold RedHood.copyAt at c
        dsimp only at c
        split at c
        · next e => have := inside_of_some e; omega
        · cases c
    · simp only [Kaguya.canUseInstinct, decide_eq_true_eq] at h
      have := inside_of_some h.1; omega
  case pickRelic =>
    obtain ⟨_, e⟩ := of_any h
    unfold Relics.cellAt at e
    split at e
    · assumption
    · cases e
  case useRelic =>
    rcases h with h | ⟨_, give⟩
    · omega
    · unfold Relics.CanGive at give
      split at give
      · exact absurd give id
      · next e => have := inside_of_some e; omega
  case seek =>
    rcases h with h | h
    · omega
    · obtain ⟨_, e⟩ := of_any h
      unfold cardOf at e
      split at e
      · cases e
      · have := inside_of_some e; omega
  case sell =>
    rcases h with h | ⟨_, can⟩
    · omega
    · have := canRemove_inside can; omega
  case devour =>
    obtain ⟨_, e⟩ := of_any h
    unfold RedHood.slotOf at e
    repeat' split at e
    all_goals first | omega | cases e
  case chooseIdentity =>
    have := h.1
    unfold Alice.identityOf at this
    repeat' split at this
    all_goals first | omega | exact absurd rfl this
  case gainBasic =>
    obtain ⟨_, e⟩ := of_any h
    unfold Alice.kindAt at e
    split at e
    · assumption
    · cases e
  case showCard =>
    rcases h with h | ⟨_, h⟩
    · omega
    · have := handCard_any h; omega
  case copyShown =>
    rcases h with h | ⟨_, h⟩
    · omega
    · obtain ⟨_, e⟩ := of_any h
      obtain ⟨_, e, _⟩ := Option.bind_eq_some_iff.mp e
      have := inside_of_some e; omega
  case removeBasic | sendCard =>
    rcases h with h | h
    · omega
    · exact chosen_inside (of_any h).choose_spec
  case relicRecall | bloodGift | flipToken =>
    rcases h with h | ⟨some_, h⟩
    · omega
    · exact place_inside some_ h
  case rideTentacle =>
    rcases h with h | h
    · omega
    · obtain ⟨_, e⟩ := of_any h
      obtain ⟨_, e, _⟩ := Option.bind_eq_some_iff.mp e
      exact tentacleAt_inside e
  case pickTentacle =>
    rcases h with h | h
    · omega
    · obtain ⟨_, e⟩ := Option.isSome_iff_exists.mp h
      exact tentacleAt_inside e
  case placeToken | eraseSupply => exact shopAt_inside (of_any h).choose_spec

theorem allowed_is_candidate (s : State) (p : Pid) (task : Task) (value : Int) (h : legal s p task value = true) :
    value ∈ offeredIn s p task := by
  obtain ⟨low, high⟩ := span_holds s p task value h
  unfold offeredIn candidates
  generalize span s p task = limits at low high
  refine List.mem_filter.mpr ⟨List.mem_map.mpr ⟨(value - limits.1).toNat, List.mem_range.mpr (by omega), by omega⟩, h⟩

end TwistedFables
