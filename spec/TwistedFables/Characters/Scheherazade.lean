import TwistedFables.Blocks

/-!
# 山魯佐德
-/

namespace TwistedFables.Scheherazade
open State

/-- The supplies that the opponents of a player buy from. The skill supplies of the second
opponent count on from those of the first. -/
def shopAt (s : State) (p : Pid) (value : Int) : Option Shop :=
  if h : 1 ≤ value ∧ value ≤ 10 then some (.basic ⟨value.toNat - 1, by omega⟩)
  else
    let first : Pid := if (s.player p).team = 0 then 1 else 0
    let owner : Pid := if -3 ≤ value then first else first + 2
    match value with
    | -1 | -4 => some (.skills owner .attack)
    | -2 | -5 => some (.skills owner .defense)
    | -3 | -6 => some (.skills owner .move)
    | _ => none

/-- 對手可以購買的供應牌庫, as long as somebody can buy there. 即使供應牌庫為空之後這個牌庫依舊存在. -/
def IsOpen (s : State) : Shop → Prop
  | .basic _ => True
  | .skills owner _ => s.Alive owner

instance (s : State) (shop : Shop) : Decidable (IsOpen s shop) := by
  cases shop <;> unfold IsOpen <;> infer_instance

/-- The first token of a colour on a supply. -/
def tokenOn (s : State) (p : Pid) (shop : Shop) (red : Bool) : Option Nat :=
  (s.player p).tokens.findIdx? fun token => token.shop = some shop ∧ token.red = red

def paint (p : Pid) (which : Nat) (red : Bool) : Rule Unit := Op.token p which fun t => { t with red }

/-- Lifts cards from the enemy's deck so that they can be looked at. -/
def reveal (p : Pid) (count : Nat) : Rule Unit := do
  let foe := (← table).foe p
  (List.range count).forM fun _ => do
    if ← readyDeck foe then takeTop (.deck foe) .revealed

/-- 攻擊: 射程X 傷害X+O，你可以將至多X枚藍色命運TOKEN翻轉至紅色.
防禦: 防禦O，將至多X枚命運TOKEN移動到另一個任意一個或多個對手可以購買的供應牌庫上. The 持續 is in `State.surcharge`.
移動: 射程X 傷害X，展示對手牌庫頂部的O張牌. 每有一張來源於帶有藍色命運TOKEN的牌庫的牌，將該牌庫上的1枚藍色命運TOKEN
翻轉至紅色. 之後將每張展示的牌棄掉或以原本順序放回. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack =>
    later p (.flipToken u.level false)
    strike p u.level (u.level + u.o)
  | .defense =>
    gainDefense p u.o
    later p (.moveToken u.level)
    makeLasting p
  | .move =>
    let foe := (← table).foe p
    reveal p u.o
    let cards := (← table).pile .revealed
    cards.forM fun card => do
      let s ← table
      if let some which := (s.origin foe card).bind fun shop => tokenOn s p shop false then paint p which true
    later p (.keepRevealed foe cards.length)
    strike p u.level u.level

/-- 在你的第一個回合開始時：獲得3枚藍色命運TOKEN，放置到3個不同的、對手可以購買的供應牌庫上.
每一個你的回合開始時，位於相同軌道的對手為每一枚紅色命運TOKEN失去1點生命. 之後將所有的紅色命運TOKEN翻轉至藍色，
將所有的命運TOKEN移動到其他的一個或多個對手可以購買的供應牌庫上（移動之前沒有命運TOKEN的牌庫）. -/
def turnStart (p : Pid) : Rule Unit := do
  let s ← table
  if ¬ (s.things p).opened then
    things p fun t => { t with opened := true }
    (List.range 3).forM fun _ => addToken p .empty
  else
    let tokens := (s.player p).tokens
    (List.range tokens.length).forM fun which => do
      Op.token p which fun t => { t with red := false, before := t.shop }
      later p (.placeToken which .emptyBefore)
    if s.SameLane p (s.foe p) then
      let _ ← loseLife (s.foe p) (tokens.countP Token.red)

/-- 命運之手: 當你透過一個攻擊行動對對手造成至少3點傷害時，你可以將至多1枚藍色命運TOKEN翻轉至紅色. -/
def afterUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.kind = .action ∧ s.use.slot = .attack ∧ 3 ≤ s.use.dealt ∧ s.Has p .handOfFate then
    later p (.flipToken 1 false)

