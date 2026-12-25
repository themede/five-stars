// psyche_scenes.cpp - the same moment for each of the forty, told in words, to be read.
//   bash build_ny/psyche/rp.sh psyche_scenes tests/psyche_scenes.cpp -- [scene 0..11, -1 all] [kind, -1 all] [seed]
// Each is alone with the event among four who are nobody in particular, and then once more in a crowd.
#include "psyche_stage.h"
using namespace pm;

struct Scene { const char* name; PsyWhat what; float seconds; };
static const Scene kScenes[] = {
    { "a shot, twelve metres off, by the player", PsyWhat::Shot, 26 }, { "the player walks up with a gun in his hand", PsyWhat::Gun, 14 }, { "he points it at them", PsyWhat::Threat, 14 }, { "somebody falls down eight metres off", PsyWhat::Down, 32 },
    { "two cars meet at the corner", PsyWhat::Crash, 28 }, { "a fight", PsyWhat::Fist, 24 }, { "he runs into them", PsyWhat::Bump, 9 }, { "he stands and stares at them", PsyWhat::Stare, 9 }, { "a fire engine goes by", PsyWhat::Siren, 9 },
    { "he helped them yesterday, and comes by", PsyWhat::Helped, 9 }, { "he pointed a gun at them yesterday, and comes by", PsyWhat::Threat, 9 }, { "nothing at all, for two minutes", PsyWhat::Count, 120 },
};

