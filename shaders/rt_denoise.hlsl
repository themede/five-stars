// =============================================================================
//  rt_denoise.hlsl - one ray to a pixel in, a picture out.
//
//  The same three steps for every signal (render/RtEffects.cpp runs them):
//    PSTemporal  finds this point in the last frame - or, for a mirror, the
//                point behind the glass - and carries on its average. History
//                is held to what the neighbourhood shows now, so the shadow of
//                somebody walking does not drag behind him.
//    PSAtrous    a 3x3 blur with holes, run with wider and wider holes. It
//                stops at edges of depth and normal, and blurs only as far as
//                the noise that is left asks for: a still, sharp shadow is
//                left alone.
//    PSResolve   sun and occlusion into the texture the scene reads at t5.
//    PSKeep      this frame's depth, for the next.
//
//  Colour travels in rgb; alpha is the running mean of luminance squared until
//  the first blur, and the variance after that.
// =============================================================================
#include "rt_screen.hlsli"

Texture2D gSignal  : register(t12);         // this step's input
Texture2D gHistory : register(t13);         // rgb the last average, a its second moment
Texture2D gLength  : register(t14);         // frames in it / 255
Texture2D gPrevZ   : register(t15);         // the last frame's view depth

#define SIG_SUN     0
#define SIG_LAMPS   1
#define SIG_AMBIENT 2
#define SIG_MIRROR  3

float lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }

struct TempOut { float4 colour : SV_Target0; float length : SV_Target1; };

TempOut PSTemporal(FullOut i)
{
    const int2 px = (int2)i.clip.xy;
    const int sig = (int)gRtFilter.y;
    TempOut o;
    const RtPixel p = rtPixelAt(i.clip.xy);
    float4 raw = gSignal.Load(int3(px, 0));
    if (p.z <= 0.0 || (sig == SIG_MIRROR && raw.a <= 0.0)) { o.colour = float4(raw.rgb, 0); o.length = 0; return o; }

    // What the signal looks like round here now, and the nearest thing a
    // mirror sees: one ray may have missed the edge its neighbour caught.
    float3 m1 = 0.0, m2 = 0.0; float n = 0.0, hit = raw.a;
    [loop] for (int y = -2; y <= 2; ++y)
    [loop] for (int x = -2; x <= 2; ++x)
    {
        const int2 q = clamp(px + int2(x, y), 0, (int2)gRtScreen.zw - 1);
        const float z = gRtGeo.Load(int3(q, 0)).a;
        if (abs(z - p.z) > 0.06 * p.z) continue;
        const float4 s = gSignal.Load(int3(q, 0));
        if (sig == SIG_MIRROR && s.a <= 0.0) continue;
        m1 += s.rgb; m2 += s.rgb * s.rgb; n += 1.0;
        if (max(abs(x), abs(y)) <= 1) hit = min(hit, s.a);
    }
    n = max(n, 1.0);
    m1 /= n; m2 /= n;
    const float3 dev = sqrt(max(m2 - m1 * m1, 0.0));

    // A firefly is one ray that found a lamp its neighbours all missed.
    if (sig != SIG_SUN) raw.rgb = min(raw.rgb, m1 + dev * 2.5 + 1e-3);

    // ---- where was it? ----
    float3 at = p.P;
    if (sig == SIG_MIRROR) at += p.ray * (hit * (1.0 - smoothstep(0.10, 0.30, p.rough)));
    const float4 c = mul(float4(at, 1.0), gRtPrevViewProj);
    float len = 0.0; float4 hist = 0.0;
    [branch] if (gRtFrame.y < 0.5 && c.w > 0.0)
    {
        const float2 ndc = c.xy / c.w + gRtPrevCam2.xy;
        const float2 f = float2(ndc.x * 0.5 + 0.5, 0.5 - ndc.y * 0.5) * gRtScreen.zw - 0.5;
        const int2 b = (int2)floor(f); const float2 t = f - b;
        float ws = 0.0;
        [loop] for (int k = 0; k < 4; ++k)
        {
            const int2 d = int2(k & 1, k >> 1), q = b + d;
            if (any(q < 0) || any(q >= (int2)gRtScreen.zw)) continue;
            const float z = gPrevZ.Load(int3(q, 0)).r;
            if (z <= 0.0) continue;
            // The same plane as now? A mirror moves along its own, so the
            // question holds for it as well.
            const float2 e = float2((q.x + 0.5) * gRtScreen.x * 2.0 - 1.0, 1.0 - (q.y + 0.5) * gRtScreen.y * 2.0) - gRtPrevCam2.xy;
            const float3 was = gRtPrevCam.xyz + (gRtPrevFwd.xyz + gRtPrevRight.xyz * e.x + gRtPrevUp.xyz * e.y) * z;
            if (abs(dot(was - p.P, p.N)) > 0.02 + 0.012 * p.z) continue;
            const float w = (d.x ? t.x : 1.0 - t.x) * (d.y ? t.y : 1.0 - t.y) + 1e-4;
            hist += gHistory.Load(int3(q, 0)) * w;
            len += gLength.Load(int3(q, 0)).r * 255.0 * w;
            ws += w;
        }
        if (ws > 0.05) { hist /= ws; len /= ws; } else len = 0.0;
    }

    // ---- what is left of it ----
    const float longest = sig == SIG_MIRROR ? lerp(gRtFilter.z * 0.35, gRtFilter.z, smoothstep(0.02, 0.2, p.rough)) : gRtFilter.z;
    if (len > 0.0)
    {
        const float k = sig == SIG_AMBIENT ? 1.0 : 1.25;
        const float slack = sig == SIG_SUN ? 0.06 : 0.02;
        const float3 lo = m1 - dev * k - slack * (m1 + 0.05), hi = m1 + dev * k + slack * (m1 + 0.05);
        const float3 held = clamp(hist.rgb, lo, hi);
        // The further it had to be moved, the less it is worth.
        const float moved = lum(abs(held - hist.rgb)) / (lum(max(held, hist.rgb)) + 0.02);
        const float l0 = lum(hist.rgb), l1 = lum(held);
        hist.a = max(hist.a - l0 * l0, 0.0) + l1 * l1;
        hist.rgb = held;
        len *= 1.0 - 0.7 * saturate(moved * 1.5);
    }
    len = min(len + 1.0, longest);
    const float a = 1.0 / len, l = lum(raw.rgb);
    o.colour.rgb = lerp(hist.rgb, raw.rgb, a);
    // Too young to know its own noise: the neighbourhood's stands in.
    const float spread = lum(m2) - lum(m1) * lum(m1);
    const float mean = lum(o.colour.rgb);
    const float own = max(lerp(hist.a, l * l, a) - mean * mean, 0.0);
    o.colour.a = lerp(max(spread, own), own, saturate((len - 2.0) / 6.0)) + mean * mean;
    o.length = len / 255.0;
    return o;
}

