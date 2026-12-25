# Move Batches 25 onward: outline for the last 82 level-up moves

**Written:** 2026-12-25. **Status:** outline; Batch 25 is built (results in `handoff-battle-usum-moves.md` → "Batch 25 facts"), 26 onward are not. Scope and defaults accepted by the owner 2026-12-25. Checked against HEAD `1fff44d5`.
This is not a file-level design. The session that builds a batch designs it against the code at that time.
The plans for Batches 23 and 24 did not exist yet when this was written; only their move lists were known.

## Result

75 moves go into eleven batches, 6 are deferred, and 1 is blocked. Eleven, not eight: at eight, the move-calling and position-bound
work would each be too large for one session. Batches 32, 34, and 35 have only three moves each for that reason.

| Batch | Name | Moves | Species | Total so far | Size |
|---|---|---|---|---|---|
| 25 | Quick one-turn moves | 10 | 27 | 27 | medium |
| 26 | Stat stages and Stockpile | 10 | 21 | 42 | medium |
| 27 | Hit and ground rules | 8 | 19 | 58 | medium |
| 28 | Guards and next-move states | 9 | 33 | 76 | medium |
| 29 | Sleep and countdowns | 6 | 14 | 79 | medium |
| 30 | Types and Abilities | 9 | 20 | 87 | medium |
| 31 | Move slots, PP, and weight | 8 | 19 | 93 | medium |
| 32 | Position-bound moves | 3 | 9 | 94 | medium |
| 33 | Held items | 6 | 22 | 98 | medium |
| 34 | Calling a move, part 1 | 3 | 9 | 103 | large |
| 35 | Calling a move, part 2 | 3 | 4 | 104 | medium |
| - | Deferred | 6 | 11 | 109 | - |
| - | Blocked (gender) | 1 | 8 | 113 | - |

"Species" counts each species once per batch. "Total so far" counts each species once over all rows down to that one.

## Sources

- **Rules:** Pokemon Showdown `data/moves.ts` with its gen8 and gen7 overrides, `data/conditions.ts`, `data/items.ts`, and `sim/`.
- **Second source:** Serebii's Gen VII attackdex for 54 of the 82 moves, and PokeAPI effect text for all 82. Both are thin or old on details.
- **Bulbapedia** answers with a bot check, so it was not read.
- **†** marks a point that rests on Showdown alone, or where Showdown was followed against another source. Recheck it when building.

**PP, power, accuracy, priority:** a script compared the pinned PokeAPI rows with Showdown's Gen VII values for all 82 moves. One differs:
**Teleport has priority -6 in PokeAPI; Gen VII is 0.** The PP problem of Roost and Rest does not occur in these moves.

## What the engine has today

- **Double battles:** BattleEngine supports `Double` and `PartnerDouble`, with tests (Follow Me, Helping Hand, spread moves). Nothing playable uses them:
  the runtime scenario is `Single`, and no file in `Private/UI` handles an ally target.
- **`single_battle_move_exclusions.json`** hides a move from the Next Battle debug menu and shows the reason. The validator rejects a move that is both
  excluded and defined. So an ally move is either excluded and undefined, or defined, offered, and failing in Single. Today it holds only Ally Switch.
- **Move flags:** only bit 31 of `EBattleMoveFlags` is free, and Batch 23 or 24 may take it. See "Shared piece" below.
- **Every move needs at least one effect**, in the validator and in the catalog. Splash and Teleport have none that exists.
- **The executed move is read from the locked decision** (`Action.Decision.GetMoveId()`) in target resolution and in effects. A called move breaks that assumption.
- **Seams that wait for a user:** `bAbilitySuppressed` is read everywhere and nothing sets it to true; `ReplaceAbility` works (Trace);
  `EBattleSwitchStateTransferPolicy::BatonPassLike` exists and is refused as unsupported; `Field.Effects` exists and Batch 22b starts to use it.