static void play(int n, int kind, uint32_t seed, bool crowd) {
    const Scene& sc = kScenes[n];
    PsyStage st; st.open(seed + (uint32_t)kind * 17u);
    const PsyCharacter& c = psyCharacter((PsyKind)std::max(kind, 0));
    const int age = kind >= 0 ? clampf((float)(c.from + c.to) * 0.5f, (float)c.from, (float)c.to) > 0 ? (c.from + std::min(c.to, c.from + 40)) / 2 : 40 : 40;
    const uint32_t me = st.add(Vec3(0.5f, 0, 0), 0.0f, true, age, c.sex);
    for (int i = 0; i < (crowd ? 22 : 4); ++i) st.add(Vec3(-2.0f + 4.0f * st.roll(), 0, crowd ? -16.0f + 34.0f * st.roll() : 3.0f + 4.0f * (float)i), i & 1 ? PI : 0.0f, i % 3 != 0);
    st.f.player = Vec3(2.0f, 0, 30.0f); st.f.look = Vec3(0, 0, -1); st.f.eye = st.f.player;
    st.mind.bustle = n == 11 ? 1.0f : 0.0f;
    st.step(0.033f);
    if (kind >= 0) st.mind.recast(me, (PsyKind)kind);
    const float dt = 1.0f / 30.0f;
    if (n == 9 || n == 10) {
        st.f.player = Vec3(0.5f, 0, 1.5f); st.f.armed = st.f.aiming = n == 10;
        if (n == 9) st.mind.happened(PsyWhat::Helped, st.f.player, 1.0f, true, me);
        st.run(4.0); st.f.armed = st.f.aiming = false; st.f.player = Vec3(0, 0, -60); st.run(30.0); ++st.f.day;
        st.f.seconds += 200.0; st.run(1.0);
    }
    auto body = [&]() -> PsyPerson& { return st.all[0].p; };
    if (!crowd) std::printf("%s, %d%s:", c.name, age, body().woman ? " (she)" : "");
    std::map<uint32_t, std::string> said;
    std::string line; PsyAct was = PsyAct::None; int step = -1; double t0 = st.f.seconds;
    st.f.player = Vec3(1.0f, 0, body().pos.z + 9.0f); st.f.eye = st.f.player;
    if (n == 7) st.all[0].was = false;
    std::map<std::string, int> acts; std::map<uint32_t, PsyAct> before;
    for (float t = 0.0f; t < sc.seconds; t += dt) {
        const Vec3 it = body().pos;
        if (t < dt) switch (n) {
            case 0: st.mind.happened(PsyWhat::Shot, Vec3(1.0f, 0, it.z + 12.0f), 1.0f, true); st.f.armed = true; break;
            case 3: { st.all[1].p.pos = Vec3(0, 0, it.z + 8.0f); st.all[1].was = false; st.mind.happened(PsyWhat::Down, st.all[1].p.pos, 1.0f, false, 2); break; }
            case 4: st.mind.happened(PsyWhat::Crash, Vec3(3.4f, 0, it.z + 13.0f), 0.9f); break;
            case 5: st.mind.happened(PsyWhat::Fist, Vec3(1.0f, 0, it.z + 9.0f), 0.9f); break;
            case 8: st.mind.happened(PsyWhat::Siren, Vec3(4.0f, 0, it.z + 14.0f), 1.0f); break;
            default: break;
        }
        if (n == 0) { st.f.player = Vec3(1.0f, 0, st.f.player.z); if (t > 4.0f && t < 4.0f + dt) st.mind.happened(PsyWhat::Shot, st.f.player, 1.0f, true); if (t > 12.0f) st.f.armed = false; }
        if (n == 5 && t < 9.0f) st.mind.happened(PsyWhat::Fist, Vec3(1.0f, 0, st.mind.scenes().empty() ? 9.0f : st.mind.scenes()[0].pos.z), 0.9f);
        if (n == 1 || n == 2) { st.f.armed = true; st.f.aiming = n == 2 && t < 9.0f; const Vec3 to = it - st.f.player; if (lengthXZ(to) > 3.0f) st.f.player = st.f.player + normalize(to) * (1.6f * dt); st.f.look = normalize(to); }
        if (n == 6) { const Vec3 to = it - st.f.player; if (t < 6.0f && lengthXZ(to) > 0.5f && st.mind.self(me)->at[0] < 0.0) { st.f.velocity = normalize(to) * 2.5f; st.f.player = st.f.player + st.f.velocity * dt; } else st.f.velocity = Vec3(); }
        if (n == 7) { st.f.player = it + Vec3(0, 0, 2.2f); st.f.look = Vec3(0, 0, -1); }
        if (n >= 9) st.f.player = it + Vec3(std::sin(body().yaw), 0, std::cos(body().yaw)) * (n == 11 ? 6.0f : 4.5f);
        st.f.eye = st.f.player;
        st.step(dt);
        const PsySelf& s = *st.mind.self(me);
        if (!crowd && (s.act != was || s.step != step)) {
            if (s.act != was && s.act != PsyAct::None) std::printf("\n    %4.1f s  %s, because %s%s", st.f.seconds - t0, psyActName(s.act), s.why.empty() ? "so" : s.why.c_str(), s.on.sure < 0.6f ? " (not sure)" : "");
            was = s.act; step = s.step;
        }
        for (const PsySpeech& w : st.mind.speech()) {
            if (said[w.key] == w.text) continue;
            said[w.key] = w.text;
            if (w.key == me && !crowd) std::printf("  \"%s\"", w.text.c_str());
            if (crowd) { const PsySelf* o = st.mind.self(w.key); std::printf("    %4.1f s  %s (%s): \"%s\"\n", st.f.seconds - t0, o ? psyCharacter(o->kind).name : "?", o ? psyActName(o->act) : "", w.text.c_str()); }
        }
        if (crowd) for (const auto& o : st.mind.all()) { PsyAct& b = before[o.first]; if (o.second.act != b && o.second.act != PsyAct::None) ++acts[psyActName(o.second.act)]; b = o.second.act; }
    }
    if (crowd) { std::printf("    in all:"); for (const auto& a : acts) std::printf(" %s %d,", a.first.c_str(), a.second); std::printf(" minds changed %lld\n", st.mind.counts.minds); }
    else std::printf("\n");
}

int main(int argc, char** argv) {
    const int one = argc > 1 ? std::atoi(argv[1]) : -1, kind = argc > 2 ? std::atoi(argv[2]) : -1; const uint32_t seed = argc > 3 ? (uint32_t)std::atoi(argv[3]) : 5u;
    for (int n = 0; n < 12; ++n) {
        if (one >= 0 && one != n) continue;
        std::printf("\n======== %s ========\n", kScenes[n].name);
        for (int k = 0; k < kPsyKinds; ++k) if (kind < 0 || kind == k) play(n, k, seed, false);
        if (kind < 0) { std::printf("  -- and with twenty people about --\n"); play(n, -1, seed, true); }
    }
    return 0;
}
