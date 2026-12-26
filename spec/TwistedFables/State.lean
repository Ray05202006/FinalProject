import TwistedFables.Cards

/-!
# Everything that is on the table

Players, cells and lanes count from 0. All cards lie in zones, and a zone is a list of
cards whose last card is the top. What still has to be done stands in the agenda.
-/

namespace TwistedFables

/-- Four seats. In a duel the seats 2 and 3 are empty: nobody there is ever alive. -/
abbrev Pid := Fin 4

def pids : List Pid := [0, 1, 2, 3]

/-! ## Cards -/

/-- Every place where a card can be. -/
inductive Zone where
  | hand (p : Pid)
  | deck (p : Pid)
  | discard (p : Pid)
  /-- 出牌區域. -/
  | play (p : Pid)
  /-- Cards with 持續, together with the basic cards that paid for them. -/
  | lasting (p : Pid)
  /-- 蛻變牌區域. -/
  | morphs (p : Pid)
  | skills (p : Pid) (slot : Slot)
  | ultimates (p : Pid)
  /-- 中毒牌庫 or 火柴牌庫, beside the character that brings it. -/
  | box (p : Pid)
  /-- What lies on each of the three copies of 板載緩存. -/
  | cache (p : Pid) (copy : Fin 3)
  /-- 基本供應牌庫. -/
  | supply (kind : Fin 10)
  /-- Out of the game. -/
  | removed
  /-- Lifted from a deck while somebody decides about them. -/
  | revealed
  | relicDeck
  | relicDiscard
  | beside (cell : Fin 11)
deriving Repr, DecidableEq

/-- The places that belong to a player. -/
def Zone.own (p : Pid) : List Zone :=
  [.hand p, .deck p, .discard p, .play p, .lasting p, .morphs p, .skills p .attack, .skills p .defense,
    .skills p .move, .ultimates p, .box p, .cache p 0, .cache p 1, .cache p 2]

def Zone.all : List Zone :=
  pids.flatMap Zone.own ++ (List.finRange 10).map Zone.supply ++
    [Zone.removed, .revealed, .relicDeck, .relicDiscard] ++ (List.finRange 11).map Zone.beside

/-! ## Players -/

/-- 紅心皇后, 瘋帽子, 柴郡貓. -/
inductive Identity where
  | redQueen | madHatter | cheshireCat
deriving Repr, DecidableEq, Inhabited

/-- The next `times` attack actions of this turn do `rise` more damage. -/
structure Burst where
  times : Nat
  rise : Nat
deriving Repr, DecidableEq, Inhabited

/-- A card with 持續 that is in force until the next clean-up. -/
structure Effect where
  card : Card
  /-- The value of the basic card that went with it. -/
  o : Nat
deriving Repr, DecidableEq, Inhabited

/-- A supply that a player's opponents buy from. -/
inductive Shop where
  | basic (kind : Fin 10)
  | skills (owner : Pid) (slot : Slot)
deriving Repr, DecidableEq, Inhabited

/-- 命運 TOKEN. -/
structure Token where
  /-- `none` until its place has been chosen. -/
  shop : Option Shop
  red : Bool
  /-- Where it lay when the turn began. -/
  before : Option Shop
deriving Repr, DecidableEq, Inhabited

/-- What the characters keep track of, without any limit of its own. -/
structure Things where
  effects : List Effect := []
  /-- 板載緩存: copies that a card was put on in this turn. -/
  stored : List (Fin 3) := []
  /-- 覺醒 TOKEN. -/
  awaken : Nat := 0
  awake : Bool := false
  /-- 白日夢魘: cards that may still be drawn. -/
  daydream : Nat := 0
  /-- 放血療法 and 血祭之禮, once each turn. -/
  bled : Bool := false
  gifted : Bool := false
  bursts : List Burst := []
  identity : Option Identity := none
  /-- 精彩的奇妙日. -/
  wonderful : Bool := false
  /-- 無休止的派對, and how many in a row. -/
  party : Bool := false
  parties : Nat := 0
  /-- 仙境降臨 has been used by the skill in progress. -/
  wonderland : Bool := false
  /-- Cards that ki may still buy at the end of this turn. -/
  kiDraw : Nat := 0
  /-- 氣沖雲霄. -/
  soaring : Bool := false
  /-- 炙熱的竹刀: neither takes damage nor loses life. -/
  untouchable : Bool := false
  /-- 懲戒時刻 and 靈性本能, once each turn. -/
  judged : Bool := false
  instinct : Bool := false
  /-- Tentacles on the character card after 遠古甦醒. -/
  carried : Nat := 0
  /-- A match has been put on the enemy's deck in this turn. -/
  planted : Bool := false
  /-- The first turn of Scheherazade has begun. -/
  opened : Bool := false
