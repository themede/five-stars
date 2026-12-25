// =============================================================================
//  shots.js - run phys_view scenes and lay each one's frames out on a sheet.
//
//    node tools\phys\shots.js [--no-build] [--dir build_phys] [--cols 3] [--width 640] <scene> [<scene> ...]
//
//  Builds tests\phys_view.cpp through ctest.js, runs every scene in
//  <dir>\shots, and writes <dir>\shots\<scene>.png: the scene's shots left to
//  right, top to bottom, numbered. The log lines go to stdout. The .bmp files
//  are removed once they are on the sheet.
// =============================================================================
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');
const root = path.resolve(__dirname, '..', '..');
let dir = 'build_phys', build = true, cols = 3, width = 640;
const scenes = [];
const a = process.argv.slice(2);
for (let i = 0; i < a.length; ++i) {
    if (a[i] === '--no-build') build = false;
    else if (a[i] === '--dir') dir = a[++i];
    else if (a[i] === '--cols') cols = +a[++i];
    else if (a[i] === '--width') width = +a[++i];
    else scenes.push(a[i]);
}
if (!scenes.length) { console.error('usage: shots.js [--no-build] [--cols n] [--width px] <scene>...'); process.exit(2); }
if (build) {
    const b = spawnSync('node', [path.join(__dirname, 'ctest.js'), 'phys_view', '--no-run', '--dir', dir], { cwd: root, encoding: 'utf8' });
    process.stdout.write(b.stdout || '');
    if (b.status !== 0) process.exit(1);
}
const out = path.join(root, dir, 'shots');
fs.mkdirSync(out, { recursive: true });
let bad = 0;
for (const s of scenes) {
    for (const f of fs.readdirSync(out)) if (f.startsWith(`pv_${s}_`) && f.endsWith('.bmp')) fs.unlinkSync(path.join(out, f));
    const r = spawnSync(path.join(root, dir, 'phys_view.exe'), [s], { cwd: out, timeout: 300000 });
    if (r.status !== 0) { console.log(`${s}: exit ${r.status} ${r.error || ''}`); bad = 1; continue; }
    const files = fs.readdirSync(out).filter(f => new RegExp(`^pv_${s}_\\d+\\.bmp$`).test(f))
        .sort((x, y) => parseInt(x.match(/_(\d+)\.bmp$/)[1]) - parseInt(y.match(/_(\d+)\.bmp$/)[1])).map(f => path.join(out, f));
    const png = path.join(out, s + '.png');
    const ps = `
Add-Type -AssemblyName System.Drawing
$files = @(${files.map(f => `'${f}'`).join(',')})
$w=${width}; $h=[int](${width}*720/1280); $c=[Math]::Min(${cols},$files.Count); $n=[int][Math]::Ceiling($files.Count/$c)
$bmp = New-Object System.Drawing.Bitmap (($w*$c),($h*$n))
$g = [System.Drawing.Graphics]::FromImage($bmp); $g.InterpolationMode='HighQualityBicubic'
$font = New-Object System.Drawing.Font 'Consolas',14
for($i=0;$i -lt $files.Count;$i++){ $im=[System.Drawing.Image]::FromFile($files[$i]); $x=($i%$c)*$w; $y=[int][Math]::Floor($i/$c)*$h
$g.DrawImage($im,$x,$y,$w,$h); $g.DrawString("$i",$font,[System.Drawing.Brushes]::White,$x+6,$y+4); $im.Dispose() }
$bmp.Save('${png}','Png'); $g.Dispose(); $bmp.Dispose()`;
    const p = spawnSync('powershell', ['-NoProfile', '-NonInteractive', '-Command', ps], { encoding: 'utf8' });
    if (p.status !== 0) { console.log(p.stderr); bad = 1; continue; }
    for (const f of files) fs.unlinkSync(f);
    console.log(`${s}: ${files.length} shots -> ${path.relative(root, png)}`);
    const log = path.join(out, `pv_${s}.log`);
    if (fs.existsSync(log)) process.stdout.write(fs.readFileSync(log, 'utf8').replace(/^pv_\S+\s+ok=1\s+/gm, '  '));
}
process.exit(bad);
