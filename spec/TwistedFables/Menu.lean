import TwistedFables.Turn

/-!
# 行動階段

你可以在這個階段進行任意次數的以下行動（專注除外）.
-/

namespace TwistedFables
open State

/-- The numbers of the menu. -/
inductive Action where
  | focus | attack | defend | move | skill | ultimate | buy | morph | character | poison | endTurn | relic | switchLane
deriving Repr, DecidableEq

def Action.all : List Action :=
  [.focus, .attack, .defend, .move, .skill, .ultimate, .buy, .morph, .character, .poison, .endTurn, .relic, .switchLane]

def Action.of (value : Int) : Option Action := if value < 0 then none else Action.all[value.toNat]?

def Action.slot : Action → Slot
  | .defend => .defense
  | .move => .move
  | _ => .attack

namespace Menu

/-! ## What is possible -/

/-- Some value from 1 on that stands for a card in the hand. -/
def someCard (s : State) (p : Pid) (test : Int → Bool) : Bool :=
  (List.range (s.hand p).length).any fun i => test (i + 1)

/-- 攻擊 needs an enemy in range. The other two actions can always be used, even when
nothing comes of them but energy. -/
def canAct (s : State) (p : Pid) (slot : Slot) : Bool :=
  (slot = .attack → s.InRange p (s.attackRange p)) ∧
    ((s.hand p).any (fun card => (s.basicValue p card slot).isSome) ∨ s.CanBleed p 1)

def legalSkill (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ s.CanUseSkill p (value.toNat - 1))

