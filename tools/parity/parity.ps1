<#
.SYNOPSIS
  Parity harness for the D3D11 -> Vulkan port: the same five fixed views and the
  same timed run on two builds of the game, side by side, with numbers.

.DESCRIPTION
  Each exe is copied (with the shaders folder and any DLLs next to it) into
  <Out>\stage\a and <Out>\stage\b as pm_a.exe / pm_b.exe, so a session that kills
  person.exe by name cannot kill the run, and the shaders are frozen at the
  moment of copying. <Out>\stage\assets is a junction to the repo's assets.

  Shots:  every view runs `-shot 3 -nodof -cam ...` on both exes, the BMP becomes
          shots\<a|b>_<view>.png, then side_<view>.png (left baseline, right
          candidate), diff_<view>.png (|a-b| x Gain) and montage.png (all views:
          baseline | candidate | diff). Per view it prints the mean absolute
          difference per channel (0..255), the largest channel difference, and
          the share of pixels whose largest channel difference is above 8.
  Bench:  `-bench <Frames> -novsync -cam <park>` (fixed 1/60 step, 120 warm-up
          frames not counted) Runs times per exe, interleaved a,b,a,b..., and
          reports the median of avg ms and of p95 ms.
  -Noise: the baseline exe against itself (two copies) - the run-to-run floor.

.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\parity\parity.ps1 -Baseline build_parity_dx\person.exe -Candidate build_vk\person.exe
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\parity\parity.ps1 -Baseline build_parity_dx\person.exe -Noise
#>
param(
    [Parameter(Mandatory = $true)][string]$Baseline,
    [string]$Candidate = "",
    [switch]$Noise,
    [string]$Out = (Join-Path $env:TEMP "pm_parity"),
    [string]$Assets = "",
    [string[]]$Views = @(),
    [switch]$NoShots,
    [switch]$NoBench,
    [int]$Frames = 600,
    [int]$Runs = 3,
    [int]$Timeout = 180,
    [int]$Gain = 4
)
$ErrorActionPreference = "Stop"

# ---- the five views ---------------------------------------------------------
# -cam ex,ey,ez,tx,ty,tz[,fovDeg]. The player spawns at (0,0,-74) facing +Z, the
# fountain is at (0,0,-66), the arch at (0,0,-40), the car pad at (24.5,0,-33.5).
$AllViews = [ordered]@{
    park     = "-shot 3 -nodof -cam 0,2.2,-77.2,0,1.3,-66"
    house    = "-shot 3 -nodof -cam -36,1.7,-30,-46,5,-41"
    car      = "-shot 3 -nodof -car -cam 19.5,1.6,-38,24.5,0.7,-33.5"
    person   = "-shot 3 -nodof -nosoldier -cam 0.9,1.45,-71.6,0,1.15,-74,50"
    fountain = "-shot 3 -nodof -cam 6.5,2.6,-60,0,0.4,-66"
}
# The timed run: the park view, full pipeline (depth of field on), no vsync.
$BenchView = "-cam 0,2.2,-77.2,0,1.3,-66"

$inv = [Globalization.CultureInfo]::InvariantCulture
function Format-Inv([string]$fmt, [object[]]$a) { [string]::Format($inv, $fmt, $a) }

$cs = @"
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public class ParityStats {
    public int WidthA, HeightA, WidthB, HeightB;
    public double MeanR, MeanG, MeanB, Over8;
    public int Max;
}

public static class ParityImg {
    static byte[] Read(Bitmap bmp, out int stride) {
        Rectangle r = new Rectangle(0, 0, bmp.Width, bmp.Height);
        BitmapData d = bmp.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
        stride = d.Stride;
        byte[] buf = new byte[stride * bmp.Height];
        Marshal.Copy(d.Scan0, buf, 0, buf.Length);
        bmp.UnlockBits(d);
        return buf;
    }

    static void Label(Graphics g, string text, float x, float y, Font f) {
        SizeF s = g.MeasureString(text, f);
        using (SolidBrush bg = new SolidBrush(Color.FromArgb(170, 0, 0, 0)))
            g.FillRectangle(bg, x, y, s.Width + 8, s.Height + 2);
        g.DrawString(text, f, Brushes.Yellow, x + 4, y + 1);
    }

    public static void ToPng(string src, string dst) {
        using (Image img = Image.FromFile(src)) img.Save(dst, ImageFormat.Png);
    }

