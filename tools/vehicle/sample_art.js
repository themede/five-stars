// =============================================================================
//  sample_art.js - the sample models and pictures in assets/vehicles.
//
//    node tools\vehicle\sample_art.js        (after: ctest.js veh_skin --no-run)
//
//  What an artist would do by hand, done once by a script, so that every way
//  into a slot (src/game/VehicleSkin.h) has something real in it:
//
//    rubber, cloth                 maps for every vehicle
//    tractor/metal                 ... for one
//    box_truck/box/paint           ... for one slot, with relief: ribbed panels
//    tipper/bed/paint              ... in its own colours: worn steel
//    hatch/wheel                   somebody's model with its own picture, for all four wheels
//    sports/trunk                  the template's lid with somebody's spoiler on it
//    rally/door_fl, door_fr, hood  the template's metal on an unwrap of its own, with a livery
//
//  The wheel and the spoiler are from Kenney's Car Kit (assets/cars, CC0); the
//  pictures are drawn here. Nothing is random twice: the same files every time.
// =============================================================================
'use strict';
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');
const { spawnSync } = require('child_process');
const root = path.resolve(__dirname, '..', '..');
const out = path.join(root, 'assets', 'vehicles');

// ---------------------------------------------------------------- pictures ---
const crcTable = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; ++k) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
function chunk(type, data) {
    const b = Buffer.concat([Buffer.from(type), data]);
    let c = 0xFFFFFFFF;
    for (const x of b) c = crcTable[(c ^ x) & 255] ^ (c >>> 8);
    const head = Buffer.alloc(4), tail = Buffer.alloc(4);
    head.writeUInt32BE(data.length);
    tail.writeUInt32BE((c ^ 0xFFFFFFFF) >>> 0);
    return Buffer.concat([head, b, tail]);
}
// at(x, y) gives [r, g, b] or one grey, 0..1.
function png(file, n, at) {
    const grey = typeof at(0, 0) === 'number', ch = grey ? 1 : 3, raw = Buffer.alloc(n * (n * ch + 1));
    for (let y = 0; y < n; ++y) for (let x = 0; x < n; ++x) {
        const c = at(x, y);
        for (let k = 0; k < ch; ++k) raw[y * (n * ch + 1) + 1 + x * ch + k] = Math.max(0, Math.min(255, Math.round((grey ? c : c[k]) * 255)));
    }
    const head = Buffer.alloc(13);
    head.writeUInt32BE(n, 0); head.writeUInt32BE(n, 4); head[8] = 8; head[9] = grey ? 0 : 2;
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, Buffer.concat([Buffer.from([0x89, 0x50, 0x4E, 0x47, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]));
}
const mix = (a, b, t) => Array.isArray(a) ? a.map((v, i) => v + (b[i] - v) * t) : a + (b - a) * t;
const step = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const hash = (x, y, s) => { let h = (x * 374761393 + y * 668265263 + s * 2147483647) | 0; h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967295; };
// Noise that meets itself at the edges: `cells` across a picture of n.
function noise(n, cells, seed) {
    return (x, y) => {
        const u = x / n * cells, v = y / n * cells, i = Math.floor(u), j = Math.floor(v), a = step(0, 1, u - i), b = step(0, 1, v - j);
        const g = (p, q) => hash(((p % cells) + cells) % cells, ((q % cells) + cells) % cells, seed);
        return mix(mix(g(i, j), g(i + 1, j), a), mix(g(i, j + 1), g(i + 1, j + 1), a), b);
    };
}
const cloud = (n, cells, seed) => { const o = [0, 1, 2, 3].map(k => noise(n, cells << k, seed + k)); return (x, y) => (o[0](x, y) * 8 + o[1](x, y) * 4 + o[2](x, y) * 2 + o[3](x, y)) / 15; };
// Heights in metres over a picture `metres` wide, as a DirectX normal map.
function relief(file, n, metres, h) {
    const k = n / metres / 2;
    png(file, n, (x, y) => {
        const w = v => (v + n) % n, dx = (h(w(x + 1), y) - h(w(x - 1), y)) * k, dy = (h(x, w(y + 1)) - h(x, w(y - 1))) * k, l = Math.hypot(dx, dy, 1);
        return [0.5 - 0.5 * dx / l, 0.5 - 0.5 * dy / l, 0.5 + 0.5 / l];
    });
}
const say = (dir, text) => { fs.mkdirSync(path.join(out, dir), { recursive: true }); fs.writeFileSync(path.join(out, dir, 'material.txt'), text); };

function pictures() {
    let n = 256;
    // Rubber: moulded grain, dusty in the hollows.
    {
        const g = noise(n, 64, 1), c = cloud(n, 4, 5), h = (x, y) => 0.0004 * g(x, y);
        png(path.join(out, 'rubber/Rubber_Color.png'), n, (x, y) => { const v = 0.36 + 0.16 * c(x, y) + 0.10 * g(x, y); return [v, v * 0.98, v * 0.95]; });
        relief(path.join(out, 'rubber/Rubber_NormalDX.png'), n, 0.25, h);
        png(path.join(out, 'rubber/Rubber_Roughness.png'), n, (x, y) => 0.80 + 0.15 * c(x, y));
        say('rubber', '# Moulded grain, on every tyre.\nmetres 0.25\n');
    }
    // Seat cloth: a plain weave, one stripe in it.
    {
        const across = 32, f = (x, y) => { const i = Math.floor(x / n * across), j = Math.floor(y / n * across), a = Math.sin(Math.PI * (x / n * across - i)), b = Math.sin(Math.PI * (y / n * across - j)); return (i + j) & 1 ? a : b; };
        const c = cloud(n, 4, 9);
        png(path.join(out, 'cloth/Cloth_Color.png'), n, (x, y) => { const s = x / n * 4 % 1, k = s > 0.44 && s < 0.56 ? 0.80 : 0.40; const v = k * (0.55 + 0.45 * f(x, y)) * (0.9 + 0.2 * c(x, y)); return [v, v, v]; });
        relief(path.join(out, 'cloth/Cloth_NormalDX.png'), n, 0.10, (x, y) => 0.0006 * f(x, y));
        png(path.join(out, 'cloth/Cloth_Roughness.png'), n, () => 0.92);
        say('cloth', '# A plain weave with a light stripe.\nmetres 0.16\n');
    }
    // Brushed metal, the lines along u.
    {
        const rows = Array.from({ length: n }, (_, y) => hash(3, y, 21)), c = cloud(n, 3, 25);
        const l = (x, y) => (rows[y] * 2 + rows[(y + 1) % n] + rows[(y + n - 1) % n]) / 4 * 0.7 + 0.3 * c(x, y);
        png(path.join(out, 'tractor/metal/Brushed_Color.png'), n, (x, y) => { const v = 0.62 + 0.16 * l(x, y); return [v, v, v * 1.01]; });
        png(path.join(out, 'tractor/metal/Brushed_Roughness.png'), n, (x, y) => 0.22 + 0.16 * l(x, y));
        png(path.join(out, 'tractor/metal/Brushed_Metallic.png'), n, () => 1);
        say('tractor/metal', '# Brushed bright metal: tanks, rails, the fifth wheel.\nmetres 0.5\nmetallic 1\n');
    }
    n = 512;
    // A box body's sides: ribs a hand apart, road dirt.
    {
        const c = cloud(n, 3, 31), d = noise(n, 24, 37), ribs = 8;
        const h = (x, y) => { const s = x / n * ribs % 1; return 0.010 * (step(0.10, 0.22, s) - step(0.58, 0.70, s)); };
        const dirt = (x, y) => step(0.45, 0.80, c(x, y)) * (0.6 + 0.4 * d(x, y));
        png(path.join(out, 'box_truck/box/paint/Ribbed_Color.png'), n, (x, y) => mix([0.90, 0.90, 0.88], [0.62, 0.58, 0.50], 0.55 * dirt(x, y)));
        relief(path.join(out, 'box_truck/box/paint/Ribbed_NormalDX.png'), n, 1.2, h);
        png(path.join(out, 'box_truck/box/paint/Ribbed_Roughness.png'), n, (x, y) => 0.38 + 0.40 * dirt(x, y));
        say('box_truck/box/paint', '# Ribbed panels, eight ribs to a picture; the box keeps its colour.\nmetres 1.2\n');
    }
    // A tub that has carried stone: paint worn through to steel, rust round that.
    {
        const c = cloud(n, 4, 41), f = cloud(n, 16, 47), s = noise(n, 128, 53);
        const worn = (x, y) => c(x, y) * 0.62 + f(x, y) * 0.38;
        png(path.join(out, 'tipper/bed/paint/Worn_Color.png'), n, (x, y) => {
            const w = worn(x, y), paint = mix([0.40, 0.45, 0.50], [0.33, 0.37, 0.41], s(x, y)), rust = mix([0.42, 0.20, 0.09], [0.25, 0.12, 0.07], f(x, y)), steel = [0.52, 0.51, 0.50];
            return mix(mix(paint, rust, step(0.53, 0.57, w)), steel, step(0.62, 0.66, w));
        });
        relief(path.join(out, 'tipper/bed/paint/Worn_NormalDX.png'), n, 1.6, (x, y) => -0.004 * step(0.53, 0.58, worn(x, y)) + 0.002 * f(x, y));
        png(path.join(out, 'tipper/bed/paint/Worn_Roughness.png'), n, (x, y) => { const w = worn(x, y); return mix(mix(0.50, 0.90, step(0.53, 0.57, w)), 0.45, step(0.62, 0.66, w)); });
        say('tipper/bed/paint', '# Its own colours: worn paint, rust, bare steel.\nown\nmetres 1.6\n');
    }
    // The rally car's livery. x runs back from the door's front edge on the left, y down.
    const white = [0.90, 0.90, 0.88], blue = [0.03, 0.13, 0.40], orange = [0.88, 0.30, 0.03], black = [0.03, 0.03, 0.035];
    const seg = (x, y, a, b, w) => { const dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy))); return Math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) < w; };
    // A 1 and a 7 in a box one high and 0.9 wide about 0, 0.
    const strokes = [[[-0.34, -0.26], [-0.20, -0.42]], [[-0.20, -0.42], [-0.20, 0.42]], [[0.02, -0.40], [0.42, -0.40]], [[0.42, -0.40], [0.16, 0.42]]];
    const number = (x, y) => strokes.some(s => seg(x, y, s[0], s[1], 0.075));
    const soft = f => (x, y) => { const c = [0, 0, 0]; for (let j = 0; j < 3; ++j) for (let i = 0; i < 3; ++i) { const k = f((x + (i + 0.5) / 3) / n, (y + (j + 0.5) / 3) / n); for (let q = 0; q < 3; ++q) c[q] += k[q] / 9; } return c; };
    // The door's room is 1.05 by 1.02 m or so: near enough square to draw round things on it.
    png(path.join(out, 'rally/livery_door.png'), n, soft((x, y) => {
        const r = Math.hypot(x - 0.5, y - 0.68);
        if (r < 0.185) return number((x - 0.5) / 0.26, (y - 0.68) / 0.26) ? black : white;
        if (r < 0.205) return black;
        return y > 0.90 ? blue : y > 0.865 ? white : y > 0.80 ? orange : y < 0.44 ? blue : white;
    }));
    png(path.join(out, 'rally/hood/livery_hood.png'), n, soft((x, y) => {
        const u = Math.abs(x - 0.5);
        if (y > 0.22 && y < 0.62 && u < 0.20) { const k = [(x - 0.5) / 0.30, (y - 0.42) / 0.34]; return number(k[0], k[1]) ? black : white; }
        return u < 0.22 ? blue : u < 0.25 ? white : u < 0.31 ? orange : white;
    }));
}

