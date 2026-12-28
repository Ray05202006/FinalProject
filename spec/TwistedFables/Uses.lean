import TwistedFables.Characters.RedHood
import TwistedFables.Characters.SnowWhite
import TwistedFables.Characters.SleepingBeauty
import TwistedFables.Characters.Alice
import TwistedFables.Characters.Mulan
import TwistedFables.Characters.Kaguya
import TwistedFables.Characters.Mermaid
import TwistedFables.Characters.MatchGirl
import TwistedFables.Characters.Dorothy
import TwistedFables.Characters.Scheherazade

/-!
# Actions, skills and ultimates

攻擊: 射程1、傷害X. 防禦: 獲得X點防禦. 移動: 向任意方向移動X格. Each of the three earns X points of
energy, and X is the sum of the basic cards. A skill goes with one basic card and earns none.
-/

namespace TwistedFables
open State

/-! ## What the characters do at each moment -/

def beforeUse (p : Pid) : Rule Unit := do
  match ((← table).player p).character with
  | .redHood => RedHood.beforeUse p
  | .sleepingBeauty => SleepingBeauty.beforeUse p
  | .mulan => Mulan.beforeUse p
  | .matchGirl => MatchGirl.beforeUse p
  | _ => pure ()

def afterUse (p : Pid) : Rule Unit := do
  match ((← table).player p).character with
  | .snowWhite => SnowWhite.afterUse p
  | .sleepingBeauty => SleepingBeauty.afterUse p
  | .mermaid => Mermaid.afterUse p
  | .dorothy => Dorothy.afterUse p
  | .scheherazade => Scheherazade.afterUse p
  | _ => pure ()

def skill (p : Pid) : Rule Unit := do
  let s ← table
  match (s.player p).character with
  | .redHood => RedHood.skill p s.use
  | .snowWhite => SnowWhite.skill p s.use
  | .sleepingBeauty => SleepingBeauty.skill p s.use
  | .alice => Alice.skill p s.use
  | .mulan => Mulan.skill p s.use
  | .kaguya => Kaguya.skill p s.use
  | .mermaid => Mermaid.skill p s.use
  | .matchGirl => MatchGirl.skill p s.use
  | .dorothy => Dorothy.skill p s.use
  | .scheherazade => Scheherazade.skill p s.use

/-- Dorothy's three ask first how many tokens to spend. The mermaid's never come to her hand. -/
def ultimate (p : Pid) (card : Card) : Rule Unit := do
  match card with
  | .ultimate .redHood n => RedHood.ultimate p n
  | .ultimate .snowWhite n => SnowWhite.ultimate p n
  | .ultimate .sleepingBeauty n => SleepingBeauty.ultimate p n
  | .ultimate .alice n => Alice.ultimate p n
  | .ultimate .mulan n => Mulan.ultimate p n
  | .ultimate .kaguya n => Kaguya.ultimate p n
  | .ultimate .matchGirl n => MatchGirl.ultimate p n
  | .ultimate .dorothy _ => later p (.spendCombo card)
  | .ultimate .scheherazade _ => Scheherazade.ultimate p card
  | _ => pure ()
  Op.previous fun u => { u with kind := .none }

/-! ## Carrying out -/

/-- Carries out the use, without cards: first what a player may add to it, then the effect. -/
def carryOut (p : Pid) : Rule Unit := do
  use fun u => { u with dealt := 0, awaken := 0, rangeBonus := 0, bonus := 0 }
  beforeUse p
  later p (if (← table).use.kind = .skill then .resolveSkill else .resolveAction)
  later p .useDone

def useDone (p : Pid) : Rule Unit := do
  afterUse p
  let u := (← table).use
  Op.previous fun _ => u

/-- Sleeping Beauty awake: 你不能透過防禦行動獲得防禦值. Nobody is asked which way to move when both
are blocked. -/
def resolveAction (p : Pid) : Rule Unit := do
  let s ← table
  gain p .energy s.use.energy
  match s.use.slot with
  | .attack => strike p (s.attackRange p) (s.use.o + s.use.bonus)
  | .defense => unless (s.things p).awake do gainDefense p s.use.o
  | .move =>
    let cells := s.use.o + s.use.bonus
    if 0 < cells ∧ ¬ s.Blocked p cells then later p (.moveDirection cells)

