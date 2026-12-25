# Move Batch 22 plan: healing and field

**Written:** 2026-12-25. **Status:** plan only; not built. Scope and defaults accepted by the owner 2026-12-25. Checked against HEAD `1fff44d5`.
Function names are the reference; line numbers will move.

## Recommendation

Twelve moves is too much for one batch. Build two, each finished and validated before the next:

- **22a, healing, cures, and stat stages (8 moves, 37 species):** Moonlight, Synthesis, Growth, Haze, Refresh, Aromatherapy, Rest, Roost.
  Nothing lasts past the turn except the sleep Rest causes, which exists.
- **22b, lasting effects (4 moves, 18 species):** Aqua Ring, Ingrain, Water Sport, Mud Sport. Two new lasting volatiles and a new kind of field condition.

Together they reach 50 species. Build Roost last in 22a: it touches the most code, and it can become its own 22c without holding up the other seven.

## Moves

Counted by script: all twelve are undefined today, have no presentation row, and are in the level-up learnsets.
All are Status moves with priority 0 that never miss.

| Move | No. | Type | PP | Batch | Species | Learners |
|---|---|---|---|---|---|---|
| Roost | 355 | Flying | 10 | a | 10 | Pidgey, Pidgeotto, Pidgeot, Spearow, Fearow, Articuno, Zapdos, Moltres, Dragonite, Pelipper |
| Growth | 74 | Normal | 20 | a | 10 | Bulbasaur, Ivysaur, Venusaur, Oddish, Gloom, Paras, Parasect, Bellsprout, Weepinbell, Tangela |
| Haze | 114 | Ice | 30 | a | 7 | Ekans, Arbok, Zubat, Golbat, Koffing, Weezing, Vaporeon |
| Rest | 156 | Psychic | 10 | a | 5 | Jigglypuff, Seel, Dewgong, Tauros, Snorlax |
| Moonlight | 236 | Fairy | 5 | a | 3 | Clefairy, Oddish, Gloom |
| Synthesis | 235 | Grass | 5 | a | 3 | Bulbasaur, Ivysaur, Venusaur |
| Aromatherapy | 312 | Grass | 5 | a | 3 | Paras, Parasect, Vileplume |
| Refresh | 287 | Normal | 20 | a | 3 | Eevee, Chansey, Lickitung |
| Water Sport | 346 | Water | 15 | b | 8 | Psyduck, Golduck, Poliwag, Poliwhirl, Seel, Goldeen, Seaking, Pelipper |
| Mud Sport | 300 | Ground | 15 | b | 7 | Geodude, Graveler, Golem, Onix, Krabby, Kingler, Excadrill |
| Aqua Ring | 392 | Water | 20 | b | 5 | Seel, Dewgong, Goldeen, Seaking, Vaporeon |
| Ingrain | 275 | Grass | 20 | b | 1 | Tangela |

**PP trap:** the pinned PokeAPI files give Roost and Rest PP 5, a Gen IX value with no changelog row. Showdown's Gen VIII override and
Serebii's Gen VII page both say 10, so the generator output needs a hand correction, as Soft-Boiled and Slack Off already have.

## Sources

- **Values:** PokeAPI at the pinned commit. **Formulas:** Showdown `data/moves.ts` with the gen8 and gen7 overrides, `sim/`, and its Roost, Haze, Ingrain,
  and Heal Bell tests. **Cross-check:** Serebii's Gen VII attackdex and PokeAPI effect text.
- **Bulbapedia was not read directly.** Its site answered every request with a bot check. Search summaries of its Roost, Aromatherapy, and Rest
  pages agree with Showdown where they cover the same point. Points marked † rest on Showdown alone.

## Gen VII behavior

- **Moonlight, Synthesis:** heal 1/2 of max HP; 2/3 in sun; 1/4 in rain, sandstorm, or hail. Weather suppressed by Cloud Nine counts as none.
  They fail at full HP. Rounding is half down†: 101 max HP heals 50, where Recover heals 51.
