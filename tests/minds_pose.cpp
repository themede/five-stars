// minds_pose.cpp - are the bodies of the minds whole? And pictures of them, to be looked at.
//   bash build_ny/minds/b.sh minds_pose            the checks
//   bash build_ny/minds/b.sh minds_pose sheets     ... and build_ny/minds/pose_N.bmp
#include "minds_draw.h"
#include <cstdio>
#include <cstring>
using namespace pm;

namespace {
int g_checks = 0, g_failed = 0;
void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %-5s %-58s %s\n", ok ? "ok" : "FAIL", what, got.c_str());
}
template <class... A> std::string fmt(const char* f, A... a) { char b[200]; std::snprintf(b, sizeof(b), f, a...); return b; }

struct Flat : FolkFeet::Floor { float under(float, float, float) const override { return 0.0f; } };

MindBody body(uint32_t key, const Vec3& pos, float yaw, MindGesture g = MindGesture::None) {
    MindBody b;
    b.key = key; b.seed = key * 7919u; b.pos = pos; b.yaw = yaw; b.gesture = g; b.walks = g == MindGesture::None; b.away = 4.0f; b.since = 2.0f;
    return b;
}
// One or two people at something, left at it for `secs`.
struct Scene {
    std::vector<MindBody> who;
    std::vector<MindFigure> figure;
    std::vector<FolkPose> pose;
    std::vector<Mat4> place;
    std::vector<MindDog> dog;
    void run(float secs, float since0 = 0.0f, float fps = 60.0f) {
        figure.assign(who.size(), MindFigure()); pose.resize(who.size()); place.resize(who.size()); dog.assign(who.size(), MindDog());
        Flat flat;
        const float dt = 1.0f / fps;
        for (int k = 0; k <= (int)(secs * fps); ++k)
            for (size_t i = 0; i < who.size(); ++i) {
                MindBody& b = who[i];
                b.since = since0 + (float)k * dt;
                b.pos += b.vel * dt; b.speed = lengthXZ(b.vel);
                figure[i].step(dt, b, flat);
                if (b.dog) dog[i].step(dt, b.seed, 50.0f + (float)k * dt, b);
                MindMate m;
                for (const MindBody& o : who) if (o.key == b.mate) { m.on = true; m.pos = o.pos; m.yaw = o.yaw; m.scale = o.scale; }
                figure[i].pose(b, m, 50.0f + (float)k * dt, pose[i], place[i]);
            }
    }
    Vec3 palm(size_t i, int side) const { return transformPoint(place[i], folkPalm(pose[i], side)); }
};
Scene two(MindGesture g, float apart, float sa = 1.0f, float sb = 1.0f, bool beside = false) {
    Scene s;
    s.who = { body(11, Vec3(-0.5f * apart, 0, 0), beside ? 0.0f : HALF_PI, g), body(12, Vec3(0.5f * apart, 0, 0), beside ? 0.0f : -HALF_PI, g) };
    s.who[0].mate = 12; s.who[1].mate = 11; s.who[0].scale = sa; s.who[1].scale = sb; s.who[1].part = 1;
    for (int i = 0; i < 2; ++i) { s.who[(size_t)i].pair = 5; s.who[(size_t)i].looks = !beside; s.who[(size_t)i].look = s.who[(size_t)(1 - i)].pos + Vec3(0, 1.6f, 0); }
    return s;
}
bool whole(const FolkPose& p) {
    const HumanRig& r = folkRig();
    for (int b = 1; b < (int)r.skel.bones.size() && b < (int)p.pose.worldPos.size(); ++b) {
        const int up = r.skel.bones[(size_t)b].parent;
        if (up < 0) continue;
        const Vec3 d = p.pose.worldPos[(size_t)b];
        if (!(length(d) < 5.0f)) return false;
    }
    return true;
}
} // namespace

