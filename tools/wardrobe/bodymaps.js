// node bodymaps.js <body dir> <citizen.mesh> <its head's Color.png> : the maps of the bare body as they are baked know a head standing on the neck and
// hands lying on the thighs. Under clothes that move, that shade is wrong: a black collar on the neck, black palms.
// The neck is freed of it, everywhere else only a half stays. Rewrites Color and AmbientOcclusion in place (once: see `done`).
const fs = require('fs'), z = require('zlib'), path = require('path'); const dir = process.argv[2];
function read(f) { const b = fs.readFileSync(f), d = []; let o = 8, w = 0, ch = 0; while (o < b.length) { const n = b.readUInt32BE(o), t = b.toString('latin1', o + 4, o + 8); if (t === 'IHDR') { w = b.readUInt32BE(o + 8); ch = b[o + 17] === 2 ? 3 : 1; } if (t === 'IDAT') d.push(b.subarray(o + 8, o + 8 + n)); o += 12 + n; }
  const r = z.inflateSync(Buffer.concat(d)), px = Buffer.alloc(w * w * ch), s = w * ch; for (let y = 0; y < w; ++y) { if (r[y * (s + 1)]) throw new Error('filtered rows in ' + f); r.copy(px, y * s, y * (s + 1) + 1, (y + 1) * (s + 1)); } return { w, ch, px }; }
