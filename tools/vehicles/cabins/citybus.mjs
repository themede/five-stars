// The source has a low driver's place of its own: seat, desk, pedals, lever and engine cover.
// The game's driver sits higher and further in, so src/game/cabins/CityBusCabin.inl makes all of
// it anew; what is left of the old one would float behind the new desk. The passenger part, the
// rails, the partition, the route cards and the windscreen trim stay.
const range = (a, b) => Array.from({ length: b - a + 1 }, (_, i) => a + i);
const gone = new Set([
  50, 541, 307, 563, 564, 392,                                    // driver's seat
  79, 192,                                                        // lever
  119,                                                            // engine cover
  80, 116, 151, 413, 527, 585, 290, 637, 638, ...range(313, 317), // dials, radio, box under the desk
  ...range(586, 604), ...range(790, 833),                         // switches and vents
  234, 321, 322, 410, 411, 574, 575, ...range(576, 582), 607, 631, 632, // column and pedals
  297, 169,                                                       // small inside mirror
  390,                                                            // box on the inside of the driver's door
]);
export function before(s, parts) {
  // The numbers of the pieces are used by the converter: empty them, do not take them out.
  for (const p of parts) if (gone.has(p.id)) p.idx = p.idx.slice(0, 0);
}
