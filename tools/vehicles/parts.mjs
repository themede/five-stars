// parts.mjs - a source model split into its connected pieces, in millimetres, the car
// 4400 long, the road at y = 0. The numbering is what the converters and tools/cabins/donor.mjs
// both speak of; it is specific to each file and to this code.
import { NodeIO, getBounds } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { transformPrimitive } from "@gltf-transform/functions";
import draco from "draco3dgltf";
const io = new NodeIO()
  .registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({ "draco3d.decoder": await draco.createDecoderModule() });
const abs = Math.abs,
  max = Math.max,
  min = Math.min,
  round = Math.round;
const vec = [0, 1, 2],
  centered = (a, b) => vec.map((i) => (a[i] + b[i]) * 0.5),
  span = (a, b) => vec.map((i) => b[i] - a[i]);
export async function read(file, dir = 1, mirrorX = false) {
  const doc = await io.read(file + ".glb"),
    root = doc.getRoot(),
    b = getBounds(root.listScenes()[0]);
  const center = centered(b.min, b.max),
    wh = span(b.min, b.max),
    size = 4400 / max(...wh);
  const across = wh[0] > wh[2];
  const parts = [],
    mats = root.listMaterials().map((m) => m.getName());
  const orient = (x, y, z) => (across ? [-dir * z, y, dir * x] : [(mirrorX ? -dir : dir) * x, y, dir * z]);
  for (const node of root.listNodes()) {
    if (!node.getMesh()) continue;
    for (let original of node.getMesh().listPrimitives()) {
      const mat = root.listMaterials().indexOf(original.getMaterial());
      const p = original.clone();
      transformPrimitive(p, node.getWorldMatrix());
      const xyz = p.getAttribute("POSITION").getArray(),
        nrm = p.getAttribute("NORMAL")?.getArray(),
        tri = p.getIndices()?.getArray() || Uint32Array.from({ length: xyz.length / 3 }, (_, i) => i);
      const pos = new Float32Array(xyz.length),
        normal = new Float32Array(xyz.length),
        set = new Int32Array(xyz.length / 3),
        map = new Map();
      for (let i = 0; i < set.length; i++) {
        const j = 3 * i;
        let v = orient(xyz[j] - center[0], xyz[j + 1] - b.min[1], xyz[j + 2] - center[2]).map(
          (t) => t * size,
        );
        pos.set(v, j);
        if (nrm) normal.set(orient(nrm[j], nrm[j + 1], nrm[j + 2]), j);
        const key = v.map((t) => round(t * 10)).join("/");
        if (!map.has(key)) map.set(key, i);
        set[i] = map.get(key);
      }
      function find(i) {
        while (i !== set[i]) {
          set[i] = set[set[i]];
          i = set[i];
        }
        return i;
      }
      for (let i = 0; i < tri.length; i += 3) {
        let a = find(tri[i]);
        set[find(tri[i + 1])] = a;
        set[find(tri[i + 2])] = a;
      }
      const comp = new Map();
      for (let i = 0; i < tri.length; i += 3) {
        let a = find(tri[i]);
        if (!comp.has(a))
          comp.set(a, {
            mat,
            name: node.getName(),
            pos,
            normal,
            idx: [],
            lo: [1e7, 1e7, 1e7],
            hi: [-1e7, -1e7, -1e7],
          });
        const c = comp.get(a);
        for (let j = i; j < i + 3; j++) {
          let k = tri[j];
          c.idx.push(k);
          for (let l = 0; l < 3; l++) {
            let v = pos[k * 3 + l];
            c.lo[l] = min(c.lo[l], v);
            c.hi[l] = max(c.hi[l], v);
          }
        }
      }
      for (let c of comp.values()) parts.push(c);
    }
  }
  parts.sort((a, b) => b.idx.length - a.idx.length);
  for (const [i, c] of parts.entries()) {
    c.id = i;
    c.mid = centered(c.lo, c.hi).map(round);
    c.size = span(c.lo, c.hi).map(round);
    [c.x, c.y, c.z] = c.mid;
    [c.w, c.h, c.l] = c.size;
    c.ax = abs(c.x);
  }
  return { parts, mats, info: root.getAsset().extras };
}
