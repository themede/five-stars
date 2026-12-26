// summit.mjs - the cabin of the Summit out of its own source model.
//
// The source is a complete left-hand-drive cabin that fits its own body, so everything
// fixed to the body (doors, sills, pillars, roof lining, the rear bench, the boot) stands
// where the outside stands. The driver of the game sits 25 cm further forward and 8 cm lower
// than the source has him: the front seats move as they are, the dash and the console are
// drawn towards the driver's points and run out to nothing at the foot of the windscreen.
//
// Pieces are the numbers of parts.mjs. Exact doubles and lettering are left out.
const { max, min, abs, cos, sin, hypot } = Math;
const smooth = (t) => { t = max(0, min(1, t)); return t * t * (3 - 2 * t); };
const list = (text) => new Set(text.trim().split(/\s+/).flatMap((r) => { const [a, b = a] = r.split("-").map(Number); return Array.from({ length: b - a + 1 }, (_, i) => a + i); }));

// What is seen from inside and not from outside ...
const taken = list(`9 11-12 19 22-23 27-34 37-40 44 46-47 49 51-54 58-59 62-72 75 77-82 84-85 87-91 93-98 100-102
  107 109 111-112 114-125 128-129 131-135 137-140 143-144 148-153 157-160 163-164 166 173-174 183 185 188 190
  193-194 205-209 211 215-220 222-225 233 241-247 257-266 275 277-278 280-283 286 293-294 297-298 303-310 314
  317-321 323-324 336 340-341 344-345 348-350 360 371-372 375-382 386-387 389-393 398-399 403 407 409-411
  422-423 429-431 434-435 438-439 442-443 445-446 449-451 454-459 466-469 471-472 474-484 487-488 493-494
  498-500 507-509 511-512 522 546 554-556 559 563-564 576-578 600-603 610-613 615-616 626 633-635 639 655-657
  660-661 665 667-671 673-682 686-692 710-712 721-725 730-731 739 742 750-753 755 757 777-779 785-786 788-795
  826-828 830-831 834 856-857 862-870 872-873 883-885 900-904 965-966 977-978 1056-1057 1065 1080-1082 1084-1087
  1090-1093 1095-1097 1105-1106 1109-1136 1155-1163 1178 1181-1193 1195-1201 1206-1214 1223-1224 1229-1230
  1240-1241 1408-1413 1420-1422`);
// ... and what nobody sees any more once that stands there: doubles, backs of things, the
// black screens our own displays replace, the letters on the wheel.
const hidden = list(`48 50 76 83 99 110 113 170 189 195-196 210 234-235 267-269 287 295-296 316 322 335 337 406 432-433
  440-441 444 523 547 552-553 557-558 614 664 672 699 713 743-744 754 758 774 784 800-802 874-881 920-963 1083
  1100-1101 1137-1140 1153-1154 1414-1418 1423-1427`);

const wheel = list("27-28 38 64 90 107 115-116 118 166 207 218 246-247 298 303-304 487-488 711-712 730-731");
const column = list("93 137 140 219-220 264-265 429 431");
const lever = list("382 665 739 755");
const seats = list(`19 22-23 46 80-81 85 122-123 131-132 222 398-399 455-458 498 500 507-508 576 600-603 610-611
  681-682 688 724-725 1122-1123 1156-1159 1229-1230`);
const pedals = { brake: list("454 472"), gas: list("193 430") };

export const finishes = {
  cab_dash: [.0210, .0220, .0240],     // grained soft top
  cab_band: [.0600, .0560, .0520],     // the stitched band across, armrests
  cab_lower: [.0240, .0250, .0270],
  cab_plastic: [.0280, .0290, .0310],
  cab_piano: [.0065, .0075, .0095],
  cab_brush: [.1500, .1550, .1620],
  cab_satin: [.4600, .4750, .4900],
  cab_rim: [.0300, .0310, .0330],
  cab_seat: [.0360, .0360, .0380],
  cab_insert: [.0460, .0460, .0480],
  cab_liner: [.4000, .3900, .3650],
  cab_carpet: [.0300, .0300, .0320],
  cab_belt: [.0170, .0175, .0190],
  cab_mesh: [.0120, .0125, .0135],
  cab_red: [.4500, .0120, .0100],
  cab_stitch: [.3000, .2850, .2600],
  cab_glass: [.3900, .5200, .6300],    // the mirror
};

