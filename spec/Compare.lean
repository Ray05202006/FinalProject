import Std.Data.HashMap
import TwistedFables.Rules

/-!
# Compares the C engine with the specification

Reads what `trace.c` writes: one row for each step that the engine took, with the state
that came out. Takes the same step from the same state with `State.apply`, the very
function that the theorems are about, and stops at the first difference.
-/

open TwistedFables State

/-! ## Reading -/

structure Row where
  what : String
  /-- Four numbers, whose meaning depends on the step. -/
  a : Int
  b : Int
  c : Int
  d : Int
  /-- Owner, who and amount. -/
  tolls : List (Nat × Nat × Nat)
  /-- The state after the step. -/
  after : Option State
  answers : String

abbrev Reader := StateT (List Int) Option

def next : Reader Int := do
  match ← get with
  | [] => failure
  | n :: rest => set rest; return n

def nextNat : Reader Nat := Int.toNat <$> next

/-- Winners and defeated players are -1 as long as there is none. -/
def nextOption : Reader (Option Nat) := do
  let n ← next
  return if n < 0 then none else some n.toNat

def times {α : Type} (count : Nat) (read : Reader α) : Reader (List α) :=
  (List.range count).mapM fun _ => read

def readPlayer : Reader Player := do
  return { team := ← nextNat, lane := ← nextNat, cell := ← nextNat, foe := ← nextNat
           life := ← nextNat, maxLife := ← nextNat, defense := ← nextNat, maxDefense := ← nextNat
           gate := ← nextNat, ultimateTaken := (← next) ≠ 0, untouchable := (← next) ≠ 0 }

def readNotice : Reader Notice := do
  let kind ← next; let a ← nextNat; let b ← nextNat; let c ← nextNat
  match kind with
  | 1 => return .arrived a b
  | 2 => return .passed a b (c ≠ 0)
  | 3 => return .hurt a b c
  | 4 => return .defeated a
  | 5 => return .enemyDefeated a b
  | _ => failure

def readState : Reader State := do
  let count ← nextNat; let cells ← nextNat; let winner ← nextOption; let lastFallen ← nextOption
  let players := (← times count readPlayer).toArray
  let told ← times (← nextNat) readNotice
  return { count, cells, winner, lastFallen, told, player := fun p => players.getD p default }

def numbers (text : String) : Option (List Int) :=
  (text.split ' ').toList.filterMapM fun word =>
    if word.isEmpty then some none else word.toInt?.map some

def readRow (line : String) : Option Row := do
  let (front, back) := match line.splitOn " = " with
    | [front, back] => (front, some back)
    | _ => (line, none)
  let what :: words := front.splitOn " " | failure
  let digits := if what == "ask" then words.getLastD "" else ""
  let words := if what == "ask" then words.dropLast else words
  let ((a, b, c, d, tolls), rest) ← (do
    let a ← next; let b ← next; let c ← next; let d ← next
    let tolls ← times (← nextNat) do return (← nextNat, ← nextNat, ← nextNat)
    return (a, b, c, d, tolls) : Reader _).run (← words.mapM String.toInt?)
  guard rest.isEmpty
  let after ← back.mapM fun text => do
    let (state, rest) ← readState.run (← numbers text)
    guard rest.isEmpty
    return state
  return { what, a, b, c, d, tolls, after, answers := digits }

/-! ## Comparing -/

/-- The step of the specification that a row stands for. A number below 0 counts as 0:
任何數值不會<0. -/
def Row.step? (row : Row) : Option Step :=
  let a := row.a.toNat
  let b := row.b.toNat
  match row.what with
  | "loseLife" => some (.loseLife a b)
  | "takeDamage" => some (.takeDamage a b row.c.toNat row.d.toNat)
  | "heal" => some (.heal a b)
  | "gainDefense" => some (.gainDefense a b)
  | "cleanUp" => some (.cleanUp a)
  | "setLimits" => some (.setLimits a b row.c.toNat)
  | "setUntouchable" => some (.setUntouchable a (b ≠ 0))
  | "move" => some (.move a (if row.b < 0 then .left else .right) row.c.toNat)
  | "glide" => some (.glide a row.b)
  | "place" => some (.place a row.b)
  | "knockBack" => some (.knockBack a b)
  | "switchLane" => some (.switchLane a)
  | "regroup" => some (.regroup a)
  | "face" => some .face
  | _ => none

/-- What each opponent took from somebody who arrived. -/
def Row.toll (row : Row) : Toll := fun owner who =>
  row.tolls.foldl (fun sum (o, w, amount) => if o = owner ∧ w = who then sum + amount else sum) 0

def players (s : State) : List Player := s.pids.map s.player

def showPlayer (p : Player) : String :=
  s!"team {p.team} lane {p.lane} cell {p.cell} enemy {p.foe} life {p.life}/{p.maxLife} " ++
  s!"defense {p.defense}/{p.maxDefense} gate {p.gate} ultimate {p.ultimateTaken} untouchable {p.untouchable}"

def showState (s : State) : String :=
  String.join (s.pids.map fun p => s!"\n  player {p}: {showPlayer (s.player p)}")

