// =============================================================================
//  live.js - watch phys_view scenes in a window, one after another.
//
//    node tools\phys\live.js [--no-build] [<scene> ...]
//
//  Without names: the things that break. Space next, Backspace back, R again,
//  S slow, arrows and wheel move the camera, Esc ends it.
// =============================================================================
'use strict';
const path = require('path'), fs = require('fs');
const { spawnSync } = require('child_process');
const root = path.resolve(__dirname, '..', '..');
const args = process.argv.slice(2), build = !args.includes('--no-build');
let scenes = args.filter(a => !a.startsWith('--'));
if (!scenes.length) scenes = ['brk_fence', 'brk_glass', 'brk_drop', 'brk_wall', 'brk_bench', 'brk_run', 'brk_hang', 'brk_blast'];
if (build && spawnSync('node', [path.join(__dirname, 'ctest.js'), 'phys_view', '--no-run'], { cwd: root, stdio: 'inherit' }).status !== 0) process.exit(1);
const out = path.join(root, 'build_phys', 'shots');
fs.mkdirSync(out, { recursive: true });
for (let i = 0; ;) {
    console.log(`${i + 1}/${scenes.length} ${scenes[i]}`);
    const code = spawnSync(path.join(root, 'build_phys', 'phys_view.exe'), [scenes[i], 'live'], { cwd: out }).status;
    if (code === 10) i = (i + 1) % scenes.length;
    else if (code === 11) i = (i + scenes.length - 1) % scenes.length;
    else if (code !== 12) { if (code) console.log('exit ' + code); process.exit(code ? 1 : 0); }
}
