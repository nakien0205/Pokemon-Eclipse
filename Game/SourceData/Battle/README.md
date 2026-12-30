# Source Data

`Game/SourceData/` contains hand-authored source data and the tooling that validates and converts it into runtime Unreal assets.

For Battle data, the editable source of truth is under:

```text
Game/SourceData/Battle/Initial/
```

Do not treat imported `.uasset` DataTables as the authoring source when corresponding source JSON exists.

`dex_001_151_abilities_batch1_provenance.json` pins the approved ten-Ability
behavior batch to source commits and initial JSON hashes. It is audit-only;
runtime ability behavior is implemented in C++ and this batch has no data import.

`dex_001_151_abilities_batch2_provenance.json` pins the next ten behavior IDs,
their Gen VII rule sources, and the unchanged editable source hashes. It is
audit-only and has no data import.

`dex_001_151_abilities_batch3_provenance.json` records the third ten-Ability
behavior batch, unchanged Initial source hashes, and linked build and Automation
report evidence. It also records the approved scope revision, preserved inputs,
Shift/Defog follow-up repairs, Berry coverage deferral, and excluded diagnostics.
Gravity handling is deferred under the revised approved draft. This audit
record is not runtime source data and has no data import.

## Battle data pipeline

```text
Battle/Initial/*.json
        ↓
battle_source_validation.py
        ↓
import_initial_battle_data.py
        ↓
Game/Content/Data/Battle/Initial/*.uasset
        ↓
Battle DataTable adapter / definition catalog / runtime source
        ↓
Battle runtime
```

Validation runs before live Unreal asset mutation.

## Authoritative Battle source

`Battle/Initial/` currently contains:

* `species_forms.json`
* `natures.json`
* `moves.json`
* `abilities.json`
* `items.json`
* `conditions.json`
* `type_chart.json`
* `display_names.json`
* `move_presentations.json`
* `item_presentations.json`
* `runtime_scenario.json`
* `move_learnsets.json`
* `single_battle_move_exclusions.json` — explicit Single Battle selector exclusions and reasons; no executable move definition.

### National Dex 051–150 Part 2, Batch 2

The approved stat-stage batch adds Acid Armor, Agility, Amnesia, Harden, Iron Defense,
Scary Face, Screech, Sharpen, Tail Whip, and Withdraw. At Batch 2, the source
bundle had 102 move definitions and 50 move presentations. There were 315 undefined moves
referenced by the 100 in-range species and 361 across all 153 learnsets.
Those counts include Ally Switch, which remains undefined and is explicitly
excluded from the current Single Battle selector. Kadabra and Alakazam learn it;
the existing debug-menu status text displays its specific reason.

The only Batch 2 import profile is `dex_part2_stat_stages`, which writes
`moves`, `move_presentations`, and `single_battle_move_exclusions` together.
Exact PokeAPI USUM CSV pins, Project Pokémon USUM description URLs and UTF-8
hashes, retained source hashes, and gap accounting are recorded in
`dex_051_150_part2_batch2_provenance.json`. The validator holds executable
source facts and the exclusion contract. No ability effect or non-level-up
acquisition family is introduced.

### National Dex 051–150 Part 2, Batch 3

Batch 3 adds Fire Punch, Ice Punch, Thunder Punch, Poison Sting, Thunder Shock,
Thunderbolt, Sludge, Fire Blast, Poison Jab, and Gunk Shot. Each has ordered
Damage then ApplyCondition descriptors and uses the BattleEngine's existing
major-status, hit, PP, event, and replay rules. At Batch 3, source totals were
112 moves and 60 presentations. The 100 species in National Dex 051–150
referenced 305 undefined moves; all 153 learnsets referenced 351 undefined
moves. Ally Switch was the one explicit Single Battle exclusion within those
counts.

`dex_051_150_part2_batch3_provenance.json` records the pinned PokeAPI CSV
hashes and USUM facts, exact Project Pokémon description URLs and UTF-8
description hashes, retained Batch 2 source hashes, and final source counts.
The `dex_part2_major_status_secondary` import profile writes only
`moves` and `move_presentations` in one transaction. Learnsets, the
exclusion table, BattleEngine, and UI assets are outside this batch.

### National Dex 051–150 Part 2, Batch 4

Batch 4 adds Aerial Ace, Aura Sphere, Feint Attack, Magical Leaf, Magnet Bomb,
Shadow Punch, Shock Wave, Aqua Jet, Bullet Punch, Extreme Speed, Ice Shard,
Mach Punch, Vacuum Wave, and Vital Throw. All 14 use the existing single-target
Damage effect. Seven have literal always-hit accuracy, six have ordinary
numeric accuracy and positive action priority, and Vital Throw is always-hit
at priority -1. No new exclusion is added.

The live source has 126 move definitions and 74 presentations. The 100 species
in National Dex 051–150 reference 403 distinct moves, of which 291 are still
undefined, including the owner-approved Ally Switch exclusion. That leaves
290 undefined and unexcluded in-range IDs. Across all 153 learnsets, 337 IDs
are undefined. Part 2 remains open until every referenced in-range move is
implemented with its required data and presentation or has an explicitly
owner-approved exclusion.

`dex_051_150_part2_batch4_provenance.json` records the pinned PokeAPI USUM
facts and CSV hashes, Project Pokémon USUM description URLs and UTF-8 hashes,
retained Batch 3 source hashes, and current source counts. The current source
SHA-256 pins are `moves.json`
`75FC83B35C0F36DAACC36506F67CF16B6644B5EEDFC7F98536FE763BFA4B3F1B`
and `move_presentations.json`
`D175C76103FD8A3F11A1C367F0F9E9DCAB8D5A542AFE0E7882A0F71D6A2C1B81`.
Select `C10B_IMPORT_PROFILE=dex_part2_always_hit_priority` to write only
`moves` and `move_presentations` in one verified transaction. Learnsets, the
Ally Switch exclusion, BattleEngine, and UI assets remain outside this batch.

### National Dex 051–150 Part 2, Batch 5

Batch 5 adds Meditate, Barrier, Rock Polish, Kinesis, Smokescreen, and Fake Tears
through the existing `ModifyStatStage` descriptor. It adds exactly six move
definitions and six presentations, with no new Single Battle exclusion.
`dex_part2_single_stat_stages` imports only `moves` and `move_presentations` in
one transaction. The pinned PokeAPI and Project Pokémon USUM sources, six exact
facts, retained source hashes, and gap accounting are recorded in
`dex_051_150_part2_batch5_provenance.json`.

The editable source now contains 132 moves and 80 presentations. The 100
in-range species still reference 403 distinct moves; 285 are undefined, including
the one approved Ally Switch exclusion. Thus 284 in-range moves remain undefined
and unexcluded. Across all 153 learnsets, 331 moves remain undefined. Part 2 is
incomplete. Learnsets and the Ally Switch exclusion are unchanged. The current
source SHA-256 pins are `moves.json`
`D5F55FD82C61296C4858B1595CC31314023F43F78871A4BBEB85F96A5902FAEB`
and `move_presentations.json`
`DCEF16CD973A4D66BDA2302C1C5C5A0D89A6A84D936FA2AD74FAC4C3F6B8578F`.

