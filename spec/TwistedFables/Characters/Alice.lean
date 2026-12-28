import TwistedFables.Blocks

/-!
# 愛麗絲
-/

namespace TwistedFables.Alice
open State

/-- 之後你的身份可以變為, unless it is that already. -/
def mayBecome (p : Pid) (identity : Identity) : Rule Unit := do
  if ((← table).things p).identity ≠ some identity then later p (.become identity)

/-- 攻擊: 射程X 傷害X，對手展示X+2張基本牌. 每有一張他不能或不願意展示，你獲得傷害+O. 你可以選擇一張展示的牌，從基礎
供應牌庫獲得一張相同的牌放入棄牌堆. 之後你的身份可以變為紅心皇后. Nobody is asked to show cards
when O is 0, because then they save nothing.
防禦: 防禦X，可以從手牌、棄牌堆移除至多X張基本牌. 每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆.
之後可以將身份變成瘋帽子.
移動: 向一個方向移動至多X+O格. 在此過程中穿過對手，抽X張牌. 之後可以將身份變成柴郡貓. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack =>
    Op.shown []
    if 0 < u.o then later ((← table).foe p) (.showCard (2 + u.level) 0)
    later p .aliceStrike
  | .defense =>
    gainDefense p u.level
    things p fun t => { t with wonderland := false }
    later p (.removeBasic u.o u.level 0)
    mayBecome p .madHatter
  | .move =>
    later p (.glide (u.level + u.o) u.level)
    mayBecome p .cheshireCat

/-- The number of cards shown decides about the damage, which still comes last. -/
def strikeAfterShowing (p : Pid) : Rule Unit := do
  let s ← table
  later p .copyShown
  mayBecome p .redQueen
  strike p s.use.level (s.use.level + (2 + s.use.level - s.shown.length) * s.use.o)

/-- 每一回合開始時，必須變為當前不同的身份. -/
def turnStart (p : Pid) : Rule Unit := do
  things p fun t => { t with wonderful := false }
  later p .chooseIdentity

/-- 無休止的派對: 連續使用不能超過三次. -/
def canUseUltimate (s : State) (p : Pid) (number : Nat) : Bool :=
  number ≠ 1 ∨ (¬ (s.things p).party ∧ (s.things p).parties < 3)

/-- 無休止的派對: 在你本回合結束階段抽取卡牌之後，將你的手牌棄至四張，立即開始一個你的新回合.
精彩的奇妙日: 直到本回合結束前，你的攻擊牌、防禦牌、移動牌的值+1.
遊戲盡在掌控: 射程3 傷害3，將你的手牌和/或棄牌堆中的至多5張基本牌洗入對手的牌庫. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  match number with
  | 1 => things p fun t => { t with party := true, parties := t.parties + 1 }
  | 2 => things p fun t => { t with wonderful := true }
  | _ =>
    later p (.sendCard 5)
    strike p 3 3

/-- The hand after 無休止的派對. -/
def afterDraw (p : Pid) : Rule Unit := do
  let s ← table
  if (s.things p).party ∧ 4 < (s.hand p).length then later p (.discard ((s.hand p).length - 4))

/-! ## Identities -/

def identityOf (value : Int) : Option Identity :=
  if value = 1 then some .redQueen else if value = 2 then some .madHatter
  else if value = 3 then some .cheshireCat else none

def legalIdentity (s : State) (p : Pid) (value : Int) : Bool :=
  identityOf value ≠ none ∧ identityOf value ≠ (s.things p).identity

def chooseIdentity (p : Pid) (value : Int) : Rule Unit :=
  things p fun t => { t with identity := identityOf value }

def become (p : Pid) (identity : Identity) (value : Int) : Rule Unit := do
  if value = 1 then things p fun t => { t with identity := some identity }

/-! ## 開啟牌局, 扭轉牌局, 操控牌局 -/

/-- The enemy shows cards from left to right, so that no card is shown twice. -/
def legalShow (s : State) (p : Pid) (last : Nat) (value : Int) : Bool :=
  value = 0 ∨ (last < value ∧ (s.handCard p value).any fun card => s.IsBasicFor p card)

