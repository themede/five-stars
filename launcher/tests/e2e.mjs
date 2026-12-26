// Drives the real launcher through the real game: serves a package from this
// machine, clicks what a player clicks, and looks at the disk and the process
// list for the result.
//
//   node launcher/tests/e2e.mjs [release dir] [folder for screenshots]
//
// It needs a package from tools/release/pack.js and a debug build whose window
// listens on port 9333 (the program that is handed out has no such port):
//   npx tauri build --debug --no-bundle --config tests/tauri.e2e.json
// Everything it writes is in a new temporary folder; an installed launcher is not touched.
import { execFileSync, spawn } from "node:child_process";
import { createReadStream, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { createServer } from "node:http";
import { pipeline, Transform } from "node:stream";
import { tmpdir } from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const release = path.resolve(process.argv[2] ?? path.join(here, "../../build_pkg/release"));
const shots = process.argv[3] && path.resolve(process.argv[3]);
const exe = path.join(here, "../src-tauri/target/debug/five-stars-launcher.exe");
const manifest = JSON.parse(readFileSync(path.join(release, "manifest.json"), "utf8"));
const home = mkdtempSync(path.join(tmpdir(), "five-stars-e2e-"));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? "  ok  " : "  FAIL"}  ${what}`); if (!ok) failed++; };

// Slow enough that "stop" has something to stop.
const ranges = [];
const server = createServer((q, a) => {
  const file = path.join(release, path.basename(q.url));
  if (!existsSync(file)) return a.writeHead(404).end();
  const size = statSync(file).size, from = Number(/bytes=(\d+)-/.exec(q.headers.range ?? "")?.[1] ?? 0);
  if (file.endsWith(".zip")) ranges.push(from);
  a.writeHead(from ? 206 : 200, { "Content-Length": size - from });
  const s = createReadStream(file, { start: from, highWaterMark: 1 << 20 });
  const slow = new Transform({ transform(b, _, next) { setTimeout(() => next(null, b), ranges.length === 1 ? 40 : 0); } });
  pipeline(s, slow, a, () => {});                 // an error here is the launcher hanging up
});
await new Promise((r) => server.listen(0, "127.0.0.1", r));
writeFileSync(path.join(home, "settings.json"), JSON.stringify({
  source: `http://127.0.0.1:${server.address().port}/manifest.json`,
  language: "ru", fullscreen: false, width: 1280, height: 720, quality: "medium", rays: "low", minimize: false, volume: 0,
}));

const port = 9333;
const app = spawn(exe, { env: { ...process.env, FIVE_STARS_HOME: home, WEBVIEW2_USER_DATA_FOLDER: path.join(home, "webview") } });
const gamePid = () => {
  const out = execFileSync("powershell", ["-NoProfile", "-c",
    `Get-CimInstance Win32_Process -Filter "ParentProcessId=${app.pid} and Name='person.exe'" | % { "$($_.ProcessId)|$($_.CommandLine)" }`]).toString().trim();
  return out ? { pid: out.split("|")[0], line: out.slice(out.indexOf("|") + 1) } : null;
};

