/-!
# The cards in the box

What is printed on a card apart from its effect: level, price, range and to whom it
belongs. The effects are in the files of the characters and in `Relics.lean`.
-/

namespace TwistedFables

inductive Character where
  | redHood | snowWhite | sleepingBeauty | alice | mulan
  | kaguya | mermaid | matchGirl | dorothy | scheherazade
deriving Repr, DecidableEq, Inhabited

/-- What a card is played as, and which supply a skill card comes from. -/
inductive Slot where
  | attack | defense | move
deriving Repr, DecidableEq, Inhabited

inductive Relic where
  /-- The ten of the printed game. -/
  | command | thirst | treasures | tales | snack | dreams | wand | fairest | cow | spying
  /-- Our own ten. -/
  | energy | shield | pages | chalice | altar | horn | circle | throne | flame | mirror
deriving Repr, DecidableEq, Inhabited

inductive Card where
  /-- 攻擊牌, 防禦牌 and 移動牌. -/
  | basic (slot : Slot) (level : Nat)
  /-- 通用牌. -/
  | general
  | skill (owner : Character) (slot : Slot) (level : Nat)
  | ultimate (owner : Character) (number : Nat)
  /-- 蛻變牌: one in the middle of each skill supply, and one at the bottom. -/
  | morph (owner : Character) (slot : Slot) (bottom : Bool)
  /-- 中毒牌. -/
  | poison (level : Nat)
  /-- 火柴. -/
  | fire
  | relic (relic : Relic)
  /-- The back of a card that a player cannot see. No card of the box. -/
  | unknown
deriving Repr, DecidableEq, Inhabited

namespace Card

def level : Card → Nat
  | basic _ level | skill _ _ level | poison level => level
  | general | fire => 1
  | _ => 0

/-- 購買費用. -/
def cost : Card → Nat
  | basic _ 1 => 1
  | basic _ 2 => 3
  | basic _ 3 => 6
  | general => 2
  | skill _ _ 2 => 2
  | skill _ _ 3 => 4
  | _ => 0

/-- 基本牌. Matches are played like a general card but are none. -/
def isBasic : Card → Bool
  | basic _ _ | general => true
  | _ => false

def isSkill : Card → Bool
  | skill _ _ _ => true
  | _ => false

def isUltimate : Card → Bool
  | ultimate _ _ => true
  | _ => false

def isPoison : Card → Bool
  | poison _ => true
  | _ => false

def isMorph : Card → Bool
  | morph _ _ _ => true
  | _ => false

/-- The slot of a skill card. -/
def slot : Card → Slot
  | skill _ slot _ | basic slot _ | morph _ slot _ => slot
  | _ => .attack

def BelongsTo (card : Card) (who : Character) : Prop :=
  match card with
  | skill owner _ _ | ultimate owner _ | morph owner _ _ => owner = who
  | _ => False

instance (card : Card) (who : Character) : Decidable (card.BelongsTo who) := by
  cases card <;> unfold BelongsTo <;> infer_instance

/-- 射程: the enemy has to be this close, or else the card cannot be used at all. The value
`o` of the basic card counts where the text says 射程X+O. `none` when the card names no range. -/
def range (card : Card) (o : Nat) : Option Nat :=
  match card with
  | skill .redHood _ level => some level
  | skill .snowWhite .move level => some (level - 1 + o)
  | skill .snowWhite _ _ => some 1
  | skill .sleepingBeauty .attack _ => some 1
  | skill .sleepingBeauty .move level => some (level + 1)
  | skill .alice .attack level => some level
  | skill .mulan .attack _ | skill .mulan .move _ => some 1
  | skill .kaguya .attack _ => some 1
  | skill .kaguya .move _ => some o
  | skill .mermaid .attack level => some level
  | skill .matchGirl .attack _ => some 1
  | skill .matchGirl .move level => some level
  | skill .dorothy .attack _ => some 1
  | skill .dorothy .defense level => some (5 + level)
  | skill .dorothy .move level => some (level + o)
  | skill .scheherazade .attack level | skill .scheherazade .move level => some level
  | ultimate .redHood 3 => some 3
  | ultimate .snowWhite 1 | ultimate .snowWhite 2 => some 1
  | ultimate .snowWhite 3 => some 3
  | ultimate .alice 3 => some 3
  | ultimate .mulan 3 => some 1
  | ultimate .matchGirl 1 => some 1
  | ultimate .matchGirl 2 => some 3
  | ultimate .dorothy 1 => some 1
  | ultimate .scheherazade _ => some 3
  | _ => none

