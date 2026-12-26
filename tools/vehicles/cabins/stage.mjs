// stage.mjs - what Rally takes out of its source model for the cabin (tools/cabins/hook.mjs).
//
// The source has a whole left-hand-drive cabin, coarse and with every small part in it
// twice, one material over the other. Taken: the skin of the dash, the arc across it, the
// buckets and the rear bench, each one refined below. Everything with a scale, a lamp or a
// hand on it, the console, the doors' inside and the lining are src/game/cabins/RallyCabin.inl.
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const unit = (v) => { const l = Math.hypot(...v) || 1; return v.map((x) => x / l); };
const clamp = (x) => Math.min(1, Math.max(0, x));
const smooth = (x) => clamp(x) ** 2 * (3 - 2 * clamp(x));

// Loop subdivision with creases: an edge stays sharp where the two faces meet at more than
// `sharp` degrees; open borders keep their line. The source shades nearly every facet on its
// own, so its normals say nothing: they are made anew and split along the sharp edges only.
// `pin` leaves open borders where they are: two sheets that touch there stay together.
export function refine(part, levels = 1, sharp = 50, face = null, pin = false) {
  const ids = new Map(), at = [];
  let tri = [];                                     // [a, b, c] of welded points
  const weld = (i) => {
    const p = [0, 1, 2].map((k) => part.pos[3 * i + k]), key = p.map((x) => Math.round(x * 20)).join();
    if (!ids.has(key)) { ids.set(key, at.length); at.push(p); }
    return ids.get(key);
  };
  for (let i = 0; i < part.idx.length; i += 3) {
    const src = [part.idx[i], part.idx[i + 1], part.idx[i + 2]], t = src.map(weld);
    if (t[0] === t[1] || t[1] === t[2] || t[2] === t[0]) continue;
    const n = src.map((j) => [0, 1, 2].map((k) => part.normal[3 * j + k]));
    const face = cross(sub(at[t[1]], at[t[0]]), sub(at[t[2]], at[t[0]]));
    // Wound the way it is shaded, so that a neighbour is recognised by its direction.
    if (dot(face, n[0]) + dot(face, n[1]) + dot(face, n[2]) < 0) { t.reverse(); }
    tri.push(t);
  }
  let points = at;
  // Most pieces are in the file with their back as well, every triangle twice. One side is
  // kept, turned the same way all over, and then outwards (or towards `face` for a sheet).
  const once = new Map();
  for (const t of tri) { const q = [...t].sort((a, b) => a - b).join(); if (!once.has(q)) once.set(q, t); }
  if (once.size < tri.length * .75) {
    tri = [...once.values()];
    const beside = new Map(), done = new Uint8Array(tri.length), name = (a, b) => (a < b ? a + "_" + b : b + "_" + a);
    tri.forEach((t, f) => { for (let k = 0; k < 3; k++) { const q = name(t[k], t[(k + 1) % 3]); (beside.get(q) ?? beside.set(q, []).get(q)).push(f); } });
    for (let first = 0; first < tri.length; first++) {
      if (done[first]) continue;
      const patch = [first]; done[first] = 1;
      for (let i = 0; i < patch.length; i++) { const t = tri[patch[i]]; for (let k = 0; k < 3; k++) {
        const a = t[k], b = t[(k + 1) % 3], next = beside.get(name(a, b));
        if (next.length === 2) for (const g of next) if (!done[g]) { const u = tri[g], j = u.indexOf(a); if (u[(j + 1) % 3] === b) u.reverse(); done[g] = 1; patch.push(g); }
      } }
      // A cushion is nearly closed: from its outside a ray leaves freely or through an even
      // number of walls, from its inside it does not.
      let sum = 0;
      const step = face ? 1 : Math.max(1, Math.floor(patch.length / 15));
      for (let i = 0; i < patch.length; i += step) {
        const [a, b, d] = tri[patch[i]].map((i) => at[i]), n = cross(sub(b, a), sub(d, a));
        if (face) { sum += dot(n, face); continue; }
        const from = a.map((x, k) => .34 * x + .35 * b[k] + .31 * d[k]);
        let ahead = 0, behind = 0;
        for (const t of tri) if (t !== tri[patch[i]]) {
          const [q, v, w] = [at[t[0]], sub(at[t[1]], at[t[0]]), sub(at[t[2]], at[t[0]])], h = cross(n, w), det = dot(v, h);
          if (Math.abs(det) < 1e-9) continue;
          const r = sub(from, q), u = dot(r, h) / det, g = cross(r, v), e = dot(n, g) / det;
          if (u >= 0 && e >= 0 && u + e <= 1) dot(w, g) / det > 0 ? ahead++ : behind++;
        }
        sum += (ahead ? 0 : 2) - (behind ? 0 : 2) + (behind % 2) - (ahead % 2);
      }
      if (sum < 0) for (const f of patch) tri[f].reverse();
    }
  }
  const key = (a, b) => (a < b ? a * 4194304 + b : b * 4194304 + a);
  let hard = new Set();
  const edgesOf = () => {
    const e = new Map();
    tri.forEach((t, f) => { for (let k = 0; k < 3; k++) { const q = key(t[k], t[(k + 1) % 3]); if (!e.has(q)) e.set(q, []); e.get(q).push([f, k]); } });
    return e;
  };
  const faceN = (t) => unit(cross(sub(points[t[1]], points[t[0]]), sub(points[t[2]], points[t[0]])));
  const cos = Math.cos((sharp * Math.PI) / 180);
  for (const [q, use] of edgesOf()) {
    if (use.length !== 2) { hard.add(q); continue; }
    const [[f, k], [g, j]] = use;
    // The same edge runs the other way in the neighbour.
    if (tri[f][k] !== tri[g][(j + 1) % 3] || dot(faceN(tri[f]), faceN(tri[g])) < cos) hard.add(q);
  }
  for (let level = 0; level < levels; level++) {
    const edges = edgesOf(), held = new Set(), near = points.map(() => new Set()), rims = points.map(() => []), next = [], mid = new Map(), hardNext = new Set();
    for (const q of edges.keys()) {
      const b = q % 4194304, a = (q - b) / 4194304;
      near[a].add(b); near[b].add(a);
      if (hard.has(q)) { rims[a].push(b); rims[b].push(a); }
      if (pin && edges.get(q).length === 1) { held.add(a); held.add(b); }
    }
    points.forEach((p, i) => {
      const n = near[i].size, r = rims[i];
      if (!n || held.has(i)) { next.push(p); return; }
      if (r.length === 2) next.push(p.map((x, k) => .75 * x + .125 * (points[r[0]][k] + points[r[1]][k])));
      else if (r.length) next.push(p);
      else { const w = n === 3 ? 3 / 16 : 3 / (8 * n); next.push(p.map((x, k) => (1 - n * w) * x + w * [...near[i]].reduce((s, j) => s + points[j][k], 0))); }
    });
    for (const [q, use] of edges) {
      const b = q % 4194304, a = (q - b) / 4194304, m = next.length;
      mid.set(q, m);
      if (hard.has(q)) { next.push(points[a].map((x, k) => (x + points[b][k]) / 2)); hardNext.add(key(a, m)); hardNext.add(key(m, b)); }
      else { const o = use.map(([f, k]) => tri[f][(k + 2) % 3]); next.push(points[a].map((x, k) => .375 * (x + points[b][k]) + .125 * (points[o[0]][k] + points[o[1]][k]))); }
    }
    const small = [];
    for (const [a, b, c] of tri) { const ab = mid.get(key(a, b)), bc = mid.get(key(b, c)), ca = mid.get(key(c, a)); small.push([a, ab, ca], [b, bc, ab], [c, ca, bc], [ab, bc, ca]); }
    points = next; tri = small; hard = hardNext;
  }
  // One normal for the corners of a point that hang together without a sharp edge between.
  const root = tri.flatMap((_, f) => [3 * f, 3 * f + 1, 3 * f + 2]);
  const find = (i) => { while (root[i] !== i) i = root[i] = root[root[i]]; return i; };
  for (const [q, use] of edgesOf()) if (!hard.has(q) && use.length === 2) {
    const [[f, k], [g, j]] = use, n = (k + 1) % 3, m = (j + 1) % 3;
    root[find(3 * f + k)] = find(3 * g + m); root[find(3 * f + n)] = find(3 * g + j);
  }
  const sum = new Map();
  tri.forEach((t, f) => {
    const n = faceN(t);
    for (let k = 0; k < 3; k++) {
      const u = unit(sub(points[t[(k + 1) % 3]], points[t[k]])), v = unit(sub(points[t[(k + 2) % 3]], points[t[k]]));
      const w = Math.acos(Math.min(1, Math.max(-1, dot(u, v)))), r = find(3 * f + k), s = sum.get(r) ?? { p: t[k], n: [0, 0, 0] };
      for (let c = 0; c < 3; c++) s.n[c] += n[c] * w;
      sum.set(r, s);
    }
  });
  const out = { pos: [], normal: [], idx: [] }, put = new Map();
  tri.forEach((t, f) => { for (let k = 0; k < 3; k++) {
    const r = find(3 * f + k);
    if (!put.has(r)) { put.set(r, out.pos.length / 3); out.pos.push(...points[sum.get(r).p]); out.normal.push(...unit(sum.get(r).n)); }
    out.idx.push(put.get(r));
  } });
  return out;
}

