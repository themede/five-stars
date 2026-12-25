// sheet.js <folder of shotN.bmp> <out.png> <from> <to> [step=1] [across=6] [tile=320] [crop=x,y,w,h as shares]
// A contact sheet out of the frames `person.exe -shot -sequence` leaves in the working folder.
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const [dir, out, from, to, step = 1, across = 6, tile = 320, crop = '0,0,1,1'] = process.argv.slice(2);
const [cx, cy, cw, ch] = crop.split(',').map(Number);
const files = [];
for (let i = +from; i <= +to; i += +step) { const f = path.join(dir, `shot${i}.bmp`); if (fs.existsSync(f)) files.push([i, f]); }
const GLYPH = { 0: [7, 5, 5, 5, 7], 1: [2, 6, 2, 2, 7], 2: [7, 1, 7, 4, 7], 3: [7, 1, 7, 1, 7], 4: [5, 5, 7, 1, 1], 5: [7, 4, 7, 1, 7], 6: [7, 4, 7, 5, 7], 7: [7, 1, 1, 1, 1], 8: [7, 5, 7, 5, 7], 9: [7, 5, 7, 1, 7] };
let W, H, img, tw = +tile, th;
files.forEach(([n, f], k) => {
    const b = fs.readFileSync(f), off = b.readUInt32LE(10), w = b.readInt32LE(18), hs = b.readInt32LE(22), h = Math.abs(hs), bpp = b.readUInt16LE(28) >> 3, row = (w * bpp + 3) & ~3;
    const sw = w * cw, sh = h * ch;
    if (!img) { th = Math.round(tw * sh / sw); W = tw * +across; H = th * Math.ceil(files.length / +across); img = Buffer.alloc(W * H * 3); }
    const X = (k % +across) * tw, Y = Math.floor(k / +across) * th;
    for (let y = 0; y < th - 2; ++y) for (let x = 0; x < tw - 2; ++x) {
        const x0 = Math.floor(w * cx + x * sw / tw), x1 = Math.min(w, Math.max(x0 + 1, Math.floor(w * cx + (x + 1) * sw / tw)));
        const y0 = Math.floor(h * cy + y * sh / th), y1 = Math.min(h, Math.max(y0 + 1, Math.floor(h * cy + (y + 1) * sh / th)));
        let r = 0, g = 0, l = 0, c = 0;
        for (let j = y0; j < y1; ++j) { const o = off + (hs > 0 ? h - 1 - j : j) * row; for (let i = x0; i < x1; ++i) { l += b[o + i * bpp]; g += b[o + i * bpp + 1]; r += b[o + i * bpp + 2]; ++c; } }
        const d = ((Y + y) * W + X + x) * 3; img[d] = r / c; img[d + 1] = g / c; img[d + 2] = l / c;
    }
    String(n).split('').forEach((c, q) => GLYPH[c].forEach((bits, y) => { for (let x = 0; x < 3; ++x) if (bits >> (2 - x) & 1) for (let a = 0; a < 9; ++a) { const d = ((Y + 4 + y * 3 + (a / 3 | 0)) * W + X + 4 + q * 12 + x * 3 + a % 3) * 3; img[d] = 255; img[d + 1] = 230; img[d + 2] = 0; } }));
});
const raw = Buffer.alloc((W * 3 + 1) * H);
for (let y = 0; y < H; ++y) img.copy(raw, y * (W * 3 + 1) + 1, y * W * 3, (y + 1) * W * 3);
const crcT = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; ++k) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
const chunk = (t, d) => { const o = Buffer.alloc(12 + d.length); o.writeUInt32BE(d.length, 0); o.write(t, 4, 'latin1'); d.copy(o, 8); let c = ~0; for (let i = 4; i < 8 + d.length; ++i) c = crcT[(c ^ o[i]) & 255] ^ (c >>> 8); o.writeUInt32BE(~c >>> 0, 8 + d.length); return o; };
const head = Buffer.alloc(13); head.writeUInt32BE(W, 0); head.writeUInt32BE(H, 4); head[8] = 8; head[9] = 2;
fs.writeFileSync(out, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw, { level: 6 })), chunk('IEND', Buffer.alloc(0))]));
