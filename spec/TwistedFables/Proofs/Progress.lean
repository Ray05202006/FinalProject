import TwistedFables.Proofs.Order
import TwistedFables.Proofs.Board
import TwistedFables.Proofs.Lasting

/-!
# The game always goes on

Between two decisions the table changes by itself, and that always comes to an end: at a decision, or
at the end of the game.
-/

namespace TwistedFables
open State Rule

/-! ## The agenda -/

/-- What a rule plans comes to the front of the agenda. -/
theorem carry_agenda {Kind : Task → Prop} {rule : Rule Unit} (plans : rule.Plans Kind) (s : State) (rest : List Step) :
    ∃ planned, (∀ step ∈ planned, Kind step.task) ∧ (s.carry rest rule).agenda = planned ++ rest ∧
      planned = (rule.after { s with agenda := rest, coming := [] }).coming := by
  let Leads (s t : State) : Prop :=
    t.agenda = s.agenda ∧ ∃ planned : List Step, (∀ step ∈ planned, Kind step.task) ∧ t.coming = s.coming ++ planned
  have same : ∀ s t : State, t.agenda = s.agenda → t.coming = s.coming → Leads s t :=
    fun s t h k => ⟨h, [], by simp, by simp [k]⟩
  have refl : ∀ s, Leads s s := fun s => same s s rfl rfl
  have h : Leads { s with agenda := rest, coming := [] } (rule.after { s with agenda := rest, coming := [] }) := by
    refine plans.leads refl ?_ ?_ _
    · rintro a b c ⟨h, l, hl, k⟩ ⟨h', l', hl', k'⟩
      refine ⟨h'.trans h, l ++ l', ?_, by rw [k', k, List.append_assoc]⟩
      intro step mem
      rcases List.mem_append.mp mem with m | m
      · exact hl _ m
      · exact hl' _ m
    · intro op kind s
      cases op with
      | later step => exact ⟨rfl, [step], by simpa using (show Kind step.task from kind), rfl⟩
      | moveCard => simp only [Op.apply]; (repeat' split) <;> exact same _ _ rfl rfl
      | life =>
        simp only [Op.apply]
        repeat' split
        all_goals exact same _ _ rfl rfl
      | limitLife | stand | swapLanes | joinFoe => simp only [Op.apply]; split <;> exact same _ _ rfl rfl
      | _ => exact same _ _ rfl rfl
  obtain ⟨h, planned, kinds, k⟩ := h
  refine ⟨planned, kinds, ?_, by rw [k]; rfl⟩
  show (rule.after _).coming ++ (rule.after _).agenda = _
  rw [h, k]; rfl

/-- The table goes on by itself. -/
inductive Runs : State → State → Prop
  | refl (s : State) : Runs s s
  | step {s t : State} (moves : ¬ s.Waits) (rest : Runs s.advance t) : Runs s t

theorem Runs.trans {a b c : State} (ab : Runs a b) (bc : Runs b c) : Runs a c := by
  induction ab with
  | refl => exact bc
  | step moves _ ih => exact .step moves (ih bc)

theorem Runs.reachable {setup : Setup} {luck : Nat → Nat} {s t : State} (runs : Runs s t)
    (h : Reachable setup luck s) : Reachable setup luck t := by
  induction runs with
  | refl => exact h
  | step moves _ ih => exact ih (.advance h moves)

theorem Runs.lasts {s t : State} (runs : Runs s t) : Lasts s t := by
  induction runs with
  | refl => exact .refl _
  | step _ _ ih => exact (lasts_law.advance _).trans ih

/-! ## What can only happen a few times -/

/-- Players who can still be defeated, and players who can still take an ultimate. -/
def State.standing (s : State) : Nat := pids.countP fun p => s.Alive p
def State.left (s : State) : Nat := s.standing + pids.countP fun p => !(s.player p).ultimateTaken

theorem countP_le {α : Type} {f g : α → Bool} (list : List α) (h : ∀ a, f a → g a) : list.countP f ≤ list.countP g :=
  List.countP_mono_left fun a _ => h a

theorem countP_lt {α : Type} {f g : α → Bool} {list : List α} (h : ∀ a, f a → g a) (a : α) (mem : a ∈ list)
    (now : g a) (gone : ¬ f a) : list.countP f < list.countP g := by
  induction list with
  | nil => cases mem
  | cons b rest ih =>
    simp only [List.countP_cons]
    have := countP_le rest h
    rcases List.mem_cons.mp mem with e | m
    · subst e; simp [now, gone]; omega
    · have := ih m
      have := h b
      by_cases fb : f b <;> by_cases gb : g b <;> simp_all <;> omega

theorem Lasts.standing_le {s t : State} (h : Lasts s t) : t.standing ≤ s.standing :=
  countP_le _ fun p a => by
    simp only [decide_eq_true_eq] at *
    exact Classical.byContradiction fun n => h.defeated p n a

theorem Lasts.standing_lt {s t : State} (h : Lasts s t) (p : Pid) (was : s.Alive p) (gone : ¬ t.Alive p) :
    t.standing < s.standing :=
  countP_lt (fun p a => by
    simp only [decide_eq_true_eq] at *
    exact Classical.byContradiction fun n => h.defeated p n a) p (mem_pids p) (by simpa using was) (by simpa using gone)

theorem Lasts.ultimates_le {s t : State} (h : Lasts s t) :
    pids.countP (fun p => !(t.player p).ultimateTaken) ≤ pids.countP fun p => !(s.player p).ultimateTaken :=
  countP_le _ fun p a => by
    have := h.ultimate p
    cases e : (s.player p).ultimateTaken <;> simp_all

theorem Lasts.left_le {s t : State} (h : Lasts s t) : t.left ≤ s.left := Nat.add_le_add h.standing_le h.ultimates_le

/-- Taking an ultimate is planned only when somebody has just reached the gate. -/
def Pays (s t : State) : Prop := Lasts s t ∧ (t.coming = s.coming ∨ t.left < s.left)

theorem Pays.refl (s : State) : Pays s s := ⟨.refl s, .inl rfl⟩

theorem Pays.trans {a b c : State} (ab : Pays a b) (bc : Pays b c) : Pays a c := by
  refine ⟨ab.1.trans bc.1, ?_⟩
  have := ab.1.left_le
  have := bc.1.left_le
  rcases ab.2 with h | h
  · rcases bc.2 with k | k
    · exact .inl (k.trans h)
    · exact .inr (by omega)
  · exact .inr (by omega)

/-! ## Relations that a rule respects as a whole -/

namespace Rule
variable {α β : Type} (L : State → State → Prop)

theorem leads_bind (trans : ∀ {a b c}, L a b → L b c → L a c) {rule : Rule α} {f : α → Rule β}
    (first : ∀ s, L s (rule.after s)) (then_ : ∀ a s, L s ((f a).after s)) (s : State) : L s ((rule >>= f).after s) := by
  have h : (rule >>= f).after s = (f (rule.run s).1).after (rule.after s) := by simp [after]
  rw [h]; exact trans (first s) (then_ _ _)

theorem leads_pure (refl : ∀ s, L s s) (a : α) (s : State) : L s ((pure a : Rule α).after s) := refl s

theorem leads_table {f : State → Rule β} (next : ∀ s, L s ((f s).after s)) (s : State) :
    L s ((table >>= f).after s) := next s

theorem leads_op (trans : ∀ {a b c}, L a b → L b c → L a c) {op : Op} {f : Unit → Rule β} {s : State}
    (first : L s (op.apply s)) (next : L (op.apply s) ((f ()).after (op.apply s))) :
    L s (((act op (done ()) : Rule Unit) >>= f).after s) := trans first next

theorem leads_forM (refl : ∀ s, L s s) (trans : ∀ {a b c}, L a b → L b c → L a c) {f : β → Rule Unit}
    (each : ∀ b s, L s ((f b).after s)) (list : List β) (s : State) : L s ((list.forM f).after s) := by
  induction list generalizing s with
  | nil => exact refl s
  | cons b rest ih => exact leads_bind L trans (each b) (fun _ s => ih s) s

end Rule

/-- Operations that plan nothing. -/
theorem pays_of_plans {α : Type} {rule : Rule α} (plans : rule.Plans fun _ => False) (s : State) :
    Pays s (rule.after s) := by
  refine plans.leads Pays.refl Pays.trans ?_ s
  intro op kind s
  refine ⟨Lasts.op op s, .inl ?_⟩
  cases op with
  | later step => exact absurd kind id
  | moveCard => simp only [Op.apply]; (repeat' split) <;> rfl
  | life =>
    simp only [Op.apply]
    repeat' split
    all_goals rfl
  | limitLife | stand | swapLanes | joinFoe => simp only [Op.apply]; split <;> rfl
  | _ => rfl

theorem loseLife_pays (p : Pid) (amount : Nat) (s : State) : Pays s ((loseLife p amount).after s) := by
  unfold loseLife after
  simp only [↓run_table_bind, ↓run_op_bind, run_bind, run_ite, run_pure]
  split
  · exact .refl s
  · have life : Pays s (Op.apply s (.life p ((s.player p).life - amount))) :=
      pays_of_plans (rule := act (.life p ((s.player p).life - amount)) (done ())) ⟨trivial, trivial⟩ s
    have ultimate : ((Op.apply s (.life p ((s.player p).life - amount))).player p).ultimateTaken =
        (s.player p).ultimateTaken := by
      simp only [Op.apply]
      repeat' split
      all_goals simp [State.update]
    generalize Op.apply s (.life p ((s.player p).life - amount)) = t at life ultimate
    split
    · split
      · exact life.trans (pays_of_plans (by follow) t)
      · exact life
    · split
      · next h =>
        refine life.trans ⟨?_, .inr ?_⟩
        · exact lasts_law.rule (do Op.takeUltimate p; later p .takeUltimate) t
        · have last : Lasts t (Op.apply t (.takeUltimate p)) := Lasts.op _ _
          refine Nat.add_lt_add_of_le_of_lt last.standing_le (countP_lt (fun q h => ?_) p (mem_pids p) ?_ ?_)
          · have := last.ultimate q
            cases e : (t.player q).ultimateTaken <;> simp_all [Op.apply, later]
          · simp [ultimate, h.2]
          · simp [Op.apply, State.update, later]
      · exact life

theorem arrive_pays (p : Pid) (s : State) : Pays s ((arrive p).after s) := by
  unfold arrive
  refine leads_forM Pays Pays.refl Pays.trans (fun q s => ?_) _ s
  refine leads_table Pays (fun s => ?_) s
  split
  · exact leads_bind Pays Pays.trans (loseLife_pays _ _) (fun _ => leads_pure Pays Pays.refl _) s
  · exact .refl s

theorem meet_pays (s : State) : Pays s (meet.after s) := by
  unfold meet
  refine leads_op Pays Pays.trans (pays_of_plans (rule := act .face (done ())) ⟨trivial, trivial⟩ s) ?_
  refine leads_forM Pays Pays.refl Pays.trans (fun p s => ?_) _ _
  refine leads_table Pays (fun s => ?_) s
  split
  · exact arrive_pays _ _
  · exact .refl s

theorem settle_pays (s : State) : Pays s (settle.after s) := by
  unfold settle
  refine leads_op Pays Pays.trans (pays_of_plans (rule := act .face (done ())) ⟨trivial, trivial⟩ s) ?_
  refine leads_table Pays (fun s => ?_) _
  split
  · exact leads_op Pays Pays.trans (pays_of_plans (rule := act (.joinFoe _) (done ())) ⟨trivial, trivial⟩ s) (meet_pays _)
  · exact .refl s

/-! ## Looking for the enemy -/

/-- As long as the last two play against each other, nobody moves and nobody is defeated without the
end of the game. -/
def Still (s t : State) : Prop :=
  Good s → s.LastPair → Good t ∧ Lasts s t ∧ (t.winner.isSome ∨ ∀ p, (t.player p).lane = (s.player p).lane ∧
    (t.player p).foe = (s.player p).foe ∧ (t.Alive p ↔ s.Alive p))

theorem LastPair.of_same {s t : State} (lasts : Lasts s t) (same : ∀ p, t.Alive p ↔ s.Alive p) (h : s.LastPair) :
    t.LastPair := by
  have : ∀ team, t.living team = s.living team := by
    intro team; unfold State.living
    congr 1; funext p; simp [lasts.team p, same p]
  unfold State.LastPair; rw [this, this]; exact h

theorem Still.refl (s : State) : Still s s := fun good _ => ⟨good, .refl s, .inr fun _ => ⟨rfl, rfl, .rfl⟩⟩

theorem Still.trans {a b c : State} (ab : Still a b) (bc : Still b c) (lasts : Lasts b c) (good : Good b → Good c) : Still a c := by
  intro ga pair
  obtain ⟨gb, l, h⟩ := ab ga pair
  refine ⟨good gb, l.trans lasts, ?_⟩
  rcases h with h | h
  · obtain ⟨team, e⟩ := Option.isSome_iff_exists.mp h
    exact .inl (by rw [lasts.winner team e]; rfl)
  · have := bc gb (LastPair.of_same l (fun p => (h p).2.2) pair)
    rcases this.2.2 with k | k
    · exact .inl k
    · exact .inr fun p => ⟨(k p).1.trans (h p).1, (k p).2.1.trans (h p).2.1, (k p).2.2.trans (h p).2.2⟩

theorem last_two {s : State} (pair : s.LastPair) {a b : Pid} (ha : s.Alive a) (hb : s.Alive b)
    (same : (s.player a).team = (s.player b).team) : a = b := by
  have one : (s.living (s.player b).team).length = 1 := by
    generalize (s.player b).team = team
    match team with
    | 0 => exact pair.1
    | 1 => exact pair.2
  obtain ⟨r, h⟩ := List.length_eq_one_iff.mp one
  have ma : a ∈ s.living (s.player b).team := by simp [living, mem_pids, ha, same]
  have mb : b ∈ s.living (s.player b).team := by simp [living, mem_pids, hb]
  rw [h, List.mem_singleton] at ma mb
  rw [ma, mb]

/-- Operations that move nobody. -/
def Keeps : Op → Prop
  | .stand _ _ | .face | .swapLanes _ | .joinFoe _ => False
  | _ => True

theorem still_op (op : Op) (keeps : Keeps op) (s : State) : Still s (op.apply s) := by
  intro good pair
  have lasts := Lasts.op op s
  refine ⟨good.op op s, lasts, ?_⟩
  have update : ∀ (p : Pid) (change : Player → Player), (∀ me : Player, me = s.player p → (change me).lane = me.lane ∧
      (change me).foe = me.foe ∧ (0 < (change me).life ↔ 0 < me.life)) → ∀ q,
        ((s.update p change).player q).lane = (s.player q).lane ∧
        ((s.update p change).player q).foe = (s.player q).foe ∧ ((s.update p change).Alive q ↔ s.Alive q) := by
    intro p change h q
    have h := h _ rfl
    by_cases e : q = p
    · subst e; simpa [State.update, State.Alive] using h
    · simp [State.update, State.Alive, e]
  cases op with
  | stand | face | swapLanes | joinFoe => exact absurd keeps id
  | moveCard => right; intro p; simp only [Op.apply]; (repeat' split) <;> exact ⟨rfl, rfl, .rfl⟩
  | life p value =>
    by_cases alive : s.Alive p
    · by_cases zero : value = 0
      · subst zero
        cases h : s.winner with
        | some team => right; intro q; simp [Op.apply, h]
        | none =>
          left
          -- only the other one is left
          let t := s.update p fun me => { me with life := 0 }
          have other : ∃ q, q ≠ p ∧ s.Alive q ∧ (s.player q).team ≠ (s.player p).team := by
            have : ∀ team, ∃ q, s.Alive q ∧ (s.player q).team = team := by
              intro team
              have one : (s.living team).length = 1 := by
                match team with
                | 0 => exact pair.1
                | 1 => exact pair.2
              obtain ⟨r, h⟩ := List.length_eq_one_iff.mp one
              have : r ∈ s.living team := by rw [h]; exact List.mem_singleton_self r
              simp only [living, List.mem_filter, decide_eq_true_eq] at this
              exact ⟨r, this.2.2, this.2.1⟩
            obtain ⟨q, hq, tq⟩ := this (otherLane (s.player p).team)
            have ne : (s.player q).team ≠ (s.player p).team := by rw [tq]; exact otherLane_ne _
            exact ⟨q, fun e => ne (by rw [e]), hq, ne⟩
          obtain ⟨q, qp, hq, ne⟩ := other
          have alive' : ∀ r, t.Alive r ↔ r ≠ p ∧ s.Alive r := by
            intro r; by_cases e : r = p <;> simp [t, State.Alive, State.update, e]
          have won : t.lastTeam = some (s.player q).team := by
            rw [lastTeam_eq_some ⟨q, (alive' q).mpr ⟨qp, hq⟩⟩]
            intro r hr
            have hr := (alive' r).mp hr
            have team : (t.player r).team = (s.player r).team := by
              by_cases e : r = p <;> simp [t, State.update, e]
            rw [team]
            refine Classical.byContradiction fun diff => hr.1 ?_
            exact last_two pair hr.2 alive (two_teams diff ne.symm)
          have run : Op.apply s (.life p 0) = match t.lastTeam with
              | some team => { t with winner := some team }
              | none => { t with lastFallen := some p } := by
            simp only [Op.apply, alive, h, not_true, ite_false, ite_true, Option.isSome_none, Bool.false_eq_true]
            rfl
          rw [run, won]; rfl
      · right; simp only [Op.apply, alive, zero, not_true, ite_false]
        refine update p _ fun me h => ⟨rfl, rfl, ?_⟩
        subst h; unfold State.Alive at alive
        have := good.life p
        dsimp only; omega
    · right; intro q; simp [Op.apply, alive]
  | limitLife p limit =>
    right; simp only [Op.apply]
    split
    · exact fun _ => ⟨rfl, rfl, .rfl⟩
    · refine update p _ fun me _ => ⟨rfl, rfl, ?_⟩
      dsimp only; omega
  | takeUltimate p | defense p value | raiseDefense p | liftTentacles p | token p which change | things p change =>
    right; unfold Op.apply; exact update p _ fun me _ => ⟨rfl, rfl, .rfl⟩
  | count p counter value =>
    right; unfold Op.apply; exact update p _ fun me _ => by cases counter <;> exact ⟨rfl, rfl, .rfl⟩
  | tentacle p which cell =>
    right; unfold Op.apply; refine update p _ fun me _ => ?_
    repeat' split
    all_goals exact ⟨rfl, rfl, .rfl⟩
  | addToken p =>
    right; unfold Op.apply; refine update p _ fun me _ => ?_
    split <;> exact ⟨rfl, rfl, .rfl⟩
  | _ => right; exact fun _ => ⟨rfl, rfl, .rfl⟩

theorem arrive_keeps (p : Pid) : (arrive p).Uses Keeps := by follow_ops

theorem foeOf_face (s : State) (p : Pid) : (Op.apply s .face).foeOf p = s.foeOf p := by
  show (match pids.find? fun q => s.Opposes q p ∧ s.SameLane q p with
    | some q => q
    | none => (pids.find? fun q => s.Opposes q p).getD (s.foeOf p)) = _
  unfold foeOf
  cases h : pids.find? fun q => s.Opposes q p ∧ s.SameLane q p with
  | some q => rfl
  | none =>
    dsimp only
    cases k : pids.find? fun q => s.Opposes q p with
    | some q => rfl
    | none => simp only [Option.getD_none]

/-- After looking for the enemy, everybody faces the right one, or the game is over. -/
theorem settle_settles {s : State} (good : Good s) : (settle.after s).Settled ∨ (settle.after s).isOver := by
  have faced := good.op .face s
  have foes : ∀ p, (Op.apply s .face).foe p = (Op.apply s .face).foeOf p := fun p => by rw [foeOf_face]; rfl
  have run : settle.after s = match pids.find? fun p => (Op.apply s .face).MustRegroup p with
      | some p => (regroup p).after (Op.apply s .face)
      | none => Op.apply s .face := by
    unfold settle Rule.after
    simp only [↓run_op_bind, ↓run_table_bind]
    cases pids.find? fun p => (Op.apply s .face).MustRegroup p <;> rfl
  rw [run]
  generalize Op.apply s .face = t at faced foes
  split
  · next p h =>
    have must : t.MustRegroup p := by simpa using List.find?_some h
    have joined := faced.op (.joinFoe p) t
    have lasts := Lasts.op (.joinFoe p) t
    have only := only_two_left p must
    have other : t.foe p ≠ p := fun e => must.2.2.1.1 (by rw [e])
    have alive : ∀ q, (Op.apply t (.joinFoe p)).Alive q ↔ t.Alive q := by
      intro q; simp only [Op.apply, must, ite_true, State.Alive, State.update]; split <;> rfl
    have lane : ∀ q, ((Op.apply t (.joinFoe p)).player q).lane =
        if q = p then (t.player (t.foe p)).lane else (t.player q).lane := by
      intro q; simp only [Op.apply, must, ite_true, State.update]; split <;> rfl
    show ((meet).after (Op.apply t (.joinFoe p))).Settled ∨ State.isOver (meet.after (Op.apply t (.joinFoe p))) = true
    generalize Op.apply t (.joinFoe p) = u at joined lasts alive lane
    have pair : u.LastPair := LastPair.of_same lasts alive must.2.1
    have run : meet.after u =
      (pids.forM fun p => do if (← table).Alive p then arrive p).after (Op.apply u .face) := rfl
    rw [run]
    have good' := joined.op .face u
    have foes' : ∀ p, (Op.apply u .face).foe p = (Op.apply u .face).foeOf p := fun p => by rw [foeOf_face]; rfl
    have pair' : (Op.apply u .face).LastPair := pair
    -- the two who are left are in one lane now
    have together : ∀ a b, (Op.apply u .face).Alive a → (Op.apply u .face).Alive b →
        (Op.apply u .face).SameLane a b := by
      intro a b ha hb
      have ha : u.Alive a := ha
      have hb : u.Alive b := hb
      show (u.player a).lane = (u.player b).lane
      rw [lane, lane]
      rcases only a ((alive a).mp ha) with rfl | rfl <;> rcases only b ((alive b).mp hb) with e | e <;>
        simp [e, other]
    generalize Op.apply u .face = v at good' foes' pair' together
    have still : Still v ((pids.forM fun p => do if (← table).Alive p then arrive p).after v) ∧
        Lasts v ((pids.forM fun p => do if (← table).Alive p then arrive p).after v) ∧
        (Good v → Good ((pids.forM fun p => do if (← table).Alive p then arrive p).after v)) := by
      refine Uses.leads (Kind := Keeps) (Leads := fun s t => Still s t ∧ Lasts s t ∧ (Good s → Good t))
        (fun s => ⟨.refl s, .refl s, id⟩) ?_ (fun op h s => ⟨still_op op h s, .op op s, .op op s⟩) ?_ v
      · rintro a b c ⟨h1, h2, h3⟩ ⟨k1, k2, k3⟩
        exact ⟨h1.trans k1 k2 k3, h2.trans k2, k3 ∘ h3⟩
      · follow_ops
    obtain ⟨good'', lasts', h⟩ := still.1 good' pair'
    generalize (pids.forM fun p => do if (← table).Alive p then arrive p).after v = w at good'' lasts' h
    rcases h with h | h
    · exact .inr h
    · refine .inl ⟨fun p _ => ?_, fun p _ must => must.2.2.2.1 ?_⟩
      · -- who stands where has not changed
        have : w.foeOf p = v.foeOf p := by
          have opposes : ∀ a b, w.Opposes a b ↔ v.Opposes a b := by
            intro a b; simp only [State.Opposes, lasts'.team, (h _).2.2]
          have sameLane : ∀ a b, w.SameLane a b ↔ v.SameLane a b := by
            intro a b; simp only [State.SameLane, (h _).1]
          unfold foeOf
          simp only [opposes, sameLane, State.foe, (h _).2.1]
        rw [this, ← foes']; exact (h p).2.1
      · show (w.player p).lane = (w.player (w.foe p)).lane
        rw [(h _).1, (h _).1]
        exact together _ _ ((h _).2.2.mp must.1) ((h _).2.2.mp must.2.2.1.2)
  · next h =>
    refine .inl ⟨fun p _ => foes p, ?_⟩
    simpa using h

/-! ## The agenda gets shorter -/

theorem offered_of_goesOn (s : State) (p : Pid) (task : Task) (h : task.goesOn) : (0 : Int) ∈ offeredIn s p task := by
  unfold offeredIn candidates
  rw [List.mem_filter]
  cases task <;> first | exact absurd (show false = true from h) (by decide) | skip
  · refine ⟨?_, by simp [legal, Menu.legalPlay]⟩
    rw [List.mem_map]
    exact ⟨3, by simp [span]; omega, by simp [span]⟩
  · refine ⟨?_, by simp [legal, Kaguya.legalRetaliate]⟩
    rw [List.mem_map]
    exact ⟨0, by simp [span], by simp [span]⟩
  · refine ⟨?_, by simp [legal, Dorothy.legalExecute]⟩
    rw [List.mem_map]
    exact ⟨0, by simp [span], by simp [span]⟩

/-- From here on the table goes on by itself until somebody has to decide, or until only `rest` is
left to be done. -/
def Finishes (s : State) (rest : List Step) : Prop := ∃ t, Runs s t ∧ (t.Waits ∨ t.agenda = rest)

theorem Finishes.after_step {s : State} {rest : List Step} (moves : ¬ s.Waits) (h : Finishes s.advance rest) :
    Finishes s rest := by
  obtain ⟨t, runs, end_⟩ := h; exact ⟨t, .step moves runs, end_⟩

theorem Finishes.then_ {s : State} {middle rest : List Step} (h : Finishes s middle)
    (next : ∀ t, Runs s t → t.agenda = middle → Finishes t rest) : Finishes s rest := by
  obtain ⟨t, runs, waits | done⟩ := h
  · exact ⟨t, runs, .inl waits⟩
  · obtain ⟨u, runs', end_⟩ := next t runs done; exact ⟨u, runs.trans runs', end_⟩

theorem finishes_all {Kind : Task → Prop} {s : State}
    (one : ∀ t, Runs s t → ∀ step rest, Kind step.task → t.agenda = step :: rest → Finishes t rest)
    (planned rest : List Step) (kinds : ∀ step ∈ planned, Kind step.task) (t : State) (runs : Runs s t)
    (agenda : t.agenda = planned ++ rest) : Finishes t rest := by
  induction planned generalizing t with
  | nil => exact ⟨t, .refl t, .inr agenda⟩
  | cons step more ih =>
    refine (one t runs step (more ++ rest) (kinds _ List.mem_cons_self) agenda).then_ fun u runs' agenda' => ?_
    exact ih (fun s m => kinds s (List.mem_cons_of_mem _ m)) u (runs.trans runs') agenda'

/-- Every step comes to an end, whoever has to do it and whatever comes of it. -/
theorem step_finishes (setup : Setup) (luck : Nat → Nat) (left : Nat) (task : Task) (s : State) (step : Step) (rest : List Step)
    (reachable : Reachable setup luck s) (enough : s.left ≤ left) (same : step.task = task)
    (agenda : s.agenda = step :: rest) : Finishes s rest := by
  induction left using Nat.strongRecOn generalizing task s step rest with
  | ind left fewer =>
  induction task using below_wf.induction generalizing s step rest with
  | _ task smaller =>
  subst same
  -- what a smaller step plans comes to an end
  have carried : ∀ (s : State) (rest : List Step), Reachable setup luck s → s.left ≤ left → ¬ s.Waits →
      ∀ (rule : Rule Unit), rule.Plans step.task.Below → s.advance = s.carry rest rule → Finishes s rest := by
    intro s rest reachable enough moves rule plans run
    obtain ⟨planned, kinds, agenda', _⟩ := carry_agenda plans s rest
    rw [← run] at agenda'
    refine .after_step moves (finishes_all (Kind := step.task.Below) ?_ planned rest kinds _ (.refl _) agenda')
    intro t runs step' rest' below agenda'
    exact smaller step'.task below t step' rest' (runs.reachable (.advance reachable moves))
      (Nat.le_trans (runs.lasts.left_le) (Nat.le_trans (lasts_law.advance s).left_le enough)) rfl agenda'
  -- once everybody has found the enemy
  have settled : ∀ (s : State), Reachable setup luck s → s.left ≤ left → s.agenda = step :: rest →
      (step.task.endsCard → s.Settled) → Finishes s rest := by
    intro s reachable enough agenda settled
    have carried := carried s rest reachable enough
    by_cases waits : s.Waits
    · exact ⟨s, .refl s, .inl waits⟩
    by_cases dead : ¬ s.Alive step.who ∧ step.task ≠ .nextTurn
    · exact carried waits (leaveOut step) (leaveOut_plans _ _) (by
        unfold State.advance; rw [agenda]; simp only [dead, not_false_eq_true, ne_eq, and_self, ite_true])
    have found : ¬ (step.task.endsCard ∧ ¬ s.Settled) := fun h => h.2 (settled h.1)
    by_cases automatic : step.task.isAutomatic
    · exact carried waits (perform step.who step.task) (perform_plans _ _) (by
        unfold State.advance; rw [agenda]; simp only [dead, found, automatic, ite_true, ite_false])
    have alive : s.Alive step.who := by
      refine Classical.byContradiction fun h => dead ⟨h, fun e => automatic (by rw [e]; rfl)⟩
    have notMenu : step.task ≠ .menu := by
      intro e
      refine waits (.inr ?_)
      rw [agenda]
      exact ⟨alive, by simpa using automatic, by simpa [e] using settled (by rw [e]; rfl)⟩
    have few : (s.offeredFor step).length < 2 := by
      refine Nat.lt_of_not_le fun h => waits (.inr ?_)
      rw [agenda]
      exact ⟨alive, by simpa using automatic, by simpa [notMenu] using h⟩
    have run : s.advance = match s.offeredFor step with
        | [] => { s with agenda := rest }
        | value :: _ => s.carry rest (choose step.who step.task value) := by
      conv => lhs; unfold State.advance
      rw [agenda]; simp only [dead, found, automatic, ite_false, Bool.false_eq_true]
      cases s.offeredFor step <;> rfl
    cases offered : s.offeredFor step with
    | nil =>
      rw [offered] at run
      exact .after_step waits ⟨_, .refl _, .inr (by rw [run])⟩
    | cons value others =>
      rw [offered] at run few
      refine carried waits _ (choose_plans _ _ value notMenu fun goesOn => ?_) run
      have := offered_of_goesOn (s.view step.who) step.who step.task goesOn
      rw [show offeredIn _ _ _ = s.offeredFor step from rfl, offered] at this
      cases others with
      | nil => exact (List.mem_singleton.mp this).symm
      | cons _ _ => simp only [List.length_cons] at few; omega
  by_cases unsettled : step.task.endsCard ∧ ¬ s.Settled
  · by_cases waits : s.Waits
    · exact ⟨s, .refl s, .inl waits⟩
    by_cases dead : ¬ s.Alive step.who ∧ step.task ≠ .nextTurn
    · exact carried s rest reachable enough waits (leaveOut step) (leaveOut_plans _ _) (by
        unfold State.advance; rw [agenda]; simp only [dead, not_false_eq_true, ne_eq, and_self, ite_true])
    have run : s.advance = s.carry (step :: rest) settle := by
      unfold State.advance; rw [agenda]; simp only [dead, unsettled, not_false_eq_true, and_self, ite_true, ite_false]
    have reachable' := Reachable.advance reachable waits
    have fewer' := (lasts_law.advance s).left_le
    refine .after_step waits ?_
    obtain ⟨planned, kinds, agenda', isComing⟩ :=
      carry_agenda (settle_plans (Kind := fun task => task = .takeUltimate) rfl) s (step :: rest)
    have start : Good { s with agenda := step :: rest, coming := [] } := good_invariant.agenda _ _ _ (reachable_good reachable)
    rcases settle_settles start with done | over
    · rcases (settle_pays { s with agenda := step :: rest, coming := [] }).2 with none | less
      · rw [none] at isComing
        rw [isComing, ← run] at agenda'
        refine settled s.advance reachable' (Nat.le_trans fewer' enough) agenda' fun _ => ?_
        rw [run]; exact done
      · rw [← run] at agenda'
        refine Finishes.then_ (middle := step :: rest) ?_ fun t runs agenda => ?_
        · refine finishes_all (Kind := step.task.Below) ?_ planned _ ?_ _ (.refl _) agenda'
          · intro t runs step' rest' below agenda'
            exact smaller step'.task below t step' rest' (runs.reachable reachable')
              (Nat.le_trans (runs.lasts.left_le) (Nat.le_trans fewer' enough)) rfl agenda'
          · intro step' mem
            rw [kinds step' mem]
            have := unsettled.1
            revert this
            cases step.task <;> intro h <;> first | exact absurd (show false = true from h) (by decide) | below
        · refine fewer t.left ?_ step.task t step rest (runs.reachable reachable') (Nat.le_refl _) rfl agenda
          have : s.advance.left < s.left := by rw [run]; exact less
          have := runs.lasts.left_le
          omega
    · exact ⟨s.advance, .refl _, .inl (.inl (by rw [run]; exact over))⟩
  · exact settled s reachable enough agenda fun h => Classical.byContradiction fun n => unsettled ⟨h, n⟩

end TwistedFables
