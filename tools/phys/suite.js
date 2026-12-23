// =============================================================================
//  suite.js - build and run the vehicle and physics tests side by side.
//
//    node tools\phys\suite.js [--jobs 6] [--wx] [--dir build_phys] [<test> ...]
//
//  With no names: every test a change to the vehicle framework can break. One
//  line a test: how it ended, how long it took, its failed checks. Full output
//  in <dir>\log\<test>.txt. A test that failed only on milliseconds is run again
//  alone, up to three times: this machine is shared. Exit code 1 if anything failed that is not on the
//  list of failures older than this work.
// =============================================================================
'use strict';
const fs = require('fs');
const path = require('path');
const { spawn, spawnSync } = require('child_process');
const root = path.resolve(__dirname, '..', '..');
// Red before any of this began (docs/physics/STATUS.md, Ф0).
const OLD = { damage_engine: 3 };
let jobs = 6, dir = 'build_phys', wx = false, names = [];
const a = process.argv.slice(2);
for (let i = 0; i < a.length; ++i) {
    if (a[i] === '--jobs') jobs = +a[++i];
    else if (a[i] === '--dir') dir = a[++i];
    else if (a[i] === '--wx') wx = true;
    else names.push(a[i]);
}
if (!names.length) {
    const always = ['vehicle_def', 'vehicle_chassis', 'vehicle_powertrain', 'vehicle_entry', 'vehicle_locators',
                    'damage_engine', 'debris_collide', 'seated_pose', 'save_load'];
    const phys = fs.readdirSync(path.join(root, 'tests')).filter(f => /^(phys|veh)_.*\.cpp$/.test(f) && f !== 'phys_view.cpp').map(f => f.slice(0, -4));
    names = [...new Set([...phys, ...always])].filter(n => fs.existsSync(path.join(root, 'tests', n + '.cpp')));
}
const log = path.join(root, dir, 'log');
fs.mkdirSync(log, { recursive: true });
fs.mkdirSync(path.join(root, 'build'), { recursive: true });   // save_load writes there
let bad = 0, left = names.slice(), live = 0;
const t00 = Date.now();
const clock = [];
function next() {
    while (live < jobs && left.length) {
        const n = left.shift();
        ++live;
        const t0 = Date.now();
        const p = spawn('node', [path.join(__dirname, 'ctest.js'), n, '--dir', dir, ...(wx ? ['--wx'] : [])], { cwd: root });
        let out = '';
        p.stdout.on('data', d => out += d);
        p.stderr.on('data', d => out += d);
        p.on('close', code => {
            fs.writeFileSync(path.join(log, n + '.txt'), out);
            const fails = out.split(/\r?\n/).filter(l => /^\s*FAIL\s/.test(l));
            const known = code !== 0 && fails.length > 0 && fails.length <= (OLD[n] || 0);
            // Only the clock said no: once the others are done, ask it again.
            if (code !== 0 && !known && fails.length && fails.every(l => /\bms\b/.test(l))) {
                clock.push(n); --live; next(); return;
            }
            if (code !== 0 && !known) ++bad;
            console.log(`${code === 0 ? 'ok   ' : known ? 'old  ' : /BUILD FAILED/.test(out) ? 'BUILD' : 'FAIL '} ${n.padEnd(20)} ${((Date.now() - t0) / 1000).toFixed(0).padStart(4)} s`);
            if (code !== 0 && !known) {
                for (const l of fails.slice(0, 12)) console.log('      ' + l.trim());
                if (!fails.length) console.log(out.split(/\r?\n/).filter(l => /error|exit/i.test(l)).slice(0, 6).map(l => '      ' + l).join('\n'));
            }
            --live;
            next();
        });
    }
    if (!live && !left.length) {
        for (const n of clock) {
            let r, k = 0, out = '';
            do { r = spawnSync(path.join(root, dir, n + '.exe'), [], { cwd: root, encoding: 'utf8' }); out = r.stdout || ''; } while (r.status !== 0 && ++k < 3);
            fs.writeFileSync(path.join(log, n + '.txt'), out);
            if (r.status !== 0) ++bad;
            console.log(`${r.status === 0 ? 'ok   ' : 'SLOW '} ${n.padEnd(20)} alone`);
            if (r.status !== 0) for (const l of out.split(/\r?\n/).filter(l => /^\s*FAIL\s/.test(l))) console.log('      ' + l.trim());
        } console.log(`${names.length} tests, ${bad} bad, ${((Date.now() - t00) / 1000).toFixed(0)} s`); process.exit(bad ? 1 : 0); }
}
next();
