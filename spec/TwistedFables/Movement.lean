import TwistedFables.Damage

/-!
# Cells and lanes

> 玩家之間不能重疊。你可以穿過對手。必須移動X格除非移動後會重疊或是到達場地邊緣。
> 同一隊玩家永遠不會出現在同一軌道上。
-/

namespace TwistedFables

/-- How much life the character of `owner` takes from `who` for arriving in its lane.
Nearly always 0. -/
abbrev Toll := (owner who : Pid) → Nat

/-- The way to go, from a lower to a higher cell or back. -/
inductive Side where
  | left
  | right
deriving Repr, DecidableEq

namespace Side

def step (side : Side) (cell : Int) (distance : Nat) : Int :=
  match side with
  | left => cell - distance
  | right => cell + distance

end Side

namespace State

/-- Every opponent in the lane is told, and may take life for it. -/
def arrive (s : State) (toll : Toll) (p : Pid) : State :=
  ((s.opponents p).filter fun q => s.SameLane q p).foldl
    (fun s q => (s.tell [.arrived q p]).loseLife p (toll q p)) s

def OnBoard (s : State) (cell : Int) : Prop := 0 ≤ cell ∧ cell < s.cells

instance (s : State) (cell : Int) : Decidable (s.OnBoard cell) := inferInstanceAs (Decidable (_ ∧ _))

/-- Puts a player on a cell. Nothing happens off the board or when the player is there already. -/
def moveTo (s : State) (toll : Toll) (p : Pid) (cell : Int) : State :=
  if s.OnBoard cell ∧ cell ≠ (s.player p).cell then
    (s.update p fun me => { me with cell := cell.toNat }).arrive toll p
  else s

/-- Whether the way from the cell of `p` to the given one leads past the enemy. A defeated
enemy is no longer on the board. The C engine does not ask about that, which makes a
difference only when somebody moves after the same card has defeated the enemy. No card
does so now, and the comparison would fail with the first one that does. -/
def GoesPast (s : State) (p : Pid) (cell : Int) : Prop :=
  let me := s.player p
  let foe := s.player me.foe
  s.Alive me.foe ∧ me.lane = foe.lane ∧
    ((me.cell < foe.cell ∧ foe.cell < cell) ∨ (cell < foe.cell ∧ foe.cell < me.cell))

