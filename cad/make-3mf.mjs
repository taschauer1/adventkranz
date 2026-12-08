// Builds a Bambu Studio project (cad/adventkranz.3mf) from the exported STLs: fourteen plates, every part already
// assigned to its AMS slot, the wipe tower placed per plate where it hits nothing.
//
//   node cad/make-3mf.mjs        (run cad/export.sh first)
//   node cad/make-3mf.mjs --settings other_project_settings.json --out other.3mf
//
// Printer/process/filament settings come from bambu/a1_project_settings.json (Bambu Lab A1, 0.4 nozzle,
// 0.12 mm Fine, four PLA filaments; taken from a project saved by Bambu Studio 2.09). The script appends a fifth
// filament, transparent PETG for the flames, from bambu/petg_translucent_a1.json (see bambu/extract-filament.mjs),
// and sets the filament colours and the wipe tower position per plate - Bambu Studio keeps the tower only in these settings,
// there is no per-plate key in model_settings.config. Without the tower position the default (x 15, y 220)
// sticks out of the bed with four colours.
//
// AMS slots: 1 graphite, 2 white, 3 red, 4 green; filament 5 (transparent PETG) is only used on its own plate, so it
// can go into any slot for that print. Format follows projects saved by Bambu Studio 2.09
// (3D/3dmodel.model with components, meshes in 3D/Objects/, parts/plates in Metadata/model_settings.config).

import crypto from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import zlib from 'node:zlib';

const here = path.dirname(fileURLToPath(import.meta.url));
const stlDir = path.join(here, 'stl');
function option(name) {
  const i = process.argv.indexOf(name);
  return i >= 0 ? process.argv[i + 1] : undefined;
}
const output = path.resolve(option('--out') ?? path.join(here, 'adventkranz.3mf'));
const projectSettings = path.resolve(option('--settings') ?? path.join(here, 'bambu', 'a1_project_settings.json'));

const GRAPHITE = 1, WHITE = 2, RED = 3, GREEN = 4, CLEAR = 5;
const COLOURS = ['#3A3D42', '#FFFFFF', '#C62828', '#2E7D32', '#DDEEF2'];  // filaments 1..5
const extraFilament = JSON.parse(fs.readFileSync(path.join(here, 'bambu', 'petg_translucent_a1.json'), 'utf8'));
const BED = 256;                 // Bambu Lab A1 / P1 / X1
const PLATE_STRIDE = BED * 1.2;  // distance between plates in Bambu Studio: one bed plus 1/5 bed width gap

