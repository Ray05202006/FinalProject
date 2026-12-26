import TwistedFables.State

/-!
# The language in which every rule is written

A rule looks at the table and changes it, but it cannot change it in any way it likes:
there are only the operations of `Op`, and each of them is safe by itself. A card moves
from one place to another and is never copied, life stops at the limit, nobody is put on
a taken cell. What holds after every operation therefore holds after every rule, whatever
card it stands on. That is proven once, in `Keeps`, and no card needs a proof of its own.
-/

namespace TwistedFables

/-- TOKEN and points with a limit that is the same for everybody. -/
inductive Counter where
  | energy | ki | combo
deriving Repr, DecidableEq

/-- 能量上限為25點. There are 12 tokens each for ki and for combos in the box. -/
def Counter.limit : Counter → Nat
  | energy => 25
  | ki | combo => 12

def Player.count (p : Player) : Counter → Nat
  | .energy => p.energy
  | .ki => p.ki
  | .combo => p.combo

/-- How many tentacles, destiny tokens there are in the box. -/
def tentacleLimit : Nat := 4
def tokenLimit : Nat := 6

/-- Everything that a rule can do to the table. -/
inductive Op where
  /-- Takes the card at an index and puts it on top of a zone, if `mayMove` allows it. -/
  | moveCard (source : Zone) (index : Nat) (target : Zone)
  | shuffle (zone : Zone)
  /-- Uses up one number of luck. -/
  | roll
  /-- Sets the life. 0 is final, and it may decide the game. After that nobody is defeated any more. -/
  | life (p : Pid) (value : Nat)
  /-- A new limit. Life above it is gone. -/
  | limitLife (p : Pid) (limit : Nat)
  | takeUltimate (p : Pid)
  | defense (p : Pid) (value : Nat)
  /-- 防禦值上限+1. -/
  | raiseDefense (p : Pid)
  | count (p : Pid) (counter : Counter) (value : Nat)
  /-- Puts a player on a free cell. -/
  | stand (p : Pid) (cell : Nat)
  /-- Everybody looks for the enemy. -/
  | face
  /-- Partners change places with each other. -/
  | swapLanes (team : Fin 2)
  /-- The last two meet in one lane. -/
  | joinFoe (p : Pid)
  /-- Moves a tentacle, or adds one when `which` is one too many. -/
  | tentacle (p : Pid) (which cell : Nat)
  | liftTentacles (p : Pid)
  | addToken (p : Pid)
  | token (p : Pid) (which : Nat) (change : Token → Token)
  | things (p : Pid) (change : Things → Things)
  | use (change : Use → Use)
  | previous (change : Use → Use)
  | incoming (amount : Nat)
  | shown (cards : List Card)
  | acted
  | relicUsed
  | startTurn (p : Pid)
  | nextSeat
  /-- Something to be done after the rule in progress. -/
  | later (step : Step)

/-- A number of luck read as a choice among `count` things. -/
def pick (raw count : Nat) : Nat := raw * count / 2 ^ 32

def swap (cards : List Card) (i j : Nat) : List Card :=
  match cards[i]?, cards[j]? with
  | some a, some b => (cards.set i b).set j a
  | _, _ => cards

/-- Mixes the cards up to an index, from the top down. -/
def mix (luck : Nat → Nat) (cards : List Card) : Nat → List Card
  | 0 => cards
  | i + 1 => mix (fun n => luck (n + 1)) (swap cards (i + 1) (pick (luck 0) (i + 2))) i

/-- Which cards can be moved at all. A removed card never comes back, and what is in force in the
metamorphosis area stays there. 任何效果都不能移除火柴牌. 板載緩存只能存放至多一張, and there is one relic beside
each cell. -/
def State.mayMove (s : State) (source : Zone) (card : Card) (target : Zone) : Bool :=
  (match source with
    | .removed | .morphs _ => false
    | _ => true) &&
  match target with
    | .removed => card ≠ .fire
    | .cache _ _ | .beside _ => (s.pile target).isEmpty
    | _ => true

/-- 花費所有覺醒標記後，進入沉睡狀態: nobody is awake without a token. -/
def Things.settled (t : Things) : Things := { t with awake := t.awake && decide (0 < t.awaken) }

namespace Op
open State

