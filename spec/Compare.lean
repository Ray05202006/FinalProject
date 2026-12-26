import Std.Data.HashMap
import TwistedFables.Game

/-!
# Plays the games of the C engine once more with the specification

Reads what `trace.c` writes: the setup of a game, and for each decision the whole table, who decides,
every value that is offered and the one that is chosen. The specification starts the same game, takes
the same choices, and has to come to the same table and offer the same values every time. It runs the
very functions that the theorems are about, and stops at the first difference.
-/

open TwistedFables State

/-! ## The table as text -/

instance : Inhabited State := ⟨({ teams := false, character := fun _ => .redHood, relics := false, customRelics := false } : Setup).table fun _ => 0⟩

/-- The luck of the C engine: splitmix64, of which the upper 32 bits count. -/
def step64 : UInt64 := 0x9E3779B97F4A7C15

def luckFrom (seed : UInt64) (n : Nat) : Nat :=
  let z := seed + (n.toUInt64 + 1) * step64
  let z := (z ^^^ (z >>> 30)) * 0xBF58476D1CE4E5B9
  let z := (z ^^^ (z >>> 27)) * 0x94D049BB133111EB
  ((z ^^^ (z >>> 31)) >>> 32).toNat

def shopNumber : Option Shop → Int
  | none => 0
  | some (.basic kind) => kind.val + 1
  | some (.skills owner slot) => -(slot.number + 1 + 3 * (owner.val / 2) : Nat)

def identityNumber : Option Identity → Int
  | none => 0
  | some .redQueen => 1
  | some .madHatter => 2
  | some .cheshireCat => 3

abbrev Field := String × List Int

def flag (b : Bool) : Int := if b then 1 else 0

def cards (list : List Card) : List Int := list.map fun card => card.number

def playerFields (s : State) (p : Pid) : List Field :=
  let me := s.player p
  let t := me.things
  let pile (name : String) (zone : Zone) : Field := (name, cards (s.pile zone))
  let copies : List (Fin 3) := [0, 1, 2]
  [("player", [me.character.number, me.team, me.lane, me.cell, me.foe]),
   ("life", [me.life, me.maxLife]), ("defense", [me.defense, me.maxDefense]), ("gate", [me.gate, flag me.ultimateTaken]),
   ("energy", [me.energy]), ("ki", [me.ki]), ("combo", [me.combo]),
   pile "hand" (.hand p), pile "deck" (.deck p), pile "discard" (.discard p), pile "play" (.play p),
   pile "lasting" (.lasting p), ("effects", t.effects.flatMap fun e => [e.card.number, e.o]),
   pile "morphs" (.morphs p), pile "attack" (.skills p .attack), pile "defense" (.skills p .defense),
   pile "move" (.skills p .move), pile "ultimates" (.ultimates p), pile "box" (.box p),
   ("cache", copies.map fun copy => ((s.pile (.cache p copy)).head?.map Card.number).getD 0),
   ("stored", copies.map fun copy => flag (t.stored.contains copy)),
   ("beauty", [t.awaken, flag t.awake, t.daydream, flag t.bled, flag t.gifted]),
   ("bursts", t.bursts.flatMap fun b => [b.times, b.rise]),
   ("alice", [identityNumber t.identity, flag t.wonderful, flag t.party, t.parties, flag t.wonderland]),
   ("mulan", [t.kiDraw, flag t.soaring]), ("kaguya", [flag t.untouchable, flag t.judged, flag t.instinct]),
   ("tentacles", me.tentacles.map Int.ofNat), ("carried", [t.carried]), ("planted", [flag t.planted]),
   ("opened", [flag t.opened]),
   ("tokens", me.tokens.flatMap fun token => [shopNumber token.shop, flag token.red, shopNumber token.before])]

