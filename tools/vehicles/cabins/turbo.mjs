// turbo.mjs - what HotHatch takes out of its source (see tools/cabins/hook.mjs).
// The front seats of the real car, the rests of the rear bench, and two clean cuts:
// the converter sorts skins by whole triangles, which left the edge of the roof and
// the shut line of the left door ragged.
const seat = 361; // the middle of the driver's seat in the source, mm

// Cut the triangles of a piece along the plane side(x, y, z) = 0, so that sorting by their middles is exact.
function cut(c, side) {
  const far = (i) => side(c.pos[3 * i], c.pos[3 * i + 1], c.pos[3 * i + 2]);
  const pos = [], normal = [], idx = [], ids = new Map();
  const old = (i) => {
    if (!ids.has(i)) {
      ids.set(i, pos.length / 3);
      for (let k = 0; k < 3; k++) { pos.push(c.pos[3 * i + k]); normal.push(c.normal[3 * i + k]); }
    }
    return ids.get(i);
  };
  const crossing = (i, j) => {
    const key = Math.min(i, j) + "/" + Math.max(i, j);
    if (!ids.has(key)) {
      const a = far(i), b = far(j), t = a / (a - b);
      ids.set(key, pos.length / 3);
      for (let k = 0; k < 3; k++) {
        pos.push(c.pos[3 * i + k] + (c.pos[3 * j + k] - c.pos[3 * i + k]) * t);
        normal.push(c.normal[3 * i + k] + (c.normal[3 * j + k] - c.normal[3 * i + k]) * t);
      }
    }
    return ids.get(key);
  };
  for (let n = 0; n < c.idx.length; n += 3) {
    const t = [c.idx[n], c.idx[n + 1], c.idx[n + 2]], over = t.map((i) => far(i) > 0);
    if (over[0] === over[1] && over[1] === over[2]) { idx.push(...t.map(old)); continue; }
    // Turn the corner that stands alone to the front, keeping the winding.
    const lone = over[0] === over[1] ? 2 : over[0] === over[2] ? 1 : 0;
    const [a, b, d] = [t[lone], t[(lone + 1) % 3], t[(lone + 2) % 3]];
    const p = crossing(a, b), q = crossing(a, d);
    idx.push(old(a), p, q, p, old(b), old(d), p, old(d), q);
  }
  c.pos = Float32Array.from(pos);
  c.normal = Float32Array.from(normal);
  c.idx = idx;
}

// The covers of the back meet along its creases: a flat middle, and between the shoulders
// a shield that narrows downwards. Half widths from the middle of the seat, by height.
const flat = 136, shieldTop = 1062, shieldFoot = 733, shieldWide = 116;
const shieldSide = (y) => 62 + (y - shieldFoot) * 0.36;
const front = (y, z) => z + 215 + (y - 550) * 0.39;

export function before(s, parts) {
  const part = (id) => parts.find((c) => c.id === id);
  cut(part(35), (x, y, z) => z - 280);
  cut(part(35), (x, y, z) => z + 1090);
  cut(part(37), (x, y, z) => z + 278);
  for (const side of [-1, 1]) {
    cut(part(37), (x) => x - side * 700);
    cut(part(15), (x) => x - seat - side * flat);
    cut(part(15), (x) => x - seat - side * shieldWide);
    cut(part(15), (x, y) => x - seat - side * shieldSide(y));
    cut(part(49), (x) => x - seat - side * 121);
  }
  cut(part(15), (x, y) => y - shieldTop);
  cut(part(15), (x, y) => y - shieldFoot);
  cut(part(15), (x, y, z) => front(y, z));
}

export const finishes = {
  cab_side: [0.034, 0.036, 0.041],    // leather of the bolsters
  cab_cloth: [0.083, 0.087, 0.096],   // the middle of cushion and back
  cab_yoke: [0.049, 0.052, 0.058],    // the shield between the shoulders
  cab_moulding: [0.021, 0.023, 0.027],
};

export function cabin(add, s, parts) {
  const part = (id) => parts.find((c) => c.id === id);
  for (const side of [-1, 1]) {
    // One seat for both places. The source has them at two heights; ours follow the hip.
    const place = (x, y, z) => [side * (0.36 + (x - seat) * 0.001), y * 0.001 - 0.065, z * 0.001 - 0.035];
    const off = (x) => Math.abs(x - seat);
    const shield = (x, y, z) => front(y, z) > 0 && y > shieldFoot && y < shieldTop && off(x) < Math.min(shieldWide, shieldSide(y));
    const middle = (x, y, z) => front(y, z) > 0 && y < 902 && off(x) < flat && !shield(x, y, z);
    add("cab", "cab_yoke", part(15), place, shield);
    add("cab", "cab_cloth", part(15), place, middle);
    add("cab", "cab_side", part(15), place, (x, y, z) => !middle(x, y, z) && !shield(x, y, z));
    const sit = (x, y, z) => Math.abs(x - seat) < 121 && y > 440;
    add("cab", "cab_cloth", part(49), place, sit);
    add("cab", "cab_side", part(49), place, (x, y, z) => !sit(x, y, z));
    add("cab", "cab_side", part(61), place);
    // Hinge cover, the inlays of the cushion and the belt lock.
    for (const id of [84, 166, 167]) add("cab", "cab_moulding", part(id), place);
    add("cab", "cab_moulding", part(122), place);
  }
  // The two rests that belong to the bench already in the body.
  for (const id of [66, 67]) add("cab", "cab_side", part(id), (x, y, z) => [x * 0.001, y * 0.001 - 0.003, z * 0.001 * 0.978 - 0.237]);
}