/-- The metamorphosis card at the bottom of a skill supply. Only the Match Girl has three
different ones. -/
def bottomMorph (who : Character) (slot : Slot) : Card :=
  if who = .matchGirl then .morph who slot true else .morph who .attack true

end Card

def Slot.number : Slot → Nat
  | .attack => 0 | .defense => 1 | .move => 2

def slots : List Slot := [.attack, .defense, .move]

/-- The ten kinds of cards that everybody can buy, in the order of the supplies. -/
def basicCard (kind : Fin 10) : Card :=
  match kind with
  | 0 => .basic .attack 1 | 1 => .basic .attack 2 | 2 => .basic .attack 3
  | 3 => .basic .defense 1 | 4 => .basic .defense 2 | 5 => .basic .defense 3
  | 6 => .basic .move 1 | 7 => .basic .move 2 | 8 => .basic .move 3
  | 9 => .general

/-- 初始生命, 護盾上限 and 必殺閥值. -/
structure Values where
  life : Nat
  defense : Nat
  gate : Nat
deriving Repr, DecidableEq

def Character.values : Character → Values
  | .redHood => ⟨30, 6, 15⟩
  | .snowWhite => ⟨34, 6, 17⟩
  | .sleepingBeauty => ⟨42, 6, 21⟩
  | .alice => ⟨32, 6, 16⟩
  | .mulan => ⟨34, 3, 17⟩
  | .kaguya => ⟨32, 6, 16⟩
  | .mermaid => ⟨36, 3, 18⟩
  | .matchGirl => ⟨36, 6, 18⟩
  | .dorothy => ⟨40, 6, 20⟩
  | .scheherazade => ⟨36, 6, 18⟩

/-- 五十張遺跡牌: five of each. Our own come on top when the players want them. The order
only matters because shuffling starts from it. -/
def relicCards (custom : Bool) : List Card :=
  let own : List Relic := [.energy, .shield, .pages, .chalice, .altar, .horn, .circle, .throne, .flame, .mirror]
  let printed : List Relic := [.command, .thirst, .treasures, .tales, .snack, .dreams, .wand, .fairest, .cow, .spying]
  ((if custom then own else []) ++ printed).flatMap fun relic => List.replicate 5 (.relic relic)

/-! ## Card numbers

The number of a card in `assets/cardData.json`. A player who looks for a card in the deck
names it by this number. -/

def Character.number : Character → Nat
  | .redHood => 0 | .snowWhite => 1 | .sleepingBeauty => 2 | .alice => 3 | .mulan => 4
  | .kaguya => 5 | .mermaid => 6 | .matchGirl => 7 | .dorothy => 8 | .scheherazade => 9

def Relic.number : Relic → Nat
  | .energy => 177 | .shield => 178 | .pages => 179 | .chalice => 180 | .altar => 181
  | .horn => 182 | .circle => 183 | .throne => 184 | .flame => 185 | .mirror => 186
  | .command => 187 | .thirst => 188 | .treasures => 189 | .tales => 190 | .snack => 191
  | .dreams => 192 | .wand => 193 | .fairest => 194 | .cow => 195 | .spying => 196

def Card.number : Card → Nat
  | .basic slot level => 3 * slot.number + level
  | .general => 10
  | .skill owner slot level => 11 + 12 * owner.number + 3 * slot.number + (level - 1)
  | .ultimate owner n => 20 + 12 * owner.number + (n - 1)
  | .poison level => 130 + level
  | .fire => 134
  | .morph owner slot bottom =>
    let before := 135 + 4 * owner.number + (if owner.number > 7 then 2 else 0)
    if bottom then before + 3 + slot.number else before + slot.number
  | .relic r => r.number
  | .unknown => 0

def characters : List Character :=
  [.redHood, .snowWhite, .sleepingBeauty, .alice, .mulan, .kaguya, .mermaid, .matchGirl, .dorothy, .scheherazade]

/-- Every kind of card, in the order of the numbers. -/
def allCards : List Card :=
  (List.finRange 10).map basicCard ++
  (characters.flatMap fun who =>
    (slots.flatMap fun slot => [1, 2, 3].map fun level => .skill who slot level) ++
      [1, 2, 3].map fun n => .ultimate who n) ++
  [.poison 1, .poison 2, .poison 3, .fire] ++
  (characters.flatMap fun who =>
    (slots.map fun slot => .morph who slot false) ++
      if who = .matchGirl then slots.map fun slot => .morph who slot true else [.morph who .attack true]) ++
  ((relicCards true).eraseDups)

/-- The card with a number. -/
def cardOf (number : Int) : Option Card := if number < 1 then none else allCards[number.toNat - 1]?

end TwistedFables
