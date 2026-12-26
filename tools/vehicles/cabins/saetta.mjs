// saetta.mjs - what the cabin of Saetta keeps of its source model (tools/cabins/hook.mjs).
//
// The lining of the roof, of the windscreen pillars and round the quarter windows: these follow
// the openings of this very body. The seats, the tub, the dash and the door cards of the source
// have 700 triangles each and show it at arm's length, so they only gave the proportions to
// src/game/cabins/SaettaCabin.inl.
export const finishes = { cab_lining: [0.052, 0.051, 0.054], cab_frame: [0.024, 0.025, 0.028] };

// The fit of the outside, expansion.json: width 1942 to 1.94 m, hub 331 to the tyre, the two axles.
const place = (x, y, z) => [-x * 0.00099897, 0.311 + (y - 331) * 0.0011333, z * 0.00098636 + 0.28385];

export function cabin(add, s, parts) {
  for (const id of [74, 87, 88]) add("cab", "cab_lining", parts[id], place);       // roof, pillars
  for (const id of [15, 29, 30, 49, 50]) add("cab", "cab_frame", parts[id], place);  // window frames
}
