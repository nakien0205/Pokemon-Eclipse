# Battle Info editing

`/Game/UI/Battle/WBP_BattleInfo` owns the authored panel. `WBP_BattleHUD`
coordinates modal visibility, focus restoration, and player/opponent page
selection.

Edit layout, styling, brushes, text, and widget presentation in the widget
Designer. Keep bound widget names intact. Edit functional bindings only through
the existing widget Graph or native adapter; BattleEngine remains authoritative
for observed battle state.

The ally page shows exact current/max HP. The opponent page keeps its HP bar
but hides exact numeric HP. Stat rows show positive/negative stages while
unused positions remain neutral.

Compile the widget after changes and inspect its editor preview. The owner
performs PIE to accept actual-size presentation and navigation.
