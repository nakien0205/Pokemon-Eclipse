# Command child flows

Bag and Pokemon are local Battle HUD overlays. They do not create BattleEngine
decisions, consume turns, or mutate battle state. `X` closes the active child
flow and restores command focus; command navigation and Battle Info remain
inert while a child flow is open.

Run submits only the existing legal wild-action path. BattleEngine remains the
sole owner of legality, state, RNG, events, replay, and outcomes.

The accepted implementation is complete. Treat this as a functional boundary,
not a current implementation task. Validate any future change with focused
child-flow, command, and affected Battle regressions; the owner performs PIE.
