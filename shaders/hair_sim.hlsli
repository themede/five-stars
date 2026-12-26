// =============================================================================
//  hair_sim.hlsli - how one guide hair moves. ONE text for both sides: the
//  compute shader (hair_cs.hlsl) and C++ (src/hair/HairKernel.h, for the forge
//  and tests/hair_strands.cpp) compile this file. So: no swizzles, no textures,
//  constructors spelled float3(x, y, z), and these come from outside: hairSolidAt(i);
//  hairPointAt(i) and hairRestAt(i), any point of any guide; hairPress(p), what a hat
//  does to a point in head space.
//
//  Positions are relative to the head bone, along the axes of the WORLD. The
//  head's travel is taken off once per step, so weight, wind and inertia are
//  real and the world coordinates never enter. docs/anatomy/HAIR.md, section 3.
// =============================================================================
#ifndef PM_HAIR_SIM
#define PM_HAIR_SIM

#define HAIR_N 16                 // points of a guide
#define HAIR_LIES 700.0f          // 1/s^2: how hard the hair under it keeps hair in its place
#define HAIR_ROUNDS 2             // rounds of constraints in a step

struct HairSolidBox               // a distance grid in the space of one bone, metres
{
    float4 lo;                    // xyz its first point, w the cell
    uint4  size;                  // xyz points along the axes, w first value in the store
};

struct HairMove                   // one frame of one head
{
    float4 headRot0, headRot1;    // quaternions: where the frame starts and ends
    float4 travel;                // xyz how far the head bone went, w seconds
    float4 trunkRot0, trunkRot1;
    float4 trunkPos0, trunkPos1;  // the chest bone, relative to the head bone at that moment; second w: metres of clothes on the shoulders
    float4 air;                   // xyz speed of the air in the world, w a clock for the gusts
    float4 gravity;               // xyz, w gustiness 0..1
    float4 bend;                  // 1/s^2: x root, y tip; z, w the same for the pull to the rest place
    float4 loss;                  // 1/s: x hair rubbing on hair, y air on the outer hair, z air on the inner; w friction on skin
    uint4  count;                 // x guides, y steps, z 1 = put everything back, w hairs
    HairSolidBox head, trunk;
};

float3 hairTurn(float4 q, float3 v)
{
    float3 u = float3(q.x, q.y, q.z);
    float3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}
float3 hairUnturn(float4 q, float3 v) { return hairTurn(float4(-q.x, -q.y, -q.z, q.w), v); }
float4 hairMul(float4 a, float4 b)
{
    return float4(a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
                  a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
                  a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
                  a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z);
}
float4 hairUnit(float4 q)
{
    float l = q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
    return l > 1e-12f ? q * (1.0f / sqrt(l)) : float4(0.0f, 0.0f, 0.0f, 1.0f);
}
float4 hairBlend(float4 a, float4 b, float t)
{
    float s = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w < 0.0f ? -1.0f : 1.0f;
    return hairUnit(a * (1.0f - t) + b * (s * t));
}
// The shortest turn from one unit vector to another.
float4 hairArc(float3 a, float3 b)
{
    float w = 1.0f + dot(a, b);
    if (w < 1e-4f)                // opposite: any axis across will do
    {
        float3 o = abs(a.x) < 0.7f ? float3(1.0f, 0.0f, 0.0f) : float3(0.0f, 1.0f, 0.0f);
        float3 x = cross(a, o);
        return hairUnit(float4(x.x, x.y, x.z, 0.0f));
    }
    float3 c = cross(a, b);
    return hairUnit(float4(c.x, c.y, c.z, w));
}

