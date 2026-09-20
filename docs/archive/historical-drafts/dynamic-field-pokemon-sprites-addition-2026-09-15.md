# Quick Design Spec: Dynamic Field Pokemon Sprites

**Date:** 2026-09-15  
**Type:** Addition  
**System:** Step 8 Battle presentation refinement  
**Status:** Approved for implementation by the Project Owner

## Change Summary

Replace the hardcoded Charizard-back and Venusaur-front field presentation
with a reusable presentation binding that selects the active battlers' default
Generation V animated PaperFlipbooks from their authoritative species-form
identities.

This addition covers the five unique Pokemon already authored in the current
playable parties: Charizard, Venusaur, Blastoise, Gyarados, and Ninetales. It
does not add shiny, female, form, or other appearance selection.

## Motivation

The switching mechanics and health panels already change to the incoming
Pokemon, but the two world-space animated sprites remain fixed. The field must
show the same active Pokemon that BattleEngine has accepted and exposed through
the observer-safe presentation snapshot.

## Design Delta

### Field binding

- FoundationMap keeps its existing two PaperFlipbookActor instances, transforms,
  scale, materials, and authored visual placement.
- Stable actor tags identify the player field slot and opponent field slot.
- Presentation code resolves a default idle PaperFlipbook through the editable
  `DA_BattleFieldSprites` catalog, keyed by species/form identity. Its initial
  entries use the existing importer paths under
  `/Game/Art/Pokemon/<Pokemon>/<Back|Front>/`.
- The player uses the back animation; the opponent uses the front animation.
- No species-specific branch is allowed in the runtime switching flow.
- A missing actor, duplicate actor, malformed species identity, or missing
  PaperFlipbook fails presentation explicitly instead of silently showing the
  wrong Pokemon.

### Initial battle presentation

- When the first complete HUD state is applied, the player and opponent field
  actors receive the PaperFlipbooks matching that same validated display state.
- Reapplying an unchanged HUD state does not restart an already-correct idle
  animation.

### Confirmed switch timing

- Only an engine-confirmed switch may change a field sprite.
- For a voluntary switch, the outgoing sprite hides when the `Come back` message
  begins. The incoming sprite is assigned, restarted, and shown when the `Go!`
  message begins.
- Mandatory replacement has no recall message. The incoming sprite is assigned,
  restarted, and shown when the `Go!` message begins.
- A rejected, stale, canceled, or otherwise unaccepted switch leaves the current
  field sprite unchanged.

### Source assets

- Use only the default front/back Generation V Black/White animated GIFs from
  the indexed local PokeAPI sprites repository.
- Existing Charizard, Venusaur, and Blastoise default PaperFlipbooks are reused.
- Missing default Gyarados and Ninetales front/back PaperFlipbooks are imported
  through the existing GIF-to-Paper2D pipeline.
- Third-party source and derived sprite assets remain local-only under the
  external-asset policy.

## Affected Systems

- FoundationMap field-actor tags.
- Battle GameMode presentation orchestration and feedback timing.
- A focused private field-sprite presenter/resolver.
- An editor-authored field-sprite catalog with front/back references per species.
- Paper2D runtime module dependency.
- Existing Pokemon sprite importer output for Gyarados and Ninetales.
- External-asset inventory and focused presentation tests.

BattleEngine state, switch legality, decision creation, transactions, event
ordering, replay, party order, and HUD visual design are unchanged.

### File responsibilities

| File | Responsibility |
| --- | --- |
| `Private/UI/BattlePokemonFieldPresentation.h/.cpp` | Bind map actors and apply catalog animations at presentation checkpoints |
| `Public/UI/BattlePokemonFieldSpriteCatalog.h` | Editor-editable default front/back mapping |
| `Public/UI/BattleGameMode.h`, `Private/UI/BattleGameMode.cpp` | Catalog/presenter composition and reset lifecycle |
| `Private/UI/BattleGameModeFourMoveFlow.cpp` | Initial active-species presentation |
| `Private/UI/BattleGameModeSwitchFlow.cpp` | Begin field transition after a confirmed switch |
| `Private/UI/BattleGameModeActionFeedback.cpp` | Reveal the queued animation at send-out acknowledgment |
| `Private/Tests/BattlePokemonFieldPresentationTests.cpp` | Field transition behavior, lifetime, and authored asset bindings |
| `PokemonSolarus.Build.cs` | Paper2D module dependency |

Paths above are relative to `Game/Source/PokemonSolarus/`. Existing GameMode
files remain orchestration files; the new field behavior lives in its focused
presenter. The private actor-binding helper is file-local. No BattleEngine
contract changes are required. Validation covers the new field tests, existing
native switch runtime and feedback tests, an editor build, and the owner's PIE.

## Acceptance Criteria

- [ ] Initial PIE shows Charizard's default back animation and Venusaur's
      default front animation.
- [ ] A voluntary switch from Charizard to Blastoise hides Charizard during
      `Come back, Charizard!` and shows a freshly restarted Blastoise back
      animation during `Go! Blastoise!`.
- [ ] Switching from Blastoise to Venusaur shows the default Venusaur back
      animation with the same timing.
- [ ] When Venusaur faints, Jack's mandatory Gyarados replacement shows the
      default Gyarados front animation when its `Go!` message begins, with no
      recall step.
- [ ] Jack's next mandatory replacement shows Ninetales' default front animation.
- [ ] Rejected or canceled Pokemon choices do not alter either field sprite.
- [ ] Health-panel identity and field-sprite identity remain synchronized after
      every accepted switch or replacement.
- [ ] No shiny, female, or other variant is selected.
- [x] Focused native tests and the relevant editor build pass before owner PIE.

## Validation checkpoint

The normal `PokemonSolarusEditor Win64 Development` build passed on 2026-09-15.
The existing importer created the four missing default Gyarados/Ninetales
views and the editor-authored catalog was saved. Import completed with no
errors; Paper2D factories warned about configured default materials, while the
importer explicitly assigned its required masked-unlit material.

`Game/Saved/Automation/Step8FieldSprites-2026-09-15-0001/index.json` reports
8 succeeded, 0 succeeded with warnings, 0 failed, and 0 not run. The selected
tests cover both `UI.Battle.PokemonField` tests, the Step 4 switch runtime test,
both Step 4 switch-feedback tests, and all three Step 3 runtime-feedback tests.
All run without PIE. Visual acceptance remains pending the owner's execution
of [the PIE checklist](../../docs/editor-guides/battle/field-and-transition.md#owner-pie-check).

## GDD Update Required?

No. This is a bounded Step 8 presentation refinement of the completed switching
flow and does not change battle rules or the accepted roadmap.