const T = new Uint32Array(256).map((_, n) => { for (let k = 0; k < 8; ++k) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
const crc = b => { let c = ~0 >>> 0; for (const x of b) c = T[(c ^ x) & 255] ^ (c >>> 8); return ~c >>> 0; };
function write(f, m) { const s = m.w * m.ch, r = Buffer.alloc((s + 1) * m.w); for (let y = 0; y < m.w; ++y) m.px.copy(r, y * (s + 1) + 1, y * s, (y + 1) * s);
  const chunk = (t, d) => { const b = Buffer.alloc(12 + d.length); b.writeUInt32BE(d.length, 0); b.write(t, 4, 'latin1'); d.copy(b, 8); b.writeUInt32BE(crc(b.subarray(4, 8 + d.length)), 8 + d.length); return b; };
  const h = Buffer.alloc(13); h.writeUInt32BE(m.w, 0); h.writeUInt32BE(m.w, 4); h[8] = 8; h[9] = m.ch === 3 ? 2 : 0; fs.writeFileSync(f, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', h), chunk('IDAT', z.deflateSync(r, { level: 6 })), chunk('IEND', Buffer.alloc(0))])); }
// The other maps only get packed; `bodymaps.js <dir> pack` does nothing else.
for (const m of ['NormalDX', 'Metallic', 'Roughness']) { const p = path.join(dir, `resident_body_${m}.png`); if (fs.statSync(p).size > 4e6) write(p, read(p)); } if (process.argv[3] === 'pack') process.exit(0);
const fa = path.join(dir, 'resident_body_AmbientOcclusion.png'), fc = path.join(dir, 'resident_body_Color.png'), A = read(fa), C = read(fc), W = A.w;
const b = fs.readFileSync(path.join(dir, 'bare.mesh')), nv = b.readUInt32LE(16), ni = b.readUInt32LE(20), v0 = 24, i0 = v0 + nv * 60, neck = new Uint8Array(W * W);
for (let t = 0; t < ni; t += 3) { const q = [0, 1, 2].map(j => { const o = v0 + 60 * b.readUInt32LE(i0 + (t + j) * 4); return { y: b.readFloatLE(o + 4), x: b.readFloatLE(o), u: b.readFloatLE(o + 48) * W, v: b.readFloatLE(o + 52) * W }; });
  if (Math.max(q[0].y, q[1].y, q[2].y) < 1.44 || Math.abs(q[0].x) > .12) continue; const [p, r, s] = q, det = (r.u - p.u) * (s.v - p.v) - (s.u - p.u) * (r.v - p.v); if (Math.abs(det) < 1e-9) continue;
  const x0 = Math.floor(Math.min(p.u, r.u, s.u)) - 4, x1 = Math.ceil(Math.max(p.u, r.u, s.u)) + 4, y0 = Math.floor(Math.min(p.v, r.v, s.v)) - 4, y1 = Math.ceil(Math.max(p.v, r.v, s.v)) + 4;
  for (let y = y0; y <= y1; ++y) for (let x = x0; x <= x1; ++x) if (x >= 0 && y >= 0 && x < W && y < W) neck[y * W + x] = 1; }
// the skin's own colour: the mean of what is lit
const mean = [0, 0, 0]; let n = 0; for (let i = 0; i < W * W; ++i) if (A.px[i] > 250 && C.px[i * 3] > 160) { for (let k = 0; k < 3; ++k) mean[k] += C.px[i * 3 + k]; ++n; } for (let k = 0; k < 3; ++k) mean[k] /= n;
let marked = 0; for (let i = 0; i < W * W; ++i) { const skin = C.px[i * 3] > 110; if (neck[i]) { ++marked; if (skin) for (let k = 0; k < 3; ++k) C.px[i * 3 + k] = Math.max(C.px[i * 3 + k], Math.round(mean[k] * .985)); A.px[i] = 255; } else if (skin) { const a = A.px[i] / 255; for (let k = 0; k < 3; ++k) C.px[i * 3 + k] = Math.round(C.px[i * 3 + k] + (Math.max(C.px[i * 3 + k], mean[k] * .97) - C.px[i * 3 + k]) * Math.min(1, (1 - a) * 1.6)); A.px[i] = Math.round(255 * (.62 + .38 * a)); } }
// The complexion. skinned.hlsl greys bare skin (tag 101, tuned on the hands) more than the face (104, 105), so one paint
// comes out in two colours and the neck ends in a line. The body is painted so that it comes out as the root of the neck
// does; down the forearm that fades to the paint the hands were made with. The two rows are the shader's own numbers.
const FACE = [.84, [.985, 1, 1.03]], BARE = [.66, [1, 1.03, 1.08]];
const lin = v => (v /= 255) <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4, srgb = v => 255 * (v <= .0031308 ? v * 12.92 : 1.055 * v ** (1 / 2.4) - .055), lum = c => c[0] * .2126 + c[1] * .7152 + c[2] * .0722;
const m = fs.readFileSync(process.argv[3]), H = read(process.argv[4]); let o = 16; o += 8 + m.readUInt32LE(o) * 60 + m.readUInt32LE(o + 4) * 4; const hn = m.readUInt32LE(o); o += 8; const ring = [[], [], []];
for (let i = 0; i < hn; ++i) { const q = o + 60 * i, y = m.readFloatLE(q + 4); if (y > 1.525) continue; const at = 3 * (Math.floor(m.readFloatLE(q + 52) * H.w) * H.w + Math.floor(m.readFloatLE(q + 48) * H.w)); for (let k = 0; k < 3; ++k) ring[k].push(H.px[at + k]); }
if (ring[0].length < 40) throw new Error('no root of the neck in ' + process.argv[3]);
const root = ring.map(a => lin(a.sort((x, y) => x - y)[a.length >> 1])), l0 = lum(root), seen = root.map((v, k) => (l0 + (v - l0) * FACE[0]) * FACE[1][k] / BARE[1][k]), l1 = lum(seen);
const gain = seen.map((v, k) => (l1 + (v - l1) / BARE[0]) / lin(mean[k])), share = new Float32Array(W * W).fill(-1), sst = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); };
for (let t = 0; t < ni; t += 3) { const q = [0, 1, 2].map(j => { const o = v0 + 60 * b.readUInt32LE(i0 + (t + j) * 4), x = Math.abs(b.readFloatLE(o)), y = b.readFloatLE(o + 4); return { u: b.readFloatLE(o + 48) * W, v: b.readFloatLE(o + 52) * W, s: x > .145 && y > .70 ? sst(1.0, 1.36, y) : 1 }; }), [p, r, s] = q;
  const det = (r.u - p.u) * (s.v - p.v) - (s.u - p.u) * (r.v - p.v); if (Math.abs(det) < 1e-9) continue; const x0 = Math.floor(Math.min(p.u, r.u, s.u)) - 3, x1 = Math.ceil(Math.max(p.u, r.u, s.u)) + 3, y0 = Math.floor(Math.min(p.v, r.v, s.v)) - 3, y1 = Math.ceil(Math.max(p.v, r.v, s.v)) + 3;
  for (let y = y0; y <= y1; ++y) for (let x = x0; x <= x1; ++x) { if (x < 0 || y < 0 || x >= W || y >= W) continue; let f = ((x + .5 - p.u) * (s.v - p.v) - (s.u - p.u) * (y + .5 - p.v)) / det, g = ((r.u - p.u) * (y + .5 - p.v) - (x + .5 - p.u) * (r.v - p.v)) / det; const inside = f >= -.01 && g >= -.01 && f + g <= 1.01, i = y * W + x; if (!inside && share[i] >= 0) continue;
    f = Math.min(1, Math.max(0, f)); g = Math.min(1 - f, Math.max(0, g)); share[i] = p.s + (r.s - p.s) * f + (s.s - p.s) * g; } }
for (let i = 0; i < W * W; ++i) if (share[i] > 0 && C.px[i * 3] > 110) for (let k = 0; k < 3; ++k) C.px[i * 3 + k] = Math.min(255, Math.round(srgb(lin(C.px[i * 3 + k]) * (1 + (gain[k] - 1) * share[i]))));
console.log('complexion', gain.map(v => v.toFixed(2)).join(' '));
write(fa, A); write(fc, C); console.log(`${dir}: neck ${marked} texels, skin ${mean.map(Math.round)}`);