- **Growth:** +1 Attack and +1 Sp. Atk; +2 each in effective sun.
- **Haze:** sets all seven stages of every active battler on both sides to 0. It goes through Substitute and Protect, does not remove Focus Energy, and
  does not fail when nothing changes. It is not a stat drop, so Clear Body does not stop it and Defiant does not react.
- **Refresh:** cures burn, paralysis, poison, and toxic; fails without one. It does not cure sleep or freeze, but no user can act in either state.
- **Aromatherapy:** cures the user, the active ally, and the benched party. An ally behind a Substitute is skipped; the user never is. Fails if nobody
  was cured. PokeAPI also mentions confusion; Showdown cures only major statuses, so follow Showdown.
- **Rest:** fails at full HP, or when the user cannot sleep: Insomnia, Vital Spirit, Leaf Guard in sun, or grounded on Electric or Misty Terrain. Otherwise sleep
  replaces any other status and HP is fully restored. The user misses two turns and acts on the third; one turn with Early Bird. Safeguard and the
  user's own Substitute do not stop it.
  A Lum Berry wakes the user at once, and the heal still happens†.
- **Roost:** heals 1/2 (half up, like Recover), then the user is not Flying-type for the rest of the turn. At full HP it fails and the type stays†.
  A pure Flying type becomes Normal. The user counts as grounded unless Levitate or an Air Balloon holds it up.
- **Aqua Ring, Ingrain:** heal 1/16 of max HP (rounded down, at least 1) at the end of each turn. Using one again fails. Both end when the user leaves.
- **Ingrain also:** the user cannot choose to switch and cannot be dragged out (Roar, Whirlwind, Dragon Tail, Circle Throw; the last two still deal damage).
  U-turn still works. It is grounded even with Levitate, Flying, or an Air Balloon.
- **Water Sport, Mud Sport:** for 5 turns, Fire or Electric moves have base power x 1352/4096†, for every battler. The effect stays when the user leaves,
  both can be active together, and repeating an active one fails. PokeAPI's text (half power, ends with the user) is the older rule.
- **End-of-turn order:** weather 1, Grassy Terrain 5, **Aqua Ring 6, Ingrain 7**, Leech Seed 8, poison 9, burn 10. The engine's numbers already match Showdown.

Not in the catalog, so no work now: Heal Block, Uproar, Big Root, Gravity, Smack Down, Magnet Rise, Baton Pass, Sleep Talk, Snore, Sap Sipper, Sweet Veil.

## Design: 22a

**Rows**

| Move | Target class | Effects in order |
|---|---|---|
| Moonlight, Synthesis | Self | Heal 1/2, `ScalesWithWeather` |
| Growth | Self | Attack +1, Sp. Atk +1, both `DoubledInSun` |
| Haze | Field | `ResetStatStages` on Field |
| Refresh | Self | `CureMajorStatus` on User |
| Aromatherapy | UserSide | `CureMajorStatus` on UserSide |
| Rest | Self | `RestSleep` on User; Heal 1/1, `RequiresPreviousEffect` |
| Roost | Self | Heal 1/2; ApplyCondition `Condition.Roost`, `RequiresPreviousEffect` |

**Why new pieces are needed**
- After an effect fails, `TryApplyOrdinaryDescriptor` still runs the next one. Without a gate, Roost at full HP would drop Flying and a blocked Rest would heal.
  The gate must read "the previous effect applied", not "the user is asleep", because of Lum Berry.
- `ApplyCondition` refuses a battler that already has a status, and rolls the sleep length. Rest must replace the status and use a fixed 3, with no draw.
  The status trigger already accepts 2 to 4 turns.
- `RemoveCondition` cures one named status, never reports a failure with `OptionalIfAbsent`, and cannot reach a party.

