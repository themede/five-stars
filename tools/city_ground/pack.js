// Re-compresses the raw PNGs the generator writes: best filter per row, zlib 9.
// node pack.js <dir>      (recurses, leaves the pixels exactly as they were)
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const crcT = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
const crc = b => { let c = 0xffffffff; for (let i = 0; i < b.length; i++) c = crcT[(c ^ b[i]) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
const chunk = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length, 0); o.write(t, 4, 'latin1'); d.copy(o, 8); o.writeUInt32BE(crc(o.subarray(4, 8 + d.length)), 8 + d.length); return o; };
const paeth = (a, b, c) => { const p = a + b - c, x = Math.abs(p - a), y = Math.abs(p - b), z = Math.abs(p - c); return x <= y && x <= z ? a : y <= z ? b : c; };
function unfilter(raw, w, h, bpp) {
  const L = w * bpp, out = Buffer.alloc(L * h);
  for (let y = 0; y < h; y++) { const f = raw[y * (L + 1)]; for (let i = 0; i < L; i++) { const v = raw[y * (L + 1) + 1 + i], a = i >= bpp ? out[y * L + i - bpp] : 0, b = y ? out[(y - 1) * L + i] : 0, c = y && i >= bpp ? out[(y - 1) * L + i - bpp] : 0;
    out[y * L + i] = (v + (f === 0 ? 0 : f === 1 ? a : f === 2 ? b : f === 3 ? (a + b) >> 1 : paeth(a, b, c))) & 255; } }
  return out;
}
function refilter(px, w, h, bpp) {
  const L = w * bpp, out = Buffer.alloc((L + 1) * h), t = [0, 1, 2, 3, 4].map(() => Buffer.alloc(L));
  for (let y = 0; y < h; y++) { let best = 0, bs = Infinity;
    for (let f = 0; f < 5; f++) { let s = 0; for (let i = 0; i < L; i++) { const v = px[y * L + i], a = i >= bpp ? px[y * L + i - bpp] : 0, b = y ? px[(y - 1) * L + i] : 0, c = y && i >= bpp ? px[(y - 1) * L + i - bpp] : 0;
      const q = (v - (f === 0 ? 0 : f === 1 ? a : f === 2 ? b : f === 3 ? (a + b) >> 1 : paeth(a, b, c))) & 255; t[f][i] = q; s += q < 128 ? q : 256 - q; } if (s < bs) { bs = s; best = f; } }
    out[y * (L + 1)] = best; t[best].copy(out, y * (L + 1) + 1); }
  return out;
}
let before = 0, after = 0;
(function walk(d) { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) { walk(p); continue; } if (!p.endsWith('.png')) continue;
  const b = fs.readFileSync(p); let o = 8, idat = [], hd; while (o < b.length) { const n = b.readUInt32BE(o), t = b.toString('latin1', o + 4, o + 8), dt = b.subarray(o + 8, o + 8 + n); if (t === 'IHDR') hd = dt; if (t === 'IDAT') idat.push(dt); o += 12 + n; }
  const w = hd.readUInt32BE(0), h = hd.readUInt32BE(4), bpp = hd[9] === 2 ? 3 : hd[9] === 6 ? 4 : 1; const px = unfilter(zlib.inflateSync(Buffer.concat(idat)), w, h, bpp);
  const out = Buffer.concat([b.subarray(0, 8), chunk('IHDR', hd), chunk('IDAT', zlib.deflateSync(refilter(px, w, h, bpp), { level: 9, memLevel: 9 })), chunk('IEND', Buffer.alloc(0))]);
  before += b.length; after += Math.min(out.length, b.length); if (out.length < b.length) fs.writeFileSync(p, out); } })(process.argv[2]);
console.log((before / 1048576).toFixed(1) + ' MB -> ' + (after / 1048576).toFixed(1) + ' MB');