// Cuts a piece along `field` = 0 and `field` = `line` (millimetres) into what is outside,
// the line of stitching and what is inside, so that a seam is a line and not a row of teeth.
// `front` tells by the normal which side of the cushion is upholstered.
export function upholster(part, field, line, front) {
  const out = [0, 1, 2].map(() => ({ pos: part.pos, normal: part.normal, idx: [] }));
  const at = (i) => part.pos.slice(3 * i, 3 * i + 3);
  const cut = (poly, limit) => {
    const low = [], high = [];
    poly.forEach((a, k) => {
      const b = poly[(k + 1) % poly.length], u = field(...at(a)) - limit, v = field(...at(b)) - limit;
      (u < 0 ? low : high).push(a);
      if (u < 0 === v < 0) return;
      const t = u / (u - v), id = part.pos.length / 3;
      for (const list of [part.pos, part.normal]) for (let c = 0; c < 3; c++) list.push(list[3 * a + c] + t * (list[3 * b + c] - list[3 * a + c]));
      low.push(id); high.push(id);
    });
    return [low, high];
  };
  const emit = (poly, to) => { for (let k = 2; k < poly.length; k++) out[to].idx.push(poly[0], poly[k - 1], poly[k]); };
  for (let i = 0; i < part.idx.length; i += 3) {
    const t = [part.idx[i], part.idx[i + 1], part.idx[i + 2]];
    const n = unit([0, 1, 2].map((c) => t.reduce((s, j) => s + part.normal[3 * j + c], 0)));
    if (!front(n)) { emit(t, 0); continue; }
    const [bolster, rest] = cut(t, 0), [seam, middle] = cut(rest, line);
    emit(bolster, 0); emit(seam, 1); emit(middle, 2);
  }
  return out;
}