**Enum additions** in `BattleDefinitions.h`: effect kinds `RestSleep = 19`, `CureMajorStatus = 20`, `ResetStatStages = 21`; effect flags
`RequiresPreviousEffect` (bit 12), `ScalesWithWeather` (13), `DoubledInSun` (14). Add no move flags: only bit 31 is left. In `BattleEvent.h`: `StatStagesReset = 62`.
In `BattleVolatile.h`: `Roost = 16`.

| New file (`Private/Battle/`) | Owns |
|---|---|
| `BattleHealingMoveRules.h/.cpp` | Pure math: heal amount by weather with half-down rounding, sun-doubled stat change |
| `BattleEffectExecutorHealingMoves.cpp` | Context side of the weather heal, the sun boost, and the `RequiresPreviousEffect` gate |
| `BattleEffectExecutorRest.cpp` | Rest's checks (full HP reports Capped, like Recover), status replacement, fixed sleep |
| `BattleEffectExecutorStatusCure.cpp` | Cure of the user, or of each battler on the user's side, benched included |
| `BattleEffectExecutorStageReset.cpp` | Haze |
| `BattleEffectiveTypes.h/.cpp` | A battler's current types: species types, minus Flying while Roost is active |

**Extend, with dispatch lines only**
- `BattleEffectExecutor.cpp` (2,552 lines): `IsKnownEffectKind`, `IsEffectTargetShapeCompatible`, `MutationEventType`, the known-flags constant, the heal amount
  through one context call with a default (four test contexts implement the interface).
- `BattleEffectExecutorConditions.cpp` (2,332): `TryShouldSkipEffectDescriptor`, the `ApplyNonHpEffect` switch.
- `BattleDefinitionCatalog.cpp`: known kinds, the authoring shape of the new kinds and flags. `BattleDataTableAdapter.cpp`: names.
- `BattleEvent.cpp`: the enum bound and shape. `BattleTurnHistory.cpp` `IsMoveChange`: `StatStagesReset`, or Stomping Tantrum could misread Haze.
- `BattleVolatile.cpp`: Roost, a one-turn volatile that ends the way Flinch does.

**Roost's type reads.** Use `BattleEffectiveTypes` where a battler can be read later in the turn it roosted: `BattleEffectExecutorDamage.cpp` (hit rules, effectiveness, STAB),
`BattleEffectExecutorAbilityBypass.cpp`, `BattleEffectExecutorAbilityContact.cpp`, both type reads in `BattleEffectExecutorConditions.cpp`, `TryIsGrounded`, `TryResolveGrounded` (`BattleEngineCommon.h`), and
the weather check in `BattleEngineEndTurn.cpp`. Leave switch-in, trapping, scouting, snapshot, and opponent-AI reads alone: Roost is over before they run.
Snapshot and AI must keep using the same types, or `TryResolveExactEffectiveness` reports an internal failure.

**Two on-screen problems to handle in code-behind**
1. `BattleGameModeSpecialEffectFeedback.cpp` rejects a public `StatusChanged` event whose target is missing from the player's snapshot. An opponent's benched
   Pokemon is missing, so an opponent's Aromatherapy would break the feedback and leak its bench. Publish benched cures with `OwningTrainer` visibility and skip those events there.
2. Haze must not publish `StatStageChanged` per stat. The screen would print up to 28 "rose" and "fell" lines. The single `StatStagesReset` event avoids it.

## Design: 22b

- **Aqua Ring, Ingrain:** volatiles 17 and 18 in `BattleVolatile.h/.cpp`, applied with the existing `ApplyCondition`, with end-of-turn triggers at 6 and 7.
  New `BattleEngineResidualHealing.h/.cpp` heals and publishes `Healing` and `HPChanged`, following `BattleEngineAbilityHealer`; one short branch in `BattleEngineEndTurn.cpp` calls it.
- **Ingrain's switch block:** `ShouldBlockVoluntarySwitch` and the volatile loop in `BattleEngineSwitchPipeline.h`. For drags, one check in
  `TryResolveForcedSwitches` before the legality build, so no random draw happens. Do not add it to the source-dependent cleanup lists: it belongs to its own user.
