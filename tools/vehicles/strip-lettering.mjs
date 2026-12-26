// Takes a word off a finished model: every small island of faces inside a box is dropped,
// the plate it stood on stays.
//
//   node tools/vehicles/strip-lettering.mjs <model.glb> x0,x1 y0,y1 z0,z1 [largest=0.05] [--write]
//
// Without --write it only says what it would take. Coordinates are the file's own.
import { createRequire } from "node:module"; import fs from "node:fs"; import path from "node:path"; import { fileURLToPath } from "node:url";
const here = path.dirname(fileURLToPath(import.meta.url)), from = [here, "C:/projects/person/.claude/worktrees/cars-cabins/tools/vehicles"].find((d) => fs.existsSync(path.join(d, "node_modules")));
const need = createRequire(path.join(from, "x.js")), { NodeIO } = need("@gltf-transform/core"), { ALL_EXTENSIONS } = need("@gltf-transform/extensions");
const [file, ...rest] = process.argv.slice(2), write = rest.includes("--write"), nums = rest.filter((a) => !a.startsWith("--")), box = nums.slice(0, 3).map((a) => a.split(",").map(Number)), largest = Number(nums[3] ?? 0.05);
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS), doc = await io.read(file);
let gone = 0;
for (const node of doc.getRoot().listNodes()) for (const p of node.getMesh()?.listPrimitives() ?? []) {
  const pos = p.getAttribute("POSITION"), idx = p.getIndices(); if (!idx) continue;
  const m = node.getWorldMatrix(), v = [], at = (i) => { const e = pos.getElement(i, []); return [0, 1, 2].map((k) => m[k] * e[0] + m[4 + k] * e[1] + m[8 + k] * e[2] + m[12 + k]); };
  for (let i = 0; i < pos.getCount(); ++i) v.push(at(i));
  const up = v.map((_, i) => i), seen = new Map(), root = (i) => { while (up[i] !== i) i = up[i] = up[up[i]]; return i; };
  v.forEach((q, i) => { const k = q.map((e) => Math.round(e * 5000)).join(); if (seen.has(k)) up[i] = seen.get(k); else seen.set(k, i); });
  const t = Array.from(idx.getArray()); for (let i = 0; i < t.length; i += 3) { up[root(t[i])] = root(t[i + 1]); up[root(t[i + 1])] = root(t[i + 2]); }
  const lo = new Map(), hi = new Map(); v.forEach((q, i) => { const r = root(i); if (!lo.has(r)) { lo.set(r, [...q]); hi.set(r, [...q]); } q.forEach((e, k) => { lo.get(r)[k] = Math.min(lo.get(r)[k], e); hi.get(r)[k] = Math.max(hi.get(r)[k], e); }); });
  const out = new Set([...lo.keys()].filter((r) => box.every(([a, b], k) => lo.get(r)[k] >= a && hi.get(r)[k] <= b) && Math.max(...lo.get(r).map((e, k) => hi.get(r)[k] - e)) <= largest));
  if (!out.size) continue;
  const keep = []; for (let i = 0; i < t.length; i += 3) if (!out.has(root(t[i]))) keep.push(t[i], t[i + 1], t[i + 2]);
  const n = (t.length - keep.length) / 3; if (!n) continue;
  gone += n; console.log(`${node.getName()} / ${p.getMaterial()?.getName()}: ${n} faces of ${t.length / 3} in ${out.size} islands`, [...out].slice(0, 3).map((r) => lo.get(r).map((e) => e.toFixed(3)).join(" ")).join(" | "));
  if (write) idx.setArray(new (idx.getArray().constructor)(keep));
}
console.log(path.basename(file), gone, "faces"); if (write && gone) await io.write(file, doc);
