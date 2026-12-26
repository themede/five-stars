// cabin.mjs - everything one needs to make the cabin of ONE car, next to others doing theirs.
//
//   node tools/cabins/cabin.mjs build Arco             compile this car's file, link its own game and tools
//   node tools/cabins/cabin.mjs look Arco [views] [--as=TAG] [--size=960] [--eye=x,y,z --at=x,y,z [--fov=60]]
//                                                      pictures on the processor, seconds, no game: use it all the time
//   node tools/cabins/cabin.mjs test Arco              the checks of tests/car_design.cpp for this car
//   node tools/cabins/cabin.mjs convert Arco           its model again from the source, with tools/vehicles/cabins/<file>.mjs
//   node tools/cabins/cabin.mjs film Arco [views] [--as=TAG] [--hour=14] [--wait=8]
//                                                      the real game: true materials and light. One at a time on the
//                                                      whole computer, and it waits for the graphics card
//   node tools/cabins/cabin.mjs commit Arco "cars: ..." this car's own files and nothing else, one subject line
//   node tools/cabins/cabin.mjs compare Arco           before | after from the last film into docs/vehicles/cabins/
//
// views: driver,dash,console,door,seats,rear,front,tail,side (src/game/CabinFilm.h); all by default.
// eye and at of `look` are metres of the body: x right, y up FROM THE ROAD, z forward.
// Everything lands in build_cabins/<car>/ which is not in git. Exit code 75: busy, come back later.
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { spawnSync } from "node:child_process";
import { createRequire } from "node:module";
import { fileURLToPath } from "node:url";
import { Raster, savePng } from "./raster.mjs";

const root = path.resolve(fileURLToPath(new URL("../..", import.meta.url)));
const at = (...p) => path.join(root, ...p);
const cars = JSON.parse(fs.readFileSync(at("tools/cabins/cars.json")));
const [what, name, ...rest] = process.argv.slice(2);
const car = cars.find((c) => c.name.toLowerCase() === (name ?? "").toLowerCase() || c.file === name);
const VIEWS = ["driver", "dash", "console", "door", "seats", "rear", "front", "tail", "side"];
const opt = (k, d) => rest.find((a) => a.startsWith(`--${k}=`))?.slice(k.length + 3) ?? d;
const views = (rest.find((a) => !a.startsWith("--")) ?? VIEWS.join(",")).split(",").filter((v) => VIEWS.includes(v));
const die = (text, code = 1) => { console.error(text); process.exit(code); };
if (!car) die("no such car; there are " + cars.map((c) => c.name).join(" "));
const dir = at("build_cabins", car.name), shared = at("build_cabins/shared"), exe = (k = "") => at("build_cabins", car.name + k + ".exe");
fs.mkdirSync(dir, { recursive: true }); fs.mkdirSync(shared, { recursive: true });

// ---- turns: some things only a few at a time, whoever asks -------------------------------
const sleep = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
const alive = (pid) => { try { process.kill(pid, 0); return true; } catch (e) { return e.code === "EPERM"; } };
const held = [];
process.on("exit", () => held.forEach((f) => { try { fs.unlinkSync(f); } catch {} }));
function turn(kind, slots, minutes) {
  const base = path.join(os.tmpdir(), "person-cabins"); fs.mkdirSync(base, { recursive: true });
  for (const end = Date.now() + minutes * 60000, start = Date.now(); ; sleep(700)) {
    for (let i = 0; i < slots; i++) {
      const f = path.join(base, `${kind}-${i}`);
      try { fs.writeFileSync(f, String(process.pid), { flag: "wx" }); held.push(f); return; } catch {}
      try { const pid = Number(fs.readFileSync(f, "utf8")); if (pid && !alive(pid)) fs.unlinkSync(f); } catch {}
    }
    if (Date.now() > end) die(`${kind}: others have held it for ${((Date.now() - start) / 60000).toFixed(0)} min; do something light and come back`, 75);
  }
}
const run = (cmd, args, o = {}) => spawnSync(cmd, args, { cwd: root, encoding: "utf8", maxBuffer: 1 << 28, windowsHide: true, ...o });