// Distance to a solid and the way out of it. Far outside: a large number.
float4 hairSolid(HairSolidBox b, float3 p)
{
    float3 q = (p - float3(b.lo.x, b.lo.y, b.lo.z)) * (1.0f / b.lo.w);
    if (q.x < 0.0f || q.y < 0.0f || q.z < 0.0f || q.x >= (float)b.size.x - 1.001f || q.y >= (float)b.size.y - 1.001f || q.z >= (float)b.size.z - 1.001f)
        return float4(0.0f, 1.0f, 0.0f, 1.0f);
    uint x = (uint)q.x, y = (uint)q.y, z = (uint)q.z;
    float fx = q.x - (float)x, fy = q.y - (float)y, fz = q.z - (float)z;
    uint i = b.size.w + x + b.size.x * (y + b.size.y * z), dy = b.size.x, dz = b.size.x * b.size.y;
    float a0 = hairSolidAt(i),           a1 = hairSolidAt(i + 1u);
    float b0 = hairSolidAt(i + dy),      b1 = hairSolidAt(i + dy + 1u);
    float c0 = hairSolidAt(i + dz),      c1 = hairSolidAt(i + dz + 1u);
    float d0 = hairSolidAt(i + dz + dy), d1 = hairSolidAt(i + dz + dy + 1u);
    float a = a0 + (a1 - a0)*fx, bb = b0 + (b1 - b0)*fx, c = c0 + (c1 - c0)*fx, d = d0 + (d1 - d0)*fx;
    float e = a + (bb - a)*fy, f = c + (d - c)*fy;
    float gx = ((a1 - a0)*(1.0f - fy) + (b1 - b0)*fy)*(1.0f - fz) + ((c1 - c0)*(1.0f - fy) + (d1 - d0)*fy)*fz;
    float gy = (bb - a)*(1.0f - fz) + (d - c)*fz;
    float gz = f - e;
    float l = sqrt(gx*gx + gy*gy + gz*gz);
    float s = l > 1e-9f ? 1.0f / l : 0.0f;
    return float4(gx*s, gy*s, gz*s, e + (f - e)*fz);
}

// Stiffness k (1/s^2) as the share of the error taken out in one round of a step h.
// Implicit: however large k or h, it never passes 1.
float hairShare(float k, float h)
{
    float s = k*h*h;
    s = s / (1.0f + s);
    return 1.0f - sqrt(1.0f - s);        // two rounds make s
}