### National Dex 051–150 Part 2, Batch 6

Batch 6 adds Minimize, Body Slam, Discharge, Dragon Breath, Lick, Spark, and
Zap Cannon, their seven pinned USUM move presentations, and the persistent
`Condition.Minimize` volatile marker. Minimize raises evasion by two stages;
Body Slam's authored flag bypasses accuracy and doubles final damage against a
target with that marker. The other five damage moves and Body Slam use the
existing secondary paralysis path. `dex_051_150_part2_batch6_provenance.json`
records the exact source, description, and rule pins.

The source now has 139 move definitions, 87 presentations, and 41 conditions.
The 100 in-range learnsets still reference 403 move IDs. Of those, 278 remain
undefined and 277 remain undefined without an approved exclusion. Across all
learnsets, 324 move IDs remain undefined. Part 2 is incomplete; learnsets and
the existing Ally Switch exclusion are unchanged.

Set `C10B_IMPORT_PROFILE=dex_part2_minimize_paralysis` to import exactly
`moves`, `move_presentations`, and `conditions` with the existing transactional
preflight, binary backup, single-save, equality, and restoration checks. Set a
unique `C10B_EVIDENCE_ROOT` under `Game/Saved/AutomationReports` for each run.
The current source SHA-256 pins are `moves.json`
`7564B6A859B47D8C0E47F0164E0592D22F7FCC807C24BFE84E0400062D3A26FD`,
`move_presentations.json`
`1B8B946D6F7DC11B4F61199A8B7380C0AD68CB80F7B7E1211AFE1B9A44B013F3`,
and `conditions.json`
`F08F27D176E333D5E40A7C81199233647C8213D7AC8921FA27802D3A667A934D`.

### Move flags `Sound` and `Punch`

Soundproof reads `Sound` and Iron Fist reads `Punch` (Ability Batch 8). Set them on every move of
the Gen VII lists in `tests/test_dex_part2_move_flags.py`; `Sound` also needs `BypassesSubstitute`,
and `Punch` needs a damaging move.

### National Dex 051–150 Part 2, Batch 7

Batch 7 adds Double Team, Growl, and Sweet Scent through the existing
`ModifyStatStage` descriptor, with three pinned USUM presentations. The
`dex_part2_evasion_spread_stat_stages` profile imports exactly `moves` and
`move_presentations` in one verified transaction. Source totals are 142 moves,
90 presentations, and 41 conditions. The 100 in-range learnsets still reference
403 distinct move IDs: 275 remain undefined and 274 remain undefined without
the one approved Ally Switch exclusion. Across all learnsets, 321 IDs remain
undefined. Part 2 is incomplete.

`dex_051_150_part2_batch7_provenance.json` records the frozen Batch 6 source
hashes, three exact facts and description pins, the result hashes, and the
remaining coverage. Growl bypasses Substitute; Soundproof immunity came later,
with Ability Batch 8. No new exclusion, ability hook, reflection behavior, or visual asset is
part of this batch.

### National Dex 051–150 Part 2, Batch 8

Batch 8 adds Soft-Boiled and Slack Off as Single Battle self-target moves using
the existing half-maximum-HP `Heal` descriptor, with their exact Project
Pokémon USUM presentations. Both have 10 PP in USUM. The current PokeAPI
`moves.csv` value of 5 PP reflects a later change; the pinned historical
Showdown Gen 8 override confirms 10 PP for these USUM rows. `Move.Recover`
retains its existing data. The current functional feedback formatter reports
one generic “But it failed!” after the move announcement when a public,
matching non-stat effect cap proves the user was already at full HP.

`dex_part2_self_heal` imports exactly `moves` and `move_presentations` in one
verified transaction. The current source has 144 moves, 92 presentations, and
41 conditions. The 100 in-range learnsets still reference 403 distinct move
IDs: 273 remain undefined and 272 remain undefined without the sole approved
Ally Switch exclusion. Across all 153 learnsets, 319 IDs remain undefined.
Part 2 is incomplete. The new audit-only
`dex_051_150_part2_batch8_provenance.json` pins source, text, USUM PP
precedence, retained bytes, import profile, and the remaining gap. Snatch and
out-of-battle field use are outside this battle-use scope.

### National Dex 051–150 Part 2, Batch 9

Batch 9 adds eight direct-damage moves: Sonic Boom, Dragon Rage, Seismic Toss,
Night Shade, Super Fang, Fissure, Guillotine, and Horn Drill. Each is one
`Damage` descriptor with zero move power and exactly one direct-damage effect
flag: `FixedDamageAmount` (magnitude is the HP removed), `UserLevelDamage`,
`TargetCurrentHPFractionDamage` (magnitude is the fraction), or
`OneHitKnockOut`. The runtime rules live in `BattleDirectDamage.h`; they follow
Gen VII and skip the critical roll, damage formula, and effectiveness report.
Type immunity still applies. One-hit knockouts use accuracy 30 plus the level
advantage and have no effect on a higher-level target. Sturdy, Sheer Cold, and
Psywave are outside this batch.

The source now has 152 moves and 150 presentations. The 100 in-range learnsets
reference 403 move IDs: 266 remain undefined and 265 remain undefined without
the Ally Switch exclusion. Across all 153 learnsets, 311 IDs remain undefined.

`dex_part2_direct_damage` imports exactly `moves` and `move_presentations`.
`dex_051_150_part2_batch9_provenance.json` pins the PokeAPI USUM facts and CSV
hashes, the retained and result source hashes, and the description policy:
Project Pokémon refused automated retrieval (HTTP 403) on 2026-11-17, so the
eight descriptions are the PokeAPI `move_flavor_text` rows for USUM, with line
breaks stored as CRLF like earlier rows.

### Ability Batch 9: Transform and Imposter

The move Transform (Normal status, PP 10, always hits, `Unencoreable`) uses the effect kind
`Transform`, which must be the only effect of a status move that selects one other battler and targets
`ResolvedTarget`. It has no `BlockedByProtect`, so Protect does not stop it. `Ability.Imposter` was
added to Ditto, which completes the Gen VII abilities of all 153 species. At the time of this batch
the source had 339 moves, 337 presentations, 46 conditions, and 115 abilities; 125 move IDs remain
undefined across all learnsets. The import reuses `dex_part2_damage` (`moves`, `move_presentations`)
and `dex_part1` (`species_forms`, `abilities`, `display_names`). Text and values come from the PokeAPI
commit named in the Batch 17 provenance file.

### National Dex 051–150 Part 2, Batch 29

Batch 29 adds six sleep- and countdown-related moves with Gen VII values plus five canonical volatile conditions
(`Condition.Curse`, `Condition.Nightmare`, `Condition.Yawn`, `Condition.PerishSong`, `Condition.Uproar`).

