import { NodeIO, Document } from "@gltf-transform/core";
import { KHRDracoMeshCompression } from "@gltf-transform/extensions";
import draco from "draco3dgltf";
import { transformPrimitive } from "@gltf-transform/functions";
import { MeshoptSimplifier } from "meshoptimizer";
const io = new NodeIO()
  .registerExtensions([KHRDracoMeshCompression])
  .registerDependencies({ "draco3d.decoder": await draco.createDecoderModule() });
import { readFile } from "node:fs/promises";
import { createHash } from "node:crypto";
import { read } from "./parts.mjs";
import * as cockpit from "./cabins/gt.mjs";
// Usage and attribution are in assets/cars/CREDITS.md. The part selection
// below is specific to this topology and must be reviewed for a new export.
const bytes = await readFile(process.argv[2]);
if (
  createHash("sha256").update(bytes).digest("hex") !==
  "cafe3f48da6797aa9bde75ca768bc5b57db366575fd233e90df186ae988a876e"
)
  throw new Error("Unexpected mesh revision. Recheck connected components and badge exclusions.");
const src = await io.readBinary(bytes);
const groups = [];
function split(node, p) {
  const name = node.getName(),
    mat = p.getMaterial()?.getName();
  transformPrimitive(p, node.getWorldMatrix());
  const pos = p.getAttribute("POSITION").getArray(),
    normal = p.getAttribute("NORMAL")?.getArray(),
    tri = p.getIndices().getArray();
  const map = new Map(),
    set = new Int32Array(pos.length / 3);
  for (let i = 0; i < set.length; i++) {
    const key = Array.from(pos.subarray(i * 3, i * 3 + 3), (e) => Math.round(e * 10000)).join(",");
    if (!map.has(key)) map.set(key, i);
    set[i] = map.get(key);
  }
  function root(i) {
    while (i !== set[i]) {
      set[i] = set[set[i]];
      i = set[i];
    }
    return i;
  }
  for (let i = 0; i < tri.length; i += 3) {
    let a = root(tri[i]);
    set[root(tri[i + 1])] = a;
    set[root(tri[i + 2])] = a;
  }
  const comp = new Map();
  for (let i = 0; i < tri.length; i += 3) {
    let a = root(tri[i]);
    if (!comp.has(a))
      comp.set(a, { name, mat, pos, normal, idx: [], min: [1e10, 1e10, 1e10], max: [-1e10, -1e10, -1e10] });
    let c = comp.get(a);
    for (let j = 0; j < 3; j++) {
      let k = tri[i + j];
      c.idx.push(k);
      for (let l = 0; l < 3; l++) {
        c.min[l] = Math.min(c.min[l], pos[3 * k + l]);
        c.max[l] = Math.max(c.max[l], pos[3 * k + l]);
      }
    }
  }
  const parts = [...comp.values()].sort((a, b) => b.idx.length - a.idx.length);
  for (let [i, c] of parts.entries()) {
    c.id = i;
    c.center = c.max.map((a, i) => (a + c.min[i]) / 2);
    c.size = c.max.map((a, i) => a - c.min[i]);
    groups.push(c);
  }
  if (process.env.INFO) {
    const fmt = (v) => v.map((e) => +e.toFixed(3)).join(" ");
    console.log(name, mat, tri.length / 3, parts.length, normal ? "" : "NO NORMAL");
    for (let c of parts.slice(0, parseInt(process.env.INFO)))
      console.log(" ", c.id, c.idx.length / 3, fmt(c.center), " | ", fmt(c.size));
  }
}
for (const node of src.getRoot().listNodes()) {
  if (!node.getMesh() || node.getParentNode()?.getName()?.startsWith("wheel_")) continue;
  for (const p of node.getMesh().listPrimitives()) split(node, p.clone());
}