// tower: lower-left corner of the wipe tower in plate coordinates (0..256).
// objects: [object name, position relative to the plate centre (mm), parts: [stl, slot, part name]]
const plates = [
  {
    name: 'Kranz',
    tower: [108, 105],  // in the middle of the ring (110 mm free)
    objects: [
      ['Adventkranz', [0, 0], [
        ['wreath_plate', GRAPHITE, 'Basis'],
        ['wreath_white', WHITE, 'main, Sockel, Schrift'],
        ['wreath_red', RED, 'Branches rot'],
        ['wreath_green', GREEN, 'Branches gruen'],
      ]],
      // graphite like the base and lower than it, so it adds no filament change; in the bottom left corner,
      // outside the ring (origin of the lid is its corner)
      ['Deckel Elektronikfach', [-122, -122], [['pocket_lid', GRAPHITE, 'Deckel']]],
    ],
  },
  candlePlate(false),
  {
    name: 'Schneeflocken & Geschenke',
    tower: [200, 15],   // bottom right, below the right column
    objects: [
      ['hex', 'Schneeflocke 0x2744'], ['code', 'Schneeflocke {*}'], ['git', 'Schneeflocke git'],
    ].flatMap(([v, name], col) => [40, -40].map((dy, row) => [`${name} ${row + 1}`, [-70 + 70 * col, dy], [
      [`snowflake_${v}_body`, WHITE, 'Flocke'],
      [`snowflake_${v}_red`, RED, 'rot'],
      ...(v === 'hex' ? [] : [[`snowflake_${v}_green`, GREEN, 'gruen']]),
    ]])).concat(
      // keycap gift bases in white like the flakes, so they add no filament changes; row along the top edge
      [0, 1, 2, 3, 4, 5].map((i) => [`Geschenk-Sockel ${i + 1}`, [-75 + 30 * i, 95], [['keycap_gift', WHITE, 'Sockel']]]),
    ),
  },
  {
    name: 'Reisig-Ring',
    tower: [108, 105],  // one colour, so no tower is printed; the middle is free anyway
    objects: [
      ['Reisig-Ring', [0, 0], [['greenery', GREEN, 'Ring']]],
      ['Schleifen-Lehre', [0, 0], [['bow_jig', GREEN, 'Lehre']]],   // fits inside the ring
      ['Lametta-Wickeldorn', [0, -68], [['lametta_mandrel', GREEN, 'Dorn']]],
    ],
  },
  candlePlate(true),     // alternative to plate 2: print one of the two
  ornamentPlate('rot', RED),
  ornamentPlate('gruen', GREEN),
  {
    // Both HEAD rings, print one of them: the flat flag needs one filament change, the upright one about 40
    // (text inlaid on its side). Delete the other one before slicing.
    name: 'HEAD-Ringe',
    tower: [195, 20],
    objects: [
      ['HEAD-Ring liegend', [-70, 30], [
        ['head_flat_body', GREEN, 'Ring'],
        ['head_flat_text', WHITE, 'HEAD'],
      ]],
      ['HEAD-Ring aufrecht', [-70, -60], [
        ['head_body', GREEN, 'Ring'],
        ['head_text', WHITE, 'HEAD'],
      ]],
    ],
  },
  {
    name: 'Flammen',
    tower: [195, 20],   // one filament, no tower is printed
    objects: [1, 2, 3, 4].map((n, i) => [`Flamme ${n}`, [-45 + 30 * i, 0], [['flame', CLEAR, 'Flamme']]]),
  },
  // One-colour candles with tag rings (plates 10 to 12): alternative to plates 2 / 5, without a filament change
  // on the candles. Print plate 10 or 11, plus plate 12.
  plainCandlePlate(false),
  plainCandlePlate(true),
  {
    name: 'Tag-Ringe',
    tower: [195, 20],
    objects: [1, 2, 3, 4].map((n, i) => [`Tag-Ring advent-${n}`, [-60 + (i % 2) * 90, i < 2 ? 40 : -40], [
      [`tag_${n}_body`, RED, 'Ring'],
      [`tag_${n}_text`, WHITE, 'Tag'],
    ]]),
  },
  {
    // Alternative to plate 1: flatter relief (lines 1.6, commits 2.4 mm) and 0.2 mm layers, so the layers with
    // three colours drop from 30 to 12. Print plate 1 or plate 13.
    name: 'Kranz flach (0,2 mm)',
    tower: [108, 105],
    settings: { layer_height: '0.2' },
    objects: [
      ['Adventkranz flach', [0, 0], [
        ['wreath_plate', GRAPHITE, 'Basis'],
        ['wreath_flat_white', WHITE, 'main, Sockel, Schrift'],
        ['wreath_flat_red', RED, 'Branches rot'],
        ['wreath_flat_green', GREEN, 'Branches gruen'],
      ]],
      ['Deckel Elektronikfach (flach)', [-122, -122], [['pocket_lid', GRAPHITE, 'Deckel']]],
    ],
  },
  {
    // four identical arcs that clip into the cable channel from below; graphite like the base
    name: 'Kabelkanal-Abdeckung',
    tower: [195, 20],   // one colour, no tower is printed
    objects: [0, 1, 2, 3].map((i) => [`Kanal-Abdeckung ${i + 1}`, [-75 + 50 * i, 0], [['channel_cover', GRAPHITE, 'Abdeckung']]]),
  },
];

// RJ45 baubles, one ball colour per plate: red and green balls on one plate would change filament on every layer.
function ornamentPlate(name, slot) {
  return {
    name: `RJ45-Kugeln ${name}`,
    tower: [200, 15],   // bottom right, below the right column
    objects: [0, 1, 2, 3, 4, 5].map((i) => [`RJ45-Kugel ${name} ${i + 1}`, [-60 + 60 * (i % 3), i < 3 ? 35 : -35], [
      ['ornament_ball', slot, 'Kugel'],
      ['ornament_plug', WHITE, 'Stecker'],
    ]]),
  };
}

