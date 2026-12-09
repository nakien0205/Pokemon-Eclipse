# Camera stage rules

Shot types, the rules our flat sprite stage imposes on move cameras, starting
camera values in FoundationMap, and what the move presenter can do.

## Shot types

| Shot | Frames | Player version (back sprite) | Opponent version (front sprite) |
| --- | --- | --- | --- |
| Main | Both, default view | `BattleMainCamera` | `BattleMainCamera` |
| Attacker | User charging and releasing | Behind the user, over its shoulder | The opponent's front, from the player's side |
| Target | Target at impact | The opponent's front, from the player's side; effect enters from the left | The player's Pokemon from behind; effect enters from the right |
| Chase | User lunging at the target | Low behind the user as it moves forward | From the player's side as the opponent comes forward |
| Travel | The path between the two | 3/4 diagonal from the player's side | Same |
| User | User alone, for self moves | Behind the user, pushed in | The opponent's front, close |
| Field wide | Both, higher and wider | Higher and wider than Main; tilt up to the sky for weather | Same; the player stays on the left |
| Side | One side's ground | User side for screens and wind; opponent side for hazards | Mirrored: the opponent's own side, or the player's ground for hazards |
| Signature | Move-specific | Authored per move | Authored per move |

USUM shows the player's Pokemon from the front in some Attacker and User shots
(Ice Beam, Flamethrower, Calm Mind, Protect). We have no front sprite on the
player's side, so we use USUM's from-behind version, which it also uses for
Water Pulse, Swords Dance, and Tail Glow.

## Sprite stage rules

- **Card angle:** Pokemon cards face -X, toward `BattleMainCamera`. Keep any
  card in frame within about 30 degrees of face-on (yaw), and keep the camera
  pitch between about 35 degrees down and 15 degrees up. Beyond that, the
  cards look thin and flat.
- **Back faces:** a camera past the player's card (X greater than -620) must
  not have that card in frame, because it would show the card's reverse
  side.
- **Fixed sides per card:** the player's Pokemon is shot only from behind, and
  the opponent's only from the player's side. A front shot of the player's
  Pokemon would need a front-sprite swap during the effect. That does not
  exist yet; it is one possible extension.
- **Screen sides:** never flip them. The player stays left and the opponent
  right.
- **Card fit:** keep the whole card of the shot's subject in frame, about
  70-80% of the frame height.
- **Impacts:** put the impact actor in front of the target card, toward the
  camera of the Target shot.

## Starting camera values (FoundationMap)

Starting points to tune in the editor, not fixed values. The Player Attacker,
both Target rows, and Opponent Attacker are the cameras placed for
`Move.IceBeam`. Positions come from the current stage:

- Player card: (-620, -310, 0), about 590 wide and 500 tall.
- Opponent card: (600, 490, 0), about 515 wide and 425 tall.

| Shot | Location | Look at | FOV |
| --- | --- | --- | --- |
| Main | `BattleMainCamera` (-2185, -2, 627) | (as placed) | (as placed) |
| Player Attacker | (-1000, 50, 520) | 45% of the way from the mouth point to the target | 55 |
| Player Target, opponent hit | (-640, 325, 300) | (600, 490, 215) | 45 |
| Player User | (-1250, -380, 420) | (-620, -310, 300) | 45 |
| Player Chase | (-1150, -150, 300) | (0, 100, 200) | 50 |
| Opponent Attacker or User | (-480, 230, 240) | (600, 490, 215) | 50 |
| Opponent Target, player hit | (-1980, 325, 360) | (-620, -310, 250) | 42 |
| Travel (both sides) | (-1700, -700, 350) | (0, 100, 230) | 55 |
| Field wide | (-2600, 80, 1150) | (0, 100, 120) | 50 |
| Quake | (-2300, -350, 1500) | (-10, 100, 100) | 55 |
| Side, opponent's ground | (-700, 300, 380) | (600, 470, 40) | 45 |
| Side, player's ground | (-1500, -200, 500) | (-620, -260, 150) | 50 |

The Opponent Target camera sits behind and to the right of the player's
Pokemon, turned about 25 degrees left, so the whole card fits and the opponent
stays just off the right edge.

## Move presenter

- **Shot list (built):** each `BattleMoveEffectPresenter` entry starts on its
  `EffectCamera` and cuts to each `FollowUpShots` camera at its
  `StartSeconds`, blending over its `BlendSeconds` (zero cuts). A shot with
  no camera, or one that starts outside the effect's duration, is skipped. The
  view returns to the previous camera when the effect ends. An entry without
  follow-up shots plays as a single shot.
- **Attacker lunge** (Contact and Bite): move the attacker card toward the
  target and back during the Chase shot. Planned as a per-entry setting
  (distance and timing); not built.
- **Camera shake (built):** use `BP_BattleShakeCamera` (`/Game/Blueprints/Battle/`)
  as the shot's camera. It shakes while it is the view target, with its
  delay, ramp, hold, fade, and strength set per placed camera in Details >
  Camera Shake. Tools and values: `Game/Tools/BattleVFX/ShakeCamera/README.md`.
- **Backdrop:** already possible. Add backdrop cards or lights as effect
  actors.
- **Lasting field change** (rain, sunlight, terrain after the effect): this
  belongs to field-condition presentation, outside the move presenter.
- **HP timing:** HP drains after the effect, with the hit flash (accepted
  behaviour). Keep this unless the owner asks for a change.