// ---- compiler ----------------------------------------------------------------------------
function compilerEnv() {
  const cache = path.join(shared, "env.json");
  if (fs.existsSync(cache)) return JSON.parse(fs.readFileSync(cache));
  const vc = "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat";
  const r = run("cmd.exe", ["/d", "/s", "/c", `""${vc}" >nul && set"`], { windowsVerbatimArguments: true });
  const env = Object.fromEntries(r.stdout.split(/\r?\n/).filter((l) => l.indexOf("=") > 0).map((l) => [l.slice(0, l.indexOf("=")), l.slice(l.indexOf("=") + 1)]));
  const keep = {}; for (const k of Object.keys(env)) if (/^(path|include|lib|libpath|systemroot|temp|tmp|comspec|windir)$/i.test(k)) keep[k] = env[k];
  fs.writeFileSync(cache, JSON.stringify(keep));
  return keep;
}
const slash = (p) => p.replaceAll("\\", "/");
function compile(source, obj, extra = []) {
  const args = ["/nologo", "/TP", "-DNOMINMAX", `-DPM_SHADER_DIR=L\\"${slash(root)}/shaders/\\"`, `-DPM_SPIRV_DIR=L\\"${slash(root)}/build/shaders/spv/\\"`,
    "-DUNICODE", "-DWIN32_LEAN_AND_MEAN", "-D_UNICODE", `/I${process.env.VULKAN_SDK ?? "C:\\VulkanSDK\\1.4.363.1"}\\Include`, "/DWIN32", "/D_WINDOWS", "/EHsc", "/O2", "/Ob2",
    "/DNDEBUG", "-std:c++17", "-MD", "/W3", "/permissive-", ...extra, `/Fo${obj}.tmp`, "-c", at(source)];
  const r = run("cl.exe", args.map((a) => (/\s/.test(a) ? `"${a}"` : a)), { env: compilerEnv(), windowsVerbatimArguments: true, encoding: "buffer" });
  // The compiler speaks the code page of the console.
  const text = new TextDecoder("ibm866").decode(Buffer.concat([r.stdout ?? Buffer.alloc(0), r.stderr ?? Buffer.alloc(0)])).split(/\r?\n/).filter((l) => l && !/^\w+\.cpp$/.test(l) && !/C4996|D9025/.test(l)).join("\n");
  if (r.status) die(text || String(r.error));
  if (text) console.log(text);
  fs.renameSync(obj + ".tmp", obj);
}
const time = (f) => { try { return fs.statSync(f).mtimeMs; } catch { return 0; } };
function objects(d, out = []) {
  for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) objects(p, out); else if (e.name.endsWith(".obj")) out.push(p); }
  return out;
}
function build() {
  const t0 = Date.now(), headers = ["src/game/CarBody.h", "src/game/cabins/CabinLive.h", "src/game/CabinFilm.h"].map((f) => time(at(f)));
  const inl = fs.readdirSync(at("src/game")).filter((f) => /\.inl$|^CarAsset|^CarBody/.test(f)).map((f) => time(at("src/game", f)));
  const obj = path.join(dir, "CarBody.obj"), mine = `src/game/cabins/${car.name}Cabin.inl`;
  if (time(obj) < Math.max(...headers, ...inl, time(at("src/game/cabins/OwnCabin.inl")), time(at(mine)))) {
    turn("compile", 4, 9);
    compile("src/game/CarBody.cpp", obj, [`/DPM_ONE_CABIN=${car.id}`]);
  }
  for (const [src, o] of [["tests/car_design.cpp", "car_design.obj"], ["tools/cabins/dump.cpp", "dump.obj"]]) {
    const out = path.join(shared, o);
    if (time(out) < Math.max(...headers, time(at(src)))) { turn(o, 1, 9); if (time(out) < Math.max(...headers, time(at(src)))) compile(src, out); }
  }
  // The rest of the game is the one full build of this folder (build.bat); nobody rebuilds it.
  const all = objects(at("build/CMakeFiles/person.dir")).filter((f) => !f.endsWith("CarBody.cpp.obj"));
  const noMain = all.filter((f) => !f.endsWith("main.cpp.obj"));
  const libs = "xaudio2.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib advapi32.lib".split(" ");
  const link = (out, objs, kind) => {
    if (time(out) > Math.max(...objs.map(time))) return;
    const rsp = path.join(dir, path.basename(out) + ".rsp");
    fs.writeFileSync(rsp, [...objs, ...libs].map((f) => `"${f}"`).join("\n"));
    const r = run("link.exe", ["/nologo", "@" + rsp, "/out:" + out, "/machine:x64", "/INCREMENTAL:NO", "/subsystem:" + kind], { env: compilerEnv() });
    if (r.status) die(r.stdout + r.stderr);
  };
  link(exe("-dump"), [...noMain, obj, path.join(shared, "dump.obj")], "console");
  link(exe("-test"), [...noMain, obj, path.join(shared, "car_design.obj")], "console");
  link(exe(), [...all, obj], "windows");
  console.log(`built in ${((Date.now() - t0) / 1000).toFixed(0)} s`);
}

