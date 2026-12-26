// regent.mjs - the large soft pieces of the Regent's cabin out of its source model.
// The dash, the wheel and everything with an edge are drawn in RegentCabin.inl.
// tub, lining and door cards sit in the frame of the outer shell, so they close it exactly.
const sx = 1.98 / 1581, sy = (1.6 - 0.365) / (1282 - 346), sz = 5.39 / 4400;
const origin = 1.454 * (5.39 / 4.4) - (1 - 0.527) * 3.27932;
export const shell = (x, y, z) => [-x * sx, 0.365 + (y - 346) * sy, z * sz - origin];

export const finishes = {
  cab_hide: [0.72, 0.59, 0.405],
  cab_roof: [0.63, 0.545, 0.415],
};
const front = [172, 173], back = [180, 181];   // cards of the doors; what stands on them is drawn
// Part 174 is a stray sheet behind one half of the grille: without it both halves are open.
export function before(s) {
  s.skip = [...(s.skip ?? []), 174];
}
export function cabin(add, s, parts) {
  // The tub is one piece: pan, pillars, roof and the shelf under the rear glass.
  add("cab", "cab_roof", parts[16], shell);
  for (const id of front) add(parts[id].x > 0 ? "cab_door_l" : "cab_door_r", "cab_hide", parts[id], shell);
  for (const id of back) add("cab", "cab_hide", parts[id], shell);
}
