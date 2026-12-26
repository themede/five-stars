// donor.mjs - what the source model of a car has inside.
//
//   node tools/cabins/donor.mjs list Arco [--inside] [--min=60]     pieces: id, material, triangles, middle, size
//   node tools/cabins/donor.mjs view Arco out.png [options]         a picture, no game and no graphics card
//        --eye=x,y,z --at=x,y,z --fov=60     millimetres, x right, y up from the road, z FORWARD
//        --from=driver|dash|seats|above|left  instead of eye and at
//        --cut=1150      leave out what is above this height (the roof)
//        --only=1,2,3 | --mat=4,5 | --skip=1,2   pieces, materials; --inside: only what lies in the cabin
//        --pick=400,300 [--pick=...]         which piece is at that pixel
//
// Colours are the materials of the file (list prints them), the light comes from the eye.
// Lists, ids and the converters speak in the source's own millimetres. There the nose is at POSITIVE z
// and the left hand of the driver at POSITIVE x: game = (-x, y, z). Only Sports is (x, y, -z), nose at negative z.
import fs from "node:fs";
import { fileURLToPath } from "node:url";
import { read } from "../vehicles/parts.mjs";
import { Raster, savePng, sub, dot, cross, unit } from "./raster.mjs";
import { cars as expansion } from "../vehicles/expansion.mjs";

const here = fileURLToPath(new URL(".", import.meta.url));
const cars = JSON.parse(fs.readFileSync(here + "cars.json"));
const [what, name, ...rest] = process.argv.slice(2);
const car = cars.find((c) => c.name.toLowerCase() === (name ?? "").toLowerCase() || c.file === name);
if (!car || !["list", "view"].includes(what)) { console.log("list|view CAR; cars: " + cars.map((c) => c.name).join(" ")); process.exit(1); }
const opt = (k, d) => rest.find((a) => a.startsWith(`--${k}=`))?.slice(k.length + 3) ?? d;
const all = (k) => rest.filter((a) => a.startsWith(`--${k}=`)).map((a) => a.slice(k.length + 3));
const nums = (s) => s.split(",").map(Number);

// Sources stay in the main folder, they are not in git.
const home = "C:/projects/person/build/fleet/";
let file = home + "source", dir = 1, mirrorX = false;
if (car.file !== "gt") {
  const text = fs.readFileSync(here + "../vehicles/prepare-fleet.mjs", "utf8");
  const at = text.indexOf(`file: "${car.file}"`);
  const own = expansion.find((c) => c.file === car.file);
  const block = at < 0 ? "" : text.slice(at, text.indexOf("}", at));
  const path = own ? own.path : /path: "([^"]+)"/.exec(block)[1];
  dir = own ? own.dir : Number(/dir: (-?1)/.exec(block)[1]);
  mirrorX = own ? !!own.mirrorX : /mirrorX: true/.test(block);
  file = home + "donors/" + path.split("/").at(-1).slice(0, 6);
}
const { parts, mats } = await read(file, dir, mirrorX);
const game = car.file === "gt" ? (x, y, z) => [x, y, -z] : (x, y, z) => [-x, y, z];
const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
for (const c of parts) if (c.lo.concat(c.hi).every((v) => Math.abs(v) < 1e6)) for (const k of [0, 1, 2]) { lo[k] = Math.min(lo[k], c.lo[k]); hi[k] = Math.max(hi[k], c.hi[k]); }
const top = hi[1], half = (hi[0] - lo[0]) / 2;
const inside = (c) => c.lo[1] > top * .08 && c.hi[1] < top * .97 && c.ax < half * .8 && c.lo[2] > -1500 && c.hi[2] < 1500 && c.w < half * 1.9;
const only = opt("only") && new Set(nums(opt("only"))), skip = new Set(opt("skip") ? nums(opt("skip")) : []);
const mat = opt("mat") && new Set(nums(opt("mat")));
const wanted = parts.filter((c) => (!only || only.has(c.id)) && !skip.has(c.id) && (!mat || mat.has(c.mat)) && (!rest.includes("--inside") || inside(c)));
const hue = (m) => { const h = (m * .6180339) % 1 * 6, f = (n) => { const k = (n + h) % 6; return 1 - .62 * Math.max(0, Math.min(k, 4 - k, 1)); }; return [f(5), f(3), f(1)]; };

if (what === "list") {
  console.log(`${file}.glb  ${parts.length} pieces, x ${lo[0] | 0}..${hi[0] | 0}  y 0..${top | 0}  z ${lo[2] | 0}..${hi[2] | 0} (source; the nose is at the ${car.file === "gt" ? "negative" : "positive"} end)`);
  mats.forEach((n, m) => { const p = parts.filter((c) => c.mat === m); if (p.length) console.log(`  material ${m} "${n}": ${p.length} pieces, ${p.reduce((s, c) => s + c.idx.length / 3, 0)} triangles, colour ${hue(m).map((v) => (v * 255) | 0)}`); });
  console.log("  id mat   tris   middle x,y,z         size w,h,l      node");
  for (const c of wanted) if (c.idx.length / 3 >= Number(opt("min", "60"))) console.log(`${String(c.id).padStart(4)} ${String(c.mat).padStart(3)} ${String(c.idx.length / 3).padStart(6)}   ${c.mid.join(",").padEnd(20)} ${c.size.join(",").padEnd(15)} ${c.name}`);
  process.exit(0);
}

const presets = {
  driver: [[-360, top * .84, -330], [-330, top * .72, 700]], dash: [[0, top * .9, -420], [0, top * .55, 600]],
  seats: [[0, top * .85, 560], [0, top * .45, -500]], above: [[0, top * 2.1, -120], [0, 0, -100]], left: [[-2300, top * .9, 0], [0, top * .5, 0]],
};
const from = presets[opt("from", "dash")];
const eye = opt("eye") ? nums(opt("eye")) : from[0], at = opt("at") ? nums(opt("at")) : from[1];
const cut = Number(opt("cut", "1e9")), pic = new Raster(1200, 760, eye, at, Number(opt("fov", "66")) * Math.PI / 180, 25);
for (const c of wanted) {
  const tint = hue(c.mat);
  for (let i = 0; i < c.idx.length; i += 3) {
    const p = [0, 1, 2].map((k) => { const j = 3 * c.idx[i + k]; return game(c.pos[j], c.pos[j + 1], c.pos[j + 2]); });
    if (p[0][1] > cut && p[1][1] > cut && p[2][1] > cut) continue;
    const n = unit(cross(sub(p[1], p[0]), sub(p[2], p[0]))), lit = .22 + .78 * Math.abs(dot(n, unit(sub(p[0], eye))));
    const color = tint.map((v) => v * lit);
    pic.tri(...p, c.id, () => color);
  }
}
pic.lines();
for (const p of all("pick")) { const [x, y] = nums(p), id = pic.owner[y * pic.W + x]; console.log(`${x},${y}: ` + (id < 0 ? "nothing" : `piece ${id}, material ${parts[id].mat} "${mats[parts[id].mat]}", middle ${parts[id].mid}, size ${parts[id].size}`)); }
const out = rest.find((a) => !a.startsWith("--")) ?? "donor.png";
savePng(out, pic);
console.log(`${out}  ${wanted.length} pieces`);
