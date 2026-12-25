// compare.js <before.png> <after.png> <out.png> [rows=0,2,3] [views=4]
// Two sheets of punch_view with the same arguments, row under row: the red bar is before, the green one after.
'use strict';
const fs = require('fs'), zlib = require('zlib');
const [a, b, out, rows = '0,2,3', views = 4] = process.argv.slice(2);
function read(f) {
    const d = fs.readFileSync(f), w = d.readUInt32BE(16), h = d.readUInt32BE(20), n = { 2: 3, 6: 4 }[d[25]], z = [];
    if (d[24] !== 8 || !n || d[28]) throw new Error('8 bit RGB(A) wanted: ' + f);
    for (let o = 8; o < d.length;) { const len = d.readUInt32BE(o); if (d.toString('latin1', o + 4, o + 8) === 'IDAT') z.push(d.subarray(o + 8, o + 8 + len)); o += len + 12; }
    const r = zlib.inflateSync(Buffer.concat(z)), s = w * n, p = Buffer.alloc(s * h);
    for (let y = 0; y < h; ++y) {
        const t = r[y * (s + 1)];
        for (let x = 0; x < s; ++x) {
            const i = y * s + x, l = x >= n ? p[i - n] : 0, u = y ? p[i - s] : 0, c = x >= n && y ? p[i - s - n] : 0;
            const q = l + u - c, pl = Math.abs(q - l), pu = Math.abs(q - u), pc = Math.abs(q - c);
            p[i] = r[y * (s + 1) + 1 + x] + (t === 1 ? l : t === 2 ? u : t === 3 ? (l + u) >> 1 : t === 4 ? (pl <= pu && pl <= pc ? l : pu <= pc ? u : c) : 0);
        }
    }
    return { w, h, n, p };
}
const A = read(a), B = read(b), list = rows.split(',').map(Number), th = Math.floor(A.h / views), BAR = 14, W = A.w + BAR, H = th * list.length * 2;
if (A.w !== B.w || A.h !== B.h) throw new Error('the sheets differ in size');
const raw = Buffer.alloc((W * 3 + 1) * H);
let Y = 0;
for (const r of list) for (const [img, bar] of [[A, [210, 50, 40]], [B, [50, 180, 70]]])
    for (let y = 0; y < th; ++y, ++Y) {
        let o = Y * (W * 3 + 1) + 1;
        for (let x = 0; x < BAR; ++x) for (const c of bar) raw[o++] = c;
        for (let x = 0; x < img.w; ++x) { const i = ((r * th + y) * img.w + x) * img.n; raw[o++] = img.p[i]; raw[o++] = img.p[i + 1]; raw[o++] = img.p[i + 2]; }
    }
const crc = (d) => { let c = ~0; for (const v of d) { c ^= v; for (let k = 0; k < 8; ++k) c = c & 1 ? (c >>> 1) ^ 0xEDB88320 : c >>> 1; } return ~c >>> 0; };
const chunk = (t, d) => { const x = Buffer.concat([Buffer.from(t, 'latin1'), d]), o = Buffer.alloc(8 + d.length + 4); o.writeUInt32BE(d.length, 0); x.copy(o, 4); o.writeUInt32BE(crc(x), 8 + d.length); return o; };
const head = Buffer.alloc(13); head.writeUInt32BE(W, 0); head.writeUInt32BE(H, 4); head[8] = 8; head[9] = 2;
fs.writeFileSync(out, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
