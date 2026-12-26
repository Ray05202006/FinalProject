import TwistedFables.Menu

/-!
# The whole game

A game goes from decision to decision. In between, `advance` does one step of the agenda after the
other. `Reachable` are all states that a game can come to, for every choice of characters, every
decision of the players and all luck.
-/

namespace TwistedFables
open State

/-! ## Decisions -/

/-- Whether a player may choose a value. `s` is what this player sees. -/
def legal (s : State) (p : Pid) (task : Task) (value : Int) : Bool :=
  match task with
  | .mulligan | .become _ => value = 0 ∨ value = 1
  | .menu => Menu.legal s p value
  | .focus => Menu.legalFocus s p value
  | .playBasic _ => Menu.legalPlay s p value
  | .moveDirection _ => Menu.legalDirection value
  | .chooseSkill => Menu.legalSkill s p value
  | .payBasic skill => Menu.legalPay s p skill value
  | .chooseUltimate => Menu.legalUltimate s p value
  | .takeUltimate => Menu.legalTake s p value
  | .buy => Menu.legalBuy s p value
  | .usePoison => Menu.legalPoison s p value
  | .useMorph => Menu.legalMorph s p value
  | .discard _ => Menu.legalDiscard s p value
  | .knockBack most => Menu.legalKnockBack s p most value
  | .stepBeside => Menu.legalBeside s p value
  | .moveEnemy most => Menu.legalMoveEnemy s p most value
  | .keepRevealed owner _ => Menu.legalKeep s owner value
  | .switchLane => Menu.legalSwitch s p value
  | .applyEffect card _ => Menu.legalApply s p value card
  | .pickRelic => Relics.legalPick s p value
  | .useRelic cell => Relics.legalUse s p cell value
  | .relicRemove level => Relics.legalFlame s p level value
  | .relicRecall level => Relics.legalRecall s p level value
  | .retell _ => Relics.legalOwnDiscard s p value
  | .trim _ => Relics.legalRemove s p value
  | .seek level => Relics.legalSeek s p level value
  | .sell _ _ => Relics.legalSell s p value
  | .overload | .hood => RedHood.legalSkillCard s p value
  | .sense => RedHood.legalSense s p value
  | .storeCard _ => Menu.legalDiscard s p value
  | .devour _ => RedHood.legalDevour s p value
  | .handOutPoison most => SnowWhite.legalHandOut s p most value
  | .buryPoison count => SnowWhite.legalBury count value
  | .brew _ => SnowWhite.legalBrew s p value
  | .hurtSelf most => SleepingBeauty.legalHurtSelf s p most value
  | .spendAwaken => SleepingBeauty.legalSpendAwaken s p value
  | .bloodGift level => SleepingBeauty.legalBloodGift s p level value
  | .wakeUp => SleepingBeauty.legalWakeUp s p value
  | .chooseIdentity => Alice.legalIdentity s p value
  | .showCard _ last => Alice.legalShow s p last value
  | .copyShown => Alice.legalCopy s value
  | .removeBasic _ _ _ | .sendCard _ => Alice.legalBasicCard s p value
  | .gainBasic level _ => Alice.legalGain s level value
  | .glide distance _ => Alice.legalGlide s p distance value
  | .spendKi => Mulan.legalSpendKi s p value
  | .kiDraw most => Mulan.legalKiDraw s p most value
  | .switchSide => Mulan.legalSwitchSide s p value
  | .redraw => Mulan.legalRedraw s p value
  | .kiGuard => Mulan.legalKiGuard s p value
  | .discardAtEdge => Mulan.legalDiscardAtEdge s p value
  | .purge => Kaguya.legalPurge s p value
  | .retaliate => Kaguya.legalRetaliate s p value
  | .pullBeside optional => Kaguya.legalPullBeside s p optional value
  | .stackRevealed _ => Kaguya.legalStack s value
  | .placeTentacle => Mermaid.legalPlace s p value
  | .rideTentacle _ => Mermaid.legalRide s p value
  | .pickTentacle _ optional => Mermaid.legalPick s p optional value
  | .moveTentacle distance which => Mermaid.legalMove s p distance which value
  | .tentacleFuel => Mermaid.legalFuel s p value
  | .boost => MatchGirl.legalBoost s p value
  | .tradeLife most => MatchGirl.legalTrade s p most value
  | .recycleMatches most _ => MatchGirl.legalRecycle s p most value
  | .drift => MatchGirl.legalDrift s p value
  | .curse => MatchGirl.legalCurse s p value
  | .packUltimate => Dorothy.legalPack s p value
  | .combo skill => Menu.legalCombo s p skill value
  | .swapBasic _ _ => Dorothy.legalSwap s p value
  | .execute _ => Dorothy.legalExecute s p value
  | .spendCombo _ => Dorothy.legalSpend s p value
  | .placeToken token place => Scheherazade.legalPlaceToken s p token place value
  | .flipToken _ _ => Scheherazade.legalFlip s p value
  | .moveToken _ => Scheherazade.legalMoveToken s p value
  | .eraseSupply _ => Scheherazade.legalErase s p value
  | _ => false

