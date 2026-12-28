import TwistedFables.Rule

/-!
# What characters change about the general rules

Every character has cards that bend a general rule as long as they are in force: how much
a basic card is worth, how far an attack reaches, how much damage arrives. They are all
here, each with the text of its card, so that the general rules in `Blocks.lean` can be
read without looking for exceptions.
-/

namespace TwistedFables

/-! ## The metamorphosis cards by name -/

namespace Card

abbrev overloadBurn : Card := .morph .redHood .attack false       -- 過載燃燒
abbrev hoodSystem : Card := .morph .redHood .defense false        -- 兜帽系統
abbrev mutantSense : Card := .morph .redHood .move false          -- 變異感應
abbrev onboardCache : Card := .morph .redHood .attack true        -- 板載緩存
abbrev crystalCoffin : Card := .morph .snowWhite .attack false    -- 水晶之棺
abbrev fallenCalamity : Card := .morph .snowWhite .defense false  -- 墮落之劫
abbrev toxicEclipse : Card := .morph .snowWhite .move false       -- 劇毒之蝕
abbrev purestPoison : Card := .morph .snowWhite .attack true      -- 至純之毒
abbrev bloodletting : Card := .morph .sleepingBeauty .attack false    -- 放血療法
abbrev bloodGift : Card := .morph .sleepingBeauty .defense false      -- 血祭之禮
abbrev mentalBarrier : Card := .morph .sleepingBeauty .move false     -- 精神屏障
abbrev forcedTreatment : Card := .morph .sleepingBeauty .attack true  -- 強制治療
abbrev offWithHerHead : Card := .morph .alice .attack false       -- 砍掉她的頭
abbrev wonderland : Card := .morph .alice .defense false          -- 仙境降臨
abbrev allMadHere : Card := .morph .alice .move false             -- 我們全是瘋子
abbrev showBegins : Card := .morph .alice .attack true            -- 開始我的表演
abbrev kiThroughBody : Card := .morph .mulan .attack false        -- 氣慣全身
abbrev masterOfFate : Card := .morph .mulan .defense false        -- 主宰命運
abbrev straightAhead : Card := .morph .mulan .move false          -- 長驅直入
abbrev calmBeforeStorm : Card := .morph .mulan .attack true       -- 暴風前夕
abbrev punishment : Card := .morph .kaguya .attack false          -- 懲戒時刻
abbrev bloodMoon : Card := .morph .kaguya .defense false          -- 血色月光
abbrev spiritualInstinct : Card := .morph .kaguya .move false     -- 靈性本能
abbrev moonlitMeditation : Card := .morph .kaguya .attack true    -- 月下沉思
abbrev stormEclipse : Card := .morph .mermaid .attack false       -- 暴風之蝕
abbrev mysticResonance : Card := .morph .mermaid .defense false   -- 神秘共鳴
abbrev daughterOfTheSea : Card := .morph .mermaid .move false     -- 海的女兒
abbrev darkTide : Card := .morph .mermaid .attack true            -- 暗潮湧動
abbrev painfulRitual : Card := .morph .matchGirl .attack false    -- 痛苦的儀式
abbrev indulgentDesire : Card := .morph .matchGirl .defense false -- 放縱的渴望
abbrev devilsGaze : Card := .morph .matchGirl .move false         -- 魔鬼的凝視
/-- 火焰的捉弄, 欲望的捉弄 and 命運的捉弄. -/
abbrev prank (slot : Slot) : Card := .morph .matchGirl slot true
abbrev killCommand : Card := .morph .dorothy .attack false        -- 殺戮指令
abbrev beyondMachine : Card := .morph .dorothy .defense false     -- 超越機器
abbrev licenseToExecute : Card := .morph .dorothy .move false     -- 獲准極刑
abbrev nowhereToHide : Card := .morph .dorothy .attack true       -- 無所遁形
abbrev handOfFate : Card := .morph .scheherazade .attack false        -- 命運之手
abbrev rewrittenDesire : Card := .morph .scheherazade .defense false  -- 改寫欲望
abbrev rebuiltThought : Card := .morph .scheherazade .move false      -- 重組思想
abbrev taleWeaver : Card := .morph .scheherazade .attack true         -- 童話編織者