def fields (s : State) (seed : UInt64) : List Field :=
  let number {n : Nat} : Option (Fin n) → Int
    | none => -1
    | some p => p.val
  [("game", [flag s.teams, s.cells, s.first, s.seat]),
   ("turn", [s.turnPlayer, s.turnNumber, flag s.acted, flag s.relicUsed]),
   ("winner", [number s.winner]), ("fallen", [number s.lastFallen]),
   ("supply", (List.finRange 10).map fun kind => ((s.pile (.supply kind)).length : Int)),
   ("removed", (cards (s.pile .removed)).mergeSort fun a b => a ≤ b),
   ("revealed", cards (s.pile .revealed)), ("shown", cards s.shown),
   ("relics", flag s.relics :: ((List.finRange 11).take s.cells).map fun cell =>
     ((s.pile (.beside cell)).head?.map Card.number).getD 0),
   ("relicDeck", cards (s.pile .relicDeck)), ("relicDiscard", cards (s.pile .relicDiscard)),
   ("luck", [(seed + s.drawn.toUInt64 * step64).toNat])] ++
  (pids.take s.seats).flatMap (playerFields s)

def write (out : String) (fields : List Field) : String :=
  fields.foldl (fun out (name, numbers) =>
    numbers.foldl (fun out n => (out ++ toString n).push ',') ((out.push ' ' ++ name).push '=')) out

/-! ## A table without long chains of changes

Every change of a state wraps the function that says where the cards are. This one says the same
and forgets how it came about. -/

def zones : Array Zone := Zone.all.toArray

/-- The place of a zone in `Zone.all`. -/
def index : Zone → Nat
  | .hand p => 14 * p | .deck p => 14 * p + 1 | .discard p => 14 * p + 2 | .play p => 14 * p + 3
  | .lasting p => 14 * p + 4 | .morphs p => 14 * p + 5 | .skills p slot => 14 * p + 6 + slot.number
  | .ultimates p => 14 * p + 9 | .box p => 14 * p + 10 | .cache p copy => 14 * p + 11 + copy
  | .supply kind => 56 + kind | .removed => 66 | .revealed => 67 | .relicDeck => 68 | .relicDiscard => 69
  | .beside cell => 70 + cell

def tidy (s : State) : State :=
  let piles := zones.map s.pile
  let players := (pids.map s.player).toArray
  { s with pile := fun zone => piles[index zone]!, player := fun p => players[p.val]! }

/-- On to the next decision. -/
partial def goOn (s : State) : State := if s.Waits then s else goOn s.advance

/-! ## Reading and comparing -/

def nameOf (task : Task) : String :=
  if task = .useMorph then "USE_METAMORPHOSIS"
  else
    let name := (toString (repr task)).takeWhile fun c => !c.isWhitespace
    let name := (name.toString.splitOn ".").getLastD ""
    name.foldl (fun out c => if c.isUpper then (out.push '_').push c else out.push c.toUpper) ""

structure Progress where
  title : String := ""
  /-- The last answer. -/
  last : String := ""
  seed : UInt64 := 0
  state : State := default
  games : Nat := 0
  decisions : Std.HashMap String Nat := {}
  differences : Std.HashMap String Nat := {}
  used : Array Nat := Array.replicate 197 0

def numbers (words : List String) : Option (List Int) := words.mapM String.toInt?

/-- The first field in which two tables differ. -/
def difference (expected actual : String) : String := Id.run do
  let mut player := ""
  for (mine, its) in (expected.splitOn " ").zip (actual.splitOn " ") do
    if mine.startsWith "player=" then player := s!"{mine}: "
    if mine ≠ its then return s!"{player}\n  specification: {mine}\n  C engine:      {its}"
  return "length"

