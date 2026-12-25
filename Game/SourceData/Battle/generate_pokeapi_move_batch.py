"""Generate candidate move rows from pinned PokeAPI Gen VII (USUM) CSVs.

Usage: python -I generate_pokeapi_move_batch.py <pokeapi_csv_dir> <out.json> <identifier> [...]

<pokeapi_csv_dir> holds CSVs from PokeAPI commit 575291cdb197a7e3a320297be276c9de4ef8401a
(data/v2/csv): moves, move_meta, move_meta_stat_changes, move_flags, move_flag_map,
move_changelog, move_flavor_text, move_names. Identifiers are PokeAPI slugs such as
"shadow-ball". The output lists generated rows, presentations, hashes, and the moves
it skipped (field targets, target multi-stat secondaries, unsupported ailments). It maps only
families the runtime already supports: Damage, secondary ApplyCondition (flinch included)
and ModifyStatStage, Drain 1/2 and 3/4, Recoil 1/4 and 1/3, certain partial trapping
(Wrap shape), the ThawsUser flag, single-target status or self stat moves,
all-opponent (FixedOpponentSpreadSet) and all-adjacent (FixedSpreadSet) spread moves whose
secondaries roll per target, the HighCriticalRatio (crit_rate 1) and AlwaysCritical
(crit_rate 6) flags, the UserFaintsOnUse flag (effect 8, Self-Destruct and Explosion), and
random-opponent rampage moves (target 8, effect 28) as RandomLegalOpponent with RampageLock.
A damaging move that may raise several of the user's stats rolls once: every stat after the
first carries SharesPreviousChance. POWER_RULES maps an effect ID to the move's PowerRule;
rules that compute the whole power have no PokeAPI power and author Power 0. USE_RULES maps an
effect ID to the move's UseRule. Crash damage (Jump Kick) is added as a Recoil effect with
OnMoveFailure. Counter and Mirror Coat (RETURN_EFFECTS) give back twice the damage the user took;
their target is found when they are used, so they are RandomLegalOpponent moves without power.
DIRECT_EFFECTS maps an effect ID to the Damage flag that replaces the damage formula, HIT_FAINT_EFFECTS
adds UserFaintsOnHit, ITEM_EFFECTS adds a held-item change, SOLE_EFFECTS builds a self move with one
effect, and CHARGE_STAGE_EFFECT is Skull Bash (its stat change runs on the charging turn).
Review every row before appending it to Initial/*.json; multi-hit, direct-damage, and
move-specific flags still need hand mapping (see the Batch 9, 10, and 13 provenance).
"""
import collections
import csv
import hashlib
import json
import sys

if len(sys.argv) < 4:
    raise SystemExit(__doc__)
P, OUT = sys.argv[1], sys.argv[2]


def rows(n):
    return list(csv.DictReader(open(f"{P}/{n}.csv", encoding='utf-8')))


TYPES = {1: 'Normal', 2: 'Fighting', 3: 'Flying', 4: 'Poison', 5: 'Ground', 6: 'Rock', 7: 'Bug', 8: 'Ghost',
         9: 'Steel', 10: 'Fire', 11: 'Water', 12: 'Grass', 13: 'Electric', 14: 'Psychic', 15: 'Ice',
         16: 'Dragon', 17: 'Dark', 18: 'Fairy'}
STATS = {2: 'Attack', 3: 'Defense', 4: 'SpecialAttack', 5: 'SpecialDefense', 6: 'Speed', 7: 'Accuracy', 8: 'Evasion'}
AILMENT = {'1': 'Condition.Paralysis', '2': 'Condition.Sleep', '4': 'Condition.Burn', '5': 'Condition.Poison',
           '6': 'Condition.Confusion', '3': 'Condition.Freeze'}
