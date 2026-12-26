import Lean
import TwistedFables.Game

/-!
# What a rule puts on the agenda

`rule.Plans Kind` says that every step that the rule plans is of a certain kind, whatever the table
looks like. The tactic `plans` finds the proof by reading the rule, so that nobody has to write one
for a card.
-/

namespace TwistedFables
open State

/-- An operation that plans nothing, or something of a certain kind. To begin a turn counts like planning
its clean-up, and to pass on to the next seat like planning a turn, so that only the steps of a turn
may do that. -/
def Planned (Kind : Task → Prop) : Op → Prop
  | .later step => Kind step.task
  | .startTurn _ => Kind .cleanUp
  | .nextSeat => Kind .startTurn
  | _ => True

namespace Rule
variable {α β : Type} {Kind : Task → Prop}

abbrev Plans (Kind : Task → Prop) (rule : Rule α) : Prop := rule.Uses (Planned Kind)

theorem Uses.bind {Kind : Op → Prop} {rule : Rule α} {f : α → Rule β} (first : rule.Uses Kind)
    (then_ : ∀ a, (f a).Uses Kind) : (rule >>= f).Uses Kind := by
  show (rule.bind f).Uses Kind
  induction rule with
  | done a => exact then_ a
  | look next ih => exact fun s => ih s (first s)
  | act op next ih => exact ⟨first.1, ih first.2⟩

theorem Uses.pure {Kind : Op → Prop} (a : α) : (pure a : Rule α).Uses Kind := trivial

theorem Uses.table {Kind : Op → Prop} : table.Uses Kind := fun _ => trivial

theorem Uses.forM {Kind : Op → Prop} {f : β → Rule Unit} (each : ∀ b, (f b).Uses Kind) (list : List β) :
    (list.forM f).Uses Kind := by
  induction list with
  | nil => trivial
  | cons b rest ih => exact Uses.bind (each b) fun _ => ih

theorem Uses.mono {Kind Kind' : Op → Prop} {rule : Rule α} (h : rule.Uses Kind) (weaker : ∀ op, Kind op → Kind' op) :
    rule.Uses Kind' := by
  induction rule with
  | done a => trivial
  | look next ih => exact fun s => ih s (h s)
  | act op next ih => exact ⟨weaker op h.1, ih h.2⟩

