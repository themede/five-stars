import fs from "node:fs";
import { NodeIO, Document, getBounds } from "@gltf-transform/core";
import { ALL_EXTENSIONS } from "@gltf-transform/extensions";
import { transformPrimitive } from "@gltf-transform/functions";
import { MeshoptSimplifier } from "meshoptimizer";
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
async function read(file, dir = 1, mirrorX = false) {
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

// Convert the source revisions listed in assets/cars/CREDITS.md. The
// component numbering is specific to these files and the locked toolchain.
import { createHash } from "node:crypto";
import { join } from "node:path";
const fleet = [
  {
    file: "mini",
    path: "glbs/000-004/e1844792ba984d40a7af37c90223bb17.glb",
    hash: "a6650ba3c8fbc3035930325652d3641e4fb7cac7da5f860e3b06a1b36e157aae",
    dir: 1,
    front: 1454,
    rear: -1293,
    dx: -2,
  },
  {
    file: "turbo",
    path: "glbs/000-009/70fbe62656ec4bd0b136c4a52ee39904.glb",
    hash: "d59b978a2272e7e257652a586ccbc953b23381e77d4012a1bd453406af895acf",
    dir: -1,
    front: 1253,
    rear: -1406,
    dx: 0,
  },
  {
    file: "v8",
    path: "glbs/000-128/749497d4a4054240b81305d120b6d18d.glb",
    hash: "e8cfed8d51c189a0457f047da3ce5d373c51935cbf4ffc140b4734e578ef81d9",
    dir: 1,
    front: 1358,
    rear: -1232,
    dx: 0,
  },
  {
    file: "stage",
    path: "glbs/000-063/b47d5a1932e348adb1544ba4c064db80.glb",
    hash: "3d0d7a978ccff23c7cac5a2a46584a9c1fee7937d5d57374076d91229e7f5dbc",
    dir: -1,
    front: 1252,
    rear: -1279,
    dx: 0,
  },
  {
    file: "cargo",
    path: "glbs/000-029/152f62800be34652af0545487129ca2e.glb",
    hash: "e4b849036c37ac8f4b248ab2dd1c13b6a28f4e4061a012c8958f4d13f1492ab2",
    dir: 1,
    front: 1444,
    rear: -1287,
    dx: 0,
  },
  {
    file: "volt",
    path: "glbs/000-013/95f32d0d23bf4db48b1b28843385685f.glb",
    hash: "20548c667165267210524a84f86fde477072e5f4bb0bfefb05ae8ede83d900b7",
    dir: -1,
    front: 1381,
    rear: -1361,
    dx: 0,
  },
  {
    file: "executive",
    path: "glbs/000-021/8095e37cc664438d9e0995481280da97.glb",
    hash: "a3db751aa1ae804a380a48ef865f911150b59d829c5e940ce7b6612a360c806c",
    dir: 1,
    front: 1465,
    rear: -1204,
    dx: 0,
  },
  {
    file: "estate",
    path: "glbs/000-028/78fdc001b19042acabfd2629a2b0388f.glb",
    hash: "4775451d7f34104173389b6dbcd367981671172efa8d086179a232faa8c4c025",
    dir: 1,
    front: 1368,
    rear: -1233,
    dx: 11,
  },
  {
    file: "trail",
    path: "glbs/000-006/86a37531f3b2492da2fbd57da9dbe85a.glb",
    hash: "1d9d8013f1bbcff9cce26b558dfdfca6ff9e01e1634b0efc51cb10660ff0939d",
    dir: 1,
    front: 1586,
    rear: -1037,
    dx: 0,
  },
  {
    file: "boxtruck",
    path: "glbs/000-083/cbc508a5ad424d79b2f2c8a3de7e1cd3.glb",
    hash: "37c87188bd2a07beec88d564b9e62ca6808217b14e911935d7a3bc36df581618",
    dir: 1,
    front: 1623,
    rear: -1079,
    dx: 0,
  },
  {
    file: "citybus",
    path: "glbs/000-007/a1a4bc64ec224ba18208829f36a8d47d.glb",
    hash: "fe37032db4552dffad61eb3a7a4861e423eca571641d09439e367fae06ec9980",
    dir: -1,
    mirrorX: true,
    front: 1399,
    rear: -969,
    dx: 20,
  },
];
const [src, dst, ...options] = process.argv.slice(2);
if (!src || !dst) throw Error("Usage: node prepare-fleet.mjs SOURCE_DIR OUTPUT_DIR [--fetch] [--expansion] [--only=NAME]");
const only = options.find((s) => s.startsWith("--only="))?.slice(7);
const download = options.includes("--fetch");
const expansion = options.includes("--expansion") ? await import("./expansion.mjs") : null;
fs.mkdirSync(dst, { recursive: true });
if (download) fs.mkdirSync(src, { recursive: true });
await MeshoptSimplifier.ready;
// Paint and the three special finishes match the shader tags in CarDesign.
const colors = {
  paint: [1, 1, 1],
  rubber: [0.032, 0.036, 0.042],
  black: [0.012, 0.016, 0.021],
  smoke: [0.026, 0.041, 0.058],
  mirror: [0.39, 0.52, 0.63],
  chrome: [0.53, 0.57, 0.6],
  alloy: [0.285, 0.319, 0.371],
  amber: [0.955, 0.249, 0.021],
  wine: [0.29, 0.008, 0.019],
  red: [0.98, 0.042, 0.023],
  ivory: [0.74, 0.723, 0.62],
  glass: [0.134, 0.23, 0.54],
  shade: [0.073, 0.129, 0.32],
  silver: [0.75, 0.82, 0.92],
  ice: [0.86, 0.948, 1],
  warm: [1, 0.844, 0.6],
  blue: [0.134, 0.261, 0.434],
};
const side = (x) => (x < 0 ? "_l" : "_r");
const door = (x) => "door" + side(x),
  mirror = (x) => "mirror" + side(x),
  pane = (x) => "side" + side(x),
  beam = (x) => "beam" + side(x),
  stop = (x) => "stop" + side(x);
function choose(spec, c, x, y, z) {
  const { id: i, mat: m, ax: a, w, h, l } = c,
    X = abs(x);
  let role = "shell",
    finish = "black";
  const fascia = z > 1600 ? "nose" : z < -1600 ? "tail" : "shell";
  const sideWindow = (front) => (front ? [pane(x), "glass"] : ["fixed", "shade"]);
  switch (spec.file) {
    case "boxtruck":
      if (m === 3 || m === 8 || m === 7) return; // opaque dummy cab, old wheels
      if (m === 0) {
        if ([19, 79, 140, 142, 171, 173].includes(i)) return; // duplicate inward panes
        if (i === 18) return ["rear", "glass"];
        if (i === 78) return ["screen", "glass"];
        if (i === 41 || i === 42) return [stop(x), "red"];
        return sideWindow(z > 560);
      }
      if (m === 1)
        return z < 0 ? ["tail", "wine"] : [90, 91].includes(i) ? ["nose", "smoke"] : ["nose", "amber"];
      if (m === 6) return ["nose", "silver"];
      if (a > 600 && c.z > 1050 && c.y > 640) return [mirror(x), "black"];
      if (i === 3) return ["shell", "alloy"];
      if (z < 110 && y > 522) return [z < -2150 ? "boot" : "shell", m === 5 ? "ivory" : "silver"];
      if (z < -1810) return ["tail", "black"];
      if (z > 1300 && y > 570 && X < 490 && m === 5) return ["hood", "paint"];
      if (i === 1 || z > 1850) return ["nose", m === 5 ? "paint" : "black"];
      if (X > 414 && y > 347 && y < 1070 && z > 564 && z < 1150 && l < 1050)
        return [door(x), m === 5 ? "paint" : "rubber"];
      return ["shell", m === 5 ? "paint" : "rubber"];
    case "citybus":
      if (m === 15) {
        if (i === 291) return ["screen", "glass"];
        if (i === 533) return ["rear", "glass"];
        if (i === 528) return ["fixed", "shade"];
        return sideWindow(c.z > 1360);
      }
      // Preserve the passenger compartment, rails and folding entry. Replace the
      // static driver's bucket, steering column and control desk with live parts.
      if (
        [42, 50, 51, 116, 124, 145].includes(i) ||
        (m === 1 && c.z > 1500 && c.y < 1370 && c.y > 840 && a < 605)
      )
        return;
      if (m === 6) return ["inside", "blue"];
      if (m === 5) return ["inside", "amber"];
      if (m >= 11 && m <= 14) return ["inside", m === 11 ? "red" : "black"];
      if (m === 7) return [fascia, z < -2100 ? "wine" : "amber"];
      if (m === 8 && c.z < -2100) return ["tail", "wine"];
      if (i === 236 || i === 237) return ["nose", "smoke"];
      if (i === 97) return ["hood", "paint"];
      if ([545, 845].includes(i)) return ["boot", i === 545 ? "chrome" : "paint"];
      if (i === 47 || (z > 2010 && y < 820))
        return [fascia, m === 4 ? "paint" : m === 3 ? "chrome" : "rubber"];
      if (X > 600 && z > 1350 && z < 1990 && y > 620 && y < 2090 && l < 1010)
        return [door(x), m === 4 ? "paint" : m === 3 ? "chrome" : "rubber"];
      return [
        "shell",
        ["rubber", "black", "rubber", "alloy", "paint", "amber", "blue", "red", "wine", "ivory", "ivory"][m],
      ];
    case "mini":
      if ([5, 6, 9, 10].includes(m) || i === 43) return;
      if (m === 3) return a < 500 ? [z > 0 ? "screen" : "rear", "glass"] : sideWindow(z > -400);
      if (m === 7) return ["nose", "smoke"];
      if (m === 8) return z > 0 ? ["nose", "amber"] : [stop(x), "red"];
      if (m === 11 || (a > 790 && c.y > 1290 && c.z > 580))
        return [mirror(x), m === 11 ? "chrome" : "rubber"];
      if (i === 5) return ["hood", "paint"];
      if (m === 4) return ["boot", "paint"];
      if (i === 10 || i === 11 || (a > 740 && c.z > -410 && c.z < 710 && c.y > 780 && l < 700))
        role = door(x);
      else if (m === 2) role = fascia;
      finish = m === 0 ? "paint" : m === 2 ? "chrome" : m === 12 ? "alloy" : "rubber";
      break;
    case "turbo":
      if (m === 4 || m >= 8 || i === 58) return;
      if (i === 64) return ["rear", "shade"];
      if (m === 7) {
        if (i === 35)
          return z > 280 ? ["screen", "glass"] : z < -1090 ? ["rear", "shade"] : ["shell", "smoke"];
        if (y < 700) return;
        return sideWindow(z > -300);
      }
      if (m === 1 || i === 57) return ["tail", "wine"];
      if (m === 2) return ["nose", "smoke"];
      if (a > 865 && c.y > 900 && c.z > 350 && l < 400) return [mirror(x), "rubber"];
      if (m === 5) {
        if (i === 0) role = y > 714 && X < 670 ? "hood" : "nose";
        else if (i === 12) role = y > 743 && X < 645 ? "boot" : "tail";
        else if ((i === 37 && z > -278 && X > 700) || (a > 740 && c.z > -275 && c.z < 700 && c.y > 380))
          role = door(x);
        finish = "paint";
      } else {
        if (a < 550 && abs(c.z) < 1340 && w < 660 && m === 3) return;
        role = fascia;
        finish = m === 0 && c.z > 1560 && w < 105 ? "chrome" : m === 6 ? "alloy" : "rubber";
      }
      break;
    case "v8":
      if (i === 40 || i === 67) return; // donor dashboard and right-hand steering
      if ([1, 4, 11, 16].includes(m) || [68, 69].includes(i) || (m === 14 && a < 230 && abs(c.z) > 1750))
        return;
      if (m === 5) return a < 300 ? [z > 0 ? "screen" : "rear", "glass"] : sideWindow(c.z > -400);
      if (m === 12) return ["nose", "smoke"];
      if (m === 13) return c.z < -1490 ? [stop(x), "red"] : c.z > 0 ? ["nose", "amber"] : ["shell", "wine"];
      if (a > 815 && c.y > 815 && c.z > 180 && c.z < 625 && l < 310)
        return [mirror(x), m === 0 ? "chrome" : "paint"];
      if (m === 6) return [i === 13 ? "hood" : i === 41 ? "boot" : "shell", "paint"];
      if (m === 7) {
        role =
          i === 4
            ? "nose"
            : i === 5
              ? "tail"
              : i === 28
                ? "boot"
                : a > 700 && abs(c.z) < 425
                  ? door(x)
                  : "shell";
        finish = "paint";
      } else {
        if (m === 2 && c.y > 750 && a < 600 && abs(c.z) < 1370) return;
        role = fascia;
        finish =
          m === 14 ? "chrome" : m === 15 ? "silver" : m === 10 ? "smoke" : m === 8 ? "rubber" : "black";
      }
      break;
    case "stage":
      // Passenger-side column, stalk and switches from the RHD donor.
      if ([22,45,164,235,364].includes(i)) return;
      if (a < 300 && c.z > 340 && c.z < 705 && c.y > 590 && c.y < 975 && l < 210) return;
      if (m >= 14 || m < 5 || m === 7 || m === 13 || m === 9) return;
      if (m === 12) {
        if (c.z > 1560) return ["nose", "smoke"];
        if (c.z < -1600) return ["tail", "wine"];
        return a < 420 ? [z > 0 ? "screen" : "rear", "glass"] : sideWindow(c.z > -325);
      }
      if (m === 11) return ["tail", "red"];
      if (a > 910 || (X > 908 && y > 909 && z > 420 && z < 710))
        return [mirror(x), m === 6 ? "paint" : "smoke"];
      if (m === 6 || m === 5) {
        role =
          i === 15
            ? "boot"
            : X > 720 && y > 316 && y < 1015 && z > -330 && z < 660
              ? door(x)
              : z > 960 && y > 720 && X < 623
                ? "hood"
                : z < -1625 && y > 875 && X < 635
                  ? "boot"
                  : z > 1620 && y < 660
                    ? "nose"
                    : z < -1650 && y < 700
                      ? "tail"
                      : "shell";
        finish = m === 6 ? "paint" : "rubber";
      } else {
        if (abs(z) < 1480) return;
        role = fascia;
        finish = m === 10 ? "amber" : c.z > 0 ? "alloy" : "wine";
      }
      break;
    case "cargo":
      // The stock dashboard and steering column conflict with the playable
      // instruments and would block the lower half of the windscreen.
      if (m === 2 && [1, 33, 45, 111, 112, 135].includes(i)) return;
      if ([7, 9, 15, 17, 19, 25].includes(m) || [95, 235, 236, 237].includes(i)) return;
      if (m === 27) return ["screen", "glass"];
      if (m === 13) return [i === 92 ? "fixed" : "rear", "shade"];
      if (m === 24 || m === 6 || m === 20 || m === 21) return sideWindow(true);
      if (m === 5) return [stop(x), "red"];
      if (a > 760 && c.y > 890) return [mirror(x), m === 26 ? "chrome" : "rubber"];
      if (m === 22 && c.z > 1650) return ["nose", "smoke"];
      role =
        c.z > 440 && c.z < 1220 && a > 620 && c.y > 560 && l < 870 && c.hi[1] < 1650 && c.hi[2] < 1320
          ? door(x)
          : i === 6 && y > 823
            ? "hood"
            : c.z < -2070 && c.y > 1000 && a < 590
              ? "boot"
              : z < -1860 && y < 725
                ? "tail"
                : z > 1720
                  ? "nose"
                  : "shell";
      finish = m === 4 ? "paint" : m === 1 || m === 14 ? "alloy" : m === 8 ? "silver" : "rubber";
      break;

    case "volt":
      // Solid tinted forms behind the real windows blocked the entire
      // cockpit. Keep the independent clear glazing and the pillar skins.
      if (i === 3 || i === 10 || i === 11) return;
      if ((m > 0 && m < 6) || m === 12 || m === 13 || m > 29) return;
      if (m === 21) return a < 480 ? [z > 0 ? "screen" : "rear", "glass"] : sideWindow(c.z > -280);
      if (m === 23 || m === 22) return ["nose", "smoke"];
      if (m === 25) return [stop(x), "red"];
      if (m === 11) return ["tail", "wine"];
      if (m === 16) {
        role =
          z > 915 && y > 684 && X < 651
            ? "hood"
            : X > 680 && z > -286 && z < 690 && y > 277 && y < 942
              ? door(x)
              : z < -1710 && y > 696 && X < 601
                ? "boot"
                : z > 1750 && y < 610
                  ? "nose"
                  : z < -1700 && y < 637
                    ? "tail"
                    : "shell";
        finish = "paint";
      } else {
        role = fascia;
        finish = [0, 10, 24].includes(m)
          ? "wine"
          : [12, 13, 28, 29].includes(m)
            ? "alloy"
            : m === 18 || m === 20
              ? "smoke"
              : "rubber";
      }
      break;
    case "executive":
      if (m === 5 || i === 17 || (m === 11 && w < 190) || (m === 4 && a < 100 && w < 160 && c.y > 650))
        return;
      if (m === 17) return a < 500 ? [z > 0 ? "screen" : "rear", "glass"] : sideWindow(c.z > 0);
      if (m === 2) return ["tail", "wine"];
      if (a > 795 && c.y > 800) return [mirror(x), m === 0 ? "paint" : m === 8 ? "chrome" : "smoke"];
      if (m === 9) return ["nose", "smoke"];
      if (m === 0) {
        role =
          i === 80
            ? "hood"
            : i === 49
              ? "boot"
              : i === 14
                ? "nose"
                : i === 52
                  ? "tail"
                  : a > 646 && c.z > -45 && c.z < 520 && c.y > 260
                    ? door(x)
                    : "shell";
        finish = "paint";
      } else {
        if (m === 18 && c.y > 800 && a < 565 && c.z > -1300) return;
        role = fascia;
        finish =
          m === 4 || m === 8
            ? "chrome"
            : m === 12 || (m === 6 && w < 50)
              ? "alloy"
              : m === 1
                ? "wine"
                : m === 13
                  ? "alloy"
                  : "black";
      }
      break;
    case "estate":
      if ([265, 343, 348, 357, 382, 438, 466, 490, 515, 650, 747].includes(i)) return;
      if (
        [2, 5, 9, 11, 12, 20, 21, 22, 23].includes(m) ||
        [115, 228].includes(i) ||
        (m === 1 && a < 120 && c.z < -2050 && w < 120)
      )
        return;
      if (m === 7) return ["screen", "glass"];
      if (m === 10) return a < 50 ? ["rear", "shade"] : sideWindow(false);
      if (m === 4 && abs(c.x + 11) < 132 && c.z > 2120 && c.y > 510 && c.y < 640 && w < 180) return;
      if (m === 8) return ["tail", "wine"];
      if (m === 14 && c.z > 1500) return ["nose", "smoke"];
      if (a > 776 && c.y > 838 && c.z > 275) return [mirror(x), m === 1 ? "chrome" : "black"];
      if (a > 553 && c.y > 915 && c.z > 130 && c.z < 420 && l > 830) role = door(x);
      else if (m === 6)
        role =
          i === 21
            ? "nose"
            : i === 31
              ? "tail"
              : i === 77
                ? "hood"
                : a > 690 && c.z > -135 && c.z < 600 && c.y > 375
                  ? door(x)
                  : c.z < -1600 && c.y > 670
                    ? "boot"
                    : "shell";
      else role = fascia;
      finish = m === 6 ? "paint" : m === 1 ? "chrome" : m === 13 ? "wine" : m === 16 ? "smoke" : "rubber";
      break;
    case "trail":
      if ([50, 80, 154, 155, 156, 203].includes(i)) return;
      if (m === 17) {
        if ([198, 240, 241, 242, 243, 244, 248, 214].includes(i) || (a > 600 && l > 770 && h < 137)) return;
        if (c.z < -1800) return ["rear", "glass"];
        if (a < 500) return ["screen", "glass"];
        return sideWindow(c.z > 65);
      }
      if (a > 785 && c.y > 1100) return [mirror(x), m === 9 ? "chrome" : "rubber"];
      if (m === 16) return [stop(x), "red"];
      if (m === 13 && a < 585) return ["nose", "smoke"];
      if ([7, 8].includes(i)) return;
      role =
        i === 41
          ? "hood"
          : i === 27 || (a < 440 && c.z < -1940 && c.y > 650)
            ? "boot"
            : a > 640 && c.z > 100 && c.z < 880 && c.y > 446 && c.y < 1570 && l < 830
              ? door(x)
              : z > 1870 && y < 1000
                ? "nose"
                : z < -1710 && y < 560
                  ? "tail"
                  : "shell";
      finish =
        m <= 1
          ? "paint"
          : m === 9 || m === 10
            ? "chrome"
            : m === 11 || m === 18
              ? "ivory"
              : m === 15
                ? "amber"
                : m === 14 || m === 13
                  ? "silver"
                  : m === 7
                    ? "smoke"
                    : m === 12
                      ? "alloy"
                      : m === 19
                        ? "black"
                        : "rubber";
      break;
  }
  return [role, finish];
}
// Coordinates in a common 4400-unit frame, +Z to the nose. Only remove
// the four running wheels, hubs and brakes. Keep neighbouring arch liners.
function wheel(s, c) {
  const distance = min(abs(c.z - s.front), abs(c.z - s.rear));
  if (s.file === "citybus") return distance < 160 && c.ax > 343 && c.y < 425 && c.h <= 565 && c.l < 565;
  if (s.file === "boxtruck") return c.mat === 7 || c.mat === 8;
  return c.ax > 415 && c.y < 650 && c.w < 628 && c.l < 815 && distance < 320 && c.h < 817;
}
function bake(s, parts) {
  if (s.file === "tempesta") expansion.tempestaFrames(parts);
  const chunks = new Map();
  function group(role, mat) {
    const key = role + " " + mat;
    if (!chunks.has(key)) chunks.set(key, { role, mat, pos: [], nr: [], idx: [] });
    return chunks.get(key);
  }
  function vertex(g, x, y, z, nx, ny, nz) {
    const k = g.pos.length / 3;
    // Keep the cab stretch above the complete wheel opening. Shearing
    // the fender with the A-pillar shifted its crown behind the front hub.
    if (s.file === "cargo" && z > -350 && z < 1920) {
      const t = max(0, min(1, (y - 598) / 485));
      const a = min(1, (z + 350) / 830, (1920 - z) / 690);
      const dz = z < 480 ? 1 / 830 : z > 1230 ? -1 / 690 : 0;
      const lift = t * t * (3 - 2 * t);
      z -= 420 * lift * a;
      nz /= 1 - 420 * lift * dz;
      ny += (420 * 6 * t * (1 - t) * a * nz) / 485;
    }
    g.pos.push((x + s.dx) * 0.001, y * 0.001, -z * 0.001);
    const n = Math.hypot(nx, ny, nz) || 1;
    g.nr.push(nx / n, ny / n, -nz / n);
    return k;
  }
  // Some cab sides are welded to the roof and rocker. Cut the skin at the
  // actual frame, interpolating normals, so the open door takes its sheet
  // metal with it. The parts along the sill stay on the chassis.
  function cabSkin(points, original, sign, bus) {
    const stations = s.stations ?? (bus ? [586, 1348, 1990, 610, 2040] : [413, 565, 1140, 360, 1080]);
    const [width, rear, front, bottom, top] = stations;
    const planes = [
      [0, sign, width],
      [2, 1, rear],
      [2, -1, -front],
      [1, 1, bottom],
      [1, -1, -top],
    ];
    if (planes.some(([k, n, d]) => points.every((p) => n * p[k] <= d))) return false;
    function emit(poly, target) {
      if (poly.length < 3) return;
      const start = target.pos.length / 3;
      for (const p of poly) vertex(target, ...p);
      for (let j = 2; j < poly.length; j++) target.idx.push(start, start + j - 1, start + j);
    }
    for (const [axis, n, d] of planes) {
      const outside = [],
        inside = [];
      for (let i = 0; i < points.length; i++) {
        const p = points[i],
          q = points[(i + 1) % points.length];
        const a = n * p[axis] - d,
          b = n * q[axis] - d;
        (a >= 0 ? inside : outside).push(p);
        if (a * b < 0) {
          const hit = p.map((v, k) => v + ((q[k] - v) * a) / (a - b));
          inside.push(hit);
          outside.push(hit);
        } else if (a === 0) outside.push(p);
      }
      emit(outside, original);
      points = inside;
      if (points.length < 3) return true;
    }
    emit(points, group(door(sign), original.mat));
    return true;
  }
  for (const c of parts) {
    if (expansion ? expansion.discard(s,c) : wheel(s, c)) continue;
    const { pos: p, normal: n, idx } = c,
      maps = new Map();
    const flip = s.flipMaterials?.includes(c.mat);
    for (let i = 0; i < idx.length; i += 3) {
      const a = 3 * idx[i],
        b = 3 * idx[i + 1],
        d = 3 * idx[i + 2];
      const x = (p[a] + p[b] + p[d]) / 3,
        y = (p[a + 1] + p[b + 1] + p[d + 1]) / 3,
        z = (p[a + 2] + p[b + 2] + p[d + 2]) / 3;
      const part = expansion ? expansion.classify(s,c,x,y,z) : choose(s, c, x, y, z);
      if (!part) continue;
      const [role, finish] = part;
      const mat =
        role.startsWith("mirror_") && finish === "chrome" && c.h > 45 && c.l < 114 ? "mirror" : finish;
      const g = group(role, mat);
      if (
        role === "shell" &&
        (expansion || (s.file === "boxtruck" && (c.id === 0 || c.id === 2)) || (s.file === "citybus" && c.id === 0))
      ) {
        const f = flip ? -1 : 1;
        const points = [a, b, d].map((k) => [p[k], p[k + 1], p[k + 2], f*n[k], f*n[k + 1], f*n[k + 2]]);
        if (cabSkin(points, g, x < 0 ? -1 : 1, s.file === "citybus")) continue;
      }
      if (!maps.has(g)) maps.set(g, new Map());
      const ids = maps.get(g);
      for (const k of [a, b, d]) {
        if (!ids.has(k)) {
          let nx = n[k],
            ny = n[k + 1],
            nz = n[k + 2];
          // Certain source surfaces are single-sided cards facing the cabin.
          if (
            flip ||
            (s.file === "turbo" && [13, 129].includes(c.id)) ||
            (s.file === "volt" && [1, 6].includes(c.id))
          ) {
            nx = -nx;
            ny = -ny;
            nz = -nz;
          }
          if (mat === "glass" || mat === "shade") {
            const dot = role === "screen" ? nz : role === "rear" ? -nz : nx * x;
            if (dot < 0) {
              nx = -nx;
              ny = -ny;
              nz = -nz;
            }
          }
          ids.set(k, vertex(g, p[k], p[k + 1], p[k + 2], nx, ny, nz));
        }
        g.idx.push(ids.get(k));
      }
    }
  }
  // A rectangular patch with an explicit outward normal at each sample.
  function surface(role, color, nu, nv, point) {
    const g = group(role, color),
      start = g.pos.length / 3;
    for (let j = 0; j <= nv; j++)
      for (let i = 0; i <= nu; i++) {
        vertex(g, ...point(i / nu, j / nv));
        if (!i || !j) continue;
        const k = start + j * (nu + 1) + i;
        g.idx.push(k - nu - 2, k - 1, k, k - nu - 2, k, k - nu - 1);
      }
  }

  // Project a light guide onto the actual compound curvature of a lens.
  // Slice in a plane oblique to the vehicle axis so a wraparound corner
  // still has a well-defined inner and outer edge. Retain the nearest hit.
  function lens(c, k, config, dir = 1, only = 0) {
    const { pos: p, idx: t } = c;
    const triangles = [];
    let lo = Infinity,
      hi = -Infinity;
    for (let i = 0; i < t.length; i += 3) {
      let a = [];
      for (let j = 0; j < 3; j++) {
        const v = 3 * t[i + j],
          u = abs(p[v] + s.dx) - k * dir * p[v + 2];
        a.push([u, p[v + 1], dir * p[v + 2]]);
        lo = min(lo, u);
        hi = max(hi, u);
      }
      triangles.push(a);
    }
    const columns = new Map();
    function sample(u, f, offset) {
      const x = lo + (hi - lo) * u;
      if (!columns.has(x)) {
        let rows = [],
          bottom = Infinity,
          top = -Infinity;
        for (const tri of triangles) {
          let pts = [];
          for (let i = 0; i < 3; i++) {
            const a = tri[i],
              b = tri[(i + 1) % 3];
            if (x < a[0] === x < b[0]) continue;
            const q = (x - a[0]) / (b[0] - a[0]);
            const y = a[1] + (b[1] - a[1]) * q;
            bottom = min(bottom, y);
            top = max(top, y);
            pts.push([y, a[2] + (b[2] - a[2]) * q]);
          }
          if (pts.length === 2) rows.push(pts);
        }
        columns.set(x, { rows, bottom, top });
      }
      const { rows, bottom, top } = columns.get(x);
      const y = bottom + f * (top - bottom);
      let z = -Infinity;
      for (let [a, b] of rows) {
        const w = (y - a[0]) / (b[0] - a[0]);
        if (w >= -0.0001 && w <= 1.0001) z = max(z, a[1] + w * (b[1] - a[1]));
      }
      // Recessed lenses can have separate islands at a joint. Follow the
      // closest boundary at the joint instead of projecting through it.
      if (expansion && !Number.isFinite(z) && rows.length) {
        let best = Infinity;
        for (const row of rows) for (const [h,d] of row) {
          if (abs(h-y) < best) { best = abs(h-y); z = d; }
        }
      }
      if (!Number.isFinite(z)) throw Error("Gap on " + s.file + " lens " + c.id + " " + u + " " + f);
      z += offset;
      return [x + k * z, y, z];
    }
    for (let sign of [-1, 1]) {
      if (only && sign !== only) continue;
      const L = dir === 1 ? beam(sign) : stop(sign);
      const point = (u, v, off) => {
        const [x, y, z] = sample(u, v, off);
        return [x * sign - s.dx, y, dir * z, k * sign, 0.24, dir];
      };
      const strip = (a, b, shape, width, col = "ice", lit = true) =>
        surface(lit ? L : dir > 0 ? "nose" : "tail", col, 32, 2, (u, v) => {
          const t = a + u * (b - a);
          const p = point(t, shape(u) + width * (v - 0.5), (dir < 0 ? 4 : 2.6) + 1.7 * Math.sin(v * Math.PI));
          p[4] += (v - 0.5) * 0.78;
          return p;
        });
      function projector(u, f, rx, ry, style = "ice") {
        const ring = (r0, r1, color, lit, depth) => {
          surface(lit ? L : "nose", color, 36, 3, (a, v) => {
            const r = r0 + v * (r1 - r0),
              xx = Math.cos(a * 2 * Math.PI) * r,
              yy = Math.sin(a * 2 * Math.PI) * r;
            const [x, y, z] = point(u + rx * xx, f + ry * yy, depth + 3 * (1 - r * r));
            return [x, y, z, sign * (k + xx * 0.52), 0.17 + yy * 0.55, 1];
          });
        };
        const halo = s.file === "v8";
        ring(0.946, 1, "chrome", false, 2);
        ring(0.794, 0.946, halo ? style : "alloy", halo, 2.4);
        ring(0.689, 0.794, "black", false, 2.2);
        ring(0.607, 0.689, "chrome", false, 2.4);
        ring(0.189, 0.607, "blue", true, 3.3);
        ring(0, 0.189, style, true, 3.4);
        // An off-axis specular crescent lies above the cutoff.
        surface(L, "silver", 16, 2, (a, b) => {
          const t = 0.43 + 1.39 * a,
            r = 0.398 + 0.081 * b;
          return point(u + rx * r * Math.cos(t), f + ry * r * Math.sin(t), 7.5);
        });
      }
      // Thin flutes on the old glass lens catch light independently of
      // the circular reflector. The profile already follows the curved rim.
      function fluted() {
        for (let i = 0; i < 18; ++i) {
          const across = (i - 8.5) / 9;
          // Keep a soft pool of light in the silvered bowl around the bulb.
          const radius = Math.sqrt(max(0, 1 - across * across));
          const edge = Math.sqrt(max(0, 0.44 - across * across)) / radius;
          const core = Math.sqrt(max(0, 0.094 - across * across)) / radius;
          for (const [low, high, color] of [
            [-1, -edge, "alloy"],
            [-edge, -core, "chrome"],
            [-core, core, "warm"],
            [core, edge, "chrome"],
            [edge, 1, "alloy"],
          ]) {
            if (high <= low) continue;
            surface(L, color, 4, 4, (u, f) => {
              const v = 0.5 + 0.5 * (low + f * (high - low));
              const t = (i + u * 0.93) / 18;
              const a = Math.PI * u;
              const [x, y, z] = point(0.083 + t * 0.834, 0.084 + 0.832 * v, 2.7 + 1.3 * Math.sin(a));
              return [x, y, z, sign * (t - 0.5 - 0.72 * Math.cos(a)), v - 0.42, 1];
            });
          }
        }
      }
      config(strip, projector, fluted);
    }
  }
  if (expansion) {
    expansion.equipment(s,parts,surface,lens);
    details(s,chunks,group);
    expansion.fitBody(s,chunks);
    if (s.file === "vortice") expansion.vorticeCabin(s, parts, group, colors);
    if (s.file === "flux") expansion.fluxCabin(s, parts, group, colors);
    if (s.file === "fiamma") expansion.fiammaCabin(s, parts, group, colors);
    if (s.file === "meridian") expansion.meridianCabin(s, parts, group, colors);
    if (s.file === "falke") expansion.falkeCabin(s, parts, group, colors);
    if (s.file === "stallion") expansion.stallionCabin(s, parts, group, colors);
    if (s.file === "shiden") expansion.shidenCabin(s, parts, group, colors);
    if (s.file === "tempesta") {
      expansion.tempestaSeats(parts, group, colors);
      expansion.tempestaCabin(s, parts, group, colors);
    }
    return chunks;
  }
  switch (s.file) {
    case "boxtruck":
      lens(parts[90], 0.16, (line, bulb) => {
        line(0.065, 0.93, (t) => 0.8 - 0.036 * t, 0.062);
        bulb(0.32, 0.425, 0.188, 0.355);
        bulb(0.71, 0.425, 0.162, 0.295, "warm");
      });
      break;
    case "citybus":
      lens(parts[236], 0, (line, bulb) => {
        bulb(0.275, 0.51, 0.219, 0.443, "warm");
        bulb(0.72, 0.51, 0.204, 0.415, "warm");
      });
      break;
    case "mini":
      lens(parts[47], 0, (_, __, fluted) => fluted());
      break;
    case "turbo":
      lens(parts[36], 0.43, (line, bulb) => {
        line(0.042, 0.96, (t) => 0.74 + 0.129 * t, 0.121);
        bulb(0.258, 0.414, 0.062, 0.238);
        bulb(0.494, 0.435, 0.04, 0.193);
      });
      break;
    case "v8":
      for (const i of [249, 250]) lens(parts[i], 0, (_, bulb) => bulb(0.5, 0.5, 0.477, 0.477));
      break;
    case "stage":
      for (const sign of [-1, 1])
        lens(
          parts[sign < 0 ? 90 : 91],
          0.33,
          (line, bulb) => {
            for (let j = 0; j < 5; j++) {
              line(
                0.112,
                0.352 + j * 0.014,
                (t) => 0.247 + j * 0.106 + 0.052 * t,
                0.082,
                j === 2 ? "warm" : "alloy",
                j === 2,
              );
            }
            bulb(0.601, 0.479, 0.139, 0.308);
            line(0.066, 0.819, (t) => 0.806 + 0.063 * t, 0.076, "silver");
            line(0.801, 0.934, (t) => 0.277 + 0.245 * t, 0.195, "amber", false);
          },
          1,
          sign,
        );
      break;
    case "cargo":
      lens(parts[40], 0.42, (line) => {
        line(0.083, 0.905, (t) => 0.23 - 0.103 * t, 0.067);
        line(0.135, 0.598, (t) => 0.733 + 0.081 * t, 0.078, "chrome", false);
        for (let i = 0; i < 3; i++) {
          line(
            0.128 + i * 0.162,
            0.257 + i * 0.162,
            (t) => 0.508 + 0.065 * t,
            0.24,
            i === 0 ? "silver" : "warm",
          );
        }
        for (let i = 0; i < 4; i++)
          line(0.665, 0.898, (t) => 0.406 + 0.145 * i, 0.084, i === 3 ? "amber" : "warm", i !== 3);
      });
      break;
    case "volt":
      lens(parts[76], 0.6, (line, bulb) => {
        line(0.042, 0.965, (t) => 0.75 + 0.1 * t, 0.142);
        line(0.12, 0.855, (t) => 0.205 + 0.088 * t, 0.091);
        for (let i = 0; i < 4; i++)
          line(0.218 + 0.147 * i, 0.306 + 0.147 * i, (t) => 0.495 + 0.062 * t, 0.157, "silver");
      });
      break;
    case "executive":
      lens(parts[50], 0.57, (line, bulb) => {
        line(0.061, 0.948, (t) => 0.804 + 0.066 * Math.sin(t * Math.PI), 0.078);
        line(0.105, 0.825, (t) => 0.692 + 0.04 * Math.sin(t * Math.PI), 0.048);
        bulb(0.295, 0.379, 0.098, 0.198);
        bulb(0.592, 0.373, 0.085, 0.186);
      });
      break;
    case "estate":
      lens(parts[126], 0.55, (line, bulb) => {
        line(0.055, 0.92, (t) => 0.183 + 0.19 * Math.pow(t, 4), 0.102);
        for (let i = 0; i < 7; i++) line(0.26 + 0.088 * i, 0.304 + 0.088 * i, (t) => 0.704 + 0.16 * t, 0.223);
        bulb(0.21, 0.55, 0.068, 0.212);
      });
      break;
    case "trail":
      lens(parts[56], 0, (line, bulb) => {
        line(0.083, 0.917, () => 0.5, 0.104, "warm");
        bulb(0.5, 0.725, 0.187, 0.144, "warm");
        bulb(0.5, 0.275, 0.187, 0.144, "warm");
      });
      break;
  }

  // Wrap the running lights around the corners of the rear quarter panels.
  switch (s.file) {
    case "turbo":
      lens(
        parts[28],
        0.44,
        (line) => {
          line(0.035, 0.955, (t) => 0.27 + 0.48 * t, 0.141, "red");
          line(0.035, 0.834, (t) => 0.78 + 0.093 * t, 0.088, "red");
        },
        -1,
      );
      break;
    case "stage":
      for (const sign of [-1, 1])
        lens(
          parts[sign < 0 ? 65 : 66],
          0.31,
          (line) => {
            line(0.042, 0.939, (t) => 0.723 + 0.126 * t, 0.169, "red");
            for (let i = 0; i < 4; i++) line(0.124 + 0.172 * i, 0.26 + 0.172 * i, () => 0.28, 0.224, "red");
            line(0.064, 0.841, () => 0.487, 0.071, "silver", false);
          },
          -1,
          sign,
        );
      break;
    case "volt":
      lens(
        parts[36],
        0.34,
        (line) => {
          line(0.041, 0.945, (t) => 0.668 + 0.163 * t, 0.176, "red");
          line(0.1, 0.866, (t) => 0.204 + 0.321 * t, 0.095, "red");
        },
        -1,
      );
      break;
    case "executive":
      lens(
        parts[74],
        0.51,
        (line) => {
          for (let i = 0; i < 3; i++) line(0.038, 0.929, (t) => 0.231 + 0.229 * i + 0.13 * t, 0.094, "red");
        },
        -1,
      );
      break;
    case "estate":
      for (const id of [48, 50])
        lens(
          parts[id],
          0.413,
          (line) => {
            line(0.036, 0.958, (t) => 0.7 + 0.043 * t, 0.115, "red");
            for (let i = 0; i < 4; i++)
              line(0.106 + 0.206 * i, 0.224 + 0.206 * i, (t) => 0.312 + 0.15 * t, 0.18, "red");
          },
          -1,
        );
      break;
  }

  // Rebuild the interrupted grille slats and the unfilled intake cards.
  function slat(x0, x1, y, h, profile, mat = "alloy") {
    surface("nose", mat, 20, 2, (u, v) => {
      const x = x0 + (x1 - x0) * u;
      return [x, y + h * (v - 0.5), profile(x) + 3 * Math.sin(v * Math.PI), 0, 0.67 * (v - 0.5), 1];
    });
  }
  if (s.file === "cargo") {
    for (let y of [604, 681])
      slat(-369, 369, y, 37, (x) => 2174 - 0.25 * (y - 604) - 0.00019 * x * x, "rubber");
    for (let y of [615, 692])
      slat(-363, 363, y, 7, (x) => 2178 - 0.25 * (y - 615) - 0.00019 * x * x, "alloy");
    for (let row = 0; row < 8; row++) {
      const y = 549 + 25 * row;
      const w = Math.sqrt(max(0, 98 * 98 - (y - 639) ** 2));
      for (let x = -w; x < w; x += 23) {
        for (const d of [-1, 1])
          surface("nose", "alloy", 1, 1, (u, v) => [
            x + 11.5 + d * (v - 0.5) * 23 + u * 3,
            y + v * 25,
            2142 - 0.25 * (y - 604),
            0,
            0.2,
            1,
          ]);
      }
    }
  }
  if (s.file === "estate") {
    for (let y of [543, 568, 593, 618])
      slat(-156, 134, y, 7, (x) => 2167 - 0.00033 * x * x - 0.29 * (y - 579), "alloy");
  }
  if (s.file === "turbo") {
    // The mouth flares towards the hood. Fit the honeycomb to its convex
    // section, then turn every cell back towards the radiator.
    for (let row = 0; row < 9; row++) {
      const y = 266 + row * 36;
      const span = 275 + row * 24;
      for (let col = -13; col <= 13; col++) {
        const x = (col + (row % 2) * 0.5) * 24 * Math.sqrt(3);
        if (abs(x) > span) continue;
        surface("nose", "rubber", 6, 2, (u, v) => {
          const th = 2 * Math.PI * u + Math.PI / 6;
          const c = Math.cos(th),
            sn = Math.sin(th);
          const X = x + c * (24 - 3.3 * v),
            Y = y + sn * (24 - 3.3 * v);
          const Z = 2181 - 0.13 * (Y - 266) - 0.00016 * max(0, abs(X) - 263) ** 2;
          return [X, Y, Z - 10 * v * v, -c * v, 0.2 - sn * v, 1 - v * 0.78];
        });
      }
    }
    for (const sign of [-1, 1]) {
      surface("nose", "black", 10, 3, (u, v) => [
        sign * (517 + 282 * u),
        218 + 293 * v,
        1971 - 232 * u,
        sign * 0.66,
        0,
        1,
      ]);
      for (let i = 0; i < 4; i++)
        slat(585 * sign, 791 * sign, 286 + 54 * i, 13, (x) => 2023 - 0.756 * (abs(x) - 585), "rubber");
    }
  }
  if (s.file === "stage") {
    for (let i = 0; i < 4; i++) {
      slat(-147, 147, 556 + 31 * i, 7, (x) => 2174 - 0.00047 * x * x - i * 3, "rubber");
      for (const sign of [-1, 1])
        slat(
          211 * sign,
          (366 + 11 * i) * sign,
          568 + 29 * i,
          8,
          (x) => 2110 - 0.000385 * x * x - i * 4,
          "rubber",
        );
    }
    for (let i = 0; i < 4; i++) slat(-378, 378, 308 + 37 * i, 7, (x) => 2088 - 0.000233 * x * x, "rubber");
  }

  // Fill the badge socket flush with the curvature of the EV bonnet.
  if (s.file === "volt") {
    surface("hood", "paint", 8, 16, (u, v) => {
      const d = 50 * v - 24;
      return [(u - 0.5) * 70, 654 + d, 2042 - 1.67 * d - 0.014 * d * d, 0, 1.67 + 0.028 * d, 1];
    });
  }
  // Plates only on the factory plinths. Character strokes are geometry,
  // with the same registration front and rear, independent of the paint.
  function plate(id, number, tilt = 0) {
    const c = parts[id],
      sign = Math.sign(c.z),
      role = sign > 0 ? "nose" : "tail";
    function rect(col, x, y, w, h, off) {
      surface(role, col, 1, 1, (u, v) => {
        const X = x + (u - 0.5) * w,
          Y = y + (v - 0.5) * h;
        return [c.x - sign * X, c.y + Y, c.z + tilt * Y + sign * off, 0, -sign * tilt, sign];
      });
    }
    const layer = 3 + max(0, (c.l - abs(tilt * c.h)) * 0.5);
    rect("black", 0, 0, c.w, c.h, layer);
    rect("ivory", 0, 0, c.w - 6, c.h - 6, layer + 1);
    rect("blue", -c.w * 0.446, 0, c.w * 0.072, c.h - 8, layer + 2);
    const scale = c.h * 0.126;
    for (let j = 0; j < number.length; j++) {
      const bits = [63, 6, 91, 79, 102, 109, 125, 7, 127, 111][Number(number[j])];
      const center = (j - (number.length - 1) * 0.5) * c.w * 0.122 + c.w * 0.026;
      for (const [i, [dx, dy]] of [
        [0, 2],
        [1, 1],
        [1, -1],
        [0, -2],
        [-1, -1],
        [-1, 1],
        [0, 0],
      ].entries()) {
        if (bits & (1 << i))
          rect(
            "black",
            center + dx * scale,
            dy * scale,
            (dx ? 0.58 : 2.31) * scale,
            (dx ? 2.09 : 0.57) * scale,
            layer + 2,
          );
      }
    }
  }
  if (s.file === "volt") {
    plate(82, "712046");
    plate(83, "712046");
  }
  if (s.file === "executive") {
    plate(120, "505763");
    plate(118, "505763", 0.31);
  }
  if (s.file === "trail") plate(204, "936312");
  if (s.file === "estate") plate(353, "810349");
  if (s.file === "citybus") {
    plate(235, "541226");
    plate(306, "541226");
  }

  // The estate has rolled-down front windows. Span the inside of each
  // seal with curved glass. The EV source has no external mirror housings.
  for (const sign of [-1, 1]) {
    if (s.file === "boxtruck" || s.file === "citybus") {
      const bus = s.file === "citybus";
      // Mirror glass, raised ribs, conspicuity stripes and side marker lamps.
      const plane = (role, mat, x0, y0, z0, dx, dy, dz) =>
        surface(role, mat, 1, 1, (u, v) => [
          sign * (x0 + dx * u) - s.dx,
          y0 + dy * v,
          z0 + dz * u,
          dx ? 0 : sign,
          0,
          dx ? -1 : 0,
        ]);
      if (bus) {
        for (let i = 0; i < 7; i++)
          plane(stop(sign), i === 6 ? "amber" : "red", 625, 709 + i * 35, -2185, 59, 18, 0);
        plane(mirror(sign), "rubber", 704, 1710, 1910, 224, 24, 0);
        plane(mirror(sign), "smoke", 804, 1430, 1914, 126, 310, 0);
        plane(mirror(sign), "mirror", 816, 1444, 1911, 102, 280, 0);
      } else {
        plane(mirror(sign), "mirror", 644, 749, 1098, 75, 168, 0);
        for (let i = 0; i < 15; i++) plane("shell", "silver", 693, 775 + 54 * i, -2110, 0, 4, 2258);
        // The two-tone fleet stripe stops at the rear edge of the cab.
        for (const [mat, y, h] of [
          ["blue", 777, 74],
          ["paint", 872, 27],
        ]) {
          surface("shell", mat, 32, 1, (u, v) => {
            const bend = min(1, max(0, (u - 0.23) / 0.24));
            return [
              sign * 695,
              y + h * v + 355 * (1 - bend * bend * (3 - 2 * bend)),
              -2110 + 2258 * u,
              sign,
              0,
              0,
            ];
          });
        }
        for (let j = 0; j < 9; j++)
          plane("shell", j % 2 ? "red" : "ivory", 697, 613, -2100 + 246 * j, 0, 23, 241);
        for (let j = 0; j < 4; j++) plane("shell", "amber", 699, 566, -2010 + 675 * j, 0, 22, 62);
      }
    }
    if (s.file === "estate") {
      surface(pane(sign), "glass", 18, 6, (u, v) => {
        const z = -166 + u * (849 - 361 * v);
        const y = 932 + v * (288 - 30 * u);
        return [sign * (689 - 142 * v - 18 * u * u) - s.dx, y, z, sign, 0.48, 0.046 * u];
      });
    }
    if (s.file === "volt") {
      surface(mirror(sign), "smoke", 16, 10, (u, v) => {
        const a = u * Math.PI * 2,
          b = (v - 0.5) * Math.PI;
        return [
          sign * (813 + 113 * Math.cos(a) * Math.cos(b)),
          910 + 49 * Math.sin(b),
          466 + 55 * Math.sin(a) * Math.cos(b),
          sign * Math.cos(a) * Math.cos(b),
          Math.sin(b),
          Math.sin(a) * Math.cos(b),
        ];
      });
      surface(mirror(sign), "mirror", 20, 2, (u, v) => {
        const a = u * Math.PI * 2;
        return [
          sign * (824 + 83 * v * Math.cos(a)),
          910 + 35 * v * Math.sin(a),
          408 + 16 * v * v,
          sign * 0.26,
          0.07,
          -1,
        ];
      });
    }
  }
  details(s, chunks, group);
  return chunks;
}
// Intersect the finished panels with a family of parallel planes. Work
// in the final glTF axes and metres so this also fits the stretched van cab.
function section(g, axis, value) {
  const { idx, pos: p } = g,
    hits = [];
  for (let i = 0; i < idx.length; i += 3) {
    for (let j = 0; j < 3; j++) {
      const a = 3 * idx[i + j],
        b = 3 * idx[i + ((j + 1) % 3)];
      if (p[a + axis] > value === p[b + axis] > value) continue;
      const t = (value - p[a + axis]) / (p[b + axis] - p[a + axis]);
      hits.push([0, 1, 2].map((k) => p[a + k] + (p[b + k] - p[a + k]) * t));
    }
  }
  return hits;
}

// Make a rounded bead over the boundary of the named part. Positions here
// have already passed through the source-specific axis and cab transforms.
function details(s, chunks, group) {
  function bead(target, mat, path, axis, depth, radius) {
    const g = group(target, mat);
    const segments = 6;
    let previous;
    for (const point of path) {
      if (!point) {
        previous = null;
        continue;
      }
      const at = g.pos.length / 3;
      for (let i = 0; i < segments; i++) {
        const t = (2 * Math.PI * i) / segments;
        const n = vec.map((j) => (j === axis ? 0 : Math.cos(t)));
        n[(axis + 2) % 3] = Math.sin(t);
        g.pos.push(...point.map((x, j) => x + n[j] * radius + depth[j]));
        g.nr.push(...n);
        if (previous) {
          let a = at + i,
            b = at + ((i + 1) % segments);
          g.idx.push(a - segments, a, b, b, b - segments, a - segments);
        }
      }
      previous = point;
    }
  }
  // Trace visible extremities at evenly spaced cuts. Skip discontinuities
  // between glass islands rather than running a bead across empty space.
  function borders(src, axis, transverse, lo, hi, count) {
    const tracks = [[], []];
    for (let i = 0; i <= count; i++) {
      const points = section(src, axis, lo + ((hi - lo) * i) / count).sort(
        (a, b) => a[transverse] - b[transverse],
      );
      for (let j = 0; j < 2; j++) {
        const p = points[j === 0 ? 0 : points.length - 1];
        const prev = tracks[j].at(-1);
        if (p && prev && Math.hypot(...p.map((x, k) => x - prev[k])) > 0.11) tracks[j].push(null);
        tracks[j].push(p);
      }
    }
    return tracks;
  }
  function range(g, axis) {
    let lo = Infinity,
      hi = -Infinity;
    for (let i = axis; i < g.pos.length; i += 3) {
      lo = min(lo, g.pos[i]);
      hi = max(hi, g.pos[i]);
    }
    return [lo + 0.001, hi - 0.001];
  }
  const heights = {
    mini: [0.488, 1.32],
    turbo: [0.318, 0.863],
    v8: [0.293, 0.839],
    cargo: [0.572, 0.931],
    executive: [0.286, 0.814],
    estate: [0.288, 0.88],
    trail: [0.444, 1.088],
  };
  for (let sign of [-1, 1]) {
    // On the frameless coupe the fixed trim continues past the door
    // across the quarter glass. Do not make the whole strip a hinge.
    const role = s.file === "tempesta" ? "shell" : door(sign);
    let skin = chunks.get(role + " paint");
    // Integrated skins were split by triangle centres. Leave those seams
    // to the panel stamping instead of tracing the tessellation.
    if (heights[s.file]) {
      for (const edge of borders(skin, 1, 2, ...heights[s.file], 30))
        bead(role, "black", edge, 1, [sign * 0.0006, 0, 0], 0.0026);
    }
    const glass = chunks.get(pane(sign) + " glass");
    const [sill, top] = borders(glass, 2, 1, ...range(glass, 2), 44);
    bead(role, "black", top, 2, [sign * 0.001, 0, 0], 0.007);
    bead(role, "rubber", sill, 2, [sign * 0.001, 0, 0], 0.009);
    if (["executive", "estate", "mini"].includes(s.file))
      bead(role, "chrome", sill, 2, [sign * 0.009, -0.004, 0], 0.004);
  }
  for (const name of ["screen", "rear"]) {
    let glass = chunks.get(name + " glass") || chunks.get(name + " shade");
    const dir = name === "rear" ? 1 : -1;
    if (s.file === "turbo" || s.file === "trail") continue;
    const [floor, roof] = borders(glass, 0, 1, ...range(glass, 0), 54);
    for (const edge of [floor, roof]) bead("shell", "black", edge, 0, [0, 0.001, dir * 0.0008], 0.011);
    for (const edge of borders(glass, 1, 0, ...range(glass, 1), 32))
      bead("shell", "rubber", edge, 1, [0, 0.001, dir * 0.001], 0.008);
  }
}
function orient({ pos: p, nr: n, idx: t }) {
  for (let i = 0; i < t.length; i += 3) {
    const a = 3 * t[i],
      b = 3 * t[i + 1],
      c = 3 * t[i + 2];
    let dot = 0;
    for (let d = 0; d < 3; d++) {
      const u = (d + 1) % 3,
        v = (d + 2) % 3;
      const face =
        (p[b + u] - p[a + u]) * (p[c + v] - p[a + v]) - (p[b + v] - p[a + v]) * (p[c + u] - p[a + u]);
      dot += face * (n[a + d] + n[b + d] + n[c + d]);
    }
    if (dot < 0) [t[i + 1], t[i + 2]] = [t[i + 2], t[i + 1]];
  }
}

async function save(s, info, chunks, traffic) {
  const doc = new Document(),
    scene = doc.createScene(),
    buffer = doc.createBuffer();
  doc.getRoot().getAsset().copyright =
    info.title +
    " by " +
    info.author +
    " " +
    info.source +
    " " +
    info.license +
    " Adapted for this project. See CREDITS.md.";
  const attr = (type, array) => doc.createAccessor().setBuffer(buffer).setType(type).setArray(array);
  let total = 0;
  const roles = new Set();
  for (let [identity, { role, mat, pos, nr, idx }] of chunks) {
    // The driver mesh, trim and switchgear are only needed in the playable LOD.
    const cabin = mat.startsWith("cab_");
    if (traffic && cabin) continue;
    const ext = mat === "paint" || mat === "glass" || mat === "shade";
    // Preserve a single exterior hood skin for the fitted louvres. The
    // rally donor has a second, inward-facing copy in the same material.
    if (traffic && s.file === "stage" && role === "hood" && mat === "paint") {
      const outside = [];
      for (let i = 0; i < idx.length; i += 3) {
        const a = idx[i], b = idx[i + 1], c = idx[i + 2];
        if (nr[a * 3 + 1] + nr[b * 3 + 1] + nr[c * 3 + 1] > 0) outside.push(a, b, c);
      }
      idx = outside;
    }
    const guide = role.startsWith("beam") || role.startsWith("stop");
    // Spend the traffic budget on silhouettes, glass and light signatures.
    // Some trim parts alone contain more triangles than an entire sedan.
    const dense = s.file === "volt" || s.file === "v8";
    const fraction = cabin ? (s.file==="flux" && role==="inside" && idx.length>11000 ? .60 : 1)
      : expansion ? expansion.budget(s,traffic,guide,ext)
      : !traffic ? 1 : guide ? 0.168 : (ext ? 0.284 : 0.128) * (dense ? 0.6 : 1);
    if (idx.length > 210 && fraction < 1) {
      const input = new Uint32Array(idx);
      [idx] = MeshoptSimplifier.simplify(
        input,
        new Float32Array(pos),
        3,
        Math.floor((idx.length * fraction) / 3) * 3,
        0.023,
        ["Permissive"],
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
    if (!idx.length) idx = chunks.get(identity).idx;
    roles.add(role);
    orient({ pos, nr, idx });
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
      .setMaterial(doc.createMaterial(mat).setBaseColorFactor([...colors[mat], 1]));
    scene.addChild(doc.createNode(role).setMesh(doc.createMesh(role).addPrimitive(prim)));
    total += indices.length / 3;
  }

  const path = join(dst, s.file + (traffic ? "-traffic" : "") + ".glb");
  const missing =
    "shell hood boot nose tail door_l door_r mirror_l mirror_r beam_l beam_r stop_l stop_r screen rear side_l side_r"
      .split(" ")
      .filter((name) => !roles.has(name));
  if (missing.length) throw Error(s.file + " missing " + missing.join(" "));
  await new NodeIO().write(path, doc);
  console.log(path, total, "triangles");
}
const selected = (expansion ? expansion.cars : fleet).filter((s) => !only || s.file === only);
if (!selected.length) throw Error("Unknown vehicle " + only);
for (const s of selected) {
  const file = join(src, s.path.split("/").at(-1).slice(0, 6));
  const path = file + ".glb";
  if (download && !fs.existsSync(path)) {
    const response = await fetch("https://huggingface.co/datasets/allenai/objaverse/resolve/main/" + s.path);
    if (!response.ok) throw Error(s.path + " HTTP " + response.status);
    const data = Buffer.from(await response.arrayBuffer());
    if (createHash("sha256").update(data).digest("hex") !== s.hash)
      throw Error("Invalid download for " + s.file);
    fs.writeFileSync(path, data, { flag: "wx" });
  }
  if (createHash("sha256").update(fs.readFileSync(path)).digest("hex") !== s.hash)
    throw Error("Wrong source revision for " + s.file);
  const { parts, info } = await read(file, s.dir, s.mirrorX);
  const chunks = bake(s, parts);
  // A low-poly tub may occupy the same space as the playable console.
  // Keep that silhouette in traffic, drop it where the complete trim fits.
  const playable=s.detailSkip ? bake({...s,skip:[...(s.skip||[]),...s.detailSkip]},parts) : chunks;
  await save(s, info, playable, false);
  // Ordinarily the first save orients these indices in-place before LOD
  // simplification. Preserve the same input winding with a separate bake.
  if (playable !== chunks) for (const chunk of chunks.values()) orient(chunk);
  await save(s, info, chunks, true);
}
if (expansion && !only) expansion.catalog(dst);