TRAP_AILMENT = '8'
DRAIN = {50: (1, 2), 75: (3, 4)}
RECOIL = {-25: (1, 4), -33: (1, 3)}
SELF_KO_EFFECT = '8'  # Self-Destruct and Explosion: the user faints.
RAMPAGE_EFFECT = '28'  # Outrage, Thrash, Petal Dance: 2-3 locked turns, then confusion.
WAKE_UP_SLAP_EFFECT = '218'  # Double power against a sleeping target, which then wakes up.
POWER_RULES = {'100': 'UserMissingHP', '127': 'RandomMagnitude', WAKE_UP_SLAP_EFFECT: 'DoubleIfTargetAsleep', '220': 'SlowerUser',
               '186': 'DoubleIfDamagedByTargetThisTurn', '222': 'DoubleIfTargetAtHalfHPOrLess',
               '231': 'DoubleIfTargetAlreadyActed', '232': 'DoubleIfTargetDamagedThisTurn',
               '238': 'TargetRemainingHP', '246': 'TargetRaisedStages',
               '284': 'DoubleIfTargetPoisoned', '294': 'FasterUser', '306': 'UserRaisedStages',
               '311': 'DoubleIfTargetHasMajorStatus', '318': 'DoubleIfUserHasNoItem',
               '320': 'DoubleIfPartyMemberFaintedLastTurn', '409': 'DoubleIfLastMoveFailed',
               '118': 'RolloutHits', '120': 'ConsecutiveHits', '129': 'DoubleIfTargetSwitchingOut'}
USE_RULES = {'159': 'FirstActionOnField', '171': 'UserNotHitThisTurn', '249': 'TargetReadyingAttack'}
RETURN_EFFECTS = {'90': 'ReturnsPhysicalDamage', '145': 'ReturnsSpecialDamage'}
CRASH_EFFECT = '46'  # Jump Kick and High Jump Kick: half the maximum HP when the move hits nobody.
DIRECT_EFFECTS = {'89': 'RandomUserLevelDamage', '190': 'HPDifferenceDamage', '321': 'UserCurrentHPDamage'}
HIT_FAINT_EFFECTS = {'169', '321'}  # Memento and Final Gambit: the user faints only when the move hits.
ITEM_EFFECTS = {'106': 'TransferCurrent', '178': 'ExchangeCurrent'}  # Thief and Trick.
SOLE_EFFECTS = {'86': 'NoEffect', '154': 'EndWildBattle'}  # Splash and Teleport.
CHARGE_STAGE_EFFECT = '146'  # Skull Bash: charges, raising Defense at once, then hits.
CANDIDATES = sys.argv[3:]

moves = {r['identifier']: r for r in rows('moves')}
meta = {r['move_id']: r for r in rows('move_meta')}
stat_changes = collections.defaultdict(list)
for r in rows('move_meta_stat_changes'):
    stat_changes[r['move_id']].append((int(r['stat_id']), int(r['change'])))
flagname = {r['id']: r['identifier'] for r in rows('move_flags')}
fmap = collections.defaultdict(set)
for r in rows('move_flag_map'):
    fmap[r['move_id']].add(flagname[r['move_flag_id']])
chg = collections.defaultdict(list)
for r in rows('move_changelog'):
    if int(r['changed_in_version_group_id']) > 18:
        chg[r['move_id']].append(r)


def g7(m, f):
    for r in sorted(chg[m['id']], key=lambda r: int(r['changed_in_version_group_id'])):
        if r.get(f):
            return r[f]
    return m[f]


flavor = {r['move_id']: r['flavor_text'] for r in rows('move_flavor_text')
          if r['version_group_id'] == '18' and r['language_id'] == '9'}
names = {r['move_id']: r['name'] for r in rows('move_names') if r['local_language_id'] == '9'}


def camel(i):
    return 'Move.' + ''.join(w.capitalize() for w in i.split('-'))


def d(order, kind, target='ResolvedTarget', condition='None', stat='None', chance=1, den=1, num=0, mden=1, flags=(),
      operation='None'):
    return {"Order": order, "Kind": kind, "Target": target, "ConditionId": condition, "ItemId": "None",
            "HeldItemOperation": operation, "Stat": stat, "ChanceNumerator": chance, "ChanceDenominator": den,
            "MagnitudeNumerator": num, "MagnitudeDenominator": mden, "MinimumCount": 0, "MaximumCount": 0,
            "DurationTurns": 0, "LayerCount": 0, "Flags": list(flags)}


