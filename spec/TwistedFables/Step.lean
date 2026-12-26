import TwistedFables.Movement

/-!
# Everything that can happen

A game, seen only through positions, life and defense, is a sequence of these steps.
Cards decide which steps come and when. That is outside of this specification, and so
are the numbers that a character puts into a step: the reduction of damage, the toll,
new limits and being untouchable. What is proven holds for all of them.
-/

namespace TwistedFables

inductive Step where
  | loseLife (p : Pid) (amount : Nat)
  | takeDamage (source target : Pid) (amount reduction : Nat)
  | heal (p : Pid) (amount : Nat)
  | gainDefense (p : Pid) (amount : Nat)
  | cleanUp (p : Pid)
  | setLimits (p : Pid) (maxLife maxDefense : Nat)
  | setUntouchable (p : Pid) (untouchable : Bool)
  /-- The move action. -/
  | move (p : Pid) (side : Side) (distance : Nat)
  /-- A skill moves its own player to a cell of the player's choice. -/
  | glide (p : Pid) (cell : Int)
  /-- An effect puts a player on a cell, for example beside the enemy. -/
  | place (p : Pid) (cell : Int)
  | knockBack (p : Pid) (distance : Nat)
  | switchLane (team : Nat)
  | regroup (p : Pid)
  | face
deriving Repr

namespace State

/-- When a step may happen. An effect that puts a player on a cell has to offer only free
cells; the move action and being knocked back look after that by themselves. -/
def Allowed (s : State) : Step → Prop
  | .loseLife p _ | .heal p _ | .gainDefense p _ | .cleanUp p | .setUntouchable p _ => p < s.count
  | .takeDamage source target _ _ => source < s.count ∧ target < s.count
  | .setLimits p maxLife maxDefense =>
    p < s.count ∧ 0 < maxLife ∧ (s.player p).defense ≤ maxDefense
  | .move p _ _ => p < s.count ∧ s.Alive p
  | .glide p cell | .place p cell =>
    p < s.count ∧ (s.OnBoard cell → ¬ s.Taken p (s.player p).lane cell.toNat)
  | .knockBack p _ => p < s.count ∧ s.Alive p ∧ s.SameLane p (s.player p).foe
  | .switchLane team => s.CanSwitchLane team
  | .regroup p => s.MustRegroup p
  | .face => True

instance (s : State) (step : Step) : Decidable (s.Allowed step) := by
  cases step <;> unfold Allowed <;> infer_instance

def run (s : State) (toll : Toll) : Step → State
  | .loseLife p amount => s.loseLife p amount
  | .takeDamage source target amount reduction => s.takeDamage source target amount reduction
  | .heal p amount => s.heal p amount
  | .gainDefense p amount => s.gainDefense p amount
  | .cleanUp p => s.cleanUp p
  | .setLimits p maxLife maxDefense => s.setLimits p maxLife maxDefense
  | .setUntouchable p untouchable => s.setUntouchable p untouchable
  | .move p side distance => s.moveAction toll p side distance
  | .glide p cell => s.walkTo toll p cell false
  | .place p cell => s.moveTo toll p cell
  | .knockBack p distance => s.knockBack toll p distance
  | .switchLane team => s.switchLane toll team
  | .regroup p => s.regroup toll p
  | .face => s.face

/-- One step, with a new list of what characters are told. -/
def apply (s : State) (toll : Toll) (step : Step) : State := { s with told := [] }.run toll step

/-- What a character brings into the game. -/
structure Limits where
  life : Nat
  defense : Nat
  gate : Nat
deriving Inhabited

/-- The start of a duel, or of a game of two teams with two players each. -/
def newGame (count : Nat) (limits : Pid → Limits) : State :=
  let cells := if count = 2 then 9 else 11
  { count, cells, winner := none, lastFallen := none, told := []
    player := fun p =>
      { team := p % 2, lane := p / 2, cell := startingCell cells (p % 2), foe := p / 2 * 2 + (1 - p % 2)
        life := (limits p).life, maxLife := (limits p).life
        defense := 0, maxDefense := (limits p).defense, gate := (limits p).gate
        ultimateTaken := false, untouchable := false } }

/-- The states that a game can come to, whatever the cards and characters do. -/
inductive Reachable : State → Prop
  | start (count : Nat) (limits : Pid → Limits) (size : count = 2 ∨ count = 4)
      (healthy : ∀ p, 0 < (limits p).life) : Reachable (newGame count limits)
  | step {s : State} (toll : Toll) (step : Step) (before : Reachable s) (allowed : s.Allowed step) :
      Reachable (s.apply toll step)

end State
end TwistedFables