// The four candles; with drips they get wax drips. Object names must be unique across the project (they seed the
// UUIDs), hence the suffix.
function candlePlate(drips) {
  const suffix = drips ? ' (Wachstropfen)' : '';
  return {
    name: drips ? 'Kerzen mit Wachstropfen' : 'Kerzen',
    tower: [195, 20],   // bottom right
    objects: [
      ...[1, 2, 3, 4].map((n, i) => [`Kerze advent-${n}${suffix}`, [-75 + 50 * i, 60], [
        [drips ? `candle_${n}_drips_body` : `candle_${n}_body`, WHITE, 'Kerze'],
        [`candle_${n}_label`, RED, 'Tag'],
      ]]),
    ],
  };
}

function plainCandlePlate(drips) {
  const suffix = drips ? ' einfarbig (Wachstropfen)' : ' einfarbig';
  return {
    name: drips ? 'Kerzen einfarbig mit Wachstropfen' : 'Kerzen einfarbig',
    tower: [195, 20],   // one colour, no tower is printed
    objects: [1, 2, 3, 4].map((n, i) => [`Kerze advent-${n}${suffix}`, [-75 + 50 * i, 60], [
      [drips ? `candle_${n}_drips_plain` : 'candle_plain', WHITE, 'Kerze'],
    ]]),
  };
}

// --- STL ------------------------------------------------------------------------------------------

function readAsciiStl(name) {
  const text = fs.readFileSync(path.join(stlDir, `${name}.stl`), 'utf8');
  if (!text.startsWith('solid')) throw new Error(`${name}.stl is not an ASCII STL`);
  const vertices = [];
  const index = new Map();
  const triangles = [];
  let current = [];
  for (const m of text.matchAll(/vertex\s+(\S+)\s+(\S+)\s+(\S+)/g)) {
    const key = `${m[1]} ${m[2]} ${m[3]}`;
    let i = index.get(key);
    if (i === undefined) {
      i = vertices.length;
      index.set(key, i);
      vertices.push([m[1], m[2], m[3]].map(Number));
    }
    current.push(i);
    if (current.length === 3) {
      if (current[0] !== current[1] && current[1] !== current[2] && current[0] !== current[2]) triangles.push(current);
      current = [];
    }
  }
  if (triangles.length === 0) throw new Error(`${name}.stl has no triangles`);
  return { vertices, triangles };
}

// --- XML ------------------------------------------------------------------------------------------

const esc = (s) => String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
const num = (v) => Number(v.toFixed(6)).toString();

// Stable UUIDs, so rebuilding without changes gives the same file.
function uuid(seed) {
  const h = crypto.createHash('sha1').update(seed).digest('hex');
  return `${h.slice(0, 8)}-${h.slice(8, 12)}-${h.slice(12, 16)}-${h.slice(16, 20)}-${h.slice(20, 32)}`;
}

const MODEL_HEADER = '<?xml version="1.0" encoding="UTF-8"?>\n' +
  '<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" ' +
  'xmlns:BambuStudio="http://schemas.bambulab.com/package/2021" ' +
  'xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" requiredextensions="p">\n';

function meshObject(id, mesh, seed) {
  const out = [` <object id="${id}" p:UUID="${uuid(seed)}" type="model">\n  <mesh>\n   <vertices>\n`];
  for (const [x, y, z] of mesh.vertices) out.push(`    <vertex x="${num(x)}" y="${num(y)}" z="${num(z)}"/>\n`);
  out.push('   </vertices>\n   <triangles>\n');
  for (const [a, b, c] of mesh.triangles) out.push(`    <triangle v1="${a}" v2="${b}" v3="${c}"/>\n`);
  out.push('   </triangles>\n  </mesh>\n </object>\n');
  return out.join('');
}

// --- build the package ----------------------------------------------------------------------------

let nextId = 1;
let identify = 100;
const files = [];
const resources = [];
const buildItems = [];
const objectFiles = [];
const settingsObjects = [];
const settingsPlates = [];