/-- Cards that have shown what they do: played or used cards, what stays in force, metamorphosis cards that
worked at once, poison that somebody discarded, and relics that were triggered. -/
def cardsAtWork (before after : State) (value : Int) : List Card :=
  let ultimate := match before.agenda with
    | ⟨p, .chooseUltimate⟩ :: _ => (before.handCard p value).toList
    | _ => []
  let skill := if after.use.kind = .skill then [after.use.card] else []
  let played := pids.flatMap fun p => after.pile (.play p)
  let inForce := pids.flatMap fun p => after.pile (.morphs p)
  let atOnce := (after.pile .removed).filter Card.isMorph
  let poison := pids.flatMap fun p => (after.pile (.discard p)).filter Card.isPoison
  ultimate ++ skill ++ played.filter (¬ ·.isSkill) ++ inForce ++ atOnce ++ poison ++ after.pile .relicDiscard

/-! ## Where the C engine is known to differ from the rules

The specification follows the text of the rules. Where the C engine offers fewer values, the game goes
on with what it offers, and every such place is counted. Once the engine is corrected the two agree,
and the entry here can go. -/

/-- What the C engine offers instead, and why. -/
def known (s : State) (step : Step) (offered : List Int) : Option (String × List Int) :=
  let p := step.who
  let isSkill (value : Int) : Bool := (s.handCard p value).any Card.isSkill
  match step.task with
  | .placeToken _ _ =>
    if ¬ s.Alive (s.foe p) then
      some ("命運 TOKEN: no basic supply right after the enemy in the lane has been defeated", offered.filter (· < 1))
    else none
  | .switchLane => some ("遠古甦醒: a skill card does not count as 移動牌 for changing lanes", offered.filter (!isSkill ·))
  | .menu =>
    if (s.hand p).any fun card => s.Fits card .move then none
    else some ("遠古甦醒: a skill card does not count as 移動牌 for changing lanes", offered.filter (· ≠ 12))
  | .showCard _ _ => some ("遠古甦醒: a skill card does not count as 基本牌 for Alice", offered.filter (!isSkill ·))
  | _ => none

def characterOf (n : Int) : Character := characters.getD n.toNat .redHood

/-- The printed card: level, price, owner, range, whether the range grows with O, copies among the relics. -/
def checkCard (row : List Int) : Except String Unit := do
  let n :: row := row | throw "no number"
  let some card := cardOf n | throw "no such card"
  let owner := (characters.find? fun who => decide (card.BelongsTo who)).map Character.number
  let expected : List Int :=
    [card.level, card.cost, (owner.map Int.ofNat).getD (-1), ((card.range 0).map Int.ofNat).getD (-1),
     flag (card.range 1 != card.range 0), (relicCards true).count card]
  unless row = expected do throw s!"card {repr card}\n  specification: {expected}\n  C engine:      {row}"

def tick (seen : Std.HashMap String Nat) (name : String) : Std.HashMap String Nat :=
  seen.alter name fun n => some (n.getD 0 + 1)

/-- Compares a decision and its values. Where a known difference leaves the C engine a single value, it
has not asked at all, and the specification takes that value as well. -/
partial def ask (now : Progress) (who : String) (values : List Int) : Except String Progress := do
  if now.state.isOver then throw "the specification says that the game is over"
  let step :: _ := now.state.agenda | throw s!"the specification has nothing to do, C asks {who}"
  let mine := s!"{nameOf step.task} {step.who.val}"
  let offered := now.state.offered
  if mine == who && offered == values then return { now with decisions := tick now.decisions (nameOf step.task) }
  if let some (reason, fewer) := known now.state step offered then
    let now := { now with differences := tick now.differences reason }
    if mine == who && fewer == values then return { now with decisions := tick now.decisions (nameOf step.task) }
    if let [value] := fewer then
      if step.task ≠ .menu then return ← ask { now with state := tidy (goOn (now.state.answer value)) } who values
  throw s!"specification: {mine} {offered}\n  C engine:      {who} {values}"

