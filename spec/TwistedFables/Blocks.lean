import TwistedFables.Traits

/-!
# The building blocks of all cards

Losing life, damage, drawing, discarding, moving, unlocking. The cards are put together
from these.
-/

namespace TwistedFables
open State

/-! ## Cards on the move -/

/-- Moves the top card of a zone. -/
def takeTop (source target : Zone) : Rule Unit := do
  moveCard source (((← table).pile source).length - 1) target

/-- Moves all cards of a zone one after the other, the lowest first. -/
def moveAll (source target : Zone) : Rule Unit := do
  ((← table).pile source).forM fun _ => moveCard source 0 target

/-- Moves the cards of a kind from one zone to another and counts them. -/
def collect (wanted : Card → Bool) (source target : Zone) : Rule Nat := do
  let cards := (← table).pile source
  let places := (List.range cards.length).reverse.filter fun i => cards[i]?.any wanted
  places.forM fun i => moveCard source i target
  return places.length

/-- Takes every copy of a card from a player, wherever it is. -/
def confiscate (p : Pid) (card : Card) (target : Zone) : Rule Unit := do
  let found ← collect (· = card) (.deck p) target
  if 0 < found then shuffle (.deck p)
  [Zone.hand p, .discard p, .play p, .lasting p, .cache p 0, .cache p 1, .cache p 2].forM fun zone => do
    let _ ← collect (· = card) zone target

/-! ## Energy, defense, life -/

def setCount (p : Pid) (counter : Counter) (value : Nat) : Rule Unit := Op.count p counter value

/-- 獲得能量. 能量上限為25點. -/
def gain (p : Pid) (counter : Counter) (amount : Nat) : Rule Unit := do
  setCount p counter (((← table).player p).count counter + amount)

def spend (p : Pid) (counter : Counter) (amount : Nat) : Rule Unit := do
  setCount p counter (((← table).player p).count counter - amount)

/-- 防禦不能超過該角色防禦值上限. -/
def gainDefense (p : Pid) (amount : Nat) : Rule Unit := do
  Op.defense p (((← table).player p).defense + amount)

/-- 恢復生命時不會超過其生命值上限. Only for somebody who is still in the game. -/
def heal (p : Pid) (amount : Nat) : Rule Unit := do
  Op.life p (((← table).player p).life + amount)

/-- What happens when a player is defeated and the game goes on.
Snow White: 當一個對手被擊敗，他的所有中毒牌將移出遊戲. The Match Girl: 當對手被擊敗，其所有火柴回到火柴牌庫.
A defeated character takes the own things out of the game as well. -/
def fall (p : Pid) : Rule Unit := do
  match ((← table).player p).character with
  | .mermaid => Op.liftTentacles p
  | .snowWhite =>
    [Card.poison 1, .poison 2, .poison 3].forM fun card => pids.forM fun q => confiscate q card .removed
  | .matchGirl => pids.forM fun q => confiscate q .fire (.box p)
  | _ => pure ()
  pids.forM fun q => do
    let s ← table
    if s.Opposes q p ∧ (s.player q).character = .matchGirl then confiscate p .fire (.box q)

/-- "失去"生命時則直接消耗生命值: neither defense nor answers to damage apply.
當玩家生命低於或等於必殺閥值時可以祕密的立即選擇一枚加入手牌. Returns how much was lost. -/
def loseLife (p : Pid) (amount : Nat) : Rule Nat := do
  let s ← table
  let me := s.player p
  if me.things.untouchable ∨ amount = 0 ∨ me.life = 0 ∨ s.winner.isSome then return 0
  let left := me.life - amount
  Op.life p left
  if left = 0 then
    if (← table).winner.isNone then fall p
  else if left ≤ me.gate ∧ ¬ me.ultimateTaken then
    Op.takeUltimate p
    later p .takeUltimate
  return me.life - left

/-! ## Discarding and drawing -/