- **Ingrain's grounding:** a "forced grounded" fact in `FBattleGroundedFacts`, set by both callers; it wins over Flying, Levitate, and Air Balloon but not
  semi-invulnerability. Air Balloon's own Ground immunity (`ShouldAirBalloonPreventMove`) must stop too. Tangela with an Air Balloon is the only reachable case today.
- **Sports:** a new `EBattleConditionKind::FieldEffect = 8` stored in `Field.Effects`, which already exists, is validated, compared, and shown in snapshots, but is unused.
  Do not reuse Rooms: a repeated Room turns itself off, and a repeated Sport must fail.
  New ids 23 and 24 in `BattleFieldSideConditions.h/.cpp`; add `Field.Effects` to the find, find-mutable, remove, and set functions in `BattleEngineCommon.*` and the executor.
  The power change is a base-power modifier next to the terrain one, in a new `BattleEffectExecutorFieldPower.cpp`.
- Both need rows and proofs in the C11A coverage manifest (`BattleCanonicalIntegrationTestSupport.cpp`).

## Data and import

- Append rows to `moves.json` and `move_presentations.json`; to `conditions.json`, `Condition.Roost` in 22a and `AquaRing`, `Ingrain`, `WaterSport`, `MudSport` in 22b.
  Keep existing rows byte-stable. Learnsets need no change.
- `generate_pokeapi_move_batch.py` skips field and party targets and would emit empty effects for most of the others. Take names, types, and USUM text
  from it, and write the effects by hand.
- `battle_source_validation.py`: new kinds, flags, target rules, and `FieldEffect`. New tests: `tests/test_dex_part2_healing.py` and `tests/test_dex_part2_lasting_effects.py`.
- Import profile `dex_part2_focus_energy` already covers moves, presentations, and conditions. Probe, import, verify, editor closed.

## Test harness split: needed, do it first

`BattleMoveBehaviorScenarioTestSupport.cpp` has 980 lines, and this batch needs a starting status for reserves and a read of field effects.
Before adding them, move the Double battle part (`MakeSpreadSpec`, `MakeSpreadDice`, `GetSpreadAction`, `TryRunSpread`, `CheckSpread`, about 280 lines) to
`BattleMoveBehaviorSpreadScenarioTestSupport.cpp`, and the helpers both halves use to a private `BattleMoveBehaviorScenarioReadout.h/.cpp`. This is a pure move: the public header and all test names stay.

## MoveBehavior scenarios

**22a:** `BattleMoveBehaviorHealingTests.cpp`, `BattleMoveBehaviorStatusCureTests.cpp`, `BattleMoveBehaviorRoostTests.cpp`

- **Healing.WeatherHeal:** no weather, sun, rain, sandstorm, hail, Snow, sun under Cloud Nine, full HP, a max HP that shows the rounding.
- **Healing.Growth:** +1 each; +2 in sun; +1 in sun under Cloud Nine; at +5 in sun; one stat capped; both capped.
- **Healing.Haze:** both sides reset, raised and lowered; target behind Substitute and behind Protect; no Defiant or Clear Body reaction; Focus Energy stays; nothing
  to reset is not a failure for Stomping Tantrum; all four battlers in a Double battle.
- **Healing.Rest:** two missed turns, then acts; Early Bird; replaces burn and toxic; full HP; Insomnia, Vital Spirit, Leaf Guard in and out of sun;
  Electric and Misty Terrain, grounded and not; through Safeguard and own Substitute; Lum Berry; no sleep-length draw.
- **StatusCure.Refresh:** burn, paralysis, poison, toxic, no status; toxic damage stops.
- **StatusCure.Aromatherapy:** user; benched member, which then enters without its status; ally; ally behind a Substitute; user behind one; nobody cured; opponent unaffected.
- **Roost.Types:** Earthquake hits after Roost and misses before it; Electric and Ice effectiveness after Roost; Flying back next turn; full HP keeps Flying; Grassy
  Terrain heals the roosted user; a transformed user; Levitate and Air Balloon stay airborne.

