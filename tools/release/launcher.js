// Builds the launcher and its installer for handing out.
//
//   node tools/release/launcher.js
//
// Rust writes the paths of its sources into the program, and with them the name
// of whoever built it. They are replaced here, and the result is looked through.
const { execSync } = require("node:child_process");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");

const root = path.resolve(__dirname, "../..");
const launcher = path.join(root, "launcher");
const flags = [[os.homedir(), "home"], [root, "src"]].map(([a, b]) => `--remap-path-prefix=${a}=${b}`);
execSync("npx tauri build", {
  cwd: launcher, stdio: "inherit",
  env: { ...process.env, CARGO_ENCODED_RUSTFLAGS: flags.join("\x1f") },
});
const exe = fs.readFileSync(path.join(launcher, "src-tauri/target/release/five-stars-launcher.exe")).toString("latin1").toLowerCase();
const name = path.join("users", os.userInfo().username).toLowerCase();
if (exe.includes(name) || exe.includes(name.replace(/\\/g, "/"))) throw new Error("the launcher still names " + name);