plates.forEach((plate, plateIndex) => {
  const instances = [];
  for (const [objectName, [dx, dy], parts] of plate.objects) {
    const partIds = parts.map(() => nextId++);
    const objectId = nextId++;
    const objectFile = `3D/Objects/object_${objectId}.model`;

    const meshes = parts.map(([stl], i) => meshObject(partIds[i], readAsciiStl(stl), `${objectName}/${stl}`));
    files.push({ name: objectFile, data: MODEL_HEADER + ' <metadata name="BambuStudio:3mfVersion">1</metadata>\n <resources>\n' + meshes.join('') + ' </resources>\n <build/>\n</model>\n' });
    objectFiles.push(objectFile);

    resources.push(`  <object id="${objectId}" p:UUID="${uuid(objectName)}" type="model">\n   <components>\n` +
      parts.map(([stl], i) => `    <component p:path="/${objectFile}" objectid="${partIds[i]}" p:UUID="${uuid(`${objectName}/${stl}/component`)}" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>\n`).join('') +
      '   </components>\n  </object>\n');

    // Bambu Studio arranges plates in a grid with ceil(sqrt(n)) columns, further rows go towards -y.
    const columns = Math.ceil(Math.sqrt(plates.length));
    const x = BED / 2 + (plateIndex % columns) * PLATE_STRIDE + dx;
    const y = BED / 2 - Math.floor(plateIndex / columns) * PLATE_STRIDE + dy;
    buildItems.push(`  <item objectid="${objectId}" p:UUID="${uuid(`${objectName}/item`)}" transform="1 0 0 0 1 0 0 0 1 ${num(x)} ${num(y)} 0" printable="1"/>\n`);

    settingsObjects.push(`  <object id="${objectId}">\n    <metadata key="name" value="${esc(objectName)}"/>\n    <metadata key="extruder" value="${parts[0][1]}"/>\n` +
      // per-object print settings (e.g. layer height), the same for every object of the plate
      Object.entries(plate.settings ?? {}).map(([k, v]) => `    <metadata key="${k}" value="${esc(v)}"/>\n`).join('') +
      parts.map(([stl, slot, partName], i) =>
        `    <part id="${partIds[i]}" subtype="normal_part">\n      <metadata key="name" value="${esc(partName)}"/>\n` +
        '      <metadata key="matrix" value="1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1"/>\n' +
        `      <metadata key="source_file" value="${stl}.stl"/>\n      <metadata key="extruder" value="${slot}"/>\n    </part>\n`).join('') +
      '  </object>\n');

    instances.push(`    <model_instance>\n      <metadata key="object_id" value="${objectId}"/>\n      <metadata key="instance_id" value="0"/>\n      <metadata key="identify_id" value="${identify++}"/>\n    </model_instance>\n`);
  }
  settingsPlates.push(`  <plate>\n    <metadata key="plater_id" value="${plateIndex + 1}"/>\n    <metadata key="plater_name" value="${esc(plate.name)}"/>\n    <metadata key="locked" value="false"/>\n` + instances.join('') + '  </plate>\n');
});

files.unshift(
  { name: '[Content_Types].xml', data: '<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">\n <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>\n <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>\n <Default Extension="png" ContentType="image/png"/>\n <Default Extension="gcode" ContentType="text/x.gcode"/>\n</Types>\n' },
  { name: '_rels/.rels', data: '<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n <Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n</Relationships>\n' },
  { name: '3D/3dmodel.model', data: MODEL_HEADER +
      ' <metadata name="Application">BambuStudio-02.09.01.70</metadata>\n <metadata name="BambuStudio:3mfVersion">1</metadata>\n' +
      ' <metadata name="Title">Adventkranz (Git-Graph)</metadata>\n' +
      ' <resources>\n' + resources.join('') + ' </resources>\n' +
      ` <build p:UUID="${uuid('build')}">\n` + buildItems.join('') + ' </build>\n</model>\n' },
  { name: '3D/_rels/3dmodel.model.rels', data: '<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n' +
      objectFiles.map((f, i) => ` <Relationship Target="/${f}" Id="rel-${i + 1}" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n`).join('') + '</Relationships>\n' },
  { name: 'Metadata/model_settings.config', data: '<?xml version="1.0" encoding="UTF-8"?>\n<config>\n' + settingsObjects.join('') + settingsPlates.join('') + '</config>\n' },
);