// The same piece `mm` further in: it stands behind the pleats, where the sheets of the
// source do not quite meet, so that a pleat is a fold and not a slit to the outside.
export function lining(part, mm) {
  return { ...part, pos: part.pos.map((x, i) => x - mm * part.normal[i]) };
}

// The fit of the outside in CarDesign.inl (Design::fleet), metres.
const X = (x) => -x * .0009917, Y = (y) => .32 + (y - 315) * .00102334, Z = (z) => 1.1352 + (z - 1252) * .00101936;

export const finishes = {
  cab_dash: [.040, .043, .048],     // the skin of the dash
  cab_arc: [.40, .42, .45],         // the arc across it, satin silver
  cab_frame: [.075, .080, .088],    // the frames of the dials and of the stack
  cab_black: [.017, .019, .023],    // vents, the funnel round the dials
  cab_hide: [.046, .049, .056],     // bolsters
  cab_insert: [.020, .047, .155],   // the middle of the seats, blue suede
  cab_seam: [.52, .020, .022],      // red stitching
};

// Small parts of the cabin the source has a second time in the material of the outside.
const LOOSE = [245, 260, 369, 396, 594, 660, 661, 677, 706, 707, 708, 715, 716, 289, 292, 293, 309, 312, 317, 366, 401, 403, 404, 452, 453, 458];
export function before(s, parts) {
  const twin = (c) => parts.some((d) => d.mat === 3 && Math.abs(d.x - c.x) < 2 && Math.abs(d.y - c.y) < 2 && Math.abs(d.z - c.z) < 2 && Math.abs(d.w - c.w) < 3);
  const inner = parts.filter((c) => LOOSE.includes(c.id) || (c.mat === 5 && twin(c)));
  // The traffic model is baked first and must stay as it was. The list of the near model is
  // read right before the second bake: that is when these pieces turn into parts of the cabin.
  s.detailSkip = [];
  Object.defineProperty(s, "skip", { enumerable: true, get() { for (const c of inner) c.mat = 3; return []; } });
}

