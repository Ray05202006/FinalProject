import TwistedFables.Game

/-!
# From one operation to a whole game

What every operation of `Op` keeps holds in every state of every game, because rules consist of
nothing but operations. The proofs about whole games all go through here, and that is why no card
has to be mentioned in them.
-/

namespace TwistedFables
open State

/-- The game goes on from one state to another in any number of steps and decisions. -/
inductive Follows : State → State → Prop
  | refl (s : State) : Follows s s
  | advance {s t : State} (before : Follows s t) (moves : ¬ t.Waits) : Follows s t.advance
  | answer {s t : State} (before : Follows s t) (waits : t.Waits) (goesOn : ¬ t.isOver) (value : Int)
      (offered : value ∈ t.offered) : Follows s (t.answer value)

theorem Reachable.follows {setup : Setup} {luck : Nat → Nat} {s t : State} (before : Reachable setup luck s)
    (h : Follows s t) : Reachable setup luck t := by
  induction h with
  | refl => exact before
  | advance _ moves ih => exact .advance ih moves
  | answer _ waits goesOn value offered ih => exact .answer ih waits goesOn value offered

theorem Reachable.fromStart {setup : Setup} {luck : Nat → Nat} {s : State} (h : Reachable setup luck s) :
    Follows (setup.newGame luck) s := by
  induction h with
  | start => exact .refl _
  | advance _ moves ih => exact .advance ih moves
  | answer _ waits goesOn value offered ih => exact .answer ih waits goesOn value offered

/-- Something that every operation keeps, whatever is on the agenda. -/
structure Invariant (Holds : State → Prop) : Prop where
  op : ∀ (op : Op) (s : State), Holds s → Holds (op.apply s)
  agenda : ∀ (s : State) (agenda coming : List Step), Holds s → Holds { s with agenda, coming }

/-- Something that relates the table before and after every operation. -/
structure Law (Leads : State → State → Prop) : Prop where
  refl : ∀ s, Leads s s
  trans : ∀ {a b c}, Leads a b → Leads b c → Leads a c
  op : ∀ (op : Op) (s : State), Leads s (op.apply s)
  agenda : ∀ (s : State) (agenda coming : List Step), Leads s { s with agenda, coming }

namespace Law
variable {Leads : State → State → Prop} (law : Law Leads)
include law

theorem rule {α : Type} (rule : Rule α) (s : State) : Leads s (rule.after s) :=
  rule.leads law.refl law.trans law.op s

theorem carry (s : State) (rest : List Step) (rule : Rule Unit) : Leads s (s.carry rest rule) :=
  law.trans (law.agenda s rest []) (law.trans (law.rule rule _) (law.agenda _ _ _))

theorem advance (s : State) : Leads s s.advance := by
  unfold State.advance
  split
  · exact law.agenda s _ s.coming
  · split
    · exact law.carry ..
    · split
      · exact law.carry ..
      · split
        · exact law.carry ..
        · split
          · exact law.agenda s _ s.coming
          · exact law.carry ..

theorem answer (s : State) (value : Int) : Leads s (s.answer value) := by
  unfold State.answer
  split
  · exact law.refl s
  · exact law.carry ..

/-- However the game goes on. -/
theorem follows {s t : State} (h : Follows s t) : Leads s t := by
  induction h with
  | refl => exact law.refl _
  | advance _ _ ih => exact law.trans ih (law.advance _)
  | answer _ _ _ value _ ih => exact law.trans ih (law.answer _ value)

end Law

namespace Invariant
variable {Holds : State → Prop} (inv : Invariant Holds)
include inv

/-- An invariant is a law about the state before and the state after. -/
theorem law : Law fun s t => Holds s → Holds t :=
  ⟨fun _ h => h, fun f g h => g (f h), inv.op, inv.agenda⟩

theorem rule {α : Type} (rule : Rule α) {s : State} (h : Holds s) : Holds (rule.after s) := inv.law.rule rule s h

/-- What holds when the cards have been dealt holds in every state of every game. -/
theorem always {setup : Setup} {luck : Nat → Nat} (start : Holds (setup.table luck)) {s : State}
    (h : Reachable setup luck s) : Holds s :=
  inv.law.follows h.fromStart (inv.law.carry _ _ _ start)

end Invariant
end TwistedFables
