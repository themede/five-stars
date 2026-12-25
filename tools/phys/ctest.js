// =============================================================================
//  ctest.js - build and run one hand-compiled module test, the way the header
//  of every tests/*.cpp says to, but into a private build directory.
//
//    node tools\phys\ctest.js <name> [--no-run] [--wx] [--dir build_phys] [args...]
//
//  The cl line is not copied from the header verbatim: the sources, defines and
//  link libraries are picked out of it and recompiled with /MP into
//  <dir>\tobj\<name>\, so two tests (or two sessions) never share object files.
//  The MSVC environment is captured once from vcvars64.bat and cached in the
//  temp folder, which makes a build cost the compile and nothing else.
// =============================================================================
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execSync, spawnSync } = require('child_process');

const root = path.resolve(__dirname, '..', '..');
const args = process.argv.slice(2);
let dir = 'build_phys', run = true, wx = false;
const rest = [];
let name = null;
let fileArg = null;   // a .cpp outside tests/ (an experiment); name is then just a label
for (let i = 0; i < args.length; ++i) {
    const a = args[i];
    if (a === '--no-run') run = false;
    else if (a === '--wx') wx = true;
    else if (a === '--dir') dir = args[++i];
    else if (a === '--file') fileArg = args[++i];
    else if (!name) name = a;
    else rest.push(a);
}
if (!name) { console.error('usage: ctest.js <test name> [--no-run] [--wx] [--dir d] [args]'); process.exit(2); }

const VCVARS = 'C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat';
const outDir = path.join(root, dir);
fs.mkdirSync(path.join(outDir, 'tobj', name), { recursive: true });

// vcvars64.bat takes half a minute on a busy machine, and every new build
// directory used to pay it: one cache for all of them, a day old at most, with
// only the variables the script itself sets.
function msvcEnv() {
    const cache = path.join(os.tmpdir(), 'person_msvc_env.json');
    let set = null;
    try {
        if (Date.now() - fs.statSync(cache).mtimeMs < 864e5) set = JSON.parse(fs.readFileSync(cache, 'utf8'));
    } catch (e) { /* none yet */ }
    if (!set) {
        const txt = execSync(`cmd /s /c ""${VCVARS}" >nul 2>&1 && set"`, { encoding: 'utf8' });
        set = {};
        for (const line of txt.split(/\r?\n/)) {
            const k = line.indexOf('=');
            if (k > 0 && process.env[line.slice(0, k)] !== line.slice(k + 1)) set[line.slice(0, k)] = line.slice(k + 1);
        }
        const tmp = cache + '.' + process.pid;
        fs.writeFileSync(tmp, JSON.stringify(set));
        fs.renameSync(tmp, cache);
    }
    const env = { ...process.env };
    for (const k of Object.keys(set)) {
        for (const o of Object.keys(env)) if (o !== k && o.toLowerCase() === k.toLowerCase()) delete env[o];
        env[k] = set[k];
    }
    return env;
}