    public static ParityStats Compare(string pathA, string pathB, string side, string diff,
                                      int gain, string labelA, string labelB) {
        ParityStats st = new ParityStats();
        using (Bitmap a = new Bitmap(pathA))
        using (Bitmap b = new Bitmap(pathB)) {
            st.WidthA = a.Width; st.HeightA = a.Height; st.WidthB = b.Width; st.HeightB = b.Height;
            int w = Math.Min(a.Width, b.Width), h = Math.Min(a.Height, b.Height);
            int sa, sb;
            byte[] pa = Read(a, out sa);
            byte[] pb = Read(b, out sb);
            using (Bitmap d = new Bitmap(w, h, PixelFormat.Format24bppRgb)) {
                BitmapData dd = d.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly,
                                           PixelFormat.Format24bppRgb);
                int sd = dd.Stride;
                byte[] pd = new byte[sd * h];
                long sumR = 0, sumG = 0, sumB = 0, over = 0;
                int max = 0;
                for (int y = 0; y < h; ++y) {
                    int ia = y * sa, ib = y * sb, id = y * sd;
                    for (int x = 0; x < w; ++x, ia += 3, ib += 3, id += 3) {
                        int db = Math.Abs(pa[ia] - pb[ib]);
                        int dg = Math.Abs(pa[ia + 1] - pb[ib + 1]);
                        int dr = Math.Abs(pa[ia + 2] - pb[ib + 2]);
                        sumB += db; sumG += dg; sumR += dr;
                        int m = Math.Max(db, Math.Max(dg, dr));
                        if (m > max) max = m;
                        if (m > 8) ++over;
                        pd[id]     = (byte)Math.Min(255, db * gain);
                        pd[id + 1] = (byte)Math.Min(255, dg * gain);
                        pd[id + 2] = (byte)Math.Min(255, dr * gain);
                    }
                }
                Marshal.Copy(pd, 0, dd.Scan0, pd.Length);
                d.UnlockBits(dd);
                d.Save(diff, ImageFormat.Png);
                double n = (double)w * h;
                st.MeanR = sumR / n; st.MeanG = sumG / n; st.MeanB = sumB / n;
                st.Over8 = over / n; st.Max = max;
            }
            const int gap = 8;
            using (Bitmap s = new Bitmap(a.Width + gap + b.Width, Math.Max(a.Height, b.Height),
                                         PixelFormat.Format24bppRgb))
            using (Graphics g = Graphics.FromImage(s))
            using (Font f = new Font("Segoe UI", 18f, FontStyle.Bold, GraphicsUnit.Pixel)) {
                g.Clear(Color.Black);
                g.DrawImage(a, 0, 0, a.Width, a.Height);
                g.DrawImage(b, a.Width + gap, 0, b.Width, b.Height);
                Label(g, labelA, 8, a.Height - 40, f);
                Label(g, labelB, a.Width + gap + 8, b.Height - 40, f);
                s.Save(side, ImageFormat.Png);
            }
        }
        return st;
    }

    // One row per view: baseline | candidate | diff, each scaled to tile wide.
    public static void Montage(string[] a, string[] b, string[] d, string[] names,
                               string dst, int tile) {
        int n = a.Length, th;
        using (Image i0 = Image.FromFile(a[0])) th = (int)Math.Round((double)i0.Height * tile / i0.Width);
        const int gap = 4;
        using (Bitmap m = new Bitmap(3 * tile + 2 * gap, n * th + (n - 1) * gap, PixelFormat.Format24bppRgb))
        using (Graphics g = Graphics.FromImage(m))
        using (Font f = new Font("Segoe UI", 13f, FontStyle.Bold, GraphicsUnit.Pixel)) {
            g.Clear(Color.Black);
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            for (int r = 0; r < n; ++r) {
                string[] col = new string[] { a[r], b[r], d[r] };
                string[] tag = new string[] { names[r] + "  baseline", "candidate", "diff" };
                for (int c = 0; c < 3; ++c) {
                    int x = c * (tile + gap), y = r * (th + gap);
                    using (Image im = Image.FromFile(col[c])) g.DrawImage(im, x, y, tile, th);
                    Label(g, tag[c], x + 4, y + 4, f);
                }
            }
            m.Save(dst, ImageFormat.Png);
        }
    }
}
"@
if (-not ("ParityImg" -as [type])) {
    Add-Type -TypeDefinition $cs -ReferencedAssemblies System.Drawing
}

