// arco.mjs - the cabin of Arco is modelled by hand (src/game/cabins/ArcoCabin.inl);
// this only keeps out of the outside what must not be there.
export function before(s) {
  s.skip = [...(s.skip ?? []),
    // The makers' names on the nose and the tail, letter by letter.
    41, 248, 249, 211, 220, 224, 225, 231, 232, 233, 234,
    // A coarse black hull inside the body: it stood in the footwells and beside the seats.
    245];
}