try {
  let page;
  for (let i = 0; i < 60 && !page; i++) {
    await sleep(250);
    page = await fetch(`http://127.0.0.1:${port}/json`).then((r) => r.json()).then((l) => l.find((t) => t.type === "page"), () => null);
  }
  if (!page) throw new Error("the window did not open");
  const ws = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((r, x) => { ws.onopen = r; ws.onerror = x; });
  let id = 0; const wait = new Map(), errors = [];
  ws.onmessage = (m) => {
    const d = JSON.parse(m.data);
    if (d.id) { wait.get(d.id)?.(d.result); wait.delete(d.id); }
    if (d.method === "Runtime.exceptionThrown") errors.push(d.params.exceptionDetails.text);
    if (d.method === "Log.entryAdded" && d.params.entry.level === "error") errors.push(d.params.entry.text);
  };
  const send = (method, params = {}) => new Promise((r) => { wait.set(++id, r); ws.send(JSON.stringify({ id, method, params })); });
  await send("Runtime.enable"); await send("Log.enable");
  const js = async (expression) => (await send("Runtime.evaluate", { expression, awaitPromise: true, returnByValue: true })).result?.value;
  const button = (t) => `[...document.querySelectorAll("button")].find((b) => b.textContent.trim() === ${JSON.stringify(t)} && !b.disabled)`;
  const until = async (what, expression, ms = 20000) => {
    for (const end = Date.now() + ms; Date.now() < end; await sleep(100)) if (await js(`!!(${expression})`)) { check(true, what); return; }
    check(false, `${what}. On screen: ${(await js("document.body.innerText")).replace(/\s+/g, " ").slice(0, 300)}`);
    throw new Error("stopped at: " + what);
  };
  const click = async (t) => { if (!(await js(`(() => { const b = ${button(t)}; b?.click(); return !!b; })()`))) throw new Error("no button to press: " + t); };
  const shot = async (name) => {
    if (!shots) return;
    mkdirSync(shots, { recursive: true });
    writeFileSync(path.join(shots, name + ".png"), Buffer.from((await send("Page.captureScreenshot")).data, "base64"));
  };
  const says = (t) => `document.body.innerText.includes(${JSON.stringify(t)})`;

  await until("a fresh launcher offers to install", button("Установить"));
  await shot("1_install");
  await click("Установить");
  await until("the download shows itself", says("Скачиваем игру"));
  await sleep(1200);
  await shot("2_download");
  await click("Остановить");
  await until("it can be stopped", button("Установить"));
  check(!existsSync(path.join(home, "game")), "nothing half-installed is left");
  await click("Установить");
  await until("and carried on to the end", says("Игра установлена"), 60000);
  check(ranges.length === 2 && ranges[1] > 0, `from where it stopped (${(ranges[1] / 1e6).toFixed(0)} MB)`);
  check(existsSync(path.join(home, "game", manifest.exe)), "the program is on the disk");
  check(await js('document.querySelectorAll(".fresh li").length') === Math.min(3, manifest.notes.length), "the first page tells what is new");
  check(await js(says(manifest.notes[0].split(" | ")[1])), "in Russian");
  await until("the button plays now", 'document.querySelector(".primary")?.textContent === "Играть"');
  await shot("3_ready");

  await click("Файлы");
  await until("the files page", button("Проверить файлы"));
  check(!(await js('document.querySelector(".developer").open')), "the developer's part is shut");
  await click("Проверить файлы");
  await until("an untouched game verifies", says("Все файлы на месте"));
  writeFileSync(path.join(home, "game", manifest.files.at(-1).path), "broken");
  await click("Проверить файлы");
  await until("a broken file is found", says("Повреждено файлов: 1"));
  await shot("4_files");
  await click("Переустановить");
  await until("and repaired", says("Игра установлена"), 60000);

  await click("Играть");                        // the tab
  await until("back on the first page", 'document.querySelector(".primary")');
  await js('document.querySelector(".primary").click()');
  await until("the launcher knows the game is running", says("Игра запущена"));
  let game = null;
  for (let i = 0; i < 20 && !game; i++) { game = gamePid(); if (!game) await sleep(300); }
  check(!!game, "the game's process is there");
  console.log("        " + game?.line);
  check(/-res 1280x720 -rt low -lang ru -build [\d.]+ -launched -menu/.test(game?.line ?? ""), "started with the chosen settings");
  const shared = readFileSync(path.join(home, "player", "settings.txt"), "utf8");
  check(/^volume 0$/m.test(shared) && /^shadows 80$/m.test(shared), "and the rest is in the game's own file");
  await sleep(6000);
  check(gamePid()?.pid === game?.pid, "and still running six seconds later");
  if (game) execFileSync("taskkill", ["/PID", game.pid]);     // asks it to close, as the cross does
  await until("closing it is noticed", 'document.querySelector(".primary")?.textContent === "Играть"');
  check(!(await js(says("с ошибкой"))), "and it closed without an error");

  await click("Настройки");
  await until("the settings page", says("Язык · Language"));
  await js('[...document.querySelectorAll("label")].find((l) => l.textContent === "English").click()');
  await until("the window turns English", button("Files"));
  await shot("5_english");
  await js('[...document.querySelectorAll("label")].find((l) => l.textContent === "Русский").click()');
  await until("and Russian again", button("Файлы"));

  await click("Файлы");
  await until("removal asks first", button("Удалить"));
  await click("Удалить"); await sleep(200); await click("Да, удалить");
  await until("the game is removed", says("Игра удалена"));
  check(!existsSync(path.join(home, "game")) && existsSync(path.join(home, "player")), "the player's folder stays");
  check(errors.length === 0, `no errors in the window ${errors.join("; ")}`);
} catch (e) { failed++; console.log("  FAIL  " + e.message); }
finally {
  const game = gamePid();
  if (game) execFileSync("taskkill", ["/F", "/PID", game.pid]);
  app.kill(); server.close(); server.closeAllConnections();
  await sleep(800);
  try { rmSync(home, { recursive: true, force: true, maxRetries: 5 }); } catch { console.log("left behind: " + home); }
}
console.log(failed ? `FAILED (${failed})` : "all good");
process.exit(failed ? 1 : 0);
