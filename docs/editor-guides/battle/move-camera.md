# Move camera (single battles)

How the camera presents a move in a single battle. Each move uses one camera
family, a fixed shot sequence shared by every move of that kind (Ice Beam,
Water Pulse, and Flamethrower share Ranged; the Fang moves share Bite).
Signature moves have their own shot list. The effect itself is covered in
`move-vfx-creation.md`.

This page only says what applies everywhere and where the details are. Keep
it short: details go in `move-presentation/`.

## Rules for every move

- Every move starts and ends on `BattleMainCamera`, where the HP change and
  hit flash play.
- The player stays on the left and the opponent on the right in every shot.
- Every camera stays on the player's side of the field. The player's Pokemon
  is shot only from behind, and the opponent's only from the front.
- Shots are set on the move's `BattleMoveEffectPresenter` entry: the
  `EffectCamera` first, then each `Follow Up Shots` camera at its start time.

## Where the details are

| Need | File |
| --- | --- |
| One move's camera shots and effect | `move-presentation/moves/<MoveName>.md` |
| A camera family's shot sequence and its moves | `move-presentation/families/<family>.md` |
| Shot types, sprite-stage rules, starting camera values, presenter features | `move-presentation/reference/camera-stage.md` |
| How USUM frames moves, with footage links | `move-presentation/reference/usum-reference.md` |
| Picking the families for a newly defined move | `move-presentation/reference/choosing-families.md` |

## Finding a move

Search; do not read every file:

```text
rg --files docs/editor-guides/battle/move-presentation/moves | rg -i earthquake
rg -n "^\| Earthquake \|" docs/editor-guides/battle/move-presentation/families
```

The first finds the move's own file; the second finds the family of any
defined move. A move without its own file follows its family file.
