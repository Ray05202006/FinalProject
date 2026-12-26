import TwistedFables.Proofs.Discarding

/-!
# 火柴女孩
-/

namespace TwistedFables.Rules.MatchGirl
open State TwistedFables.MatchGirl

variable {setup : Setup} {luck : Nat → Nat} {s : State}

/-- The matches that lie in a place when the cards are dealt. -/
def dealtMatches (setup : Setup) (p : Pid) : Nat :=
  if p.val < setup.seats ∧ setup.character p = .matchGirl then 12 else 0

/-- 火柴牌庫, 12張: at every moment of every game there are twelve matches for each Match Girl, in her box, on the
way or with an opponent. -/
theorem there_are_always_twelve_matches (h : Reachable setup luck s) :
    s.copies .fire = (pids.map (dealtMatches setup)).sum := by
  rw [(copies_invariant setup luck).always (fun _ => rfl) h .fire]
  have each : ∀ zone, ((setup.table luck).pile zone).count .fire =
      match zone with
      | .box p => dealtMatches setup p
      | _ => 0 := by
    intro zone
    show (setup.pile zone).count .fire = _
    unfold Setup.pile
    cases zone with
    | box p =>
      unfold dealtMatches
      by_cases seat : p.val < setup.seats
      · simp only [seat, ite_true, true_and]
        cases setup.character p <;> decide
      · simp [seat]
    | supply kind =>
      have : basicCard kind ≠ .fire := by revert kind; decide
      simp [Setup.supply, List.count_replicate, this]
    | relicDeck =>
      dsimp only
      split
      · cases setup.customRelics <;> decide
      · rfl
    | deck p => dsimp only; split <;> simp [slots]
    | skills p slot =>
      dsimp only; split
      · cases setup.character p <;> cases slot <;> decide
      · rfl
    | ultimates p => dsimp only; split <;> simp
    | _ => rfl
  unfold State.copies
  rw [List.map_congr_left fun zone _ => each zone]
  generalize dealtMatches setup = f
  simp [Zone.all, pids, Zone.own, List.finRange]