def showCard (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  let s ← table
  Op.shown (s.shown ++ (s.handCard p value).toList)
  if 1 < count then later p (.showCard (count - 1) value.toNat)

/-- The supply of a basic card. -/
def kindOf (card : Card) : Option (Fin 10) := (List.finRange 10).find? fun kind => basicCard kind = card

/-- 砍掉她的頭: 當你的身份為紅心皇后時，每當你要通過攻擊技能將一張牌放入你的棄牌堆時，你可以將他加入手牌來代替.
仙境降臨: 當你的身份為瘋帽子時，當你將要通過一個防禦技能將牌放入你的棄牌堆時，你可以選擇將其中一張牌加入你的手牌
來代替. -/
def acquire (p : Pid) (kind : Fin 10) (instead : Card) : Rule Unit := do
  discardTop p (.supply kind)
  if (← table).Has p instead then offer p instead

def legalCopy (s : State) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ ((s.shown[value.toNat - 1]?).bind kindOf).any fun kind => s.pile (.supply kind) ≠ [])

def copyShown (p : Pid) (value : Int) : Rule Unit := do
  if 0 < value then
    if let some kind := ((← table).shown[value.toNat - 1]?).bind kindOf then acquire p kind .offWithHerHead
  Op.shown []

/-! ## 魔力技巧, 精神幻術, 帽子戲法 -/

def legalBasicCard (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.chosen p value).any Card.isBasic

def gainCards (p : Pid) (level count : Nat) : Rule Unit := do
  if 0 < count then later p (.gainBasic level count)

/-- All cards go first, then the new ones come. -/
def removeBasic (p : Pid) (level count gone : Nat) (value : Int) : Rule Unit := do
  if value = 0 then gainCards p level gone
  else
    remove p value
    if 1 < count then later p (.removeBasic level (count - 1) (gone + 1)) else gainCards p level (gone + 1)

def kindAt (value : Int) : Option (Fin 10) :=
  if h : 1 ≤ value ∧ value ≤ 10 then some ⟨value.toNat - 1, by omega⟩ else none

def legalGain (s : State) (level : Nat) (value : Int) : Bool :=
  (kindAt value).any fun kind => s.pile (.supply kind) ≠ [] ∧ (basicCard kind).level ≤ level

def gainBasic (p : Pid) (level count : Nat) (value : Int) : Rule Unit := do
  if let some kind := kindAt value then acquire p kind .wonderland
  gainCards p level (count - 1)

/-! ## 詭異的敏捷, 詭異的隱蔽, 詭異的詭異 -/

def legalGlide (s : State) (p : Pid) (distance : Nat) (value : Int) : Bool :=
  value.natAbs ≤ distance ∧ s.CanStand p (s.player p).lane ((s.player p).cell + value)

def glide (p : Pid) (cards : Nat) (value : Int) : Rule Unit := do
  let s ← table
  let cell := (s.player p).cell + value
  place p cell
  if s.GoesPast p cell then draw p cards

/-! ## 遊戲盡在掌控 -/

def sendCard (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  let foe := (← table).foe p
  moveCard (spot p value).1 (spot p value).2 (.deck foe)
  shuffle (.deck foe)
  if 1 < count then later p (.sendCard (count - 1))

/-! ## The metamorphosis cards that ask -/

def canApply (s : State) (p : Pid) (card : Card) : Bool :=
  if card = .offWithHerHead then (s.things p).identity = some .redQueen
  else if card = .wonderland then (s.things p).identity = some .madHatter ∧ ¬ (s.things p).wonderland
  else (s.things p).identity = some .cheshireCat

def applyCard (p : Pid) (card : Card) : Rule Unit := do
  if card = .allMadHere then draw p 1
  else
    if card = .wonderland then things p fun t => { t with wonderland := true }
    takeTop (.discard p) (.hand p)

end TwistedFables.Alice