/-- 懲戒時刻 is used up by a defense card that is played as an attack card. -/
def noteJudged (p : Pid) (card : Option Card) (slot : Slot) : Rule Unit := do
  if card.any Kaguya.isDefense ∧ slot = .attack then things p fun t => { t with judged := true }

/-- Uses the skill at an index of the hand. `paid` is where the basic card lies, if one goes with it. -/
def beginSkill (p : Pid) (index : Nat) (paid : Option Nat) (o : Nat) : Rule Unit := do
  let s ← table
  let card := ((s.hand p)[index]?).getD .unknown
  let basic := paid.bind fun i => (s.hand p)[i]?
  use fun _ => { kind := .skill, player := p, slot := card.slot, card, paid := basic, level := card.level, o }
  Op.acted
  noteJudged p basic card.slot
  playFromHand p index
  if let some i := paid then playFromHand p (if index < i then i - 1 else i)
  carryOut p

/-! ## Whether a skill can be used -/

/-- Whether a basic card in the hand, or life in its place, can go with the skill so that it reaches
the enemy. -/
def State.CanPayBasic (s : State) (p : Pid) (index : Nat) : Prop :=
  match (s.hand p)[index]? with
  | none => False
  | some card =>
    (∃ i ∈ List.range (s.hand p).length, i ≠ index ∧
      (((s.hand p)[i]?).bind fun basic => s.basicValue p basic card.slot).any fun o => s.SkillReaches p index o) ∨
    ∃ level ∈ [1, 2, 3], s.CanBleed p level ∧ s.SkillReaches p index level

instance (s : State) (p : Pid) (index : Nat) : Decidable (s.CanPayBasic p index) := by
  unfold State.CanPayBasic; split <;> infer_instance

def State.CanPay (s : State) (p : Pid) (index : Nat) : Prop :=
  s.CanPayBasic p index ∨ (s.CanSkipBasic p ∧ s.SkillReaches p index 0)

instance (s : State) (p : Pid) (index : Nat) : Decidable (s.CanPay p index) :=
  inferInstanceAs (Decidable (_ ∨ _))

/-- Players use only skills of their own. The awakened mermaid has no skill cards any more. -/
def State.CanUseSkill (s : State) (p : Pid) (index : Nat) : Prop :=
  ((s.hand p)[index]?).any (fun card => card.isSkill ∧ card.BelongsTo (s.player p).character) ∧
    ¬ s.Awakened p ∧ s.CanPay p index

instance (s : State) (p : Pid) (index : Nat) : Decidable (s.CanUseSkill p index) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- 系統入侵 repeats an action, an attack skill or a move skill that would still reach the enemy. -/
def State.CanRepeat (s : State) (p : Pid) : Prop :=
  match s.previous.kind with
  | .action => s.previous.slot = .attack → s.InRange p (s.attackRange p)
  | .skill => s.previous.slot ≠ .defense ∧ s.Reaches p s.previous.card (s.hand p) s.previous.o
  | _ => False

instance (s : State) (p : Pid) : Decidable (s.CanRepeat p) := by
  unfold State.CanRepeat; split <;> infer_instance

def State.CanUseUltimate (s : State) (p : Pid) (card : Card) : Prop :=
  card.isUltimate ∧ card.BelongsTo (s.player p).character ∧
    (∀ range ∈ card.range 0, s.InRange p range) ∧
    match card with
    | .ultimate .redHood 2 => s.CanRepeat p
    | .ultimate .alice n => Alice.canUseUltimate s p n
    | .ultimate .dorothy _ => Dorothy.canUseUltimate s p
    | _ => True

instance (s : State) (p : Pid) (card : Card) : Decidable (s.CanUseUltimate p card) := by
  unfold State.CanUseUltimate
  refine @instDecidableAnd _ _ _ (@instDecidableAnd _ _ _ (@instDecidableAnd _ _ ?_ ?_))
  · cases h : card.range 0 with
    | none => exact .isTrue (by simp)
    | some r => exact decidable_of_iff (s.InRange p r) (by simp)
  · split <;> infer_instance

end TwistedFables
