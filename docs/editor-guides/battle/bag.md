# Bag editing

The Bag presentation is authored under `/Game/UI/Bag`; the native adapter only
binds current battle data.

| Change | Editor surface |
| --- | --- |
| Item icon, description, focus scale, opacity | `WBP_BagBattleSkeleton` Designer and Class Defaults |
| Party HP, level, fainted label, sprite | `WBP_BagPartyCardSkeleton` local canvas |
| Item name, quantity, selection arrow | `WBP_BagItemRowSkeleton` |

Keep bound widget names intact. The Bag Graph event
`On Bag Presentation Updated` runs after native refresh and is the presentation
extension point. Battle legality, item use, and authoritative HP remain in
BattleEngine.

Party cards use a 360 × 104 local canvas; item rows use a 458 × 116 local
canvas. Keep Designer preview mode at `Desired`, edit inside the local canvas,
and preserve clipping. All seven item rows keep their space; only the focused
available row shows its arrow, and item arrows hide during party targeting.

Compile changed widgets and inspect their editor previews. The owner performs
PIE to accept visible icon, HP, focus, targeting, and local-bound behavior.