// ---- pictures on the processor -----------------------------------------------------------
function loadDump(far) {
  const file = path.join(dir, far ? "far.bin" : "near.bin");
  const r = run(exe("-dump"), [String(car.id), file, ...(far ? ["far"] : [])]);
  if (r.status) die("dump failed: " + r.stdout + r.stderr);
  console.log(r.stdout.trim());
  const b = fs.readFileSync(file), nl = b.indexOf(10), head = JSON.parse(b.subarray(0, nl).toString());
  let o = 0; const data = b.buffer.slice(b.byteOffset + nl + 1, b.byteOffset + b.length);
  head.meshes = head.meshes.map(([kind, nv, ni]) => {
    const v = new Float32Array(data, o, nv * 11), i = new Uint32Array(data, o + nv * 44, ni); o += nv * 44 + ni * 4;
    return { kind, v, i };
  });
  return head;
}
const tone = (x) => Math.pow(x / (x + .55) * 1.32, 1 / 2.2);
function look() {
  if (!fs.existsSync(exe("-dump"))) die("build it first");
  const scene = loadDump(rest.includes("--far")), W = 2 * Number(opt("size", "960")), H = Math.round(W * 9 / 32) * 2, list = [];
  if (opt("eye")) {
    const n = (s) => s.split(",").map(Number), e = n(opt("eye")), a = n(opt("at", "0,0.9,1"));
    list.push([opt("as", "free"), [e[0], e[1] + scene.ground, e[2], a[0], a[1] + scene.ground, a[2], Number(opt("fov", "60")) * Math.PI / 180]]);
  } else for (const v of views) list.push([(opt("as") ? opt("as") + "-" : "") + v, scene.views[v]]);
  const sun = [.38, .80, .46], done = [];
  for (const [label, [ex, ey, ez, ax, ay, az, fov]] of list) {
    const pic = new Raster(W, H, [ex, ey, ez], [ax, ay, az], fov, .03, 150);
    scene.meshes.forEach((m, id) => {
      if (m.kind === "clear" || m.kind === "fixedGlass") return;
      const { v, i } = m, lit = m.kind === "glow" || m.kind === "live";
      for (let k = 0; k < i.length; k += 3) {
        const a = 11 * i[k], b = 11 * i[k + 1], c = 11 * i[k + 2];
        const p = [a, b, c].map((q) => [v[q], v[q + 1], v[q + 2]]);
        // The game does not draw a triangle from behind: a hole here is a hole there.
        const gx = (p[1][1] - p[0][1]) * (p[2][2] - p[0][2]) - (p[1][2] - p[0][2]) * (p[2][1] - p[0][1]);
        const gy = (p[1][2] - p[0][2]) * (p[2][0] - p[0][0]) - (p[1][0] - p[0][0]) * (p[2][2] - p[0][2]);
        const gz = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);
        if (gx * (ex - p[0][0]) + gy * (ey - p[0][1]) + gz * (ez - p[0][2]) <= 0) continue;
        pic.tri(...p, id, (wa, wb, wc) => {
          const mix = (q) => wa * v[a + q] + wb * v[b + q] + wc * v[c + q];
          const r = mix(6), g = mix(7), bl = mix(8);
          if (lit) return [tone(r * 1.6), tone(g * 1.6), tone(bl * 1.6)];
          const nx = mix(3), ny = mix(4), nz = mix(5), l = Math.hypot(nx, ny, nz) || 1;
          const up = ny / l, s = Math.max(0, (nx * sun[0] + ny * sun[1] + nz * sun[2]) / l);
          const e = Math.abs(nx * pic.F[0] + ny * pic.F[1] + nz * pic.F[2]) / l;
          const light = .55 + .35 * up + 1.1 * s + .55 * e;
          return [tone(r * light + .012), tone(g * light + .012), tone(bl * light + .012)];
        });
      }
    });
    const f = path.join(dir, `look-${label}.png`);
    savePng(f, pic.half()); done.push(f);
  }
  console.log(done.map(slash).join("\n"));
}