int main(int argc, char**) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const HumanRig& r = folkRig();
    {   // Every gesture, many people, many moments: nothing breaks, no limb is pulled longer.
        int bad = 0, under = 0, n = 0;
        float worst = 0.0f;
        for (int g = 0; g < (int)MindGesture::Count; ++g) for (uint32_t k = 1; k < 9; ++k) {
            Scene s = two((MindGesture)g, g == (int)MindGesture::Hug ? 0.44f : 0.8f, 0.92f + 0.02f * (float)k, 1.0f);
            s.who[0].key = k * 31u; s.who[0].seed = k * 977u; s.who[1].mate = k * 31u; s.who[0].carry = (FolkCarry)(k % (uint32_t)FolkCarry::Count);
            if (g == (int)MindGesture::Run) s.who[0].vel = s.who[1].vel = Vec3();
            s.run(0.4f + 0.7f * (float)k);
            for (const FolkPose& p : s.pose) {
                ++n;
                bad += !whole(p);
                for (int i = 0; i < 2; ++i) {
                    const float arm = length(p.pose.worldPos[(size_t)r.lowerarm[i]] - p.pose.worldPos[(size_t)r.upperarm[i]]) + length(p.pose.worldPos[(size_t)r.hand[i]] - p.pose.worldPos[(size_t)r.lowerarm[i]]);
                    const float leg = length(p.pose.worldPos[(size_t)r.calf[i]] - p.pose.worldPos[(size_t)r.thigh[i]]) + length(p.pose.worldPos[(size_t)r.foot[i]] - p.pose.worldPos[(size_t)r.calf[i]]);
                    worst = std::max({ worst, std::fabs(arm - r.upperArmLen - r.forearmLen), std::fabs(leg - r.thighLen - r.calfLen) });
                    under += p.pose.worldPos[(size_t)r.foot[i]].y < 0.04f;
                }
            }
        }
        check(!bad, "bodies are whole in every gesture", fmt("%d of %d are not", bad, n));
        check(worst < 0.012f, "arms and legs are as long as they are", fmt("off by %.4f", worst));
        check(!under, "no ankle is in the ground", fmt("%d", under));
    }
    {   // Hands that shake are at one place.
        float gap = 0.0f;
        for (float sa : { 0.90f, 1.0f, 1.05f }) for (float d : { 0.70f, 0.76f, 0.82f }) { Scene s = two(MindGesture::Shake, d, sa, 1.0f); s.run(1.5f); gap = std::max(gap, length(s.palm(0, 1) - s.palm(1, 1))); }
        check(gap < 0.07f, "two who shake hands have them together", fmt("%.3f m apart at the most", gap));
    }
    {   // A child's hand in its mother's, standing and walking.
        float gap = 0.0f;
        for (float child : { 0.62f, 0.70f, 0.80f, 1.0f }) for (float v : { 0.0f, 1.0f }) {
            Scene s = two(MindGesture::HoldHand, child < 0.9f ? 0.46f : 0.56f, 0.95f, child, true);
            for (MindBody& b : s.who) { b.walks = true; b.vel = Vec3(0, 0, v); }
            s.run(3.0f);
            gap = std::max(gap, length(s.palm(0, 1) - s.palm(1, 0)));
        }
        check(gap < 0.09f, "two hand in hand have them together", fmt("%.3f m apart at the most", gap));
    }
    {   // A run: what is on the ground stays there, and both feet leave it.
        Scene s;
        s.who = { body(21, Vec3(), 0.0f, MindGesture::Run) };
        s.who[0].walks = true; s.who[0].vel = Vec3(0, 0, 2.9f);
        s.run(1.0f);
        float slip = 0.0f; int air = 0, n = 0;
        Vec3 was[2]; bool had[2] = { false, false };
        MindBody& b = s.who[0];
        Flat flat;
        for (int k = 0; k < 240; ++k) {
            b.pos += b.vel / 120.0f; b.speed = 2.9f;
            s.figure[0].step(1.0f / 120.0f, b, flat);
            s.figure[0].pose(b, MindMate(), 60.0f + (float)k / 120.0f, s.pose[0], s.place[0]);
            int on = 0;
            for (int i = 0; i < 2; ++i) {
                const Vec3 a = transformPoint(s.place[0], s.pose[0].joint(r.foot[i]));
                const Quat q = s.pose[0].pose.worldRot[(size_t)r.foot[i]];
                const bool down = a.y < (r.ankleHeight + 0.004f) && rotate(q, Vec3(0, 0, 1)).y > -0.05f;
                if (down && had[i]) slip = std::max(slip, lengthXZ(a - was[i]) * 120.0f);
                had[i] = down; was[i] = a; on += down;
            }
            air += !on; ++n;
        }
        check(slip < 0.35f, "a runner's foot stays where it comes down", fmt("%.2f m/s at the most", slip));
        check(air > n / 6 && air < n * 4 / 5, "a runner leaves the ground", fmt("%d of %d pictures", air, n));
    }
    {   // From one thing to the next without a jump.
        const MindGesture list[] = { MindGesture::None, MindGesture::Wave, MindGesture::Shake, MindGesture::Point, MindGesture::Crouch, MindGesture::None, MindGesture::Smoke, MindGesture::HandsUp, MindGesture::Duck, MindGesture::None, MindGesture::Tip, MindGesture::Hail, MindGesture::Bend };
        MindFigure f; FolkPose p; Mat4 at;
        Flat flat;
        float most = 0.0f; Vec3 last[2]; bool first = true;
        float t = 10.0f;
        for (MindGesture g : list) for (int k = 0; k < 90; ++k) {
            MindBody b = body(31, Vec3(), 0.0f, g);
            b.since = (float)k / 60.0f; b.looks = k > 30; b.look = Vec3(3, 1.6f, 2);
            t += 1.0f / 60.0f;
            f.step(1.0f / 60.0f, b, flat); f.pose(b, MindMate(), t, p, at);
            for (int i = 0; i < 2; ++i) { const Vec3 h = p.joint(r.hand[i]); if (!first) most = std::max(most, length(h - last[i]) * 60.0f); last[i] = h; }
            first = false;
        }
        check(most < 6.5f, "hands do not jump", fmt("%.1f m/s at the most", most));
    }
    {   // A dog keeps its lead slack and its paws on the ground.
        Scene s;
        s.who = { body(41, Vec3(), 0.0f, MindGesture::Lead) };
        s.who[0].dog = true; s.who[0].walks = true; s.who[0].vel = Vec3(0, 0, 1.25f);
        s.run(2.0f);
        MindBody& b = s.who[0];
        float far_ = 0.0f, slip = 0.0f; Vec3 was[4]; bool had[4] = {};
        for (int k = 0; k < 60 * 120; ++k) {
            const float t = 70.0f + (float)k / 60.0f;
            const bool stop = std::fmod(t, 20.0f) > 13.0f;
            b.vel = Vec3(0, 0, stop ? 0.0f : 1.25f); b.speed = lengthXZ(b.vel); b.pos += b.vel / 60.0f;
            s.dog[0].step(1.0f / 60.0f, b.seed, t, b);
            far_ = std::max(far_, lengthXZ(s.dog[0].pos - b.pos));
            AnimalPose p; s.dog[0].pose(t, p);
            for (int i = 0; i < 4; ++i) { const bool down = p.foot[i].y < 0.001f; if (down && had[i] && s.dog[0].speed > 0.9f) slip = std::max(slip, lengthXZ(p.foot[i] - was[i]) * 60.0f); had[i] = down; was[i] = p.foot[i]; }
        }
        check(far_ < 2.0f, "a dog goes no further than its lead", fmt("%.2f m", far_));
        check(slip < 1.3f, "its paws hold the ground, but for turning", fmt("%.2f m/s at the most", slip));
    }
    std::printf("minds_pose: %d checks, %d failed\n", g_checks, g_failed);
    if (argc < 2) return g_failed;

    // ---- pictures ----
    Townsfolk town;
    town.build(folkRig());
    MindsThings things;
    FolkProps props;
    NyAnimals beasts;
    MindsStage stage;
    auto look = [&](uint32_t seed, int sex, bool child) {
        TownsfolkMoment m; m.sex = sex; m.walks = true; m.degrees = 12.0f; m.place = TownsfolkPlace::Homes;
        int l = 0;
        for (uint32_t k = 0; k < 80; ++k) { l = town.lookFor(seed + 131u * k, m); if (town.child(l) == child) break; }
        return l;
    };
    int sheet = 0;
    auto shoot = [&](std::vector<Scene>& all, float step, float high = 1.05f, float fov = 24.0f) {
        std::vector<NyPart> parts(1);
        nymesh::box(parts[0].of(NySkin::Plaster), Vec3(0, -0.05f, 0), Vec3(9, 0.05f, 5), Vec3(.26f, .26f, .26f));
        const float x0 = -0.5f * step * (float)(all.size() - 1);
        for (size_t n = 0; n < all.size(); ++n) {
            Scene& s = all[n];
            const Vec3 off = Vec3(x0 + step * (float)n, 0, 0) - (s.who.size() > 1 ? (s.who[0].pos + s.who[1].pos) * 0.5f : s.who[0].pos);
            things.clear(); beasts.clear(); props.clear();
            for (size_t i = 0; i < s.who.size(); ++i) {
                Mat4 b[64];
                Mat4 at = s.place[i];
                at.m[3][0] += off.x; at.m[3][1] += off.y; at.m[3][2] += off.z;
                folkBones(s.pose[i], folkRig(), at, b);
                const bool kid = s.who[i].scale < 0.88f;
                mindsBody(parts[0], town, look(s.who[i].seed, (int)(i + n) & 1, kid), 0, b);
                for (int k = 0; k < s.pose[i].items; ++k) FolkMesh::append(parts[0], props.models[(size_t)s.pose[i].item[k].prop].part, matFromQuatPos(s.pose[i].item[k].rot, s.pose[i].item[k].pos) * at);
                MindBody c = s.who[i]; c.pos += off;
                if (c.gesture == MindGesture::Pram) FolkMesh::append(parts[0], things.models[(size_t)MindThing::Pram0 + n % 3].part, at);
                if (s.dog[i].on) {
                    MindDog d = s.dog[i]; d.pos += off;
                    AnimalPose p; d.pose(50.0f, p); beasts.add(p);
                    mindLead(things, s.palm(i, 1) + off, d.collar(), 1.7f, 0.0f);
                }
            }
            mindsMover(parts[0], things, Vec3(), 30.0f); mindsMover(parts[0], beasts, Vec3(), 30.0f);
        }
        char file[64];
        std::snprintf(file, sizeof(file), "build_ny/minds/pose_%d.bmp", sheet++);
        nyPicture(parts, Vec3(0, 1.9f, -13.0f), Vec3(0, high, 0), fov, file);
        std::printf("-> %s\n", file);
    };
    auto alone = [&](MindGesture g, uint32_t key, float yaw, float secs, float since = 0.0f) { Scene s; s.who = { body(key, Vec3(), yaw, g) }; s.who[0].looks = true; s.who[0].look = Vec3(3.0f, 1.5f, -4.0f); s.run(secs, since); return s; };
    { std::vector<Scene> a; int k = 0; for (MindGesture g : { MindGesture::Wave, MindGesture::Point, MindGesture::Hail, MindGesture::Watch, MindGesture::Beckon, MindGesture::Map, MindGesture::HandsUp }) a.push_back(alone(g, 50u + (uint32_t)k++, PI - 0.3f, 1.4f)); shoot(a, 1.15f); }
    { std::vector<Scene> a; int k = 0; for (MindGesture g : { MindGesture::Smoke, MindGesture::Tip, MindGesture::HoldDoor, MindGesture::Scold, MindGesture::Crouch, MindGesture::Duck, MindGesture::Bend }) a.push_back(alone(g, 60u + (uint32_t)k++, PI - 0.7f, g == MindGesture::Smoke ? 2.2f : 1.0f)); shoot(a, 1.15f); }
    { std::vector<Scene> a; a.push_back(two(MindGesture::Shake, 0.80f, 1.0f, 0.93f)); a.push_back(two(MindGesture::Hug, 0.44f, 1.0f, 0.93f)); a.push_back(two(MindGesture::Scold, 1.0f)); a.push_back(two(MindGesture::Tip, 1.0f)); for (Scene& s : a) s.run(1.3f); shoot(a, 1.9f); }
    { std::vector<Scene> a; for (int k = 0; k < 4; ++k) { Scene s = two(MindGesture::HoldHand, k < 2 ? 0.46f : 0.56f, 0.95f, k < 2 ? 0.66f : 1.0f, true); for (MindBody& b : s.who) { b.walks = true; b.yaw = k % 2 ? PI : 0.35f; b.vel = Vec3(std::sin(b.yaw), 0, std::cos(b.yaw)) * 1.0f; } if (k % 2) std::swap(s.who[0].pos, s.who[1].pos); s.run(2.1f + 0.2f * (float)k); a.push_back(s); } shoot(a, 1.9f); }
    { std::vector<Scene> a; for (int k = 0; k < 8; ++k) { Scene s; s.who = { body(80, Vec3(), HALF_PI, MindGesture::Run) }; s.who[0].walks = true; s.who[0].vel = Vec3(2.9f, 0, 0); s.run(1.0f + 0.09f * (float)k); a.push_back(s); } shoot(a, 1.05f); }
    { std::vector<Scene> a; for (int k = 0; k < 4; ++k) { Scene s; s.who = { body(90u + (uint32_t)k, Vec3(), k % 2 ? HALF_PI : PI - 0.5f, k < 2 ? MindGesture::Pram : MindGesture::Lead) }; s.who[0].walks = true; s.who[0].dog = k >= 2; s.who[0].vel = k == 3 ? Vec3() : Vec3(std::sin(s.who[0].yaw), 0, std::cos(s.who[0].yaw)); s.run(2.4f); a.push_back(s); } shoot(a, 1.9f); }
    return g_failed;
}
