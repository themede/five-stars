// The cockpit of gt.glb, whole, out of the pinned source. Included by prepare-gt.mjs.
//
// Pieces and numbers are those of tools/cabins/donor.mjs: millimetres, x to the right, y up
// from the road, the nose at NEGATIVE z. place() answers in metres of the game's body: x right,
// y from the road, z forward. Nothing is thinned out: the torn dash of the old cabin came from
// a simplifier, not from the source.
const smooth = (t) => ((t = Math.min(1, Math.max(0, t))), t * t * (3 - 2 * t));
const bell = (t) => Math.exp(-t * t);
const K = 1 / 970.5330659;

// The body of the game: Design::coupe() in CarDesign.inl, chassis of CarKind::Sports.
const width = 1.91, crown = 1.31, tyre = .335, base = 2.54, axle = (1 - .564) * base;
const sx = width / 1.94, sy = (crown - tyre) / (1.297 - .359), sz = base / 2.6506;
// The roof the game lays over the open source, Design::coupe() again: nothing may come through it.
function roof(x, z) {
  const t = (z + .184) / .818;
  if (t < -.05 || t > 1.05) return 9;
  const u = Math.min(1, Math.max(0, t)), s = Math.sin(u * Math.PI);
  const a = (x / (.629 + .014 * u + .011 * s)) ** 2;
  if (a > 1.02) return 9;
  return 1.238 - .062 * a - .041 * a * a + (-.047 + .031 * a - .001 * a * a) * u + (.080 - .030 * a) * s;
}
export function body(x, y, z) {
  const rx = x * K + .004, rz = z * K, ry = Math.min(y * K, roof(rx, rz) - .012);
  const drop = (.033 * bell((rz + 1.16) * 1.24) + .091 * bell((rz - 1.49) * 1.31)) *
    smooth((ry - .206) / .513) * (1 - smooth((ry - .84) / .466));
  return [rx * sx, tyre + (ry - .359) * sy - drop, axle - (rz + 1.1549) * sz];
}

// Pieces that stay with the outside keep the units of the export.
const raw = (x, y, z) => [x * K + .004, y * K, -z * K];

// The driver, vehicleCabinLocal(): the hub, the tilt of the rim and the pelvis.
const hub = [-.36, .73, .30], rimUp = [.42 / 1.00225, .91 / 1.00225];   // z and y of "up" in the plane of the rim
const pelvis = [-.36, .39, -.10];

// ---- the rim -------------------------------------------------------------------------
// The source rim: its middle, and the lean of its plane.
const lean = 19.076 * Math.PI / 180, cu = Math.cos(lean), su = Math.sin(lean);
const mid = [-335.5, 801.93 - 36 * cu, -364.12 + 36 * su];
export function rimFrame(x, y, z) {
  const dy = y - mid[1], dz = z - mid[2];
  const u = dy * cu - dz * su, w = dy * su + dz * cu;
  let px = -(x - mid[0]), py = u;
  const r = Math.hypot(px, py) || 1e-6;
  // The grip is 34 mm thick and 179 mm out. Keep it at the radius of the hands, 27 mm thick.
  const out = r < 143 ? r * .001153 : .16488 + (r - 143) * .00079;
  px *= out / r; py *= out / r;
  return [px, py, w * .00108];
}
// Paddles and shroud stay behind the rim, on the column.
function column(x, y, z) {
  const [px, py, pz] = rimFrame(x, y, z);
  return [hub[0] - px, hub[1] + py * rimUp[1] + pz * rimUp[0], hub[2] + py * rimUp[0] - pz * rimUp[1]];
}

// ---- the dash ------------------------------------------------------------------------
// It follows the hub down and back, so that the dials stand in the opening of the rim, and
// stays with the glass at the scuttle. A little deeper round the dials: the eye is high.
export function dash(x, y, z) {
  const p = body(x, y, z), ax = Math.abs(x);
  const scuttle = 1 - smooth((-z - 650) / 225) * smooth((y - 640) / 90);
  const side = 1 - .55 * smooth((ax - 540) / 170), driver = bell((x + 336) / 235);
  p[0] -= .0236 * driver * scuttle;
  p[1] -= (.066 * side + .020 * driver) * scuttle;
  p[2] -= .048 * side * scuttle;
  return p;
}
// Round things and small ones travel in one piece.
const rigid = (field, c) => {
  const a = body(...c), b = field(...c), d = [0, 1, 2].map((k) => b[k] - a[k]);
  return (x, y, z) => body(x, y, z).map((v, k) => v + d[k]);
};
// The bridge of the console leaves the tunnel and ends under the dash.
function bridge(x, y, z) {
  const p = body(x, y, z), q = dash(x, y, z), w = smooth((-z - 250) / 300);
  return p.map((v, k) => v + (q[k] - v) * w);
}

