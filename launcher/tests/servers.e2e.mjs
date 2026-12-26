// The launcher, the real game and the network between them.
//
//   node launcher/tests/servers.e2e.mjs [person.exe] [folder for screenshots]
//
// Needs the same debug build of the launcher as e2e.mjs. One game runs at a time;
// the player on the other side is this script, in the bytes of src/net/Wire.h.
// Everything it writes is in a new temporary folder.
import { execFile, execFileSync, spawn } from "node:child_process";
import { promisify } from "node:util";
import { createSocket } from "node:dgram";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const game = path.resolve(process.argv[2] ?? path.join(here, "../../build/person.exe"));
const shots = process.argv[3] && path.resolve(process.argv[3]);
const exe = path.join(here, "../src-tauri/target/debug/five-stars-launcher.exe");
const home = mkdtempSync(path.join(tmpdir(), "five-stars-servers-"));
const player = path.join(home, "player");
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let failed = 0;
const check = (ok, what) => { console.log(`${ok ? "  ok  " : "  FAIL"}  ${what}`); if (!ok) failed++; };

// ---- the wire ---------------------------------------------------------------
const HELLO = 1, WELCOME = 2, STATE = 3, LEAVE = 4, DISCOVER = 5, ANNOUNCE = 6;
const head = (type, sender = 0) => { const b = Buffer.alloc(10); b.writeUInt32LE(0x31304d50, 0); b[4] = 1; b[5] = type; b.writeUInt16LE(1, 6); b[8] = sender; return b; };
const words = (s, n) => { const b = Buffer.alloc(n); b.write(s, "utf8"); return b; };
const read = (b) => b.toString("utf8").replace(/\0.*$/s, "");
const announce = (title, players, port, district) => {
  const p = Buffer.alloc(3); p[0] = players; p.writeUInt16LE(port, 1);
  return Buffer.concat([head(ANNOUNCE), words("Marta", 16), p, Buffer.from([district, 8]), words("", 16), words(title, 64)]);
};
const card = (b) => ({ name: read(b.subarray(10, 26)), players: b[26], port: b.readUInt16LE(27), district: b[29], most: b[30], title: read(b.subarray(47, 111)) });

mkdirSync(home, { recursive: true });
const full = createSocket("udp4"), host = createSocket("udp4");
await new Promise((r) => full.bind(27118, "127.0.0.1", r));
await new Promise((r) => host.bind(27117, "127.0.0.1", r));
full.on("message", (b, a) => { if (b[5] === DISCOVER) full.send(announce("Полный", 8, 27118, 1), a.port, a.address); });
const seen = { hello: "", states: 0 };
host.on("message", (b, a) => {
  if (b[5] === DISCOVER) host.send(announce("Ночной город", 1, 27117, 0), a.port, a.address);
  if (b[5] === HELLO) {
    seen.hello = read(b.subarray(10, 26));
    const w = Buffer.alloc(1 + 16 + 12 + 4 + 4 + 1); w[0] = 1; w.write("Marta", 1); w.writeFloatLE(20.5, 33);
    host.send(Buffer.concat([head(WELCOME), w]), a.port, a.address);
  }
  if (b[5] === STATE) { seen.states++; host.send(Buffer.concat([head(STATE, 0), b.subarray(10)]), a.port, a.address); }
});

writeFileSync(path.join(home, "settings.json"), JSON.stringify({
  language: "ru", fullscreen: false, width: 1280, height: 720, quality: "low", volume: 0, minimize: false, nick: "Boris",
  customExe: game, source: path.join(home, "none.json"), serverDistrict: "village",
  recent: [{ address: "127.0.0.1:27117", title: "" }, { address: "127.0.0.1:27118", title: "" }, { address: "127.0.0.1:27119", title: "Ушедший" }],
}));

const app = spawn(exe, { env: { ...process.env, FIVE_STARS_HOME: home, WEBVIEW2_USER_DATA_FOLDER: path.join(home, "webview") } });
// Never the blocking kind while the other player, who is this script, has to answer.
const ps = async (line) => (await promisify(execFile)("powershell", ["-NoProfile", "-c", line])).stdout.trim();
const running = async () => {
  const out = await ps(`[Console]::OutputEncoding=[Text.Encoding]::UTF8; Get-CimInstance Win32_Process -Filter "ParentProcessId=${app.pid} and Name='person.exe'" | % { "$($_.ProcessId)|$($_.CommandLine)" }`);
  return out ? { pid: Number(out.split("|")[0]), line: out.slice(out.indexOf("|") + 1) } : null;
};
const appears = async (not) => { for (let i = 0; i < 80; i++) { const g = await running(); if (g && g.pid !== not) return g; await sleep(400); } return null; };
// Keys straight to the game's window: whatever else is on the screen gets none.
const keys = (pid, ...vk) => ps(`Add-Type -Name W -Namespace K -MemberDefinition '[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);'
$h=(Get-Process -Id ${pid}).MainWindowHandle; foreach($k in ${vk.join(",")}){[void][K.W]::PostMessage($h,0x100,[IntPtr]$k,[IntPtr]0);Start-Sleep -m 200;[void][K.W]::PostMessage($h,0x101,[IntPtr]$k,[IntPtr]0);Start-Sleep -m 400}`);
const close = (pid) => { try { execFileSync("taskkill", ["/PID", pid], { stdio: "ignore" }); } catch {} };
const ENTER = 13, UP = 38, RIGHT = 39, DOWN = 40;