deriving Repr, DecidableEq, Inhabited

structure Player where
  character : Character := .redHood
  team : Fin 2 := 0
  lane : Fin 2 := 0
  cell : Nat := 0
  /-- The opponent that cards mean by "the enemy". -/
  foe : Pid := 0
  life : Nat := 0
  maxLife : Nat := 0
  defense : Nat := 0
  maxDefense : Nat := 0
  /-- An ultimate card comes when life first falls to this value or below. -/
  gate : Nat := 0
  ultimateTaken : Bool := false
  energy : Nat := 0
  ki : Nat := 0
  combo : Nat := 0
  /-- The cells of the mermaid's tentacles, which are in the same lane as she is. -/
  tentacles : List Nat := []
  tokens : List Token := []
  things : Things := {}
deriving Repr, DecidableEq, Inhabited

/-! ## What is being done -/

inductive UseKind where
  | none | action | skill | ultimate
deriving Repr, DecidableEq, Inhabited

/-- The action, skill or ultimate that is being carried out. -/
structure Use where
  kind : UseKind := .none
  player : Pid := 0
  slot : Slot := .attack
  card : Card := .unknown
  /-- The basic card that was played with a skill. -/
  paid : Option Card := .none
  level : Nat := 0
  /-- The value of the basic cards played for it, the O of the card texts. -/
  o : Nat := 0
  /-- Energy that an action earns. -/
  energy : Nat := 0
  /-- Awaken tokens spent on it, the ⬖ of the card texts. -/
  awaken : Nat := 0
  rangeBonus : Nat := 0
  /-- Extra damage, or extra cells for a move action. -/
  bonus : Nat := 0
  /-- Damage that it has done to enemies. -/
  dealt : Nat := 0
deriving Repr, DecidableEq, Inhabited

/-- Where a token may go, apart from the supply that it lies on. -/
inductive Where where
  | anywhere
  /-- 不同的: only where no token lies. -/
  | empty
  /-- 移動之前沒有命運TOKEN的牌庫. -/
  | emptyBefore
deriving Repr, DecidableEq, Inhabited

/-- What can stand in the agenda. The first group waits for a decision of its player. -/
inductive Task where
  | mulligan | menu | focus
  | playBasic (played : Nat)
  | moveDirection (distance : Nat)
  | chooseSkill
  | payBasic (skill : Nat)
  | chooseUltimate | takeUltimate | buy | usePoison | useMorph
  | discard (count : Nat)
  | knockBack (most : Nat)
  | stepBeside
  | moveEnemy (most : Nat)
  | keepRevealed (owner : Pid) (left : Nat)
  | switchLane
  | applyEffect (card : Card) (x : Nat)
  -- relics
  | pickRelic
  | useRelic (cell : Fin 11)
  | relicRemove (level : Nat) | relicRecall (level : Nat)
  | retell (count : Nat) | trim (count : Nat) | seek (level : Nat) | sell (count removed : Nat)
  -- Little Red Riding Hood
  | overload | sense | hood
  | storeCard (copy : Fin 3)
  | devour (count : Nat)
  -- Snow White
  | handOutPoison (most : Nat) | buryPoison (count : Nat) | brew (count : Nat)
  -- Sleeping Beauty
  | hurtSelf (most : Nat) | spendAwaken | bloodGift (level : Nat) | wakeUp
  -- Alice
  | chooseIdentity | become (identity : Identity)
  | showCard (count last : Nat) | copyShown
  | removeBasic (level count gone : Nat) | gainBasic (level count : Nat)
  | glide (distance cards : Nat) | sendCard (count : Nat)
  -- Mulan
  | spendKi | kiDraw (most : Nat) | switchSide | redraw | kiGuard | discardAtEdge
  -- Kaguya
  | purge | retaliate | pullBeside (optional : Bool) | stackRevealed (left : Nat)
  -- the mermaid
  | placeTentacle | rideTentacle (defense : Nat)
  | pickTentacle (distance : Nat) (optional : Bool) | moveTentacle (distance which : Nat)
  | tentacleFuel
  -- the Match Girl
  | boost | tradeLife (most : Nat) | recycleMatches (most level : Nat) | drift | curse
  -- Dorothy
  | packUltimate | combo (skill : Nat) | swapBasic (count gone : Nat) | execute (cells : Nat)
  | spendCombo (card : Card)
  -- Scheherazade
  | placeToken (token : Nat) (place : Where) | flipToken (count : Nat) (stronger : Bool)
  | moveToken (count : Nat) | eraseSupply (card : Card)
  -- what happens by itself
  | openingHand (cards : Nat)
  | startTurn | cleanUp | endTurn | drawPhase | afterDraw | nextTurn
  | resolveAction | resolveSkill | resolveUltimate (card : Card) | useDone
  /-- 系統入侵: carries out the use once more. -/
  | useAgain
  | damage (source : Pid) (amount : Nat) | takeDamage (source : Pid)
  | draw (cards : Nat)
  | strike (range damage : Nat)
  | pushBack (cells : Nat) | pull (cells : Nat)
  | aliceStrike | tide (level : Nat)
