// The mover, the kit the bodies are made with, and how the pieces hang together.
#include "NyAnimals.h"
#include "NyEventThings.h"
#include "NyHarbourKit.h"
#include <map>
#include <tuple>

namespace pm {
using namespace nykit;

int animalLooks(AnimalKind k) {
    static const int n[kAnimalKinds] = { 3, 1, 2, 2, 1, 4, 3, 1, 2 };
    return n[(int)k];
}
const AnimalShape& animalShape(AnimalKind k, int look) {
    static const float sight[kAnimalKinds] = { 90, 170, 60, 90, 700, 110, 75, 40, 65 };
    static const std::vector<AnimalShape> all = [] {
        std::vector<AnimalShape> v;
        for (int i = 0; i < kAnimalKinds; ++i)
            for (int l = 0; l < kAnimalLooks; ++l) { v.push_back(isBird((AnimalKind)i) ? nyanimal::birdShape((AnimalKind)i, l) : nyanimal::beastShape((AnimalKind)i, l)); v.back().sight = sight[i]; }
        return v;
    }();
    return all[(size_t)((int)k * kAnimalLooks + look % kAnimalLooks)];
}

namespace nyanimal {
void smooth(SimpleMeshData& m, size_t from) {
    std::map<std::tuple<int, int, int>, Vec3> sum;
    auto key = [](const Vec3& p) { return std::make_tuple((int)std::lround(p.x * 5000), (int)std::lround(p.y * 5000), (int)std::lround(p.z * 5000)); };
    for (size_t i = from; i < m.verts.size(); ++i) { Vec3& s = sum[key(m.verts[i].pos)]; s = s + m.verts[i].nrm; }
    for (size_t i = from; i < m.verts.size(); ++i) m.verts[i].nrm = normalizeSafe(sum[key(m.verts[i].pos)], m.verts[i].nrm);
}
void loft(SimpleMeshData& m, const std::vector<Ring>& r, int sides) {
    const size_t from = m.verts.size();
    // Rings stand across the line they are strung on, so a neck that rises does not go flat.
    std::vector<std::vector<Vec3>> at(r.size());
    std::vector<Vec3> along(r.size());
    for (size_t i = 0; i < r.size(); ++i) {
        const Vec3 f = normalizeSafe(r[std::min(i + 1, r.size() - 1)].c - r[i ? i - 1 : 0].c, Vec3(0, 0, 1));
        const Vec3 x = normalizeSafe(Vec3(1, 0, 0) - f * f.x, Vec3(1, 0, 0)), y = cross(f, x);      // every line lies near the yz plane
        along[i] = f;
        for (int s = 0; s < sides; ++s) { const float a = TWO_PI * ((float)s + .5f) / (float)sides; at[i].push_back(r[i].c + x * (r[i].rx * std::sin(a)) + y * (r[i].ry * std::cos(a))); }
    }
    auto shade = [&](const Ring& q, int s) { return lerp(q.belly, q.back, smoothstep01(.5f + .62f * std::cos(TWO_PI * ((float)s + .5f) / (float)sides))); };
    auto put = [&](const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& ca, const Vec3& cb, const Vec3& cc) {
        if (length(cross(b - a, c - a)) < 1e-9f) return;
        const size_t v = m.verts.size();
        tri(m, out, a, b, c, ca);
        // tri() may turn the corners round to face outward: find each again by its place.
        for (size_t i = v; i < m.verts.size(); ++i) {
            const Vec3& p = m.verts[i].pos;
            m.verts[i].col = length(p - a) < 1e-6f ? ca : length(p - b) < 1e-6f ? cb : cc;
        }
    };
    for (size_t i = 0; i + 1 < r.size(); ++i)
        for (int s = 0; s < sides; ++s) {
            const int t = (s + 1) % sides;
            const Vec3 &a = at[i][(size_t)s], &b = at[i][(size_t)t], &c = at[i + 1][(size_t)t], &d = at[i + 1][(size_t)s];
            const Vec3 mid = (r[i].c + r[i + 1].c) * .5f;
            put((a + b + c) * (1 / 3.0f) - mid, a, b, c, shade(r[i], s), shade(r[i], t), shade(r[i + 1], t));
            put((a + c + d) * (1 / 3.0f) - mid, a, c, d, shade(r[i], s), shade(r[i + 1], t), shade(r[i + 1], s));
        }
    for (int e = 0; e < 2; ++e) {
        const size_t i = e ? r.size() - 1 : 0;
        for (int s = 0; s < sides; ++s) { const int t = (s + 1) % sides; put(along[i] * (e ? 1.0f : -1.0f), r[i].c, at[i][(size_t)s], at[i][(size_t)t], lerp(r[i].belly, r[i].back, .5f), shade(r[i], s), shade(r[i], t)); }
    }
    smooth(m, from);
}
}

NyAnimals::NyAnimals() {
    for (int k = 0; k < kAnimalKinds; ++k)
        for (int l = 0; l < kAnimalLooks; ++l) {
            for (int& i : m_of[k][l]) i = -1;
            if (l >= animalLooks((AnimalKind)k)) { for (int p = 0; p < kAnimalParts; ++p) m_of[k][l][p] = m_of[k][l % animalLooks((AnimalKind)k)][p]; continue; }
            nyanimal::Pieces pieces((size_t)kAnimalParts);
            if (isBird((AnimalKind)k)) nyanimal::buildBird((AnimalKind)k, l, pieces); else nyanimal::buildBeast((AnimalKind)k, l, pieces);
            for (int p = 0; p < kAnimalParts; ++p) {
                if (pieces[(size_t)p].empty()) continue;
                m_of[k][l][p] = (int)models.size();
                models.push_back({ std::move(pieces[(size_t)p]), {} });
                models.back().part.range = animalShape((AnimalKind)k, l).sight;
            }
        }
    m_things = (int)models.size();
    models.resize(models.size() + (size_t)AnimalThing::Count);
    auto thing = [&](AnimalThing t, float range) -> NyPart& { NyPart& p = models[(size_t)(m_things + (int)t)].part; p.range = range; return p; };
    {
        SimpleMeshData& m = thing(AnimalThing::Crumbs, 30).of(NySkin::Plaster);
        uint32_t rng = 5;
        for (int i = 0; i < 46; ++i) {
            const float a = pick(rng, 0, TWO_PI), r = .62f * std::sqrt(rnd(rng)), s = pick(rng, .006f, .014f);
            block(m, Vec3(r * std::sin(a), s, r * std::cos(a)), heading(a) * s, kUp * s, heading(a + HALF_PI) * s, lerp(Vec3(.52f, .40f, .24f), Vec3(.64f, .58f, .44f), rnd(rng)));
        }
    }
    rod(thing(AnimalThing::Lead, 45).of(NySkin::Plaster), Vec3(), Vec3(0, 0, 1), .5f, .5f, Vec3(.42f, .07f, .06f), 5);
    {
        // Where a rat goes: a gnawed arch at the foot of a wall, facing +z.
        SimpleMeshData& m = thing(AnimalThing::Hole, 45).of(NySkin::Plaster);
        const Vec3 dark(.012f, .011f, .010f), edge(.16f, .13f, .11f);
        for (int layer = 0; layer < 2; ++layer) {
            const float s = layer ? 1.0f : 1.22f, z = layer ? .012f : .006f;
            for (int i = 0; i < 7; ++i) {
                auto at = [&](int k) { const float a = -HALF_PI + PI * (float)k / 7, w = 1 + .10f * std::sin(5.3f * (float)k); return Vec3(.085f * s * w * std::sin(a), .125f * s * w * std::cos(a), z); };
                tri(m, Vec3(0, 0, 1), Vec3(0, 0, z), at(i), at(i + 1), layer ? dark : edge);
            }
        }
    }
    {
        SimpleMeshData& m = thing(AnimalThing::Bowl, 40).of(NySkin::Metal);
        lathe(m, Vec3(), { { .12f, 0 }, { .15f, .055f }, { .135f, .058f }, { .115f, .022f }, { 0, .022f } }, Vec3(.36f, .37f, .39f), 14);
        for (int i = 0; i < 10; ++i) tri(m, kUp, Vec3(0, .040f, 0), heading(TWO_PI * (float)i / 10) * .124f + kUp * .040f, heading(TWO_PI * (float)(i + 1) / 10) * .124f + kUp * .040f, Vec3(.10f, .17f, .20f));
    }
}

Vec3 animalKnee(const Vec3& a, const Vec3& b, float l0, float l1, const Vec3& to) {
    const Vec3 d = b - a;
    const float l = std::max(length(d), 1e-4f), k = l0 / (l0 + l1);
    if (l >= l0 + l1 - 1e-4f) return a + d * k;
    const Vec3 f = d * (1 / l);
    const float x = clampf((l0 * l0 - l1 * l1 + l * l) / (2 * l), -l0, l0), h = std::sqrt(std::max(l0 * l0 - x * x, 0.0f));
    const Vec3 side = normalizeSafe(to - f * dot(to, f), std::fabs(f.y) < .9f ? kUp : Vec3(0, 0, 1));
    return a + f * x + side * h;
}

namespace {
// A length of leg: +z from a to b, never twisting about itself, `s` thick.
Mat4 bone(const Vec3& a, const Vec3& b, const Vec3& right, float s) {
    const Vec3 d = b - a, f = normalizeSafe(d, -kUp), r = normalizeSafe(right - f * dot(right, f), Vec3(1, 0, 0)), u = cross(f, r);
    Mat4 m;
    const Vec3 row[4] = { r * s, u * s, d, a };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
    return m;
}
}

void NyAnimals::add(const AnimalPose& p) {
    const AnimalShape& s = animalShape(p.kind, p.look);
    const int* of = m_of[(int)p.kind][p.look % kAnimalLooks];
    auto put = [&](AnimalPart part, const Mat4& at) { const int i = of[(int)part]; if (i >= 0) models[(size_t)i].at.push_back(at); };
    put(AnimalPart::Body, p.body);
    put(AnimalPart::Head, pose(s.neck + Vec3(0, 0, p.headOut), p.headYaw, p.headPitch, p.headRoll) * p.body);
    put(AnimalPart::Tail, pose(s.tail, p.tailYaw, p.tailPitch) * p.body);
    if (isBird(p.kind)) {
        if (p.spread < .5f) put(AnimalPart::Folded, p.body);
        else
            for (int i = 0; i < 2; ++i) {
                // Lifted on the right is rolled to the left, and the other way about.
                const float side = i ? -1.0f : 1.0f, open = smoothstep01(p.spread * 2 - 1);
                const Mat4 in = pose(Vec3(s.shoulder.x * side, s.shoulder.y, s.shoulder.z), side * (1 - open) * 1.1f, 0, -side * p.wing) * p.body;
                put(i ? AnimalPart::WingInL : AnimalPart::WingInR, in);
                put(i ? AnimalPart::WingOutL : AnimalPart::WingOutR, pose(Vec3(side * s.wingIn, 0, 0), side * (p.sweep + (1 - open) * 1.2f), 0, -side * p.tip) * in);
            }
    }
    if (!p.legs) return;
    const Vec3 right = normalizeSafe(turn(p.body, Vec3(1, 0, 0)), Vec3(1, 0, 0)), ahead = normalizeSafe(turn(p.body, Vec3(0, 0, 1)), Vec3(0, 0, 1));
    const Vec3 flat = normalizeSafe(ahead - p.up * dot(ahead, p.up), ahead);
    Mat4 sole;
    const Vec3 r = cross(p.up, flat), row[3] = { r * p.scale, p.up * p.scale, flat * p.scale };
    for (int i = 0; i < 3; ++i) { sole.m[i][0] = row[i].x; sole.m[i][1] = row[i].y; sole.m[i][2] = row[i].z; }
    const int legs = isBird(p.kind) ? 2 : 4;
    for (int i = 0; i < legs; ++i) {
        const int pair = i >> 1;
        const float side = i & 1 ? -1.0f : 1.0f;
        const Vec3 hip = transformPoint(p.body, Vec3(s.hip[pair].x * side, s.hip[pair].y, s.hip[pair].z)), ankle = p.foot[i] + p.up * (s.ankle * p.scale);
        // Elbows and hocks point back, a bird's too.
        const Vec3 knee = animalKnee(hip, ankle, s.thigh[pair] * p.scale, s.shank[pair] * p.scale, flat * -1.0f + p.up * .15f);
        put(pair ? AnimalPart::HindThigh : AnimalPart::Thigh, bone(hip, knee, right, p.scale));
        put(pair ? AnimalPart::HindShank : AnimalPart::Shank, bone(knee, ankle, right, p.scale));
        Mat4 f = sole;
        f.m[3][0] = p.foot[i].x; f.m[3][1] = p.foot[i].y; f.m[3][2] = p.foot[i].z;
        put(AnimalPart::Foot, f);
    }
}

} // namespace pm
