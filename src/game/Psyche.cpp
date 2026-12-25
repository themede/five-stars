// Psyche.cpp - the round of a frame, and the page that says what somebody is about.
#include "Psyche.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {

void Psyche::init(uint32_t seed) {
    m_all.clear(); m_souls.clear(); m_grid.clear(); m_near.clear(); m_scenes.clear(); m_bids.clear(); m_bidAt.clear(); m_speech.clear(); m_reports.clear(); m_said.clear(); m_plays.clear(); m_played.clear();
    m_seed = seed | 1u; m_rng = (seed * 2654435761u) | 1u;
    m_fame = 0.0f; m_day = -1; m_gun = 0; m_wasArmed = m_wasAiming = false;
    m_spoken = m_bumpAt = m_rainAt = -1e9; m_idleAt = m_matesAt = m_spreadAt = m_afterAt = 0.0; m_streetAt = -1.0; m_badAt = -1e9;
    counts = Counts();
}

void Psyche::happened(PsyWhat what, const Vec3& pos, float size, bool player, uint32_t who) {
    switch (what) {
    // Between him and one of them: nobody else's business, or only by way of a look.
    case PsyWhat::Bump: case PsyWhat::Stare: case PsyWhat::Rush: case PsyWhat::Block: case PsyWhat::Helped: case PsyWhat::Paid: case PsyWhat::Threat: case PsyWhat::Greeted: case PsyWhat::Insulted:
        if (PsySelf* s = find(who)) own(*s, what, size);
        return;
    default: break;
    }
    if (what == PsyWhat::Shot || what == PsyWhat::Gun || what == PsyWhat::PavementCar || what == PsyWhat::Crash || what == PsyWhat::Down || what == PsyWhat::Fist) { m_bad = what; m_badAt = m_f.seconds; }
    const float same = what == PsyWhat::Shot ? 14.0f : 7.0f;
    for (PsyScene& e : m_scenes) {
        if (e.what != what || !e.live || lengthXZ(e.pos - pos) > same || m_f.seconds - e.last > 14.0 || (who && e.who && who != e.who)) continue;
        // More of the same. Who has come to terms with one shot has not with the second.
        const bool again = what == PsyWhat::Shot && m_f.seconds - e.last > 0.7;
        e.last = m_f.seconds; e.size = std::max(e.size, size); e.pos = pos; e.player = e.player || player;
        if (again) for (PsySelf* s : m_near) {
            if (s->on.event != e.id || s->act == PsyAct::Flee || s->act == PsyAct::HandsUp) continue;
            s->fear = saturate(s->fear + 0.22f * (0.4f + s->trait(PsyTrait::Nervy)));
            if (s->act != PsyAct::Freeze && s->roll() < 0.6f) s->left = std::min(s->left, 0.2f + 0.8f * s->roll());
        }
        return;
    }
    if (m_scenes.size() >= 24) m_scenes.erase(m_scenes.begin());
    PsyScene e;
    e.id = ++m_scene; e.what = what; e.pos = pos; e.size = clampf(size, 0.05f, 1.5f); e.player = player; e.who = who;
    e.at = e.last = m_f.seconds;
    m_scenes.push_back(e);
    const PsyScene made = e;
    for (PsySelf* s : m_near) notice(*s, made);
}

bool Psyche::take(Report& r) {
    if (m_reports.empty()) return false;
    r = m_reports.front(); m_reports.erase(m_reports.begin());
    return true;
}

void Psyche::update(const PsyFeed& f, float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    m_f = f;
    if (f.day != m_day) { if (m_day >= 0) forget(); m_day = f.day; }
    if (m_streetAt < 0.0) { m_streetAt = f.seconds + 25.0; m_theftAt = f.seconds + 90.0; m_playAt = f.seconds + 6.0; }       // counted from when he comes
    people(dt);
    // What is over is over; what goes on is noticed by whoever comes round the corner.
    for (size_t i = 0; i < m_scenes.size();) {
        PsyScene& e = m_scenes[i];
        const double old = f.seconds - e.last;
        static const float kLive[kPsyWhats] = { 2, 2, 2, 2, 0.5f, 6, 2, 12, 5, 25, 4, 1.5f, 5, 40, 3, 5, 2, 2, 3, 12, 15, 8, 4, 2, 2 };
        e.live = old < kLive[(int)e.what];
        if (old > (e.what == PsyWhat::Shot ? 30.0 : 20.0) + kLive[(int)e.what]) m_scenes.erase(m_scenes.begin() + (long long)i); else ++i;
    }
    player(dt);
    parts();
    for (PsySelf* s : m_near) {
        feel(*s, dt);
        s->think -= dt;
        if (s->think <= 0.0f) {
            s->think += 0.2f; if (s->think < 0.0f) s->think = 0.2f;
            for (const PsyScene& e : m_scenes) if (e.live && std::find(s->known.begin(), s->known.end(), e.id) == s->known.end()) notice(*s, e);
            if (s->act == PsyAct::None && s->due < 0.0 && !f.quiet) { meeting(*s); if (s->act == PsyAct::None && s->due < 0.0) idle(*s); }
        }
        if (s->due >= 0.0 && f.seconds >= s->due) {
            s->due = -1.0;
            const PsyNotice n = s->next;
            shock(*s, n);
            const bool vague = n.sure < 0.6f && (n.what == PsyWhat::Shot || n.what == PsyWhat::Crash || n.what == PsyWhat::Fist || n.what == PsyWhat::Down || n.what == PsyWhat::Theft);
            s->thought = !vague;
            if (vague && s->fear < 0.6f) { s->on = n; begin(*s, PsyAct::Glance, n, "is not sure what that was"); }
            else { weigh(*s, n); begin(*s, s->choice[0].act, n, s->choice[0].top[0].why); }
        }
        goOn(*s, dt);
    }
    if (f.seconds >= m_spreadAt) { m_spreadAt = f.seconds + 0.25; spread(0.25f); }
    if (f.seconds >= m_matesAt)  { m_matesAt = f.seconds + 1.0; mates(); }
    if (f.seconds >= m_afterAt)  { m_afterAt = f.seconds + 0.7; after(); }
    if (!f.quiet) street();
    plays(dt);
    voices(dt);
    m_bids.clear(); m_bidAt.clear();
    for (PsySelf* s : m_near) if (s->act != PsyAct::None && (s->bid.what != PsyDo::None || s->bid.hand != PsyHand::None)) { m_bidAt[s->key] = (int)m_bids.size(); m_bids.push_back(s->bid); }
}