// The maker's letters: doors, tailgate, nose. And the lamps in the mirrors, which lie in their lenses.
const letters = list(`35-36 346-347 361-363 366-367 495-496 666 718-720 749 756 787 849 871 918-919 964 1102-1104
  1180 1222 1234-1239 648-649`);
// The source keeps the normals of its shell pointing inwards, and the converter turns them round
// (s.flip). These few were right to begin with, so the tailgate, its handle and the spoiler came
// out facing the boot: the game does not draw a back, and there was a hole between the lamps.
const upright = [8, 214, 45, 292];

export function before(s, parts) {
  s.skip = [...(s.skip ?? []), ...letters];
  for (const id of upright) parts[id].normal = parts[id].normal.map((v) => -v);
  s.mirror = [...(s.mirror ?? []), 6];           // the glass of the outside mirrors was black
  s.chrome = [...(s.chrome ?? []), 5];           // the frames of the seven slots, the strips under the windows
  // The converter takes small things on the centreline for badges; here they are the honeycomb
  // of the middle slot. It asks ax, nothing else does for these.
  for (const c of parts) if (c.ax < 116 && c.z > 2050 && c.y > 815 && c.y < 935) c.ax = 116;
  // Only the near model: the traffic keeps what it had.
  s.detailSkip = [...(s.detailSkip ?? []), ...taken, ...hidden];
}

// ---- places ------------------------------------------------------------------------------
const K = [.0010412027, .0010608629, .0010136364], Y0 = -.0460323575, Z0 = -.1194185273;
const base = (x, y, z) => [-x * K[0], y * K[1] + Y0, z * K[2] + Z0];
const shift = (x, y, z, dy, dz) => { const p = base(x, y, z); return [p[0], p[1] + dy, p[2] + dz]; };
const HIP = [-.3553, .65959, -.01];
const dash = (x, y, z) => shift(x, y, z, -.10 * (1 - smooth((z - 660) / 380)), .145 * (1 - smooth((z - 480) / 530)));
function middle(x, y, z) {
  if (z >= 480) return dash(x, y, z);
  return shift(x, y, z, -.08 - .02 * smooth((z - 250) / 200), .145 + .075 * max(0, min(1, (150 - z) / 600)));
}
function columnPlace(x, y, z) {
  const a = dash(x, y, z), b = shift(x, y, z, -.105, .148), t = smooth((z - 520) / 160);
  return a.map((v, k) => b[k] + (v - b[k]) * t - (k === 0 ? .0044 * (1 - t) : 0));
}
function seat(x, y, z) {
  const p = shift(x, y, z, -.08, .25);
  // The cushion is a little shorter: the pedals of the game are nearer.
  p[2] -= max(0, z + 100) * K[2] * .16 * smooth((900 - y) / 120);
  return p;
}
// The foot of the pillar's lining goes with the dash, down and forward, which is the way the
// pillar itself runs: it only becomes longer.
function lining(x, y, z) {
  const w = smooth((1360 - y) / 180) * smooth((z - 440) / 110), a = base(x, y, z), b = dash(x, y, z);
  return a.map((v, k) => v + (b[k] - v) * w - (k === 1 ? .006 * w : 0));
}
const carpet = (x, y, z) => shift(x, y, z, .05 * smooth((z - 150) / 300), 0);
const TILT = .4371, RIM = .1965 / 191.54;
function steer(x, y, z) {
  const dy = y - 1085, dz = z - 356;
  return [(x - 337) * RIM, (cos(TILT) * dy + sin(TILT) * dz) * RIM, (sin(TILT) * dy - cos(TILT) * dz + 4) * RIM];
}
const pedal = (from, to) => { const b = base(...from); return (x, y, z) => base(x, y, z).map((v, k) => v - b[k] + to[k]); };
const brake = pedal([292, 565, 828], [HIP[0] - .13, HIP[1] - .144, HIP[2] + .664]);
const gas = pedal([154, 555, 873], [HIP[0] + .10, HIP[1] - .134, HIP[2] + .684]);
export const LEVER = [-4, 850, 354];
const gate = middle(...LEVER);
const knob = (x, y, z) => middle(x, y, z).map((v, k) => v - gate[k]);