const testFile = fileArg ? path.resolve(fileArg) : path.join(root, 'tests', name + '.cpp');
const src = fs.readFileSync(testFile, 'utf8').split(/\r?\n/);
// The header block: every comment line from the first `cl /nologo` to the
// first line that is no longer a comment.
let text = '';
let on = false;
for (const line of src) {
    if (!on && /\/\/.*\bcl \/nologo/.test(line)) on = true;
    if (on) {
        if (!/^\s*\/\//.test(line)) break;
        text += ' ' + line.replace(/^\s*\/\/+/, '').replace(/\^\s*$/, '');
    }
}
if (!text) { console.error('no cl line in the header of ' + testFile); process.exit(2); }

const toks = text.split(/\s+/).filter(Boolean);
const files = [], defs = [], libs = [];
let inLink = false;
for (const t of toks) {
    if (t === '/link') { inLink = true; continue; }
    if (inLink) { if (/\.lib$/i.test(t)) libs.push(t); continue; }
    if (/^(tests|src)\\.*\.cpp$/i.test(t) && !files.includes(t)) files.push(t);
    // The header writes a string define the way a shell wants it typed,
    // L\"...\"; spawn quotes arguments itself, so hand it the bare quotes.
    // The headers name the main checkout; a worktree must load its own shaders.
    else if (/^\/D/.test(t)) defs.push(t.replace(/\\"/g, '"').replace(/C:\/projects\/person\//gi, root.replace(/\\/g, '/') + '/'));
    else if (/\.cpp$/i.test(t) && fileArg && !files.includes(t)) files.push(t);
    else if (/\.lib$/i.test(t)) libs.push(t);
}
// The renderer's headers now include <vulkan/vulkan.h>, and the world's
// headers include the renderer's: any test that touches the city needs the
// SDK's Include folder. Taken from VULKAN_SDK, else the newest C:\VulkanSDK.
const incs = [];
(function vulkanInclude() {
    let sdk = process.env.VULKAN_SDK;
    const base = 'C:\\VulkanSDK';
    if (!sdk && fs.existsSync(base)) {
        const v = fs.readdirSync(base).filter(d => /^\d/.test(d)).sort();
        if (v.length) sdk = path.join(base, v[v.length - 1]);
    }
    if (sdk && fs.existsSync(path.join(sdk, 'Include'))) incs.push('/I' + path.join(sdk, 'Include'));
})();
// A header names the sources its test was written with. When one of them grows
// a dependency (CarHybrid on a new CarParts), every test that links it would
// need its header edited: instead, follow the includes, and any header of the
// CPU-only modules below brings the .cpp beside it.
(function closure() {
    const own = /^src[\\/](phys|vehicle|damage)[\\/]/i;
    const seen = new Set();
    const have = new Set(files.map(f => path.normalize(f).toLowerCase()));
    const queue = files.slice();
    while (queue.length) {
        const f = path.normalize(queue.pop());
        if (seen.has(f.toLowerCase()) || !fs.existsSync(path.join(root, f))) continue;
        seen.add(f.toLowerCase());
        for (const m of fs.readFileSync(path.join(root, f), 'utf8').matchAll(/^\s*#include\s+"([^"]+)"/gm)) {
            let h = path.normalize(path.join(path.dirname(f), m[1]));
            if (!fs.existsSync(path.join(root, h))) h = path.normalize(path.join('src', m[1]));
            if (!fs.existsSync(path.join(root, h))) continue;
            queue.push(h);
            const c = h.replace(/\.(h|inl)$/i, '.cpp');
            if (c !== h && own.test(c) && fs.existsSync(path.join(root, c)) && !have.has(c.toLowerCase())) {
                have.add(c.toLowerCase());
                files.push(c);
                queue.push(c);
            }
        }
        // A scene file of the viewer names what else it draws with:  //@src src\game\X.cpp
        for (const m of fs.readFileSync(path.join(root, f), 'utf8').matchAll(/^\/\/@src\s+(\S+\.cpp)/gm)) {
            const c = path.normalize(m[1]);
            if (!have.has(c.toLowerCase())) { have.add(c.toLowerCase()); files.push(c); queue.push(c); }
        }
    }
})();
// What a module cannot link without, whether or not the test's header names it.
for (const [need, brings] of [['Png.cpp', 'Jpeg.cpp'], ['Renderer.cpp', 'GpuProfiler.cpp']]) {
    const has = n => files.some(f => f.toLowerCase().endsWith('\\render\\' + n.toLowerCase()));
    if (has(need) && !has(brings) && fs.existsSync(path.join(root, 'src', 'render', brings))) files.push('src\\render\\' + brings);
}
const exe = path.join(dir, name + '.exe');
const cl = ['cl', '/nologo', '/std:c++17', '/EHsc', '/W4', wx ? '/WX' : '', '/O2', '/MP',
            ...defs, ...incs, ...files, `/Fo${dir}\\tobj\\${name}\\`, `/Fe:${exe}`,
            ...(libs.length ? ['/link', ...libs] : [])].filter(Boolean);

const env = msvcEnv();
env.VSLANG = '1033';
const t0 = Date.now();
// tests\\phone.cpp and src\\game\\Phone.cpp would both become phone.obj: a test
// that shares its name with a module is compiled first, into a folder of its own.
const base = f => path.basename(f).toLowerCase();
for (const own of files.filter(f => /^tests/i.test(f) && files.some(o => o !== f && base(o) === base(f)))) {
    const to = path.join(dir, 'tobj', name, 't');
    fs.mkdirSync(path.join(root, to), { recursive: true });
    const c = spawnSync('cl', ['/nologo', '/c', '/std:c++17', '/EHsc', '/W4', ...(wx ? ['/WX'] : []), '/O2', ...defs, ...incs, own, `/Fo${to}\\`],
        { cwd: root, env, encoding: 'utf8', shell: false });
    if (c.status !== 0) { console.log((c.stdout || '') + (c.stderr || '')); console.log(`BUILD FAILED ${name}`); process.exit(1); }
    cl[cl.indexOf(own)] = path.join(to, path.basename(own).replace(/\.cpp$/i, '.obj'));
}
const b = spawnSync(cl[0], cl.slice(1), { cwd: root, env, encoding: 'utf8', shell: false });
const out = (b.stdout || '') + (b.stderr || '');
const noise = out.split(/\r?\n/).filter(l => l.trim() && !/^\S+\.cpp$/.test(l.trim()));
if (b.status !== 0) {
    console.log(noise.join('\n'));
    console.log(`BUILD FAILED ${name} (${((Date.now() - t0) / 1000).toFixed(1)} s)`);
    process.exit(1);
}
if (noise.length) console.log(noise.join('\n'));
console.log(`built ${exe} in ${((Date.now() - t0) / 1000).toFixed(1)} s`);
if (!run) process.exit(0);
const r = spawnSync(path.join(root, exe), rest, { cwd: root, encoding: 'utf8', maxBuffer: 64 << 20 });
process.stdout.write(r.stdout || '');
process.stderr.write(r.stderr || '');
console.log(`exit ${r.status}`);
process.exit(r.status === null ? 1 : r.status);