/-- 系統刪除: 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫並檢查對手的牌庫. 從對手牌庫中棄掉所有來源於該牌庫的牌並獲得
傷害X，X等於以此棄掉的卡牌數量，之後重洗他的牌庫.
無法自拔: 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫. 在對手棄牌堆中每有一張來源於該供應牌庫的牌，則傷害+1
(如果該供應牌庫帶有紅色命運TOKEN則傷害+2).
切斷通路: 射程3 傷害X，將至多3枚藍色命運TOKEN翻轉至紅色，X等於以此翻轉的命運TOKEN的數量. -/
def ultimate (p : Pid) (card : Card) : Rule Unit := do
  match card with
  | .ultimate _ 3 =>
    later p (.flipToken 3 true)
    later p (.strike 3 0)
  | _ =>
    later p (.eraseSupply card)
    later p (.strike 3 3)

/-- 重組思想: 當位於相同軌道的對手在他的回合結束階段抽取卡牌之前，展示他牌庫頂的2張牌. 每有一張來源於帶有命運TOKEN的牌庫的
牌，則他為該牌庫上的每一枚命運TOKEN失去1點生命並棄掉該牌. 之後將其他的牌放回. -/
def beforeEnemyDraws (p foe : Pid) : Rule Unit := do
  let s ← table
  if s.Has p .rebuiltThought ∧ s.SameLane p foe then
    reveal p 2
    ((← table).pile .revealed).reverse.forM fun card => do
      let s ← table
      let count := ((s.origin foe card).map (s.tokensOn p)).getD 0
      if 0 < count then
        let _ ← loseLife foe count
        discardTop foe .revealed
      else takeTop .revealed (.deck foe)

/-- 改寫欲望: 當對手購買一張牌時，該牌庫上每有一枚命運TOKEN，對手失去1點生命.
在一個對手從一個供應牌庫購買一張牌之後，將該牌庫上的一枚紅色命運標記翻轉至藍色. -/
def enemyBought (p foe : Pid) (shop : Shop) : Rule Unit := do
  let s ← table
  if s.Has p .rewrittenDesire then
    let _ ← loseLife foe (s.tokensOn p shop)
  if let some which := tokenOn (← table) p shop true then paint p which false

/-! ## Decisions -/

def legalPlaceToken (s : State) (p : Pid) (which : Nat) (place : Where) (value : Int) : Bool :=
  let tokens := (s.player p).tokens
  (shopAt s p value).any fun shop =>
    IsOpen s shop &&  (tokens[which]?).any (fun token => token.shop ≠ some shop) &&
      match place with
      | .anywhere => true
      | .empty => s.tokensOn p shop = 0
      | .emptyBefore => tokens.all fun token => token.before ≠ some shop

def placeToken (p : Pid) (which : Nat) (value : Int) : Rule Unit := do
  let shop := shopAt (← table) p value
  Op.token p which fun t => { t with shop }

def legalFlip (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ ((s.player p).tokens[value.toNat - 1]?).any fun token => !token.red)

def flip (p : Pid) (count : Nat) (stronger : Bool) (value : Int) : Rule Unit := do
  if value = 0 then return
  paint p (value.toNat - 1) true
  if stronger then use fun u => { u with bonus := u.bonus + 1 }
  if 1 < count then later p (.flipToken (count - 1) stronger)

def legalMoveToken (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ (s.player p).tokens.length

def moveToken (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  later p (.placeToken (value.toNat - 1) .anywhere)
  if 1 < count then later p (.moveToken (count - 1))

/-- 選擇一個帶有命運TOKEN的供應牌庫. -/
def legalErase (s : State) (p : Pid) (value : Int) : Bool :=
  (shopAt s p value).any fun shop => 0 < s.tokensOn p shop

def erase (p : Pid) (card : Card) (value : Int) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  if let some shop := shopAt s p value then
    let comesFrom (card : Card) : Bool := s.origin foe card = some shop
    match card with
    | .ultimate _ 1 =>
      let cards := s.pile (.deck foe)
      let places := (List.range cards.length).reverse.filter fun i => cards[i]?.any comesFrom
      places.forM fun i => discard foe (.deck foe) i
      shuffle (.deck foe)
      use fun u => { u with bonus := u.bonus + places.length }
    | _ =>
      let found := (s.pile (.discard foe)).countP comesFrom
      let each := if (tokenOn s p shop true).isSome then 2 else 1
      use fun u => { u with bonus := u.bonus + found * each }

end TwistedFables.Scheherazade
