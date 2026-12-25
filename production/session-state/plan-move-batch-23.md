# Move Batch 23 plan: small damage rules

**Written:** 2026-12-25. **Status:** plan only; not built. Scope and defaults accepted by the owner 2026-12-25. Checked against HEAD `1fff44d5` plus the uncommitted
damage-boost item changes. Batch 22 was also only a plan then. Function names are the reference; line numbers will move.

## Recommendation

Fifteen moves is too much for one batch. Build two, each finished and validated before the next:

- **23a, damage rules (12 moves, 38 species):** Chip Away, Magnitude, Flame Burst, False Swipe, Tri Attack, Psyshock, Psystrike, Dream Eater,
  Sheer Cold, Freeze-Dry, Twineedle, Fell Stinger. Nothing lasts past the move, and no Batch 22 code is needed.
- **23b, moves that change the battler (3 moves, 10 species):** Clear Smog, Smack Down, Burn Up. All three build on Batch 22.

Together they reach 42 species. 23b is small in moves but touches more code than 23a: Burn Up is the first type change that lasts across turns.

## Moves

Counted by script: all fifteen are undefined today, have no presentation row, and are in the level-up learnsets. All have priority 0, are blocked
by Protect, and target one opponent, except Magnitude (every adjacent battler, the ally included).

| Move | No. | Type, category | Power | PP | Acc. | Batch | Species | Learners |
|---|---|---|---|---|---|---|---|---|
| Chip Away | 498 | Normal physical, contact | 70 | 20 | 100 | a | 7 | Nidoqueen, Nidoking, Lickitung, Rhyhorn, Rhydon, Kangaskhan, Snorlax |
| Magnitude | 222 | Ground physical | 10-150 | 30 | 100 | a | 7 | Sandshrew, Sandslash, Diglett, Dugtrio, Geodude, Graveler, Golem |
| Flame Burst | 481 | Fire special | 70 | 15 | 100 | a | 6 | Charmander, Charmeleon, Charizard, Vulpix, Growlithe, Magmar |
| False Swipe | 206 | Normal physical, contact | 40 | 40 | 100 | a | 4 | Farfetchd, Cubone, Marowak, Scyther |
| Tri Attack | 161 | Normal special | 80 | 10 | 100 | a | 4 | Dugtrio, Magneton, Dodrio, Porygon |
| Psyshock | 473 | Psychic special | 80 | 10 | 100 | a | 3 | Drowzee, Hypno, Exeggutor |
| Dream Eater | 138 | Psychic special | 100 | 15 | 100 | a | 3 | Gastly, Haunter, Gengar |
| Sheer Cold | 329 | Ice special | OHKO | 5 | 30 | a | 3 | Dewgong, Lapras, Articuno |
| Psystrike | 540 | Psychic special | 100 | 10 | 100 | a | 1 | Mewtwo |
| Freeze-Dry | 573 | Ice special | 70 | 20 | 100 | a | 1 | Articuno |
| Twineedle | 41 | Bug physical | 25 x 2 | 20 | 100 | a | 1 | Beedrill |
| Fell Stinger | 565 | Bug physical, contact | 50 | 25 | 100 | a | 1 | Beedrill |
| Smack Down | 479 | Rock physical | 50 | 15 | 100 | b | 6 | Geodude, Graveler, Golem, Onix, Rhyhorn, Rhydon |
| Clear Smog | 499 | Poison special | 50 | 15 | never misses | b | 3 | Koffing, Weezing, Magmar |
| Burn Up | 682 | Fire special, thaws user | 130 | 5 | 100 | b | 1 | Moltres |

**No PP trap this time:** PokeAPI, Showdown with its gen8 and gen7 overrides, and Serebii's Gen VII pages agree on every value above.

## Sources

- **Values:** PokeAPI at the pinned commit `575291cd`. **Rules:** Showdown `data/moves.ts` with the gen8 and gen7 overrides, `data/conditions.ts`, and `sim/`,
  at commit `54ec6f08`. **Cross-check:** Serebii's Gen VII attackdex page for all fifteen moves, and PokeAPI effect text.