/-- 當對手使用一張火柴牌你獲得一點能量, and one more for each 捉弄 in force. This is for a single Match Girl on
the other side. -/
theorem a_match_in_the_enemys_hand_brings_her_energy (s : State) (p girl : Pid) (index : Nat)
    (is : (s.hand p)[index]? = some .fire) (opposes : s.Opposes girl p) (she : (s.player girl).character = .matchGirl)
    (single : ∀ q, q ≠ girl → s.Opposes q p → (s.player q).character ≠ .matchGirl) :
    (((playFromHand p index).after s).player girl).energy = min 25 ((s.player girl).energy + s.matchEnergy girl) := by
  let t := Op.apply s (.moveCard (.hand p) index (.play p))
  have moved : t.player = s.player ∧ ∀ q card, t.morphs q card = s.morphs q card := by
    unfold State.hand at is
    refine ⟨by simp [t, Op.apply, is, State.mayMove, setPile], fun q card => ?_⟩
    simp [t, Op.apply, is, State.mayMove, setPile, State.morphs]
  let one (q : Pid) : Rule Unit := do
    let s ← table
    if s.Opposes q p ∧ (s.player q).character = .matchGirl then gain q .energy (s.matchEnergy q)
  have opposes' : ∀ q, t.Opposes q p ↔ s.Opposes q p := by
    intro q; unfold State.Opposes State.Alive; rw [moved.1]
  have run : (one girl).after t = (gain girl .energy (t.matchEnergy girl)).after t := by
    unfold one Rule.after
    simp only [↓Rule.run_table_bind, (opposes' girl).mpr opposes, moved.1, she, and_self, ite_true]
  have gained : ∀ q, (((gain girl .energy (t.matchEnergy girl)).after t).player q) =
      if q = girl then { s.player q with energy := min 25 ((s.player girl).energy + t.matchEnergy girl) } else s.player q := by
    intro q
    simp only [gain, setCount, Rule.after, ↓Rule.run_table_bind, Rule.run_op, Op.apply, State.update, Player.count, Counter.limit,
      moved.1]
  have all : (pids.forM one).after t = (one girl).after t := by
    refine forM_single (f := one) girl t fun u which q other => ?_
    have no : ¬ (u.Opposes q p ∧ (u.player q).character = .matchGirl) := by
      rcases which with rfl | e
      · rintro ⟨a, b⟩; rw [moved.1] at b; exact single q other ((opposes' q).mp a) b
      · rw [run] at e
        rintro ⟨a, b⟩
        have life : ∀ r, (u.player r).life = (s.player r).life ∧ (u.player r).team = (s.player r).team ∧
            (u.player r).character = (s.player r).character := by
          intro r; rw [e, gained]; split <;> simp
        refine single q other ?_ ((life q).2.2 ▸ b)
        unfold State.Opposes State.Alive at *
        rwa [(life q).1, (life q).2.1, (life p).2.1] at a
    unfold one Rule.after
    simp only [↓Rule.run_table_bind, no, ite_false, Rule.run_pure]
  have whole : (playFromHand p index).after s = (pids.forM one).after t := by
    unfold playFromHand Rule.after
    simp only [↓Rule.run_table_bind, is, ite_true]
    rfl
  rw [whole, all, run, gained]
  simp [State.matchEnergy, moved.2]

/-- 每花費三點能量傷害+1: the offers end where her energy ends, and she pays exactly three for each point. -/
theorem every_extra_damage_costs_three_energy (s : State) (p : Pid) (value : Int) (offered : value ∈ offeredIn s p .boost)
    (limit : (s.player p).energy ≤ 25) :
    let t := (boost p value).after s
    (t.player p).energy + 3 * value.toNat = (s.player p).energy ∧ t.use.bonus = s.use.bonus + value.toNat := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalBoost, decide_eq_true_eq] at h
  constructor
  · simp [boost, spend, setCount, use, Rule.after, Op.apply, State.update, Player.count, Counter.limit]
    omega
  · simp [boost, spend, setCount, use, Rule.after, Op.apply, State.update]

/-- 可以失去至多X點生命來抽取同樣多的牌: never the last one. -/
theorem she_never_trades_her_last_life (s : State) (p : Pid) (most : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.tradeLife most)) (isOpen : s.winner = none)
    (hurtable : (s.things p).untouchable = false) (limit : (s.player p).life ≤ (s.player p).maxLife) :
    (((trade p value).after s).player p).life + value.toNat = (s.player p).life ∧ ((trade p value).after s).Alive p := by
  have h := (List.mem_filter.mp offered).2
  simp only [legal, legalTrade, decide_eq_true_eq] at h
  have run : (trade p value).after s = (later p (.draw value.toNat)).after ((loseLife p value.toNat).after s) := by
    show (loseLife _ _ >>= fun _ => later p _).after s = _
    rw [after_bind]
  have life : (((trade p value).after s).player p).life = (s.player p).life - value.toNat := by
    rw [run, later_run]
    simpa using (loseLife_player s p p value.toNat isOpen hurtable limit).1
  unfold State.Alive
  omega

/-- 每以此放回一張，獲得X點能量，恢復X-1點生命: she can only take back what lies in the enemy's discard pile, and
only up to O of them. -/
theorem no_more_matches_than_there_are (s : State) (p : Pid) (most level : Nat) (value : Int)
    (offered : value ∈ offeredIn s p (.recycleMatches most level)) :
    0 ≤ value ∧ value ≤ most ∧ value ≤ (s.pile (.discard (s.foe p))).count .fire := by
  have h := (List.mem_filter.mp offered).2
  exact of_decide_eq_true h

/-- 地獄烈焰: 傷害X，X為你當前擁有的能量數的一半（向上取整）. She keeps the energy. -/
theorem hells_fire_does_half_her_energy (s : State) (p : Pid) (inRange : s.InRange p 1) :
    (MatchGirl.ultimate p 1).after s =
      { s with coming := s.coming ++ [⟨s.foe p, .damage p (((s.player p).energy + 1) / 2)⟩] } := by
  show (strike p 1 _).after s = _
  rw [strike_run, ite_eq_left inRange]

end TwistedFables.Rules.MatchGirl
