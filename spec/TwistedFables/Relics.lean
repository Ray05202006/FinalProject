import TwistedFables.Uses

/-!
# 遺跡模式

一回合一次，從手牌捨棄一張技能牌觸發你所在位置的遺跡牌效果. The X of the texts is the level of that
skill card. 結束階段時將所有空白的遺跡格補齊. The texts are those of `docs/rules.md`.
-/

namespace TwistedFables.Relics
open State

/-- 若遺跡牌庫為空，則將遺跡牌棄牌堆洗入遺跡牌庫中. -/
def refill : Rule Unit := do
  if (← table).relics then
    (List.finRange 11).forM fun cell => do
      let s ← table
      if cell.val < s.cells ∧ s.pile (.beside cell) = [] then
        if s.pile .relicDeck = [] then
          moveAll .relicDiscard .relicDeck
          shuffle .relicDeck
        takeTop .relicDeck (.beside cell)

/-! ## When a relic can be used -/

/-- 神秘共鳴: 每張位於觸手所在格子的遺跡牌都被視為與你在同一個格子, while she stands on a tentacle herself. -/
def IsNear (s : State) (p : Pid) (cell : Fin 11) : Prop :=
  s.pile (.beside cell) ≠ [] ∧ (cell.val = (s.player p).cell ∨
    (s.Has p .mysticResonance ∧ s.OnTentacle p p ∧ cell.val ∈ (s.player p).tentacles))

