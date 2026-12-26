// NyVenueMove.cpp - one mover for the twenty venues. Each says what it is made of and
// where it all is at a time (its <name>Moves); here it is only run when the eye is near.
#include "NyVenue.h"
#include "NyVenueKit.h"

namespace pm {
namespace nyven {
Plan ownPlan() {
    Plan p{ NyBlock(), Plan::West };
    p.o = Vec3(); p.r = Vec3(1, 0, 0); p.in = Vec3(0, 0, 1);
    p.w = p.deep = 1;
    return p;
}
Mat4 axesAt(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o) {
    Mat4 m;
    const Vec3* const row[4] = { &x, &y, &z, &o };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i]->x; m.m[i][1] = row[i]->y; m.m[i][2] = row[i]->z; }
    return m;
}
Vec3 lookDir(float turn) { return Vec3(std::sin(turn), 0, -std::cos(turn)); }

void VenueNow::frame(int model, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o) {
    put(model, axesAt(p.dir(x.x, x.y, x.z), p.dir(y.x, y.y, y.z), p.dir(z.x, z.y, z.z), p.at(o.x, o.y, o.z)));
}
void VenueNow::at(int model, float u, float y, float v, float yaw, float size) {
    const float c = std::cos(yaw) * size, s = std::sin(yaw) * size;
    frame(model, Vec3(c, 0, -s), Vec3(0, size, 0), Vec3(s, 0, c), Vec3(u, y, v));
}
void VenueNow::spun(int model, float u, float y, float v, int axis, float a, float yaw, float size) {
    const float c = std::cos(a), s = std::sin(a);
    Vec3 x(1, 0, 0), up(0, 1, 0), z(0, 0, 1);
    if (axis == 0) { up = Vec3(0, c, s); z = Vec3(0, -s, c); }
    else if (axis == 1) { x = Vec3(c, 0, -s); z = Vec3(s, 0, c); }
    else { x = Vec3(c, s, 0); up = Vec3(-s, c, 0); }
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    auto round = [&](const Vec3& q) { return Vec3(q.x * cy + q.z * sy, q.y, q.z * cy - q.x * sy) * size; };
    frame(model, round(x), round(up), round(z), Vec3(u, y, v));
}
int VenueMoves::add(NyPart&& q, float range, bool lit) {
    q.range = range;
    q.clean = true;
    q.lit = lit || !q.glow.idx.empty();
    models.push_back({});
    models.back().part = std::move(q);
    return (int)models.size() - 1;
}
void fanAt(const VenueMoves& m, VenueNow& n, float u, float ceiling, float v, float speed) {
    n.at(m.fanStem, u, ceiling, v);
    n.at(m.fanBlades, u, ceiling, v, speed * n.t + u);
}
void swim(const VenueMoves& m, VenueNow& n, const TankAt& a, int count, float size, uint32_t seed) {
    const Vec3 out = lookDir(a.turn), r(-out.z, 0, out.x);                                  // as Works::stand has them
    const float room = 1.7f * size, wide = a.t.x1 - a.t.x0, high = a.t.y1 - a.t.y0, half = .5f * wide - room;
    for (int i = 0; i < count; ++i) {
        const uint32_t id = seed * 131u + (uint32_t)i;
        const float w = (.10f + .16f * spread(id)) * (size < .1f ? 2.0f : 1.0f) / std::max(1.0f, .6f * wide), ph = TWO_PI * spread(id + 7);
        const float x = .5f * (a.t.x0 + a.t.x1) + half * std::sin(w * n.t + ph), go = std::cos(w * n.t + ph) > 0 ? 1.0f : -1.0f;
        const float edge = std::fabs(std::cos(w * n.t + ph)), turn = go * ease(edge * 5);                  // turns round where it slows down
        const float y =
            a.t.y0 + .14f * high + size + (.72f * high - size) * (.5f + .5f * std::sin(.13f * n.t + 9 * spread(id + 3))) * spread(id + 11);
        const float d = lerpf(.03f + .8f * size, a.t.deep - .8f * size, spread(id + 23)), wag = .16f * std::sin(6 * n.t + ph);
        const Vec3 o = Vec3(a.u, a.y + y, a.v) + r * x + out * d;
        Vec3 z = normalizeSafe(r * (turn + .001f) + out * (.9f * (1 - std::fabs(turn)) + wag), r);
        n.frame(m.fishes[id % 5], cross(kUp, z) * size, kUp * size, z * size, o);
    }
}
void escalate(VenueNow& n, int model, const Escalator& e, float u, float y, float v, float turn, bool up) {
    const float p = frac(.5f * n.t / e.tread), q = up ? p : 1 - p;
    const Vec3 z = lookDir(turn);
    n.frame(model, cross(kUp, z), kUp, z, Vec3(u, y + q * e.high / (float)e.steps, v) + z * (q * e.tread));
}