function placeOf(c) {
  const [x, y, z] = c.mid, id = c.id, node = Number(c.name.slice(7));
  if (wheel.has(id)) return ["steer", steer];
  if (lever.has(id)) return ["lever", knob];
  if (column.has(id)) return ["cab", columnPlace];
  if (seats.has(id)) return ["cab", seat];
  if (pedals.brake.has(id)) return ["cab", brake];
  if (pedals.gas.has(id)) return ["cab", gas];
  if (id === 30) return ["cab", carpet];
  if (id === 9) return ["cab", lining];
  if (y > 1290 || c.mat === 14 || id === 9 || id === 11 || id === 12) return ["cab", base];
  if (abs(x) > 640 && z > -200 && (z < 600 || id === 794 || id === 795) && ![20, 35].includes(node)) return [x > 0 ? "cab_door_l" : "cab_door_r", base];
  if (z > 440 && y < 1290) return ["cab", dash];
  if (abs(x) < 175 && z > -480 && y < 1000) return ["cab", middle];
  if (z > 250 && abs(x) < 640) return ["cab", dash];
  return ["cab", base];
}

// ---- finishes ----------------------------------------------------------------------------
const bandPieces = list("63 208 233 257 188 190 58");
function finishOf(c) {
  const id = c.id, [x, y, z] = c.mid;
  if (c.mat === 14) {
    if ([30, 37, 65, 66, 150].includes(id)) return "carpet";
    if ([612, 613, 639, 686, 687, 826].includes(id)) return "belt";
    return "liner";
  }
  if (c.mat === 5) return id === 978 ? "glass" : "satin";
  if (c.mat === 0) return [507, 508, 655, 656, 657].includes(id) ? "red" : [1080, 1081, 1082, 1084].includes(id) ? "mesh" : "piano";
  if (c.mat === 10) return [451, 522].includes(id) ? "brush" : [62, 70].includes(id) ? "piano" : "plastic";
  if ([27, 28, 90, 107].includes(id)) return "rim";
  if (bandPieces.has(id)) return "band";
  if ([33, 38, 98, 100, 101, 102].includes(id)) return "dash";
  if (c.name.endsWith("_22") || [22, 23, 80, 81, 131, 132, 151].includes(id)) return "seat";
  return "lower";
}

