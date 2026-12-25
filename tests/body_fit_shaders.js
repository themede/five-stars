// =============================================================================
//  body_fit_shaders.js - a copy of shaders/ with the changes textures-rounds.md
//  (textures.md once merged) asks for, so they can be compiled and photographed
//  before anybody edits the real ones. The lines are taken out of the document itself: what is tested is what
//  is written there.
//
//    node tests\body_fit_shaders.js [out folder]      default build_skel_mesh\shaders
//
//  Once the real shaders have them, this just copies.
// =============================================================================
'use strict';
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const out = path.resolve(root, process.argv[2] || 'build_skel_mesh/shaders');
// textures-rounds.md holds the newest lines until it is merged into textures.md.
const page = ['textures-rounds.md', 'textures.md'].find(f => fs.existsSync(path.join(root, 'docs/skeleton', f)));
const doc = fs.readFileSync(path.join(root, 'docs/skeleton', page), 'utf8').replace(/\r\n/g, '\n');
const blocks = [...doc.matchAll(/```hlsl\n([\s\S]*?)```/g)].map(m => m[1]);
if (blocks.length !== 4) throw new Error(page + ': expected 4 hlsl blocks, found ' + blocks.length);
const [shape, normal, scene, depth] = blocks;

const call = '    skin(i.weight, i.bones, bindPos, bindNrm, p, n);\n';
function once(text, what, by, file) {
    if (text.split(what).length !== 2) throw new Error(file + ': "' + what.trim() + '" is not there exactly once');
    return text.replace(what, () => by);
}
fs.mkdirSync(out, { recursive: true });
let changed = 0;
for (const f of fs.readdirSync(path.join(root, 'shaders'))) {
    if (!/\.(hlsl|hlsli)$/.test(f)) continue;
    let s = fs.readFileSync(path.join(root, 'shaders', f), 'utf8').replace(/\r\n/g, '\n');
    if (f === 'common.hlsli' && !s.includes('applyHeadShape')) {
        s = once(s, 'void skin(', shape + 'void skin(', f);
        s = once(s, '    nrmOut = normalize(mul(float4(nrmIn, 0.0), m).xyz);\n', normal, f);
    }
    if (f === 'skinned.hlsl' && !s.includes('applyHeadShape')) s = once(s, call, scene + call, f);
    if ((f === 'prepass.hlsl' || f === 'shadow.hlsl') && !s.includes('applyHeadShape')) s = once(s, call, depth + call, f);
    const to = path.join(out, f);
    // Untouched files keep their date, so nothing is compiled twice.
    if (fs.existsSync(to) && fs.readFileSync(to, 'utf8') === s) continue;
    fs.writeFileSync(to, s);
    ++changed;
}
console.log('shaders -> ' + path.relative(root, out) + ', ' + changed + ' files changed');
