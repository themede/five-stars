// node bare.js <resident.mesh> <bare.mesh> : the body without its head (the head is drawn from the resident's own file).
const fs = require('fs'); const b = fs.readFileSync(process.argv[2]); const out = [b.subarray(0, 16)]; let o = 16;
for (let l = 0; l < b.readUInt32LE(12); ++l) for (let p = 0; p < 2; ++p) { const n = 8 + b.readUInt32LE(o) * 60 + b.readUInt32LE(o + 4) * 4; out.push(p ? Buffer.alloc(8) : b.subarray(o, o + n)); o += n; }
fs.writeFileSync(process.argv[3], Buffer.concat(out));