deriving Repr, DecidableEq, Inhabited

/-- Whether nobody has to decide anything. -/
def Task.isAutomatic : Task → Bool
  | openingHand _ | startTurn | cleanUp | endTurn | drawPhase | afterDraw | nextTurn
  | resolveAction | resolveSkill | resolveUltimate _ | useDone | useAgain | damage _ _ | takeDamage _
  | draw _ | strike _ _ | pushBack _ | pull _ | aliceStrike | tide _ => true
  | _ => false

/-- The steps between two cards. Only there does "the enemy" change to somebody else. -/
def Task.endsCard : Task → Bool
  | menu | endTurn | nextTurn | startTurn => true
  | _ => false

structure Step where
  /-- Who decides or acts. -/
  who : Pid
  task : Task
deriving Repr, DecidableEq, Inhabited

/-! ## The whole table -/

structure State where
  /-- 2v2 instead of a duel. -/
  teams : Bool
  /-- The length of the board. -/
  cells : Nat
  player : Pid → Player
  pile : Zone → List Card
  /-- Who starts the game. The seats follow each other in the order of their numbers. -/
  first : Pid
  /-- How many turns have passed on to the next seat, modulo the number of seats. -/
  seat : Nat
  turnPlayer : Pid
  turnNumber : Nat
  /-- The winning team, once the game is over. -/
  winner : Option (Fin 2)
  /-- Who was defeated last while the game went on. -/
  lastFallen : Option Pid
  /-- Something has been done in this turn, so that 專注 is no longer possible. -/
  acted : Bool
  relics : Bool
  /-- Once each turn. -/
  relicUsed : Bool
  /-- Copies of the cards that somebody shows from the hand. The cards stay there. -/
  shown : List Card
  use : Use
  /-- The action or skill just before, as long as nothing else happened since. -/
  previous : Use
  /-- Damage that is still being answered. -/
  incoming : Nat
  /-- What remains to be done, next step first. -/
  agenda : List Step
  /-- What the rule in progress wants to be done after it, in this order. -/
  coming : List Step
  /-- Where chance comes from: numbers from 0 to 2^32 - 1. The theorems hold for all of them. -/
  luck : Nat → Nat
  /-- How many of them have been used. -/
  drawn : Nat

namespace State

def update (s : State) (p : Pid) (change : Player → Player) : State :=
  { s with player := fun q => if q = p then change (s.player q) else s.player q }

def setPile (s : State) (z : Zone) (cards : List Card) : State :=
  { s with pile := fun y => if y = z then cards else s.pile y }

def things (s : State) (p : Pid) : Things := (s.player p).things

def hand (s : State) (p : Pid) : List Card := s.pile (.hand p)

/-- How many copies of a metamorphosis card (or of an ultimate that stays) a player has in force. -/
def morphs (s : State) (p : Pid) (card : Card) : Nat := (s.pile (.morphs p)).count card

def Has (s : State) (p : Pid) (card : Card) : Prop := card ∈ s.pile (.morphs p)

instance (s : State) (p : Pid) (card : Card) : Decidable (s.Has p card) :=
  inferInstanceAs (Decidable (_ ∈ _))

/-! ### Who is there -/

def Alive (s : State) (p : Pid) : Prop := 0 < (s.player p).life

instance (s : State) (p : Pid) : Decidable (s.Alive p) := inferInstanceAs (Decidable (0 < _))

def foe (s : State) (p : Pid) : Pid := (s.player p).foe

def SameLane (s : State) (p q : Pid) : Prop := (s.player p).lane = (s.player q).lane

instance (s : State) (p q : Pid) : Decidable (s.SameLane p q) := inferInstanceAs (Decidable (_ = _))

