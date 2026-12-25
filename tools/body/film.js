// =============================================================================
//  film.js - film falls of the running game and lay the frames on one sheet.
//
//    node tools\body\film.js [--exe build\person.exe] [--out build\film] [--tag before]
//         [--from 1.7] [--to 4.2] [--every 8] [--hz 60] [--cols 7] [--view side|wide|front|back|top|player]
//         [--width 270] [--push m/s] [--seed n] [--args "..."] <kind> ...
//
//  <kind> is `-falldemo` (src/game/FallDemo.h). Run it from the root of the
//  worktree: the game looks for its assets there. Stops only what it started.
// =============================================================================
'use strict';
const fs = require('fs'), path = require('path');
const { spawn, spawnSync } = require('child_process');
const o = { exe: 'build\\person.exe', out: 'build\\film', tag: 'now', from: 1.7, to: 4.2, every: 8, hz: 60, cols: 7, view: 'side', width: 270, limit: 280, args: '' };
const kinds = [];
const a = process.argv.slice(2);
for (let i = 0; i < a.length; ++i) a[i].startsWith('--') ? (o[a[i].slice(2)] = isNaN(+a[i + 1]) || a[i + 1] === '' ? a[++i] : +a[++i]) : kinds.push(a[i]);
fs.mkdirSync(o.out, { recursive: true });
// Metres from the spot he falls on: x to his right, y up, z ahead.
const views = { side: [3.6, 1.1, 0.9, 0, 0.55, 0.9], wide: [5.2, 1.4, 1.2, 0, 0.6, 1.2], front: [0.9, 1.3, 4.8, 0, 0.45, 0.6], back: [-1.0, 1.6, -3.6, 0, 0.5, 0.4], top: [0.4, 4.2, 0.4, 0, 0, 0.6] };
const v = views[o.view];
const name = `${o.tag}_${o.view}${o.hz !== 60 ? '_' + o.hz : ''}${o.push ? '_p' + o.push : ''}${o.seed ? '_s' + o.seed : ''}`;
const pre = path.join(o.out, name + '_f');
const mine = () => fs.readdirSync(o.out).filter(f => f.startsWith(name + '_f') && f.endsWith('.bmp')).sort((a, b) => parseInt(a.slice(name.length + 2)) - parseInt(b.slice(name.length + 2)));
for (const f of mine()) fs.unlinkSync(path.join(o.out, f));
// One loading for all of them: that is most of what a film costs.
const total = kinds.length * o.to;
const args = `-falldemo ${kinds.join(',')} -falllong ${o.to} ${o.push ? '-fallpush ' + o.push : ''} ${o.seed ? '-fallseed ' + o.seed : ''} ${v ? '-fallcam ' + v.join(',') : ''} ` +
    `-shot ${total} -sequence ${o.every} -shotfrom ${o.from} -shotfast -shotas ${pre} -hz ${o.hz} -notraffic -nohud -fists -nowild -clear -quality low -res 640x480 -volume 0 -novsync ${o.args}`;
const t0 = Date.now();
const p = spawn(o.exe, args.split(/\s+/).filter(Boolean), { stdio: 'ignore' });
const timer = setTimeout(() => { console.log('too long, stopped'); p.kill(); }, o.limit * 1000);
p.on('exit', code => {
    clearTimeout(timer);
    const files = mine().map(f => path.resolve(o.out, f));
    const each = Math.ceil(files.length / kinds.length), dt = o.every / o.hz;
    let ps = "Add-Type -AssemblyName System.Drawing\n$font=New-Object System.Drawing.Font 'Consolas',11\n";
    kinds.forEach((k, n) => {
        const part = files.slice(n * each, (n + 1) * each);
        if (!part.length) return;
        ps += `$files=@(${part.map(f => `'${f}'`).join(',')}); $w=${o.width}; $h=[int]($w*3/4); $c=[Math]::Min(${o.cols},$files.Count); $n=[int][Math]::Ceiling($files.Count/$c)
$bmp=New-Object System.Drawing.Bitmap (($w*$c),($h*$n)); $g=[System.Drawing.Graphics]::FromImage($bmp); $g.InterpolationMode='HighQualityBicubic'
for($i=0;$i -lt $files.Count;$i++){ $im=[System.Drawing.Image]::FromFile($files[$i]); $x=($i%$c)*$w; $y=[int][Math]::Floor($i/$c)*$h
$g.DrawImage($im,$x,$y,$w,$h); $s='{0:0.00}' -f (${o.from}-1.8+$i*${dt}); $g.DrawString($s,$font,[System.Drawing.Brushes]::Black,$x+5,$y+4); $g.DrawString($s,$font,[System.Drawing.Brushes]::Yellow,$x+4,$y+3); $im.Dispose() }
$bmp.Save('${path.resolve(o.out, name + '_k' + k + '.png')}','Png'); $g.Dispose(); $bmp.Dispose()
`;
    });
    const sheet = path.resolve(o.out, name + '.ps1');
    fs.writeFileSync(sheet, ps);
    const r = spawnSync('powershell', ['-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', sheet], { encoding: 'utf8' });
    fs.unlinkSync(sheet);
    if (r.stderr) console.log(r.stderr); else for (const f of files) fs.unlinkSync(f);
    console.log(`${name}: ${files.length} frames of ${kinds.length} falls, ${((Date.now() - t0) / 1000).toFixed(0)} s, exit ${code}`);
});
