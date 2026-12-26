import TwistedFables.State

/-!
# Life, defense and damage

> 當對手受到"傷害"時會先消耗防禦值，如果防禦值為0則會消耗生命值。
> "失去"生命時則直接消耗生命值。恢復生命時不會超過其生命值上限。
-/

namespace TwistedFables.State

/-- The team that has won: the first team that still has a player, if nobody of
another team is left. -/
def lastTeam (s : State) : Option Nat :=
  match s.pids.filter fun p => s.Alive p with
  | [] => none
  | p :: _ => if s.OnlyTeamLeft (s.player p).team then some (s.player p).team else none

/-- What follows when the life of a player has just reached 0. -/
def defeat (s : State) (p : Pid) : State :=
  match s.lastTeam with
  | some team => { s with winner := some team }
  | none =>
    { s with lastFallen := some p }.tell (.defeated p :: (s.opponents p).map (.enemyDefeated · p))

/-- "Losing" life goes past the defense. -/
def loseLife (s : State) (p : Pid) (amount : Nat) : State :=
  let me := s.player p
  if me.untouchable ∨ amount = 0 ∨ me.life = 0 ∨ s.winner.isSome then s
  else if me.life ≤ amount then
    (s.update p fun me => { me with life := 0 }).defeat p
  else
    s.update p fun me =>
      { me with
        life := me.life - amount
        ultimateTaken := me.ultimateTaken || decide (me.life - amount ≤ me.gate) }

/-- The damage that really arrives. `reduction` is what the character of the target takes
off by its own effects, which only work against enemies. -/
def hit (s : State) (source target : Pid) (amount reduction : Nat) : Nat :=
  if (s.player target).untouchable then 0
  else if (s.player source).team = (s.player target).team then amount
  else amount - reduction

/-- Damage takes away defense first and life for the rest. -/
def takeDamage (s : State) (source target : Pid) (amount reduction : Nat) : State :=
  let me := s.player target
  let hit := s.hit source target amount reduction
  let absorbed := min hit me.defense
  let after := (s.update target fun me => { me with defense := me.defense - absorbed }).loseLife
    target (hit - absorbed)
  let lost := me.life - (after.player target).life
  if 0 < lost ∧ after.winner = none then after.tell [.hurt target source lost] else after

/-- Only for somebody who is still in the game. -/
def heal (s : State) (p : Pid) (amount : Nat) : State :=
  if s.Alive p then s.update p fun me => { me with life := min me.maxLife (me.life + amount) } else s

def gainDefense (s : State) (p : Pid) (amount : Nat) : State :=
  s.update p fun me => { me with defense := min me.maxDefense (me.defense + amount) }

/-- At the start of a turn the defense goes back to 0. -/
def cleanUp (s : State) (p : Pid) : State := s.update p fun me => { me with defense := 0 }

/-- An effect of a character that sets new limits. Life above the limit is gone. -/
def setLimits (s : State) (p : Pid) (maxLife maxDefense : Nat) : State :=
  s.update p fun me => { me with maxLife, maxDefense, life := min me.life maxLife }

def setUntouchable (s : State) (p : Pid) (untouchable : Bool) : State :=
  s.update p fun me => { me with untouchable }

end TwistedFables.State