/-- The mermaid's ultimates stay in force like metamorphosis cards. -/
abbrev revival : Card := .ultimate .mermaid 1           -- 人魚復興
abbrev ancientAwakening : Card := .ultimate .mermaid 2  -- 遠古甦醒
abbrev purifyingTide : Card := .ultimate .mermaid 3     -- 淨化之潮

end Card

namespace State

/-! ## The mermaid -/

/-- 觸手可以位於同個格子. -/
def tentaclesAt (s : State) (mermaid : Pid) (cell : Nat) : Nat := (s.player mermaid).tentacles.count cell

/-- `who` stands on a cell with a tentacle. -/
def OnTentacle (s : State) (mermaid who : Pid) : Prop :=
  s.SameLane mermaid who ∧ (s.player who).cell ∈ (s.player mermaid).tentacles

instance (s : State) (mermaid who : Pid) : Decidable (s.OnTentacle mermaid who) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- 遠古甦醒: 你的技能牌永久的變為他們相同等級的需求基本牌. -/
def Awakened (s : State) (p : Pid) : Prop := s.Has p .ancientAwakening

instance (s : State) (p : Pid) : Decidable (s.Awakened p) := inferInstanceAs (Decidable (s.Has _ _))

/-- 淨化之潮: 當對手因任何原因進入到一個觸手所在的格子時，他失去X點生命，X等於這個格子上觸手的數量. -/
def toll (s : State) (mermaid who : Pid) : Nat :=
  if s.Has mermaid .purifyingTide then s.tentaclesAt mermaid (s.player who).cell else 0

/-- 神秘共鳴: 當你位於一個觸手所在的格子時，對手每次對你造成的傷害-1.
遠古甦醒: 對手每次對你造成的傷害-X，X等於你角色卡上觸手的數量. -/
def reduction (s : State) (p : Pid) : Nat :=
  (if s.Has p .mysticResonance ∧ s.OnTentacle p p then 1 else 0) + (s.things p).carried

/-- 攻擊: 射程1. 暴風之蝕: 對手位於一個觸手所在的格子時，你可以忽略射程1的限制對他使用攻擊行動. -/
def attackRange (s : State) (p : Pid) : Nat :=
  if s.Has p .stormEclipse ∧ s.OnTentacle p (s.foe p) then s.cells else 1

/-! ## What a card is worth as a basic card -/

/-- Whether a card is of the kind that a slot asks for. 通用牌視做lv1的任意基本牌, and so does a
match, unless 火焰的捉弄, 欲望的捉弄 or 命運的捉弄 forbids it. -/
def Fits (s : State) (card : Card) (slot : Slot) : Prop :=
  match card with
  | .basic other _ => other = slot
  | .general => True
  | .fire => ∀ q ∈ pids, s.Alive q → ¬ s.Has q (.prank slot)
  | _ => False

instance (s : State) (card : Card) (slot : Slot) : Decidable (s.Fits card slot) := by
  unfold Fits; split <;> infer_instance

/-- 懲戒時刻: 每回合限一次，在你的回合內，你可以將一張防禦牌當作一張相同等級的攻擊牌來使用. -/
def MayJudge (s : State) (p : Pid) : Prop :=
  s.turnPlayer = p ∧ ¬ (s.things p).judged ∧ s.Has p .punishment

instance (s : State) (p : Pid) : Decidable (s.MayJudge p) := inferInstanceAs (Decidable (_ ∧ _))

/-- The level at which a player can play the card in a slot, if at all. -/
def basicLevel (s : State) (p : Pid) (card : Card) (slot : Slot) : Option Nat :=
  if s.Fits card slot then some card.level
  else match card with
    | .basic .defense level => if slot = .attack ∧ s.MayJudge p then some level else none
    | .skill .mermaid other level => if other = slot ∧ s.Awakened p then some level else none
    | _ => none

