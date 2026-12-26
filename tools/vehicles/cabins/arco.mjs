// arco.mjs - the cabin of Arco is modelled by hand (src/game/cabins/ArcoCabin.inl);
// this only keeps out of the outside what must not be there.
export function before(s, parts) {
  s.skip = [...(s.skip ?? []),
    // The makers' names on the nose and the tail, letter by letter.
    41, 248, 249, 211, 220, 224, 225, 231, 232, 233, 234,
    // A coarse black hull inside the body: it stood in the footwells and beside the seats.
    245];
  // The wheel tubs came in the colour of the paint; they are black. Their long inner walls, one
  // flat sheet from axle to axle, stood in the cabin and showed white through the side glass.
  const tubs = parts.find((p) => p.id === 183);
  if (tubs?.idx.length !== 3 * 124) throw Error("Arco: the wheel tubs changed");
  s.dark = [...(s.dark ?? []), tubs.id];
  const kept = [];
  for (let i = 0; i < tubs.idx.length; i += 3) {
    const t = [0, 1, 2].map((k) => 3 * tubs.idx[i + k]), size = (a) => {
      const v = t.map((j) => tubs.pos[j + a]);
      return Math.max(...v) - Math.min(...v);
    };
    if (!(size(0) < 3 && size(1) > 300 && size(2) > 1000)) kept.push(tubs.idx[i], tubs.idx[i + 1], tubs.idx[i + 2]);
  }
  tubs.idx = kept;
}