- **Bulbapedia was not read** (bot check). Points marked † rest on Showdown alone.
- **PokeAPI text not to follow:** Fell Stinger +2 is the Gen VI value (Serebii and Showdown say +3), and Smack Down does not fail on a target already on the ground.

## Gen VII behavior: 23a

- **Chip Away:** ignores the target's Defense and evasion stages, raised or lowered. The user's own Attack and accuracy stages count.
- **Magnitude:** one roll per use, before any accuracy or Protect check, shared by all targets†. Magnitude 4 to 10 has power 10, 30, 50, 70, 90, 110, 150
  with chances 5, 10, 20, 30, 20, 10, 5%. Double power against Dig. Grassy Terrain halves it against a grounded target.
- **Flame Burst:** each ally next to the target loses 1/16 of its max HP (rounded down, at least 1). It also happens when the target faints or its
  Substitute takes the hit†. The ally's Protect and Substitute do not stop it†; Magic Guard does†. It is not a secondary effect.
- **False Swipe:** leaves the target at 1 HP or more. The cap comes before Sturdy and Focus Sash, so neither is used†. A target at 1 HP takes 0 and
  the move still counts as a hit†. Damage to a Substitute is not capped†.
- **Tri Attack:** one 20% roll, then an even pick of burn, paralysis, or freeze†. If the picked status cannot apply, nothing happens; there is no second pick†.
  Serene Grace, Sheer Force, and Shield Dust act on the 20%.
- **Psyshock, Psystrike:** the user's Sp. Atk against the target's Defense and Defense stages. The move stays special: Light Screen halves it, Reflect does not, and
  burn does not weaken it. Marvel Scale and Snow's Ice boost apply; Sandstorm's Rock Sp. Def boost does not. In Wonder Room it uses the original Sp. Def.
- **Dream Eater:** does not affect a target that is awake. Heals half the damage dealt; Liquid Ooze reverses that. It hits a sleeping target's Substitute and still drains†. It does not wake the target.
- **Sheer Cold:** Ice types are immune. Accuracy is 30 for an Ice-type user and 20 for others†, plus the level difference. All else is as in the other
  one-hit moves. Every learner is an Ice type, so the 20 is only a rule-level case.
- **Freeze-Dry:** the Water part of the target counts 2x instead of 0.5x; the other type counts as usual. 4x on Gyarados and Pelipper, neutral on Dewgong, Cloyster, and
  Lapras, 2x on every other Water type in the catalog. 10% freeze.
- **Twineedle:** always 2 hits. Each hit has its own 20% chance to poison†.
- **Fell Stinger:** +3 Attack when it knocks the target out. Not when only a Substitute breaks, not when the user also fainted, and not when that knockout wins the battle†.

## Gen VII behavior: 23b

- **Clear Smog:** after the damage, all seven of the target's stages become 0. Blocked by a Substitute†. It is not a stat drop (Clear Body, Defiant) and
  not a secondary effect (Shield Dust, Sheer Force). Focus Energy stays. Steel types are immune.
- **Smack Down:** hits a target in the air (Fly, Bounce) at normal power. If the target is a Flying type, has Levitate, or was in the air, it is grounded until it leaves the
  field. A target in the air also comes down and loses its action. Not through a Substitute†. A target that was already on the ground just takes damage.
- **Grounded means:** Ground moves hit it, and its Flying part counts as neutral for them†. So Earthquake is 2x on a grounded Charizard. Terrain and Arena Trap
  also work on it. It wins over Flying, Levitate, and Air Balloon.
- **Burn Up:** fails at once for a user that is not a Fire type; PP is still spent. When it hits, also when it hits a Substitute†, the user loses its Fire type until it leaves the
  field. A miss, Protect, or Flash Fire leaves the type. A pure Fire type would have no type at all: every matchup is neutral.
