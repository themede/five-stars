// Is there an English line for every piece of Russian text the game can show?
//   node tests/lang_coverage.js
// Reads the string literals out of the sources and looks them up in src/core/Lang.h
// the way tr() does: numbers as #, parts divided by two spaces one by one.
const fs = require("node:fs"), path = require("node:path");
const src = path.join(__dirname, "../src");
const lang = fs.readFileSync(path.join(src, "core/Lang.h"), "utf8") + fs.readFileSync(path.join(src, "core/LangMenu.h"), "utf8") + fs.readFileSync(path.join(src, "core/LangGoods.h"), "utf8");
const pairs = [...lang.matchAll(/\{ L"([^"]*)", L"([^"]*)" \}/g)].map((m) => [m[1], m[2]]);
const known = new Set(pairs.map((p) => p[0]));
const cyr = /[А-Яа-яЁё]/;
// A language names itself; the other two are glued to a number before tr() sees them.
const ownWords = new Set(["Русский", "Клавиша ", ", вы хост"]);
const missing = [], walk = (d) => fs.readdirSync(d, { withFileTypes: true }).forEach((e) => {
  const p = path.join(d, e.name);
  if (e.isDirectory()) return walk(p);
  if (!/\.(cpp|h)$/.test(p) || /Lang(Menu|Goods)?\.h$/.test(p)) return;
  fs.readFileSync(p, "utf8").split(/\r?\n/).forEach((line, i) => {
    for (const m of line.replace(/\/\/.*/, "").matchAll(/L"((?:[^"\\]|\\.)*)"/g)) {
      if (!cyr.test(m[1])) continue;
      const signs = m[1].includes("%+") ? ["+", "-"] : [""];
      for (const sign of signs) {
        const text = m[1].replace(/%\+[\d.]*[df]/g, sign + "#").replace(/%[\d.]*[df]/g, "#").replace(/%%/g, "%").replace(/\d+(\.\d+)?/g, "#");
        for (const part of known.has(m[1]) ? [] : text.split(/ {2,}/))
          if (cyr.test(part) && !known.has(part) && !ownWords.has(part)) missing.push(`${path.relative(src, p)}:${i + 1}  ${part}`);
      }
    }
  });
});
walk(src);
// The other way round, for the screens written in English: what the player meets there.
const names = new Set(["Tab", "Caps", "Backspace", "Insert", "Del", "Home", "End", "Page Up", "Page Down", "Shift", "Ctrl", "Esc", "English", "Enter", "FIVE STARS"]);
const pieces = new Set(["to the", "Found", "more will be written once you have tried the things they are about.", "-# min", "north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"]);   // of longer lines
const tools = new Set(["weather", "clock", "exposure", "demo", "repair", "smoothing"]);   // the keys of the makers
for (const f of ["Settings.cpp", "PauseMenu.cpp", "PauseMenuDraw.cpp", "Journal.cpp", "Hints.cpp", "StartMenu.cpp"])
  fs.readFileSync(path.join(src, "game", f), "utf8").split(/\r?\n/).forEach((line, i) => {
    for (const m of line.replace(/^\s*\/\/.*/, "").matchAll(/L"((?:[^"\\]|\\.)*)"/g)) {
      const t = m[1].replace(/%0?[\d.]*(lld|[df])/g, "#").replace(/\d+(\.\d+)?/g, "#").replace(/^[ ,]+|[ ,]+$/g, "");
      if (!/[A-Za-z]{2}/.test(t.replace(/%ls/g, "").replace(/\\u[0-9A-Fa-f]{4}/g, "")) || known.has(t) || known.has(m[1]) || names.has(t) || tools.has(t) || pieces.has(t) || /^Num /.test(t)) continue;
      missing.push(`${f}:${i + 1}  ${t}`);
    }
  });
const bad = pairs.filter(([a, b]) => (a.match(/#/g) ?? []).length !== (b.match(/#/g) ?? []).length || !b);
const twice = pairs.map((p) => p[0]).filter((a, i, all) => all.indexOf(a) !== i);
missing.forEach((m) => console.log("no translation: " + m));
bad.forEach((b) => console.log("numbers differ: " + b.join(" | ")));
twice.forEach((t) => console.log("listed twice: " + t));
console.log(missing.length + bad.length + twice.length ? "FAILED" : `all good, ${pairs.length} lines`);
process.exit(missing.length + bad.length + twice.length ? 1 : 0);
