// Which Midtown tower wears which wall, and where to stand to see it. The layout is
// City::buildTimesSquare, the choice is main.cpp ("No two neighbours were built...").
const Z = n => (n - 46.5) * 36, B = n => (44.5 - n) * 11, out = [];
const pal = [[.44,.51,.57],[.67,.62,.52],[.33,.40,.49],[.56,.39,.31],[.48,.45,.43],[.65,.67,.66]];
const lround = x => Math.sign(x) * Math.round(Math.abs(x));
function add(x, z, hx, hz, o, seed, height) {
  const p = pal[seed % 6], luma = .2126*p[0] + .7152*p[1] + .0722*p[2];
  const h = (Math.imul(lround(x*.5), 73856093) ^ Math.imul(lround(z*.5), 19349663)) >>> 0;
  const pick = (Math.imul(h, 2654435761|0) >>> 20) / 4096;
  const wall = luma > .52 ? 'plaster' : pick < .17 ? 'brownstone' : pick < .33 ? 'glazedtile' : pick < .52 ? 'castconcrete' : pick < .62 ? 'brickpaint' : 'brick';
  out.push({ wall, x, z, hx, hz, o, seed, height });
}
function front(n, lo, hi, west, plaza) {
  if (hi - lo < 9) return;
  const z = Z(n) + 18, lots = Math.max(1, Math.round((hi - lo) / 26)), pitch = (hi - lo) / lots;
  for (let j = 0; j < lots; ++j) {
    const seed = 31*n + 7*j + (west ? 0 : 17), corner = west ? j === lots-1 : j === 0;
    add(lo + (j+.5)*pitch, z, pitch*.5 - .15, 10.5, corner ? (west ? 'E' : 'W') : (seed & 1 ? 'N' : 'S'), seed, plaza && corner ? 45 + seed*13%47 : 20 + seed*23%59);
  }
}
for (let n = 40; n < 53; ++n) {
  const plaza = n >= 42 && n < 47, b0 = B(n), b1 = B(n+1), gap = plaza ? 12 : 8;
  front(n, -122, n === 45 ? -52 : Math.min(-10.5, b1-gap), true, plaza);
  front(n, Math.max(10.5, b0+gap), 122, false, plaza);
  if (n >= 48) front(n, b0+gap, -10.5, false, false);
  if (n < 42) front(n, 10.5, b1-gap, true, false);
}
const by = {};
for (const t of out) (by[t.wall] = by[t.wall] || []).push(t);
for (const k in by) console.log(k.padEnd(13), String(by[k].length).padStart(3), by[k].filter(t => t.o === 'N' || t.o === 'S').slice(0, 9).map(t => `(${t.x.toFixed(1)},${(t.o === 'N' ? t.z + t.hz : t.z - t.hz).toFixed(1)} ${t.o} hx${t.hx.toFixed(1)} s${t.seed})`).join(' '));