// Separate moving panels, glazing and lights. Component numbers are local
// to the connected islands in a single FBX material, in triangle-count order.
const body = [
  "nose",
  "tail",
  "boot",
  "mirror_l",
  "mirror_r",
  "shell",
  "shell",
  "shell",
  "hood",
  "door_l",
  "door_r",
  "shell",
  "shell",
  "shell",
  "shell",
  "shell",
  "door_l",
  "door_r",
  "shell",
  "shell",
  "shell",
  "boot",
];
function classify(c) {
  const {
      name,
      id,
      center: [x, y, z],
    } = c,
    side = x < 0 ? "_l" : "_r",
    ax = Math.abs(x);
  if (name.startsWith("steering_") || name === "yellow_trim" || name === "blue") return;
  if (name === "body") return [body[id], "paint"];
  if (name === "chrome") {
    // Omit front, side and rear badges, word marks and the deck script.
    if (
      id === 0 ||
      id === 1 ||
      id === 48 ||
      (ax < 0.26 && y > 0.8 && z > 1.74) ||
      (ax > 0.84 && z > -0.86 && z < 1.01 && y < 0.8)
    )
      return;
    if (ax > 0.94) return ["mirror" + side, "silver"];
    return [z > 1.65 ? "tail" : "metal", "silver"];
  }
  if (name === "glass") {
    if (id === 4) return ["screen", "glass"];
    if (id === 2 || id === 3) return ["fixed", "clear"];
    return;
  }
  if (name === "brakes") return id < 2 || id === 4 ? ["stop" + side, "red"] : ["tail", "ruby"];
  if (name === "lights_red") return [z > 1.7 ? "tail" : "inside", "ruby"];
  if (name === "lights") return ["beam" + side, "projector"];
  if (name === "leds") return id < 2 ? ["shell", "amber"] : ["beam" + side, "white"];
  if (name === "grills") return [z < 0 ? "nose" : "tail", "black"];
  if (name === "wipers") return ["shell", "trim"];
  if (name === "plastic_gray" && z < -1.4) return ["nose", id < 2 ? "lens" : "silver"];
  if (name === "interior_light" && id < 2) return [id === 0 ? "nose" : "tail", "black"];
  if (name === "interior_dark" && (id === 7 || id === 8)) return ["door" + side, "trim"];
  if (name === "interior_dark" && id === 0) return ["shell", "trim"];
  if (z > 1.7) return ["tail", "trim"];
  if (z < -1.48) return ["nose", "trim"];
  if (ax > 0.664 && z > -0.59 && z < 0.41 && y < 0.905)
    return ["door" + side, name === "trim" ? "seam" : "trim"];
  return [
    "inside",
    name === "trim" ? "seam" : name === "metal" ? "silver" : name === "leather" ? "hide" : "trim",
  ];
}
const colors = {
  paint: [1, 1, 1],
  trim: [0.042, 0.045, 0.054],
  black: [0.009, 0.011, 0.014],
  hide: [0.073, 0.077, 0.085],
  seam: [0.278, 0.08, 0.042],
  silver: [0.53, 0.57, 0.6],
  lens: [0.026, 0.041, 0.058],
  ruby: [0.384, 0.009, 0.002],
  red: [1, 0.035, 0.005],
  amber: [1, 0.33, 0.017],
  projector: [0.256, 0.343, 0.5],
  white: [0.867, 0.955, 1],
  glass: [0.115, 0.205, 0.46],
  clear: [0.139, 0.213, 0.79],
};
// Two sets of pieces: the traffic car keeps the coarse lining it always had, the player's car
// has the cockpit of the source piece by piece (cabins/gt.mjs) and everything else as before.
const near = new Map(), far = new Map();
const { parts } = await read(process.argv[2].replace(/\.glb$/, ""));
const add = (role, finish, part, place, keep) => {
  const key = role + " " + finish;
  if (!cockpit.finishes[finish]) throw new Error("unknown finish " + finish);
  if (!near.has(key)) near.set(key, { role, mat: finish, pos: [], nr: [], idx: [] });
  const g = near.get(key), used = new Map();
  const put = (i) => {
    if (!used.has(i)) {
      used.set(i, g.pos.length / 3);
      const j = 3 * i, [x, y, z] = part.pos.subarray(j, j + 3), p = place(x, y, z);
      g.pos.push(p[0], p[1], -p[2]);      // the loader of the game turns Z round again
      // Normals by the cofactors of the local Jacobian: right for any bend of the piece.
      const v = [place(x + 1, y, z), place(x, y + 1, z), place(x, y, z + 1)].map((q) => q.map((a, k) => a - p[k]));
      const cof = (i) => {
        const a = v[(i + 1) % 3], b = v[(i + 2) % 3];
        return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
      };
      const c = [cof(0), cof(1), cof(2)];
      const det = v[0][0] * c[0][0] + v[0][1] * c[0][1] + v[0][2] * c[0][2];
      const n = [0, 1, 2].map((k) => (det < 0 ? -1 : 1) *
        (part.normal[j] * c[0][k] + part.normal[j + 1] * c[1][k] + part.normal[j + 2] * c[2][k]));
      const l = Math.hypot(...n) || 1;
      g.nr.push(n[0] / l, n[1] / l, -n[2] / l);
    }
    return used.get(i);
  };
  for (let i = 0; i < part.idx.length; i += 3) {
    const t = [part.idx[i], part.idx[i + 1], part.idx[i + 2]];
    if (keep && !keep(...[0, 1, 2].map((k) => (part.pos[3 * t[0] + k] + part.pos[3 * t[1] + k] + part.pos[3 * t[2] + k]) / 3))) continue;
    g.idx.push(...t.map(put));
  }
};
{
  // The same piece under both numberings: its name, size in triangles and middle, millimetres.
  const taken = cockpit.cabin(add, parts), found = new Set();
  for (const c of groups) {
    const p = c.center.map((v) => v * 970.5330659);
    const same = taken.find((q) => q.name === c.name && q.idx.length === c.idx.length && !found.has(q) &&
      [0, 1, 2].every((k) => Math.abs((q.lo[k] + q.hi[k]) / 2 - p[k]) < .6));
    if (same) { found.add(same); c.cockpit = true; }
  }
  if (found.size !== taken.length) throw new Error("cockpit: " + (taken.length - found.size) + " pieces not found again");
}
for (const chunks of [near, far]) for (const c of groups) {
  const key = classify(c);
  if (!key || (chunks === near && c.cockpit)) continue;
  const [role, mat] = key,
    identity = role + "_" + mat;
  if (!chunks.has(identity)) chunks.set(identity, { role, mat, pos: [], nr: [], idx: [] });
  const part = chunks.get(identity),
    used = new Map();
  // The original windscreens contain coincident inner and outer faces.
  // Keep just the outside for the engine's single-sided glass pass.
  for (let i = 0; i < c.idx.length; ++i) {
    if (role === "screen" || role === "fixed") {
      const start = i - i % 3;
      let facing = 0;
      for (let j = start; j < start + 3; ++j) {
        const k = c.idx[j] * 3;
        facing += -c.normal[k + 2];
        if (role === "fixed") facing += c.normal[k + 1] + c.normal[k] * Math.sign(c.center[0]);
      }
      if (facing <= 0) continue;
    }
    const k = c.idx[i];
    if (!used.has(k)) {
      used.set(k, part.pos.length / 3);
      const p = c.pos.subarray(3 * k, 3 * k + 3),
        n = c.normal.subarray(3 * k, 3 * k + 3);
      part.pos.push(p[0] + 0.004, p[1], p[2]);
      part.nr.push(n[0], n[1], n[2]);
    }
    part.idx.push(used.get(k));
  }
}
await MeshoptSimplifier.ready;
async function save(traffic) {
  const doc = new Document(),
    scene = doc.createScene(),
    buffer = doc.createBuffer();
  doc.getRoot().getAsset().copyright =
    "Based on Ferrari 458 Italia by vicent091036, CC BY 4.0, adapted for this project. See CREDITS.md.";
  const attr = (type, array) => doc.createAccessor().setBuffer(buffer).setType(type).setArray(array);
  let total = 0;
  const chunks = traffic ? far : near;
  for (let [identity, { role, mat, pos, nr, idx }] of chunks) {
    const ext = mat === "paint" || mat === "glass" || mat === "clear";
    // Coincident interior faces can collapse onto the outer skin with
    // reversed normals. The traffic car has a separate interior lining.
    if (traffic && mat === "paint" && ["hood", "door_l", "door_r"].includes(role)) {
      const axis = role === "hood" ? 1 : 0, sign = role === "door_l" ? -1 : 1;
      const outside = [];
      for (let i = 0; i < idx.length; i += 3) {
        const a = idx[i], b = idx[i + 1], c = idx[i + 2];
        if (sign * (nr[a * 3 + axis] + nr[b * 3 + axis] + nr[c * 3 + axis]) > 0)
          outside.push(a, b, c);
      }
      idx = outside;
    }
    // The open grilles and blades have two sides. Independently reducing
    // their two sets of triangles produces cracks on the player car.
    const fraction = traffic ? (ext ? 0.168 : 0.062) : 1;
    if (idx.length > 210 && fraction < 1) {
      const input = new Uint32Array(idx);
      [idx] = MeshoptSimplifier.simplify(
        input,
        new Float32Array(pos),
        3,
        Math.floor((idx.length * fraction) / 3) * 3,
        traffic ? 0.048 : 0.0015,
        traffic ? ["Prune", "Permissive"] : ["Permissive"],
      );
    }
    if (traffic && idx.length > 960 && idx.length > chunks.get(identity).idx.length * fraction * 1.45) {
      const [slim] = MeshoptSimplifier.simplifySloppy(
        new Uint32Array(idx),
        new Float32Array(pos),
        3,
        null,
        Math.max(120, Math.floor((chunks.get(identity).idx.length * fraction) / 3) * 3),
        0.03,
      );
      if (slim.length > 48) idx = slim;
    }
    if (!idx.length) continue;
    const used = new Map(),
      p = [],
      n = [],
      ids = [];
    for (let index of idx) {
      if (!used.has(index)) {
        used.set(index, p.length / 3);
        p.push(...pos.slice(3 * index, 3 * index + 3));
        n.push(...nr.slice(3 * index, 3 * index + 3));
      }
      ids.push(used.get(index));
    }
    const indices = p.length / 3 < 65535 ? new Uint16Array(ids) : new Uint32Array(ids);
    const prim = doc
      .createPrimitive()
      .setAttribute("POSITION", attr("VEC3", new Float32Array(p)))
      .setAttribute("NORMAL", attr("VEC3", new Float32Array(n)))
      .setIndices(attr("SCALAR", indices))
      .setMaterial(doc.createMaterial(mat).setBaseColorFactor([...(colors[mat] ?? cockpit.finishes[mat]), 1]));
    scene.addChild(doc.createNode(role).setMesh(doc.createMesh(role).addPrimitive(prim)));
    total += indices.length / 3;
  }
  const path = process.argv[3] + (traffic ? "-traffic" : "") + ".glb";
  await new NodeIO().write(path, doc);
  console.log(path, total, "triangles");
}
await save(false);
await save(true);