// ---- the game ----------------------------------------------------------------------------
const card = () => { const r = run("nvidia-smi", ["--query-gpu=utilization.gpu", "--format=csv,noheader,nounits"]); return r.status ? 0 : Number(r.stdout.trim().split("\n")[0]); };
async function film() {
  const sharp = createRequire(at("tools/vehicles/x.js"))("sharp"), wait = Number(opt("wait", "8")), tag = opt("as", "after");
  const program = path.resolve(opt("exe", exe()));
  if (!fs.existsSync(program)) die("build it first");
  turn("game", 1, wait);
  for (const end = Date.now() + wait * 60000; ; sleep(4000)) {
    const load = Math.max(card(), (sleep(400), card()), (sleep(400), card()));
    if (load < 60) break;
    if (Date.now() > end) die(`the graphics card is at ${load}% because of others; use look and film later`, 75);
  }
  const out = path.join(dir, tag); fs.mkdirSync(out, { recursive: true });
  for (const f of fs.readdirSync(out)) if (/^shot\d+\.bmp$/.test(f)) fs.unlinkSync(path.join(out, f));
  const r = run(program, ["-village", "-vehicle", String(car.id), "-carfilm", views.join(","), "-hour", opt("hour", "14"), "-res", "1280x720", "-nohud", "-nodof",
    "-notraffic", "-nowild", "-shot", opt("shot", "2")], { cwd: out, timeout: 420000 });
  let n = 0;
  for (const [i, v] of views.entries()) {
    const bmp = path.join(out, `shot${String(i).padStart(3, "0")}.bmp`);
    if (!fs.existsSync(bmp)) continue;
    const { data, W, H } = readBmp(bmp);
    await sharp(data, { raw: { width: W, height: H, channels: 3 } }).jpeg({ quality: 88 }).toFile(path.join(out, v + ".jpg"));
    fs.unlinkSync(bmp); n++;
  }
  console.log(`${slash(out)}: ${n} of ${views.length} pictures` + (r.error ? `, ${r.error.message}` : ""));
  if (n < views.length) process.exitCode = 1;
}
function readBmp(f) {
  const b = fs.readFileSync(f), off = b.readUInt32LE(10), W = b.readInt32LE(18), h = b.readInt32LE(22), H = Math.abs(h), bpp = b.readUInt16LE(28) / 8, row = (W * bpp + 3) & ~3;
  const data = Buffer.alloc(W * H * 3);
  for (let y = 0; y < H; y++) for (let x = 0, s = off + row * (h > 0 ? H - 1 - y : y), d = y * W * 3; x < W; x++, s += bpp, d += 3) { data[d] = b[s + 2]; data[d + 1] = b[s + 1]; data[d + 2] = b[s]; }
  return { data, W, H };
}
async function compare() {
  const sharp = createRequire(at("tools/vehicles/x.js"))("sharp"), w = 800, h = 450, top = 46, parts = [];
  const list = views.filter((v) => ["before", "after"].every((t) => fs.existsSync(path.join(dir, t, v + ".jpg"))));
  if (!list.length) die(`nothing to compare: film before and after into ${slash(dir)}`);
  const text = (s, x, y, k) => `<text x="${x}" y="${y}" font-family="Segoe UI" font-size="${k}" font-weight="600" fill="#fff">${s}</text>`;
  for (const [i, v] of list.entries()) for (const [j, t] of ["before", "after"].entries())
    parts.push({ input: await sharp(path.join(dir, t, v + ".jpg")).resize(w, h, { fit: "cover" }).toBuffer(), left: j * (w + 6), top: top + i * (h + 6) });
  const H = top + list.length * (h + 6) - 6;
  parts.push({ input: Buffer.from(`<svg width="${2 * w + 6}" height="${H}">${text(car.name + ": before", 12, 32, 26)}${text("after", w + 18, 32, 26)}${list.map((v, i) => text(v, 12, top + i * (h + 6) + 28, 20)).join("")}</svg>`), left: 0, top: 0 });
  const out = at("docs/vehicles/cabins", car.name.toLowerCase() + ".jpg"); fs.mkdirSync(path.dirname(out), { recursive: true });
  await sharp({ create: { width: 2 * w + 6, height: H, channels: 3, background: "#16181c" } }).composite(parts).jpeg({ quality: 84 }).toFile(out);
  console.log(slash(out));
}