namespace {
constexpr float kNear = 78.0f;                       // beyond this nothing in them is seen, not even through a door

struct VenueMover final : NyMover {
    VenueMoves m{ models };
    std::vector<Plan> m_plans;
    VenueMover() {
        const Vec3 brass = kBrass;
        {
            NyPart q;
            lathe(q.of(K::Metal), Vec3(), { { 0, -.10f }, { .09f, -.09f }, { .10f, -.01f } }, brass, 11);
            rod(q.of(K::Metal), Vec3(0, -.52f, 0), Vec3(0, -.09f, 0), .018f, .018f, brass, 7);
            lathe(q.of(K::Metal), Vec3(), { { 0, -.72f }, { .06f, -.71f }, { .13f, -.65f }, { .14f, -.56f }, { .05f, -.50f }, { 0, -.50f } },
                  brass * .8f, 13);
            m.fanStem = m.add(std::move(q), 35);
        }
        {
            NyPart q;
            for (int i = 0; i < 4; ++i) {
                const float a = HALF_PI * (float)i;
                const Vec3 d(std::cos(a), 0, std::sin(a)), s(-std::sin(a), 0, std::cos(a)), c(0, -.62f, 0);
                block(q.of(K::Metal), c + d * .20f, d * .10f, kUp * .008f, s * .025f, brass);
                block(q.of(K::Varnished), c + d * .60f, d * .34f, normalize(kUp - s * .22f) * .007f, normalize(s + kUp * .22f) * .075f, kWalnut * 1.8f);
            }
            m.fanBlades = m.add(std::move(q), 35);
        }
        static const Vec3 scale[5] = { { .95f, .32f, .03f }, { .95f, .78f, .10f }, { .12f, .35f, .95f }, { .80f, .80f, .78f }, { .75f, .08f, .10f } };
        for (int i = 0; i < 5; ++i) {                              // one metre long: a body, a tail, fins
            NyPart q;
            Mesh& g = q.glow;
            const Vec3 c = scale[i] * .8f;
            const size_t from = g.verts.size();
            blob(g, Vec3(0, 0, .12f), Vec3(.14f, 0, 0), Vec3(0, .25f, 0), Vec3(0, 0, .40f), c, 6, 8);
            smooth(g, from, .3f);
            for (float s : { -1.0f, 1.0f }) {
                tri(g, Vec3(s, 0, 0), Vec3(0, 0, -.22f), Vec3(0, .24f, -.52f), Vec3(0, -.24f, -.52f), c * 1.1f);
                tri(g, Vec3(s, 0, 0), Vec3(0, .18f, .20f), Vec3(0, .38f, -.08f), Vec3(0, .12f, -.12f), c * .7f);
                ball(g, Vec3(s * .09f, .07f, .40f), Vec3(.03f, .03f, .03f), Vec3(.01f, .01f, .01f), 2, 5);
            }
            m.fishes[i] = m.add(std::move(q), 18, true);
        }
        for (int i = 0; i < kVenues; ++i) {
            m_plans.push_back(venuePlan((NyVenue)i));
            m.venue = (NyVenue)i;
            venueLot((NyVenue)i).moves(m);
        }
    }
    void update(double seconds, float hour, const Vec3& eye) override {
        for (NyModel& k : models) k.at.clear();
        const float t = (float)std::fmod(seconds, 3600.0);
        for (const VenueMoves::Job& j : m.jobs) {
            const Plan& p = m_plans[(size_t)j.venue];
            const Vec3 e = inPlan(p, eye);
            const float du = std::max({ -e.x, e.x - p.w, 0.0f }), dv = std::max({ -e.z, e.z - p.deep, 0.0f });
            if (du * du + dv * dv > kNear * kNear) continue;
            VenueNow now{ models, p, t, hour, e };
            j.run(now);
        }
    }
};
} // namespace
} // namespace nyven

std::unique_ptr<NyMover> makeNyVenue() { return std::make_unique<nyven::VenueMover>(); }
} // namespace pm