theorem Plans.mono {Kind Kind' : Task → Prop} {rule : Rule α} (h : rule.Plans Kind)
    (weaker : ∀ task, Kind task → Kind' task) : rule.Plans Kind' :=
  Uses.mono h fun op => by cases op <;> first | exact weaker _ | exact id

theorem later_plans (p : Pid) (task : Task) (h : Kind task) : (later p task).Plans Kind := ⟨h, trivial⟩

end Rule

open Rule

theorem Rule.Uses.op {Kind : Op → Prop} {op : Op} (h : Kind op) : (act op (done ())).Uses Kind := ⟨h, trivial⟩

theorem Rule.op_plans {Kind : Task → Prop} {op : Op} (h : Planned Kind op) : (act op (done ())).Plans Kind :=
  ⟨h, trivial⟩

open Lean Meta Elab Tactic in
/-- Looks up what the first rule in the goal is made of. -/
elab "open_rule" : tactic => withMainContext <| withDefault do
  let type ← instantiateMVars (← getMainTarget)
  let .const name _ := type.appArg!.getAppFn | throwError "no rule"
  if !(`TwistedFables).isPrefixOf name || (`TwistedFables.Rule).isPrefixOf name || (← isMatcher name) then
    throwError "no rule"
  let some rule ← unfoldDefinition? type.appArg! | throwError "no definition"
  replaceMainGoal [← (← getMainGoal).change (.app type.appFn! rule.headBeta)]

theorem beginning_plans {Kind : Task → Prop} (h : Kind .cleanUp) (p : Pid) :
    (act (.startTurn p) (done ())).Plans Kind := ⟨h, trivial⟩

theorem passing_plans {Kind : Task → Prop} (h : Kind .startTurn) : (act .nextSeat (done ())).Plans Kind := ⟨h, trivial⟩

/-- One step on the way through a rule. The building blocks below add themselves. -/
syntax "plan_step" : tactic

/-- Follows a rule from its first line to the last. What remains are the steps that it plans. -/
macro "follow" : tactic => `(tactic| repeat' plan_step)

macro_rules | `(tactic| plan_step) => `(tactic| with_reducible first
  | exact Uses.pure _
  | exact Uses.table
  | refine Uses.bind ?_ fun _ => ?_
  | refine Uses.forM (fun _ => ?_) _
  | refine later_plans _ _ ?_
  | (refine op_plans ?_; with_unfolding_all exact trivial)
  | refine beginning_plans ?_ _
  | refine passing_plans ?_
  | assumption
  | split
  | dsimp only
  | open_rule)

/-- The same for any other property of operations that is true by definition. -/
macro "follow_ops" : tactic => `(tactic| repeat' (with_reducible first
  | exact Uses.pure _
  | exact Uses.table
  | refine Uses.bind ?_ fun _ => ?_
  | refine Uses.forM (fun _ => ?_) _
  | (refine Uses.op ?_; with_unfolding_all exact trivial)
  | split
  | dsimp only
  | open_rule))

/-! ## The building blocks

Losing life plans at most that somebody takes an ultimate, and therefore so does everything that
may cost life: discarding, moving, meeting somebody. -/

section
variable {Kind : Task → Prop}

theorem moveCard_plans (a b : Zone) (i : Nat) : (moveCard a i b).Plans Kind := ⟨trivial, trivial⟩
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact moveCard_plans ..)
theorem shuffle_plans (a : Zone) : (shuffle a).Plans Kind := ⟨trivial, trivial⟩
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact shuffle_plans ..)
theorem things_plans (p : Pid) (f : Things → Things) : (things p f).Plans Kind := ⟨trivial, trivial⟩
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact things_plans ..)
theorem use_plans (f : Use → Use) : (use f).Plans Kind := ⟨trivial, trivial⟩
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact use_plans ..)
theorem random_plans (n : Nat) : (random n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact random_plans ..)
theorem takeTop_plans (a b : Zone) : (takeTop a b).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact takeTop_plans ..)
theorem moveAll_plans (a b : Zone) : (moveAll a b).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact moveAll_plans ..)
theorem collect_plans (w : Card → Bool) (a b : Zone) : (collect w a b).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact collect_plans ..)
theorem confiscate_plans (p : Pid) (card : Card) (z : Zone) : (confiscate p card z).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact confiscate_plans ..)
theorem setCount_plans (p : Pid) (c : Counter) (n : Nat) : (setCount p c n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact setCount_plans ..)
theorem gain_plans (p : Pid) (c : Counter) (n : Nat) : (gain p c n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact gain_plans ..)
theorem spend_plans (p : Pid) (c : Counter) (n : Nat) : (spend p c n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact spend_plans ..)
theorem gainDefense_plans (p : Pid) (n : Nat) : (gainDefense p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact gainDefense_plans ..)
theorem heal_plans (p : Pid) (n : Nat) : (heal p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact heal_plans ..)
theorem fall_plans (p : Pid) : (fall p).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact fall_plans ..)
theorem readyDeck_plans (p : Pid) : (readyDeck p).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact readyDeck_plans ..)
theorem draw_plans (p : Pid) (n : Nat) : (draw p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact draw_plans ..)
theorem playFromHand_plans (p : Pid) (i : Nat) : (playFromHand p i).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact playFromHand_plans ..)
theorem makeLasting_plans (p : Pid) : (makeLasting p).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact makeLasting_plans ..)
theorem didSomethingElse_plans : didSomethingElse.Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact didSomethingElse_plans)
theorem remove_plans (p : Pid) (v : Int) : (remove p v).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible exact remove_plans ..)

variable (ultimate : Kind .takeUltimate)
include ultimate

theorem loseLife_plans (p : Pid) (n : Nat) : (loseLife p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine loseLife_plans ?_ ..)
theorem discard_plans (p : Pid) (z : Zone) (i : Nat) : (discard p z i).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine discard_plans ?_ ..)
theorem discardTop_plans (p : Pid) (z : Zone) : (discardTop p z).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine discardTop_plans ?_ ..)
theorem discardAll_plans (p : Pid) (z : Zone) : (discardAll p z).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine discardAll_plans ?_ ..)
theorem mill_plans (p : Pid) (n : Nat) : (mill p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine mill_plans ?_ ..)
theorem arrive_plans (p : Pid) : (arrive p).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine arrive_plans ?_ ..)
theorem place_plans (p : Pid) (cell : Int) : (place p cell).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine place_plans ?_ ..)
theorem knockBack_plans (p : Pid) (n : Nat) : (knockBack p n).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine knockBack_plans ?_ ..)
theorem meet_plans : meet.Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine meet_plans ?_)
theorem switchLane_plans (t : Fin 2) : (switchLane t).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine switchLane_plans ?_ ..)
theorem regroup_plans (p : Pid) : (regroup p).Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine regroup_plans ?_ ..)
theorem settle_plans : settle.Plans Kind := by follow
macro_rules | `(tactic| plan_step) => `(tactic| with_reducible refine settle_plans ?_)

end

end TwistedFables