/-- `q` is an opponent of `p` who is still in the game. -/
def Opposes (s : State) (q p : Pid) : Prop := (s.player q).team ≠ (s.player p).team ∧ s.Alive q

instance (s : State) (p q : Pid) : Decidable (s.Opposes q p) := inferInstanceAs (Decidable (_ ∧ _))

/-- The living players of a team. -/
def living (s : State) (team : Fin 2) : List Pid :=
  pids.filter fun p => (s.player p).team = team ∧ s.Alive p

/-- The team that has won: nobody of another team is left. -/
def lastTeam (s : State) : Option (Fin 2) :=
  match pids.filter fun p => s.Alive p with
  | [] => none
  | p :: _ => if ∀ q ∈ pids, s.Alive q → (s.player q).team = (s.player p).team
    then some (s.player p).team else none

/-- "The enemy" is the opponent in the same lane, or else another one who is left. -/
def foeOf (s : State) (p : Pid) : Pid :=
  match pids.find? fun q => s.Opposes q p ∧ s.SameLane q p with
  | some q => q
  | none => (pids.find? fun q => s.Opposes q p).getD (s.foe p)

/-! ### Where they stand -/

/-- The way to go, from a lower to a higher cell or back. -/
inductive Side where
  | left
  | right
deriving Repr, DecidableEq

def Side.step (side : Side) (cell : Int) (distance : Nat) : Int :=
  match side with
  | left => cell - distance
  | right => cell + distance

def OnBoard (s : State) (cell : Int) : Prop := 0 ≤ cell ∧ cell < s.cells

instance (s : State) (cell : Int) : Decidable (s.OnBoard cell) := inferInstanceAs (Decidable (_ ∧ _))

/-- Whether somebody other than `p` who is still in the game stands on that cell. -/
def Taken (s : State) (p : Pid) (lane : Fin 2) (cell : Nat) : Prop :=
  ∃ q ∈ pids, q ≠ p ∧ s.Alive q ∧ (s.player q).lane = lane ∧ (s.player q).cell = cell

instance (s : State) (p : Pid) (lane : Fin 2) (cell : Nat) : Decidable (s.Taken p lane cell) :=
  inferInstanceAs (Decidable (∃ q ∈ pids, _))

/-- Whether `p` can be put on that cell of a lane. -/
def CanStand (s : State) (p : Pid) (lane : Fin 2) (cell : Int) : Prop :=
  s.OnBoard cell ∧ ¬ s.Taken p lane cell.toNat

instance (s : State) (p : Pid) (lane : Fin 2) (cell : Int) : Decidable (s.CanStand p lane cell) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- Whether `p` can be put on the cell on that side of `q`. -/
def CanStandBeside (s : State) (p q : Pid) (side : Side) : Prop :=
  s.SameLane p q ∧ s.CanStand p (s.player q).lane (side.step (s.player q).cell 1)

instance (s : State) (p q : Pid) (side : Side) : Decidable (s.CanStandBeside p q side) :=
  inferInstanceAs (Decidable (_ ∧ _))

def distance (s : State) (p q : Pid) : Nat :=
  (((s.player p).cell : Int) - (s.player q).cell).natAbs

/-- A card with a range reaches the enemy in the same lane at most that many cells away. -/
def InRange (s : State) (p : Pid) (range : Nat) : Prop :=
  s.SameLane p (s.foe p) ∧ s.distance p (s.foe p) ≤ range

instance (s : State) (p : Pid) (range : Nat) : Decidable (s.InRange p range) :=
  inferInstanceAs (Decidable (_ ∧ _))

/-- 位於戰鬥軌道邊緣. -/
def AtEdge (s : State) (p : Pid) : Prop := (s.player p).cell = 0 ∨ (s.player p).cell + 1 = s.cells

instance (s : State) (p : Pid) : Decidable (s.AtEdge p) := inferInstanceAs (Decidable (_ ∨ _))

/-- The side of `p` on which `q` stands. -/
def toward (s : State) (p q : Pid) : Side :=
  if (s.player p).cell < (s.player q).cell then .right else .left

/-- Cells behind the enemy, seen from `p`. -/
def roomBehind (s : State) (p : Pid) : Nat :=
  let cell := (s.player (s.foe p)).cell
  match s.toward p (s.foe p) with
  | .left => cell
  | .right => s.cells - 1 - cell

/-- The two teams start with one free cell between them. -/
def startingCell (cells : Nat) (team : Fin 2) : Nat := if team = 0 then cells / 2 - 1 else cells / 2 + 1