/-- What a value does. -/
def choose (p : Pid) (task : Task) (value : Int) : Rule Unit :=
  match task with
  | .mulligan => mulligan p value
  | .become identity => Alice.become p identity value
  | .menu => Menu.choose p value
  | .focus => Menu.focus p value
  | .playBasic played => Menu.playBasic p played value
  | .moveDirection distance => moveAction p (sideOf value) distance
  | .chooseSkill => Menu.chooseSkill p value
  | .payBasic skill => Menu.pay p skill value
  | .chooseUltimate => Menu.chooseUltimate p value
  | .takeUltimate => Menu.take p value
  | .buy => Menu.buy p value
  | .usePoison => Menu.usePoison p value
  | .useMorph => Menu.useMorph p value
  | .discard count => Menu.discardCard p count value
  | .knockBack _ => knockBack p value.toNat
  | .stepBeside => Menu.beside p value
  | .moveEnemy _ => Menu.moveEnemy p value
  | .keepRevealed owner left => Menu.keep p owner left value
  | .switchLane => Menu.switch p value
  | .applyEffect card x => Menu.applyCard p card x value
  | .pickRelic => Relics.pick p value
  | .useRelic cell => Relics.useRelic p cell value
  | .relicRemove _ => Relics.flame p value
  | .relicRecall _ => Relics.bringBack p value
  | .retell count => Relics.retell p count value
  | .trim count => Relics.trim p count value
  | .seek _ => Relics.seek p value
  | .sell count removed => Relics.sell p count removed value
  | .overload => RedHood.overload p value
  | .sense => RedHood.sense p value
  | .hood => RedHood.hood p value
  | .storeCard copy => RedHood.store p copy value
  | .devour count => RedHood.devour p count value
  | .handOutPoison _ => SnowWhite.handOut p value
  | .buryPoison count => SnowWhite.bury p count value
  | .brew count => SnowWhite.brew p count value
  | .hurtSelf _ => SleepingBeauty.hurtSelf p value
  | .spendAwaken => SleepingBeauty.spendAwaken p value
  | .bloodGift _ => SleepingBeauty.bloodGift p value
  | .wakeUp => SleepingBeauty.wakeUp p value
  | .chooseIdentity => Alice.chooseIdentity p value
  | .showCard count _ => Alice.showCard p count value
  | .copyShown => Alice.copyShown p value
  | .removeBasic level count gone => Alice.removeBasic p level count gone value
  | .sendCard count => Alice.sendCard p count value
  | .gainBasic level count => Alice.gainBasic p level count value
  | .glide _ cards => Alice.glide p cards value
  | .spendKi => Mulan.spendKi p value
  | .kiDraw _ => Mulan.kiDraw p value
  | .switchSide => Mulan.switchSide p value
  | .redraw => Mulan.redraw p value
  | .kiGuard => Mulan.kiGuard p value
  | .discardAtEdge => Mulan.discardAtEdge p value
  | .purge => Kaguya.purge p value
  | .retaliate => Kaguya.retaliate p value
  | .pullBeside _ => Kaguya.pullBeside p value
  | .stackRevealed left => Kaguya.stack p left value
  | .placeTentacle => Mermaid.placeNew p value
  | .rideTentacle defense => Mermaid.ride p defense value
  | .pickTentacle distance _ => Mermaid.pick p distance value
  | .moveTentacle _ which => Mermaid.move p which value
  | .tentacleFuel => Mermaid.fuel p value
  | .boost => MatchGirl.boost p value
  | .tradeLife _ => MatchGirl.trade p value
  | .recycleMatches _ level => MatchGirl.recycle p level value
  | .drift => MatchGirl.drift p value
  | .curse => MatchGirl.plant p value.toNat
  | .packUltimate => Dorothy.pack p value
  | .combo skill => Menu.combo p skill value
  | .swapBasic count gone => Dorothy.swap p count gone value
  | .execute cells => Dorothy.execute p cells value
  | .spendCombo card => Dorothy.spendCombo p card value
  | .placeToken token _ => Scheherazade.placeToken p token value
  | .flipToken count stronger => Scheherazade.flip p count stronger value
  | .moveToken count => Scheherazade.moveToken p count value
  | .eraseSupply card => Scheherazade.erase p card value
  | _ => pure ()