- **Burn Up also:** it thaws a frozen user only while the user is a Fire type†. Transform copies the changed type. Moltres that used Burn Up and then Roost has
  **no type** for the rest of that turn†. Moltres learns both, so this state is reachable in play.

Not in the catalog, so no work now: Gravity, Iron Ball, Magnet Rise, Telekinesis, Sky Drop, Soak, Conversion.

## Design: 23a

**Rows** (each also has its plain `Damage` effect)

| Move | What the row adds |
|---|---|
| Chip Away | `IgnoresTargetStages` on Damage |
| Magnitude | `PowerRule` `RandomMagnitude`, Power 0; target class, effect target, and flags as Earthquake |
| Flame Burst | `SplashTargetAllies` 1/16 on ResolvedTarget |
| False Swipe | `LeavesTargetAtOneHP` on Damage |
| Tri Attack | `RandomMajorStatus` 20/100 on ResolvedTarget |
| Psyshock, Psystrike | `UsesTargetDefense` on Damage |
| Dream Eater | `RequiresSleepingTarget` on Damage; Drain 1/2 `MinimumOne`, as Giga Drain |
| Sheer Cold | `OneHitKnockOut` and `OneHitKnockOutFavorsOwnType` on Damage, Power 0, accuracy 30 |
| Freeze-Dry | `SuperEffectiveAgainstWater` on Damage; ApplyCondition Freeze 10/100 |
| Twineedle | MultiHit 2-2 as Double Kick; ApplyCondition Poison 20/100 with `PerHit`. Data only, the first row to use `PerHit` |
| Fell Stinger | ModifyStatStage Attack +3 on User, `OnlyIfTargetFainted` |

**Enum additions** in `BattleDefinitions.h`. The numbers leave Batch 22's 19-21 and bits 12-14 free, whether or not it is built:
- Effect flags, bits 15 to 21: `IgnoresTargetStages`, `UsesTargetDefense`, `LeavesTargetAtOneHP`, `RequiresSleepingTarget`, `SuperEffectiveAgainstWater`,
  `OneHitKnockOutFavorsOwnType`, `OnlyIfTargetFainted`. Add no move flags: only bit 31 is left.
- Effect kinds `RandomMajorStatus = 22`, `SplashTargetAllies = 23`. Power rule `RandomMagnitude = 17`.

| New file (`Private/Battle/`) | Owns |
|---|---|
| `BattleDamageRuleFlags.h/.cpp` | Reads the seven new flags from a move, and their authoring rule |
| `BattleMoveEffectiveness.h/.cpp` | One pure answer to "how effective is this move on these types", with Scrappy and Freeze-Dry |
| `BattleMagnitude.h/.cpp` | The 0-99 roll (purpose `Rule.MovePower.Magnitude`), the power table, and the average 71 |
| `BattleEffectExecutorMagnitude.cpp` | Rolls once per use and keeps the power in the context |
| `BattleEffectExecutorRandomStatus.cpp` | Tri Attack's pick (0-2, purpose `Rule.SecondaryStatusPick`) |
| `BattleEffectExecutorSplash.cpp` | Flame Burst's damage to the target's allies |
| `BattleEffectExecutorDamageRules.cpp` | Context side of the sleep gate, the own-type immunity, the 1 HP cap, and the knockout gate |

**Extend, with dispatch lines only in files above 2,000 lines**
- `BattleEffectExecutor.cpp` (2,552): known kinds and flags, target shapes, event types, one `TryPrepareMovePower` call before the target loop, one branch for Tri Attack.
  New context calls need a default, because four test contexts implement the interface.
- `BattleEffectExecutorConditions.cpp` (2,332): `TryShouldSkipEffectDescriptor`, `CheckEffectEligibility`, and the `ApplyNonHpEffect` switch.
- `BattleEffectExecutorDamage.cpp` (1,443, has uncommitted item edits): `TryBuildAccuracyInput`, `TryBuildDamageInput`, `CheckMoveImmunity`, `ApplyHpDelta`.
- `BattleEffectExecutorMovePower.cpp`, `BattleMovePower.cpp`, `BattleDirectDamage.cpp`, `BattleDefinitionCatalog.cpp`, `BattleDataTableAdapter.cpp`.