/-- A card that may be discarded where a card of a slot is asked for. For the awakened mermaid her
skill cards are such cards. -/
def CountsAs (s : State) (p : Pid) (card : Card) (slot : Slot) : Prop :=
  s.Fits card slot ∨ (s.Awakened p ∧ card.BelongsTo .mermaid ∧ card.isSkill ∧ card.slot = slot)

instance (s : State) (p : Pid) (card : Card) (slot : Slot) : Decidable (s.CountsAs p card slot) :=
  inferInstanceAs (Decidable (_ ∨ _))

/-- 基本牌, as somebody shows them. -/
def IsBasicFor (s : State) (p : Pid) (card : Card) : Prop :=
  card.isBasic ∨ (s.Awakened p ∧ card.BelongsTo .mermaid ∧ card.isSkill)

instance (s : State) (p : Pid) (card : Card) : Decidable (s.IsBasicFor p card) :=
  inferInstanceAs (Decidable (_ ∨ _))

/-- 紅心皇后: 攻擊牌的攻擊值+1, 移動牌的移動值-1. 瘋帽子: 防禦牌的防禦值+1, 攻擊牌的攻擊值-1.
柴郡貓: 移動牌的移動值+1, 防禦牌的防禦值-1. -/
def identityBonus : Option Identity → Slot → Int
  | some .redQueen, .attack => 1
  | some .redQueen, .move => -1
  | some .madHatter, .defense => 1
  | some .madHatter, .attack => -1
  | some .cheshireCat, .move => 1
  | some .cheshireCat, .defense => -1
  | _, _ => 0

/-- 精彩的奇妙日: 直到本回合結束前，你的攻擊牌、防禦牌、移動牌的值+1. -/
def valueBonus (s : State) (p : Pid) (slot : Slot) : Int :=
  identityBonus (s.things p).identity slot + if (s.things p).wonderful then 1 else 0

/-- The value of a card played in a slot: the O of the card texts. -/
def basicValue (s : State) (p : Pid) (card : Card) (slot : Slot) : Option Nat :=
  (s.basicLevel p card slot).map fun level => (level + s.valueBonus p slot).toNat

/-- The energy that an action earns with the card does not depend on Alice's identity, and a
match earns none. -/
def basicEnergy (s : State) (p : Pid) (card : Card) (slot : Slot) : Nat :=
  if card = .fire then 0 else (s.basicLevel p card slot).getD 0

/-- 放血療法: 每回合限一次，你可以選擇失去2/4/6點生命，將其視作你打出一張Lv1/Lv2/Lv3的基本牌.
Nobody pays with the last life. -/
def CanBleed (s : State) (p : Pid) (level : Nat) : Prop :=
  1 ≤ level ∧ level ≤ 3 ∧ ¬ (s.things p).bled ∧ 2 * level < (s.player p).life ∧ s.Has p .bloodletting

instance (s : State) (p : Pid) (level : Nat) : Decidable (s.CanBleed p level) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- Dorothy: 在你使用一個技能後可以立即使用另一個技能並且只打出技能牌而不為他打出基本牌. -/
def CanSkipBasic (s : State) (p : Pid) : Prop :=
  (s.player p).character = .dorothy ∧ s.previous.kind = .skill

instance (s : State) (p : Pid) : Decidable (s.CanSkipBasic p) := inferInstanceAs (Decidable (_ ∧ _))

/-! ## How far a card reaches -/

/-- The highest level among the skill cards of a hand. -/
def bestSkill (cards : List Card) : Nat :=
  cards.foldl (fun best card => if card.isSkill then max best card.level else best) 0

/-- 變異感應: 當你使用一個移動技能或是攻擊技能時，可以捨棄至多一張技能牌來獲得射程+X. This is the
most that it can add, when `rest` is what else is in the hand. -/
def extraRange (s : State) (p : Pid) (card : Card) (rest : List Card) : Nat :=
  if card.slot ≠ .defense ∧ s.Has p .mutantSense then bestSkill rest else 0