// Killed from outside, it would leave a launcher and a game behind: it stops itself.
const late = setTimeout(async () => {
  console.log("  FAIL  five minutes are up");
  const g = await running().catch(() => null);
  if (g) try { execFileSync("taskkill", ["/F", "/PID", g.pid]); } catch {}
  app.kill(); process.exit(1);
}, 300000);

try {
  let page;
  for (let i = 0; i < 240 && !page; i++) {
    await sleep(250);
    page = await fetch("http://127.0.0.1:9333/json").then((r) => r.json()).then((l) => l.find((t) => t.type === "page"), () => null);
  }
  if (!page) throw new Error("the window did not open");
  const ws = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((r, x) => { ws.onopen = r; ws.onerror = x; });
  let id = 0; const wait = new Map(), errors = [];
  ws.onmessage = (m) => {
    const d = JSON.parse(m.data);
    if (d.id) { wait.get(d.id)?.(d.result); wait.delete(d.id); }
    if (d.method === "Runtime.exceptionThrown") errors.push(d.params.exceptionDetails.text);
  };
  const send = (method, params = {}) => new Promise((r) => { wait.set(++id, r); ws.send(JSON.stringify({ id, method, params })); });
  await send("Runtime.enable");
  const js = async (expression) => (await send("Runtime.evaluate", { expression, awaitPromise: true, returnByValue: true, userGesture: true })).result?.value;
  const says = (t) => `document.body.innerText.includes(${JSON.stringify(t)})`;
  const until = async (what, expression, ms = 15000) => {
    for (const end = Date.now() + ms; Date.now() < end; await sleep(150)) if (await js(`!!(${expression})`)) { check(true, what); return; }
    check(false, `${what}. On screen: ${(await js("document.body.innerText")).replace(/\s+/g, " ").slice(0, 400)}`);
    throw new Error("stopped at: " + what);
  };
  const press = async (t, row = "") => {
    const got = await js(`(() => { const at = ${JSON.stringify(row)} ? [...document.querySelectorAll(".server")].find((r) => r.innerText.includes(${JSON.stringify(row)})) : document;
      const b = [...at?.querySelectorAll("button") ?? []].find((b) => b.textContent.trim() === ${JSON.stringify(t)} && !b.disabled); b?.click(); return !!b; })()`);
    if (!got) throw new Error(`no button to press: ${t} ${row}`);
  };
  const shot = async (name) => {
    if (!shots) return;
    mkdirSync(shots, { recursive: true });
    writeFileSync(path.join(shots, name + ".png"), Buffer.from((await send("Page.captureScreenshot")).data, "base64"));
  };

  const started = async (not) => {
    const g = await appears(not);
    if (!g) throw new Error("no game started. On screen: " + (await js("document.body.innerText")).replace(/\s+/g, " ").slice(-400));
    return g;
  };

  console.log("[the list]");
  await until("the launcher counts the servers", says("Открыто серверов рядом") + "||" + says("Создайте сервер"));
  await press("Серверы");
  await until("an open server is listed with its title", says("Ночной город"));
  check(await js(says("Вашингтон-сквер · хозяин Marta")), "its district and host");
  check(await js(`[...document.querySelectorAll(".server")].find((r) => r.innerText.includes("Полный")).querySelector("button").disabled`), "a full one cannot be entered");
  check(await js(`[...document.querySelectorAll(".server")].find((r) => r.innerText.includes("Ушедший")).innerText.includes("не отвечает")`), "one that is gone says so");
  await shot("1_list");
  await press("Войти", "Ушедший");
  await until("entering it explains why not", says("Сервер не отвечает"));
  check(!(await running()), "and no game was started for nothing");

  console.log("[joining]");
  await press("Войти", "Ночной город");
  let g = await started();
  console.log("        " + g?.line);
  check(/-res 1280x720 -lang ru -name Boris -launched -menu -join 127\.0\.0\.1:27117 -village/.test(g?.line ?? ""), "the game goes to the host's district");
  await sleep(4000);
  check(seen.hello === "", "it waits on its own menu for the character");
  await keys(g.pid, DOWN, RIGHT, UP, ENTER);
  for (let i = 0; i < 240 && seen.states < 20; i++) await sleep(500);
  check(seen.hello === "Boris", `the host hears hello from ${seen.hello}`);
  check(seen.states >= 20, `and where he walks (${seen.states} times)`);
  check(existsSync(path.join(player, "start.txt")) && readFileSync(path.join(player, "start.txt"), "utf8").includes("woman 1"), "the character chosen in the menu is remembered");
  close(g.pid);
  await until("leaving is noticed", `[...document.querySelectorAll("button")].some((b) => b.textContent === "Создать сервер" && !b.disabled)`, 30000);

  console.log("[hosting]");
  await js(`(() => { const i = document.querySelector('input[aria-label="Название"]'); Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value").set.call(i, "Двор Бориса"); i.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  await press("Создать сервер");
  g = await started();
  console.log("        " + g?.line);
  check(/-menu -host -village -server "Двор Бориса"/.test(g?.line ?? ""), "the title and the district go along");
  await until("the launcher waits for it", says("Сервер запускается"));
  await sleep(3500);
  await keys(g.pid, ENTER);
  await until("and sees it open", says("Сервер открыт"), 120000);
  // The clipboard is the user's: text is put back, and anything else is not touched.
  const board = await ps("Add-Type -A System.Windows.Forms; $c=[Windows.Forms.Clipboard]; if($c::GetDataObject().GetFormats().Count -eq 0){'empty'}elseif($c::ContainsText()){'text'+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($c::GetText()))}else{'other'}");
  if (board !== "other") {
    await press("Скопировать адрес");
    await until("the address is copied", says("Скопировано"), 4000);
    const got = await ps("Get-Clipboard");
    check(/^\d+\.\d+\.\d+\.\d+:27015$/.test(got) && !got.startsWith("127."), `and it is ${got}`);
    await ps(board === "empty" ? "Add-Type -A System.Windows.Forms; [Windows.Forms.Clipboard]::Clear()" : `Add-Type -A System.Windows.Forms; [Windows.Forms.Clipboard]::SetText([Text.Encoding]::UTF8.GetString([Convert]::FromBase64String('${board.slice(4)}')))`);
  } else console.log("  --    the clipboard holds something that is not text: not tried");
  check(await js(`[...document.querySelectorAll(".server button")].filter((b) => b.textContent === "Войти").every((b) => b.disabled)`), "no other server can be entered meanwhile");
  await shot("2_hosting");
  const guest = createSocket("udp4"), heard = {};
  guest.on("message", (b) => { heard[b[5]] = b; });
  guest.send(head(DISCOVER, 255), 27015, "127.0.0.1");
  guest.send(Buffer.concat([head(HELLO, 255), words("Guest", 16)]), 27015, "127.0.0.1");
  await sleep(1500);
  const c = heard[ANNOUNCE] && card(heard[ANNOUNCE]);
  check(c?.title === "Двор Бориса" && c.name === "Boris" && c.district === 0 && c.most === 8, `it says ${JSON.stringify(c)}`);
  check(!!heard[WELCOME], "a guest is welcomed");
  const stay = setInterval(() => guest.send(Buffer.concat([head(STATE, 1), Buffer.alloc(37)]), 27015, "127.0.0.1"), 200);
  await until("and counted in the launcher", says("2 из 8 игроков"), 12000);
  clearInterval(stay);
  guest.send(head(LEAVE, 1), 27015, "127.0.0.1");

  console.log("[back to the start screen]");
  await keys(g.pid, 27, UP, UP, ENTER);
  await sleep(600);
  await keys(g.pid, UP, ENTER);
  const again = await started(g.pid);
  console.log("        " + again?.line);
  check(/-launched -menu\s*$/.test(again?.line ?? ""), "the launcher starts it again, on the start screen");
  await until("the server is gone", `!${says("Сервер открыт")} && !${says("Сервер запускается")}`);
  await js(`[...document.querySelectorAll("nav button")][0].click()`);
  check(await js(says("Игра запущена")), "and the game still counts as running");
  await sleep(3500);
  await keys(again.pid, 27);
  await until("until it is closed there", `document.querySelector(".primary")?.textContent === "Играть"`, 30000);
  check(!(await js(says("с ошибкой"))), "without an error");

  console.log("[shared settings]");
  const file = readFileSync(path.join(player, "settings.txt"), "utf8");
  check(/^reflections 0$/m.test(file) && /^volume 0$/m.test(file), "the old launcher's choice is in the game's file");
  await press("Настройки");
  await js(`[...document.querySelectorAll("label")].find((l) => l.textContent === "Высокое").click()`);
  await sleep(700);
  check(/^reflections 1$/m.test(readFileSync(path.join(player, "settings.txt"), "utf8")), "a new one gets there");
  check(errors.length === 0, `no errors in the window ${errors.join("; ")}`);
} catch (e) { failed++; console.log("  FAIL  " + e.message); }
finally {
  clearTimeout(late);
  const g = await running();
  if (g) execFileSync("taskkill", ["/F", "/PID", g.pid]);
  app.kill(); host.close(); full.close();
  await sleep(2500);                              // the browser part lets go of its files last
  try { rmSync(home, { recursive: true, force: true, maxRetries: 5 }); } catch { console.log("left behind: " + home); }
}
console.log(failed ? `FAILED (${failed})` : "all good");
process.exit(failed ? 1 : 0);
