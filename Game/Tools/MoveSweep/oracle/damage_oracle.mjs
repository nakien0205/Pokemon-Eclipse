// Damage oracle for the move interaction sweep.
//
// Reads plan.json from move_sweep_plan.py and writes oracle.json: for every formula-damage
// case, the damage range @smogon/calc predicts with this project's catalog values (base stats,
// types, move power/type/category) as overrides, so the oracle checks the engine's rules, not
// Showdown's data.
//
// The engine keeps Gen IX rules for mechanics it already had and authors new content from
// Gen VII facts (in the catalog), so the calculator runs Gen IX mechanics by default.
//
// Usage: node damage_oracle.mjs [plan.json] [oracle.json] [--gen N]

import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {calculate, Field, Generations, Move, Pokemon} from '@smogon/calc';

const here = path.dirname(fileURLToPath(import.meta.url));
const repo = path.resolve(here, '..', '..', '..', '..');
const source = path.join(repo, 'Game', 'SourceData', 'Battle', 'Initial');
const args = process.argv.slice(2);
const genFlag = args.indexOf('--gen');
const genNumber = genFlag >= 0 ? Number(args.splice(genFlag, 2)[1]) : 9;
const planPath = args[0] ?? path.join(here, '..', 'out', 'plan.json');
const outPath = args[1] ?? path.join(here, '..', 'out', 'oracle.json');
const gen = Generations.get(genNumber);

const readRows = name => JSON.parse(fs.readFileSync(path.join(source, name), 'utf8'));
const species = new Map(readRows('species_forms.json').map(row => [row.Name, row]));
const moves = new Map(readRows('moves.json').map(row => [row.Name, row]));

const toID = text => text.toLowerCase().replace(/[^a-z0-9]/g, '');
const local = id => id.split('.')[1];
const STAT = {Attack: 'atk', Defense: 'def', SpecialAttack: 'spa', SpecialDefense: 'spd', Speed: 'spe'};
const STATUS = {'Condition.Burn': 'brn', 'Condition.Paralysis': 'par', 'Condition.Poison': 'psn',
  'Condition.Toxic': 'tox', 'Condition.Sleep': 'slp', 'Condition.Freeze': 'frz'};
const WEATHER = {'Condition.Sun': 'Sun', 'Condition.Rain': 'Rain', 'Condition.Sandstorm': 'Sand',
  'Condition.Snow': 'Snow'};
const TERRAIN = {'Condition.GrassyTerrain': 'Grassy', 'Condition.ElectricTerrain': 'Electric',
  'Condition.PsychicTerrain': 'Psychic', 'Condition.MistyTerrain': 'Misty'};
// Gen IX: these abilities ignore Intimidate.
const INTIMIDATE_IMMUNE = new Set(['ClearBody', 'HyperCutter', 'InnerFocus', 'Oblivious', 'OwnTempo', 'Scrappy']);

function named(table, id) {
  const entry = id ? table.get(toID(local(id))) : undefined;
  if (id && !entry) throw new Error(`@smogon/calc has no entry for ${id}`);
  return entry?.name;
}

function boosts(stages = {}) {
  return Object.fromEntries(Object.entries(stages).map(([stat, value]) => [STAT[stat], value]));
}

function makePokemon(side, extra) {
  const row = species.get(side.species);
  if (!row) throw new Error(`Unknown catalog species ${side.species}`);
  const options = {
    level: 50, nature: 'Hardy',
    ivs: {hp: 31, atk: 31, def: 31, spa: 31, spd: 31, spe: 31},
    evs: {hp: 0, atk: 0, def: 0, spa: 0, spd: 0, spe: 0},
    ability: named(gen.abilities, side.ability),
    overrides: {
      types: [row.PrimaryType, row.SecondaryType].filter(t => t && t !== 'None'),
      baseStats: {hp: row.BaseHP, atk: row.BaseAttack, def: row.BaseDefense,
        spa: row.BaseSpecialAttack, spd: row.BaseSpecialDefense, spe: row.BaseSpeed},
    },
    ...extra,
  };
  return new Pokemon(gen, named(gen.species, side.species), options);
}

function makeMove(moveId, setup) {
  const row = moves.get(moveId);
  return new Move(gen, named(gen.moves, moveId), {
    isCrit: Boolean(setup.critical),
    overrides: {basePower: row.Power, type: row.Type, category: row.Category},
  });
}

function rollRange(damage) {
  const rolls = Array.isArray(damage) ? damage.flat() : [damage];
  return {min: Math.min(...rolls), max: Math.max(...rolls), rolls};
}

function evaluate(moveId, item) {
  const setup = item.setup;
  const attackerStages = {...(setup.attacker_stages ?? {})};
  if (local(item.defender.ability) === 'Intimidate' && !INTIMIDATE_IMMUNE.has(local(item.attacker.ability))) {
    attackerStages.Attack = (attackerStages.Attack ?? 0) - 1;
  }
  const attackerOptions = {
    boosts: boosts(attackerStages),
    item: named(gen.items, setup.attacker_item),
    status: STATUS[setup.attacker_status] ?? '',
  };
  let attacker = makePokemon(item.attacker, attackerOptions);
  if (setup.attacker_hp === '1/3') {
    attacker = makePokemon(item.attacker, {...attackerOptions, curHP: Math.floor(attacker.maxHP() / 3)});
  }
  const defender = makePokemon(item.defender, {
    boosts: boosts(setup.defender_stages),
    item: named(gen.items, setup.defender_item),
  });
  const field = new Field({
    gameType: setup.format === 'Double' ? 'Doubles' : 'Singles',
    weather: WEATHER[setup.weather],
    terrain: TERRAIN[setup.terrain],
    defenderSide: {isReflect: setup.defender_side === 'Condition.Reflect',
      isLightScreen: setup.defender_side === 'Condition.LightScreen'},
  });
  const result = calculate(gen, attacker, defender, makeMove(moveId, setup), field);
  return {...rollRange(result.damage), defender_max_hp: defender.maxHP(), attacker_max_hp: attacker.maxHP()};
}

const FORMULA_CHECKS = new Set(['damage', 'immune', 'survives_at_1', 'no_critical']);
const plans = JSON.parse(fs.readFileSync(planPath, 'utf8')).plans;
const results = {};
let computed = 0;
for (const plan of plans) {
  const row = moves.get(plan.move);
  const formula = row.Category !== 'Status' && row.Effects.some(e => e.Kind === 'Damage')
    && !row.Effects.some(e => e.Kind === 'MultiHit'
      || e.Flags.some(f => ['FixedDamageAmount', 'UserLevelDamage', 'TargetCurrentHPFractionDamage',
        'OneHitKnockOut'].includes(f)));
  for (const item of plan.cases) {
    if (!formula || !FORMULA_CHECKS.has(item.check)) continue;
    try {
      results[item.id] = evaluate(plan.move, item);
      computed += 1;
    } catch (error) {
      results[item.id] = {error: String(error.message ?? error)};
    }
  }
}
fs.mkdirSync(path.dirname(outPath), {recursive: true});
fs.writeFileSync(outPath, JSON.stringify({generation: genNumber, results}, null, 2));
const errors = Object.values(results).filter(r => r.error).length;
console.log(`Oracle: ${computed} damage ranges, ${errors} errors (Gen ${genNumber}) -> ${outPath}`);
