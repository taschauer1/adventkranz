// Writes the per-filament values of a Bambu Studio system filament profile (inheritance resolved) as an extra
// filament for make-3mf.mjs, e.g. the transparent PETG for the flames:
//
//   node cad/bambu/extract-filament.mjs "Bambu PETG Translucent @BBL A1" cad/bambu/petg_translucent_a1.json
//
// Needs an installed Bambu Studio (profiles under resources/profiles/BBL/filament, path via --profiles). Only for
// regenerating the JSON after a Bambu Studio update; make-3mf.mjs itself only reads the JSON.
// Keys the profile does not have (nozzle/AMS mapping, colour, self index) are left to make-3mf.mjs.

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const [name, out] = process.argv.slice(2).filter((a, i, all) => !a.startsWith('--') && all[i - 1] !== '--profiles');
if (!name || !out) throw new Error('usage: extract-filament.mjs "<profile name>" <out.json> [--profiles <dir>]');
const pi = process.argv.indexOf('--profiles');
const dir = pi >= 0 ? process.argv[pi + 1] : 'C:/Program Files/Bambu Studio/resources/profiles/BBL/filament';

const byName = new Map();
for (const f of fs.readdirSync(dir, { recursive: true })) {
  if (!String(f).endsWith('.json')) continue;
  const j = JSON.parse(fs.readFileSync(path.join(dir, String(f)), 'utf8'));
  if (j.name) byName.set(j.name, j);
}
function resolve(n) {
  const j = byName.get(n);
  if (!j) throw new Error(`no filament profile "${n}" in ${dir}`);
  return { ...(j.inherits ? resolve(j.inherits) : {}), ...j };
}
const profile = resolve(name);

// Only keys that the project settings hold per filament (4 filaments: length 4, drying tables 16 or 32).
const settings = JSON.parse(fs.readFileSync(path.join(here, 'a1_project_settings.json'), 'utf8'));
const values = {};
for (const [k, v] of Object.entries(settings)) {
  if (!Array.isArray(v) || !(k in profile)) continue;
  const p = Array.isArray(profile[k]) ? profile[k] : [profile[k]];
  if (v.length === 4 && p.length === 1) values[k] = p;
  else if (v.length === 4 * p.length) values[k] = p;
}
values.filament_settings_id = [name];
values.filament_ids = [String(profile.filament_id)];
fs.writeFileSync(out, JSON.stringify({ name, values }, null, 2) + '\n');
console.log(`${out}: ${Object.keys(values).length} keys`);