def check (now : Progress) (line : String) : Except String Progress := do
  if line.startsWith "table" then
    let text := write "table" (fields now.state now.seed)
    if text == line then return now else throw (difference text line)
  let what :: words := line.splitOn " " | throw "an empty line"
  match what with
  | "asks" =>
    let name :: who :: values := words | throw "no decision"
    let some values := numbers values | throw "no values"
    ask now s!"{name} {who}" values
  | "chosen" =>
    let some [value] := numbers words | throw "no value"
    let last := s!"{value} for {reprStr (now.state.agenda.head?.map Step.task)}"
    let state := tidy (goOn (now.state.answer value))
    let used := (cardsAtWork now.state state value).foldl (fun used card => used.modify card.number (· + 1)) now.used
    return { now with state, last, used }
  | "new" =>
    let some (teams :: relics :: custom :: seed :: who) := numbers words | throw "no setup"
    let setup : Setup :=
      { teams := teams = 1, relics := relics = 1, customRelics := custom = 1
        character := fun p => characterOf (who.getD p.val 0) }
    let seed := seed.toNat.toUInt64
    return { now with seed, state := tidy (goOn (setup.newGame (luckFrom seed))), games := now.games + 1 }
  | "over" => if now.state.isOver then return now else throw "the game is over only for the C engine"
  | "stopped" => return now
  | "card" => checkCard (← (numbers words).elim (throw "no numbers") pure); return now
  | "decision" => return { now with decisions := now.decisions.insert (" ".intercalate words) 0 }
  | _ => throw "an unknown line"

partial def run (input : IO.FS.Stream) (now : Progress) : IO (Except String Progress) := do
  let line := (← input.getLine).trimAsciiEnd.copy
  if line.isEmpty then return .error "the trace ends too early"
  if line == "end" then return .ok now
  if line.startsWith "#" then return ← run input { now with title := line }
  match check now line with
  | .ok next => run input next
  | .error text =>
    return .error s!"{now.title}\nturn {now.state.turnNumber}, last {now.last}\n{text}"

/-! ## The result

A comparison writes down how often it has seen every decision and every card. `compare total` adds up
the results of all parts, and fails when one of them has never turned up. -/

def report (now : Progress) : List String :=
  s!"games {now.games}" ::
    (now.decisions.toList.map fun (name, n) => s!"decision {n} {name}") ++
    (now.used.toList.zipIdx.drop 1).map (fun (n, card) => s!"card {n} {card}") ++
    now.differences.toList.map fun (reason, n) => s!"difference {n} {reason}"

def total (files : List String) : IO UInt32 := do
  let mut games := 0
  let mut seen : Std.HashMap (String × String) Nat := {}
  for file in files do
    for line in ← IO.FS.lines file do
      match line.splitOn " " with
      | ["games", n] => games := games + n.toNat!
      | what :: n :: name => seen := seen.alter (what, " ".intercalate name) fun m => some (m.getD 0 + n.toNat!)
      | _ => throw (IO.userError s!"{file}: {line}")
  let all := seen.toList.toArray.qsort (fun a b => a.2 < b.2) |>.toList
  let of (what : String) := all.filter fun ((kind, _), _) => kind == what
  let decisions := of "decision"
  IO.println s!"{games} games, {(decisions.map (·.2)).sum} decisions: the C engine follows the specification."
  let rarest := (decisions.take 5).map fun ((_, name), n) => s!"{name} {n}"
  IO.println s!"{decisions.length} kinds of decisions, the rarest: {", ".intercalate rarest}"
  let cards := of "card"
  IO.println s!"{cards.length} cards, the rarest in use {((cards.head?.map (·.2)).getD 0)} times"
  for ((_, reason), n) in of "difference" do IO.println s!"known difference, {n} times: {reason}"
  let missing := (decisions ++ cards).filter fun (_, n) => n = 0
  if missing.isEmpty && !decisions.isEmpty then return 0
  IO.eprintln s!"never seen: {missing.map fun ((what, name), _) => s!"{what} {name}"}"
  return 1

def main (arguments : List String) : IO UInt32 := do
  if let "total" :: files := arguments then return ← total files
  match ← run (← IO.getStdin) {} with
  | .error text => IO.eprintln s!"The C engine and the specification differ.\n{text}"; return 1
  | .ok now => (report now).forM IO.println; return 0