/-- Puts a card into the discard pile of its owner. Every way there goes through here,
because two kinds of cards react to it.
中毒牌: 進入棄牌堆時失去0/1/2點生命, and one more for each 至純之毒.
火柴: 當對手使用一張火柴牌（包含捨棄）你獲得一點能量, which means discarding it from the hand. -/
def discard (owner : Pid) (source : Zone) (index : Nat) : Rule Unit := do
  match ((← table).pile source)[index]? with
  | none => return
  | some card =>
    moveCard source index (.discard owner)
    pids.forM fun q => do
      let s ← table
      if s.Opposes q owner then
        if card.isPoison ∧ (s.player q).character = .snowWhite then
          let _ ← loseLife owner (card.level - 1 + s.morphs q .purestPoison)
        if card = .fire ∧ source = .hand owner ∧ (s.player q).character = .matchGirl then
          gain q .energy (s.matchEnergy q)

def discardTop (owner : Pid) (source : Zone) : Rule Unit := do
  discard owner source (((← table).pile source).length - 1)

/-- Discards all cards of a zone, the lowest first. -/
def discardAll (owner : Pid) (source : Zone) : Rule Unit := do
  ((← table).pile source).forM fun _ => discard owner source 0

/-- 將牌庫頂的牌棄入棄牌堆. An empty deck is not refilled for this. -/
def mill (p : Pid) (count : Nat) : Rule Unit :=
  (List.range count).forM fun _ => discardTop p (.deck p)

/-- 每當你需要抽取卡牌但牌庫為空時，將棄牌區洗入牌庫中. Says whether there is a card now. -/
def readyDeck (p : Pid) : Rule Bool := do
  if (← table).pile (.deck p) = [] then
    moveAll (.discard p) (.deck p)
    shuffle (.deck p)
  return !((← table).pile (.deck p)).isEmpty

def draw (p : Pid) (count : Nat) : Rule Unit :=
  (List.range count).forM fun _ => do
    if ← readyDeck p then takeTop (.deck p) (.hand p)

/-! ## Damage -/

/-- Damage is a step of its own. A card plans it after its other effects, because the
target may only answer when the card is done. -/
def damage (source target : Pid) (amount : Nat) : Rule Unit := later target (.damage source amount)

/-- 射程X 傷害Y, against the enemy. -/
def strike (p : Pid) (range amount : Nat) : Rule Unit := do
  let s ← table
  if s.InRange p range then damage p (s.foe p) amount

/-- Asks whether to use an effect that a card allows (可以). Nobody is asked about an effect
that would do nothing. -/
def offer (p : Pid) (card : Card) (x : Nat := 0) : Rule Unit := later p (.applyEffect card x)

/-- Damage from an enemy is reduced first by what always applies, and then by what the
target decides to do about it.
兜帽系統: 每當對手對你造成傷害時，可以捨棄至多一張技能牌來將傷害減少X. Damage that is 0 already
cannot get any less, so nobody is asked about it.
Mulan: 在你對手的回合每當他對你造成傷害時（包含0點傷害）. -/
def announceDamage (target source : Pid) (amount : Nat) : Rule Unit := do
  let s ← table
  if (s.player source).team = (s.player target).team then Op.incoming amount
  else
    Op.incoming (amount - s.reduction target)
    if s.Has target .hoodSystem ∧ s.reduction target < amount then later target .hood
    if (s.player target).character = .mulan ∧ s.turnPlayer ≠ target then later target .kiGuard
  later target (.takeDamage source)

/-- What a character does after losing life to damage.
Sleeping Beauty, asleep: 每當你的生命因承受傷害而減少時，獲得與減少數量相同的覺醒標記, at most 6, and with 6
she wakes. 白日夢魘: 抽取生命減少數量相同的牌（至多六張）.
Kaguya: 在你的生命因承受來自對手的傷害而減少時. 魔鬼的凝視: 在你的生命因承受傷害而減少後. -/
def hurt (p source : Pid) (lost : Nat) : Rule Unit := do
  let s ← table
  let mine := s.things p
  match (s.player p).character with
  | .sleepingBeauty =>
    unless mine.awake do
      let tokens := max mine.awaken (min 6 (mine.awaken + lost))
      things p fun t => { t with awaken := tokens, awake := decide (6 ≤ tokens) }
    let cards := min mine.daydream lost
    things p fun t => { t with daydream := t.daydream - cards }
    draw p cards
  | .kaguya => if source ≠ p then later p .retaliate
  | .matchGirl =>
    if source ≠ p ∧ s.Has p .devilsGaze then
      offer p .devilsGaze
      later p .drift
  | _ => pure ()

