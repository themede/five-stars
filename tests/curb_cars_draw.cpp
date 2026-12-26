// What CurbCarsRender and CurbCarStock really send to the card, without a card: the renderer's
// handful of functions they call are written here, count, and hand the meshes to the photographer.
// And whether each of the cars drives: the physics of the game with the sheet of CurbCarsRoad.
//   arguments: none, or a picture: "street", "walk", "things", "far"
#include "ny_cars_view.cpp"
#include "../src/game/CurbCarsRender.h"
#include "../src/game/CurbCarsRoad.h"
#include "../src/world/NyDetail.h"
#include <chrono>
#include <map>
#include <memory>
#include <string>
using namespace pm;

// ================================ the card ===================================
namespace {
struct Sent { SimpleMeshData mesh; };
std::map<const void*, std::unique_ptr<Sent>> g_card;
size_t g_number = 0, g_tris = 0, g_bytes = 0;
int g_draws = 0, g_bad = 0;
bool g_photo = false;
std::vector<carview::Item> g_items;
float g_emissive = 0;
}
namespace pm {
void GpuMesh::release() { if (vb) g_card.erase(vb); vb = ib = nullptr; indexCount = 0; }
GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& i) {
    auto s = std::make_unique<Sent>();
    s->mesh.verts = v; s->mesh.idx = i;
    g_bytes += v.size() * sizeof(SimpleVertex) + i.size() * 4;
    GpuMesh m;
    m.vb = reinterpret_cast<gpu::DeviceBuffer*>(++g_number * 16);
    m.ib = m.vb;
    m.indexCount = (uint32_t)i.size();
    g_card[m.vb] = std::move(s);
    return m;
}
void Renderer::beginDepthPrepass() { m_prepassActive = true; }
void Renderer::endDepthPrepass() { m_prepassActive = false; }
void Renderer::setFrameConstants(const FrameConstants& f) { m_passViewProj = f.viewProj; }
void Renderer::drawStatic(const GpuMesh& m, const Mat4& at, const Vec3& tint, bool depth, float) {
    const auto k = g_card.find(m.vb);
    if (k == g_card.end()) { ++g_bad; return; }
    ++g_draws;
    g_tris += k->second->mesh.idx.size() / 3;
    if (depth || !g_photo) return;
    g_items.push_back({ &k->second->mesh, at, tint, m_material.emissive > 0 ? carview::Lit : m_material.metallic > .5f ? carview::Gloss : m_material.clearCoat ? carview::Paint : carview::Trim });
}
void Renderer::queueGlass(const GpuMesh& m, const Mat4& at) {
    const auto k = g_card.find(m.vb);
    if (k == g_card.end()) { ++g_bad; return; }
    ++g_draws;
    g_tris += k->second->mesh.idx.size() / 3;
    if (g_photo) g_items.push_back({ &k->second->mesh, at, Vec3(1, 1, 1), carview::Glass });
}
} // namespace pm

static int g_checks = 0, g_failed = 0;
static void check(bool ok, const std::string& what, double got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-86s %.3f\n", ok ? "ok  " : "FAIL", what.c_str(), got);
}

struct Stage {
    RoadNet net;
    NewYork city;
    CurbCars curb;
    CurbCarStock stock;
    CurbCarsRender render;
    alignas(16) unsigned char room[sizeof(Renderer)] = {};       // never started: only what is written above is called
    Renderer& gfx = *reinterpret_cast<Renderer*>(room);
    CurbFeed feed;
    float fov = 55;
    double renderMost = 0;

    Stage() {
        NewYork::layRoads(net);
        city.build(net);
        curb.survey(city, net);
        stock.create();
        render.create(stock);
        feed.day = 3; feed.hour = 12.5f;
    }
    ~Stage() { render.release(); stock.release(); }
    void look(const Vec3& eye, const Vec3& to) { feed.eye = eye; feed.look = normalize(to - eye); feed.player = eye - Vec3(0, 1.6f, 0); }
    void frame(float dt) {
        curb.update(feed, dt);
        render.update(gfx, curb, feed.eye, dt);
        renderMost = std::max(renderMost, render.stats().microseconds);
    }
    void settle() { for (int i = 0; i < 4000 && (i < 60 || stock.ready() < kNyCars * kNyCarLods * kNyCarLooks || i % 200); ++i) { frame(0); std::this_thread::sleep_for(std::chrono::milliseconds(1)); } }
    void view(const Mat4& m) { FrameConstants f; f.viewProj = m; gfx.setFrameConstants(f); }
    Mat4 camera() const { return matLookAtLH(feed.eye, feed.eye + feed.look, Vec3(0, 1, 0)) * matPerspectiveLH(fov * DEG2RAD, 16 / 9.0f, .1f, 900); }
};