uint32_t Psyche::nearest(const Vec3& p, float within) const {
    uint32_t best = 0; float d = within;
    for (const PsySelf* s : m_near) { const float l = lengthXZ(s->body.pos - p); if (l < d) { d = l; best = s->key; } }
    return best;
}

std::string Psyche::about(uint32_t key) const {
    const PsySelf* s = self(key);
    if (!s) return "nobody";
    char t[320];
    const PsyCharacter& c = psyCharacter(s->kind);
    std::snprintf(t, sizeof(t), "%s, %d, %s: %s.\n", s->body.cast ? s->body.cast : s->child ? "a child" : s->woman ? "a woman" : "a man", s->age, c.name, c.habit);
    std::string out = t;
    // What is most themselves: the three traits furthest from the middle.
    std::vector<int> by; for (int i = 0; i < kPsyTraits; ++i) by.push_back(i);
    std::sort(by.begin(), by.end(), [&](int a, int b) { return std::fabs(s->is[a] - 0.5f) > std::fabs(s->is[b] - 0.5f); });
    out += "  above all";
    for (int i = 0; i < 4; ++i) { std::snprintf(t, sizeof(t), "%s %s%s %.2f", i ? "," : "", s->is[by[(size_t)i]] < 0.5f ? "not " : "", psyTraitName((PsyTrait)by[(size_t)i]), s->is[by[(size_t)i]]); out += t; }
    int want = 0; for (int i = 1; i < kPsyNeeds; ++i) if (s->need[i] > s->need[want]) want = i;
    std::snprintf(t, sizeof(t), "\n  joy %.2f, anger %.2f, fear %.2f, sorrow %.2f; wants %s (%.2f)\n", s->joy, s->anger, s->fear, s->sorrow, psyNeedName((PsyNeed)want), s->need[want]); out += t;
    if (s->act != PsyAct::None) {
        std::snprintf(t, sizeof(t), "  %s, step %d, because %s; it is about %s%s (%.0f %% sure)\n", psyActName(s->act), s->step + 1, s->why.empty() ? "so" : s->why.c_str(), psyWhatName(s->on.what),
            s->on.player ? ", his doing" : "", 100.0f * s->on.sure); out += t;
        out += "  weighed:";
        for (const PsyChoice& k : s->choice) if (k.act != PsyAct::None) {
            std::snprintf(t, sizeof(t), " %s %.2f", psyActName(k.act), k.score); out += t;
            if (*k.top[0].why) { out += std::string(" (") + k.top[0].why + (*k.top[1].why ? std::string(", ") + k.top[1].why : "") + ")"; }
            out += ";";
        }
        out += "\n";
    } else out += "  goes about their day\n";
    if (s->mate) if (const PsySelf* m = self(s->mate)) { std::snprintf(t, sizeof(t), "  with %s (%s)\n", m->body.cast ? m->body.cast : m->woman ? "a woman" : "a man", psyTieName((PsyTie)s->tie)); out += t; }
    std::snprintf(t, sizeof(t), "  thinks of him: %+.2f", s->regard); out += t;
    const auto i = m_souls.find(s->soul);
    if (i != m_souls.end()) for (const PsyMemory& m : i->second.memories) {
        std::snprintf(t, sizeof(t), "\n    %s, %d day%s ago, %s%s, %+.2f, %.0f %% sure", psyWhatName(m.what), m_f.day - m.day, m_f.day - m.day == 1 ? "" : "s", m.about ? "of one of the neighbours, " : "",
            m.hands == 0 ? "seen" : m.hands == 1 ? "told" : "told by one who was told", m.weight, 100.0f * m.sure); out += t;
    }
    return out + "\n";
}

const char* psyTieName(PsyTie t) {
    static const char* const n[] = { "nobody", "a couple", "married", "family", "friends", "colleagues", "rivals", "strangers" };
    return t < PsyTie::Count ? n[(int)t] : "?";
}

} // namespace pm