/-! ### Two lanes -/

def otherLane (lane : Fin 2) : Fin 2 := 1 - lane

/-- One player is left on each side. -/
def LastPair (s : State) : Prop := (s.living 0).length = 1 ∧ (s.living 1).length = 1

instance (s : State) : Decidable s.LastPair := inferInstanceAs (Decidable (_ ∧ _))

/-- 若轉換軌道後會與對手隊伍角色重疊則不能轉換軌道. Not for the last pair either. -/
def CanSwitchLane (s : State) (team : Fin 2) : Prop :=
  s.teams ∧ ¬ s.LastPair ∧
    ∀ p ∈ pids, s.Alive p ∧ (s.player p).team = team →
      ¬ ∃ q ∈ pids, s.Alive q ∧ (s.player q).team ≠ team ∧
        (s.player q).lane = otherLane (s.player p).lane ∧ (s.player q).cell = (s.player p).cell

instance (s : State) (team : Fin 2) : Decidable (s.CanSwitchLane team) :=
  inferInstanceAs (Decidable (_ ∧ _ ∧ ∀ p ∈ pids, _))

/-- The last two have to meet in one lane: `p` has just lost the partner and goes. -/
def MustRegroup (s : State) (p : Pid) : Prop :=
  s.Alive p ∧ s.LastPair ∧ s.Opposes (s.foe p) p ∧ ¬ s.SameLane p (s.foe p) ∧
    s.lastFallen.any (fun q => (s.player q).team = (s.player p).team)

instance (s : State) (p : Pid) : Decidable (s.MustRegroup p) := inferInstanceAs (Decidable (_ ∧ _))

/-- Where the player who changes lanes stands when the enemy is on that very cell: on the
starting cell farther from there, and on their own when both are equally far. -/
def detour (cells : Nat) (team : Fin 2) (cell : Nat) : Nat :=
  let far (team : Fin 2) := ((startingCell cells team : Int) - cell).natAbs
  if far 1 < far 0 then startingCell cells 0
  else if far 0 < far 1 then startingCell cells 1
  else startingCell cells team

/-! ### Turns -/

def seats (s : State) : Nat := if s.teams then 4 else 2

/-- Who sits on the nth seat, counted from the player who started. -/
def seated (s : State) (n : Nat) : Pid := Fin.ofNat 4 ((s.first.val + n) % s.seats)

/-- The turn of a defeated player goes to the partner. -/
def playerFor (s : State) (seat : Nat) : Pid :=
  let p := s.seated seat
  if s.Alive p then p
  else (pids.find? fun q => (s.player q).team = (s.player p).team ∧ s.Alive q).getD p

/-! ## What a player sees

Hidden are the hands of the others, the cards of the decks, and which ultimates the
others have taken in secret. Everybody knows which cards are in their own deck, but not
their order. Legal choices are found from this view and from nothing else. -/

def hide (cards : List Card) : List Card := cards.map fun _ => .unknown

/-- The cards in the order of the card table, so that nothing is left of the order they lay in. -/
def sorted (cards : List Card) : List Card := allCards.flatMap fun card => List.replicate (cards.count card) card

def viewPile (s : State) (p : Pid) (z : Zone) : List Card :=
  match z with
  | .hand q | .ultimates q => if q = p then s.pile z else hide (s.pile z)
  | .deck q => if q = p then sorted (s.pile z) else hide (s.pile z)
  | .relicDeck => hide (s.pile z)
  | _ => s.pile z

def view (s : State) (p : Pid) : State :=
  { s with pile := s.viewPile p, luck := fun _ => 0, drawn := 0, agenda := [], coming := [] }

/-! ## Values of a decision

A decision is answered with a number. Cards in the hand count from 1, a negative number is
a card in the discard pile, and 0 declines or stops. -/

/-- The card in the hand that a value stands for. -/
def handCard (s : State) (p : Pid) (value : Int) : Option Card :=
  if 0 < value then (s.hand p)[value.toNat - 1]? else none

/-- Where the card lies that a value stands for. -/
def spot (p : Pid) (value : Int) : Zone × Nat :=
  if 0 < value then (.hand p, value.toNat - 1) else (.discard p, (-value).toNat - 1)

/-- The card in the hand or the discard pile that a value stands for. -/
def chosen (s : State) (p : Pid) (value : Int) : Option Card :=
  if value = 0 then none else (s.pile (spot p value).1)[(spot p value).2]?

end State
end TwistedFables