// ---- the seats -----------------------------------------------------------------------
// In one piece to the pelvis: the cushion 105 mm under it, the back 95 mm behind.
function seat(x, y, z) {
  const s = Math.sign(x);
  return [s * .36 + (x - (s < 0 ? -339 : 331.5)) * K, y * K - .015, -z * K - .102];
}
// The bulkhead makes room for the back of the seat, its upper edge stays with the glass.
function behind(x, y, z) {
  const p = body(x, y, z);
  p[2] -= .085 * smooth((1010 - y) / 130) * smooth((z - 180) / 90) * (1 - smooth((Math.abs(x) - 560) / 90));
  return p;
}

// ---- mending the dash of the source ----------------------------------------------------
// The leather under the script is pressed into its shape. Give it back the section it has on
// either side: z over y at x = 386, and the way it runs off to the right.
const section = [[740, -572], [744, -553], [748, -550.5], [751, -551], [754, -553], [759, -557], [764, -560.4], [770, -564.4],
  [777, -569.6], [783, -574.8], [788, -579.2], [796, -588], [804, -600], [812, -616]];
const over = (table, t) => {
  let i = 1; while (i < table.length - 1 && t > table[i][0]) i++;
  const [a, p] = table[i - 1], [b, q] = table[i];
  return p + (q - p) * Math.min(1, Math.max(0, (t - a) / (b - a)));
};
const leather = (x, y) => over(section, y) - (x - 386) * (.055 + .0009 * Math.max(0, y - 764));
function unpressed(c) {
  const pos = Float32Array.from(c.pos), normal = Float32Array.from(c.normal);
  for (const i of new Set(c.idx)) {
    const j = 3 * i, [x, y, z] = pos.subarray(j, j + 3);
    if (x < 400 || x > 552 || y < 757 || y > 809 || z < -628) continue;
    const w = smooth((x - 400) / 14) * smooth((552 - x) / 10) * smooth((y - 757) / 5) * smooth((809 - y) / 9);
    pos[j + 2] += (leather(x, y) - z) * w;
    const n = [leather(x - 2, y) - leather(x + 2, y), leather(x, y - 2) - leather(x, y + 2), 4], l = Math.hypot(...n);
    const side = n[0] * normal[j] + n[1] * normal[j + 1] + n[2] * normal[j + 2] < 0 ? -1 : 1;
    for (let k = 0; k < 3; k++) normal[j + k] += (side * n[k] / l - normal[j + k]) * w;
  }
  return { ...c, pos, normal };
}
// Two halves of a piece, cut along f(x, y, z) = 0: where f is above zero, and the rest.
function parted(c, f) {
  const pos = Array.from(c.pos), normal = Array.from(c.normal), above = [], below = [];
  const at = (i) => f(pos[3 * i], pos[3 * i + 1], pos[3 * i + 2]), made = new Map();
  const between = (i, j) => {
    const key = i < j ? i + "," + j : j + "," + i;
    if (!made.has(key)) {
      const t = at(i) / (at(i) - at(j));
      made.set(key, pos.length / 3);
      for (let k = 0; k < 3; k++) {
        pos.push(pos[3 * i + k] + (pos[3 * j + k] - pos[3 * i + k]) * t);
        normal.push(normal[3 * i + k] + (normal[3 * j + k] - normal[3 * i + k]) * t);
      }
    }
    return made.get(key);
  };
  for (let i = 0; i < c.idx.length; i += 3) {
    const t = Array.from(c.idx.slice(i, i + 3)), s = t.map((k) => at(k) > 0);
    if (s[0] === s[1] && s[1] === s[2]) { (s[0] ? above : below).push(...t); continue; }
    const k = s[0] === s[1] ? 2 : s[0] === s[2] ? 1 : 0;       // the corner that is alone
    const a = t[k], b = t[(k + 1) % 3], d = t[(k + 2) % 3], p = between(a, b), q = between(a, d);
    (s[k] ? above : below).push(a, p, q);
    (s[k] ? below : above).push(p, b, d, p, d, q);
  }
  const part = (idx) => ({ ...c, pos: Float32Array.from(pos), normal: Float32Array.from(normal), idx });
  return [part(above), part(below)];
}

// ---- the mats --------------------------------------------------------------------------
// The source has bare carpet. Metres of the game; z forward, y from the road.
const floor = [[.20, .168], [.25, .160], [.30, .152], [.35, .1445], [.40, .137], [.45, .129], [.50, .1245], [.55, .121],
  [.60, .1185], [.65, .1165], [.70, .1145], [.75, .112], [.80, .1105], [.85, .109]];
