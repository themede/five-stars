// hook.mjs - lets one car bring its cabin out of its source model without touching the converters.
//
// tools/vehicles/cabins/<file>.mjs may export
//   before(s, parts)      change the car's own lists (s.skip, ...) before the outside is made: use
//                         it to keep an old seat or dash of the source out of the shell
//   finishes              { cab_name: [r, g, b] }  linear colours; the game picks the material by
//                         them (CabinLive::covers). Names must start with cab_: such pieces stay
//                         out of the traffic model
//   cabin(add, s, parts)  add(role, finish, part, place [, keep]) for every piece wanted
//       role    cab | cab_door_l | cab_door_r | steer | lever
//       part    one of parts (node tools/cabins/donor.mjs lists and draws them)
//       place   (x, y, z) => [X, Y, Z]: source millimetres to METRES of the game's body:
//               X to the right, Y up from the road, Z forward, origin at the centre of mass.
//               The source looks the other way round: its nose is at POSITIVE z and the driver's left at
//               POSITIVE x, so an unmirrored piece is (x, y, z) => [-x*k + a, y*k + b, z*k + c], k near .001.
//               For steer: the frame of the rim, X to the driver's LEFT, Y up, Z towards him,
//               radius as vehicleCabinLocal().wheelRadius. For lever: from the gate, upwards.
//               A mirrored place is fine, normals and winding follow.
//       keep    (x, y, z) => bool, by the middle of a triangle, to take only a piece of a part
import fs from "node:fs";
import { pathToFileURL } from "node:url";

export async function ownCabin(file) {
  const path = new URL(`../vehicles/cabins/${file}.mjs`, import.meta.url);
  if (!fs.existsSync(path)) return null;
  const own = await import(path);
  return {
    before: own.before,
    fill(s, parts, chunks, colors) {
      if (!own.cabin) return;
      Object.assign(colors, own.finishes ?? {});
      own.cabin((role, finish, part, place, keep) => {
        if (!finish.startsWith("cab_") || !colors[finish]) throw Error(`${file}: unknown finish ${finish}`);
        if (!part) throw Error(`${file}: no such part`);
        const key = role + " " + finish;
        if (!chunks.has(key)) chunks.set(key, { role, mat: finish, pos: [], nr: [], idx: [] });
        const g = chunks.get(key), used = new Map();
        const put = (i) => {
          if (!used.has(i)) {
            used.set(i, g.pos.length / 3);
            const j = 3 * i, [x, y, z] = part.pos.slice(j, j + 3), p = place(x, y, z);
            g.pos.push(p[0], p[1], -p[2]);      // the loader of the game turns Z round again
            // Normals by the cofactors of the local Jacobian: right for any bend of the piece.
            const v = [place(x + 1, y, z), place(x, y + 1, z), place(x, y, z + 1)].map((q) => q.map((a, k) => a - p[k]));
            const cof = (i) => {
              const a = v[(i + 1) % 3], b = v[(i + 2) % 3];
              return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
            };
            const c = [cof(0), cof(1), cof(2)];
            const det = v[0][0] * c[0][0] + v[0][1] * c[0][1] + v[0][2] * c[0][2];
            const n = [0, 1, 2].map((k) => (det < 0 ? -1 : 1) * (part.normal[j] * c[0][k] + part.normal[j + 1] * c[1][k] + part.normal[j + 2] * c[2][k]));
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
      }, s, parts);
    },
  };
}