/-- What a step without a decision does. -/
def perform (p : Pid) (task : Task) : Rule Unit :=
  match task with
  | .openingHand cards => openingHand p cards
  | .startTurn => startTurn p
  | .cleanUp => cleanUp p
  | .endTurn => endTurn p
  | .drawPhase => drawPhase p
  | .afterDraw => afterDraw p
  | .nextTurn => nextTurn p
  | .resolveAction => resolveAction p
  | .resolveSkill => skill p
  | .resolveUltimate card => ultimate p card
  | .useDone => useDone p
  | .useAgain => carryOut p
  | .damage source amount => announceDamage p source amount
  | .takeDamage source => takeDamage p source
  | .draw cards => draw p cards
  | .strike range damage => do strike p range (damage + (← table).use.bonus)
  | .pushBack cells => knockBack p cells
  | .pull cells => SleepingBeauty.pull p cells
  | .aliceStrike => Alice.strikeAfterShowing p
  | .tide level => Mermaid.tide p level
  | _ => pure ()

/-- The lowest and the highest value that can make sense for a decision. Nothing that is allowed lies
outside, which `Rules.whatever_is_allowed_is_offered` proves. -/
def span (s : State) (p : Pid) (task : Task) : Int × Int :=
  let hand := (s.hand p).length
  let own := (s.pile (.discard p)).length
  let me := s.player p
  match task with
  | .menu => (0, 12)
  | .focus | .relicRemove _ | .trim _ | .removeBasic _ _ _ | .sendCard _ | .purge => (-own, hand)
  | .playBasic _ | .payBasic _ => (-3, hand)
  | .chooseSkill | .chooseUltimate | .usePoison | .discard _ | .switchLane | .useRelic _ | .sell _ _ | .overload
  | .sense | .hood | .storeCard _ | .showCard _ _ | .redraw | .kiGuard | .retaliate | .tentacleFuel | .swapBasic _ _
  | .execute _ => (0, hand)
  | .relicRecall _ | .retell _ | .bloodGift _ => (0, own)
  | .brew _ => (0, (s.pile (.discard (s.foe p))).length)
  | .copyShown => (0, s.shown.length)
  | .stackRevealed _ => (0, (s.pile .revealed).length)
  | .useMorph => (0, (s.pile (.morphs p)).length)
  | .takeUltimate | .packUltimate => (1, (s.pile (.ultimates p)).length)
  | .devour _ | .chooseIdentity => (1, 3)
  | .buy => (-3, 10)
  | .placeToken _ _ | .eraseSupply _ => (-6, 10)
  | .gainBasic _ _ => (1, 10)
  | .seek _ => (0, allCards.length)
  | .knockBack most | .handOutPoison most | .buryPoison most | .hurtSelf most | .kiDraw most | .tradeLife most
  | .recycleMatches most _ => (0, most)
  | .moveEnemy most | .glide most _ | .moveTentacle most _ => (-most, most)
  | .stepBeside | .moveDirection _ | .pullBeside _ | .drift => (-1, 1)
  | .pickRelic => (1, 11)
  | .placeTentacle => (1, s.cells)
  | .rideTentacle _ | .pickTentacle _ _ => (0, me.tentacles.length)
  | .flipToken _ _ | .moveToken _ => (0, me.tokens.length)
  | .boost => (0, me.energy)
  | .spendCombo _ => (0, me.combo)
  | .spendKi | .spendAwaken | .curse => (0, 3)
  | _ => (0, 1)

def candidates (s : State) (p : Pid) (task : Task) : List Int :=
  let (low, high) := span s p task
  (List.range (high + 1 - low).toNat).map fun (n : Nat) => low + n