out, skipped = [], {}
for ident in CANDIDATES:
    m = moves[ident]
    mm = meta[m['id']]
    flags_src = fmap[m['id']]
    target = g7(m, 'target_id')
    damaging = m['damage_class_id'] in ('2', '3')
    stats = stat_changes[m['id']]
    spread = target in ('11', '9') and (damaging or target == '11')
    return_flag = RETURN_EFFECTS.get(g7(m, 'effect_id'))
    direct_flag = return_flag or DIRECT_EFFECTS.get(g7(m, 'effect_id'))
    charge_stage = g7(m, 'effect_id') == CHARGE_STAGE_EFFECT
    random_target = (target == '8' and damaging) or return_flag is not None
    if target not in ('10', '7') and not spread and not random_target:
        skipped[ident] = f'target {target} (field or unsupported spread)'
        continue
    if spread and int(mm['drain']) != 0:
        skipped[ident] = 'spread drain or recoil'
        continue
    hit = 'AllResolvedTargets' if spread else 'ResolvedTarget'
    if mm['crit_rate'] not in ('0', '1', '6'):
        skipped[ident] = f"critical rate {mm['crit_rate']}"
        continue
    if len(stats) > 2 and damaging and mm['meta_category_id'] != '7':
        skipped[ident] = 'multi-stat target secondary rolls once for all stats'
        continue
    flags = ['MakesContact'] if 'contact' in flags_src else []
    if 'protect' in flags_src:
        flags.append('BlockedByProtect')
    if 'sound' in flags_src or 'authentic' in flags_src:
        flags.append('BypassesSubstitute')
    if 'sound' in flags_src:
        flags.append('Sound')
    if 'punch' in flags_src:
        flags.append('Punch')
    if 'powder' in flags_src:
        flags.append('Powder')
    if 'defrost' in flags_src:
        flags.append('ThawsUser')
    if g7(m, 'effect_id') == SELF_KO_EFFECT:
        flags.append('UserFaintsOnUse')
    if g7(m, 'effect_id') in HIT_FAINT_EFFECTS:
        flags.append('UserFaintsOnHit')
    if g7(m, 'effect_id') == RAMPAGE_EFFECT:
        flags.append('RampageLock')
    if mm['crit_rate'] == '1':
        flags.append('HighCriticalRatio')
    elif mm['crit_rate'] == '6':
        flags.append('AlwaysCritical')
    effects = []
    order = 0
    if damaging:
        if charge_stage:
            effects.append(d(order, 'Charge', 'User', condition='Condition.Charging'))
            order += 1
            # PokeAPI names the Defense raise only in the effect text.
            effects.append(d(order, 'ModifyStatStage', 'User', stat='Defense', num=1, flags=['OnChargeTurn']))
            order += 1
        effects.append(d(order, 'Damage', hit, num=2 if return_flag else 0,
                         flags=[direct_flag] if direct_flag else []))
        order += 1
        drain = int(mm['drain'])
        if drain > 0:
            num, mden = DRAIN[drain]
            effects.append(d(order, 'Drain', 'User', num=num, mden=mden, flags=['MinimumOne']))
            order += 1
        elif drain < 0:
            num, mden = RECOIL[drain]
            effects.append(d(order, 'Recoil', 'User', num=num, mden=mden, flags=['UsesActualDamage', 'MinimumOne']))
            order += 1
        if g7(m, 'effect_id') == CRASH_EFFECT:
            effects.append(d(order, 'Recoil', 'User', num=1, mden=2, flags=['OnMoveFailure']))
            order += 1
        if mm['meta_ailment_id'] == TRAP_AILMENT:
            # Binding moves trap certainly (Wrap shape); PokeAPI stores no chance for them.
            effects.append(d(order, 'ApplyCondition', hit, condition='Condition.PartialTrap'))
            order += 1
        elif AILMENT.get(mm['meta_ailment_id']):
            cond = 'Condition.Toxic' if ident == 'poison-fang' else AILMENT[mm['meta_ailment_id']]
            effects.append(d(order, 'ApplyCondition', hit, condition=cond, chance=int(mm['ailment_chance']), den=100))
            order += 1
        elif mm['meta_ailment_id'] != '0':
            skipped[ident] = 'unsupported ailment'
            continue
        if int(mm['flinch_chance']) != 0:
            effects.append(d(order, 'ApplyCondition', hit, condition='Condition.Flinch',
                             chance=int(mm['flinch_chance']), den=100))
            order += 1
        self_target = int(mm['meta_category_id']) == 7 or ident == 'close-combat'
        for index, (stat, change) in enumerate(stats):
            if ident == 'close-combat':
                # The user's own drop is a certain cost, not a secondary effect.
                effects.append(d(order, 'ModifyStatStage', 'User', stat=STATS[stat], num=change))
            else:
                effects.append(d(order, 'ModifyStatStage', 'User' if self_target else hit,
                                 stat=STATS[stat], chance=int(mm['stat_chance']), den=100, num=change,
                                 flags=['SharesPreviousChance'] if self_target and index else []))
            order += 1
        if g7(m, 'effect_id') == WAKE_UP_SLAP_EFFECT:
            effects.append(d(order, 'RemoveCondition', hit, condition='Condition.Sleep', flags=['OptionalIfAbsent']))
            order += 1
    elif g7(m, 'effect_id') in SOLE_EFFECTS:
        effects.append(d(order, SOLE_EFFECTS[g7(m, 'effect_id')], 'User'))
    else:
        if target == '7':
            for stat, change in stats:
                effects.append(d(order, 'ModifyStatStage', 'User', stat=STATS[stat], num=change))
                order += 1
        elif AILMENT.get(mm['meta_ailment_id']):
            effects.append(d(order, 'ApplyCondition', hit, condition=AILMENT[mm['meta_ailment_id']]))
        else:
            for stat, change in stats:
                effects.append(d(order, 'ModifyStatStage', hit, stat=STATS[stat], num=change))
                order += 1
    if g7(m, 'effect_id') in ITEM_EFFECTS:
        effects.append(d(order, 'ChangeItem', hit, operation=ITEM_EFFECTS[g7(m, 'effect_id')]))
    acc = g7(m, 'accuracy')
    self_move = target == '7'
    power_rule = POWER_RULES.get(g7(m, 'effect_id'))
    use_rule = USE_RULES.get(g7(m, 'effect_id'))
    row = {"Name": camel(ident), "Type": TYPES[int(g7(m, 'type_id'))],
           "Category": {'1': 'Status', '2': 'Physical', '3': 'Special'}[m['damage_class_id']],
           "Power": int(g7(m, 'power') or (0 if power_rule or direct_flag else '')) if damaging else 0,
           **({"PowerRule": power_rule} if power_rule else {}),
           **({"UseRule": use_rule} if use_rule else {}),
           "bAlwaysHits": self_move or acc == '', "Accuracy": 0 if (self_move or acc == '') else int(acc),
           "bUsesPP": True, "BasePP": int(g7(m, 'pp')), "bAllowsPPBoosts": True,
           "Priority": int(g7(m, 'priority')),
           "TargetClass": "Self" if self_move else (
               {'11': 'FixedOpponentSpreadSet', '9': 'FixedSpreadSet'}[target] if spread
               else "RandomLegalOpponent" if random_target else "SelectedOpponent"),
           "Flags": flags, "Effects": effects}
    text = flavor[m['id']].replace('­', '').replace('\n', '\r\n')
    pres = {"Name": row["Name"], "DisplayName": names[m['id']], "ShortDescription": text}
    out.append({"row": row, "presentation": pres, "pokeapi_move_id": int(m['id']),
                "pokeapi_effect_id": int(g7(m, 'effect_id')), "pokeapi_flags": sorted(flags_src),
                "row_sha256": hashlib.sha256(json.dumps(row, sort_keys=True, separators=(',', ':')).encode()).hexdigest(),
                "description_sha256": hashlib.sha256(text.encode('utf-8')).hexdigest()})
json.dump({"moves": out, "skipped": skipped}, open(OUT, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
print(len(out), 'skipped', skipped)
for o in out:
    r = o['row']
    print(r['Name'], '|', o['presentation']['DisplayName'], r['Type'], r['Category'], r['Power'], r.get('PowerRule', ''), r['Accuracy'],
          r['BasePP'], r['Priority'], r['Flags'],
          [(e['Kind'], e['Target'], e['ConditionId'], e['Stat'], e['ChanceNumerator'], e['ChanceDenominator'],
            e['MagnitudeNumerator'], e['MagnitudeDenominator']) for e in r['Effects']])