// A side street with cars on both sides, seen from the pavement.
static const CurbPlace& stand(Stage& s) {
    const CurbPlace* best = nullptr;
    float score = 1e9f;
    for (const CurbPlace& p : s.curb.places()) {
        const float d = lengthXZ(p.at - Vec3(60, 0, -160)) + (p.side > 0 ? 0 : 40);
        if (d < score) { score = d; best = &p; }
    }
    const RoadLink& L = s.net.link(best->link);
    const Vec3 eye = best->at + L.right * ((float)best->side * 3) + Vec3(0, 1.65f, 0);
    s.look(eye, eye + L.dir * (float)best->side - L.right * ((float)best->side * .35f) - Vec3(0, .08f, 0));
    return *best;
}

static void counting(Stage& s) {
    stand(s);
    s.settle();
    check(s.stock.ready() == kNyCars * kNyCarLods * kNyCarLooks, "models on the card", s.stock.ready());
    CurbCarsPlan plan;
    plan.make(s.curb, s.feed.eye);
    int kinds[5] = {};
    for (const CurbItem& i : plan.items()) ++kinds[(int)i.show];
    std::printf("noon on a side street: %d cars by themselves, %d not like the others, %d rows, %d far rows, %d squares\n", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4]);
    // As the frame goes: three cascades, prepass, scene. A cascade is a box round the eye.
    const float reach[3] = { 14, 40, 110 };
    int shadow = 0;
    const Vec3 sun = normalize(Vec3(.45f, .72f, .52f));
    for (float r : reach) {
        const Vec3 mid = s.feed.eye + s.feed.look * (.8f * r);
        s.view(matLookAtLH(mid + sun * 150, mid, Vec3(0, 1, 0)) * matOrthoLH(2 * r, 2 * r, 1, 400));
        const int was = g_draws;
        s.render.draw(s.gfx, s.curb, true);
        shadow += g_draws - was;
    }
    s.view(s.camera());
    s.gfx.beginDepthPrepass();
    int was = g_draws;
    s.render.draw(s.gfx, s.curb, true);
    const int pre = g_draws - was;
    s.gfx.endDepthPrepass();
    was = g_draws;
    size_t tris = g_tris;
    s.render.draw(s.gfx, s.curb, false);
    const int scene = g_draws - was;
    std::printf("draw calls: %d in the picture (%zu triangles), %d before it for depth, %d in three shadow maps\n", scene, g_tris - tris, pre, shadow);
    check(scene > 15 && scene < 110, "draws in the picture at noon on a side street", scene);
    check(pre <= scene, "before it", pre);
    check(shadow < 110, "in the shadows", shadow);
    float p[6][4];
    CurbCarsPlan::planes(s.camera(), p);
    int told = 0;
    for (const CurbItem& i : plan.items()) if (CurbCarsPlan::sees(p, i.lo, i.hi)) told += CurbCarsPlan::draws(s.curb, i, CurbPass::Scene);
    check(std::abs(told - scene) <= 6, "the plan's own count comes to the same", told - scene);
    // Turned right round: the worst way to look.
    int most = 0;
    const Vec3 keep = s.feed.look;
    for (int k = 0; k < 16; ++k) {
        const float a = TWO_PI * (float)k / 16;
        s.feed.look = Vec3(std::sin(a), -.05f, std::cos(a));
        s.view(s.camera());
        was = g_draws;
        s.render.draw(s.gfx, s.curb, false);
        most = std::max(most, g_draws - was);
    }
    s.feed.look = keep;
    check(most < 130, "whichever way one looks, at most", most);
    check(g_bad == 0, "every mesh drawn is on the card", g_bad);
}

