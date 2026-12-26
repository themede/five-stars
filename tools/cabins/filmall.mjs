// Every car's pictures from one run of the game: starting it takes minutes on a busy
// computer, the pictures seconds.
//
//   node tools/cabins/filmall.mjs <tag> --exe=build/person.exe [--cars=Arco,Sora] [--cabins=<checkout>] [--wait=30] [--at=230,-60,20]
//
// `at` is x,z and the way it looks: open ground of the village, where no lamp post stands
// in the cabin, as one does where the game puts the car.
//
// They land where cabin.mjs film puts them: build_cabins/<Car>/<tag>/<view>.jpg. One game
// at a time and only while the card is under 60%, in turn with cabin.mjs.
import fs from "node:fs"; import os from "node:os"; import path from "node:path"; import { createRequire } from "node:module"; import { spawnSync } from "node:child_process"; import { fileURLToPath } from "node:url";

const here = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../.."), args = process.argv.slice(2);
const opt = (n, d) => args.find((a) => a.startsWith(`--${n}=`))?.slice(n.length + 3) ?? d;
const tag = args.find((a) => !a.startsWith("--")), root = path.resolve(opt("cabins", here)), exe = path.resolve(opt("exe", "build/person.exe")), wait = Number(opt("wait", "30")) * 60000;
const sharp = createRequire(path.join(root, "tools/vehicles/x.js"))("sharp");
const views = ["driver", "dash", "console", "door", "seats", "rear", "front", "tail", "side"];
const list = JSON.parse(fs.readFileSync(path.join(here, "tools/cabins/cars.json"), "utf8")), all = Array.isArray(list) ? list : list.cars ?? Object.entries(list).map(([name, c]) => ({ name, ...c }));
const chosen = opt("cars")?.split(","), cars = all.filter((c) => !chosen || chosen.includes(c.name));
if (!tag || !cars.length || !fs.existsSync(exe)) { console.log("a tag, cars and a program, please"); process.exit(2); }

const sleep = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
const card = () => Number(spawnSync("nvidia-smi", ["--query-gpu=utilization.gpu", "--format=csv,noheader,nounits"], { encoding: "utf8" }).stdout?.trim().split("\n")[0]) || 0;
const alive = (p) => { try { process.kill(p, 0); return true; } catch (e) { return e.code === "EPERM"; } };
const lock = path.join(os.tmpdir(), "person-cabins", "game-0"), end = Date.now() + wait; let mine = false;
fs.mkdirSync(path.dirname(lock), { recursive: true });
process.on("exit", () => { if (mine) fs.rmSync(lock, { force: true }); });
for (; !mine; sleep(300)) {
  try { fs.writeFileSync(lock, String(process.pid), { flag: "wx" }); mine = true; break; } catch {}
  try { const p = Number(fs.readFileSync(lock, "utf8")); if (p && !alive(p)) fs.unlinkSync(lock); } catch {}
  if (Date.now() > end) { console.log("others have the game"); process.exit(75); }
}
while (Math.max(card(), (sleep(400), card()), (sleep(400), card())) >= 60) { if (Date.now() > end) { console.log("the card is busy"); process.exit(75); } sleep(3000); }

const out = path.join(root, "build_cabins", "film-" + tag); fs.mkdirSync(out, { recursive: true });
for (const f of fs.readdirSync(out)) if (/^shot\d+\.bmp$/.test(f)) fs.unlinkSync(path.join(out, f));
const from = Date.now(), r = spawnSync(exe, ["-village", "-vehicle", String(cars[0].id), "-carfilm", "-carfilmall", cars.map((c) => c.id).join(","), "-carat", opt("at", "230,-60,20"), "-hour", "14", "-res", "1280x720", "-nohud", "-nodof", "-notraffic", "-nowild", "-clear", "-shot", "2"],
  { cwd: out, timeout: 1500000 });
let n = 0;
for (const [i, c] of cars.entries()) for (const [j, v] of views.entries()) {
  const bmp = path.join(out, `shot${String(i * views.length + j).padStart(3, "0")}.bmp`); if (!fs.existsSync(bmp)) continue;
  const b = fs.readFileSync(bmp), at = b.readUInt32LE(10), W = b.readInt32LE(18), H = Math.abs(b.readInt32LE(22)), up = b.readInt32LE(22) > 0, bpp = b.readUInt16LE(28) / 8, row = (W * bpp + 3) & ~3, rgb = Buffer.alloc(W * H * 3);
  for (let y = 0; y < H; ++y) for (let x = 0; x < W; ++x) { const s = at + (up ? H - 1 - y : y) * row + x * bpp, d = (y * W + x) * 3; rgb[d] = b[s + 2]; rgb[d + 1] = b[s + 1]; rgb[d + 2] = b[s]; }
  const to = path.join(root, "build_cabins", c.name, tag); fs.mkdirSync(to, { recursive: true });
  await sharp(rgb, { raw: { width: W, height: H, channels: 3 } }).jpeg({ quality: 88 }).toFile(path.join(to, v + ".jpg"));
  fs.unlinkSync(bmp); ++n;
}
console.log(`${tag}: ${n} of ${cars.length * views.length} pictures in ${Math.round((Date.now() - from) / 1000)} s` + (r.error ? `, ${r.error.message}` : ""));
process.exitCode = n === cars.length * views.length ? 0 : 1;