// p: relative to the head bone, world axes. v: true speed in the world.
// rest: xyz the drawn style in head space, w how much hair lies under this point.
// aim: xyz the direction the segment after this point wants, head space, w how open it lies to the air.
void hairStep(HairMove m, HAIR_ARRAY(float3, p), HAIR_ARRAY(float3, v), HAIR_ARRAY_IN(float4, rest), HAIR_ARRAY_IN(float4, aim),
              float seg, float phase, float hold, float t0, float t1, float h)
{
    float3 go = float3(m.travel.x, m.travel.y, m.travel.z);
    float  dt = max(m.travel.w, 1e-5f);
    float3 headV = go * (1.0f / dt), hop = headV * h;
    float4 r0 = hairBlend(m.headRot0, m.headRot1, t0), r1 = hairBlend(m.headRot0, m.headRot1, t1);
    float4 tr = hairBlend(m.trunkRot0, m.trunkRot1, t1);
    float3 tp0 = float3(m.trunkPos0.x, m.trunkPos0.y, m.trunkPos0.z), tp1 = float3(m.trunkPos1.x, m.trunkPos1.y, m.trunkPos1.z);
    float3 tp = tp0 + (tp1 - tp0)*t1;
    float3 grav = float3(m.gravity.x, m.gravity.y, m.gravity.z), wind = float3(m.air.x, m.air.y, m.air.z);
    float3 from[HAIR_N];
    float  lain[HAIR_N];                                            // 1: lies on the shoulders
    int i, k;

    // ---- 1. weight, air ----
    for (i = 0; i < HAIR_N; ++i)
    {
        from[i] = p[i]; lain[i] = 0.0f;
        float3 place = float3(rest[i].x, rest[i].y, rest[i].z);
        if (i < 2) { p[i] = hairTurn(r1, place); continue; }        // the root and the way it leaves the skin
        float s = (float)i / (float)(HAIR_N - 1);
        // Gusts travel with the wind and are not the same for two locks.
        float w1 = sin(dot(p[i], wind)*1.7f - m.air.w*5.3f + phase), w2 = sin(m.air.w*11.9f + phase*2.7f - (float)i*0.5f);
        float speed = length(wind);
        float w3 = sin(m.air.w*2.1f + 1.3f*sin(m.air.w*0.83f));                                       // the squall itself, the same for all
        float3 air = wind * (1.0f + m.gravity.w*(0.45f*w3 + 0.40f*w1 + 0.30f*w2)) + cross(wind, float3(0.0f, 1.0f, 0.0f)) * (m.gravity.w*(0.30f*w2 + 0.22f*w1)) + float3(0.0f, m.gravity.w*0.30f*speed*w1*s, 0.0f);
        // Behind the head there is little of it.
        float3 rel = air - headV; float rl = length(rel);
        float3 out_ = p[i] * (1.0f / max(length(p[i]), 1e-4f));
        float lee = rl > 0.05f ? saturate(dot(out_, rel) / rl) : 0.0f;
        air = headV + rel * (1.0f - 0.55f*lee*(1.0f - 0.5f*s));
        float drag = (m.loss.z + (m.loss.y - m.loss.z)*aim[i].w) * h;
        v[i] = (v[i] + grav*h + air*drag) * (1.0f / (1.0f + drag));
        // Hair rubs on the hair round it: what differs from the head's own motion dies away.
        float3 ride = headV + (hairTurn(r1, place) - hairTurn(r0, place)) * (1.0f / h);
        float keep = 1.0f / (1.0f + m.loss.x*h);
        v[i] = ride + (v[i] - ride)*keep;
        p[i] = p[i] + v[i]*h - hop;
    }

    for (k = 0; k < HAIR_ROUNDS; ++k)
    {
        // ---- 2. bending ----
        float4 q = r1;                                              // the turn everything above has made
        for (i = 0; i < HAIR_N - 1; ++i)
        {
            float3 want = hairTurn(q, float3(aim[i].x, aim[i].y, aim[i].z));
            if (i > 0)
            {
                float s = (float)i / (float)(HAIR_N - 2);
                float share = hairShare(m.bend.x + (m.bend.y - m.bend.x)*sqrt(s), h);
                float3 e = p[i] + want*seg - p[i + 1];
                // What turns the outer part turns the inner part back: without it a hair on end feeds its own swing.
                if (i < 2) p[i + 1] = p[i + 1] + e*share;
                else if (i < 3) { p[i] = p[i] - e*(share*0.4f); p[i + 1] = p[i + 1] + e*(share*0.2f); }
                else { p[i - 1] = p[i - 1] + e*(share*0.17f); p[i] = p[i] - e*(share*0.34f); p[i + 1] = p[i + 1] + e*(share*0.17f); }
            }
            float3 d = p[i + 1] - p[i]; float l = length(d);
            if (l > 1e-6f) q = hairUnit(hairMul(hairArc(want, d*(1.0f/l)), q));
        }
        // ---- 3. the rest place, the solids ----
        for (i = 2; i < HAIR_N; ++i)
        {
            float s = (float)i / (float)(HAIR_N - 1), away = 1.0f - s;
            // On the hair of the skull, which holds it; below the ears it hangs free. What is tied up, cut short or brushed firm is held as far as `hold`.
            float lies = max(saturate(rest[i].w*200.0f - 0.4f)*saturate(rest[i].y*20.0f - 0.6f), saturate(hold - (float)i)*3.0f);
            float share = hairShare(m.bend.w + (m.bend.z - m.bend.w)*away*away*away + HAIR_LIES*lies, h);
            float3 place = float3(rest[i].x, rest[i].y, rest[i].z);
            p[i] = p[i] + (hairTurn(r1, place) - p[i])*share;

            float3 local = hairUnturn(r1, p[i]);
            float4 a = hairSolid(m.head, local);
            // Towards the lower end of the grid the hair lying below lets go, so that nothing changes at once at its edge.
            float skin = min(rest[i].w, 0.0015f), under = skin + (rest[i].w - skin)*saturate((local.y - m.head.lo.y)*25.0f);
            if (a.w < under)
            {
                float3 n = hairTurn(r1, float3(a.x, a.y, a.z));
                float hard = max(skin - a.w, 0.0f), soft = under - max(a.w, skin);
                p[i] = p[i] + n*(hard + max(soft, 0.0f)*hairShare(9000.0f, h));
                // On the skin and on the hair below it does not slide freely.
                float3 slip = (p[i] - hairTurn(r1, place)) - (from[i] - hairTurn(r0, place));
                slip = slip - n*dot(slip, n);
                p[i] = p[i] - slip*min(m.loss.w*h, 0.5f);
            }
            float4 b = hairSolid(m.trunk, hairUnturn(tr, p[i] - tp));
            float low = 0.003f + 0.004f*frac(phase*3.7f) + m.trunkPos1.w;           // not every lock lies equally deep on the shoulder
            if (b.w < low) { p[i] = p[i] + hairTurn(tr, float3(b.x, b.y, b.z))*(low - b.w); lain[i] = 1.0f; }
        }
        // ---- 4. length, all segments at once ----
        for (int turn = 0; turn < 2; ++turn)
        {
            float3 u[HAIR_N]; float c[HAIR_N], x[HAIR_N];
            for (i = 1; i < HAIR_N - 1; ++i)
            {
                float3 d = p[i + 1] - p[i]; float l = max(length(d), 1e-6f);
                u[i] = d*(1.0f/l); x[i] = l - seg;
            }
            // Thomas: diagonal = the two moving ends, off diagonal = minus the shared one.
            c[1] = 0.0f;
            for (i = 1; i < HAIR_N - 1; ++i)
            {
                float diag = i == 1 ? 1.0f : 2.0f;                  // the second point is held by the head
                float lowc = i == 1 ? 0.0f : -dot(u[i - 1], u[i]);
                float highc = i == HAIR_N - 2 ? 0.0f : -dot(u[i], u[i + 1]);
                float den = diag - lowc*(i == 1 ? 0.0f : c[i - 1]) + 1e-3f;
                c[i] = highc/den;
                x[i] = (x[i] - lowc*(i == 1 ? 0.0f : x[i - 1]))/den;
            }
            for (i = HAIR_N - 3; i >= 1; --i) x[i] = x[i] - c[i]*x[i + 1];
            for (i = 2; i < HAIR_N; ++i) p[i] = p[i] + (i < HAIR_N - 1 ? u[i]*x[i] : float3(0.0f, 0.0f, 0.0f)) - u[i - 1]*x[i - 1];
        }
    }
    // What is left of the error, from the root outwards: exact.
    for (i = 2; i < HAIR_N; ++i)
    {
        // Hair that lies on cloth stays where it lies until something moves it by more than a hair's breadth or ten.
        if (lain[i] > 0.0f) { float3 slid = p[i] - from[i]; float far_ = length(slid); p[i] = p[i] - slid*(0.85f*saturate(1.5f - far_*500.0f)); }
        float3 d = p[i] - p[i - 1]; float l = length(d);
        p[i] = p[i - 1] + (l > 1e-6f ? d*(seg/l) : float3(0.0f, -seg, 0.0f));
        for (k = 0; k < 6; ++k)                                     // a landing or a gale presses harder than the rounds above can hold
        {
            float4 a = hairSolid(m.head, hairUnturn(r1, p[i])), b = hairSolid(m.trunk, hairUnturn(tr, p[i] - tp));
            if (a.w >= 0.0005f && b.w >= 0.0005f) break;
            d = p[i] + hairTurn(r1, float3(a.x, a.y, a.z))*max(0.0005f - a.w, 0.0f) + hairTurn(tr, float3(b.x, b.y, b.z))*max(0.0005f - b.w, 0.0f) - p[i - 1];
            // One that points straight at the surface would come back to where it was: it lies down, off the shoulder or down the head.
            float flat_ = 1.0f/max(sqrt(p[i].x*p[i].x + p[i].z*p[i].z), 1e-3f);
            d = d + float3(p[i].x*flat_, 0.0f, p[i].z*flat_)*max(0.0005f - b.w, 0.0f) - float3(0.0f, 1.0f, 0.0f)*(0.5f*max(0.0005f - a.w, 0.0f)); l = length(d);
            if (l > 1e-6f) p[i] = p[i - 1] + d*(seg/l);
        }
    }
    for (i = 0; i < HAIR_N; ++i)
    {
        float3 n = (p[i] - from[i] + hop)*(1.0f/h), off = (n - headV)*(1.0f/(1.0f + 90.0f*h*lain[i])); float l = length(off);      // cloth takes the swing out
        v[i] = l > 14.0f ? headV + off*(14.0f/l) : headV + off;               // no lock is flung faster than this from its head
    }
}