const ground = (x, z) => over(floor, z) + (x > 0 ? .013 * (x - .12) + .03 * Math.max(0, z - .5) : 0);
// A slab with round corners, rings from the edge inwards: [how far in, how high].
function slab(cx, cz, hw, hl, r, rings, top = true) {
  const pos = [], normal = [], idx = [], N = 72;
  for (const [d, h] of rings) for (let i = 0; i < N; i++) {
    const a = 2 * Math.PI * i / N, c = Math.cos(a), s = Math.sin(a), q = Math.max(.0005, r - d);
    const x = cx + Math.sign(c) * Math.max(0, hw - r - Math.max(0, d - r)) + q * c;
    const z = cz + Math.sign(s) * Math.max(0, hl - r - Math.max(0, d - r)) + q * s;
    pos.push(x, ground(x, z) + h, z); normal.push(0, 0, 0);
  }
  const face = (a, b, c) => {
    const p = [a, b, c].map((i) => pos.slice(3 * i, 3 * i + 3)), u = p[1].map((v, k) => v - p[0][k]), v = p[2].map((v, k) => v - p[0][k]);
    let n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
    if (Math.hypot(...n) < 1e-10) return;
    idx.push(a, b, c);
    for (const i of [a, b, c]) for (let k = 0; k < 3; k++) normal[3 * i + k] += n[k];
  };
  for (let j = 0; j + 1 < rings.length; j++) for (let i = 0; i < N; i++) {
    const a = j * N + i, b = j * N + (i + 1) % N;
    face(a, a + N, b); face(b, a + N, b + N);
  }
  const last = (rings.length - 1) * N;
  if (top) for (let i = 1; i + 1 < N; i++) face(last, last + i + 1, last + i);
  for (let i = 0; i < normal.length; i += 3) { const l = Math.hypot(...normal.slice(i, i + 3)) || 1; for (let k = 0; k < 3; k++) normal[i + k] /= l; }
  return { pos: Float32Array.from(pos), normal: Float32Array.from(normal), idx };
}
function mats(add) {
  const here = (x, y, z) => [x, y, z];
  for (const s of [-1, 1]) {
    const x = s * .355, z = .52, w = .215, l = .30;
    add("cab", "cab_tan", slab(x, z, w, l, .060, [[0, .001], [.0005, .0075], [.003, .0105], [.007, .0115], [.011, .0100], [.013, .0070]], false), here);      // the binding, open inside
    const deep = [[.0125, .0075]]; for (let d = .04; d < w - .01; d += .035) deep.push([d, .0082]);
    add("cab", "cab_mat", slab(x, z, w, l, .060, deep), here);
  }
  // Where the heel of the driver stands.
  add("cab", "cab_dark", slab(-.300, .400, .078, .060, .014, [[0, .008], [.001, .0105], [.004, .0112], [.03, .0112]]), here);
  for (let i = -3; i <= 3; i++) add("cab", "cab_dark", slab(-.300, .400 + i * .0145, .066, .0032, .003, [[0, .0108], [.0012, .0136], [.0026, .0140]]), here);
}

export const finishes = {
  cab_black: [.031, .032, .035], cab_tan: [.34, .128, .043], cab_tanhole: [.31, .116, .039],
  cab_weave: [.032, .036, .042], cab_soft: [.043, .044, .048], cab_plastic: [.021, .022, .025],
  cab_dark: [.010, .011, .013], cab_pipe: [.019, .018, .019], cab_stitch: [.52, .235, .092],
  cab_metal: [.47, .51, .57], cab_carpet: [.024, .024, .026], cab_red: [.60, .016, .010],
  cab_yellow: [.86, .52, .012], cab_blue: [.030, .13, .46], cab_grip: [.034, .034, .036],
  cab_belt: [.013, .013, .014], cab_mat: [.029, .028, .029],
  trim: [.042, .045, .054],
  mirror: [.39, .52, .63],      // finishPaint() makes a looking glass of this colour
};

// Left out: the printed face, its hand and shield, the two panes (all live in the game), script.
const skip = new Set([263, 300, 227, 655, 1014, 1015, 188, 242, 431, 469, 557, 474,
  140, 155, 656, 668, 669, 670, 671]);       // and the script on the flanks, the stand of the badge in the grille