/-- 當對手受到"傷害"時會先消耗防禦值，如果防禦值為0則會消耗生命值. -/
def payDamage (target source : Pid) (amount : Nat) : Rule Unit := do
  let me := (← table).player target
  Op.defense target (me.defense - amount)
  let lost ← loseLife target (amount - me.defense)
  if 0 < lost ∧ (← table).winner.isNone then hurt target source lost

/-- What is left of the damage arrives. The use in progress remembers how much an enemy got. -/
def takeDamage (target source : Pid) : Rule Unit := do
  let s ← table
  let amount := if (s.things target).untouchable then 0 else s.incoming
  if s.use.player = source ∧ source ≠ target then use fun u => { u with dealt := u.dealt + amount }
  payDamage target source amount

/-! ## Moving -/

/-- Every mermaid in the lane may take life from somebody who has just come to a cell. -/
def arrive (p : Pid) : Rule Unit :=
  pids.forM fun q => do
    let s ← table
    if s.Opposes q p ∧ s.SameLane q p then
      let _ ← loseLife p (s.toll q p)

/-- Puts a player on a cell. Nothing happens off the board, on a taken cell, or when the
player is there already. -/
def place (p : Pid) (cell : Int) : Rule Unit := do
  let s ← table
  if s.CanStand p (s.player p).lane cell ∧ cell ≠ (s.player p).cell then
    Op.stand p cell.toNat
    arrive p

/-- Whether the way from the cell of `p` to the given one leads past the enemy. A defeated
enemy is no longer on the board. The C engine does not ask about that, which makes a
difference only when somebody moves after the same card has defeated the enemy. No card
does so now, and the comparison would fail with the first one that does. -/
def State.GoesPast (s : State) (p : Pid) (cell : Int) : Prop :=
  let me := s.player p
  let foe := s.player (s.foe p)
  s.Alive (s.foe p) ∧ me.lane = foe.lane ∧
    ((me.cell < foe.cell ∧ foe.cell < cell) ∨ (cell < foe.cell ∧ foe.cell < me.cell))