// Along the street for two minutes, at a run: how often it stutters, whether anything is lost on the way.
static void walking(Stage& s) {
    const CurbPlace& p = stand(s);
    const RoadLink& L = s.net.link(p.link);
    const Vec3 from = s.feed.eye;
    double sum = 0, most = 0, draw = 0;
    int slow = 0, frames = 0, gone = 0;
    for (int i = 0; i < 3600; ++i) {
        const float t = (float)i / 30.0f, along = 90 * std::sin(t * .07f);
        s.feed.eye = from + L.dir * along;
        s.frame(1 / 30.0f);
        s.net.updateSignals(1 / 30.0f);
        const double us = s.render.stats().microseconds + s.curb.stats().microseconds;
        sum += us; most = std::max(most, us); slow += us > 300; ++frames;
        s.view(s.camera());
        const auto t0 = std::chrono::steady_clock::now();
        const int was = g_draws;
        s.render.draw(s.gfx, s.curb, false);
        gone += g_draws - was < 5;
        draw += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
        if (i % 4 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    std::printf("at a run: both updates %.0f us a frame, the dearest %.0f, %d of %d over 300; one pass %.0f us (with this test's own books); %zu meshes on the card\n",
                sum / frames, most, slow, frames, draw / frames, g_card.size());
    check(sum / frames < 200, "microseconds of both updates in a frame", sum / frames);
    check(gone == 0, "frames with no cars in them", gone);
    check(g_bad == 0, "nothing drawn after it was thrown away", g_bad);
}

// =============================== the physics =================================
static void driving() {
    std::printf("each of them driven: standing height, seconds to 50 km/h, top gear used, metres from 50 to a stop\n");
    for (int k = 0; k < kNyCars; ++k) {
        const NyCarId id = (NyCarId)k;
        const NyCarInfo& f = nyCarInfo(id);
        const CarSetup set = curbSetup(id);
        Vehicle car;
        car.init(set.pt, set.ch, true);
        car.place(Vec3(0, 0, 0), 0);
        const float dt = 1 / 120.0f;
        CarInput in;
        for (int i = 0; i < 240; ++i) { in = CarInput(); in.brake = 1; car.update(dt, in); }
        const float up = car.position().y - set.ch.cgHeight;
        float t = 0, stop = 0;
        for (; t < 40 && car.speedKmh() < 50; t += dt) {
            in = CarInput(); in.throttle = 1;
            if (car.pt().gear() < 1) in.shiftUp = true;
            else if (!car.pt().spec().gearbox.automatic && car.pt().engine().rpm() > .88f * car.pt().spec().engine.redlineRpm && car.pt().gear() < car.pt().gearCount()) in.shiftUp = true;
            car.update(dt, in);
        }
        const int gear = car.pt().gear();
        const float z = car.position().z;
        for (float b = 0; b < 12 && car.speedKmh() > 1; b += dt) { in = CarInput(); in.brake = 1; car.update(dt, in); }
        stop = std::fabs(car.position().z - z);
        const NyCarModel m = makeNyCar(id, 0, 0);
        const Vec3 o = curbOrigin(id);
        const bool seat = m.seat.x < -.15f && m.seat.y > .2f && m.seat.y < f.belt + .1f && m.rim.z > m.seat.z + .2f && m.rim.z < m.seat.z + 1.0f && m.rim.y > m.seat.y;
        const bool ok = std::fabs(up) < .09f && t > 2.5f && t < 25 && stop > 7 && stop < 26 && std::fabs(o.z) < .45f && seat && std::isfinite(z);
        ++g_checks;
        if (!ok) ++g_failed;
        std::printf("  %s  %-11s %+.3f m  %5.1f s  gear %d  %5.1f m   as %s, origin %.2f %.2f, seat %.2f %.2f %.2f, wheel %.2f %.2f %.2f\n", ok ? "ok  " : "FAIL", f.name, up, t, gear, stop, carName(curbKind(id)), o.y, o.z, m.seat.x, m.seat.y, m.seat.z, m.rim.x, m.rim.y, m.rim.z);
    }
    // What the traffic would be made of.
    int by[24][kNyCars] = {}, cabs[24] = {}, kinds = 0, all[kNyCars] = {};
    for (int h = 0; h < 24; ++h) for (uint32_t i = 0; i < 2000; ++i) { const int m = (int)curbRoadCar(i * 77u + 5u, (float)h).model; ++by[h][m]; ++all[m]; cabs[h] += m == (int)NyCarId::Fareway; }
    int cars = 0;
    for (int i = 0; i < kNyCars; ++i) if (nyCarInfo((NyCarId)i).common > 0) { ++cars; kinds += all[i] > 0; }
    check(kinds == cars, "every model is met on the road some time", kinds);
    check(cabs[13] > 350 && cabs[13] < 650 && cabs[1] > cabs[13], "cabs of two thousand at one in the afternoon", cabs[13]);
    CurbRoadCar c;
    CurbRoadState s;
    s.pos = Vec3(3, curbChassis(c.model).cgHeight, 4); s.night = 1; s.brakeLight = 1; s.blinker = -1; s.clock = .1f;
    const CurbPose p = curbRoadPose(c, s);
    check(std::fabs(p.pos.y) < 1e-4f && p.lit == ((1 << (int)NyCarLamp::Head) | (1 << (int)NyCarLamp::Tail) | (1 << (int)NyCarLamp::Stop) | (1 << (int)NyCarLamp::TurnLeft)), "one of the traffic at night, braking, about to turn left: lamps", p.lit);
    Vec3 ahead;
    const Vec3 lamp = curbHeadlight(c, s, ahead);
    check(lamp.z > s.pos.z + 2 && lamp.y > .4f && lamp.y < .9f && ahead.y < -.1f, "its light starts at its lamps", lamp.y);
}

// ================================ pictures ===================================
static void photograph(Stage& s, const char* file, bool street) {
    g_items.clear();
    static SimpleMeshData walls;
    walls = SimpleMeshData();
    if (street) {
        const RoadLink& L = s.net.link(s.net.nearestLink(s.feed.eye, 8));
        const Vec3 mid = s.net.node(L.a).pos;
        const float w = L.halfWidth();
        for (float e : { -1.0f, 1.0f }) {
            auto at = [&](float along, float o, float y) { return mid + L.dir * along + L.right * (e * o) + Vec3(0, y, 0); };
            nymesh::facing(walls, Vec3(0, 1, 0), at(0, w, .13f), at(L.length, w, .13f), at(L.length, w + 4.4f, .13f), at(0, w + 4.4f, .13f), Vec3(.40f, .39f, .37f));
            nymesh::facing(walls, L.right * -e, at(0, w, 0), at(L.length, w, 0), at(L.length, w, .13f), at(0, w, .13f), Vec3(.45f, .45f, .43f));
            for (int k = 0; k < 20; ++k) {
                const float a = 6 + (L.length - 12) * (float)k / 20, b = 6 + (L.length - 12) * (float)(k + 1) / 20, h = 11 + (float)((k * 7 + (e > 0)) % 5);
                nymesh::facing(walls, L.right * -e, at(a, w + 4.4f, 0), at(b, w + 4.4f, 0), at(b, w + 4.4f, h), at(a, w + 4.4f, h), k % 3 ? Vec3(.20f, .10f, .07f) : Vec3(.26f, .22f, .17f));
                for (float y = 1.4f; y < h - 2; y += 3) for (float q : { .28f, .72f }) nymesh::facing(walls, L.right * -e, at(lerpf(a, b, q) - .45f, w + 4.37f, y), at(lerpf(a, b, q) + .45f, w + 4.37f, y), at(lerpf(a, b, q) + .45f, w + 4.37f, y + 1.7f), at(lerpf(a, b, q) - .45f, w + 4.37f, y + 1.7f), Vec3(.05f, .06f, .07f));
            }
        }
        g_items.push_back({ &walls, Mat4::identity(), Vec3(1, 1, 1), carview::Street });
    }
    g_photo = true;
    s.view(s.camera());
    s.render.draw(s.gfx, s.curb, false);
    g_photo = false;
    std::vector<carview::Shade> shades;
    for (int c : s.curb.awake()) for (int gi : s.curb.cells()[(size_t)c].groups) for (int i = s.curb.groups()[(size_t)gi].first; i < s.curb.groups()[(size_t)gi].first + s.curb.groups()[(size_t)gi].count; ++i) {
        const CurbCar k = s.curb.carAt(i);
        if (!k.here || lengthXZ(s.curb.places()[(size_t)i].at - s.feed.eye) > 70) continue;
        const CurbPose p = s.curb.pose(i, k);
        shades.push_back({ p.pos, .5f * nyCarInfo(p.model).len, .5f * nyCarInfo(p.model).wide, Vec3(std::sin(p.yaw), 0, std::cos(p.yaw)) });
    }
    for (const CurbPose& p : s.curb.loose()) shades.push_back({ p.pos, .5f * nyCarInfo(p.model).len, .5f * nyCarInfo(p.model).wide, Vec3(std::sin(p.yaw), 0, std::cos(p.yaw)) });
    carview::Canvas c(1600, 900);
    carview::shoot(c, 0, 0, 1600, 900, g_items, shades, s.feed.eye, s.feed.eye + s.feed.look, s.fov);
    c.save(file);
    std::printf("%s: eye %.1f %.2f %.1f, target %.1f %.2f %.1f\n", file, s.feed.eye.x, s.feed.eye.y, s.feed.eye.z, s.feed.eye.x + 10 * s.feed.look.x, s.feed.eye.y + 10 * s.feed.look.y, s.feed.eye.z + 10 * s.feed.look.z);
}
static void streets(Stage& s, const std::string& what) {
    const CurbPlace& p = stand(s);
    const RoadLink& L = s.net.link(p.link);
    const Vec3 dir = L.dir * (float)p.side, in = L.right * -(float)p.side;
    s.settle();
    if (what == "street") {
        photograph(s, "draw_pavement.bmp", true);
        const Vec3 mid = p.at + in * (L.halfWidth() - 1) + dir * 4;
        s.look(mid + Vec3(0, 2.6f, 0), mid + dir * 18 + Vec3(0, .6f, 0));
        s.settle();
        photograph(s, "draw_middle.bmp", true);
        s.look(mid + Vec3(0, 9, 0) - dir * 8, mid + dir * 22);
        s.settle();
        photograph(s, "draw_above.bmp", true);
    }
    if (what == "walk") {                                // somebody drives off: four moments
        const Vec3 keep = s.feed.eye;
        for (int i = 0, n = 0; i < 30 * 400 && n < 4; ++i) {
            s.frame(1 / 30.0f);
            s.net.updateSignals(1 / 30.0f);
            if (i % 6 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            for (const CurbPose& m : s.curb.loose()) {
                if (!m.moving || lengthXZ(m.pos - keep) > 40) continue;
                static int last = -100;
                if (i - last < 45) continue;
                last = i;
                s.look(m.pos + Vec3(0, 2.4f, 0) + in * 2.0f + dir * 9.0f, m.pos + Vec3(0, .6f, 0));
                for (int k = 0; k < 40; ++k) { s.frame(0); std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
                photograph(s, ("draw_drive" + std::to_string(n++) + ".bmp").c_str(), true);
                break;
            }
        }
    }
    if (what == "things") {                              // a warden's work, a boot, broken glass, lamps
        int at = -1;
        float best = 1e9f;
        for (int i = 0; i < (int)s.curb.places().size(); ++i) {
            const CurbCar c = s.curb.carAt(i);
            const float d = lengthXZ(s.curb.places()[(size_t)i].at - s.feed.eye);
            if (c.here && c.model == NyCarId::Civility && d < best && d < 150) { best = d; at = i; }
        }
        const CurbPose q = s.curb.pose(at, s.curb.carAt(at));
        g_items.clear();
        const float ahead[4] = { 0, 6.5f, 13, 19.5f };
        g_photo = true;
        s.view(s.camera());
        for (int k = 0; k < 4; ++k) {
            CurbPose c = q;
            c.pos = Vec3(ahead[k] * .5f, 0, 0); c.yaw = .6f; c.merged = false;
            if (k == 0) { c.ticket = true; c.clamp = 1; }
            if (k == 1) { c.broken = 5; c.flat = 2; c.roll = -.03f; }
            if (k == 2) c.lit = 1 << (int)NyCarLamp::Head | 1 << (int)NyCarLamp::TurnRight;
            if (k == 3) { c.lit = 1 << (int)NyCarLamp::Tail | 1 << (int)NyCarLamp::Stop | 1 << (int)NyCarLamp::TurnLeft; c.yaw += PI; c.moving = true; c.steer = .5f; }
            s.stock.draw(s.gfx, c, 0, 5, CurbPass::Scene);
        }
        g_photo = false;
        carview::Canvas c(1700, 600);
        carview::shoot(c, 0, 0, 1700, 600, g_items, {}, Vec3(5.6f, 2.0f, 9.5f), Vec3(4.9f, .6f, 0), 38);
        c.save("draw_things.bmp");
        carview::Canvas close(1200, 700);
        carview::shoot(close, 0, 0, 1200, 700, g_items, {}, Vec3(2.9f, 1.55f, 2.6f), Vec3(.9f, .55f, .7f), 50);
        close.save("draw_boot.bmp");
    }
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    if (what.empty()) driving();
    auto own = std::make_unique<Stage>();
    if (!what.empty()) { streets(*own, what); return 0; }
    counting(*own);
    walking(*own);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