const settings = JSON.parse(fs.readFileSync(projectSettings, 'utf8'));
if (settings.filament_colour?.length !== COLOURS.length - 1) throw new Error(`${projectSettings} must have ${COLOURS.length - 1} filaments`);
addFilament(settings, extraFilament.values, WHITE);
settings.filament_colour = COLOURS;
settings.filament_multi_colour = COLOURS;
settings.default_filament_colour = COLOURS.map(() => '');
settings.wipe_tower_x = plates.map((p) => String(p.tower[0]));
settings.wipe_tower_y = plates.map((p) => String(p.tower[1]));
files.push({ name: 'Metadata/project_settings.config', data: JSON.stringify(settings, null, 4) + '\n' });

// Appends one filament to project settings saved with n filaments. Per-filament arrays have n entries (the drying
// tables 4 or 8 per filament); keys the profile does not set are copied from filament `like`. Flushing volumes:
// as for `like`, one more row and column in the matrix.
function addFilament(settings, values, like) {
  const n = settings.filament_colour.length;
  const notPerFilament = new Set(['printable_area', 'head_wrap_detect_zone']);
  for (const [k, v] of Object.entries(settings)) {
    if (!Array.isArray(v) || notPerFilament.has(k) || k === 'flush_volumes_matrix' || k === 'flush_volumes_vector') continue;
    if (k in values) {
      if (v.length % n !== 0 || v.length / n !== values[k].length) throw new Error(`${k}: ${v.length} values for ${n} filaments`);
      settings[k] = v.concat(values[k]);
    } else if (v.length === n) {
      settings[k] = v.concat(k === 'filament_self_index' ? [String(n + 1)] : [v[like - 1]]);
    }
  }
  const vec = settings.flush_volumes_vector;   // [in, out] per filament
  settings.flush_volumes_vector = vec.concat(vec.slice(2 * (like - 1), 2 * like));
  const m = settings.flush_volumes_matrix;      // n x n, row = from, column = to
  const at = (r, c) => m[r * n + c];
  const out = [];
  for (let r = 0; r <= n; r++) for (let c = 0; c <= n; c++) {
    const [fr, to] = [r === n ? like - 1 : r, c === n ? like - 1 : c];
    out.push(r === c ? '0' : fr === to ? '300' : at(fr, to));   // between `like` and the new one: a generous flush
  }
  settings.flush_volumes_matrix = out;
}

// --- minimal ZIP writer (deflate) -----------------------------------------------------------------

function zip(entries) {
  const dosTime = 0;
  const dosDate = ((2026 - 1980) << 9) | (12 << 5) | 3;
  const chunks = [];
  const central = [];
  let offset = 0;
  for (const entry of entries) {
    const name = Buffer.from(entry.name, 'utf8');
    const data = Buffer.isBuffer(entry.data) ? entry.data : Buffer.from(entry.data, 'utf8');
    const compressed = zlib.deflateRawSync(data, { level: 9 });
    const crc = zlib.crc32(data) >>> 0;

    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0);
    local.writeUInt16LE(20, 4);
    local.writeUInt16LE(0x0800, 6);  // UTF-8 names
    local.writeUInt16LE(8, 8);       // deflate
    local.writeUInt16LE(dosTime, 10);
    local.writeUInt16LE(dosDate, 12);
    local.writeUInt32LE(crc, 14);
    local.writeUInt32LE(compressed.length, 18);
    local.writeUInt32LE(data.length, 22);
    local.writeUInt16LE(name.length, 26);
    local.writeUInt16LE(0, 28);
    chunks.push(local, name, compressed);

    const header = Buffer.alloc(46);
    header.writeUInt32LE(0x02014b50, 0);
    header.writeUInt16LE(20, 4);
    header.writeUInt16LE(20, 6);
    header.writeUInt16LE(0x0800, 8);
    header.writeUInt16LE(8, 10);
    header.writeUInt16LE(dosTime, 12);
    header.writeUInt16LE(dosDate, 14);
    header.writeUInt32LE(crc, 16);
    header.writeUInt32LE(compressed.length, 20);
    header.writeUInt32LE(data.length, 24);
    header.writeUInt16LE(name.length, 28);
    header.writeUInt32LE(offset, 42);
    central.push(header, name);

    offset += local.length + name.length + compressed.length;
  }
  const directory = Buffer.concat(central);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(entries.length, 8);
  end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(directory.length, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...chunks, directory, end]);
}

fs.writeFileSync(output, zip(files));
console.log(`${path.relative(process.cwd(), output)}: ${plates.length} plates, ${settingsObjects.length} objects, ${fs.statSync(output).size} bytes`);
