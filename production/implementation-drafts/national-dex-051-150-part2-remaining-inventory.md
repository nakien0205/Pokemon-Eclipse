# National Dex 051–150 Part 2 — remaining-ID inventory

**Status:** Source-derived planning inventory for owner review. No provisional exclusion here is approved or imported.

## Set arithmetic

`R = {MoveId in LevelUpMoves or EvolutionMoves for the 100 SpeciesFormIds in Game/SourceData/Battle/dex_051_150_provenance.json} − {Name in Initial/moves.json} − {Name in Initial/single_battle_move_exclusions.json}`. Use full, case-sensitive IDs. The manifest is at the Battle root, despite the requested `Initial/` path. The live set has 403 referenced IDs, 98 defined in range, 305 undefined in range, one approved exclusion (`Move.AllySwitch`), and **304 IDs in R**. Across all 153 learnsets, 453 distinct IDs occur and 351 are undefined. There are 112 move definitions and 60 presentations. These counts are from the current JSON, not from the stale Batch 3 draft.

To reproduce: parse the four JSON sources named above; form the Python sets exactly as the equation defines; verify the exclusion intersects the 305 undefined IDs once. Match every `R` suffix after stripping `Move.` and hyphens against `identifier` in [pinned PokeAPI moves.csv](https://raw.githubusercontent.com/PokeAPI/pokeapi/575291cdb197a7e3a320297be276c9de4ef8401a/data/v2/csv/moves.csv) (commit `575291cdb197a7e3a320297be276c9de4ef8401a`, SHA-256 `8aafd37bf78f19471495c05b201545180f50f0a08a2a2a844d69f9837dd39ac9`). All 304 match; group by `effect_id`. The meaning of each effect ID is in [the matching PokeAPI effect prose](https://raw.githubusercontent.com/PokeAPI/pokeapi/575291cdb197a7e3a320297be276c9de4ef8401a/data/v2/csv/move_effect_prose.csv) (SHA-256 `f6d9bf0d28433a010a8b8b6a0a14d1ef72fbfcb997717f71b0e34483b7ee9697`). The effect ID is evidence for the behavior family; final per-move USUM rules need the move page and changelog too.

**Classification rule.** Batch 4 means the exact 14 IDs in the companion draft have a verified existing Damage/hit/order representation. Descriptor candidate means a relevant `FBattleMoveEffectDescriptor` family exists (for example ApplyCondition, ModifyStatStage, MultiHit, Drain, Recoil, Protect), but exact per-move rules must still be audited before implementation. Provisional exclusion means the named requirement family is not verified in the current single-battle implementation; it is a proposal to exclude until that rule is implemented and reviewed. The effect ID narrows the exact missing rule within that family. None of these proposals is a row in `single_battle_move_exclusions.json`. They are **not approval-ready reason strings**: a later batch must state each exact ID, source rule, and visible reason for owner approval. `Move.AllySwitch` is already approved and intentionally absent from R.

| Effect ID | Classification | Exact Move IDs | Specific missing requirement family for proposed exclusions |
|---:|---|---|---|
| 2 | Descriptor candidate; exact rule pending | Hypnosis, LovelyKiss, Sing | — |
| 3 | Descriptor candidate; exact rule pending | SludgeBomb, SludgeWave, Smog | — |
| 4 | Descriptor candidate; exact rule pending | Absorb, MegaDrain | — |
| 5 | Descriptor candidate; exact rule pending | HeatWave, Inferno, LavaPlume | — |
| 6 | Descriptor candidate; exact rule pending | PowderSnow | — |
| 7 | Descriptor candidate; exact rule pending | BodySlam, Discharge, DragonBreath, Lick, Spark, ZapCannon | — |
| 8 | Provisional exclusion; unapproved | Explosion, SelfDestruct | move-triggered faint, switch, replacement, or escape |
| 9 | Provisional exclusion; unapproved | DreamEater | remembered prior action or a timed move-use gate |
| 11 | Descriptor candidate; exact rule pending | Meditate | — |
| 17 | Descriptor candidate; exact rule pending | DoubleTeam | — |
| 18 | Batch 4 implementation | AerialAce, AuraSphere, FeintAttack, MagicalLeaf, MagnetBomb, ShadowPunch, ShockWave | — |
| 19 | Descriptor candidate; exact rule pending | Growl | — |
| 21 | Descriptor candidate; exact rule pending | LowSweep | — |
| 24 | Descriptor candidate; exact rule pending | Kinesis, SandAttack, Smokescreen | — |
| 25 | Descriptor candidate; exact rule pending | SweetScent | — |
| 26 | Provisional exclusion; unapproved | Haze | coupled or conditional status/stage transition |
| 28 | Provisional exclusion; unapproved | Outrage, Thrash | remembered prior action or a timed move-use gate |
| 30 | Descriptor candidate; exact rule pending | Barrage, BoneRush, CometPunch, DoubleSlap, FuryAttack, FurySwipes, IcicleSpear, PinMissile, RockBlast, SpikeCannon | — |
| 31 | Provisional exclusion; unapproved | Conversion | mutable type/ability identity or its predicate |
| 32 | Descriptor candidate; exact rule pending | AirSlash, Astonish, BoneClub, DarkPulse, DragonRush, Extrasensory, Headbutt, HeartStamp, IcicleCrash, IronHead, RockSlide, RollingKick, Waterfall, ZenHeadbutt | — |
| 33 | Descriptor candidate; exact rule pending | SlackOff, SoftBoiled | — |
| 35 | Provisional exclusion; unapproved | PayDay | battle payout or visible valid no-op resolution |
| 37 | Provisional exclusion; unapproved | TriAttack | coupled or conditional status/stage transition |
| 38 | Provisional exclusion; unapproved | Rest | coupled or conditional status/stage transition |
| 39 | Provisional exclusion; unapproved | Fissure, Guillotine, HornDrill, SheerCold | effect-specific damage formula, cap, or type override |
| 40 | Provisional exclusion; unapproved | RazorWind | raised critical stage or special hit/protection rule |
| 42 | Provisional exclusion; unapproved | DragonRage | effect-specific damage formula, cap, or type override |
| 43 | Descriptor candidate; exact rule pending | Bind, Clamp, FireSpin, SandTomb | — |
| 44 | Provisional exclusion; unapproved | AirCutter, Crabhammer, CrossChop, DrillRun, KarateChop, LeafBlade, NightSlash, PsychoCut, RazorLeaf, Slash, StoneEdge | raised critical stage or special hit/protection rule |
| 45 | Descriptor candidate; exact rule pending | Bonemerang, DoubleHit, DoubleKick, DualChop | — |
| 46 | Provisional exclusion; unapproved | HighJumpKick, JumpKick | remembered prior action or a timed move-use gate |
| 48 | Provisional exclusion; unapproved | FocusEnergy | raised critical stage or special hit/protection rule |
| 49 | Descriptor candidate; exact rule pending | Submission, TakeDown | — |
| 50 | Descriptor candidate; exact rule pending | Supersonic | — |
| 52 | Descriptor candidate; exact rule pending | Barrier | — |
| 53 | Descriptor candidate; exact rule pending | RockPolish | — |
| 58 | Provisional exclusion; unapproved | Transform | mutable type/ability identity or its predicate |
| 59 | Descriptor candidate; exact rule pending | Charm | — |
| 62 | Descriptor candidate; exact rule pending | EerieImpulse | — |
| 63 | Descriptor candidate; exact rule pending | FakeTears, MetalSound | — |
| 67 | Descriptor candidate; exact rule pending | PoisonGas | — |
| 68 | Descriptor candidate; exact rule pending | StunSpore | — |
| 69 | Descriptor candidate; exact rule pending | AuroraBeam, PlayRough | — |
| 70 | Descriptor candidate; exact rule pending | IronTail, RazorShell | — |
| 71 | Descriptor candidate; exact rule pending | Bubble, BubbleBeam, Bulldoze, Constrict, IcyWind, MudShot, RockTomb | — |
| 73 | Descriptor candidate; exact rule pending | Acid, EarthPower, FlashCannon, Psychic, ShadowBall | — |
| 74 | Descriptor candidate; exact rule pending | LeafTornado, MirrorShot, MudBomb, MudSlap, MuddyWater | — |
| 76 | Provisional exclusion; unapproved | SkyAttack | remembered prior action or a timed move-use gate |
| 77 | Descriptor candidate; exact rule pending | Confusion, DizzyPunch, DynamicPunch, Psybeam, SignalBeam | — |
| 79 | Batch 4 implementation | VitalThrow | — |
| 81 | Descriptor candidate; exact rule pending | GigaImpact | — |
| 82 | Provisional exclusion; unapproved | Rage | remembered prior action or a timed move-use gate |
| 83 | Provisional exclusion; unapproved | Mimic | remembered prior action or a timed move-use gate |
| 86 | Provisional exclusion; unapproved | Splash | battle payout or visible valid no-op resolution |
| 88 | Provisional exclusion; unapproved | NightShade, SeismicToss | effect-specific damage formula, cap, or type override |
| 89 | Provisional exclusion; unapproved | Psywave | effect-specific damage formula, cap, or type override |
| 90 | Provisional exclusion; unapproved | Counter | remembered prior action or a timed move-use gate |
| 93 | Provisional exclusion; unapproved | Snore | remembered prior action or a timed move-use gate |
| 94 | Provisional exclusion; unapproved | Conversion2 | mutable type/ability identity or its predicate |
| 95 | Provisional exclusion; unapproved | LockOn, MindReader | remembered prior action or a timed move-use gate |
| 98 | Provisional exclusion; unapproved | SleepTalk | remembered prior action or a timed move-use gate |
| 99 | Provisional exclusion; unapproved | DestinyBond | remembered prior action or a timed move-use gate |
| 100 | Provisional exclusion; unapproved | Flail, Reversal | effect-specific damage formula, cap, or type override |
| 101 | Provisional exclusion; unapproved | Spite | held-item or target-PP transaction |
| 102 | Provisional exclusion; unapproved | FalseSwipe | effect-specific damage formula, cap, or type override |
| 104 | Batch 4 implementation | AquaJet, BulletPunch, ExtremeSpeed, IceShard, MachPunch, VacuumWave | — |
| 106 | Provisional exclusion; unapproved | Covet | held-item or target-PP transaction |
| 107 | Provisional exclusion; unapproved | Block | persistent counter, duration, or end-turn resolution |
| 108 | Provisional exclusion; unapproved | Nightmare | persistent counter, duration, or end-turn resolution |
| 109 | Descriptor candidate; exact rule pending | Minimize | — |
| 110 | Provisional exclusion; unapproved | Curse | mutable type/ability identity or its predicate |
| 112 | Descriptor candidate; exact rule pending | Detect | — |
| 114 | Provisional exclusion; unapproved | Foresight, OdorSleuth | raised critical stage or special hit/protection rule |
| 115 | Provisional exclusion; unapproved | PerishSong | move-triggered faint, switch, replacement, or escape |
| 117 | Provisional exclusion; unapproved | Endure | remembered prior action or a timed move-use gate |
| 118 | Provisional exclusion; unapproved | Rollout | remembered prior action or a timed move-use gate |
| 119 | Provisional exclusion; unapproved | Swagger | coupled or conditional status/stage transition |
| 120 | Provisional exclusion; unapproved | FuryCutter | remembered prior action or a timed move-use gate |
| 126 | Provisional exclusion; unapproved | FlameWheel | coupled or conditional status/stage transition |
| 127 | Provisional exclusion; unapproved | Magnitude | effect-specific damage formula, cap, or type override |
| 128 | Provisional exclusion; unapproved | BatonPass | move-triggered faint, switch, replacement, or escape |
| 129 | Provisional exclusion; unapproved | Pursuit | remembered prior action or a timed move-use gate |
| 131 | Provisional exclusion; unapproved | SonicBoom | effect-specific damage formula, cap, or type override |
| 140 | Descriptor candidate; exact rule pending | MetalClaw | — |
| 141 | Provisional exclusion; unapproved | AncientPower | coupled or conditional status/stage transition |
| 143 | Provisional exclusion; unapproved | BellyDrum | coupled or conditional status/stage transition |
| 144 | Provisional exclusion; unapproved | PsychUp | coupled or conditional status/stage transition |
| 145 | Provisional exclusion; unapproved | MirrorCoat | remembered prior action or a timed move-use gate |
| 147 | Descriptor candidate; exact rule pending | Twister | — |
| 149 | Provisional exclusion; unapproved | FutureSight | remembered prior action or a timed move-use gate |
| 150 | Descriptor candidate; exact rule pending | Gust | — |
| 151 | Descriptor candidate; exact rule pending | Steamroller, Stomp | — |
| 154 | Provisional exclusion; unapproved | Teleport | move-triggered faint, switch, replacement, or escape |
| 157 | Descriptor candidate; exact rule pending | DefenseCurl | — |
| 159 | Provisional exclusion; unapproved | FakeOut | remembered prior action or a timed move-use gate |
| 160 | Provisional exclusion; unapproved | Uproar | remembered prior action or a timed move-use gate |
| 161 | Provisional exclusion; unapproved | Stockpile | persistent counter, duration, or end-turn resolution |
| 162 | Provisional exclusion; unapproved | SpitUp | persistent counter, duration, or end-turn resolution |
| 163 | Provisional exclusion; unapproved | Swallow | persistent counter, duration, or end-turn resolution |
| 165 | Provisional exclusion; unapproved | Hail | USUM field/side condition with duration |
| 169 | Provisional exclusion; unapproved | Memento | move-triggered faint, switch, replacement, or escape |
| 171 | Provisional exclusion; unapproved | FocusPunch | remembered prior action or a timed move-use gate |
| 175 | Provisional exclusion; unapproved | Charge | coupled or conditional status/stage transition |
| 178 | Provisional exclusion; unapproved | Switcheroo | held-item or target-PP transaction |
| 179 | Provisional exclusion; unapproved | RolePlay | mutable type/ability identity or its predicate |
| 182 | Provisional exclusion; unapproved | Ingrain | persistent counter, duration, or end-turn resolution |
| 183 | Descriptor candidate; exact rule pending | Superpower | — |
| 184 | Provisional exclusion; unapproved | MagicCoat | remembered prior action or a timed move-use gate |
| 186 | Provisional exclusion; unapproved | Avalanche, Revenge | remembered prior action or a timed move-use gate |
| 188 | Provisional exclusion; unapproved | Yawn | remembered prior action or a timed move-use gate |
| 190 | Provisional exclusion; unapproved | Endeavor | effect-specific damage formula, cap, or type override |
| 194 | Provisional exclusion; unapproved | Refresh | coupled or conditional status/stage transition |
| 197 | Provisional exclusion; unapproved | LowKick | effect-specific damage formula, cap, or type override |
| 199 | Descriptor candidate; exact rule pending | BraveBird, WoodHammer | — |
| 201 | Provisional exclusion; unapproved | BlazeKick | raised critical stage or special hit/protection rule |
| 202 | Provisional exclusion; unapproved | MudSport | USUM field/side condition with duration |
| 205 | Descriptor candidate; exact rule pending | LeafStorm | — |
| 206 | Provisional exclusion; unapproved | Tickle | coupled or conditional status/stage transition |
| 207 | Provisional exclusion; unapproved | CosmicPower | coupled or conditional status/stage transition |
| 208 | Descriptor candidate; exact rule pending | SkyUppercut | — |
| 209 | Descriptor candidate; exact rule pending | BulkUp | — |
| 211 | Provisional exclusion; unapproved | WaterSport | USUM field/side condition with duration |
| 212 | Descriptor candidate; exact rule pending | CalmMind | — |
| 213 | Descriptor candidate; exact rule pending | DragonDance | — |
| 214 | Provisional exclusion; unapproved | Camouflage | mutable type/ability identity or its predicate |
| 215 | Provisional exclusion; unapproved | Roost | coupled or conditional status/stage transition |
| 217 | Provisional exclusion; unapproved | MiracleEye | raised critical stage or special hit/protection rule |
| 218 | Provisional exclusion; unapproved | WakeUpSlap | remembered prior action or a timed move-use gate |
| 219 | Descriptor candidate; exact rule pending | HammerArm | — |
| 220 | Provisional exclusion; unapproved | GyroBall | effect-specific damage formula, cap, or type override |
| 221 | Provisional exclusion; unapproved | HealingWish | move-triggered faint, switch, replacement, or escape |
| 222 | Provisional exclusion; unapproved | Brine | effect-specific damage formula, cap, or type override |
| 223 | Provisional exclusion; unapproved | NaturalGift | held-item or target-PP transaction |
| 224 | Provisional exclusion; unapproved | Feint | raised critical stage or special hit/protection rule |
| 225 | Provisional exclusion; unapproved | Pluck | held-item or target-PP transaction |
| 227 | Provisional exclusion; unapproved | Acupressure | coupled or conditional status/stage transition |
| 230 | Descriptor candidate; exact rule pending | CloseCombat | — |
| 231 | Provisional exclusion; unapproved | Payback | remembered prior action or a timed move-use gate |
| 232 | Provisional exclusion; unapproved | Assurance | remembered prior action or a timed move-use gate |
| 234 | Provisional exclusion; unapproved | Fling | held-item or target-PP transaction |
| 236 | Provisional exclusion; unapproved | TrumpCard | effect-specific damage formula, cap, or type override |
| 238 | Provisional exclusion; unapproved | WringOut | effect-specific damage formula, cap, or type override |
| 240 | Provisional exclusion; unapproved | GastroAcid | mutable type/ability identity or its predicate |
| 242 | Provisional exclusion; unapproved | MeFirst | remembered prior action or a timed move-use gate |
| 243 | Provisional exclusion; unapproved | Copycat | remembered prior action or a timed move-use gate |
| 244 | Provisional exclusion; unapproved | PowerSwap | coupled or conditional status/stage transition |
| 245 | Provisional exclusion; unapproved | GuardSwap | coupled or conditional status/stage transition |
| 246 | Provisional exclusion; unapproved | Punishment | effect-specific damage formula, cap, or type override |
| 247 | Provisional exclusion; unapproved | LastResort | remembered prior action or a timed move-use gate |
| 248 | Provisional exclusion; unapproved | WorrySeed | mutable type/ability identity or its predicate |
| 249 | Provisional exclusion; unapproved | SuckerPunch | remembered prior action or a timed move-use gate |
| 252 | Provisional exclusion; unapproved | AquaRing | persistent counter, duration, or end-turn resolution |
| 253 | Provisional exclusion; unapproved | MagnetRise | mutable type/ability identity or its predicate |
| 254 | Provisional exclusion; unapproved | FlareBlitz | coupled or conditional status/stage transition |
| 256 | Provisional exclusion; unapproved | Dive | non-Fly two-turn phase and reachability |
| 257 | Provisional exclusion; unapproved | Dig | non-Fly two-turn phase and reachability |
| 261 | Descriptor candidate; exact rule pending | Blizzard | — |
| 262 | Provisional exclusion; unapproved | Whirlpool | persistent counter, duration, or end-turn resolution |
| 264 | Provisional exclusion; unapproved | Bounce | persistent counter, duration, or end-turn resolution |
| 266 | Provisional exclusion; unapproved | Captivate | conditional multi-battler or ally/other target selection |
| 274 | Descriptor candidate; exact rule pending | FireFang | — |
| 275 | Descriptor candidate; exact rule pending | IceFang | — |
| 276 | Descriptor candidate; exact rule pending | ThunderFang | — |
| 277 | Descriptor candidate; exact rule pending | ChargeBeam | — |
| 279 | Provisional exclusion; unapproved | WideGuard | USUM field/side condition with duration |
| 283 | Provisional exclusion; unapproved | Psyshock, Psystrike | effect-specific damage formula, cap, or type override |
| 286 | Provisional exclusion; unapproved | Telekinesis | remembered prior action or a timed move-use gate |
| 288 | Provisional exclusion; unapproved | SmackDown | mutable type/ability identity or its predicate |
| 289 | Descriptor candidate; exact rule pending | StormThrow | — |
| 290 | Provisional exclusion; unapproved | FlameBurst | conditional multi-battler or ally/other target selection |
| 292 | Provisional exclusion; unapproved | HeavySlam | effect-specific damage formula, cap, or type override |
| 293 | Provisional exclusion; unapproved | Synchronoise | conditional multi-battler or ally/other target selection |
| 294 | Provisional exclusion; unapproved | ElectroBall | effect-specific damage formula, cap, or type override |
| 295 | Provisional exclusion; unapproved | Soak | mutable type/ability identity or its predicate |
| 296 | Descriptor candidate; exact rule pending | FlameCharge | — |
| 297 | Descriptor candidate; exact rule pending | AcidSpray | — |
| 304 | Provisional exclusion; unapproved | ChipAway | effect-specific damage formula, cap, or type override |
| 305 | Provisional exclusion; unapproved | ClearSmog | coupled or conditional status/stage transition |
| 307 | Provisional exclusion; unapproved | QuickGuard | USUM field/side condition with duration |
| 309 | Descriptor candidate; exact rule pending | ShellSmash | — |
| 310 | Provisional exclusion; unapproved | HealPulse | conditional multi-battler or ally/other target selection |
| 311 | Provisional exclusion; unapproved | Hex | effect-specific damage formula, cap, or type override |
| 312 | Provisional exclusion; unapproved | SkyDrop | conditional multi-battler or ally/other target selection |
| 314 | Provisional exclusion; unapproved | CircleThrow, DragonTail | move-triggered faint, switch, replacement, or escape |
| 317 | Provisional exclusion; unapproved | Growth | coupled or conditional status/stage transition |
| 318 | Provisional exclusion; unapproved | Acrobatics | effect-specific damage formula, cap, or type override |
| 319 | Provisional exclusion; unapproved | ReflectType | mutable type/ability identity or its predicate |
| 320 | Provisional exclusion; unapproved | Retaliate | remembered prior action or a timed move-use gate |
| 321 | Provisional exclusion; unapproved | FinalGambit | effect-specific damage formula, cap, or type override |
| 324 | Provisional exclusion; unapproved | Bestow | held-item or target-PP transaction |
| 328 | Descriptor candidate; exact rule pending | WorkUp | — |
| 334 | Descriptor candidate; exact rule pending | Hurricane | — |
| 339 | Provisional exclusion; unapproved | Belch | held-item or target-PP transaction |
| 340 | Provisional exclusion; unapproved | Rototiller | conditional multi-battler or ally/other target selection |
| 349 | Descriptor candidate; exact rule pending | DrainingKiss | — |
| 364 | Provisional exclusion; unapproved | VenomDrench | coupled or conditional status/stage transition |
| 365 | Descriptor candidate; exact rule pending | BabyDollEyes | — |
| 367 | Provisional exclusion; unapproved | MagneticFlux | mutable type/ability identity or its predicate |
| 380 | Provisional exclusion; unapproved | FreezeDry | effect-specific damage formula, cap, or type override |
| 389 | Provisional exclusion; unapproved | Spotlight | conditional multi-battler or ally/other target selection |
| 391 | Provisional exclusion; unapproved | LaserFocus | remembered prior action or a timed move-use gate |
| 398 | Provisional exclusion; unapproved | BurnUp | mutable type/ability identity or its predicate |
| 409 | Provisional exclusion; unapproved | StompingTantrum | remembered prior action or a timed move-use gate |

## Accounting

Exactly **14 Batch 4 + 129 descriptor candidates + 161 provisional exclusion candidates = 304** distinct IDs; the effect groups are disjoint. Batch 4 itself proposes no new exclusion. If its 14 moves are implemented and accepted, 291 IDs will remain undefined in range, including approved Ally Switch, and 290 will remain undefined and unexcluded. Until then, the live counts remain 305 and 304 respectively. A provisional exclusion is never counted as approved coverage. Part 2 remains incomplete.