// A whole frame of one guide.
void hairGuide(HairMove m, HAIR_ARRAY(float3, p), HAIR_ARRAY(float3, v), HAIR_ARRAY_IN(float4, rest), HAIR_ARRAY_IN(float4, aim), float seg, float phase, float hold)
{
    float dt = max(m.travel.w, 1e-5f);
    if (m.count.z != 0u)                                            // a jump: carried along as it hangs
    {
        for (int i = 0; i < HAIR_N; ++i)
        {
            p[i] = hairTurn(m.headRot1, float3(rest[i].x, rest[i].y, rest[i].z));
            v[i] = float3(m.travel.x, m.travel.y, m.travel.z)*(1.0f/dt);
        }
        return;
    }
    uint n = max(m.count.y, 1u); float h = dt/(float)n;
    for (uint s = 0u; s < n; ++s) hairStep(m, p, v, rest, aim, seg, phase, hold, (float)s/(float)n, (float)(s + 1u)/(float)n, h);
}

// Locks do not pass through each other: beside every point the forge has written down two
// points of other locks. Whichever side of it such a point lies on in the drawn style, there it
// stays, at half the distance or more. A hat presses, and the length is put right again.
void hairPush(HairMove m, uint guide, HAIR_ARRAY(float3, p), HAIR_ARRAY_IN(float4, rest), float seg)
{
    if (m.count.z != 0u) return;
    int i, k;
    for (i = 3; i < HAIR_N; ++i)
    {
        float3 off = float3(0.0f, 0.0f, 0.0f);
        float3 own = float3(rest[i].x, rest[i].y, rest[i].z);
        for (k = 0; k < 2; ++k)
        {
            uint other = hairBeside((guide*(uint)HAIR_N + (uint)i)*2u + (uint)k);
            if (other == 0xffffffffu) continue;
            float3 gap = hairRestAt(other) - own; float wide = length(gap);
            if (wide < 1e-4f) continue;
            float3 way = hairTurn(m.headRot1, gap*(1.0f/wide));
            float now = dot(hairPointAt(other) - p[i], way), least = wide*0.5f;
            if (now < least) off = off - way*min((least - now)*0.5f, 0.005f);          // the other one gives way as much
        }
        p[i] = p[i] + off*0.7f;
        p[i] = hairTurn(m.headRot1, hairPress(hairUnturn(m.headRot1, p[i])));
    }
    for (i = 2; i < HAIR_N; ++i)
    {
        float3 d = p[i] - p[i - 1]; float l = length(d);
        p[i] = p[i - 1] + (l > 1e-6f ? d*(seg/l) : float3(0.0f, -seg, 0.0f));
    }
}
#endif