**Points that are easy to get wrong**
1. **Chip Away:** clear the target's stages in the damage input, and set `bIgnoreDefenderEvasion` in the accuracy input, as Keen Eye does.
2. **Psyshock:** `FBattleFinalDamageCalculator` picks the defending stat from `MoveCategory`. Add a `bUseDefense` input and leave the category special. Then pass "physical" to only two
   helpers: `TryGetWeatherDirectDefensiveModifierQ12` and `GetMarvelScaleDefenseModifierQ12`. Screens, burn, and items must keep reading special.
3. **False Swipe:** cap in `ApplyHpDelta` between the Substitute branch and `TryApplySturdyFaintPrevention`; at 1 HP it returns Applied with delta 0.
4. **Dream Eater, Sheer Cold:** put the new gates in `CheckMoveImmunity` before its early return. They publish the existing Immunity event.
5. **Tri Attack:** after the pick, apply the status through the normal path with "chance already passed", so Synchronize and Lum Berry still react and nothing rolls twice.
   A pick that cannot apply is skipped silently, or the screen could say "But it failed!".
6. **Flame Burst:** `ApplyHpDelta` sends opposing damage into the ally's Substitute, so the splash needs a scoped bypass. Publish `Damage` and `HPChanged` without a hit index, as
   `TryDamageUserByAbility` does, then run `RunImmediateUpdate`. Assurance must see the loss; Revenge and Avalanche must not.
7. **Freeze-Dry:** the executor, `CalculateEffectivenessKnowledge` (`BattleEngineSnapshots.cpp`), and `TryResolveExactEffectiveness` (opponent AI) must switch to
   `BattleMoveEffectiveness` in the same step. If only one changes, the AI reports an internal failure.
8. **Fell Stinger:** the gate reads the staged target after the hits. For the "knockout wins the battle" case, check that an opponent is left, as Moxie does.

## Design: 23b

**Rows:** Clear Smog adds `ResetStatStages` on ResolvedTarget. Smack Down has the move flag `ReachesAirborneSemiInvulnerableTarget` and adds `GroundTarget` on ResolvedTarget.
Burn Up has the move flag `ThawsUser` and adds `UserLosesMoveType` on User. New effect kinds: `UserLosesMoveType = 24`, `GroundTarget = 25`.
New plain volatiles, stored like Focus Energy with no trigger: `Condition.BurnedUp` and `Condition.SmackDown`.

| New file (`Private/Battle/`) | Owns |
|---|---|
| `BattleTypeLoss.h/.cpp` | The Burned Up marker: who has it, copying it on Transform, "can this user use Burn Up" |
| `BattleEffectExecutorTypeLoss.cpp` | Burn Up's failure before it runs (pattern: `TryApplyDampPrevention`) and the type loss after a hit |
| `BattleEffectExecutorGroundTarget.cpp` | Smack Down's conditions, landing the target, and asking for its action to be canceled |

- **Clear Smog:** allow Batch 22a's `ResetStatStages` on one battler, and publish the same single `StatStagesReset` event with that battler as target.
- **Burn Up, types:** extend `BattleEffectiveTypes` to drop Fire while the marker is present. Batch 22 deliberately leaves switch-in, trapping, scouting, snapshot, and AI reads on
  species types, because Roost ends within the turn. **Burn Up does not, so all remaining reads must move over together:** entry hazards (`BattleEffectExecutorSwitching.cpp`,
  `BattleEngineSwitchPipeline.h`), `BattleEngineAbilityTrapping.h`, `BattleEngineAbilityScouting.h`, `BattleEngineBagActions.cpp`, `BattleEngineSnapshots.cpp`, and the
  AI. Search for `FindSpeciesForm` and `SecondaryType` to list them again.