instance (s : State) (p : Pid) (cell : Int) : Decidable (s.GoesPast p cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- What a player may do after a move action has gone past the enemy, whoever moved.
劇毒之蝕: 可以將中毒牌庫頂部一張牌放入他的棄牌堆. 我們全是瘋子: 可以抽1張牌. -/
def passed (p : Pid) : Rule Unit := do
  let s ← table
  if s.Has p .toxicEclipse then offer p .toxicEclipse
  if s.Has p .allMadHere then offer p .allMadHere

/-- Where a move of `distance` cells ends: 必須移動X格除非移動後會重疊或是到達場地邊緣. As far as
possible, but on the board and not on top of somebody. -/
def State.landing (s : State) (p : Pid) (side : Side) : Nat → Nat
  | 0 => (s.player p).cell
  | distance + 1 =>
    let cell := side.step (s.player p).cell (distance + 1)
    if s.CanStand p (s.player p).lane cell then cell.toNat else s.landing p side distance

/-- Whether a move ends where it began, whichever way it goes. -/
def State.Blocked (s : State) (p : Pid) (distance : Nat) : Prop :=
  ∀ side ∈ [Side.left, .right], s.landing p side distance = (s.player p).cell

instance (s : State) (p : Pid) (distance : Nat) : Decidable (s.Blocked p distance) :=
  inferInstanceAs (Decidable (∀ _ ∈ _, _))

/-- The move action. 你可以穿過對手. -/
def moveAction (p : Pid) (side : Side) (distance : Nat) : Rule Unit := do
  let s ← table
  let cell := s.landing p side distance
  place p cell
  if s.GoesPast p cell then
    passed p
    passed (s.foe p)

/-- 擊退: the enemy is pushed away, at most to the edge of the board. -/
def knockBack (p : Pid) (distance : Nat) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  place foe ((s.toward p foe).step (s.player foe).cell (min distance (s.roomBehind p)))

/-- Everybody meets somebody new, which counts as arriving for both sides. -/
def meet : Rule Unit := do
  Op.face
  pids.forM fun p => do
    if (← table).Alive p then arrive p

/-- 將你放置到另外一個軌道相同的位置（隊友進行相同操作）. 觸手會隨你一起轉換軌道. -/
def switchLane (team : Fin 2) : Rule Unit := do
  Op.swapLanes team
  meet

/-- 當雙方只剩下一個玩家時將移到同一個戰鬥軌道. -/
def regroup (p : Pid) : Rule Unit := do
  Op.joinFoe p
  meet

/-! ## New cards -/

/-- A new destiny token, whose place its player chooses. -/
def addToken (p : Pid) (place : Where) : Rule Unit := do
  let count := ((← table).player p).tokens.length
  if count < tokenLimit then
    Op.addToken p
    later p (.placeToken count place)

/-- 當購買技能牌庫之後出現蛻變牌會自動解鎖至蛻變牌區域. Three of them work at once and leave the game:
強制治療: 立即恢復5點生命，移除此牌. 暗潮湧動: 立即獲得一個新的觸手. 童話編織者: 立即獲得一枚新的藍色命運TOKEN.
Kaguya's first three raise her limit: 防禦值上限+1. -/
def unlock (p : Pid) (slot : Slot) : Rule Unit := do
  let s ← table
  match (s.pile (.skills p slot)).getLast? with
  | some .forcedTreatment => takeTop (.skills p slot) .removed; heal p 5
  | some .darkTide =>
    takeTop (.skills p slot) .removed
    if s.Awakened p then things p fun t => { t with carried := t.carried + 1 }
    else later p .placeTentacle
  | some .taleWeaver => takeTop (.skills p slot) .removed; addToken p .anywhere
  | some (.morph owner _ bottom) =>
    takeTop (.skills p slot) (.morphs p)
    if owner = .kaguya ∧ bottom = false then Op.raiseDefense p
  | _ => pure ()

/-- Takes the top card of a skill supply and reveals what lies below it. -/
def takeSkill (p : Pid) (slot : Slot) (target : Zone) : Rule Unit := do
  takeTop (.skills p slot) target
  ((← table).pile (.skills p slot)).forM fun _ => unlock p slot

/-! ## Cards in use -/

/-- Plays a card from the hand. The opponent who owns the matches gains energy from them. -/
def playFromHand (p : Pid) (index : Nat) : Rule Unit := do
  let card := ((← table).hand p)[index]?
  moveCard (.hand p) index (.play p)
  if card = some .fire then
    pids.forM fun q => do
      let s ← table
      if s.Opposes q p ∧ (s.player q).character = .matchGirl then gain q .energy (s.matchEnergy q)

/-- The place of the topmost copy of a card. -/
def lastPlace (cards : List Card) (card : Card) : Option Nat :=
  ((List.range cards.length).filter fun i => cards[i]? = some card).getLast?

/-- 持續: the card stays in force, and 其搭配的基本牌也不用棄掉. -/
def makeLasting (p : Pid) : Rule Unit := do
  let u := (← table).use
  (u.paid.toList ++ [u.card]).forM fun card => do
    if let some i := lastPlace ((← table).pile (.play p)) card then moveCard (.play p) i (.lasting p)
  things p fun t => { t with effects := t.effects ++ [{ card := u.card, o := u.o }] }

/-- Anything but an action or a skill breaks the link to the one before it. -/
def didSomethingElse : Rule Unit := do
  Op.acted
  Op.previous fun u => { u with kind := .none }

/-- Removes the card that a value stands for from the game. -/
def remove (p : Pid) (value : Int) : Rule Unit := moveCard (spot p value).1 (spot p value).2 .removed

/-- Whether there is such a card and an effect may remove it. 任何效果都不能移除火柴牌. -/
def State.CanRemove (s : State) (p : Pid) (value : Int) : Prop :=
  match s.chosen p value with
  | none => False
  | some card => card ≠ .fire

instance (s : State) (p : Pid) (value : Int) : Decidable (s.CanRemove p value) := by
  unfold State.CanRemove; split <;> infer_instance

def sideOf (value : Int) : Side := if value < 0 then .left else .right

end TwistedFables
