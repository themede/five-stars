// Recompresses the stored PNGs the generator writes (any channel count).
//   node pack.js <dir> [dir ...]
const fs = require('fs'), zlib = require('zlib'), path = require('path');
const T = new Uint32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; T[n] = c >>> 0; }
const crc = b => { let c = 0xffffffff; for (const x of b) c = T[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
function chunk(t, d) { const b = Buffer.alloc(12 + d.length); b.writeUInt32BE(d.length, 0); b.write(t, 4, 'ascii'); d.copy(b, 8); b.writeUInt32BE(crc(b.subarray(4, 8 + d.length)), 8 + d.length); return b; }
function re(file) {
  const f = fs.readFileSync(file); let o = 8, hd, id = [];
  while (o < f.length) { const n = f.readUInt32BE(o), t = f.toString('ascii', o + 4, o + 8), d = f.subarray(o + 8, o + 8 + n); if (t === 'IHDR') hd = d; if (t === 'IDAT') id.push(d); o += 12 + n; }
  const w = hd.readUInt32BE(0), h = hd.readUInt32BE(4), bpp = { 0: 1, 2: 3, 6: 4 }[hd[9]], raw = zlib.inflateSync(Buffer.concat(id)), st = w * bpp;
  if (raw[0] !== 0) return; // already filtered
  const out = Buffer.alloc((st + 1) * h), zero = Buffer.alloc(st), cand = [Buffer.alloc(st), Buffer.alloc(st), Buffer.alloc(st)];
  for (let y = 0; y < h; y++) { const c = raw.subarray(y * (st + 1) + 1, (y + 1) * (st + 1)), p = y ? raw.subarray((y - 1) * (st + 1) + 1, y * (st + 1)) : zero; let best = -1, bs = 1e18;
    for (let k = 0; k < 3; k++) { const q = cand[k]; let s = 0; for (let i = 0; i < st; i++) { const a = i >= bpp ? c[i - bpp] : 0, b = p[i], cc = i >= bpp ? p[i - bpp] : 0; let pr; if (k === 0) pr = a; else if (k === 1) pr = b; else { const e = a + b - cc, pa = Math.abs(e - a), pb = Math.abs(e - b), pc = Math.abs(e - cc); pr = pa <= pb && pa <= pc ? a : pb <= pc ? b : cc; } const v = (c[i] - pr) & 255; q[i] = v; s += v < 128 ? v : 256 - v; } if (s < bs) { bs = s; best = k; } }
    out[y * (st + 1)] = [1, 2, 4][best]; cand[best].copy(out, y * (st + 1) + 1); }
  fs.writeFileSync(file, Buffer.concat([f.subarray(0, 8), chunk('IHDR', hd), chunk('IDAT', zlib.deflateSync(out, { level: 9 })), chunk('IEND', Buffer.alloc(0))]));
  console.log(path.basename(file), (f.length / 1048576).toFixed(1) + ' -> ' + (fs.statSync(file).size / 1048576).toFixed(1) + ' MB');
}
for (const d of process.argv.slice(2)) for (const n of fs.readdirSync(d)) if (n.endsWith('.png')) re(path.join(d, n));
