// =============================================================================
//  soft_flesh.cpp - does the flesh lag, stay on the body and come to rest?
//
//    * the same run gives the same swing from 15 to 144 frames a second
//    * nothing runs away, whatever the bones do and however uneven the frames
//    * it comes to rest, and rests exactly where it was modelled
//    * a stout body swings, a dry or tense one hardly does
//    * a landing throws it down first, lying down makes it sag
//    * a teleport, a pause, a car at speed and a broken bone are not blows
//    * the skin never folds over, and the shader has the same table
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\soft_flesh.cpp ^
//         src\anim\SoftFlesh.cpp /Fobuild\tobj\ /Fe:build\soft_flesh.exe
// =============================================================================
#include <cstdio>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "../src/anim/SoftFlesh.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, float got) {
    std::printf("%s  %-66s %.5g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static const int kBones = 26;
using Palette = std::vector<Mat4>;
// Every bone moved as one stiff body: turned about the hips, then carried.
static Palette stiff(const Quat& q, const Vec3& at, float scale = 1) {
    const Vec3 hip(0, .98f, 0);
    return Palette(kBones, matTranslate(hip * -1.0f) * matScale(Vec3(scale, scale, scale)) * matFromQuatPos(q, hip * scale + at));
}
// A run: 2.8 steps a second, the trunk 4.5 cm up and down, rolling and leaning, 4 m/s forward.
static Palette running(float t) {
    const float p = t * TWO_PI * 2.8f;
    return stiff(Quat::rotY(.10f * std::sin(p * .5f)), Vec3(.02f * std::sin(p * .5f), .045f * std::cos(p), 4.0f * t));
}
static bool sound(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

// The most a zone moved after the first second.
static float swing(const FleshBody& b, int zone, float fps, const std::function<Palette(float)>& at, float seconds = 5) {
    SoftFlesh f; float most = 0;
    for (int i = 0; i < (int)(seconds * fps); ++i) {
        const float t = (float)i / fps; const Palette p = at(t);
        f.update(b, p.data(), kBones, 1.0f / fps);
        if (t > 1) most = std::max(most, length(f.offset(zone)));
    }
    return most;
}

int main() {
    const FleshBody stout = fleshBody(figureShape(Figure::Obese), 0), dry = fleshBody(figureShape(Figure::Bodybuilder), 0),
                    plain = fleshBody(FigureShape(), 0), woman = fleshBody(FigureShape(), 1);
    char line[128];

    std::puts("-- running at every frame rate");
    const float at60 = swing(stout, kBelly, 60, running);
    check(at60 > .012f, "a very stout belly swings, m", at60);
    for (float fps : { 15.0f, 20.0f, 30.0f, 38.0f, 90.0f, 144.0f }) {
        const float s = swing(stout, kBelly, fps, running);
        std::snprintf(line, sizeof line, "the same swing at %.0f frames a second, share of 60", fps);
        check(s / at60 > .7f && s / at60 < 1.35f, line, s / at60);
    }
    check(swing(plain, kBelly, 60, running) < .5f * at60, "an ordinary belly less than half of it, m", swing(plain, kBelly, 60, running));
    check(swing(dry, kBelly, 60, running) < .0008f, "a bodybuilder's under a millimetre, m", swing(dry, kBelly, 60, running));
    check(swing(dry, kThighR, 60, running) < .0008f, "and his thigh, m", swing(dry, kThighR, 60, running));
    check(swing(woman, kBreastL, 60, running) > 2 * swing(plain, kBreastL, 60, running), "a woman's breast against a man's, m", swing(woman, kBreastL, 60, running));
    const FleshBody girl = fleshBody(figureShape(Figure::Ordinary), 1, .2f), child = fleshBody(figureShape(Figure::Ordinary), 1, .2f, nullptr, 8), old = fleshBody(figureShape(Figure::Ordinary), 1, .2f, nullptr, 75);
    check(swing(girl, kBreastL, 60, running) > .013f && swing(girl, kBreastL, 60, running) < .030f, "an ordinary woman runs in a T-shirt and a bra, m", swing(girl, kBreastL, 60, running));
    check(swing(fleshBody(figureShape(Figure::Thin), 1, .2f), kBreastL, 60, running) > .006f, "a thin one, m", swing(fleshBody(figureShape(Figure::Thin), 1, .2f), kBreastL, 60, running));
    check(swing(child, kBreastL, 60, running) < .003f, "a girl of eight nothing, m", swing(child, kBreastL, 60, running));
    check(swing(old, kArmL, 60, running) > swing(girl, kArmL, 60, running), "at 75 the arm hangs looser, m", swing(old, kArmL, 60, running));
    const FleshBody dryShe = fleshBody(figureShape(Figure::Bodybuilder), 1, .2f), dryHe = fleshBody(figureShape(Figure::Bodybuilder), 0, .2f);
    check(swing(dryShe, kButtockL, 60, running) > swing(dryHe, kButtockL, 60, running) + .0003f, "a dry woman keeps some on the hips, m", swing(dryShe, kButtockL, 60, running));
    const float strongman = swing(fleshBody(figureShape(Figure::Strongman), 0), kBelly, 60, running), untrained = swing(fleshBody(figureShape(Figure::Stout), 0), kBelly, 60, running);
    check(strongman < .7f * untrained && strongman > .003f, "a strongman has a firm belly, share of a stout one", strongman / untrained);
    check(swing(fleshBody(figureShape(Figure::Obese), 1), kBreastL, 60, running) > 1.05f * swing(fleshBody(figureShape(Figure::Stout), 1), kBreastL, 60, running), "a very stout woman against a stout one, m", swing(fleshBody(figureShape(Figure::Obese), 1), kBreastL, 60, running));
    {
        const FleshPlace& f = fleshPlace(kThighL); const float thick = sq(1.0f - lengthSq(fromZone(f.at, f.radius, Vec3(-.095f, .74f, .125f))));
        check(thick > .4f, "the front of a very thick thigh moves with it, share", thick);
    }
    const float all[kFleshZones] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    FigureShape fit; fit.fat = .5f;
    const float slack = swing(fleshBody(fit, 0), kThighL, 60, running), tense = swing(fleshBody(fit, 0, .25f, all), kThighL, 60, running);
    check(tense < .5f * slack, "a tense thigh against the same one slack", tense / slack);

    std::puts("-- landing, lying, rest");
    for (float fps : { 15.0f, 60.0f, 144.0f }) {
        SoftFlesh f; float low = 0, lateLow = 0, t = 0; Vec3 end; Palette p;
        const int n = (int)(5 * fps);
        for (int i = 0; i < n; ++i) {
            t = (float)i / fps;                                      // falls 0.8 m, then stands
            const float y = std::max(0.0f, .8f - .5f * 9.81f * sq(std::max(0.0f, t - 1)));
            p = stiff(Quat(), Vec3(0, y, 0));
            f.update(stout, p.data(), kBones, 1 / fps);
            if (t > 1.3f && t < 1.7f) low = std::min(low, f.offset(kBelly).y);
            if (t > 4) lateLow = std::max(lateLow, length(f.offset(kBelly)));
        }
        std::snprintf(line, sizeof line, "a landing throws the belly down, %.0f fps, m", fps);
        check(low < -.010f, line, low);
        std::snprintf(line, sizeof line, "2.6 s later it is still, %.0f fps, m", fps);
        check(lateLow < .0002f, line, lateLow);
    }
    {
        SoftFlesh f; const Palette lying = stiff(Quat::axisAngle(Vec3(1, 0, 0), -PI * .5f), Vec3());
        for (int i = 0; i < 300; ++i) f.update(stout, lying.data(), kBones, 1 / 60.0f);
        const Vec3 o = f.offset(kBelly), down = Vec3(0, 0, transformPoint(lying[0], Vec3(0, .98f, 1)).y > transformPoint(lying[0], Vec3(0, .98f, 0)).y ? -1.0f : 1.0f);
        check(dot(o, down) > .0015f, "lying, the belly sags towards the ground, m", dot(o, down));
        check(std::fabs(o.x) < .0005f, "and not sideways, m", o.x);
    }

    std::puts("-- not a blow");
    {
        SoftFlesh f; Palette p = stiff(Quat(), Vec3());
        for (int i = 0; i < 60; ++i) f.update(stout, p.data(), kBones, 1 / 60.0f);
        p = stiff(Quat(), Vec3(120, 3, -40)); f.update(stout, p.data(), kBones, 1 / 60.0f);
        float most = 0;
        for (int i = 0; i < 60; ++i) { f.update(stout, p.data(), kBones, 1 / 60.0f); most = std::max(most, length(f.offset(kBelly))); }
        check(most < 1e-4f, "a teleport, m", most);
        const float before = length(f.offset(kBelly)); f.update(stout, p.data(), kBones, 0); f.update(stout, p.data(), kBones, 3);
        check(length(f.offset(kBelly)) <= before + 1e-4f, "a pause, then a long hitch, m", length(f.offset(kBelly)));
        Palette bad = p; bad[2].m[3][1] = std::numeric_limits<float>::quiet_NaN();
        f.update(stout, bad.data(), kBones, 1 / 60.0f); f.update(stout, p.data(), kBones, 1 / 60.0f);
        check(sound(f.offset(kBelly)), "a bone that is not a number does not stay", f.offset(kBelly).y);
    }
    const float car = swing(stout, kBelly, 60, [](float t) { return stiff(Quat(), Vec3(900, 0, 42.0f * t)); });
    check(car < .001f, "a car at 150 km/h, a kilometre from the middle of the map, m", car);

    {
        const Palette lies = stiff(Quat::rotX(PI * .5f), Vec3());
        const auto hangs = [&](float water, const Palette& p) { SoftFlesh f; for (int i = 0; i < 300; ++i) f.update(stout, p.data(), kBones, 1 / 60.0f, water); return length(f.offset(kBelly)); };
        check(hangs(0, lies) < .006f, "a stout man lies: his belly does not sink into the ground, m", hangs(0, lies));
        check(hangs(1, stiff(Quat::rotX(PI * .3f), Vec3())) < .001f, "nor hangs in the water, m", hangs(1, stiff(Quat::rotX(PI * .3f), Vec3())));
    }

    std::puts("-- torture");
    {
        uint32_t rng = 7; const auto rnd = [&] { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 16777216.0f; };
        SoftFlesh f; bool good = true; float most[kFleshZones] = {}; Vec3 at; Quat q;
        for (int i = 0; i < 200000; ++i) {
            at += Vec3(rnd() - .5f, rnd() - .5f, rnd() - .5f) * .35f;
            q = normalize(Quat::axisAngle(normalize(Vec3(rnd() - .5f, rnd() - .5f, rnd() + .01f)), (rnd() - .5f) * 1.2f) * q);
            const Palette p = stiff(q, at, 1);
            f.update(stout, p.data(), kBones, 1.0f / (15.0f + 129.0f * rnd()));
            for (int z = 0; z < kFleshZones; ++z) { good = good && sound(f.offset(z)); most[z] = std::max(most[z], length(f.offset(z))); }
        }
        check(good, "200000 wild uneven frames, always a number", 1);
        float worst = 0; for (int z = 0; z < kFleshZones; ++z) worst = std::max(worst, most[z] / stout.zone[z].limit);
        check(worst <= 1.0001f, "no zone past its limit, share of it", worst);
    }
    const float small = swing(stout, kBelly, 60, [](float t) { Palette p = running(t); for (Mat4& m : p) m = matScale(Vec3(.7f, .7f, .7f)) * m; return p; });
    check(small * .7f < .034f && small > .01f, "a child's scale: bind metres, not world metres", small);

    std::puts("-- the surface");
    {
        // The jacobian of p + sum of w(p) o stays positive for every sign of every offset: 1 + sum |o.grad w| < 1.
        float worst = 0;
        FleshBody b[2] = { stout, fleshBody(figureShape(Figure::Obese), 1, 0) };
        for (const FleshBody& k : b)
            for (float x = -.27f; x < .28f; x += .012f) for (float y = .5f; y < 1.75f; y += .012f) for (float z = -.22f; z < .26f; z += .012f) {
                float sum = 0;
                for (int i = 0; i < kFleshZones; ++i) {
                    const FleshPlace& f = fleshPlace(i); const Vec3 d = fromZone(f.at, f.radius, Vec3(x, y, z));
                    const float q = lengthSq(d); if (q >= 1) continue;
                    sum += k.zone[i].limit * 4 * (1 - q) * length(zoneSlope(f.at, f.radius, Vec3(x, y, z)));
                }
                worst = std::max(worst, sum);
            }
        check(worst < .95f, "the worst stretch anywhere, 1 is a fold", worst);
    }
    {
        // The middle of the belly of the stoutest new body stands 145 mm before the middle of the zone.
        const FleshPlace& f = fleshPlace(kBelly); const auto share = [&](float y, float z) { return sq(1.0f - lengthSq(fromZone(f.at, f.radius, Vec3(0, y, z)))); };
        check(share(1.08f, .245f) > .6f && share(.94f, .24f) > .6f, "the belly of a very stout body and its lower edge move together", share(.94f, .24f));
    }
    float slip = 0;
    for (int i = 0; i < 1000; ++i) { const Vec3 v((i % 10 - 4.5f) * .0101f, (i / 10 % 10 - 4.5f) * .0101f, (i / 100 - 4.5f) * .0101f); slip = std::max(slip, length(FleshPose::unpack(FleshPose::pack(v)) - v)); }
    check(slip < .0001f, "packed and unpacked, m", slip);
    check(length(FleshPose::unpack(FleshPose::pack(Vec3()))) == 0, "nothing stays nothing", 0);

    std::puts("-- the shader's table");
    {
        std::string s; FILE* f = nullptr;
        if (fopen_s(&f, "shaders/living.hlsli", "rb") == 0 && f) { char buf[4096]; size_t n; while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n); std::fclose(f); }
        float off = s.empty() ? 1.0f : 0.0f;
        for (int part = 0; part < 2; ++part) {
            size_t at = s.find(part ? "kFleshReach[FLESH_ZONES] =" : "kFleshAt[FLESH_ZONES] =");
            for (int z = 0; z < kFleshZones && at != std::string::npos; ++z) {
                at = s.find("float3(", at + 1); float v[3] = {};
                if (at == std::string::npos || sscanf_s(s.c_str() + at, "float3(%f,%f,%f", &v[0], &v[1], &v[2]) != 3) { off = 1; break; }
                off = std::max(off, length(Vec3(v[0], v[1], v[2]) - (part ? fleshPlace(z).radius : fleshPlace(z).at)));
            }
            if (at == std::string::npos) off = 1;
        }
        check(off < 1e-5f, "living.hlsli says the same (run from the repo root), m", off);
    }
    std::printf("\n%s, %d failed\n", g_fail ? "RED" : "GREEN", g_fail);
    return g_fail != 0;
}