def apply (s : State) : Op → State
  | moveCard source index target =>
    match (s.pile source)[index]? with
    | none => s
    | some card =>
      if s.mayMove source card target then
        let s := s.setPile source ((s.pile source).eraseIdx index)
        s.setPile target (s.pile target ++ [card])
      else s
  | shuffle zone =>
    let cards := s.pile zone
    { s.setPile zone (mix (fun n => s.luck (s.drawn + n)) cards (cards.length - 1)) with
      drawn := s.drawn + (cards.length - 1) }
  | roll => { s with drawn := s.drawn + 1 }
  | life p value =>
    if ¬ s.Alive p then s
    else if value = 0 then
      if s.winner.isSome then s
      else
        let s := s.update p fun me => { me with life := 0 }
        match s.lastTeam with
        | some team => { s with winner := some team }
        | none => { s with lastFallen := some p }
    else s.update p fun me => { me with life := min me.maxLife value }
  | limitLife p limit =>
    if limit = 0 then s
    else s.update p fun me => { me with maxLife := limit, life := min me.life limit }
  | takeUltimate p => s.update p fun me => { me with ultimateTaken := true }
  | defense p value => s.update p fun me => { me with defense := min me.maxDefense value }
  | raiseDefense p => s.update p fun me => { me with maxDefense := me.maxDefense + 1 }
  | count p counter value => s.update p fun me =>
    let value := min counter.limit value
    match counter with
    | .energy => { me with energy := value }
    | .ki => { me with ki := value }
    | .combo => { me with combo := value }
  | stand p cell =>
    if s.CanStand p (s.player p).lane cell then s.update p fun me => { me with cell } else s
  | face => { s with player := fun p => { s.player p with foe := s.foeOf p } }
  | swapLanes team =>
    if s.CanSwitchLane team then
      { s with player := fun p =>
          let me := s.player p
          { me with lane := if me.team = team then otherLane me.lane else me.lane } }
    else s
  | joinFoe p =>
    if s.MustRegroup p then
      let foe := s.player (s.foe p)
      s.update p fun me =>
        { me with
          lane := foe.lane
          cell := if me.cell = foe.cell then detour s.cells me.team me.cell else me.cell }
    else s
  | tentacle p which cell => s.update p fun me =>
    if ¬ cell < s.cells then me
    else if which < me.tentacles.length then { me with tentacles := me.tentacles.set which cell }
    else if me.tentacles.length < tentacleLimit then { me with tentacles := me.tentacles ++ [cell] }
    else me
  | liftTentacles p => s.update p fun me => { me with tentacles := [] }
  | addToken p => s.update p fun me =>
    if me.tokens.length < tokenLimit then { me with tokens := me.tokens ++ [{ shop := none, red := false, before := none }] }
    else me
  | token p which change => s.update p fun me => { me with tokens := me.tokens.modify which change }
  | things p change => s.update p fun me => { me with things := (change me.things).settled }
  | use change => { s with use := change s.use }
  | previous change => { s with previous := change s.previous }
  | incoming amount => { s with incoming := amount }
  | shown cards => { s with shown := cards }
  | acted => { s with acted := true }
  | relicUsed => { s with relicUsed := true }
  | startTurn p =>
    { s with turnPlayer := p, turnNumber := s.turnNumber + 1, acted := false, relicUsed := false
             use := { player := p }, previous := { player := p } }
  | nextSeat => { s with seat := (s.seat + 1) % s.seats }
  | later step => { s with coming := s.coming ++ [step] }

end Op

/-- A rule that ends with a result: look at the table, do something, and so on. -/
inductive Rule (α : Type) where
  | done (result : α)
  | look (next : State → Rule α)
  | act (op : Op) (next : Rule α)

namespace Rule

def bind {α β : Type} : Rule α → (α → Rule β) → Rule β
  | done a, f => f a
  | look next, f => look fun s => (next s).bind f
  | act op next, f => act op (next.bind f)

instance : Monad Rule where
  pure := done
  bind := bind

/-- The state of the table at this moment. -/
def table : Rule State := look done

instance : Coe Op (Rule Unit) := ⟨fun op => act op (done ())⟩

def run {α : Type} : Rule α → State → α × State
  | done a, s => (a, s)
  | look next, s => (next s).run s
  | act op next, s => next.run (op.apply s)

