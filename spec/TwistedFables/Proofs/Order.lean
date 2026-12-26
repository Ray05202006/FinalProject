import TwistedFables.Proofs.Plans

/-!
# Every step plans only smaller ones

`rank` puts the steps into an order, and a step plans only steps that come before it. That is why the
agenda never grows for ever, and it is also why no card can plan a turn or a menu.
-/

namespace TwistedFables
open State Rule

/-- How much can still come of a step. A new step needs a place here. -/
def Task.rank : Task → Nat
  -- nothing, or somebody loses life
  | .takeUltimate => 0
  | .mulligan | .chooseIdentity | .become _ | .knockBack _ | .drift | .stepBeside | .moveEnemy _ | .glide _ _
  | .placeTentacle | .placeToken _ _ | .applyEffect _ _ | .bloodGift _ | .wakeUp | .spendAwaken | .spendKi | .switchSide
  | .hood | .kiGuard | .overload | .sense | .storeCard _ | .boost | .recycleMatches _ _ | .curse | .packUltimate
  | .eraseSupply _ | .relicRemove _ | .relicRecall _ | .seek _ | .rideTentacle _ | .moveTentacle _ _
  | .discardAtEdge | .redraw | .purge | .openingHand _ | .draw _ | .pushBack _ | .pull _ | .usePoison | .switchLane
  | .discard _ | .buryPoison _ | .brew _ | .showCard _ _ | .sendCard _ | .keepRevealed _ _ | .stackRevealed _
  | .retell _ | .trim _ | .sell _ _ | .swapBasic _ _ | .flipToken _ _ => 1
  -- several small steps
  | .devour _ | .gainBasic _ _ | .moveToken _ | .pickTentacle _ _ | .moveDirection _ | .kiDraw _ | .tradeLife _
  | .handOutPoison _ | .execute _ | .tide _ | .retaliate => 2
  | .copyShown | .removeBasic _ _ _ | .tentacleFuel | .takeDamage _ | .useMorph | .buy => 3
  | .damage _ _ => 4
  | .strike _ _ | .aliceStrike | .hurtSelf _ | .pullBeside _ | .spendCombo _ => 5
  | .useDone => 6
  -- actions, skills and ultimates
  | .resolveAction | .resolveSkill => 7
  | .useAgain => 8
  | .payBasic _ | .playBasic _ | .resolveUltimate _ => 9
  | .combo _ | .chooseUltimate => 10
  | .chooseSkill | .useRelic _ => 11
  | .pickRelic => 12
  -- the turn
  | .cleanUp => 20
  | .menu => 21
  | .startTurn => 22
  | .nextTurn => 23
  | .afterDraw => 24
  | .drawPhase => 25
  | .endTurn => 26
  | .focus => 27

/-- How often a step can repeat itself. -/
def Task.size : Task → Nat
  | .discard n | .buryPoison n | .brew n | .showCard n _ | .sendCard n | .keepRevealed _ n | .stackRevealed n
  | .retell n | .trim n | .sell n _ | .swapBasic n _ | .flipToken n _ | .devour n | .gainBasic _ n | .moveToken n
  | .removeBasic _ n _ => n
  | _ => 0

/-- `a` is smaller than `b`. -/
def Task.Below (b a : Task) : Prop := a.rank < b.rank ∨ (a.rank = b.rank ∧ a.size < b.size)

/-- Closes a goal that says that one step is smaller than another. -/
macro "below" : tactic => `(tactic| first
  | exact .inl (by simp only [Task.rank]; omega)
  | exact .inr ⟨rfl, by simp only [Task.size]; omega⟩)

set_option maxHeartbeats 0 in
/-- What happens by itself plans only smaller steps. -/
theorem perform_plans (p : Pid) (task : Task) : (perform p task).Plans (Task.Below task) := by
  cases task <;> dsimp only [perform] <;> follow <;> below

/-- Decisions that can come again with more to do, as long as the player does not stop with 0. -/
def Task.goesOn : Task → Bool
  | .playBasic _ | .execute _ | .retaliate => true
  | _ => false

set_option maxHeartbeats 0 in
/-- Every other decision plans only smaller steps, whatever is chosen. -/
theorem choose_plans (p : Pid) (task : Task) (value : Int) (notMenu : task ≠ .menu) (stops : task.goesOn → value = 0) :
    (choose p task value).Plans (Task.Below task) := by
  cases task
  case menu => contradiction
  case playBasic | execute | retaliate => rw [stops rfl]; dsimp only [choose]; follow <;> below
  all_goals
    clear stops notMenu
    dsimp only [choose]
    follow
    all_goals below

theorem leaveOut_plans (step : Step) (Kind : Task → Prop) : (leaveOut step).Plans Kind := by follow

theorem below_wf : WellFounded fun a b : Task => b.Below a := by
  refine Subrelation.wf (r := InvImage (Prod.Lex (· < ·) (· < ·)) fun t : Task => (t.rank, t.size)) ?_
    (InvImage.wf _ (Prod.lex Nat.lt_wfRel Nat.lt_wfRel).wf)
  intro a b h
  rcases h with h | ⟨h, k⟩
  · exact .left _ _ h
  · show Prod.Lex _ _ (a.rank, a.size) (b.rank, b.size)
    rw [h]; exact .right _ k

end TwistedFables