// ------------------------------------------------------------------ models ---
function readGlb(file) {
    const b = fs.readFileSync(file), n = b.readUInt32LE(12), js = JSON.parse(b.slice(20, 20 + n)), bin = b.slice(28 + n);
    const read = i => {
        const a = js.accessors[i], v = js.bufferViews[a.bufferView], w = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 }[a.type], size = { 5121: 1, 5123: 2, 5125: 4, 5126: 4 }[a.componentType], at = (v.byteOffset || 0) + (a.byteOffset || 0), stride = v.byteStride || w * size, r = [];
        for (let k = 0; k < a.count; ++k) for (let c = 0; c < w; ++c) { const p = at + k * stride + c * size; r.push(size === 1 ? bin[p] : size === 2 ? bin.readUInt16LE(p) : a.componentType === 5125 ? bin.readUInt32LE(p) : bin.readFloatLE(p)); }
        return r;
    };
    // Triangles by node name, with the name of their material.
    return name => {
        const m = js.meshes[js.nodes.find(x => x.name === name).mesh];
        return m.primitives.filter(p => p.mode === undefined || p.mode === 4).map(p => ({ pos: read(p.attributes.POSITION), nrm: read(p.attributes.NORMAL), uv: read(p.attributes.TEXCOORD_0), idx: read(p.indices), mat: js.materials[p.material].name }));
    };
}
// nodes: [{ name, prims, translation, scale }]; mats: { name: glTF material }. One .gltf and its .bin.
function writeGltf(file, nodes, mats, images) {
    const parts = [], views = [], acc = [], names = Object.keys(mats);
    let size = 0;
    const put = (arr, type, comp, more) => {
        const b = Buffer.from((comp === 5126 ? Float32Array : Uint32Array).from(arr).buffer);
        views.push({ buffer: 0, byteOffset: size, byteLength: b.length });
        acc.push({ bufferView: views.length - 1, componentType: comp, count: arr.length / { SCALAR: 1, VEC2: 2, VEC3: 3 }[type], type, ...more });
        parts.push(b); size += b.length;
        return acc.length - 1;
    };
    const js = {
        asset: { version: '2.0', generator: 'sample_art.js' }, scene: 0, scenes: [{ nodes: nodes.map((_, i) => i) }],
        nodes: nodes.map(({ name, translation, scale }, i) => ({ name, mesh: i, translation, scale })),
        meshes: nodes.map(o => ({ name: o.name, primitives: o.prims.map(p => {
            const lo = [0, 1, 2].map(k => p.pos.reduce((m, v, i) => i % 3 === k ? Math.min(m, v) : m, 1e9)), hi = [0, 1, 2].map(k => p.pos.reduce((m, v, i) => i % 3 === k ? Math.max(m, v) : m, -1e9));
            return { attributes: { POSITION: put(p.pos, 'VEC3', 5126, { min: lo.map(Math.fround), max: hi.map(Math.fround) }), NORMAL: put(p.nrm, 'VEC3', 5126), TEXCOORD_0: put(p.uv, 'VEC2', 5126) }, indices: put(p.idx, 'SCALAR', 5125), material: names.indexOf(p.mat) };
        }) })),
        materials: names.map(k => ({ name: k, ...mats[k] })),
        ...(images.length ? { textures: images.map((_, i) => ({ source: i })), images: images.map(uri => ({ uri })) } : {}),
        accessors: acc, bufferViews: views, buffers: [{ uri: path.basename(file, '.gltf') + '.bin', byteLength: size }],
    };
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, JSON.stringify(js, null, 1));
    fs.writeFileSync(file.replace(/gltf$/, 'bin'), Buffer.concat(parts));
}
function template(vehicle, slot) {
    const r = spawnSync(path.join(root, 'build_phys', 'veh_skin.exe'), ['--template', vehicle, slot], { cwd: root, encoding: 'utf8' });
    if (r.status !== 0) throw new Error(r.stdout || r.error);
    const file = path.join(root, r.stdout.trim()), prims = readGlb(file)(slot + '_panel');
    fs.unlinkSync(file);
    return prims;
}
const box = p => [0, 1, 2].map(k => { let lo = 1e9, hi = -1e9; for (let i = k; i < p.length; i += 3) { lo = Math.min(lo, p[i]); hi = Math.max(hi, p[i]); } return [lo, hi]; });
const plain = { paint: {}, trim: { pbrMetallicRoughness: { baseColorFactor: [0.075, 0.075, 0.08, 1], metallicFactor: 0, roughnessFactor: 0.6 } } };

