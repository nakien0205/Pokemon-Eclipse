# Choosing families for a new move

When a move is defined in `Game/SourceData/Battle/Initial/moves.json`, give it
one VFX family and one camera family, then add its row to that camera
family's file in `../families/`.

## Rules

Apply the first rule that fits:

1. **Signature:** a Pokemon's own showcase move (for example, Origin Pulse)
   uses the Signature camera with an authored shot list.
2. **Two-turn:** a move with a charge turn (`Charge` or `SemiInvulnerability`
   effect) uses the Charge camera on turn 1, then its attack family.
3. **Self:** a move that targets only the user (`TargetClass` `Self`) uses
   Self aura, Heal (restores HP), or Barrier (blocks or protects) with the
   Self camera.
4. **Field or side:** `Field` targets use Field. `UserSide` and `OpponentSide`
   targets use Side.
5. **Status on the target:** a Status-category move that applies a condition or
   a block uses Status; one that only lowers stats uses Debuff.
6. **Fangs:** a bite or fang move uses Fang with the Bite camera.
7. **Contact attack:** a body, fist, foot, or head hit uses Strike; a claw,
   blade, wing, horn, beak, or stinger uses Cut; a wrap or whip uses Bind.
   All three use the Contact camera.
8. **Ranged attack:** a continuous ray uses Beam; a spray or breath Stream;
   rings or sound Pulse; one projectile Orb; many projectiles Volley; lightning
   Bolt; an effect forming on the target On-target; one rising or falling onto
   the target Erupt; HP drawn back to the user Drain. All use the Ranged camera.
9. **Whole field:** a move that shakes the whole field uses Quake.

The Notes column says what changes inside the family: multi-hit (the first hit
plays in full; later hits replay the impact), a type burst at impact, recoil,
item cues, switching out, and spread moves (single battles show only the one
target).

## VFX family to camera family

| Camera family | VFX families |
| --- | --- |
| Ranged | Beam, Stream, Pulse, Orb, Volley, Bolt, On-target, Erupt, Drain (reversed) |
| Bite | Fang |
| Contact | Strike, Cut, Bind |
| Self | Self aura, Heal, Barrier |
| Status | Status |
| Debuff | Debuff |
| Field | Field |
| Side | Side |
| Quake | Quake |
| Charge | Any attack family with a charge turn |
| Signature | Signature |
| Quick | Utility (where no other family fits) |