/-- The first thing in which two states differ. -/
def difference (expected actual : State) : Option String :=
  if expected.count ≠ actual.count ∨ expected.cells ≠ actual.cells then some "size of the game"
  else if let some p := expected.pids.find? fun p => expected.player p ≠ actual.player p then
    some s!"player {p}\n  specification: {showPlayer (expected.player p)}\n  C engine:      {showPlayer (actual.player p)}"
  else if expected.winner ≠ actual.winner then
    some s!"winner, specification: {repr expected.winner}, C engine: {repr actual.winner}"
  else if expected.lastFallen ≠ actual.lastFallen then
    some s!"last defeated, specification: {repr expected.lastFallen}, C engine: {repr actual.lastFallen}"
  else if expected.told ≠ actual.told then
    some s!"what characters are told\n  specification: {repr expected.told}\n  C engine:      {repr actual.told}"
  else none

/-- The answers of the specification to the questions that `ask` in `trace.c` puts. -/
def answers (s : State) : String :=
  let bit (b : Bool) : Char := if b then '1' else '0'
  let stand p lane cell := decide (s.CanStand p lane cell)
  let own := s.pids.flatMap fun p =>
    let me := s.player p
    ((List.range (2 * s.cells + 1)).map fun (i : Nat) => stand p me.lane ((me.cell : Int) + i - s.cells)) ++
    ((List.range s.cells).map fun range => decide (s.InRange p range)) ++
    ((s.pids.filter (· ≠ p)).flatMap fun q =>
      let it := s.player q
      let beside (cell : Int) := decide (s.SameLane p q) && stand p it.lane cell
      [beside (it.cell - 1), beside (it.cell + 1)]) ++
    [decide (s.CanSwitchLane me.team)]
  String.ofList ((own ++ [s.pids.any fun p => s.MustRegroup p]).map bit)

/-- The state at the menu: the game is open, everybody faces the right enemy, and nobody
still has to change lanes. -/
def readyForMenu (s : State) (actor : Pid) : Bool :=
  s.winner.isNone && decide (s.Alive actor) && players s.face == players s && !s.pids.any fun p => s.MustRegroup p

/-- Takes one step and returns the state to go on from. -/
def check (s : State) (row : Row) : Except String State := do
  let agree (expected : State) : Except String State :=
    match row.after with
    | none => .ok expected
    | some actual => match difference expected actual with
      | none => .ok actual
      | some text => .error text
  match row.what with
  | "given" => return row.after.getD s
  | "newGame" =>
    let some actual := row.after | throw "a new game without a state"
    agree (newGame row.a.toNat fun p =>
      { life := (actual.player p).maxLife, defense := (actual.player p).maxDefense, gate := (actual.player p).gate })
  | "between" => agree { s with told := [] }
  | "menu" => if readyForMenu s row.a.toNat then return s else throw "not a state for the menu"
  | "over" => if s.winner.isSome then return s else throw "the game is over without a winner"
  | "ask" =>
    if answers s == row.answers then return s
    else throw s!"answers\n  specification: {answers s}\n  C engine:      {row.answers}"
  | _ =>
    let some step := row.step? | throw "the specification has no such step"
    unless decide (s.Allowed step) do throw "the specification does not allow this step"
    let expected := s.apply row.toll step
    let after ← agree expected
    if let .loseLife p _ := step then
      let lost := (s.player p).life - (after.player p).life
      unless row.c = lost do throw s!"the engine reports {row.c} lost life instead of {lost}"
    return after

/-- What has to turn up in a full run, or else the comparison says little. -/
def needed : List String :=
  ["newGame", "menu", "over", "given", "ask", "loseLife", "takeDamage", "heal", "gainDefense", "cleanUp",
   "setLimits", "setUntouchable", "move", "glide", "place", "knockBack", "switchLane", "regroup", "face"]

partial def run (input : IO.FS.Stream) (s : State) (title : String) (seen : Std.HashMap String Nat) :
    IO (Except String (Std.HashMap String Nat)) := do
  let line := (← input.getLine).trimAsciiEnd.copy
  if line.isEmpty then return .error "the trace ends too early"
  if line.startsWith "#" then return ← run input s line seen
  let some row := readRow line | return .error s!"cannot read: {line}"
  if row.what == "end" then return .ok seen
  match check s row with
  | .ok after => run input after title (seen.alter row.what fun n => some (n.getD 0 + 1))
  | .error text =>
    return .error s!"{title}\n{line}\nbefore:{showState s}\ndifferent: {text}"

def main : IO UInt32 := do
  match ← run (← IO.getStdin) (newGame 2 fun _ => { life := 1, defense := 0, gate := 0 }) "" {} with
  | .error text => IO.eprintln s!"The C engine and the specification differ.\n{text}"; return 1
  | .ok seen =>
    let missing := needed.filter fun what => !seen.contains what
    unless missing.isEmpty do
      IO.eprintln s!"never compared: {missing}"
      return 1
    let steps := seen.fold (fun sum what n =>
      if ["newGame", "menu", "over", "given", "ask", "between"].contains what then sum else sum + n) 0
    IO.println s!"{seen.getD "newGame" 0} games and {seen.getD "given" 0} arranged states, {steps} steps: no difference"
    for what in needed do IO.println s!"  {what} {seen.getD what 0}"
    return 0