// gRtFilter: x step, y signal, z 1 on the first pass, w 1 on the last
float4 PSAtrous(FullOut i) : SV_Target
{
    const int2 px = (int2)i.clip.xy;
    const int sig = (int)gRtFilter.y;
    const bool first = gRtFilter.z > 0.5, last = gRtFilter.w > 0.5;
    const RtPixel p = rtPixelAt(i.clip.xy);
    float4 mid = gSignal.Load(int3(px, 0));
    const float lm = lum(mid.rgb);
    const bool none = p.z <= 0.0 || (sig == SIG_MIRROR && p.rough > gRtTrace.z);
    if (none) return sig == SIG_MIRROR ? 0.0 : float4(1, 1, 1, 0);
    float len = 0.0;
    if (first)
    {
        // Averaged over so many frames, that much less noise is left of it.
        len = max(gLength.Load(int3(px, 0)).r * 255.0, 1.0);
        mid.a = max(mid.a - lm * lm, 0.0) / len;
    }

    const float step = gRtFilter.x;
    float3 sum = mid.rgb; float w = 1.0, var = mid.a;
    // The noise estimate is noisy itself: blur it before trusting it.
    float vv = mid.a * 4.0, vw = 4.0;
    [loop] for (int k = 0; k < 4; ++k)
    {
        const int2 q = clamp(px + int2(k == 0 ? -1 : k == 1 ? 1 : 0, k == 2 ? -1 : k == 3 ? 1 : 0), 0, (int2)gRtScreen.zw - 1);
        const float4 s = gSignal.Load(int3(q, 0));
        const float ls = lum(s.rgb);
        vv += first ? max(s.a - ls * ls, 0.0) / len : s.a; vw += 1.0;
    }
    const float sigma = 2.6 * sqrt(max(vv / vw, 0.0)) + (sig == SIG_SUN ? 0.004 : 0.012 * lm + 1e-4);
    // A mirror's blur may not be wider than what its roughness spreads anyway.
    const float reach = sig == SIG_MIRROR ? saturate(p.rough * 90.0 / step - 0.4) : 1.0;
    const float tight = sig == SIG_MIRROR ? 96.0 : sig == SIG_SUN ? 16.0 : 32.0;
    const float plane = 1.0 / (0.006 + p.z * 0.0035 + step * p.z * gRtScreen.y * 0.35);
    [branch] if (reach > 0.0)
    {
        [loop] for (int y = -1; y <= 1; ++y)
        [loop] for (int x = -1; x <= 1; ++x)
        {
            if (x == 0 && y == 0) continue;
            const int2 q = px + int2(x, y) * (int)step;
            if (any(q < 0) || any(q >= (int2)gRtScreen.zw)) continue;
            const RtPixel g = rtPixelAt((float2)q + 0.5);
            if (g.z <= 0.0) continue;
            float4 s = gSignal.Load(int3(q, 0));
            const float ls = lum(s.rgb);
            if (first) s.a = max(s.a - ls * ls, 0.0) / max(gLength.Load(int3(q, 0)).r * 255.0, 1.0);
            float k = (x == 0 || y == 0) ? 0.5 : 0.25;
            k *= pow(saturate(dot(g.N, p.N)), tight) * exp(-abs(dot(g.P - p.P, p.N)) * plane - abs(ls - lm) / sigma);
            if (sig == SIG_MIRROR) k *= reach * saturate(1.0 - abs(g.rough - p.rough) * 12.0);
            sum += s.rgb * k; var += s.a * k * k; w += k;
        }
    }
    float4 o = float4(sum / w, var / (w * w));
    // The scene is told how rough the surface was that was traced: a coat of
    // lacquer and the paint under it share a pixel, and only one of them asked.
    if (last && sig == SIG_MIRROR) o.a = 1.0 + p.rough;
    return o;
}

// t5 of the scene: r occlusion, g contact shadow, b the sun, a view depth
float4 PSResolve(FullOut i) : SV_Target
{
    const int3 px = int3((int2)i.clip.xy, 0);
    const int on = (int)gRt.x;
    const float2 screen = gHistory.Load(px).rg;           // what the screen space pass found
    return float4((on & RT_AMBIENT) ? 1.0 : screen.r, (on & RT_SUN) ? 1.0 : screen.g,
                  (on & RT_SUN) ? gSignal.Load(px).r : 1.0, gRtGeo.Load(px).a);
}

float PSKeep(FullOut i) : SV_Target { return gRtGeo.Load(int3((int2)i.clip.xy, 0)).a; }
