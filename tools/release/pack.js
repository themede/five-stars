// Turns a game build into what the launcher installs: one zip and manifest.json.
//
//   build.bat Release package
//   node tools/release/pack.js 0.1.0 ["what is new" "and this"]
//
// The result lands in build_pkg/release/. Only files git tracks are taken from
// assets/: scans and caches that happen to lie there must not be published.
const { execFileSync } = require("node:child_process");
const { createHash } = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");

const root = path.resolve(__dirname, "../..");
const [version, ...notes] = process.argv.slice(2);
if (!/^\d+\.\d+\.\d+$/.test(version ?? "")) {
  console.error('usage: node tools/release/pack.js 1.2.3 ["note" ...]');
  process.exit(1);
}
const build = path.join(root, "build_pkg");
const out = path.join(build, "release");
const stage = path.join(build, "stage");
fs.rmSync(stage, { recursive: true, force: true });
fs.mkdirSync(out, { recursive: true });

const files = [];                                   // [from, name in the archive]
files.push([path.join(build, "person.exe"), "person.exe"]);
const spv = path.join(build, "shaders", "spv");
for (const f of fs.readdirSync(spv)) if (f.endsWith(".spv")) files.push([path.join(spv, f), `shaders/spv/${f}`]);
const tracked = execFileSync("git", ["-C", root, "ls-files", "-z", "assets"], { maxBuffer: 1 << 26 });
// assets/people only feeds the importer tests, and its model is CC BY: it stays out.
for (const f of tracked.toString("utf8").split("\0"))
  if (f && !f.startsWith("assets/people/")) files.push([path.join(root, f), f]);

// The C++ runtime goes beside the program: a player's machine may not have it.
const vs = "C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Redist/MSVC";
const crt = fs.readdirSync(vs).sort().reverse()
  .map((v) => path.join(vs, v, "x64")).filter((d) => fs.existsSync(d))
  .flatMap((d) => fs.readdirSync(d).filter((n) => /^Microsoft\.VC\d+\.CRT$/.test(n)).map((n) => path.join(d, n)))[0];
if (!crt) throw new Error("no C++ runtime under " + vs);
for (const f of ["msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll"]) files.push([path.join(crt, f), f]);

const hash = (b) => createHash("sha256").update(b).digest("hex");
const list = files.map(([from, name]) => {
  const b = fs.readFileSync(from);
  const to = path.join(stage, name);
  fs.mkdirSync(path.dirname(to), { recursive: true });
  fs.writeFileSync(to, b);
  return { path: name, size: b.length, sha256: hash(b) };
});

const zipName = `five-stars-${version}-win64.zip`;
const zip = path.join(out, zipName);
fs.rmSync(zip, { force: true });
// The tar that ships with Windows writes zip files too.
execFileSync("C:/Windows/System32/tar.exe", ["-a", "-c", "-f", zip, "-C", stage, ...fs.readdirSync(stage)]);
const z = fs.readFileSync(zip);
const manifest = {
  schema: 1, version, date: new Date().toISOString().slice(0, 10), notes, exe: "person.exe",
  archive: { url: zipName, size: z.length, sha256: hash(z) }, files: list,
};
fs.writeFileSync(path.join(out, "manifest.json"), JSON.stringify(manifest, null, 1));
fs.rmSync(stage, { recursive: true, force: true });
// The installer goes out under a name without a version: README.md links to it.
const setup = path.join(root, "launcher/src-tauri/target/release/bundle/nsis");
const conf = JSON.parse(fs.readFileSync(path.join(root, "launcher/src-tauri/tauri.conf.json"), "utf8"));
fs.copyFileSync(path.join(setup, `${conf.productName}_${conf.version}_x64-setup.exe`), path.join(out, "FiveStars-Setup.exe"));
const mb = (n) => (n / 1e6).toFixed(0) + " MB";
console.log(`${zipName}: ${list.length} files, ${mb(list.reduce((s, f) => s + f.size, 0))} -> ${mb(z.length)}`);
console.log(out);