**22b:** `BattleMoveBehaviorResidualHealingTests.cpp`, `BattleMoveBehaviorFieldPowerTests.cpp`

- **ResidualHealing.AquaRing:** amount, minimum 1, full HP, repeat fails, ends on switch, heals before Leech Seed and poison damage, both effects together.
- **ResidualHealing.Ingrain:** switch refused; Roar blocked with no draw; Dragon Tail damages without dragging; U-turn leaves; Air Balloon holder hit by Earthquake.
- **FieldPower.Sports:** exact damage for Fire and Electric, other types unchanged, both sides, both Sports together, user leaves, repeat fails, gone after 5 turns, with rain.

**Atomic:** heal math, `BattleEffectiveTypes` (including pure Flying, which no learner has), grounding facts, field-condition lifecycle, catalog rejection of bad rows,
event shape, own-trainer visibility of benched cures.

## Sweep

- Preview with `move_sweep_plan.py <moves> --summary`, then run `Invoke-MoveSweep.ps1 -Moves` with the batch's names, not `-Changed`.
- These moves deal no damage and the user starts at full HP, so the sweep proves little here. MoveBehavior is the proof. Add that to the README's known limits.
- For 22b, add a Water Sport and a Mud Sport setup state in `move_sweep_rules.py` and `move_sweep_plan.py` for Fire and Electric moves. First check whether `@smogon/calc` 0.12.0 models them; if not, scale the power in the oracle.

## Opponent AI

No change. Like Recover today, the healing, cure, and field moves score nothing, and Growth's +1 is below the +2 the scorer rewards.
The AI will rarely pick these moves on purpose.

## Risks

1. **Roost's type reads.** A missed one gives a wrong result with no error. The scenarios cover each changed site.
2. **Aromatherapy and the bench:** status triggers of benched battlers must be cleaned up, not only the status id, plus the feedback problem above.
3. **Large files:** three touched files are above 2,000 lines and may only gain dispatch lines.
4. **Work in progress:** while this plan was written, uncommitted damage-boost item changes appeared in `BattleEffectExecutorDamage.cpp`, `BattleEffectExecutorContext.h`,
   `BattleItem.*`, the validator, the importer, and the sweep planner. Finish and validate those first: this batch changes most of the same files.

## Order and validation

1. Harness split; run `PokemonSolarus.Battle.MoveBehavior` once. 2. 22a enums and headers together, then rules and executor files, with atomic tests.
3. Validator, rows, Python tests (`python -I`). 4. Probe, import, verify. 5. Scenarios: heals, Growth, Haze, cures, Rest, then Roost. 6. Sweep.
7. `Game/Tools/Validation/Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then `-Filter PokemonSolarus.Battle`, and one `-ForceUnity` build.
8. README files, handoff, and `active.md`. Repeat steps 2 to 8 for 22b.

One headless editor at a time. PIE stays the owner's and does not gate the batch.

## Owner decisions

**Owner, 2026-12-25:** accepted every recommended default below. Do not reopen.

1. **Scope:** build 22a, then 22b. **Recommended: yes.**
2. **Moonlight and Synthesis in Snow** (the project's Gen IX weather, absent from Gen VII): heal 1/4, as in Gen IX and like Hail. **Recommended: yes.**
3. **Aromatherapy with a partner trainer:** also cure the partner's whole party, as Showdown does. **Recommended: yes.** Batch 21's Retaliate counts only the user's own party; Showdown treats the two differently too.
4. **PP 10 for Roost and Rest** (Gen VII) instead of PokeAPI's 5. **Recommended: yes.** Recover still has the Gen IX value 5, while Soft-Boiled and Slack Off have 10; changing it is a separate one-row fix.
5. **Battle text:** add none now, as in Batch 21. Haze, Aromatherapy, Aqua Ring, and Ingrain have messages in the real games. **Recommended: later, as one text pass.**
6. **Opponent AI:** leave it. **Recommended: yes**; teaching it to heal is its own task.
