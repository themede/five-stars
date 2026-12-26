// raster.mjs - a small picture maker on the processor: triangles in, PNG out.
// Used by donor.mjs (source models) and cabin.mjs look (a car as the game builds it).
// x right, y up, z forward, as the game has it.
import fs from "node:fs";
import zlib from "node:zlib";

export const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
export const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
export const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
export const unit = (a) => { const l = Math.hypot(a[0], a[1], a[2]) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

export class Raster {
  // fov: vertical, radians. near: nothing closer than this is drawn, in the units of the scene.
  constructor(W, H, eye, at, fov, near, back = 26) {
    const F = unit(sub(at, eye)), R = unit(cross(Math.abs(F[1]) > .98 ? [0, 0, 1] : [0, 1, 0], F));
    Object.assign(this, { W, H, eye, F, R, U: cross(F, R), f: H / 2 / Math.tan(fov / 2), near });
    this.depth = new Float32Array(W * H).fill(1e9);
    this.owner = new Int32Array(W * H).fill(-1);
    this.rgb = Buffer.alloc(W * H * 3, back);
  }
  see(p) { const d = sub(p, this.eye); return [dot(d, this.R), dot(d, this.U), dot(d, this.F)]; }
  // shade(a, b, c, z) -> [r, g, b] 0..1 at the weights of the three corners, or null for a hole.
  tri(p0, p1, p2, id, shade) {
    let v = [p0, p1, p2].map((p) => this.see(p));
    if (v[0][2] < this.near && v[1][2] < this.near && v[2][2] < this.near) return;
    // Cut at the near plane, keeping the weights of the corners.
    let w = [[1, 0, 0], [0, 1, 0], [0, 0, 1]];
    if (v.some((q) => q[2] < this.near)) {
      const nv = [], nw = [];
      for (let i = 0; i < 3; i++) {
        const j = (i + 1) % 3, a = v[i][2] - this.near, b = v[j][2] - this.near;
        if (a >= 0) { nv.push(v[i]); nw.push(w[i]); }
        if (a * b < 0) { const t = a / (a - b), mix = (p, q) => p.map((x, k) => x + (q[k] - x) * t); nv.push(mix(v[i], v[j])); nw.push(mix(w[i], w[j])); }
      }
      v = nv; w = nw;
    }
    for (let k = 1; k + 1 < v.length; k++) this.fill([v[0], v[k], v[k + 1]], [w[0], w[k], w[k + 1]], id, shade);
  }
  fill(v, w, id, shade) {
    const { W, H, f, depth, owner, rgb } = this;
    const s = v.map((q) => [W / 2 + f * q[0] / q[2], H / 2 - f * q[1] / q[2], 1 / q[2]]);
    const area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
    if (Math.abs(area) < 1e-9) return;
    const x0 = Math.max(0, Math.floor(Math.min(s[0][0], s[1][0], s[2][0]))), x1 = Math.min(W - 1, Math.ceil(Math.max(s[0][0], s[1][0], s[2][0])));
    const y0 = Math.max(0, Math.floor(Math.min(s[0][1], s[1][1], s[2][1]))), y1 = Math.min(H - 1, Math.ceil(Math.max(s[0][1], s[1][1], s[2][1])));
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
      let a = ((s[1][0] - x) * (s[2][1] - y) - (s[2][0] - x) * (s[1][1] - y)) / area;
      let b = ((s[2][0] - x) * (s[0][1] - y) - (s[0][0] - x) * (s[2][1] - y)) / area, c = 1 - a - b;
      if (a < 0 || b < 0 || c < 0) continue;
      const z = 1 / (a * s[0][2] + b * s[1][2] + c * s[2][2]), o = y * W + x;
      if (z >= depth[o]) continue;
      a *= s[0][2] * z; b *= s[1][2] * z; c *= s[2][2] * z;
      const q = shade(a * w[0][0] + b * w[1][0] + c * w[2][0], a * w[0][1] + b * w[1][1] + c * w[2][1], a * w[0][2] + b * w[1][2] + c * w[2][2], z);
      if (!q) continue;
      depth[o] = z; owner[o] = id;
      rgb[o * 3] = Math.min(255, 255 * q[0]); rgb[o * 3 + 1] = Math.min(255, 255 * q[1]); rgb[o * 3 + 2] = Math.min(255, 255 * q[2]);
    }
  }
  // A dark line where one piece ends and another begins.
  lines(k = .45) {
    const { W, H, owner, rgb } = this;
    for (let y = 1; y < H; y++) for (let x = 1; x < W; x++) {
      const o = y * W + x;
      if (owner[o] !== owner[o - 1] || owner[o] !== owner[o - W]) for (let c = 0; c < 3; c++) rgb[o * 3 + c] *= k;
    }
  }
  // Two by two pixels into one.
  half() {
    const W = this.W >> 1, H = this.H >> 1, out = Buffer.alloc(W * H * 3);
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) for (let c = 0; c < 3; c++) {
      const o = (2 * y * this.W + 2 * x) * 3 + c;
      out[(y * W + x) * 3 + c] = (this.rgb[o] + this.rgb[o + 3] + this.rgb[o + this.W * 3] + this.rgb[o + this.W * 3 + 3]) >> 2;
    }
    return { W, H, rgb: out };
  }
}

const table = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
const crc = (b) => { let c = ~0; for (const v of b) c = table[(c ^ v) & 255] ^ (c >>> 8); return ~c >>> 0; };
const chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), d]), o = Buffer.alloc(b.length + 8); o.writeUInt32BE(d.length); b.copy(o, 4); o.writeUInt32BE(crc(b), b.length + 4); return o; };
export function savePng(path, { W, H, rgb }) {
  const head = Buffer.alloc(13); head.writeUInt32BE(W); head.writeUInt32BE(H, 4); head[8] = 8; head[9] = 2;
  const raw = Buffer.alloc(H * (W * 3 + 1));
  for (let y = 0; y < H; y++) rgb.copy(raw, y * (W * 3 + 1) + 1, y * W * 3, (y + 1) * W * 3);
  fs.writeFileSync(path, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", head), chunk("IDAT", zlib.deflateSync(raw)), chunk("IEND", Buffer.alloc(0))]));
}