# ---- staging ----------------------------------------------------------------
if ($Noise) { $Candidate = $Baseline }
if (-not $Candidate) { throw "give -Candidate <exe>, or -Noise to run the baseline against itself" }
if (-not $Assets) { $Assets = Join-Path $PSScriptRoot "..\..\assets" }
$Assets = (Resolve-Path $Assets).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
# The game finds its flags with wcsstr over the whole command line, exe path
# included: a '-' in the path (C--projects-person...) can switch a flag on.
if ($Out.Contains("-")) { throw "-Out path must not contain '-': $Out" }

$stage = Join-Path $Out "stage"
New-Item -ItemType Directory -Force $stage | Out-Null
$junction = Join-Path $stage "assets"
if (-not (Test-Path $junction)) {
    New-Item -ItemType Junction -Path $junction -Target $Assets | Out-Null
}

function Copy-GameExe([string]$exe, [string]$tag) {
    $src = (Resolve-Path $exe).Path
    $dir = Split-Path $src
    $dst = Join-Path $stage $tag             # holds no junction: safe to recurse
    if (Test-Path $dst) { Remove-Item $dst -Recurse -Force }
    New-Item -ItemType Directory $dst | Out-Null
    $name = "pm_$tag.exe"
    Copy-Item $src (Join-Path $dst $name)
    if (Test-Path (Join-Path $dir "shaders")) {
        Copy-Item (Join-Path $dir "shaders") (Join-Path $dst "shaders") -Recurse
    }
    Get-ChildItem $dir -Filter *.dll | Copy-Item -Destination $dst
    return (Join-Path $dst $name)
}

# Runs the game once in its stage folder and returns the path of the file it
# was expected to leave there, or $null. Two tries: a run can die for reasons
# that are not the build (another session's kill, a driver hiccup).
function Invoke-Game([string]$exe, [string]$argLine, [string]$expect) {
    $dir = Split-Path $exe
    for ($try = 1; $try -le 2; ++$try) {
        Get-ChildItem $dir -Filter $expect -ErrorAction SilentlyContinue | Remove-Item -Force
        $p = Start-Process -FilePath $exe -ArgumentList $argLine -WorkingDirectory $dir -PassThru
        $null = $p.Handle
        if (-not $p.WaitForExit($Timeout * 1000)) {
            try { $p.Kill() } catch {}
            Write-Host "  timeout ($Timeout s): $(Split-Path $exe -Leaf) $argLine"
            continue
        }
        $f = Get-ChildItem $dir -Filter $expect -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($f) { return $f.FullName }
        Write-Host "  no $expect (exit $($p.ExitCode)), try $try : $(Split-Path $exe -Leaf) $argLine"
    }
    return $null
}

$exeA = Copy-GameExe $Baseline "a"
$exeB = Copy-GameExe $Candidate "b"
$nameA = if ($Noise) { "run 1" } else { "baseline: " + (Resolve-Path $Baseline).Path }
$nameB = if ($Noise) { "run 2" } else { "candidate: " + (Resolve-Path $Candidate).Path }

$report = New-Object System.Collections.Generic.List[string]
function Say([string]$line) { Write-Host $line; $report.Add($line) }

Say ("parity " + (Get-Date -Format "yyyy-MM-dd HH:mm") + $(if ($Noise) { "  (noise floor: same exe twice)" } else { "" }))
Say ("  a = " + (Resolve-Path $Baseline).Path + "  " + (Get-Item $Baseline).LastWriteTime.ToString("yyyy-MM-dd HH:mm"))
Say ("  b = " + (Resolve-Path $Candidate).Path + "  " + (Get-Item $Candidate).LastWriteTime.ToString("yyyy-MM-dd HH:mm"))