def legalUltimate (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.CanUseUltimate p card

/-- 花費對應數量能量. -/
def canBuy (s : State) (p : Pid) (shop : Shop) : Bool :=
  (s.price p shop).any fun price => price ≤ (s.player p).energy

def legalBuy (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ (shopOf p value).any (canBuy s p)

def legalPoison (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ (s.handCard p value).any Card.isPoison

/-- 板載緩存 and 靈性本能 are the metamorphosis cards that are used like an action. -/
def legalMorph (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧
    (RedHood.canUseCache s p (value.toNat - 1) ∨ Kaguya.canUseInstinct s p (value.toNat - 1)))

/-- 可以捨棄任意等級的移動牌進行. A general card or a match serves as well. -/
def legalSwitch (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.CountsAs p card .move

/-- 專注: 從手牌、棄牌堆中移除一張牌. -/
def legalFocus (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ s.CanRemove p value

def legal (s : State) (p : Pid) (value : Int) : Bool :=
  match Action.of value with
  | none => false
  | some action =>
    match action with
    | .focus => ¬ s.acted ∧ (s.hand p ++ s.pile (.discard p)).any (· ≠ .fire)
    | .attack | .defend | .move => canAct s p action.slot
    | .skill => (List.range (s.hand p).length).any fun i => s.CanUseSkill p i
    | .ultimate => (s.hand p).any fun card => s.CanUseUltimate p card
    | .buy => [-3, -2, -1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10].any fun value => (shopOf p value).any (canBuy s p)
    | .morph => (List.range (s.pile (.morphs p)).length).any fun i =>
      RedHood.canUseCache s p i || Kaguya.canUseInstinct s p i
    | .character =>
      match (s.player p).character with
      | .mermaid => Mermaid.canAct s p
      | .matchGirl => MatchGirl.canAct s p
      | _ => false
    | .poison => (s.hand p).any Card.isPoison
    | .endTurn => true
    | .relic => Relics.CanUse s p
    | .switchLane => s.CanSwitchLane (s.player p).team ∧ (s.hand p).any fun card => s.CountsAs p card .move

/-! ## Choosing -/

/-- What each entry of the menu begins. -/
def begin (p : Pid) (action : Action) : Rule Unit := do
  match action with
  | .attack | .defend | .move =>
    use fun _ => { kind := .action, player := p, slot := action.slot }
    later p (.playBasic 0)
  | .skill => later p .chooseSkill
  | .ultimate => later p .chooseUltimate
  | .buy => later p .buy
  | .morph => later p .useMorph
  | .character =>
    didSomethingElse
    match ((← table).player p).character with
    | .mermaid => later p .tentacleFuel
    | .matchGirl => MatchGirl.act p
    | _ => pure ()
  | .poison => later p .usePoison
  | .relic => later p .pickRelic
  | .switchLane => later p .switchLane
  | .focus | .endTurn => pure ()

/-- 專注 and the end of the turn leave the menu, and everything else comes back to it. -/
def after : Option Action → Task
  | some .focus => .focus
  | some .endTurn => .endTurn
  | _ => .menu

def choose (p : Pid) (value : Int) : Rule Unit := do
  if let some action := Action.of value then begin p action
  later p (after (Action.of value))

/-- 專注: 跳過整個行動階段. -/
def focus (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then later p .menu
  else
    remove p value
    later p .endTurn

/-! ## 攻擊, 防禦, 移動 -/

/-- 使用任意張基本牌. A negative value pays with life, see `State.CanBleed`. -/
def legalPlay (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (value < 0 ∧ s.CanBleed p (-value).toNat) ∨
    (s.handCard p value).any fun card => (s.basicValue p card s.use.slot).isSome

/-- 失去2/4/6點生命. 不能因此獲得能量. -/
def bleed (p : Pid) (level : Nat) : Rule Unit := do
  let _ ← loseLife p (2 * level)

def playBasic (p : Pid) (played : Nat) (value : Int) : Rule Unit := do
  if value = 0 then
    if 0 < played then carryOut p
  else
    if value < 0 then
      things p fun t => { t with bled := true }
      use fun u => { u with o := u.o + (-value).toNat }
      bleed p (-value).toNat
    else
      let s ← table
      if let some card := s.handCard p value then
        let o := (s.basicValue p card s.use.slot).getD 0
        let energy := s.basicEnergy p card s.use.slot
        use fun u => { u with o := u.o + o, energy := u.energy + energy }
        noteJudged p card s.use.slot
        playFromHand p (value.toNat - 1)
    Op.acted
    later p (.playBasic (played + 1))

def legalDirection (value : Int) : Bool := value = -1 ∨ value = 1

/-! ## 使用一個技能, 使用一個必殺 -/

def chooseSkill (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let index := value.toNat - 1
  later p (if (← table).CanSkipBasic p then .combo index else .payBasic index)

/-- 使用1張技能牌與一張其需求基本牌來觸發技能效果. -/
def legalPay (s : State) (p : Pid) (index : Nat) (value : Int) : Bool :=
  match (s.hand p)[index]? with
  | none => value = 0
  | some card =>
    value = 0 ∨
    (value < 0 ∧ s.CanBleed p (-value).toNat ∧ s.SkillReaches p index (-value).toNat) ∨
    (value.toNat - 1 ≠ index ∧
      ((s.handCard p value).bind fun basic => s.basicValue p basic card.slot).any fun o => s.SkillReaches p index o)

def pay (p : Pid) (index : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  if value < 0 then
    things p fun t => { t with bled := true }
    beginSkill p index none (-value).toNat
    bleed p (-value).toNat
  else
    let s ← table
    let slot := (((s.hand p)[index]?).map Card.slot).getD .attack
    let o := ((s.handCard p value).bind fun card => s.basicValue p card slot).getD 0
    beginSkill p index (some (value.toNat - 1)) o

/-- Dorothy: 只打出技能牌而不為他打出基本牌（視為打出一張Lv0的基本牌）, 完成一次連擊. -/
def legalCombo (s : State) (p : Pid) (index : Nat) (value : Int) : Bool :=
  (value = 1 ∧ s.SkillReaches p index 0) ∨ (value = 0 ∧ s.CanPayBasic p index)

def combo (p : Pid) (index : Nat) (value : Int) : Rule Unit := do
  if value = 0 then later p (.payBasic index)
  else
    let s ← table
    let level := (((s.hand p)[index]?).map Card.level).getD 0
    Dorothy.gainCombo p (s.previous.level < level)
    beginSkill p index none 0

/-- 使用一張必殺牌來觸發必殺效果. -/
def chooseUltimate (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let card := ((← table).handCard p value).getD .unknown
  use fun _ => { kind := .ultimate, player := p, card }
  Op.acted
  playFromHand p (value.toNat - 1)
  later p (.resolveUltimate card)

/-- 秘密的立即選擇一枚加入手牌. -/
def legalTake (s : State) (p : Pid) (value : Int) : Bool :=
  1 ≤ value ∧ value ≤ (s.pile (.ultimates p)).length

def take (p : Pid) (value : Int) : Rule Unit := do
  if ((← table).player p).character = .mermaid then Mermaid.takeUltimate p (value.toNat - 1)
  else moveCard (.ultimates p) (value.toNat - 1) (.hand p)

/-! ## 購買一張牌 -/

/-- 花費對應數量能量將該牌放入棄牌堆. -/
def purchase (p : Pid) (shop : Shop) : Rule Unit := do
  spend p .energy (((← table).price p shop).getD 0)
  didSomethingElse
  match shop with
  | .basic kind => discardTop p (.supply kind)
  | .skills owner slot => takeSkill owner slot (.discard p)

/-- What the tokens of the opponents do about it. -/
def buy (p : Pid) (value : Int) : Rule Unit := do
  if let some shop := shopOf p value then
    purchase p shop
    pids.forM fun q => do
      let s ← table
      if s.Opposes q p ∧ (s.player q).character = .scheherazade then Scheherazade.enemyBought q p shop

/-! ## The rest of the menu -/

/-- 中毒牌: 行動：從手牌棄掉此牌來獲得1點能量. -/
def usePoison (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  didSomethingElse
  discard p (.hand p) (value.toNat - 1)
  gain p .energy 1

def useMorph (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  didSomethingElse
  if ((← table).player p).character = .kaguya then Kaguya.useInstinct p
  else RedHood.useCache p (value.toNat - 1)

def switch (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  didSomethingElse
  discard p (.hand p) (value.toNat - 1)
  let s ← table
  if s.Alive p then switchLane (s.player p).team

/-! ## Choices that several cards ask for -/

def legalDiscard (s : State) (p : Pid) (value : Int) : Bool := (s.handCard p value).isSome

def discardCard (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  discard p (.hand p) (value.toNat - 1)
  if 1 < count then later p (.discard (count - 1))

/-- 將對手擊退至多X格. -/
def legalKnockBack (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value ≤ s.roomBehind p

/-- 將你放置到與對手相鄰的格子. -/
def legalBeside (s : State) (p : Pid) (value : Int) : Bool :=
  (value = -1 ∨ value = 1) ∧ s.CanStandBeside p (s.foe p) (sideOf value)

def beside (p : Pid) (value : Int) : Rule Unit := do
  let s ← table
  place p ((sideOf value).step (s.player (s.foe p)).cell 1)

/-- 將對手移動至多X格. -/
def legalMoveEnemy (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  let foe := s.foe p
  value = 0 ∨ (value.natAbs ≤ most ∧ s.SameLane p foe ∧
    s.CanStand foe (s.player foe).lane ((s.player foe).cell + value))

def moveEnemy (p : Pid) (value : Int) : Rule Unit := do
  let s ← table
  place (s.foe p) ((s.player (s.foe p)).cell + value)

/-- Decides about the last revealed card. The first one lay on top of the deck, so going
backwards puts them back in their old order. A defeated owner loses nothing any more. -/
def legalKeep (s : State) (owner : Pid) (value : Int) : Bool :=
  s.pile .revealed ≠ [] ∧ (value = 1 ∨ (value = 0 ∧ s.Alive owner))

def keep (p owner : Pid) (left : Nat) (value : Int) : Rule Unit := do
  if value = 0 then discardTop owner .revealed else takeTop .revealed (.deck owner)
  if 1 < left then later p (.keepRevealed owner (left - 1))

/-- 水晶之棺, 劇毒之蝕, 精神屏障, 砍掉她的頭, 仙境降臨, 我們全是瘋子, 痛苦的儀式, 放縱的渴望 and 魔鬼的凝視
ask whether to use them, but only when they would do something. -/
def canApply (s : State) (p : Pid) (card : Card) : Bool :=
  match card with
  | .morph .snowWhite _ _ => SnowWhite.canPoison s p
  | .morph .sleepingBeauty _ _ => (s.player p).defense < (s.player p).maxDefense
  | .morph .alice _ _ => Alice.canApply s p card
  | .morph .matchGirl _ _ => 0 < MatchGirl.matchesOf s p
  | _ => false

def legalApply (s : State) (p : Pid) (value : Int) (card : Card) : Bool :=
  value = 0 ∨ (value = 1 ∧ canApply s p card)

def applyCard (p : Pid) (card : Card) (x : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  match card with
  | .morph .snowWhite _ _ => SnowWhite.poisonEnemy p 1
  | .morph .sleepingBeauty _ _ => gainDefense p x
  | .morph .alice _ _ => Alice.applyCard p card
  | .morph .matchGirl _ _ => MatchGirl.applyCard p card
  | _ => pure ()

end Menu
end TwistedFables