- **Burn Up, no type:** represent it as both types `Invalid`. Today four helpers reject that and would cancel the whole action: the pair checks in `BattleMajorStatus.cpp`,
  `BattleVolatile.cpp`, `BattleFieldSideConditions.cpp`, and `BattleMoveHitRules.cpp`. `BattleMoveEffectiveness` returns 1x.
- **Burn Up, public types:** `FBattleObservedBattler` has no volatiles, so the AI cannot work the types out. Add an optional "current types" field and a "forced grounded" field, filled only when the
  observer may know the species. The AI and Battle Info read them. Also change the thaw fact in `BattleEnginePreMove.cpp` and `TryApplyForm` in `BattleTransform.cpp`.
- **Smack Down, grounding:** set Batch 22b's forced-grounded fact from `Condition.SmackDown` in both callers, `TryIsGrounded` and `TryResolveGrounded`. `ShouldLevitatePreventMove` and
  `ShouldAirBalloonPreventMove` must stop too. **New here:** the type chart still says Ground does nothing to Flying, so `BattleMoveEffectiveness` must drop the Flying part for Ground moves.
- **Smack Down, canceled action:** clear the charge with `TryCleanupVolatile` for every id in `GetChargeStateIds`. That alone is not enough: the target's locked Bounce would start charging again. Add
  `bReleaseCanceled` to `FBattleLockedActionState`, carry it through the move-effects checkpoint, and finish the action in `BattleEngineActionStart.cpp` the way a captured target cancels one:
  no start, no PP. Do not set `bFinished` early; the queue would reject the action.

## Dependencies on Batch 22

| 23 needs | From | If it is missing or different |
|---|---|---|
| 23a: nothing but free numbers | - | Build it first if you like. If Batch 22 took other numbers, take the next free ones |
| `ResetStatStages`, `StatStagesReset`, its `IsMoveChange` entry | 22a (Haze) | Build that kind and event here for one battler, and let Haze extend it |
| `BattleEffectiveTypes.h/.cpp` and its same-turn readers | 22a (Roost) | Create it here for Burn Up and convert every reader; Roost then only adds its rule. If 22a stored types another way, extend that one. Never keep two |
| Forced-grounded fact in `FBattleGroundedFacts` | 22b (Ingrain) | Add the fact here with Smack Down as its first user |
| Split test harness | 22a, first step | Do the split first; the file has 980 lines |

Build order: 23a any time; 23b after 22b. If 22b is delayed, build Clear Smog and Burn Up after 22a and leave Smack Down for later.

## Data and import

- Append rows to `moves.json` and `move_presentations.json`; in 23b also two rows to `conditions.json`. Keep existing rows byte-stable. Learnsets need no change.
- `generate_pokeapi_move_batch.py`: take names, values, and USUM text from it; write the effects above by hand. It cannot know the new flags and kinds.
- `battle_source_validation.py`: new kinds, flags, power rule, and their shapes: each damage flag only on Damage; the sleep flag not on Status moves; `SplashTargetAllies` needs a fraction.
  New tests: `tests/test_dex_part2_damage_rules.py` and `tests/test_dex_part2_battler_changes.py`.
- Import profile: `dex_part2_damage` for 23a (moves and presentations), `dex_part2_focus_energy` for 23b (also conditions). Probe, import, verify, editor closed.

## MoveBehavior scenarios

**23a:** `BattleMoveBehaviorDamageRuleTests.cpp`, `BattleMoveBehaviorMagnitudeTests.cpp`, `BattleMoveBehaviorRandomStatusTests.cpp`, `BattleMoveBehaviorSplashDamageTests.cpp`

