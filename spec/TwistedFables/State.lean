/-!
# What the rules of movement and damage talk about

Only the part of a game that these rules need: where everybody stands, and their
life and defense. Cards, energy and tokens are not here. Players, cells and lanes
count from 0, like in the C engine.
-/

namespace TwistedFables

abbrev Pid := Nat

structure Player where
  team : Nat
  lane : Nat
  cell : Nat
  /-- The opponent that cards mean by "the enemy". -/
  foe : Pid
  life : Nat
  maxLife : Nat
  defense : Nat
  maxDefense : Nat
  /-- An ultimate card comes when life first falls to this value or below. -/
  gate : Nat
  ultimateTaken : Bool
  /-- An effect that is in force: neither takes damage nor loses life. -/
  untouchable : Bool
deriving Repr, DecidableEq, Inhabited

/-- The moments at which the engine lets a character do something of its own. -/
inductive Notice where
  /-- `who` has just come to stand somewhere in the lane of `owner`. -/
  | arrived (owner who : Pid)
  /-- `mover` went past `owner`, or `owner` is the one who went past. -/
  | passed (owner mover : Pid) (byAction : Bool)
  | hurt (who source : Pid) (lost : Nat)
  | defeated (who : Pid)
  | enemyDefeated (owner who : Pid)
deriving Repr, DecidableEq

structure State where
  /-- How many players: 0 to `count - 1`. -/
  count : Nat
  /-- The length of the board. -/
  cells : Nat
  player : Pid → Player
  /-- The winning team, once the game is over. -/
  winner : Option Nat
  /-- Who was defeated last while the game went on. -/
  lastFallen : Option Pid
  /-- What characters were told during the current step, in order. -/
  told : List Notice

namespace State

def Alive (s : State) (p : Pid) : Prop := 0 < (s.player p).life

instance (s : State) (p : Pid) : Decidable (s.Alive p) := inferInstanceAs (Decidable (0 < _))

def SameLane (s : State) (p q : Pid) : Prop := (s.player p).lane = (s.player q).lane

instance (s : State) (p q : Pid) : Decidable (s.SameLane p q) := inferInstanceAs (Decidable (_ = _))

def update (s : State) (p : Pid) (change : Player → Player) : State :=
  { s with player := fun q => if q = p then change (s.player q) else s.player q }

def tell (s : State) (notices : List Notice) : State := { s with told := s.told ++ notices }

def pids (s : State) : List Pid := List.range s.count

/-- The living players of a team. -/
def living (s : State) (team : Nat) : List Pid :=
  s.pids.filter fun p => (s.player p).team = team ∧ s.Alive p

/-- The opponents of a player who are still in the game. -/
def opponents (s : State) (p : Pid) : List Pid :=
  s.pids.filter fun q => (s.player q).team ≠ (s.player p).team ∧ s.Alive q

/-- Whether somebody other than `p` who is still in the game stands on that cell. -/
def Taken (s : State) (p : Pid) (lane cell : Nat) : Prop :=
  ∃ q, q < s.count ∧ q ≠ p ∧ s.Alive q ∧ (s.player q).lane = lane ∧ (s.player q).cell = cell

instance (s : State) (p : Pid) (lane cell : Nat) : Decidable (s.Taken p lane cell) :=
  inferInstanceAs (Decidable (∃ q, q < s.count ∧ _))

/-- Everybody who is still in the game belongs to this team. -/
def OnlyTeamLeft (s : State) (team : Nat) : Prop :=
  ∀ p, p < s.count → s.Alive p → (s.player p).team = team

instance (s : State) (team : Nat) : Decidable (s.OnlyTeamLeft team) :=
  inferInstanceAs (Decidable (∀ p, p < s.count → _))

end State
end TwistedFables