/-- Whether the enemy is close enough for a skill that is played with a value of `o`. -/
def Reaches (s : State) (p : Pid) (card : Card) (rest : List Card) (o : Nat) : Prop :=
  match card.range o with
  | none => True
  | some range => s.InRange p (range + s.extraRange p card rest)

instance (s : State) (p : Pid) (card : Card) (rest : List Card) (o : Nat) :
    Decidable (s.Reaches p card rest o) := by
  unfold Reaches; split <;> infer_instance

/-- The same for the skill at an index of the hand. -/
def SkillReaches (s : State) (p : Pid) (index o : Nat) : Prop :=
  match (s.hand p)[index]? with
  | none => False
  | some card => s.Reaches p card ((s.hand p).eraseIdx index) o

instance (s : State) (p : Pid) (index o : Nat) : Decidable (s.SkillReaches p index o) := by
  unfold SkillReaches; split <;> infer_instance

/-! ## Relics -/

/-- Whether a relic can still bring cards of the discard pile back into the deck in this turn, either by its
effect or because it takes more cards than the deck has. -/
def MayRecycle (s : State) (p : Pid) : Bool :=
  !s.relicUsed && (List.finRange 11).any fun cell =>
    match s.pile (.beside cell) with
    | [.relic .tales] => true
    | [.relic relic] =>
      relic ∈ [.treasures, .cow, .pages, .fairest, .spying] ∧ (s.pile (.deck p)).length < 3
    | _ => false

/-! ## Scheherazade -/

/-- 多個命運標記可以被放置到同一個供應牌庫上. -/
def tokensOn (s : State) (p : Pid) (shop : Shop) : Nat :=
  (s.player p).tokens.countP fun token => token.shop = some shop

/-- 浸沒之網, 沈迷之網, 消融之網: 持續：當一個對手購買一張牌時該供應牌庫上每有一枚命運TOKEN則他必須
額外花費1點能量. Several nets at once count once. -/
def surcharge (s : State) (p : Pid) (shop : Shop) : Nat :=
  if (s.things p).effects.any fun effect => effect.card.isSkill && effect.card.slot == .defense
  then s.tokensOn p shop else 0

/-! ## The Match Girl -/

/-- 當對手使用一張火柴牌（包含捨棄）你獲得一點能量, and one more for each of 火焰的捉弄, 欲望的捉弄 and
命運的捉弄. -/
def matchEnergy (s : State) (p : Pid) : Nat :=
  1 + s.morphs p (.prank .attack) + s.morphs p (.prank .defense) + s.morphs p (.prank .move)

/-! ## Supplies -/

/-- The supply that a value of the buy decision stands for: 1 to 10 are the basic cards, -1,
-2 and -3 the player's own attack, defense and move skills. -/
def shopOf (p : Pid) (value : Int) : Option Shop :=
  if h : 1 ≤ value ∧ value ≤ 10 then some (.basic ⟨value.toNat - 1, by omega⟩)
  else match value with
    | -1 => some (.skills p .attack)
    | -2 => some (.skills p .defense)
    | -3 => some (.skills p .move)
    | _ => none

def _root_.TwistedFables.Shop.zone : Shop → Zone
  | .basic kind => .supply kind
  | .skills owner slot => .skills owner slot

/-- What the next card of a supply costs a player. -/
def price (s : State) (p : Pid) (shop : Shop) : Option Nat :=
  (s.pile shop.zone).getLast?.map fun card =>
    card.cost + ((pids.filter fun q => s.Opposes q p).map fun q => s.surcharge q shop).sum

/-- The supply that a card of a player came from. -/
def origin (s : State) (owner : Pid) (card : Card) : Option Shop :=
  match card with
  | .skill who slot _ => if who = (s.player owner).character then some (.skills owner slot) else none
  | _ => ((List.finRange 10).find? fun kind => basicCard kind = card).map .basic

end State
end TwistedFables
