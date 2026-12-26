// estate.mjs - what the wagon's cabin keeps of its source model (tools/cabins/hook.mjs).
//
// Only the lining of the roof and of the pillars: it follows the window frames of this
// very shell. Dash, seats and doors of the source are too coarse for a driver's eye, their
// proportions went into src/game/cabins/WagonCabin.inl, everything there is built anew.
export const finishes = { cab_lining: [0.05, 0.051, 0.056] };

// The same fit as the body gets in Design::fleet: width 1.86 m, wheelbase 2.83 m, height 1.50 m.
const place = (x, y, z) => [
  -(x + 11) * 0.001 * (1.86 / 1.719),
  0.335 + (y * 0.001 - 0.343) * 1.165,
  1.2735 + (z * 0.001 - 1.368) * (2.83 / 2.601),
];

// The maker's model name in letters: on the tail lid, then in the grille with its plate.
const letters = [29, 30, 39, 418, 74, 78, 95, 420, 435];

// What the source had inside and the converter took for a part of the shell: the black tub,
// the shells of the seats, belt ends, silver frames of its dash and doors, grab handles.
// Up close they stood through the new cabin; the traffic model keeps them.
const inside = [
  119, 398, 399, 400, 385, 389, 799, 800, 734, 735, 736, 911, 912, 961, 1030, 1031, 318, 327, 349, 350,
  649, 733, 554, 489, 495, 493, 512, 361, 364, 574, 575, 857, 516, 541, 788, 856, 858, 677, 748, 919,
  485, 486, 173,
  // The mirror inside, a bare box with red splinters in it: the cabin brings its own.
  714, 749, 980, 1085, 405, 396, 657, 789,
];

// Material 2 is one the converter leaves out for this car.
const drop = (parts, ids) => { for (const id of ids) parts[id].mat = 2; };

// The black tray under the windscreen came up through the edge of the bonnet in a ragged
// line, right in the driver's view: its crest goes below that edge.
const tray = (part) => {
  part.pos = part.pos.slice();                  // pieces of one material share their points
  for (const i of new Set(part.idx)) {
    const edge = 902 - 12 * ((part.pos[3 * i] + 11) / 550) ** 2;
    part.pos[3 * i + 1] = Math.min(part.pos[3 * i + 1], edge);
  }
};

export function before(s, parts) {
  drop(parts, letters);
  // The traffic model is baked first. The list of the near model is read right before the
  // second bake: that is when the old inside goes.
  s.detailSkip = [];
  Object.defineProperty(s, "skip", { enumerable: true, get() { drop(parts, inside); tray(parts[130]); return []; } });
}

export function cabin(add, s, parts) {
  // Roof with the tail pillars, then A, B and C pillars left and right, the belt sliders on B.
  for (const id of [8, 86, 87, 24, 25, 160, 161, 193, 194, 291, 292]) add("cab", "cab_lining", parts[id], place);
}