instance (s : State) (p : Pid) (cell : Int) : Decidable (s.GoesPast p cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- A player moves by an action or a skill of their own. Characters may care about being
passed, which is never the case when somebody is pushed or pulled. -/
def walkTo (s : State) (toll : Toll) (p : Pid) (cell : Int) (byAction : Bool) : State :=
  let after := s.moveTo toll p cell
  if s.GoesPast p cell then after.tell [.passed p p byAction, .passed (s.player p).foe p byAction]
  else after

/-- Where a move of `distance` cells ends: as far as possible, but on the board and not
on top of somebody. -/
def landing (s : State) (p : Pid) (side : Side) : Nat → Nat
  | 0 => (s.player p).cell
  | distance + 1 =>
    let cell := side.step (s.player p).cell (distance + 1)
    if s.OnBoard cell ∧ ¬ s.Taken p (s.player p).lane cell.toNat then cell.toNat
    else s.landing p side distance

/-- The move action. -/
def moveAction (s : State) (toll : Toll) (p : Pid) (side : Side) (distance : Nat) : State :=
  s.walkTo toll p (s.landing p side distance) true

/-- The direction in which `p` pushes the enemy. -/
def awayFrom (s : State) (p : Pid) : Side :=
  if (s.player p).cell < (s.player (s.player p).foe).cell then .right else .left

/-- The enemy is pushed away, at most to the edge of the board. -/
def knockBack (s : State) (toll : Toll) (p : Pid) (distance : Nat) : State :=
  let foe := (s.player p).foe
  let cell := (s.player foe).cell
  match s.awayFrom p with
  | .left => s.moveTo toll foe ((cell - distance : Nat) : Int)
  | .right => s.moveTo toll foe ((min (s.cells - 1) (cell + distance) : Nat) : Int)

/-! ## What cards ask -/

/-- A card with a range reaches the enemy in the same lane at most that many cells away. -/
def InRange (s : State) (p : Pid) (range : Nat) : Prop :=
  s.SameLane p (s.player p).foe ∧
    (((s.player p).cell : Int) - (s.player (s.player p).foe).cell).natAbs ≤ range

instance (s : State) (p : Pid) (range : Nat) : Decidable (s.InRange p range) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- Whether an effect may put `p` on that cell of a lane. -/
def CanStand (s : State) (p : Pid) (lane : Nat) (cell : Int) : Prop :=
  s.OnBoard cell ∧ ¬ s.Taken p lane cell.toNat

instance (s : State) (p : Pid) (lane : Nat) (cell : Int) : Decidable (s.CanStand p lane cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-! ## Two lanes -/

/-- "The enemy" is the opponent in the same lane, or else another one who is left. -/
def foeOf (s : State) (p : Pid) : Pid :=
  match (s.opponents p).find? fun q => s.SameLane q p with
  | some q => q
  | none => (s.opponents p).headD (s.player p).foe

def face (s : State) : State :=
  { s with player := fun p => if p < s.count then { s.player p with foe := s.foeOf p } else s.player p }

/-- Everybody looks for the enemy and arrives where they stand. -/
def meet (s : State) (toll : Toll) : State :=
  s.pids.foldl (fun s p => if s.Alive p then s.arrive toll p else s) s.face

/-- One player is left on each side. -/
def LastPair (s : State) : Prop := (s.living 0).length = 1 ∧ (s.living 1).length = 1

instance (s : State) : Decidable s.LastPair := inferInstanceAs (Decidable (_ ∧ _))

def otherLane (lane : Nat) : Nat := 1 - lane

/-- Partners change places with each other. Not for the last pair, and only when nobody
would land on an opponent. -/
def CanSwitchLane (s : State) (team : Nat) : Prop :=
  2 < s.count ∧ ¬ s.LastPair ∧
    ∀ p, p < s.count → s.Alive p ∧ (s.player p).team = team →
      ¬ ∃ q, q < s.count ∧ s.Alive q ∧ (s.player q).team ≠ team ∧
        (s.player q).lane = otherLane (s.player p).lane ∧ (s.player q).cell = (s.player p).cell

instance (s : State) (team : Nat) : Decidable (s.CanSwitchLane team) :=
  inferInstanceAs (Decidable (_ ∧ _ ∧ ∀ p, p < s.count → _))

def swapLanes (s : State) (team : Nat) : State :=
  { s with player := fun p =>
      let me := s.player p
      { me with lane := if me.team = team then otherLane me.lane else me.lane } }

def switchLane (s : State) (toll : Toll) (team : Nat) : State := (s.swapLanes team).meet toll

/-- The two teams start with one free cell between them. -/
def startingCell (cells team : Nat) : Nat := if team = 0 then cells / 2 - 1 else cells / 2 + 1

/-- The last two have to meet in one lane: `p` has just lost the partner and goes. -/
def MustRegroup (s : State) (p : Pid) : Prop :=
  p < s.count ∧ s.Alive p ∧ s.LastPair ∧ s.Alive (s.player p).foe ∧ ¬ s.SameLane p (s.player p).foe ∧
    ∃ fallen, s.lastFallen = some fallen ∧ (s.player fallen).team = (s.player p).team

instance (s : State) (p : Pid) : Decidable (s.MustRegroup p) :=
  match h : s.lastFallen with
  | none => .isFalse fun ⟨_, _, _, _, _, _, hf, _⟩ => by simp [h] at hf
  | some fallen =>
    decidable_of_iff (p < s.count ∧ s.Alive p ∧ s.LastPair ∧ s.Alive (s.player p).foe ∧ ¬ s.SameLane p (s.player p).foe ∧ (s.player fallen).team = (s.player p).team) (by simp [MustRegroup, h])

/-- Where the player who changes lanes stands when the enemy is on that very cell: on the
starting cell farther from there, and on their own when both are equally far. -/
def detour (cells team cell : Nat) : Nat :=
  let far (team : Nat) := ((startingCell cells team : Int) - cell).natAbs
  if far 1 < far 0 then startingCell cells 0
  else if far 0 < far 1 then startingCell cells 1
  else startingCell cells team

def joinFoe (s : State) (p : Pid) : State :=
  let foe := s.player (s.player p).foe
  s.update p fun me =>
    { me with
      lane := foe.lane
      cell := if me.cell = foe.cell then detour s.cells me.team me.cell else me.cell }

def regroup (s : State) (toll : Toll) (p : Pid) : State := (s.joinFoe p).meet toll

end TwistedFables.State