| Move | Authored as |
|---|---|
| Curse | effect kind `Curse`, `SelectedOtherBattler` (dynamically resolves to `Self` for non-Ghost users) |
| Nightmare | applies `Condition.Nightmare` (`TargetNotAsleep` check) |
| Uproar | `Damage`, `RandomLegalOpponent`, move trait `UproarLock` (`Condition.Uproar`, 3-turn lock, wakes active sleepers, blocks Sleep) |
| Yawn | applies `Condition.Yawn` (fails on a major status, Electric Terrain, or Safeguard; resolves sleep at EndTurn order 23, where Uproar, Misty Terrain, or a sleep-blocking Ability can still stop it) |
| Perish Song | effect kind `PerishSong`, `Field`, `Sound` + `BypassesSubstitute` (applies `Condition.PerishSong`, Gen VII Soundproof blocks user's own use) |
| Snore | `Damage`, `UseRule` `UserAsleep`, move trait `UsableWhileAsleep`, `Sound` + `BypassesSubstitute` |

The source has 425 moves, 423 presentations, and 76 conditions; 39 IDs remain undefined across all learnsets. The import
profile is `dex_part2_focus_energy` (`moves`, `move_presentations`, `conditions`). Authoring validation lives in
`battle_source_validation.py` and `tests/test_dex_part2_sleep_and_countdowns.py`.

### National Dex 051–150 Part 2, Batch 30

Batch 30 adds nine type- and Ability-changing moves with Gen VII values (no new conditions).

| Move | Authored as |
|---|---|
| Soak | effect kind `ChangeTargetType`, `SelectedOtherBattler`, `BlockedByProtect` (changes target to pure Water) |
| Reflect Type | effect kind `CopyTargetTypes`, `SelectedOtherBattler`, `BlockedByProtect` + `BypassesSubstitute` |
| Synchronoise | `Damage`, `FixedSpreadSet`, `BlockedByProtect`, effect flag `RequiresSharedTypeWithUser` |
| Conversion | effect kind `ChangeUserTypeToFirstMove`, `Self` (takes slot-0 move's type) |
| Conversion 2 | effect kind `ChangeUserTypeToResistLastMove`, `SelectedOtherBattler`, `BypassesProtect` + `BypassesSubstitute` |
| Camouflage | effect kind `ChangeUserTypeByTerrain`, `Self` (Normal without terrain; Electric/Grass/Fairy/Psychic by terrain) |
| Worry Seed | effect kind `SetTargetAbilityToInsomnia`, `SelectedOtherBattler`, `BlockedByProtect` (replaces with Insomnia and wakes sleeper) |
| Gastro Acid | effect kind `SuppressTargetAbility`, `SelectedOtherBattler`, `BlockedByProtect` (sets `bAbilitySuppressed`) |
| Role Play | effect kind `CopyTargetAbility`, `SelectedOtherBattler`, `BypassesProtect` + `BypassesSubstitute` |

The source has 434 moves, 432 presentations, and 76 conditions; 30 IDs remain undefined across all learnsets. The import
profile is `dex_part2_damage` (`moves`, `move_presentations`). Authoring validation mirrors
`BattleTypeAndAbilityRules` in `battle_source_validation.py` and `tests/test_dex_part2_types_and_abilities.py`.

### National Dex 051–150 Part 2, Batch 26

Batch 26 adds ten stat-stage and Stockpile moves with Gen VII values plus `Condition.Stockpile` (`Volatile`).

| Move | Authored as |
|---|---|
| Psych Up | effect kind `CopyStatStages`, `SelectedOtherBattler`, `BypassesProtect`, `BypassesSubstitute` |
| Power Swap, Guard Swap | effect kinds `SwapOffensiveStatStages` / `SwapDefensiveStatStages`, `SelectedOtherBattler`, `BlockedByProtect`, `BypassesSubstitute` |
| Belly Drum | effect kind `SetStatStageWithHPCost`, `Self`, `Attack`, magnitude 1/2 |
| Acupressure | effect kind `ModifyRandomStatStage`, `Self`, magnitude +2 (owner decision: `Self` only until Doubles ally targeting) |
| Rototiller | effect kind `BoostGroundedGrassTypes`, `Field`, magnitude +1 |
| Venom Drench | three `ModifyStatStage` effects (`Attack`, `SpecialAttack`, `Speed`, -1) with `RequiresPoisonedTarget`, `FixedOpponentSpreadSet` |
| Stockpile | effect kind `Stockpile`, `Self`; stores layers and remembered Def/SpD raises in `Condition.Stockpile` |
| Spit Up | `Damage`, `PowerRule` `StockpileLayers`, `UseRule` `HasStockpile`, no power, accuracy 100 |
| Swallow | effect kind `StockpileHeal`, `Self`; fails and still consumes Stockpile at full HP |

The source has 402 moves, 400 presentations, and 56 conditions; 62 IDs remain undefined across all learnsets. The import
profile is `dex_part2_focus_energy` (`moves`, `move_presentations`, `conditions`). Authoring validation mirrors
`BattleStatStageMoveValidation` in `battle_source_validation.py` and `tests/test_dex_part2_stat_stage_moves.py`.

### National Dex 051–150 Part 2, Batch 25

Batch 25 adds ten quick one-turn moves with Gen VII values.

| Move | Authored as |
|---|---|
| Teleport | effect kind `EndWildBattle`; priority 0 (−6 is a later change) |
| Splash | effect kind `NoEffect` |
| Endeavor | `Damage` with `HPDifferenceDamage`, no power |
| Psywave | `Damage` with `RandomUserLevelDamage`, no power |
| Final Gambit | `Damage` with `UserCurrentHPDamage`, no power, and the move flag `UserFaintsOnHit` |
| Memento | two stat drops and the move flag `UserFaintsOnHit` |
| Skull Bash | `Charge`, a Defense raise with `OnChargeTurn`, then `Damage` |
| Pay Day | an ordinary hit; no coins |
| Covet, Switcheroo | the effects of Thief and Trick |

`NoEffect` and `EndWildBattle` must be the only effect of a self status move. `UserFaintsOnHit` needs one selected opponent.
`OnChargeTurn` belongs on a certain stat change of the user between the charge and the damage. The source has 392 moves, 390
presentations, and 55 conditions; 72 IDs remain undefined across all learnsets. The import profile is `dex_part2_damage`.
Values and text come from the PokeAPI commit named in the Batch 17 provenance file.

### National Dex 051–150 Part 2, Batch 24

Batch 24 adds ten damaging moves that depend on turn timing, with Gen VII values.

| Move | Authored as |
|---|---|
| Fake Out | `UseRule` `FirstActionOnField`, and a certain flinch |
| Sucker Punch | `UseRule` `TargetReadyingAttack` |
| Focus Punch | `UseRule` `UserNotHitThisTurn` |
| Fury Cutter | `PowerRule` `ConsecutiveHits` |
| Rollout | `PowerRule` `RolloutHits`; needs `Condition.Rollout` |
| Pursuit | `PowerRule` `DoubleIfTargetSwitchingOut` |
| Jump Kick, High Jump Kick | a second `Recoil` effect of 1/2 with the effect flag `OnMoveFailure` |
| Counter, Mirror Coat | `Damage` of 2/1 with `ReturnsPhysicalDamage` or `ReturnsSpecialDamage`, no power, `RandomLegalOpponent` |

`UseRule` is an optional key like `PowerRule`: a row without it has the rule `None`. It needs a damaging move that
selects one opponent, and so do `RolloutHits` and `DoubleIfTargetSwitchingOut`. Defense Curl now also applies
`Condition.DefenseCurl`, the way Minimize applies its condition; Rollout's power doubles while the user has it. The source
has 382 moves, 380 presentations, and 55 conditions; 82 IDs remain undefined across all learnsets. The import profiles are
`dex_part2_damage` (24a) and `dex_part2_focus_energy` (24b, with `conditions`). Values and text come from the PokeAPI
commit named in the Batch 17 provenance file.

### National Dex 051–150 Part 2, Batch 23

Batch 23 adds 15 damaging moves with Gen VII values and small special rules.

- 23a, rules that end with the move. Flags on `Damage`: Chip Away (`IgnoresTargetStages`), Psyshock and Psystrike
  (`UsesTargetDefense`), False Swipe (`LeavesTargetAtOneHP`), Dream Eater (`RequiresSleepingTarget`), Freeze-Dry
  (`SuperEffectiveAgainstWater`), and Sheer Cold (`OneHitKnockOutFavorsOwnType` beside `OneHitKnockOut`). Fell Stinger's
  boost has `OnlyIfTargetFainted`. Magnitude uses the `PowerRule` `RandomMagnitude`; Tri Attack the kind
  `RandomMajorStatus` (chance out of 100); Flame Burst the kind `SplashTargetAllies` (a fraction of maximum HP). Twineedle
  is data only and the first row with `PerHit`.
- 23b, changes that last. Clear Smog has `ResetStatStages` on `ResolvedTarget`, the only shape of that kind on a damaging
  move. Smack Down has `GroundTarget`. Burn Up has `UserLosesMoveType`, which only a Fire move may use. The last two add
  the volatile markers `Condition.SmackDown` and `Condition.BurnedUp` from C++, so their rows name no condition.

`_damage_rule_shape_is_valid`, `_added_effect_shape_is_valid`, and `_restoring_shape_is_valid` in the validator hold the
allowed shapes. At the time of this batch the source had 372 moves, 370 presentations, and 53 conditions; 92 IDs remain
undefined across all learnsets. The import profiles are `dex_part2_damage` for 23a (`moves`, `move_presentations`) and
`dex_part2_focus_energy` for 23b (also `conditions`). Text comes from the PokeAPI commit named in the Batch 17 provenance file.

### National Dex 051–150 Part 2, Batch 22

Batch 22 adds 12 status moves with Gen VII values.

- 22a: Moonlight, Synthesis (`Heal` 1/2 with `ScalesWithWeather`), Growth (`DoubledInSun`), Haze (`ResetStatStages` on the
  field), Refresh and Aromatherapy (`CureMajorStatus` on the user, or on the user's side with its whole party), Rest
  (`RestSleep`, then a full heal), and Roost (a heal, then `Condition.Roost`). `RequiresPreviousEffect` skips an effect
  when the one before it failed.
- 22b: Aqua Ring and Ingrain (volatile conditions), and Water Sport and Mud Sport, whose conditions have the new kind
  `FieldEffect`. A repeated `FieldEffect` fails, while a repeated `Room` ends itself.

`_restoring_shape_is_valid` in the validator holds the allowed shapes. At the time of this batch the source had 357 moves,
355 presentations, and 51 conditions; 107 IDs remain undefined across all learnsets. The import profile is
`dex_part2_focus_energy` (`moves`, `move_presentations`, `conditions`). Text comes from the PokeAPI commit named in the Batch 17
provenance file; Rest and Roost have PP 10 (Gen VII), not PokeAPI's current 5.

### National Dex 051–150 Part 2, Batch 21

Batch 21 adds six contact moves whose power doubles on something that already happened. Each is one
`Damage` effect with an authored base power and one of five new `PowerRule` names:

| Move | Rule |
|---|---|
| Payback (Dark, 50) | `DoubleIfTargetAlreadyActed` |
| Assurance (Dark, 60) | `DoubleIfTargetDamagedThisTurn` |
| Revenge (Fighting, 60) and Avalanche (Ice, 60), priority -4 | `DoubleIfDamagedByTargetThisTurn` |
| Stomping Tantrum (Ground, 75) | `DoubleIfLastMoveFailed` |
| Retaliate (Normal, 70, PP 5) | `DoubleIfPartyMemberFaintedLastTurn` |

`BattleTurnHistory` answers the questions from the battle's event log. At the time of this batch the source had
345 moves, 343 presentations, and 46 conditions; 119 IDs remain undefined across all learnsets. The import
reuses the profile `dex_part2_damage`. Values and text come from the PokeAPI commit named in the Batch 17
provenance file; `generate_pokeapi_move_batch.py` maps its effect ids 186, 231, 232, 320, and 409 to the rules.

### National Dex 051–150 Part 2, Batch 20

Batch 20 adds 15 moves in two shapes, with Gen VII values.

- 20a: Ancient Power, Silver Wind, and Ominous Wind (power 60, PP 5) raise all five of the user's
  stats on one 10% roll. The first boost rolls; the other four carry the new effect flag
  `SharesPreviousChance`, which must directly follow a self stat change with the same chance.
- 20b: Brine, Gyro Ball, Wake-Up Slap, Wring Out, Electro Ball, Hex, Flail, Reversal, Venoshock,
  Punishment, Acrobatics, and Stored Power name a `PowerRule`. The key is optional: a row without it
  has the rule `None`, so older rows are unchanged. Rules that compute the whole power (Gyro Ball,
  Electro Ball, Wring Out, Flail, Reversal, Punishment) author power 0; the others author their base
  power. The rules live in `BattleMovePower.h`. Wake-Up Slap also removes the target's sleep.

At the time of this batch the source had 338 moves, 336 presentations, and 46 conditions; 126 IDs
remain undefined across all learnsets. The import reuses the profile `dex_part2_damage` (`moves`,
`move_presentations`). Facts and text come from the PokeAPI commit named in the Batch 17 provenance
file; where its effect prose describes an older formula, the rule follows Pokemon Showdown's Gen VII
data (Flail, Reversal, Wring Out, and the stats Stored Power and Punishment count).

### National Dex 051–150 Part 2, Batch 19b

Batch 19b adds Dig (Ground) and Dive (Water): physical, power 80, accuracy 100, PP 10, contact,
Bounce's charge, semi-invulnerable, and damage descriptors with the new conditions
`Condition.DigSemiInvulnerable` and `Condition.DiveSemiInvulnerable`. It also adds Surf (Water
special, power 90, PP 15, Earthquake's all-adjacent shape). The new move flags
`HitsUndergroundTargetForDoublePower` (Earthquake) and `HitsUnderwaterTargetForDoublePower`
(Surf, Whirlpool) need a battler-targeting damaging move. At the time of this batch the source
had 323 moves, 321 presentations, and 46 conditions; 141 IDs remain undefined across all
learnsets. Import profile, facts, and text source are the same as Batch 19a.

### National Dex 051–150 Part 2, Batch 19a

Batch 19a adds Hail (Ice status, PP 10, the whole field; Sandstorm's shape) and its weather
`Condition.Hail`: Gen VII chip damage of 1/16 max HP at the end of each of five turns, Ice types
immune. It is separate from the Gen IX `Condition.Snow`, which is unchanged. Blizzard gains
the new move flag `AlwaysHitsInHail`, which needs an accuracy-checked, battler-targeting
damaging move. At the time of this batch the source had 320 moves, 318 presentations, and 44
conditions; 143 IDs remain undefined across all learnsets. The import reuses the profile
`dex_part2_focus_energy` (`moves`, `move_presentations`, `conditions`). Facts and text come from
the PokeAPI commit named in the Batch 17 provenance file.

### National Dex 051–150 Part 2, Batch 18b

Batch 18b adds Thrash, Petal Dance, and Outrage: power 120, accuracy 100, PP 10, contact,
a random opposing target (`RandomLegalOpponent`), one `Damage` descriptor, and the new
`RampageLock` move flag, plus the plain volatile `Condition.Rampage` (the condition table
grows to 43 rows). A first use that connects rolls a 2- or 3-turn rampage. While locked,
the decision request offers only that move (no PP spent, no PP check) and marks every
other move, Switch, Bag, and Run `RampageLocked` (owner choice: lock the menu). The final
locked turn always ends the lock and confuses the user; an earlier locked turn that does
not connect ends it without confusion, and so does a locked turn the user never acts on
(cleared at the end of turn). Gen VII would still confuse a user that cannot act on its
final turn; that case is deferred. The generator maps PokeAPI target 8 and effect 28.

At the time of this batch the source had 319 moves, 317 presentations, and 43 conditions. The 100
in-range learnsets reference 403 move IDs: 124 remain undefined (123 without Ally
Switch); 144 IDs remain undefined across all learnsets. `dex_part2_rampage` imports
exactly `moves`, `move_presentations`, and `conditions`;
`dex_051_150_part2_batch18b_provenance.json` records the Showdown rule reference, mapping rules, and deferrals.

### National Dex 051–150 Part 2, Batch 18a

Batch 18a adds Self-Destruct (power 200) and Explosion (250): Normal physical, accuracy
100, PP 5, all adjacent (`FixedSpreadSet`, Discharge's shape), and the new
`UserFaintsOnUse` move flag. The engine faints the user right after the move's effect
list (`BattleEffectExecutorUserFaint.cpp`), so the user faints even when the move
misses or every target is protected or immune, but not when it never acts (sleep,
paralysis, flinch, confusion) or has no target (Gen VII). HP is set to zero, so
Substitute, Sturdy, Focus Sash, and Magic Guard do not stop it. A self-KO that also
takes the opponent's last Pokémon is the existing simultaneous faint, which the player
loses. The flag needs a damaging move. `generate_pokeapi_move_batch.py` maps PokeAPI
effect 8 to it. Damp (in the data, no rule yet) does not block the moves yet.

At the time of this batch the source had 316
moves and 314 presentations. The 100 in-range learnsets reference 403 move IDs: 126
remain undefined (125 without Ally Switch); 147 IDs remain undefined across all
learnsets. `dex_part2_self_ko` imports exactly `moves` and `move_presentations`;
`dex_051_150_part2_batch18a_provenance.json` records the PokeAPI pins, mapping rules, and
deferrals.

### National Dex 051–150 Part 2, Batch 17

Batch 17 adds Focus Energy and its volatile `Condition.FocusEnergy` (the condition table
grows to 42 rows). The move reuses Substitute's shape: one certain `ApplyCondition` on the
user. The volatile is plain: it stays until the holder leaves the field, and a second use
fails because it is already present. The engine change is one line of the critical
check: while the user holds the volatile its critical stage is two higher (Gen VII), so
an ordinary move rolls 1/2 and a `HighCriticalRatio` move always lands a critical hit.
Laser Focus is deferred: it needs a timed volatile that ends after the next turn. Battle
text shows only the move announcement for Focus Energy.

At the time of this batch the source had 314 moves, 312 presentations, and 42 conditions. The 100
in-range learnsets reference 403 move IDs: 128 remain undefined (127 without Ally
Switch); 149 IDs remain undefined across all learnsets. `dex_part2_focus_energy` imports
exactly `moves`, `move_presentations`, and `conditions`;
`dex_051_150_part2_batch17_provenance.json` records the PokeAPI pins, mapping rules, and
deferrals. Older batch tests read historical bytes with `tests/source_history.py`
(`before_row` drops rows appended later).

### National Dex 051–150 Part 2, Batch 16

Batch 16 adds 8 moves whose effects land on the target through descriptors the runtime
already executes; no engine change was needed. Three of those paths were used by no
earlier move. Block copies Mean Look's `Condition.Trap` (always hits, ignores Protect).
Feint carries only `BreaksProtection` (priority +2): it hits through Protect and lifts
it. Heal Pulse heals the selected other battler by half its maximum HP, rounded half up
(Recover's `Heal` descriptor on `ResolvedTarget`). Swagger (Attack +2) and Flatter (Sp.
Atk +1) raise the target's stat certainly, then confuse it as a separate descriptor, so
confusion still lands at +6 (Gen VII). Dragon Tail and Circle Throw (priority -6)
append Roar's `Switch` on the target after the hit; without a reserve the hit still
lands. Petal Blizzard is all-adjacent spread damage like Bulldoze, ally included.

At the time of this batch the source had 313 moves and 311 presentations. The 100 in-range learnsets reference 403 move IDs:
129 remain undefined (128 without Ally Switch); 150 IDs remain undefined across all
learnsets. `dex_part2_target_effects` imports exactly `moves` and `move_presentations`;
`dex_051_150_part2_batch16_provenance.json` records the PokeAPI pins, mapping rules, and
every row.

### National Dex 051–150 Part 2, Batch 15

Batch 15 adds 26 moves built only from shapes the runtime already executes; no engine
change was needed. Two independent secondaries: Fire Fang, Ice Fang, Thunder Fang (10%
status, then a separate 10% flinch). Secondaries: Flame Wheel (10% burn, `ThawsUser`),
Nuzzle (100% paralysis), Low Sweep (100% Speed -1), Moonblast (30% Sp. Atk -1), and
Hurricane (30% confusion). Certain self drops after the hit, like Close Combat:
Superpower, Hammer Arm, Leaf Storm. All-opponent spread: Hyper Voice (sound), Powder
Snow (10% freeze per target), String Shot (Speed -2). Airborne reach: Gust (Twister's
reach and double-power pair), Sky Uppercut (reach only), Hurricane (Thunder's reach and
rain/sun accuracy flags). Giga Impact appends Hyper Beam's `Recharge`; Whirlpool traps
like Wrap (its Dive doubling waits for Dive). Status stat moves: Eerie Impulse, Play
Nice (always hits, ignores Protect), Tickle, Hone Claws, Quiver Dance, Work Up, Shell
Smash. Whirlwind copies Roar's `Switch` descriptor.

At the time of this batch the source
had 305 moves and 303 presentations. The 100 in-range learnsets reference 403 move
IDs: 135 remain undefined (134 without Ally Switch); 158 IDs remain undefined across all
learnsets. `dex_part2_existing_shapes` imports exactly `moves` and
`move_presentations`; `dex_051_150_part2_batch15_provenance.json` records the PokeAPI
pins, mapping rules, and every row.

### National Dex 051–150 Part 2, Batch 14

Batch 14 adds 20 moves built only from descriptors the runtime already executes; no
engine change was needed. 1/3 recoil: Brave Bird, Wood Hammer, and Flare Blitz (10%
burn, `ThawsUser`). 3/4 drain: Draining Kiss. Partial trapping (the Wrap shape): Bind,
Clamp, Fire Spin, Sand Tomb. Detect copies Protect's descriptor at priority +4. Certain
self boosts: Bulk Up, Calm Mind, Coil, Cosmic Power; self-boost secondaries: Flame
Charge (100% Speed +1) and Charge Beam (70% Sp. Atk +1). Two-turn moves reuse Fly's
`Charge` descriptor: Razor Wind (all opponents, high critical), Sky Attack (high
critical, 30% flinch), and Bounce (also Fly's `SemiInvulnerability` and target class,
30% paralysis). All-opponent spread: Disarming Voice (always hits, sound) and Blizzard
(10% freeze per target; its Hail accuracy waits for Hail).

At the time of this batch the source
had 279 moves and 277 presentations. The 100 in-range learnsets reference 403 move
IDs: 153 remain undefined (152 without Ally Switch); 184 IDs remain undefined across all
learnsets. `dex_part2_descriptor_reuse` imports exactly `moves` and
`move_presentations`; `dex_051_150_part2_batch14_provenance.json` records the PokeAPI
pins, mapping rules, and every row.

### National Dex 051–150 Part 2, Batch 13

Batch 13 adds 11 spread moves whose secondaries roll separately for each target.
All-opponent (`FixedOpponentSpreadSet`): Rock Slide and Twister (30%/20% flinch), Icy
Wind (100% Speed -1), Heat Wave (10% burn), Muddy Water (30% accuracy -1), Acid (10%
Sp. Def -1), Bubble (10% Speed -1), and the status move Poison Gas (poisons both foes).
All adjacent, ally included (`FixedSpreadSet`): Bulldoze (100% Speed -1,
`ReducedByGrassyTerrain`), Lava Plume (30% burn), and Sludge Wave (10% poison). Twister
carries the Gust flag pair (`ReachesAirborneSemiInvulnerableTarget` +
`DoublesPowerAgainstAirborneSemiInvulnerableTarget`); the validator now rejects the
doubling flag without the reach flag. Every effect targets `AllResolvedTargets`; no
engine change was needed.

Batch 13 also corrects Discharge in place: Batch 6 authored it single-target, and Gen
VII hits all adjacent battlers, so it is now `FixedSpreadSet` with both effects on
`AllResolvedTargets` (facts and text unchanged). Earlier batch tests undo that one
correction with `tests/source_history.py` before checking their historical bytes.

At the time of this batch the source had 259 moves and 257 presentations. The 100 in-range
learnsets reference 403 move IDs: 171 remain undefined (170 without Ally Switch); 204
IDs remain undefined across all learnsets. `dex_part2_spread_secondary` imports exactly
`moves` and `move_presentations`; `dex_051_150_part2_batch13_provenance.json` records
the PokeAPI pins, mapping rules, and every row.

### National Dex 051–150 Part 2, Batch 12

Batch 12 adds 15 high-critical-hit moves. Twelve carry only the new
`HighCriticalRatio` move flag, which raises the standard critical stage by one
(1/24 becomes 1/8, the same in Gen VII and Gen IX): Slash, Night Slash, Stone Edge,
Cross Chop, Karate Chop, Drill Run, Psycho Cut, Crabhammer, Shadow Claw, Leaf Blade,
and the all-opponent spread moves Razor Leaf and Air Cutter (Swift shape). Cross Poison
and Blaze Kick add a 10% poison or burn secondary. Storm Throw uses the existing
`AlwaysCritical` flag. `HighCriticalRatio` requires a damaging move and conflicts with
`AlwaysCritical`, `NeverCritical`, and direct damage. Razor Wind and Sky Attack are
deferred as two-turn moves.

At the time of this batch the source had 248 moves and 246 presentations. The 100 in-range learnsets reference 403 move IDs:
182 remain undefined (181 without Ally Switch); 215 IDs remain undefined across all
learnsets. `dex_part2_high_critical` imports exactly `moves` and `move_presentations`;
`dex_051_150_part2_batch12_provenance.json` records the PokeAPI pins, mapping rules,
and every row.

### National Dex 051–150 Part 2, Batch 11

Batch 11 adds 51 data-only moves on existing descriptors: damaging moves with a
secondary stat drop, ailment, Toxic (Poison Fang), or confusion; single-target
sleep, paralysis, confusion, and stat-lowering status moves; Dragon Dance and
Defense Curl; Absorb, Mega Drain, and Leech Life (Drain 1/2); Take Down,
Submission, and Wild Charge (Recoil 1/4); Metal Claw and Meteor Mash (user
Attack secondary); and Close Combat (certain user Defense and Sp. Def drop).
Spread moves with secondaries and multi-stat secondaries are deferred; the
provenance lists each skipped move and why.

At the time of Batch 11 the source had 233 moves and 231 presentations. The 100 in-range learnsets
reference 403 move IDs: 195 remain undefined (194 without Ally Switch); 230 IDs
remain undefined across all learnsets. `dex_part2_secondary_status` imports
exactly `moves` and `move_presentations`; `dex_051_150_part2_batch11_provenance.json`
records the PokeAPI pins, mapping rules, and every row.

### National Dex 051–150 Part 2, Batch 10

Batch 10 adds 30 data-only damaging moves that reuse existing descriptors. Sixteen
add a secondary `Condition.Flinch` chance (Air Slash, Zen Headbutt, Headbutt,
Astonish, Dark Pulse, Dragon Rush, Hyper Fang, Extrasensory, Bone Club, Waterfall,
Icicle Crash, Rolling Kick, Heart Stamp, Iron Head, Stomp, Steamroller); Stomp,
Steamroller, and Dragon Rush also carry `MinimizedTargetHitAndDamage`. Fourteen use
`MultiHit`: ten hit two to five times and Double Kick, Double Hit, Dual Chop, and
Bonemerang hit exactly twice. Rock Slide and Twister are deferred because they are
spread moves with a secondary effect.

The source now has 182 moves and 180 presentations. The 100 in-range learnsets
reference 403 move IDs: 237 remain undefined and 236 remain undefined without the
Ally Switch exclusion. Across all 153 learnsets, 281 IDs remain undefined.

`dex_part2_flinch_multi_hit` imports exactly `moves` and `move_presentations`.
`dex_051_150_part2_batch10_provenance.json` pins the PokeAPI Gen VII facts (with
the changelog rule for later changes), CSV hashes, retained and result source
hashes, and the same USUM flavor-text description policy as Batch 9.

### Defined move presentation gap

Before Batch 9, the source contained 144 move definitions and 142 presentation rows. This
bounded batch added text for 50 previously defined moves and retained all 92
earlier presentation rows. Follow Me and Helping Hand remain defined but
unpresented and unavailable in the current Single Battle debug chooser. Their
Double Battle tests and owner acceptance are future work.

`defined_move_presentation_provenance.json` records the 47 Project Pokémon
USUM Name/Description sources, retrieval date, and UTF-8 text hashes. The
owner-approved Snowscape, Rapid Spin, and Roar descriptions are pinned there
as source exceptions, with exact text and live behavior evidence paths.
Presentation coverage does not close Part 2 situational feedback or prove
full battle-use acceptance.

`C10B_IMPORT_PROFILE=defined_move_presentations` imports only
`move_presentations` through the existing transactional importer. Set a unique
`C10B_EVIDENCE_ROOT` under `Game/Saved/AutomationReports` for each run.

For a Battle content change, begin with the relevant JSON family.

Do not manually edit the corresponding production DataTable to bypass this source pipeline.

## Validation and import tooling

### `Battle/battle_source_validation.py`

Pure deterministic validation of the source bundle.

Start here for:

* invalid or missing fields;
* bad IDs or references;
* enum/flag errors;
* range or compatibility failures;
* the few row counts fixed by game rules (25 natures, 18 types, one runtime scenario);
* failures that occur before Unreal asset work begins.

It has no Unreal dependency and is also exercised by host-side Python tests.

The validator checks rules, not a frozen snapshot. It does not pin file hashes,
row counts, per-batch move facts, or description hashes, so adding a species,
move, Ability, item, or presentation that follows the rules needs no edits here
or in the Automation tests. Review new content with `git diff`; the batch
provenance files are historical records and need no upkeep. Source hashes are
still recorded so the importer can detect files changing mid-import.

### `Battle/generate_pokeapi_move_batch.py`

Generates candidate move rows, presentations, and provenance hashes from the pinned
PokeAPI Gen VII CSVs for the descriptor families the runtime already supports.
It maps `crit_rate` 1 to `HighCriticalRatio` and 6 to `AlwaysCritical`, flinch
chances to `Condition.Flinch`, drain 50/75 to Drain 1/2 and 3/4, recoil 25/33 to
Recoil 1/4 and 1/3, the trap ailment to a certain `Condition.PartialTrap`, freeze to
`Condition.Freeze`, the `defrost` flag to `ThawsUser`, and all-opponent (target 11) and
all-adjacent (target 9) spread moves with per-target secondaries, and skips field,
multi-stat, spread drain, and unsupported moves with the reason. Protect clones and
two-turn moves still need hand mapping, as do certain self drops (PokeAPI stores them
as 100% stat chances), airborne-reach flags, Recharge, force-switch moves, trapping,
protection breaking, target heals, and stat raises paired with confusion. It writes
nothing under `Initial/`; review the rows before appending them. Batches 11 to 16 were
produced with it.

### `Battle/import_initial_battle_data.py`

Coordinates validated source data with Unreal DataTables.

Start here for:

* transient DataTable conversion failures;
* reflected row-struct problems;
* production-table loading;
* import-setting problems;
* save/rollback behavior;
* source-to-DataTable discrepancies.

The current importer has these important groups:

```text
Imported/mutable:
species_forms
natures
moves
abilities
items
conditions
display_names

Step 1 import profile:
move_presentations
runtime_scenario

Step 4 import profile:
species_forms
abilities
display_names
runtime_scenario

Step 5 import profile:
species_forms
moves
display_names
move_presentations
runtime_scenario

National Dex 51-150 Part 1 import profile (`dex_part1`):
species_forms
abilities
display_names

National Dex 51-150 Part 2 ordinary-damage import profile (`dex_part2_damage`):
moves
move_presentations

National Dex 51-150 Part 2 stat-stage import profile (`dex_part2_stat_stages`):
moves
move_presentations
single_battle_move_exclusions

National Dex 51-150 Part 2 major-status secondary import profile (`dex_part2_major_status_secondary`):
moves
move_presentations

National Dex 51-150 Part 2 always-hit and priority import profile (`dex_part2_always_hit_priority`):
moves
move_presentations

National Dex 51-150 Part 2 single stat-stage import profile (`dex_part2_single_stat_stages`):
moves
move_presentations

National Dex 51-150 Part 2 high-critical-hit import profile (`dex_part2_high_critical`):
moves
move_presentations

National Dex 51-150 Part 2 spread-secondary import profile (`dex_part2_spread_secondary`):
moves
move_presentations

National Dex 51-150 Part 2 descriptor-reuse import profile (`dex_part2_descriptor_reuse`):
moves
move_presentations

National Dex 51-150 Part 2 existing-shapes import profile (`dex_part2_existing_shapes`):
moves
move_presentations

National Dex 51-150 Part 2 target-effects import profile (`dex_part2_target_effects`):
moves
move_presentations

National Dex 51-150 Part 2 secondary, status, drain, and recoil import profile (`dex_part2_secondary_status`):
moves
move_presentations

National Dex 51-150 Part 2 flinch and multi-hit import profile (`dex_part2_flinch_multi_hit`):
moves
move_presentations

National Dex 51-150 Part 2 direct-damage import profile (`dex_part2_direct_damage`):
moves
move_presentations

National Dex 51-150 Part 2 Minimize and paralysis import profile (`dex_part2_minimize_paralysis`):
moves
move_presentations
conditions

Next-Battle debug foundation import profile (`debug_learnsets`):
move_learnsets

Held-item import profile (`held_items`):
items

Defined move presentation gap import profile (`defined_move_presentations`):
move_presentations

Validate-only in this importer:
type_chart
```

Select the Step 1 profile with `C10B_IMPORT_PROFILE=step1`. The default
`canonical` profile retains the established seven-table import. Do not assume
all source families are written by the same import operation.

Select the bounded Step 4 profile with `C10B_IMPORT_PROFILE=step4`. It imports
only the three expanded catalog/display families and the approved six-entry
Trainer runtime scenario. It does not write presentation or visual assets.

Select `C10B_IMPORT_PROFILE=step5` for the five-table move-pool import. It
refreshes the 54 retained Gen 1–7 species and display names (excluding
Espathra), the current executable moves and move presentations, and six exact four-move
loadouts. All five tables use the existing transient preparation, verified
backups, single save, post-save equality, and rollback boundary.

The first approved Part 2 batch added 20 ordinary single-target damage moves
from the #51–150 USUM level-up/evolution learnsets. At Batch 1, the source
catalogs contained 92 executable moves and 40 move presentations; 325 distinct
referenced moves were undefined for that Dex range (371 across all 153 learnsets).
`dex_051_150_part2_damage_provenance.json` pins the PokeAPI source CSVs,
USUM presentation pages, and exact Batch 1 facts. Select
`C10B_IMPORT_PROFILE=dex_part2_damage` to refresh only
`DT_InitialBattleMoves` and `DT_InitialBattleMovePresentations` through the
existing transactional importer. Later Part 2 mechanics require separate
approved batches. Learnsets, roster, ability effects, and authored visuals are
unchanged.

`move_learnsets.json` is validated by every profile but imported only by
`C10B_IMPORT_PROFILE=debug_learnsets` into `DT_BattleMoveLearnsets`. Its
first import creates the table; a failed run removes that newly created asset,
and explicit binary restore removes it when the recorded baseline had none.
Existing tables restore from their verified backups. Its
153 USUM rows contain 2,380 level-up and 40 evolution acquisition facts. The
National Dex 51-150 expansion adds 99 rows and retains the existing Gyarados
row, giving exactly 100 species in that range. The same expansion brings the
species and display-name catalogs to 153 rows and ability identities to 79.
The Gen VII ability expansion (2026-12) appends new ability rows and each species'
missing regular or hidden abilities to `AbilityIds` per implemented ability batch
(Batch 1: 81 ability rows; Batch 2: 83; Batch 3: 91; Batch 4: 93; Batch 5: 101; Batch 6: 104; Batch 7: 112); refresh them with `C10B_IMPORT_PROFILE=dex_part1`.
The pinned extraction commit and CSV/source hashes are recorded in
`dex_051_150_provenance.json`; rerun `generate_dex_051_150.py` to verify or
regenerate the range. `C10B_IMPORT_PROFILE=dex_part1` refreshes only the three
named catalog DataTables. Move IDs
need not be executable yet; assigned scenario moves must be both executable
and present in that species' acquisition facts. Level-up entries keep their
nondecreasing level and contiguous authored order; evolution entries have a
separate contiguous order. Repeated moves at different levels remain valid.
This prototype adds no leveling, evolution, reminder, TM/HM, or learnset runtime
service. A later level-gain consumer uses `oldLevel < Level <= newLevel`, while
a successful evolution uses the new species' evolution entries in order.
The separate next-Battle debug menu reads the cooked learnset table to filter
four editable move slots. It offers any USUM level-up/evolution acquisition
with a current executable definition and authored move presentation, regardless
of the selected debug level. It does not grant or execute new move effects.

Select `C10B_IMPORT_PROFILE=step3` for the item-presentation and runtime-scenario
tables. The current Step 8 playable inventory uses this profile for Hyper
Potion, Full Heal, and Revive.

## Move presentation text authority

For Step 1 move presentation rows, use the move descriptions from the
[Project Pokémon Ultra Sun and Ultra Moon move Pokédex](https://projectpokemon.org/home/pokedex/moves/usum/).
The player-facing display name is always the move's name. Owner approval is
still required before new text is added to the source file.

Step 5 adds the seventeen descriptions pinned in approved draft
`STEP5-R3-4138159C-D46D9414`. Each pin hashes the page's `Description` value
after trimming only leading/trailing Unicode whitespace, encoded as UTF-8
without BOM; punctuation, apostrophes, accents, and Unicode normalization must
not change. The owner authorized using the archived exact description bytes
after the source URL repeatedly returned HTTP 502; all seventeen hashes were
verified before authoring. (The validator no longer pins the resulting source
bytes; git history is the record.) The historical C10A extraction-manifest hash
remains unchanged and does not attest to the ten Step 5 move additions.

### Tooling tests

* `Battle/tests/test_battle_source_validation.py`
* `Battle/tests/test_import_initial_battle_data.py`
* `Battle/tests/test_dex_part2_state_power.py` (`PowerRule` and `SharesPreviousChance` rows)
* `Battle/tests/test_dex_part2_hit_control.py` (Batch 27 moves, conditions, optional `Traits`, and `LockOnTarget` validation)
* `Battle/tests/test_dex_part2_guards_and_states.py` (Batch 28 moves, presentations, and conditions: 419 moves, 417 presentations, 71 conditions, 45 undefined learnset moves)
* `Battle/tests/test_dex_part2_sleep_and_countdowns.py` (Batch 29 moves, presentations, and conditions: 425 moves, 423 presentations, 76 conditions, 39 undefined learnset moves; `Curse`, `PerishSong`, `UserAsleep`, `UsableWhileAsleep`, and `UproarLock` shape validation)

Use these when changing validation or import behavior. They are separate from Unreal Battle Automation tests under `Private/Tests/`.

## Routing by problem

### Changing Battle content

Start with:

```text
Battle/Initial/<relevant-family>.json
```

Then run or inspect the validation/import path required by the current accepted authority and affected data family.

### Validation failure

Start with:

```text
Battle/battle_source_validation.py
```

and the reported source family.

Do not inspect runtime Battle code unless the source bundle validates successfully and the problem remains.

### Importer failure

Start with:

```text
Battle/import_initial_battle_data.py
Battle/tests/test_import_initial_battle_data.py
```

Then inspect only the DataTable family involved.

### Schema or data-shape problem

Inspect:

```text
source JSON
        ↓
battle_source_validation.py
        ↓
Public/Battle/BattleDataTableRows.h
or BattleRuntimeDataTableRows.h
```

depending on which family crosses into Unreal.

Do not turn this README into the schema specification; the validator and reflected row contracts are the authority.

### Runtime data discrepancy

Trace the pipeline in order:

```text
source JSON
→ validation
→ imported DataTable
→ BattleDataTableAdapter / runtime source
→ BattleDefinitionCatalog
→ BattleEngine
```

Do not jump directly to changing Battle mechanics until the data pipeline is known to be correct.

## Related directories

* `Game/Content/Data/Battle/Initial/` — imported production Battle DataTables.
* `Game/Source/PokemonSolarus/Public/Battle/` — reflected/public data and runtime contracts.
* `Game/Source/PokemonSolarus/Private/Battle/` — DataTable/runtime-source implementations.
* `Game/Source/PokemonSolarus/Private/Tests/` — runtime/catalog Battle tests.

## Do not read by default

Do not automatically:

* open every JSON source file;
* inspect binary `.uasset` DataTables;
* manually change generated/imported DataTables instead of source JSON;
* read BattleEngine implementation for a source-validation failure;
* read unrelated SourceData families.

Follow the affected data family through the pipeline only as far as necessary.