/-- Every value that the player may choose. It depends on nothing but the player's view. -/
def offeredIn (seen : State) (p : Pid) (task : Task) : List Int :=
  (candidates seen p task).filter (legal seen p task)

namespace State

def offeredFor (s : State) (step : Step) : List Int := offeredIn (s.view step.who) step.who step.task

/-- The values that are offered now. -/
def offered (s : State) : List Int :=
  match s.agenda with
  | [] => []
  | step :: _ => s.offeredFor step

/-! ## From one decision to the next -/

/-- Everybody faces the right enemy, and nobody has to change lanes. -/
def Settled (s : State) : Prop := (∀ p ∈ pids, s.foe p = s.foeOf p) ∧ ∀ p ∈ pids, ¬ s.MustRegroup p

instance (s : State) : Decidable s.Settled := inferInstanceAs (Decidable (_ ∧ _))

def isOver (s : State) : Bool := s.winner.isSome

/-- Whether the game is over or a player has to decide. The menu always waits, because only its
player may end a turn. Any other decision with a single value makes itself. -/
def Waits (s : State) : Prop :=
  s.isOver ∨
    match s.agenda with
    | [] => False
    | step :: _ => s.Alive step.who ∧ step.task.isAutomatic = false ∧
      if step.task = .menu then s.Settled else 2 ≤ (s.offeredFor step).length

instance (s : State) : Decidable s.Waits := by
  unfold Waits; split <;> infer_instance

/-- Does something that is not on the agenda any more. What it plans comes before the rest. -/
def carry (s : State) (rest : List Step) (rule : Rule Unit) : State :=
  let s := rule.after { s with agenda := rest, coming := [] }
  { s with agenda := s.coming ++ s.agenda, coming := [] }

/-- A defeated player neither decides nor does anything any more. Cards that this player was
looking at go back where they came from. -/
def _root_.TwistedFables.leaveOut (step : Step) : Rule Unit := do
  match step.task with
  | .keepRevealed owner _ => ((← table).pile .revealed).forM fun _ => takeTop .revealed (.deck owner)
  | .stackRevealed _ => ((← table).pile .revealed).forM fun _ => takeTop .revealed (.deck step.who)
  | _ => pure ()

/-- Between two cards everybody looks for the enemy, and the last two meet in one lane. -/
def _root_.TwistedFables.settle : Rule Unit := do
  Op.face
  let s ← table
  if let some p := pids.find? fun p => s.MustRegroup p then regroup p

/-- One step without a player's decision. Nothing is left on the agenda when the player whose turn
it was has been defeated, and then the next turn begins. -/
def advance (s : State) : State :=
  match s.agenda with
  | [] => { s with agenda := [⟨s.turnPlayer, .nextTurn⟩] }
  | step :: rest =>
    if ¬ s.Alive step.who ∧ step.task ≠ .nextTurn then s.carry rest (leaveOut step)
    else if step.task.endsCard ∧ ¬ s.Settled then s.carry s.agenda settle
    else if step.task.isAutomatic then s.carry rest (perform step.who step.task)
    else match s.offeredFor step with
      | [] => { s with agenda := rest }
      | value :: _ => s.carry rest (choose step.who step.task value)

/-- The player who has to decide chooses a value. -/
def answer (s : State) (value : Int) : State :=
  match s.agenda with
  | [] => s
  | step :: rest => s.carry rest (choose step.who step.task value)

end State

/-! ## The start -/

structure Setup where
  teams : Bool
  /-- Who plays what. Only the first two count in a duel. -/
  character : Pid → Character
  relics : Bool
  /-- Our own relics are shuffled in as well. -/
  customRelics : Bool

namespace Setup

def seats (setup : Setup) : Nat := if setup.teams then 4 else 2

def cells (setup : Setup) : Nat := if setup.teams then 11 else 9

/-- 玩家 0, 2 對玩家 1, 3. 放置於起始格子. The mermaid: 將一個觸手放置到你的格子. -/
def player (setup : Setup) (p : Pid) : Player :=
  let team : Fin 2 := if p.val % 2 = 0 then 0 else 1
  let foe : Pid := if p.val % 2 = 0 then p + 1 else p - 1
  if p.val < setup.seats then
    let who := setup.character p
    { character := who, team, foe, lane := if p.val < 2 then 0 else 1, cell := startingCell setup.cells team
      life := who.values.life, maxLife := who.values.life, maxDefense := who.values.defense, gate := who.values.gate
      tentacles := if who = .mermaid then [startingCell setup.cells team] else [] }
  else { team, foe }