export function cabin(add, s, parts) {
  // The dash stands further from the driver than in the source and keeps its seam at the
  // glass; its dials move sideways to be behind the wheel, and the stack to the middle.
  const aside = (a) => (a < -.245 ? .044 * smooth((a + .72) / .16) : a < .10 ? .044 - .026 * smooth((a + .245) / .115) : .018 * (1 - smooth((a - .16) / .44)));
  const dash = (x, y, z) => { const a = X(x), d = Z(z); return [a + aside(a), Y(y), d + .06 * (1 - smooth((d - .36) / .38))]; };
  const put = (finish, ids, levels = 1, sharp = 50) => { for (const i of ids) add("cab", finish, refine(parts[i], levels, sharp, [0, .3, -1]), dash); };
  put("cab_dash", [3]);
  put("cab_arc", [14, 57], 2);
  put("cab_black", [25], 1, 70);
  put("cab_frame", [20, 74]);

  // Buckets: leather bolsters, suede in the middle, a red seam between.
  const smoothSeat = (i) => refine(parts[i], 2, 60, null, true);
  for (const [back, cushion, shift] of [[6, 18, .022], [7, 19, -.012]]) {
    const mid = parts[back].x, seat = (x, y, z) => [X(x) + shift, Y(y), Z(z) + .12];
    const b = upholster(smoothSeat(back), (x, y) => Math.min(104 - 24 * smooth((y - 700) / 190) - 14 * smooth((620 - y) / 140) - Math.abs(x - mid), 905 - y), 3.4, (n) => n[2] > .12);
    const c = upholster(smoothSeat(cushion), (x, y, z) => Math.min(98 + 16 * smooth((z + 120) / 300) - Math.abs(x - mid), 186 - z), 3.4, (n) => n[1] > .35);
    for (const [i, top] of [[back, 905], [cushion, 2000]]) {
      const q = upholster(lining(refine(parts[i], 0, 80), 5), (x, y) => Math.min(96 - Math.abs(x - mid), top - y), 0, (n) => (i === back ? n[2] > .12 : n[1] > .35));
      add("cab", "cab_hide", q[0], seat); add("cab", "cab_insert", q[2], seat);
    }
    for (const p of [b, c]) ["cab_hide", "cab_seam", "cab_insert"].forEach((f, k) => add("cab", f, p[k], seat));
  }
  for (const i of [60, 61]) add("cab", "cab_black", refine(parts[i], 1, 60), (x, y, z) => [X(x) + (i === 60 ? .022 : -.012), Y(y), Z(z) + .12]);
  const bench = refine(parts[12], 1, 60, [0, .6, 1], true), rear = (x, y, z) => [X(x) * .925, Y(y), Z(z)];
  const r = upholster(bench, (x, y) => Math.min(152 - Math.abs(Math.abs(x + 13) - 385), 880 - y), 3.4, (n) => n[2] > .2 || n[1] > .5);
  ["cab_hide", "cab_seam", "cab_insert"].forEach((f, k) => add("cab", f, r[k], rear));
  for (const i of [98, 139, 140]) add("cab", "cab_hide", refine(parts[i], 2, 70), rear);
}
