// trail.mjs - what the SUV's cabin keeps of its source model (tools/cabins/hook.mjs).
//
// The source has a complete cabin, but every pad in it is a box of a hundred triangles and the
// dash is six flat faces. Its lining is worth keeping: pillars, rails over the windows and the
// inside of the windscreen frame follow the openings of this very shell. They come back as
// painted metal, everything else is made anew in src/game/cabins/SUVCabin.inl from the same
// proportions. The body is a mirror image of the source already (prepare-fleet.mjs keeps x and
// turns z round), so its right-hand drive stands on the left here without another turn.
const lining = [34, 68];
const gone = [
  ...lining,
  151, 152, 153, 160, 161, 162, 163, 164, 165, 157,       // seats and the box under the front ones
  172, 173, 199, 200, 401, 402, 611, 612, 613, 614,       // side benches
  196, 108,                                               // toe board and floor
  389, 442, 227, 228, 628, 440, 441, 626, 627, 166,       // inside of the four doors and of the tail door
  // Every pane is in the source twice. The converter drops the second one on the right only,
  // so the glass on the left was darker, and half of the window in the tail door with it.
  212, 232, 233, 234, 235, 236, 246,
];

// The traffic model keeps its coarse seats, only the near one loses them. The converter bakes
// the near model from a copy of `s` when s.detailSkip is there; the first twelve cars have no
// other way to leave a piece out of it, so the copying itself (a getter) empties them.
const kept = new Map();
export function before(s, parts) {
  s.detailSkip = [];
  Object.defineProperty(s, "strip", {
    enumerable: true,
    get() {
      for (const id of gone) {
        if (!kept.has(id)) kept.set(id, { ...parts[id] });
        parts[id].idx = parts[id].idx.slice(0, 0);
      }
      return true;
    },
  });
}

// The fit of the body in Design::fleet: 1.98 m wide, wheelbase 2.85 m, 1.91 m high.
const place = (x, y, z) => [
  x * 0.001 * (1.98 / 1.559),
  0.387 + (y - 336) * 0.001 * ((1.91 - 0.387) / (1.772 - 0.336)),
  1.3395 + (z - 1586) * 0.001 * (2.85 / 2.623),
];

// Painted in the colour of the car: SUVCabin.inl moves this finish over to the shell.
export const finishes = { cab_body: [0.9, 0.05, 0.9] };
export function cabin(add) {
  for (const id of lining) add("cab", "cab_body", kept.get(id), place);
}