/-- 每種每級 12 張, 2v2 時 18 張. The first cards of the players come from there. -/
def supply (setup : Setup) (kind : Fin 10) : List Card :=
  let dealt := if (basicCard kind).level = 1 ∧ basicCard kind ≠ .general then 3 * setup.seats else 0
  List.replicate ((if setup.teams then 18 else 12) - dealt) (basicCard kind)

/-- Where the cards lie before anybody has drawn.
設置初始牌堆: 1階技能三張、1階移動攻擊防禦各3張共12張. A skill supply has, from the bottom, the last
metamorphosis card, level 3, the first metamorphosis card, level 2. 中毒牌: 等級1 2 3 各6張依序正面朝上.
火柴牌庫: 12張. -/
def pile (setup : Setup) : Zone → List Card
  | .supply kind => setup.supply kind
  | .relicDeck => if setup.relics then relicCards setup.customRelics else []
  | .deck p => if p.val < setup.seats then
      slots.flatMap fun slot => .skill (setup.character p) slot 1 :: List.replicate 3 (.basic slot 1)
    else []
  | .skills p slot => if p.val < setup.seats then
      let who := setup.character p
      [Card.bottomMorph who slot] ++ List.replicate 3 (.skill who slot 3) ++ [.morph who slot false] ++
        List.replicate 2 (.skill who slot 2)
    else []
  | .ultimates p => if p.val < setup.seats then
      [.ultimate (setup.character p) 1, .ultimate (setup.character p) 2, .ultimate (setup.character p) 3]
    else []
  | .box p => if p.val < setup.seats then
      match setup.character p with
      | .snowWhite => List.replicate 6 (.poison 3) ++ List.replicate 6 (.poison 2) ++ List.replicate 6 (.poison 1)
      | .matchGirl => List.replicate 12 .fire
      | _ => []
    else []
  | _ => []

/-- Before the relics are dealt. Dorothy chooses an ultimate for her deck before anybody draws.
先攻玩家抽取4張手牌、後攻玩家抽取6張手牌. -/
def table (setup : Setup) (luck : Nat → Nat) : State :=
  let first : Pid := Fin.ofNat 4 (TwistedFables.pick (luck 0) setup.seats % setup.seats)
  let seated (n : Nat) : Pid := Fin.ofNat 4 ((first.val + n) % setup.seats)
  let playing := pids.filter fun p => p.val < setup.seats
  { teams := setup.teams, cells := setup.cells, player := setup.player, pile := setup.pile
    first, seat := 0, turnPlayer := first, turnNumber := 0, winner := none, lastFallen := none
    acted := false, relics := setup.relics, relicUsed := false, shown := [], use := {}, previous := {}
    incoming := 0
    agenda :=
      ((playing.filter fun p => setup.character p = .dorothy).map fun p => ⟨p, .packUltimate⟩) ++
      ((List.range setup.seats).map fun n => ⟨seated n, .openingHand (if n = 0 then 4 else 6)⟩) ++
      ((List.range setup.seats).map fun n => ⟨seated n, .mulligan⟩) ++
      [⟨first, .startTurn⟩]
    coming := [], luck, drawn := 1 }

/-- 在設置遊戲時將50張遺跡牌洗混後將遺跡牌放置在戰鬥軌道中間. -/
def deal : Rule Unit := do
  Op.face
  if (← TwistedFables.table).relics then shuffle .relicDeck
  Relics.refill

def newGame (setup : Setup) (luck : Nat → Nat) : State :=
  let s := setup.table luck
  s.carry s.agenda deal

end Setup

/-- The states that a game can come to, whatever the players do and whatever luck brings. -/
inductive Reachable (setup : Setup) (luck : Nat → Nat) : State → Prop
  | start : Reachable setup luck (setup.newGame luck)
  | advance {s : State} (before : Reachable setup luck s) (moves : ¬ s.Waits) : Reachable setup luck s.advance
  | answer {s : State} (before : Reachable setup luck s) (waits : s.Waits) (goesOn : ¬ s.isOver) (value : Int)
      (offered : value ∈ s.offered) : Reachable setup luck (s.answer value)

end TwistedFables