- **Missing:** a changed type on a battler (Batch 22a adds only Roost's), a condition tied to an active position, a "used since entry" fact per move slot,
  a "has eaten a Berry" fact, species weight, gender, and money.
- **Berries in the catalog:** Sitrus and Lum only. **Abilities absent:** Magic Bounce, Plus, Minus, Prankster.

## Shared piece: move traits

Batches 27, 29, 34, and 35 need move facts that do not fit in one free flag: banned by Gravity, usable asleep, copied by Mirror Move, refused by Copycat, refused by
Me First, refused by Sleep Talk, picked by Metronome, reflected by Magic Coat. Add one optional row key for them (default empty, like `PowerRule`) in the first
batch that needs one, unless Batch 23 or 24 already did. Add each trait only with the batch that reads it.

## Rules for every batch

- Follow the recipe in `handoff-battle-usum-moves.md`: rows, validator, import, `MoveBehavior` scenarios, sweep, focused tests, then the Battle suite.
- Most of these moves deal no damage or depend on earlier turns, so the sweep proves little. `MoveBehavior` is the proof.
- A new status-move event type goes into `IsMoveChange` (`BattleTurnHistory.cpp`). A new field condition needs a C11A manifest row and proof.
- Each new lasting state must say whether Baton Pass carries it, so Batch 32 only reads the answer.
- Battle text stays a separate pass, and the opponent AI is not taught these moves, as in Batches 21 and 22.

## Batch 25: quick one-turn moves

**Moves (10, 27 species):** Teleport 3, Splash 1, Endeavor 7, Psywave 3, Final Gambit 2, Memento 4, Skull Bash 3, Pay Day 1, Covet 2, Switcheroo 2.
**Why one batch:** nothing lasts past the turn, and most moves reuse an existing row shape.

- **Teleport:** ends a wild battle; fails against a trainer. Priority 0. The debug battle is a trainer battle, so there it always fails, but Abra becomes selectable.
- **Splash:** does nothing, and is not a failure for the other rules†.
- **Endeavor:** damage = target HP minus user HP; fails if the target does not have more HP. Type immunity applies.
- **Psywave:** level x a random 50 to 150, divided by 100, rounded down†, at least 1. PokeAPI's steps of 10% are the older rule.
- **Final Gambit:** damage = the user's HP. The user faints only if the move hits†. **Memento:** target Attack and Sp. Atk -2; the user faints only if it hits†.
- **Skull Bash:** Defense +1 on the charging turn, then 130 power. **Pay Day:** 40 power; the coins need a money system, which does not exist.
- **Covet** = Thief's row with Normal type. **Switcheroo** = Trick's row with Dark type.

**New engine pieces:** two effect kinds (no effect; end the wild battle, reusing the Run outcome), three direct-damage kinds in `BattleDirectDamage`, a "faints if it hits"
variant of `UserFaintsOnUse`, and a stat change that runs only on the charging turn. The last two need a flag or trait: check bit 31 first.
**Depends on:** nothing. It can also be built before Batch 22. **Size and risk:** medium. Main risk: Teleport ends the battle from inside a move, where today only the Run action does.
**Owner decisions:** (a) Teleport while trapped, not verified: use the engine's Run rules. **Recommended: yes.** (b) Pay Day without coins. **Recommended: yes.**

## Batch 26: stat stages and Stockpile

**Moves (10, 21 species):** Psych Up 7, Belly Drum 3, Acupressure 2, Rototiller 2, Power Swap 2, Guard Swap 2, Venom Drench 1, Stockpile 5, Spit Up 5, Swallow 5.
**Why one batch:** every move copies, swaps, sets, or remembers stat stages.

- **Psych Up:** copies all seven stages, and also Focus Energy and Laser Focus†. It goes through Protect and Substitute.
- **Power Swap, Guard Swap:** swap Attack and Sp. Atk, or Defense and Sp. Def. Protect stops them; Substitute does not.
- **Belly Drum:** costs half of max HP (rounded down), sets Attack to +6. Fails at half HP or less, or at +6.
- **Acupressure:** +2 to one random stage out of those below +6, accuracy and evasion included. Works behind the user's own Substitute (PokeAPI's text is older)†.
- **Rototiller:** +1 Attack and Sp. Atk for every grounded Grass type on both sides†. **Venom Drench:** Attack, Sp. Atk, Speed -1 on poisoned opponents only.
- **Stockpile:** up to 3 layers, Defense and Sp. Def +1 each, and it remembers how many raises worked, per stat†.
- **Spit Up:** power 100 per layer, with the normal damage roll (PokeAPI's text says no roll)†. **Swallow:** heals 1/4, 1/2, or all. Both use up the layers and take back the
  remembered raises. Swallow at full HP fails and still uses the layers†.

**New engine pieces:** effect kinds for copy, swap, and set stages; one random stage pick; a target filter (grounded Grass, poisoned); a layered Stockpile volatile that stores two counts; one `PowerRule`.
**Depends on:** 22a for the `StatStagesReset` event pattern, which avoids one screen line per stat. **Size and risk:** medium. Main risk: Stockpile's two remembered counts. Build the trio (5 species) last; it can become its own batch.
**Owner decision:** Acupressure on an ally needs a new target class. **Recommended: user only now**; add the ally with the Double-only moves.

## Batch 27: hit and ground rules

**Moves (8, 19 species):** Foresight 6, Odor Sleuth 2, Miracle Eye 3, Lock-On 3, Mind Reader 3, Magnet Rise 5, Telekinesis 2, Gravity 1.
**Why one batch:** all of them change whether a move can hit. Foresight and Odor Sleuth are one rule; so are Lock-On and Mind Reader.

- **Foresight, Odor Sleuth:** Normal and Fighting hit Ghost, and raised evasion is ignored. **Miracle Eye:** the same for Psychic against Dark. Neither works while the other is active†.
  They last until the target leaves.
- **Lock-On, Mind Reader:** the user's moves against that target cannot miss until the end of the next turn, even against Fly, Dig, or Dive. Fails if already active†.
  They do not break Protect (PokeAPI's text describes the old rule)†. One-hit KO moves still need the level.
- **Magnet Rise:** 5 turns immune to Ground. Fails with Ingrain, Smack Down, or Gravity. PokeAPI adds Levitate; Showdown does not†.
- **Telekinesis:** 3 turns; the target is airborne and every move except one-hit KO moves hits it. Diglett and Dugtrio are immune†; both are in the species table.
- **Gravity:** 5 turns; accuracy x 6840/4096; everything is grounded. It ends Fly, Bounce, Magnet Rise, and Telekinesis, and bans those moves plus
  Splash, Jump Kick, and High Jump Kick.

**New engine pieces:** three target marks (Lock-On also stores who aimed), one timed airborne state, Gravity as a field effect, the "banned by Gravity" trait, and a new reason for an unavailable move.
**Depends on:** 22b (forced grounding, field effects), 23 (Smack Down), 24 (Jump Kick moves), 25 (Splash). **Size and risk:** medium, at the upper end. Main risk: Gravity (1 species) touches accuracy, grounding, move choice, and two-turn moves. Build it last; it can move out.
**Owner decision:** Magnet Rise with Levitate: allow it, as Showdown does. **Recommended: yes**; no current learner has Levitate from its own Ability.

## Batch 28: guards and next-move states

**Moves (9, 33 species):** Rage 9, Destiny Bond 5, Endure 5, Quick Guard 4, Wide Guard 4, Charge 4, Lucky Chant 3, Grudge 1, Laser Focus 1.
**Why one batch:** each sets a short state that one later check reads. This batch helps the most species.

- **Rage:** 20 power; Attack +1 for each damaging hit taken until the user's next move.
- **Destiny Bond:** until the user's next move, an opponent whose move knocks it out faints too. In Gen VII a second use in a row fails. Future Sight and end-of-turn damage do not count.
- **Grudge:** like Destiny Bond, but the knocking-out move loses all its PP.
- **Charge:** Sp. Def +1; the next move has double power if it is Electric. In Gen VII the charge ends after the next move of any type†.
- **Laser Focus:** always critical until the end of the next turn; using it again refreshes it†. Battle Armor, Shell Armor, and Lucky Chant still block criticals.
- **Endure:** priority +4; survives moves with 1 HP. Shares Protect's chain (1/3 each time in a row). PokeAPI's 50% is older.
- **Quick Guard:** priority +3; blocks moves with priority above 0 for the side. **Wide Guard:** priority +3; blocks spread moves for the side. Both matter in Single.
  They fail when the user acts last. They do not fail through repetition but do raise Protect's chain†. Feint breaks them.
- **Lucky Chant:** 5 turns, no critical hits against the side.

**New engine pieces:** a "cleared when the holder acts" lifetime, a reaction to a knockout by a move (next to Aftermath and Moxie), a survive-at-1 rule after Sturdy and Focus Sash,
two one-turn side guards, one side condition, and a crit stage override.
**Depends on:** nothing hard. After 24 is better, because its priority moves (Sucker Punch, Fake Out) make Quick Guard testable. **Size and risk:** medium, at the upper end. Main risk: Destiny Bond when both sides faint at once; the existing simultaneous-faint rule makes that a Defeat for the player.
**Owner decision:** keep that Defeat when Destiny Bond takes both last Pokemon. **Recommended: yes**, as for Self-Destruct.

## Batch 29: sleep and countdowns

**Moves (6, 14 species):** Curse 6, Nightmare 4, Uproar 4, Yawn 3, Perish Song 2, Snore 1.
**Why one batch:** end-of-turn damage or a countdown, most of it tied to sleep.

- **Curse, user not Ghost:** Speed -1, Attack +1, Defense +1. **User is Ghost:** pays half of max HP; the target loses 1/4 each turn until it leaves. Goes through Protect and Substitute.
- **Nightmare:** a sleeping target loses 1/4 each turn; ends when it wakes. Substitute blocks it.
- **Yawn:** the target falls asleep at the end of the next turn. Fails if it already has a status. Insomnia is checked again at that moment.
- **Perish Song:** every battler that hears it faints after three more turn ends unless it leaves. Soundproof is immune. It is announced once for the whole field.
- **Uproar:** 90 power, a sound move, locks the user for 3 turns (PokeAPI's 2 to 5 is older). It wakes everyone, and nobody can fall asleep, Rest included.
- **Snore:** 50 power, 30% flinch, a sound move, usable only while asleep.
- **End-of-turn order†:** Nightmare 11, Curse 12, partial trap 13 (the engine already uses 13), Yawn 23, Perish Song 24, Uproar 28.

**New engine pieces:** four volatiles, a move whose target and effects depend on the user's type, a field-wide "no sleep" check, a lock without the confusion of `RampageLock`, and the "usable asleep" trait in the pre-move gate.
**Depends on:** 22a (Rest). It should come before 32 and 35. **Size and risk:** medium. Main risk: Curse's two forms, because the target class is fixed per row today. Use the user's current type, so Batch 30 then works without a change.
**Owner decision:** Perish Song that faints both last Pokemon at once: keep the existing Defeat rule. **Recommended: yes.**

## Batch 30: types and Abilities

**Moves (9, 20 species):** Soak 5, Reflect Type 2, Synchronoise 2, Conversion 1, Conversion 2 1, Camouflage 1, Worry Seed 4, Gastro Acid 4, Role Play 2.
**Why one batch:** each replaces what a battler is until it leaves the field.

- **Soak:** the target becomes pure Water; fails if it already is. **Reflect Type:** the user takes the target's types.
- **Conversion:** the user takes the type of the first move in its list; fails if it already has it (PokeAPI's random pick is older).
- **Conversion 2:** a random type that resists or is immune to the target's last used move†; fails if there is none.
- **Camouflage:** Normal without terrain; Electric, Grass, Fairy, or Psychic by terrain. The real games also use the location, which this game does not have.
- **Synchronoise:** 120 power, hits all adjacent battlers that share a type with the user.
- **Worry Seed:** the Ability becomes Insomnia and a sleeping target wakes. **Gastro Acid:** the Ability stops working. **Role Play:** the user copies the target's Ability;
  fails if both are the same, or if the target has Trace or Imposter†.

**New engine pieces:** a changed type stored on the battler and read through Batch 22a's `BattleEffectiveTypes`; one effect kind for a type change and one for an Ability change; the first writer of `bAbilitySuppressed`.
**Depends on:** 22a (Roost). Batch 23's Burn Up may already add the stored type; reuse it. **Size and risk:** medium, at the upper end. Main risks: type reads that Roost could leave alone (switch-in, trapping, scouting, snapshot, opponent AI) must now change too;
and an Ability that ends mid-battle must also end its registered triggers.
Build the six type moves (10 species) first. The three Ability moves (10 species) can become their own batch.
**Owner decision:** Camouflage without terrain is always Normal. **Recommended: yes.**

## Batch 31: move slots, PP, and weight

**Moves (8, 19 species):** Low Kick 6, Last Resort 4, Spite 3, Heavy Slam 2, Imprison 2, Mimic 2, Trump Card 1, Round 1.
**Why one batch:** each reads or changes facts about move slots, or takes its power from one new fact.

- **Last Resort:** 140 power; works only if every other known move was used since the user entered, and it knows at least two moves.
- **Trump Card:** never misses. Power by PP left after paying: 0 gives 200, 1 gives 80, 2 gives 60, 3 gives 50, more gives 40. Serebii prints 75 and 190; PokeAPI agrees with Showdown.
- **Spite:** the target's last move loses 4 PP; fails if there is none or it has 0 PP.
- **Imprison:** opponents cannot use moves the user knows, until the user leaves. It never fails for lack of a shared move†.
- **Mimic:** its slot becomes the target's last move until the user leaves, with that move's full base PP† (PokeAPI's 5 is older). Fails if the user is transformed or knows the move.
- **Round:** 60 power, a sound move, double if Round was already used this turn. In Double it also pulls the ally's Round forward; that part waits for After You.
- **Low Kick:** 20, 40, 60, 80, 100, 120 power from 0, 10, 25, 50, 100, 200 kg. **Heavy Slam:** 40 to 120 power at 1, 2, 3, 4, 5 times the target's weight; double and sure to hit against Minimize.

**New engine pieces:** a "used since entry" answer (from the ordered events, in `BattleTurnHistory`), a PP-loss effect, a move-choice block from an opponent, a single-slot change that ends on exit, and up to five `PowerRule` names.
Weight adds one field to species rows, the table row, the importer, the validator, and the catalog. PokeAPI has a weight for all 153 species.
**Depends on:** nothing hard. Mimic does not call a move, so it does not have to wait for Batches 34 and 35. **Size and risk:** medium. Main risk: Mimic together with Transform's stored own moves.
**Owner decisions:** (a) add species weights from PokeAPI. **Recommended: yes**; without them this batch is 6 moves for 11 species. (b) Round's queue jump later. **Recommended: yes.**

## Batch 32: position-bound moves

**Moves (3, 9 species):** Future Sight 5, Healing Wish 2, Baton Pass 2.
**Why one batch:** the effect belongs to the position on the field, not to the Pokemon standing there.

- **Future Sight:** 120 power, hits the position at the end of the second turn after use. Fails while one is pending there. Goes through Protect; Dark types are immune.
  Showdown calculates the damage when it lands†; PokeAPI's text (typeless, calculated on use) is older. PokeAPI and Serebii say no critical hit; Showdown does not forbid one†.
- **Healing Wish:** the user faints and its replacement is fully healed and cured. Fails without a reserve. In Gen VII it is used up even if the replacement needs nothing†.
- **Baton Pass:** PP 40, works while trapped, fails without a reserve. Passes stages, confusion, Leech Seed, Substitute, Focus Energy, Ingrain, Aqua Ring, Curse, the Perish Song
  count, Magnet Rise, Telekinesis, Gastro Acid, and Laser Focus. Does not pass Yawn, Foresight, Stockpile, Encore, Disable, or Minimize†.
  Sources differ on Lock-On, and Showdown also passes Taunt; settle both when building.

**New engine pieces:** a condition stored on an active position, a delayed hit whose user may have left, and the `BatonPassLike` transfer that today is refused.
**Depends on:** 22b, 26 to 30 (it must know every volatile), and 24 (Pursuit). **Size and risk:** medium, few moves but deep changes. Main risk: volatiles have triggers and a source battler; moving them to another battler must move both.
**Owner decision:** Future Sight uses the user's stats when it lands and cannot be a critical hit. **Recommended: yes** (Showdown for the first, the other two sources for the second).

## Batch 33: held items

**Moves (6, 22 species):** Fling 7, Belch 6, Pluck 4, Natural Gift 4, Bestow 3, Bug Bite 2.
**Why one batch:** each uses up, eats, or gives away a held item. This outline records the item facts only; it does not plan item batches.

| Move | Rule | Item facts needed |
|---|---|---|
| Fling | Throws the item; power and extra effect come from it; fails without one | Fling power and effect for each held item |
| Natural Gift | Uses up the Berry; power and type come from it | Power and type per Berry (Sitrus: Psychic 80, Lum: Flying 80) |
| Pluck, Bug Bite | 60 power; the user eats the target's Berry; no double power | Is it a Berry; its effect usable by another eater |
| Belch | 120 power, accuracy 90; selectable only after eating a Berry in this battle, even after switching | A "has eaten a Berry" fact; no item data |
| Bestow | Gives the item to a target that has none; goes through Substitute, and through Protect† | None beyond `bCanBeTakenByMove` |

**Fling trap:** Showdown's item data has no Fling power for the 17 Plates in the catalog; PokeAPI has 90 for them. Take the powers from PokeAPI and compare with Showdown.
Showdown's Sitrus and Lum rows have no value either; a Berry throws at 10, and the target eats it.
**New engine pieces:** two held-item operations (give, eat the target's), item-based power and type, the eaten-Berry fact, and a move-choice block.
**Depends on:** the item work. With only two Berries today, build this after the catalog has its Berries. Covet and Switcheroo need no item facts, so they are in Batch 25. **Size and risk:** medium. Main risk: Berry effects are written for a holder, not for another eater.
**Owner decision:** wait for more Berries. **Recommended: yes**, but do not hold back other batches for it.

## Batch 34: calling a move, part 1

**Moves (3, 9 species):** Mirror Move 5, Me First 3, Copycat 1.
**Why one batch:** the engine must run a move other than the selected one. These three get it from what just happened, without a random pick.

- **Mirror Move:** uses the target's last move, if that move can be mirrored. **Copycat:** uses the last move used in the battle, except those that refuse it.
- **Me First:** uses the damaging move the target is about to use, at 1.5 times the power. Fails if the target already acted or chose a status move.
- The called move costs no PP of its own. Encore cannot lock these moves.

**New engine pieces:** an "executed move" separate from the selected move, through target resolution, effects, stale checks, events, and replay; and the three call traits.
**Depends on:** all earlier batches in practice. The longer the move list, the more a called move can do. **Size and risk:** large. This is the riskiest change in the plan: PP, Choice locks, last-move memory, Pressure, charge moves, and turn history must each say which of the two moves they mean.
**Owner decision:** screen text for the called move: show its name as a second move line. **Recommended: yes**; it is the one text these moves need to be understood.

## Batch 35: calling a move, part 2

**Moves (3, 4 species):** Metronome 2, Sleep Talk 1, Magic Coat 1.
**Why one batch:** the same call path with a random pick, or with a reflected move.

- **Metronome:** any move with the Metronome trait, at random. Showdown's Gen VII list has 604; 335 of them are in the catalog today.
- **Sleep Talk:** only while asleep; a random other known move, without charge moves and the refused ones; costs no PP of the called move.
- **Magic Coat:** priority +4; sends back reflectable status moves this turn. 48 moves in today's catalog are reflectable. A reflected move cannot be reflected again.

**New engine pieces:** a random pick with its own purpose, an action without a selected move of the battler (Magic Coat), and the last traits.
**Depends on:** 34; 29 for the asleep gate; 22a (Rest) for a useful Sleep Talk. **Size and risk:** medium. Main risk: reflecting a move with several targets, or one aimed at a side.
**Owner decision:** Metronome picks only from moves that exist in the catalog. **Recommended: yes.** Each new move then changes what a given seed picks.

## Order and reasons

1. **Finish 22, 23, and 24 first.** They supply grounding, field effects, Roost's types, Smack Down, and the timing moves used here.
2. **Then follow the numbers, 25 to 32.** 25 is first because Abra has no usable move until Teleport exists, and it needs nothing else.
   If Abra matters sooner, build 25 before 22.
3. **26 to 28** bring the most species for the work: 76 of 113 are reached after 28. 26 to 30 can change places, except that 27 needs 22b, 23, and 24.
4. **32 after 26 to 30**, because Baton Pass must sort every lasting state into "passes" or "does not pass".
5. **33 whenever the Berries are ready**, even earlier than its number. **34 and 35 last:** they give the least per unit of work and gain from every move that exists.

## Deferred and blocked

| Move | Species | Recommendation | Reason |
|---|---|---|---|
| Captivate | 8 | Blocked | Needs gender, which the owner has not decided. No gender work is planned here |
| Rage Powder | 3 | Defer | Fails without an ally. Small later: Follow Me's effect plus the Powder rule |
| Spotlight | 3 | Defer | Fails without an ally. Follow Me's effect put on a chosen target |
| After You | 1 | Defer | Fails without an ally. Needs the queue to be reordered; build it with Round's queue jump |
| Ally Switch | 2 | Defer | Already excluded from Single. Needs two allies to swap positions |
| Magnetic Flux | 2 | Skip | Works only for Plus and Minus; none of the 153 species has either, so it would always fail, in Double too |
| Sky Drop | 1 | Defer | One learner (Aerodactyl). Carries the target for a turn, blocks both, and has a 200 kg limit |

- Quick Guard, Wide Guard, and Round are not in this list: they do something in a Single battle.
- When a Double battle becomes playable, build Rage Powder, Spotlight, After You, Ally Switch, Round's queue jump, and Acupressure on an ally as one small batch.
- Until then, add Rage Powder, Spotlight, After You, and Magnetic Flux to the exclusion file with a reason. The debug menu then explains why they are missing.

## Owner decisions in one place

**Owner, 2026-12-25:** accepted every recommended default below. Do not reopen.

1. **Eleven batches in this order.** **Recommended: yes.**
2. **Species weights from PokeAPI** (Low Kick, Heavy Slam, later Sky Drop). **Recommended: yes, in Batch 31.**
3. **Exclude the four ally-only moves with a reason**, instead of offering moves that always fail. **Recommended: yes.** The real games offer them and let them fail.
4. **Defer Sky Drop.** **Recommended: yes.**
5. **Batch 33 waits for Berries.** **Recommended: yes.**
6. **Metronome picks from the catalog only.** **Recommended: yes.**
7. The smaller choices stay in their batches: Teleport while trapped, Pay Day coins, Acupressure on an ally, Magnet Rise with Levitate, both sides fainting at once,
   Camouflage, Round's queue jump, Future Sight, and the text for a called move. All have a recommended default. Gender stays open; only Captivate waits for it here.

## Coverage check

A script read `move_learnsets.json`, `moves.json`, and the lists above, and confirmed:
- 119 level-up moves are undefined today: the 82 here plus 37 in Batches 22 to 24.
- Each of the 82 appears exactly once: 75 in Batches 25 to 35 (10 + 10 + 8 + 9 + 6 + 9 + 8 + 3 + 6 + 3 + 3), 6 deferred or skipped, 1 blocked.

## Not verified

- Teleport while the user is trapped: no source that could be read states the Gen VII rule.
- How far Batches 23 and 24 change the free flag, stored types, and queue. Read their final code before designing 25, 27, 28, or 30.
- Points marked †, and the batch sizes, which are judgments from reading the seams named above.