// The chrome letters on the passenger's side.
const script = (c) => c.name === "chrome" && c.x > 430 && c.x < 520 && c.y > 750 && c.y < 790 && c.z < -560 && c.z > -585;
const seams = new Set([148, 149, 182, 183, 197, 198, 249, 250, 464, 465, 467, 468, 997, 998]);
const wheel = new Set([22, 23, 33, 45, 50, 80, 166, 173, 174, 207, 208, 215, 288, 337, 350, 544, 546, 825, 826, 844, 858, 859]);
const tach = new Set([93, 224, 265, 161]);
const names = /leather|interior|trim|carbon|steering|metal|chrome|carpet|centre|lights_red|blue|plastic|fibre/;

export function cabin(add, parts) {
  const taken = [];
  for (const c of parts) {
    const { id, name, x, y, z, ax, w, h, l } = c;
    if (skip.has(id)) { taken.push(c); continue; }
    // The seals of the panels and the tray under the car are one piece: without the tray under the
    // cockpit, which lies above the carpet.
    if (id === 24) {
      add("shell", "trim", c, raw, (x, y, z) => !(Math.abs(x) < 760 && y < 430 && z > -1450 && z < 600));
      taken.push(c); continue;
    }
    if (!names.test(name) || name === "yellow_trim" && ax > 500) continue;
    if (z < -900 && y < 700 || z > 700 || z < -1000 || ax > 850) continue;   // wheel wells, engine, mirrors
    if (z > 300 && y < 230 || [203, 99, 101].includes(id)) continue;
    // ---- what it is
    const door = ax > 600 && z > -520 && z < 410 && y < 905 && w < 250 && !(z < -430 && y > 640) && id !== 330;
    const isDash = !door && z < -430 && z > -760 && y > 455 && ![19, 44].includes(id);
    const isSeat = !door && ax > 70 && ax < 600 && z > -420 && z < 330 && y < 1070 && y > 240 && w < 520 && !wheel.has(id) && id !== 79 && id !== 80;
    const console_ = ax < 70 && z > -560 && z < 420 && y < 470;
    let role = "cab", place = body;
    if (script(c)) { taken.push(c); continue; }
    if (wheel.has(id)) { role = "steer"; place = rimFrame; }
    else if (id === 79 || id === 90) place = column;
    else if (door) role = x < 0 ? "cab_door_l" : "cab_door_r";
    else if (tach.has(id)) place = rigid(dash, [-336, 797, -662]);
    else if (isDash) place = Math.max(w, h, l) < 135 ? rigid(dash, c.mid) : dash;
    else if (console_) place = bridge;
    else if (isSeat) place = seat;
    else if (id === 27) place = behind;
    // ---- what it is made of
    let f = "plastic";
    if (name === "leather") f = [123, 124].includes(id) ? "tanhole" : id === 245 ? "black" : [120, 129, 846].includes(id) ? "black" : "tan";
    else if (name === "steering_leather") f = "grip";
    else if (name === "trim") f = seams.has(id) ? "pipe" : "stitch";
    else if (name === "steering_trim") f = "stitch";
    else if (name === "steering_carbon") f = id === 33 ? "plastic" : "weave";
    else if (/carbon/.test(name)) f = "weave";
    else if (name === "metal" && door) f = h > 25 && w > 45 ? "weave" : "plastic";
    else if (name === "metal" || name === "chrome" || name === "steering_metal") f = "metal";
    else if (name === "carpet") f = "carpet";
    else if (/red/.test(name)) f = "red";
    else if (/centre|yellow/.test(name)) f = "yellow";
    else if (name === "blue") f = "blue";
    else if (name === "interior_dark") f = [270, 271, 272].includes(id) ? "belt" : [91, 92].includes(id) ? "black" : "dark";
    else if (name === "interior_light" && Math.max(w, h, l) > 150) f = "soft";
    taken.push(c);
    // The glass of the mirror is painted with the shell, in the units of the export.
    if (id === 362) { add("shell", "mirror", c, raw); continue; }
    if (id === 5) {
      // Black above the line of stitches, the colour of the seats under it.
      const [top, low] = parted(unpressed(c), (x, y) => y - 761 + .011 * (x - 160));
      add(role, "cab_black", top, place);
      add(role, "cab_tan", low, place);
    } else if (id === 826) {
      // The seam inside the left half of the rim is inside out in the source.
      const idx = Array.from(c.idx); for (let i = 0; i < idx.length; i += 3) [idx[i], idx[i + 1]] = [idx[i + 1], idx[i]];
      add(role, "cab_" + f, { ...c, idx, normal: Float32Array.from(c.normal, (v) => -v) }, place);
    } else if (id === 327) {
      // This row of stitches lies in the leather of the source, its twin on the right does not.
      add(role, "cab_" + f, c, (x, y, z) => { const p = place(x, y, z); return [p[0] + .0045, p[1], p[2]]; });
    } else add(role, "cab_" + f, c, place);
  }
  mats(add);
  return taken;
}