// ---- seams -------------------------------------------------------------------------------
// The upholstery panels of the source are smoothed one by one, so a panel is what hangs
// together by position and normal, and its border is where the real one is sewn.
const at = (c, i) => [c.pos[3 * i], c.pos[3 * i + 1], c.pos[3 * i + 2]];
const normalAt = (c, i) => [c.normal[3 * i], c.normal[3 * i + 1], c.normal[3 * i + 2]];
function panels(c) {
  const key = (i) => at(c, i).map((v) => Math.round(v * 5)).join() + "/" + normalAt(c, i).map((v) => Math.round(v * 12)).join();
  const up = new Map(), find = (a) => { while (up.get(a) !== a) a = up.get(a); return a; };
  for (const i of c.idx) if (!up.has(key(i))) up.set(key(i), key(i));
  for (let i = 0; i < c.idx.length; i += 3) for (const k of [1, 2]) up.set(find(key(c.idx[i + k])), find(key(c.idx[i])));
  const all = new Map();
  for (let i = 0; i < c.idx.length; i += 3) {
    const a = find(key(c.idx[i]));
    if (!all.has(a)) all.set(a, []);
    all.get(a).push(c.idx[i], c.idx[i + 1], c.idx[i + 2]);
  }
  return [...all.values()].map((idx) => ({ ...c, idx })).sort((a, b) => b.idx.length - a.idx.length);
}
const sub = (a, b) => a.map((v, k) => v - b[k]), mix = (a, b, t) => a.map((v, k) => v + (b[k] - v) * t);
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const unit = (a) => { const l = hypot(...a) || 1; return a.map((v) => v / l); };
// Thread along the border of a panel, `inset` mm inside it: a stitch every `pitch` mm.
function thread(c, inset, wanted = () => true, { pitch = 9, long = 6, wide = 1.5, lift = .7 } = {}) {
  const key = (i) => at(c, i).map((v) => Math.round(v * 5)).join(), edges = new Map();
  for (let i = 0; i < c.idx.length; i += 3) for (let k = 0; k < 3; k++) {
    const a = c.idx[i + k], b = c.idx[i + (k + 1) % 3], o = c.idx[i + (k + 2) % 3], id = [key(a), key(b)].sort().join("|");
    if (key(a) === key(b)) continue;
    if (edges.has(id)) edges.set(id, null); else edges.set(id, [a, b, o]);
  }
  const next = new Map();
  for (const e of edges.values()) if (e && wanted(...mix(at(c, e[0]), at(c, e[1]), .5))) for (const [a, b] of [[e[0], e[1]], [e[1], e[0]]]) {
    if (!next.has(key(a))) next.set(key(a), []);
    next.get(key(a)).push({ from: a, to: b, inner: e[2], e });
  }
  const used = new Set(), out = { pos: [], normal: [], idx: [] };
  const lay = (chain) => {
    let rest = pitch * .5;
    for (const s of chain) {
      const a = at(c, s.from), b = at(c, s.to), l = hypot(...sub(b, a)), along = unit(sub(b, a));
      const n = unit(mix(normalAt(c, s.from), normalAt(c, s.to), .5)), inward = cross(n, along);
      const side = inward[0] * (at(c, s.inner)[0] - a[0]) + inward[1] * (at(c, s.inner)[1] - a[1]) + inward[2] * (at(c, s.inner)[2] - a[2]) < 0 ? -1 : 1;
      for (; rest < l; rest += pitch) {
        const m = mix(a, b, rest / l).map((v, k) => v + inward[k] * inset * side + n[k] * lift), o = out.pos.length / 3;
        for (const [u, w] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) {
          out.pos.push(...m.map((v, k) => v + along[k] * u * long / 2 + inward[k] * w * wide / 2));
          out.normal.push(...n);
        }
        out.idx.push(o, o + 1, o + 2, o, o + 2, o + 3);
      }
      rest -= l;
    }
  };
  // Start at loose ends, then the closed loops.
  const starts = [...next.values()].sort((a, b) => a.length - b.length);
  for (const s of starts) for (let step = s.find((q) => !used.has(q.e)); step; step = s.find((q) => !used.has(q.e))) {
    const chain = [];
    while (step) { used.add(step.e); chain.push(step); step = (next.get(key(step.to)) ?? []).find((q) => !used.has(q.e)); }
    lay(chain);
  }
  return out;
}