- **DamageRule.ChipAway:** exact damage at Defense +2, 0, and -2 is equal; evasion +6 and -6 give the same accuracy; the user's Attack stage and accuracy drop still count.
- **DamageRule.Psyshock:** Defense +2 lowers it and Sp. Def +2 does not; Light Screen, not Reflect; burned user; Marvel Scale; Rock target in a sandstorm; Ice target in Snow; Wonder Room.
- **DamageRule.FreezeDry:** Water, Water/Flying, Water/Ice, Rock/Water; 10% freeze; not in sun.
- **DamageRule.FalseSwipe:** 1 HP left; Sturdy not shown; Focus Sash kept; target already at 1 HP; Substitute broken; critical hit.
- **DamageRule.DreamEater:** awake, asleep, Dark type asleep, Substitute, Liquid Ooze, target stays asleep.
- **DamageRule.SheerCold:** hit, Ice target immune, higher level immune, Sturdy, No Guard, level difference in the accuracy.
- **DamageRule.Twineedle:** two rolls; poison from hit 1 or hit 2; Shield Dust; Steel target; knockout on hit 1.
- **DamageRule.FellStinger:** knockout, no knockout, Substitute broken, Aftermath knocks the user out, at +5, winning knockout.
- **Magnitude:** all seven powers at both ends of their ranges; one draw for three targets; Dig; Grassy Terrain; Levitate; the roll still happens against Protect.
- **RandomStatus.TriAttack:** each pick; failed 20%; pick blocked by type, by sun, and by an existing status; Serene Grace, Sheer Force, Shield Dust, Lum Berry, Synchronize; never two rolls.
- **SplashDamage.FlameBurst:** single battle; ally loses 1/16; ally with Substitute, Protect, or Magic Guard; ally knocked out; target knocked out; target behind Substitute; target used Protect; target has Flash Fire.

**23b:** `BattleMoveBehaviorClearSmogTests.cpp`, `BattleMoveBehaviorSmackDownTests.cpp`, `BattleMoveBehaviorBurnUpTests.cpp`

- **ClearSmog:** raised and lowered stages; Substitute; Clear Body and Defiant silent; Focus Energy stays; Steel immune.
- **SmackDown:** Earthquake misses before and hits after, for a Flying type, Levitate, and a Flying type whose Air Balloon popped; exact 2x on Charizard; Bounce target lands, does not act, and spends no more PP;
  Bounce chosen on a later turn works; Substitute; grounded target; gone after a switch; Arena Trap; Grassy Terrain.
- **BurnUp:** type lost after a hit and after hitting a Substitute; kept after a miss, Protect, and Flash Fire; second use fails and spends PP; no Fire STAB; can be burned; Water and Rock matchups; back after a switch; frozen
  user with and without Fire; Ditto copies it; Burn Up then Roost, then hit by Earthquake, by a status move, and by Leech Seed.

**Atomic:** Magnitude table; effectiveness with every rule; calculator with `bUseDefense`; own-type accuracy 30 and 20; catalog rejection of bad rows; "no type" in all four helpers; snapshot types with a
known and an unknown species; AI and snapshot agree; canceled action.

## Sweep

- Preview with `move_sweep_plan.py <moves> --summary`, then run `Invoke-MoveSweep.ps1 -Moves` with the batch's names.
- `@smogon/calc` 0.12.0 was tried on all fifteen: it already models Chip Away, Psyshock, Psystrike, Freeze-Dry, and Dream Eater (0 unless asleep). It returns 0 for Sheer Cold, as for any one-hit move.
- **Changes needed:** read Tri Attack's kind as a secondary effect in `move_sweep_move_facts.py`; give Magnitude a forced roll of 50 in the runner and power 70 in the oracle; use the Freeze-Dry matchup when the
  planner groups targets; add a state with only Sp. Def raised, or Psyshock is not really tested; keep False Swipe out of the knockout and Sturdy or Focus Sash cases, which it would pass or fail for the wrong reason.
- **Dream Eater:** its cases need a sleeping target. Skip the ones where the target must act first or already has another status, and avoid holders of Insomnia and Vital Spirit.
- Add to the README's known limits: Flame Burst's splash, Fell Stinger's boost, and all three 23b effects are proven only by MoveBehavior.

## Opponent AI