/-- What the table looks like after the rule. -/
def after {α : Type} (rule : Rule α) (s : State) : State := (rule.run s).2

/-! ## How to follow a rule -/

section
variable {α β : Type} (s : State)

@[simp] theorem after_pure (a : α) : (pure a : Rule α).after s = s := rfl
@[simp] theorem run_pure (a : α) : (pure a : Rule α).run s = (a, s) := rfl
@[simp] theorem run_table : table.run s = (s, s) := rfl
@[simp] theorem run_op (op : Op) : (act op (done ())).run s = ((), op.apply s) := rfl

@[simp] theorem run_bind (rule : Rule α) (f : α → Rule β) :
    (rule >>= f).run s = (f (rule.run s).1).run (rule.run s).2 := by
  show (rule.bind f).run s = _
  induction rule generalizing s with
  | done a => rfl
  | look next ih => exact ih s s
  | act op next ih => exact ih _

/-- To look at the table first is to know the state. -/
@[simp ↓] theorem run_table_bind (f : State → Rule β) : (table >>= f).run s = (f s).run s := rfl

@[simp ↓] theorem run_op_bind (op : Op) (f : Unit → Rule β) :
    ((act op (done ()) : Rule Unit) >>= f).run s = (f ()).run (op.apply s) := rfl

@[simp] theorem run_ite (c : Prop) [Decidable c] (a b : Rule α) :
    (if c then a else b).run s = if c then a.run s else b.run s := by split <;> rfl

end

/-! ## What holds after every rule -/

/-- What every operation keeps, every rule keeps. -/
theorem keeps {α : Type} {Holds : State → Prop} (safe : ∀ (op : Op) s, Holds s → Holds (op.apply s))
    (rule : Rule α) (s : State) (before : Holds s) : Holds (rule.after s) := by
  unfold after
  induction rule generalizing s with
  | done a => exact before
  | look next ih => exact ih s s before
  | act op next ih => exact ih _ (safe op s before)

/-- What relates the table before and after every operation relates it before and after
every rule. -/
theorem leads {α : Type} {Leads : State → State → Prop} (refl : ∀ s, Leads s s)
    (trans : ∀ {a b c}, Leads a b → Leads b c → Leads a c) (safe : ∀ (op : Op) s, Leads s (op.apply s))
    (rule : Rule α) (s : State) : Leads s (rule.after s) := by
  unfold after
  induction rule generalizing s with
  | done a => exact refl s
  | look next ih => exact ih s s
  | act op next ih => exact trans (safe op s) (ih _)

/-- Every operation of the rule is of a certain kind, whatever the table looks like. -/
def Uses {α : Type} (Kind : Op → Prop) : Rule α → Prop
  | done _ => True
  | look next => ∀ s, (next s).Uses Kind
  | act op next => Kind op ∧ next.Uses Kind

/-- The same for something that only the operations of a certain kind keep. -/
theorem Uses.leads {α : Type} {Kind : Op → Prop} {Leads : State → State → Prop} (refl : ∀ s, Leads s s)
    (trans : ∀ {a b c}, Leads a b → Leads b c → Leads a c) (safe : ∀ op, Kind op → ∀ s, Leads s (op.apply s))
    {rule : Rule α} (uses : rule.Uses Kind) (s : State) : Leads s (rule.after s) := by
  unfold after
  induction rule generalizing s with
  | done a => exact refl s
  | look next ih => exact ih s (uses s) s
  | act op next ih => exact trans (safe op uses.1 s) (ih uses.2 _)

end Rule

/-! ## Short names for the operations -/

export Rule (table)

def later (p : Pid) (task : Task) : Rule Unit := Op.later ⟨p, task⟩
def moveCard (source : Zone) (index : Nat) (target : Zone) : Rule Unit := Op.moveCard source index target
def shuffle (zone : Zone) : Rule Unit := Op.shuffle zone
def things (p : Pid) (change : Things → Things) : Rule Unit := Op.things p change
def use (change : Use → Use) : Rule Unit := Op.use change

/-- One of the numbers from 0 to `count - 1`, by chance. -/
def random (count : Nat) : Rule Nat := do
  let s ← table
  Op.roll
  return pick (s.luck s.drawn) count

end TwistedFables
