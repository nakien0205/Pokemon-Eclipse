# Game Concept: Pokemon Solarus

## 1. Overview

### Elevator Pitch

Pokemon Solarus is a future single-player Pokemon journey whose first proof is
a readable, satisfying turn-based battle using animated 2D Pokemon in a 3D
battle stage.

### Core Identity

- One good battle comes before overworld, region, story, or progression work.
- Battles use recognizable modern Pokemon rules plus explicit Solarus
  exceptions.
- Readability takes priority over spectacle.
- The current build stays small and reusable without speculative systems.

### Unique Hook and References

The only settled presentation direction is animated 2D Pokemon in a grounded
3D arena. Region, story, characters, roster, side objective, and final
full-game hook remain intentionally undecided. Modern Scarlet/Violet behavior
is the default rule reference; use Generation III only where the modern rule is
unsuitable and the user has not chosen an alternative.

## 2. Player Fantasy

The player commands and develops a Pokemon team, learns readable battle rules,
and eventually progresses toward a Pokemon League. The current milestone
prioritizes challenge, clear choices, and synchronized state feedback. It does
not yet define audience demographics, exploration, narrative, social systems,
or relaxation goals.

Battles must support available front and back sprite animations, preserve a
clear player-left/opponent-midground composition, and never let motion conceal
targeting, HP, results, or the next required choice. The overall palette and
out-of-battle visual identity remain undecided.

## 3. Detailed Rules

### Core Loop

Choose a legal command, move, and target; observe the authoritative result;
then make the next decision. When enabled, encounters manage HP, status, move
availability, targeting, switching, and items.

| Result | Meaning | Current support |
| --- | --- | --- |
| Victory | The opposing side has no usable Pokemon. | Supported |
| Defeat | The player's side has no usable Pokemon. | Supported for party exhaustion |
| Capture | A wild opponent is caught. | Not currently exposed |
| Escape | A battle ends through a successful flee. | Not currently exposed |

Capture remains a `Victory` outcome with a `Capture` cause in BattleEngine.
There is no normal draw: simultaneous final fainting gives the player Defeat.

### Game Pillars

1. **One Good Battle First.** Finish the battle before adding wider-game work.
2. **Familiar strategy, explicit Solarus rules.** Document every intentional
   exception.
3. **Readability before spectacle.** Simplify any effect that hides battle
   state or input focus.
4. **Small now, reusable later.** Add only the smallest current-milestone seam.
5. **Single-player journey.** Future work serves a region, progression, quests,
   story, and League rather than online or competitive-service goals.

### Scope Boundary

The active BattleEngine owns legality, HP, accuracy, damage, fainting, and
outcome. Presentation and scenario code must not invent results or hardcode
HP loss. Current completed Battle work does not authorize world, story, saving,
progression, online, transformation gimmicks, or speculative frameworks.

The one-move prototype is historical proof that preceded the current battle
vertical slice. Current milestone status belongs in
`production/session-state/active.md`; system-specific behavior belongs in its
own GDD.

## 4. Formulas

BattleEngine owns the current HP, accuracy, damage, fainting, and outcome
formulas. Damaging moves share this deterministic base stage:

```text
Level Factor = floor((2 * Attacker Level) / 5) + 2
Scaled Damage = floor(Level Factor * Move Power * Offensive Stat / Defensive Stat)
Base Damage = floor(Scaled Damage / 50) + 2
```

Physical moves use Attack and Defense; Special moves use Special Attack and
Special Defense; Status moves do not use this calculation. STAB, effectiveness,
random rolls, critical hits, burn, and later modifiers are separately approved
global rules.

The settled Run rule uses permanent unmodified Speed. Reject either Speed below
`4`; otherwise calculate `F = floor((PlayerSpeed * 32) / floor(WildSpeed / 4))
+ 30 * C`, where `C` begins at `1` and increments only after a legal failed
Run. `F > 255` succeeds without RNG; otherwise draw `U[0,255]` and succeed only
when `R < F`. Cry for Help and wild reinforcement are frozen until the user
calls for them.

## 5. Edge Cases

- The full game is a vision, not present implementation scope.
- The exact official effectiveness-label unlock rule remains unproven; use the
  documented Solarus rule.
- Battle Info layout and save timing remain deferred.
- The main risks are a battle that functions without feeling satisfying,
  unsupported sprite angles, premature battle-core complexity, and the scale of
  a solo full-game project.
- Region, story, side objective, organization, roster, full-game hook,
  out-of-battle identity, session length, and timeline remain open decisions.

## 6. Dependencies

| Consideration | Current decision |
| --- | --- |
| Engine | Unreal Engine 5.8.1 |
| Platform | Windows PC with keyboard or supported controller |
| Networking | None |
| Art direction | Animated 2D Pokemon and trainers in 3D battle space |
| Current challenge | A readable reusable battle loop without premature architecture |
| Full content volume | Unknown |

Authoritative sources:

- `docs/archive/handoffs/battle-system-interview.md` — settled battle rules.
- `UE.md` — approved first-battle engine boundary.
- `.codex/docs/technical-preferences.md` — current technical constraints.
- `design/gdd/systems-index.md` — current Battle roadmap.

## 7. Tuning Knobs

Later approved settings may include text speed, battle-animation speed/on-off,
hit flash, camera shake, controller vibration, battle style, EXP distribution,
and partner control. HP, accuracy, damage, fainting, and outcome are
BattleEngine results, not presentation tuning knobs. Full-game quantity,
difficulty, and progression pacing remain undecided.

## 8. Acceptance Criteria

This concept remains valid when it preserves the future single-player vision,
keeps one good battle as the current priority, does not contradict settled
battle rules, preserves the 2D-in-3D battle direction, and leaves unapproved
world and full-game decisions open. It does not authorize implementation,
architecture, art, UI/UX, Git, or future systems.