# ---- shots -----------------------------------------------------------------
if (-not $NoShots) {
    $names = if ($Views.Count -gt 0) { $Views } else { @($AllViews.Keys) }
    $shots = Join-Path $Out "shots"
    New-Item -ItemType Directory -Force $shots | Out-Null
    $rows = @()
    foreach ($v in $names) {
        if (-not $AllViews.Contains($v)) { throw "unknown view '$v' (have: $($AllViews.Keys -join ', '))" }
        $pair = @{}
        foreach ($t in @("a", "b")) {
            $exe = if ($t -eq "a") { $exeA } else { $exeB }
            $bmp = Invoke-Game $exe $AllViews[$v] "shot*.bmp"
            if (-not $bmp) { $pair[$t] = $null; continue }
            $png = Join-Path $shots "${t}_$v.png"
            [ParityImg]::ToPng($bmp, $png)
            Remove-Item $bmp -Force
            $pair[$t] = $png
        }
        if (-not $pair["a"] -or -not $pair["b"]) {
            $rows += [pscustomobject]@{ View = $v; Failed = $true }
            continue
        }
        $side = Join-Path $Out "side_$v.png"
        $diff = Join-Path $Out "diff_$v.png"
        $st = [ParityImg]::Compare($pair["a"], $pair["b"], $side, $diff, $Gain, $nameA, $nameB)
        $rows += [pscustomobject]@{ View = $v; Failed = $false; S = $st; A = $pair["a"]; B = $pair["b"]; D = $diff }
    }
    Say ""
    Say "shots: mean |a-b| per channel (0..255), max channel difference, share of pixels > 8"
    Say "  view       mean R  mean G  mean B   max   >8 %"
    foreach ($r in $rows) {
        if ($r.Failed) { Say (Format-Inv "  {0,-9}  FAILED (no shot)" @($r.View)); continue }
        $s = $r.S
        $line = Format-Inv "  {0,-9} {1,7:F3} {2,7:F3} {3,7:F3} {4,5} {5,7:F3}" @($r.View, $s.MeanR, $s.MeanG, $s.MeanB, $s.Max, (100.0 * $s.Over8))
        if ($s.WidthA -ne $s.WidthB -or $s.HeightA -ne $s.HeightB) {
            $line += "  (sizes differ: $($s.WidthA)x$($s.HeightA) vs $($s.WidthB)x$($s.HeightB), compared the common area)"
        }
        Say $line
    }
    $ok = @($rows | Where-Object { -not $_.Failed })
    if ($ok.Count -gt 0) {
        [ParityImg]::Montage([string[]]@($ok | ForEach-Object { $_.A }), [string[]]@($ok | ForEach-Object { $_.B }),
                             [string[]]@($ok | ForEach-Object { $_.D }), [string[]]@($ok | ForEach-Object { $_.View }),
                             (Join-Path $Out "montage.png"), 480)
    }
    Say "  images: $Out\side_<view>.png, diff_<view>.png (x$Gain), montage.png"
}

# ---- frame time ------------------------------------------------------------
function Read-Bench([string]$path) {
    $h = @{}
    foreach ($l in Get-Content $path) {
        $kv = $l.Trim() -split "\s+"
        if ($kv.Count -eq 2) { $h[$kv[0]] = [double]::Parse($kv[1], $inv) }
    }
    return $h
}
function Get-Median([double[]]$v) {
    $s = @($v | Sort-Object)
    if ($s.Count -eq 0) { return [double]::NaN }
    if ($s.Count % 2 -eq 1) { return $s[[int](($s.Count - 1) / 2)] }
    return ($s[$s.Count / 2 - 1] + $s[$s.Count / 2]) / 2.0
}

if (-not $NoBench) {
    $argLine = "-bench $Frames -novsync $BenchView"
    $res = @{ a = @(); b = @() }
    $env:PM_FULL_LOAD = "1"   # the one place that measures speed: src/gpu/LoadGuard.h
    for ($i = 1; $i -le $Runs; ++$i) {
        foreach ($t in @("a", "b")) {
            $exe = if ($t -eq "a") { $exeA } else { $exeB }
            $f = Invoke-Game $exe $argLine "bench.txt"
            if ($f) { $res[$t] += , (Read-Bench $f) }
        }
    }
    $env:PM_FULL_LOAD = $null
    Say ""
    Say "frame time: $Frames frames after 120 warm-up, -novsync, park view, $Runs runs each (interleaved), median"
    foreach ($t in @("a", "b")) {
        $rr = @($res[$t])
        if ($rr.Count -eq 0) { Say "  ${t}: FAILED (no bench.txt)"; continue }
        $avg = Get-Median @($rr | ForEach-Object { $_["avg_ms"] })
        $p95 = Get-Median @($rr | ForEach-Object { $_["p95_ms"] })
        $each = ($rr | ForEach-Object { Format-Inv "{0:F2}/{1:F2}" @($_["avg_ms"], $_["p95_ms"]) }) -join "  "
        Say (Format-Inv "  {0}: avg {1:F2} ms  p95 {2:F2} ms  ({3:F0} fps)   runs avg/p95: {4}" @($t, $avg, $p95, (1000.0 / $avg), $each))
    }
}

$report | Set-Content -Encoding utf8 (Join-Path $Out "report.txt")
Write-Host ""
Write-Host "report: $Out\report.txt"