// The knob slides over a boot that stands still: the top of the boot is drawn in, and a fold
// of leather that goes with the knob lies over it, wide enough for the travel.
const boot = (x, y, z) => { const t = .4 * smooth((y - 832) / 12); return middle(x + (-4 - x) * t, y, z + (353 - z) * t); };
function fold() {
  const rings = [[850, -4, 353.5, 16.5, 16], [842, -4, 352, 19.5, 19.5], [833, -4, 350, 24.5, 28], [826, -4, 348, 27.5, 33],
    [822, -4, 347, 28.5, 35], [819.5, -4, 346.5, 27, 33.5], [820, -4, 346.5, 23, 29]];
  const n = 28, out = { pos: [], normal: [], idx: [] }, bow = (v) => Math.sign(v) * abs(v) ** .8;
  const on = (k, i) => { const [y, cx, cz, rx, rz] = rings[max(0, min(rings.length - 1, k))], a = i / n * 2 * Math.PI; return [cx + rx * bow(cos(a)), y, cz + rz * bow(sin(a))]; };
  for (let k = 0; k < rings.length; k++) for (let i = 0; i < n; i++) {
    out.pos.push(...on(k, i));
    out.normal.push(...unit(cross(sub(on(k, i + .5), on(k, i - .5)), sub(on(k + 1, i), on(k - 1, i))).map((v) => -v)));
  }
  for (let k = 0; k + 1 < rings.length; k++) for (let i = 0; i < n; i++) {
    const a = k * n + i, b = k * n + (i + 1) % n;
    out.idx.push(a, b, b + n, a, b + n, a + n);
  }
  return out;
}

export function cabin(add, s, parts) {
  // The normals of this source look into the metal (`flip` in expansion.json).
  const turned = new Map(), out = (c) => {
    if (!turned.has(c.normal)) turned.set(c.normal, c.normal.map((v) => -v));
    return { ...c, normal: turned.get(c.normal) };
  };
  for (const id of taken) {
    const c = out(parts[id]), [role, place] = placeOf(c), sew = (part) => add(role, "cab_stitch", part, place);
    if ([22, 23, 80, 81].includes(id)) {
      // Front seats: the middle panels are perforated, thread along their borders.
      for (const p of panels(c)) {
        const x = p.idx.map((i) => abs(p.pos[3 * i])), z = p.idx.map((i) => p.pos[3 * i + 2]), y = p.idx.map((i) => p.pos[3 * i + 1]);
        const w = max(...x) - min(...x), front = max(...z);
        const insert = p.idx.length > 150 && p.idx.length < 600 && w > 290 && (id < 80 ? front > -230 && min(...y) < 700 : max(...y) > 690);
        add(role, insert ? "cab_insert" : "cab_seat", p, place);
        if (insert) sew(thread(p, -5));
      }
      continue;
    }
    if (id === 872) { add("cab", "cab_rim", c, boot); add("lever", "cab_rim", fold(), knob); continue; }
    // The rear bench: its backs are pieces of their own, its cushions one panel of four.
    if (id === 128 || id === 129) { add(role, "cab_insert", c, place); sew(thread(c, -5)); continue; }
    if (id === 314 || id === 323) {
      for (const p of panels(c)) {
        const insert = p.idx.length === 255;
        add(role, insert ? "cab_insert" : "cab_seat", p, place);
        if (insert) sew(thread(p, -5));
      }
      continue;
    }
    add(role, "cab_" + finishOf(c), c, place);
    // The band across the dash: a double seam where its two halves meet.
    if (id === 257) sew(thread(c, 5, (x, y, z) => y < 1062 && z < 590 && x < -190 && x > -672));
    if (id === 63) sew(thread(c, 5, (x, y, z) => y > 1030 && z < 590 && x < -190 && x > -672));
  }
  if (process.env.SUMMIT_POINTS) for (const id of [1414, 407, 834, 494, 978, 217, 872]) {
    const c = parts[id], p = [...new Set(c.idx)].map((i) => [0, 1, 2].map((k) => c.pos[3 * i + k])), put = placeOf(c)[1];
    const f = (q) => put(...q).map((v) => v.toFixed(4)).join(" ");
    const top = p.reduce((a, b) => (b[1] > a[1] ? b : a)), low = p.reduce((a, b) => (b[1] < a[1] ? b : a));
    console.log(id, "middle", f(c.mid), "| top", f(top), "| low", f(low), "| x", (-c.hi[0] * K[0]).toFixed(4), (-c.lo[0] * K[0]).toFixed(4));
  }
  if (process.env.SUMMIT_POINTS) console.log("lever at", gate.map((v) => v.toFixed(4)).join(" "));
}