instance (s : State) (p : Pid) (cell : Fin 11) : Decidable (IsNear s p cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- 視為搭配一張它需要的LV1基本牌: what that card is worth. -/
def wandValue (s : State) (p : Pid) (card : Card) : Nat :=
  (s.basicValue p (.basic card.slot 1) card.slot).getD 0

/-- Whether the skill card at an index can be given for the relic. Alakazam uses the skill, which
therefore has to reach the enemy. -/
def CanGive (s : State) (p : Pid) (cell : Fin 11) (index : Nat) : Prop :=
  match (s.hand p)[index]? with
  | none => False
  | some card => card.isSkill ∧
    (s.pile (.beside cell) = [.relic .wand] ∧ card.BelongsTo (s.player p).character →
      s.SkillReaches p index (wandValue s p card))

instance (s : State) (p : Pid) (cell : Fin 11) (index : Nat) : Decidable (CanGive s p cell index) := by
  unfold CanGive; split <;> infer_instance

def CanTrigger (s : State) (p : Pid) (cell : Fin 11) : Prop :=
  IsNear s p cell ∧ ∃ i ∈ List.range (s.hand p).length, CanGive s p cell i

instance (s : State) (p : Pid) (cell : Fin 11) : Decidable (CanTrigger s p cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- The awakened mermaid has no skill cards to give. -/
def CanUse (s : State) (p : Pid) : Prop :=
  s.relics ∧ ¬ s.relicUsed ∧ ¬ s.Awakened p ∧ ∃ cell ∈ List.finRange 11, CanTrigger s p cell

instance (s : State) (p : Pid) : Decidable (CanUse s p) := inferInstanceAs (Decidable (_ ∧ _))

/-! ## The effects -/

/-- 展示牌庫頂X張牌. The wanted ones go to the hand, the others are discarded. -/
def showTop (p : Pid) (count : Nat) (wanted : Card → Bool) : Rule Unit := do
  (List.range count).forM fun _ => do
    if ← readyDeck p then
      let card := ((← table).pile (.deck p)).getLast?
      takeTop (.deck p) (if card.any wanted then .hand p else .revealed)
  discardAll p .revealed

/-- What a relic does. The first ten are those of the printed game.
- His Command: 獲得X點能量. - 枯渴聖杯: 恢復X點生命. - 尋寶鑰匙: 抽X張牌，再從手牌棄掉X-1張.
- Tales Retold: 選擇棄牌堆中至多X張牌，洗入牌庫. - Snicker-Snack: 從手牌和棄牌堆移除合計至多X張牌.
- 夢境導航儀: 從牌庫找一張等級不高於X的牌加入手牌，然後洗牌. - Fairest of All: 技能牌和必殺牌加入手牌.
- Spying the Future: 基本牌（包含通用牌）加入手牌. - 傑克的魔豆: 移除至多X張手牌，然後抽相同數量的牌.
Alakazam is in `useRelic`.
- 能量之泉: 獲得X點能量. - 護盾石碑: 獲得X點防禦. - 古書殘頁: 抽X張牌. - 治癒聖杯: 恢復X點生命.
- 火焰祭壇: 射程X，傷害X. - 狂風號角: 射程3，將對手擊退至多X格. - 傳送法陣: 向一個方向移動至多X格.
- 腐朽王座: 射程3，對手牌庫頂X張牌進入棄牌堆. - 淨化之火: 可以移除手牌或棄牌堆中一張等級不高於X的牌.
- 記憶之鏡: 可以將棄牌堆中一張等級不高於X的基本牌加入手牌. -/
def trigger (p : Pid) (relic : Relic) (x : Nat) : Rule Unit := do
  let s ← table
  match relic with
  | .command | .energy => gain p .energy x
  | .thirst | .chalice => heal p x
  | .treasures =>
    draw p x
    if 1 < x then later p (.discard (x - 1))
  | .tales => later p (.retell x)
  | .snack => later p (.trim x)
  | .dreams => later p (.seek x)
  | .fairest => showTop p x fun card => card.isSkill || card.isUltimate
  | .spying => showTop p x Card.isBasic
  | .cow => later p (.sell x 0)
  | .shield => gainDefense p x
  | .pages => draw p x
  | .altar => strike p x x
  | .horn => if s.InRange p 3 then later p (.knockBack x)
  | .circle => later p (.glide x 0)
  | .throne => if s.InRange p 3 then mill (s.foe p) x
  | .flame => later p (.relicRemove x)
  | .mirror => later p (.relicRecall x)
  | .wand => pure ()

/-! ## Decisions -/

def cellAt (value : Int) : Option (Fin 11) :=
  if h : 1 ≤ value ∧ value ≤ 11 then some ⟨value.toNat - 1, by omega⟩ else none

def legalPick (s : State) (p : Pid) (value : Int) : Bool := (cellAt value).any fun cell => CanTrigger s p cell

def pick (p : Pid) (value : Int) : Rule Unit := do
  if let some cell := cellAt value then later p (.useRelic cell)

def legalUse (s : State) (p : Pid) (cell : Fin 11) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ CanGive s p cell (value.toNat - 1))

/-- 之後將該遺跡牌放入遺跡牌棄牌堆.
Alakazam: 使用捨棄的這張技能牌，視為搭配一張它需要的LV1基本牌. -/
def useRelic (p : Pid) (cell : Fin 11) (value : Int) : Rule Unit := do
  if value = 0 then return
  let s ← table
  let index := value.toNat - 1
  let card := ((s.hand p)[index]?).getD .unknown
  match s.pile (.beside cell) with
  | [.relic relic] =>
    moveCard (.beside cell) 0 .relicDiscard
    Op.relicUsed
    didSomethingElse
    if relic = .wand ∧ card.BelongsTo (s.player p).character then
      beginSkill p index none (wandValue s p card)
    else
      discard p (.hand p) index
      trigger p relic card.level
  | _ => return

def legalOwnDiscard (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ (s.pile (.discard p)).length

/-- The deck is shuffled after the last card. -/
def retell (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if 0 < value then moveCard (.discard p) (value.toNat - 1) (.deck p)
  if 0 < value ∧ 1 < count then later p (.retell (count - 1)) else shuffle (.deck p)

def legalRemove (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ s.CanRemove p value

def trim (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  remove p value
  if 1 < count then later p (.trim (count - 1))

/-- The value is the number of the card itself, because its place in the deck says nothing to the
player. 只能找基本牌和技能牌. -/
def legalSeek (s : State) (p : Pid) (level : Nat) (value : Int) : Bool :=
  value = 0 ∨ (cardOf value).any fun card =>
    (card.isBasic ∨ card.isSkill) ∧ card.level ≤ level ∧ card ∈ s.pile (.deck p)

def seek (p : Pid) (value : Int) : Rule Unit := do
  if let some card := cardOf value then
    if let some index := ((← table).pile (.deck p)).idxOf? card then moveCard (.deck p) index (.hand p)
  shuffle (.deck p)

def legalSell (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ (0 < value ∧ s.CanRemove p value)

def sell (p : Pid) (count removed : Nat) (value : Int) : Rule Unit := do
  if 0 < value then remove p value
  let removed := if 0 < value then removed + 1 else removed
  if 0 < value ∧ 1 < count then later p (.sell (count - 1) removed) else draw p removed

def legalFlame (s : State) (p : Pid) (level : Nat) (value : Int) : Bool :=
  value = 0 ∨ (s.CanRemove p value ∧ (s.chosen p value).any fun card => card.level ≤ level)

def flame (p : Pid) (value : Int) : Rule Unit := do
  if value ≠ 0 then remove p value

def legalRecall (s : State) (p : Pid) (level : Nat) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ ((s.pile (.discard p))[value.toNat - 1]?).any fun card =>
    card.isBasic ∧ card.level ≤ level)

def bringBack (p : Pid) (value : Int) : Rule Unit := do
  if 0 < value then moveCard (.discard p) (value.toNat - 1) (.hand p)

end TwistedFables.Relics
