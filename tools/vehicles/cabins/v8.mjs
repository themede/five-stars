// v8.mjs - what the Muscle keeps of the inside of its source (tools/cabins/hook.mjs).
//
// The source cabin is coarse: only the linings that sit exactly on the window openings are
// worth taking. The dash, seats, wheel and the rest are built in MuscleCabin.inl.

// The same fit of source millimetres to the body as Design::fleet: 1.92 m wide, 1.40 m high,
// 2.88 m between the axles, the front one at +1.3248 m.
const X = 1.92 / 1682, Y = 1.05 / (1302 - 335), Z = 2.88 / 2590;
const body = (x, y, z) => [-x * X, .35 + (y - 335) * Y, 1.3248 + (z - 1358) * Z];

export const finishes = {
  cab_liner: [.215, .213, .206],   // woven headliner and the pillars that go up into it
  cab_pillar: [.150, .150, .147],  // a shade darker: the moulded trim round the glass
};

const LINER = 69, SCREEN = 68, BACKLIGHT = 72, RAIL = [95, 96];

export function before(s, parts) {
  // Lettering of the maker: the script in the grille and the badges on the front wings.
  // The tethers of the bonnet pins hang across the head lamps and go too; the pins stay.
  // Material 4 (tyres) is one the converter leaves out, so they go from both models.
  for (const c of parts) {
    const [x, y, z] = c.mid;
    const wing = c.mat === 14 && Math.abs(x) > 815 && y > 620 && y < 670 && z > 790 && z < 940;
    if (c.id === 6 || c.id === 587 || c.id === 31 || c.id === 32 || wing) c.mat = 4;
  }
}

export function cabin(add, s, parts) {
  add("cab", "cab_liner", parts[LINER], body);
  add("cab", "cab_pillar", parts[SCREEN], body);
  add("cab", "cab_pillar", parts[BACKLIGHT], body);
  for (const i of RAIL) add("cab", "cab_pillar", parts[i], body);
}