The scorer compares power, accuracy, STAB, and matchup. It needs these changes, or it reports errors or repeats a useless move:
- Exact effectiveness through `BattleMoveEffectiveness` (23a), and current types instead of species types, for STAB too (23b).
- `GetNeutralPower` returns 71 for Magnitude.
- One new file, `BattleOpponentMoveUsability.h/.cpp`, with one call where `bDamageImmune` is set. It treats these as doing nothing: Dream Eater on a target that is awake, Sheer Cold on an
  Ice type, and Burn Up without the Fire type. Without it, Gengar would pick Dream Eater against an awake target, and Moltres would repeat a failing Burn Up.

## Risks

1. **Lasting type change (Burn Up).** A missed type read gives a wrong result with no error. A missed "no type" check cancels the action.
2. **AI and snapshot must agree.** Freeze-Dry, Burn Up, and Smack Down each change effectiveness on both sides.
3. **Smack Down's canceled action** changes the queue, which all actions share. Run the full Battle tests after it.
4. **Large and busy files:** two touched files are above 2,000 lines, and the uncommitted item work changes `BattleEffectExecutorDamage.cpp`, the validator, the importer, and the sweep. Finish that work first.

## Order and validation

1. Do the harness split if Batch 22 has not. 2. 23a enums and headers together, then `BattleMoveEffectiveness` with all three callers, then the other rule files, with atomic tests.
3. Validator, rows, Python tests (`python -I`). 4. Probe, import, verify. 5. Scenarios in the order above. 6. AI changes. 7. Sweep.
8. `Game/Tools/Validation/Invoke-Validation.ps1 -Filter PokemonSolarus.Battle.MoveBehavior`, then `-Filter PokemonSolarus.Battle`, and one `-ForceUnity` build.
9. README files, handoff, and `active.md`. Repeat steps 2 to 9 for 23b: Clear Smog, then Burn Up, then Smack Down.

One headless editor at a time. PIE stays the owner's and does not gate the batch.

## Owner decisions

**Owner, 2026-12-25:** accepted every recommended default below. Do not reopen.

1. **Scope:** build 23a, then 23b after Batch 22. **Recommended: yes.**
2. **Opponent AI:** teach it not to pick Dream Eater, Sheer Cold, and Burn Up when they cannot work. **Recommended: yes.** It is one small file, and the AI would look broken without it.
3. **Battle Info type badges** after Burn Up: show the current type, with an empty slot when there is none. **Recommended: yes**, data only, no layout change.
4. **Battle text:** add no new lines now ("Magnitude 7!", "fell straight down", "burned itself out"), as in Batch 21. **Recommended: later, as one text pass.** Do reuse the existing "But it failed!" when Burn Up fails.
5. **Twineedle and a broken Substitute:** if hit 1 breaks it, hit 2 still cannot poison here, because the executor protects that target for the whole move; in Showdown it can.
   Accept the difference. **Recommended: yes**; changing it touches every multi-hit move.

## Recheck before building

- **Numbers still free:** effect kinds from 22, effect flag bits 15-21, `EBattleMovePowerRule` 17, `EBattleActionStartOutcome` 5.
- **Batch 24's numbers do not overlap:** its plan takes power rules 18-20 and effect flag bits 22-24, leaving this batch's values free. Confirm this still holds.
- **Batch 22 as built:** the real names of `BattleEffectiveTypes`, the forced-grounded fact, `ResetStatStages`, and which type reads it converted.
- **Functions still there:** every function named in the two design sections, and also `TryGetMoveEffectivenessForUser` (`BattleEffectExecutorAbilityBypass.cpp`), which `BattleMoveEffectiveness` takes over.
- **Assumptions not proven by a run:** a `Damage` event with delta 0 is valid and contact abilities behave after it; Double battle feedback accepts HP loss on a
  battler that was not targeted; plain volatiles are cleared on every exit; the harness can start a target asleep for more than one turn; Battle Info can receive types from the snapshot.
- **Other work:** whether the damage-boost items are committed, what `TryBuildDamageInput` looks like then, and whether the sweep runner can force Magnitude's roll through `OtherDraws`.