// ---- model and test ----------------------------------------------------------------------
function convert() {
  turn("convert", 3, 9);
  const home = "C:/projects/person/build/fleet";
  const r = car.file === "gt" ? run("node", ["tools/vehicles/prepare-gt.mjs", `${home}/source.glb`, at("assets/cars/gt")])
    : run("node", ["tools/vehicles/prepare-fleet.mjs", `${home}/donors`, at("assets/cars"), `--only=${car.file}`, ...(car.id >= 12 ? ["--expansion"] : [])]);
  console.log((r.stdout + r.stderr).trim());
  process.exitCode = r.status ?? 1;
}
function test() {
  if (!fs.existsSync(exe("-test"))) die("build it first");
  const r = run(exe("-test"), ["-only", String(car.id), ...rest.filter((a) => /^-v+$/.test(a))]);
  console.log((r.stdout + r.stderr).trim());
  console.log(r.status ? "TEST FAILED" : "test passed");
  process.exitCode = r.status ? 1 : 0;
}
// Many sessions share this checkout and its index: only these paths, one at a time, never pushed.
function commit() {
  const message = rest[0];
  if (!message || message.includes("\n") || /co-authored/i.test(message)) die("one subject line, nothing else");
  const own = [`src/game/cabins/${car.name}Cabin.inl`, `tools/vehicles/cabins/${car.file}.mjs`, `assets/cars/${car.file}.glb`, `assets/cars/${car.file}-traffic.glb`,
    ...(car.file === "gt" ? ["tools/vehicles/prepare-gt.mjs"] : []),
    ...(fs.existsSync(at("docs/vehicles/cabins")) ? fs.readdirSync(at("docs/vehicles/cabins")).filter((f) => new RegExp(`^${car.name}[-.]`, "i").test(f)).map((f) => "docs/vehicles/cabins/" + f) : [])]
    .filter((f) => fs.existsSync(at(f)));
  turn("git", 1, 5);
  for (const args of [["add", "--", ...own], ["commit", "-m", message, "--", ...own]]) {
    const r = run("git", args);
    console.log((r.stdout + r.stderr).trim().split("\n").slice(0, 6).join("\n"));
    if (r.status) { process.exitCode = 1; return; }
  }
}
const jobs = { build, look, test, convert, film, compare, commit };
if (!jobs[what]) die("build | look | test | convert | film | compare | commit");
await jobs[what]();