function models() {
    const kit = f => readGlb(path.join(root, 'assets', 'cars', f));
    // Their wheel is a fat toy's: made as narrow as this tyre, its picture beside it.
    {
        const w = kit('hatchback-sports.glb')('wheel-front-left'), b = box(w[0].pos), R = 0.32, wide = 0.21;
        const s = [wide / (b[0][1] - b[0][0]), R / b[1][1], R / b[2][1]];
        fs.mkdirSync(path.join(out, 'hatch/wheel'), { recursive: true });
        fs.copyFileSync(path.join(root, 'assets/cars/Textures/colormap.png'), path.join(out, 'hatch/wheel/colormap.png'));
        writeGltf(path.join(out, 'hatch/wheel/wheel.gltf'), [{ name: 'wheel', prims: w, translation: [-0.5 * (b[0][0] + b[0][1]) * s[0], 0, 0], scale: s }],
            { colormap: { pbrMetallicRoughness: { baseColorTexture: { index: 0 }, metallicFactor: 0, roughnessFactor: 0.7 } } }, ['colormap.png']);
    }
    {
        const lid = template('sports', 'trunk'), sp = kit('sedan-sports.glb')('spoiler').map(p => ({ ...p, mat: 'paint' })), b = box(sp[0].pos), t = box(lid[0].pos);
        const k = 0.92 * (t[0][1] - t[0][0]) / (b[0][1] - b[0][0]);
        // On the lid's rear edge: back is +Z in the file.
        writeGltf(path.join(out, 'sports/trunk/trunk.gltf'), [{ name: 'lid', prims: lid }, { name: 'spoiler', prims: sp, translation: [0, t[1][1] - 0.035, t[2][1] - 0.16], scale: [k, 0.62, 0.95] }], plain, []);
    }
    const livery = { livery: { pbrMetallicRoughness: { baseColorTexture: { index: 0 }, metallicFactor: 0, roughnessFactor: 0.32 } }, ...plain };
    const wear = (slot, uvOf, uri) => {
        const prims = template('rally', slot), b = box([].concat(...prims.filter(p => p.mat === 'paint').map(p => p.pos)));
        for (const p of prims) {
            if (p.mat === 'paint') { p.mat = 'livery'; for (let i = 0; i < p.uv.length / 2; ++i) { const c = uvOf([0, 1, 2].map(k => (p.pos[3 * i + k] - b[k][0]) / (b[k][1] - b[k][0]))); p.uv[2 * i] = c[0]; p.uv[2 * i + 1] = c[1]; } }
            else if (!livery[p.mat]) p.mat = 'trim';
        }
        writeGltf(path.join(out, 'rally', slot, slot + '.gltf'), [{ name: slot, prims }], livery, [uri]);
    };
    wear('door_fl', p => [p[2], 1 - p[1]], '../livery_door.png');
    wear('door_fr', p => [1 - p[2], 1 - p[1]], '../livery_door.png');
    // Read standing in front of the car: its front edge is the picture's foot.
    wear('hood', p => [1 - p[0], 1 - p[2]], 'livery_hood.png');
}

pictures();
models();
fs.writeFileSync(path.join(out, 'LICENCE.txt'),
    'hatch/wheel (model and colormap.png) and the spoiler in sports/trunk: Car Kit by Kenney\n(www.kenney.nl), CC0, see ../cars/LICENCE.txt. Everything else here was made for this game by\ntools/vehicle/sample_art.js and the engine\'s own templates.\n');
