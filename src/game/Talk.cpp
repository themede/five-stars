#include "Talk.h"
#include <cstring>
#include <cstdio>

namespace pm {
namespace {

void copyStr(char* dst, int n, const char* src) {
    if (!dst || n <= 0) return;
    int i = 0;
    if (src) {
        for (; src[i] && i < n - 1; ++i) dst[i] = src[i];
    }
    dst[i] = 0;
}

bool same(const char* a, const char* b) {
    if (!a || !b) return a == b;
    return std::strcmp(a, b) == 0;
}

int textLen(const char* s) {
    if (!s) return 0;
    int n = 0;
    while (s[n]) ++n;
    return n;
}

float glyphCost(char c, float cps) {
    const float base = 1.0f / std::max(cps, 8.0f);
    if (c == '.' || c == '!' || c == '?') return base + 0.12f;
    if (c == ',' || c == ';' || c == ':') return base + 0.05f;
    return base;
}

Vec3 facingFwd(float yaw) {
    return Vec3(std::sin(yaw), 0.0f, std::cos(yaw));
}

} // namespace

void TalkWorld::setId(char* dst, int n, const char* src) {
    copyStr(dst, n, src);
}

// ---------------------------------------------------------------- flags -----
int Flags::find(const char* name) const {
    if (!name || !name[0]) return -1;
    for (int i = 0; i < m_n; ++i)
        if (same(m_rec[i].name, name)) return i;
    return -1;
}

void Flags::clear() { m_n = 0; }

bool Flags::has(const char* name) const { return find(name) >= 0; }

int Flags::get(const char* name, int def) const {
    const int i = find(name);
    return i < 0 ? def : m_rec[i].value;
}

void Flags::set(const char* name, int value) {
    if (!name || !name[0]) return;
    int i = find(name);
    if (i < 0) {
        if (m_n >= kMax) return;
        i = m_n++;
        copyStr(m_rec[i].name, 32, name);
    }
    m_rec[i].value = value;
}

int Flags::add(const char* name, int delta) {
    const int v = get(name, 0) + delta;
    set(name, v);
    return v;
}

// ------------------------------------------------------------- dialogue -----
void TalkPlayer::clear() {
    m_script = TalkScript();
    m_active = false;
    m_line = 0;
    m_shown = 0;
    m_total = 0;
    m_revealT = 0.0f;
    m_hold = 0.0f;
    m_finished = false;
}

const TalkLine* TalkPlayer::cur() const {
    if (!m_active || m_line < 0 || m_line >= m_script.lineCount) return nullptr;
    return &m_script.lines[m_line];
}

const char* TalkPlayer::speaker() const {
    const TalkLine* L = cur();
    return L ? L->speaker : "";
}

const char* TalkPlayer::text() const {
    const TalkLine* L = cur();
    return L ? L->text : "";
}

void TalkPlayer::revealed(char* dst, int dstN) const {
    if (!dst || dstN <= 0) return;
    const char* src = text();
    const int n = std::min(m_shown, dstN - 1);
    int i = 0;
    for (; i < n && src[i]; ++i) dst[i] = src[i];
    dst[i] = 0;
}

float TalkPlayer::reveal01() const {
    if (m_total <= 0) return 1.0f;
    return saturate((float)m_shown / (float)m_total);
}

bool TalkPlayer::lineOpen() const { return m_active && m_shown >= m_total; }

bool TalkPlayer::hasChoices() const {
    const TalkLine* L = cur();
    return L && L->choiceCount > 0;
}

int TalkPlayer::choiceCount() const {
    const TalkLine* L = cur();
    return L ? L->choiceCount : 0;
}

const TalkChoice* TalkPlayer::choice(int i) const {
    const TalkLine* L = cur();
    if (!L || i < 0 || i >= L->choiceCount) return nullptr;
    return &L->choices[i];
}

bool TalkPlayer::canAdvance() const {
    if (!m_active) return false;
    const TalkLine* L = cur();
    if (!L) return false;
    return m_shown >= m_total && m_hold >= L->minHold;
}

void TalkPlayer::beginLine(int i) {
    m_line = i;
    m_shown = 0;
    m_revealT = 0.0f;
    m_hold = 0.0f;
    const TalkLine* L = cur();
    m_total = L ? textLen(L->text) : 0;
    if (m_total <= 0) m_shown = 0;
}

bool TalkPlayer::start(const TalkScript& script) {
    if (script.lineCount <= 0 || !script.id[0]) return false;
    m_script = script;
    m_active = true;
    m_finished = false;
    copyStr(m_lastId, 32, script.id);
    beginLine(0);
    return true;
}

void TalkPlayer::update(float dt) {
    if (!m_active) return;
    dt = clampf(dt, 0.0f, 0.1f);
    const TalkLine* L = cur();
    if (!L) { m_active = false; m_finished = true; return; }

    if (m_shown < m_total) {
        m_revealT += dt;
        while (m_shown < m_total) {
            const float cost = glyphCost(L->text[m_shown], L->cps);
            if (m_revealT < cost) break;
            m_revealT -= cost;
            ++m_shown;
        }
    } else {
        m_hold += dt;
    }
}

void TalkPlayer::skip() {
    if (!m_active) return;
    m_shown = m_total;
    m_revealT = 0.0f;
}

bool TalkPlayer::advance() {
    if (!m_active) return false;
    if (m_shown < m_total) { skip(); return true; }
    if (!canAdvance()) return false;
    if (hasChoices()) return false;
    const int next = m_line + 1;
    if (next >= m_script.lineCount) {
        m_active = false;
        m_finished = true;
        return true;
    }
    beginLine(next);
    return true;
}

void TalkPlayer::applyChoice(const TalkChoice& c) {
    if (m_flags && c.setFlag[0]) m_flags->set(c.setFlag, c.setValue);
    if (c.next < 0) {
        m_active = false;
        m_finished = true;
        return;
    }
    if (c.next >= m_script.lineCount) {
        m_active = false;
        m_finished = true;
        return;
    }
    beginLine(c.next);
}

bool TalkPlayer::pick(int choice) {
    if (!m_active || !canAdvance() || !hasChoices()) return false;
    const TalkLine* L = cur();
    if (!L || choice < 0 || choice >= L->choiceCount) return false;
    applyChoice(L->choices[choice]);
    return true;
}

bool TalkPlayer::consumeFinished() {
    if (!m_finished) return false;
    m_finished = false;
    return true;
}

// --------------------------------------------------------------- world ------
TriggerDef TalkWorld::makeBox(const char* id, const Vec3& center, const Vec3& half) {
    TriggerDef d;
    copyStr(d.id, 32, id);
    d.kind = VolumeKind::Box;
    d.center = center;
    d.half = half;
    return d;
}

TriggerDef TalkWorld::makeDisc(const char* id, const Vec3& center, float radius) {
    TriggerDef d;
    copyStr(d.id, 32, id);
    d.kind = VolumeKind::Sphere;
    d.center = center;
    d.radius = radius;
    return d;
}

void TalkWorld::clear() {
    m_flags.clear();
    m_talk.clear();
    m_talk.bindFlags(&m_flags);
    m_tn = 0;
    m_sn = 0;
    m_en = 0;
    m_useIdx = -1;
    m_talkEnded = false;
    m_pos = Vec3();
    m_yaw = 0.0f;
}

int TalkWorld::addTrigger(const TriggerDef& t) {
    if (m_tn >= kMaxT || !t.id[0]) return -1;
    m_trig[m_tn] = TriggerLive();
    m_trig[m_tn].def = t;
    return m_tn++;
}

int TalkWorld::addScript(const TalkScript& s) {
    if (m_sn >= kMaxS || !s.id[0] || s.lineCount <= 0) return -1;
    m_scripts[m_sn] = s;
    return m_sn++;
}

const TalkScript* TalkWorld::findScript(const char* id) const {
    if (!id || !id[0]) return nullptr;
    for (int i = 0; i < m_sn; ++i)
        if (same(m_scripts[i].id, id)) return &m_scripts[i];
    return nullptr;
}

bool TalkWorld::rawInside(const TriggerDef& d, const Vec3& p) const {
    const float dx = std::fabs(p.x - d.center.x);
    const float dz = std::fabs(p.z - d.center.z);
    if (d.useY && std::fabs(p.y - d.center.y) > d.half.y) return false;
    if (d.kind == VolumeKind::Sphere)
        return dx * dx + dz * dz <= d.radius * d.radius;
    return dx <= d.half.x && dz <= d.half.z;
}

bool TalkWorld::stayInside(const TriggerDef& d, const Vec3& p) const {
    const float h = std::max(d.hysteresis, 0.0f);
    const float dx = std::fabs(p.x - d.center.x);
    const float dz = std::fabs(p.z - d.center.z);
    if (d.useY && std::fabs(p.y - d.center.y) > d.half.y + h) return false;
    if (d.kind == VolumeKind::Sphere) {
        const float r = d.radius + h;
        return dx * dx + dz * dz <= r * r;
    }
    return dx <= d.half.x + h && dz <= d.half.z + h;
}

bool TalkWorld::gated(const TriggerDef& d) const {
    if (d.need[0] && !m_flags.truth(d.need)) return false;
    if (d.forbid[0] && m_flags.truth(d.forbid)) return false;
    return true;
}

bool TalkWorld::facingOk(const TriggerDef& d, const Vec3& pos, float yaw) const {
    if (!d.needFacing) return true;
    Vec3 to(d.center.x - pos.x, 0.0f, d.center.z - pos.z);
    const float len = lengthXZ(to);
    if (len < 0.08f) return true;
    to = to * (1.0f / len);
    return dot(facingFwd(yaw), to) >= d.facingDot;
}

bool TalkWorld::canAuto(const TriggerLive& L) const {
    if (!L.def.enabled || L.def.fire != TriggerFire::Auto) return false;
    if (L.def.mode == TriggerMode::Once) return !L.used;
    if (L.def.mode == TriggerMode::Repeat)
        return !L.usedStay && L.coolLeft <= 0.0f;
    // While: fire once on the visit, pulses are separate.
    return !L.usedStay;
}

void TalkWorld::pushEvent(TalkEventKind kind, const char* id, const char* arg, int value) {
    if (m_en >= kMaxE) return;
    TalkEvent& e = m_ev[m_en++];
    e.kind = kind;
    copyStr(e.id, 32, id);
    copyStr(e.arg, 32, arg);
    e.value = value;
}

void TalkWorld::doAction(const TriggerDef& d) {
    switch (d.act) {
    case TriggerAct::SetFlag:
        m_flags.set(d.actArg, d.actValue);
        pushEvent(TalkEventKind::FlagSet, d.id, d.actArg, d.actValue);
        break;
    case TriggerAct::ClearFlag:
        m_flags.set(d.actArg, 0);
        pushEvent(TalkEventKind::FlagSet, d.id, d.actArg, 0);
        break;
    case TriggerAct::AddFlag: {
        const int v = m_flags.add(d.actArg, d.actValue);
        pushEvent(TalkEventKind::FlagSet, d.id, d.actArg, v);
        break;
    }
    case TriggerAct::StartTalk:
        startTalk(d.actArg);
        break;
    case TriggerAct::None:
    default:
        break;
    }
}

bool TalkWorld::startTalk(const char* id) {
    const TalkScript* s = findScript(id);
    if (!s) return false;
    if (!m_talk.start(*s)) return false;
    m_talk.bindFlags(&m_flags);
    pushEvent(TalkEventKind::TalkStart, id);
    return true;
}

void TalkWorld::fire(TriggerLive& L, TalkEventKind kind) {
    L.usedStay = true;
    if (L.def.mode == TriggerMode::Once) L.used = true;
    L.coolLeft = L.def.cooldown;
    L.periodLeft = L.def.period;
    // Geometric enter already pushed Enter. Used / Pulse are the extra words.
    if (kind != TalkEventKind::Enter)
        pushEvent(kind, L.def.id, L.def.actArg, L.def.actValue);
    doAction(L.def);
}

void TalkWorld::tickStory() {
    if (!m_talk.consumeFinished()) return;
    m_talkEnded = true;
    pushEvent(TalkEventKind::TalkEnd, m_talk.lastId());
    // Demo handshake: asking for the car starts the hint without a second walk.
    if (same(m_talk.lastId(), "welcome") && m_flags.truth("wants_car"))
        startTalk("carhint");
}

void TalkWorld::update(const Vec3& pos, float yaw, float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    m_pos = pos;
    m_yaw = yaw;
    m_talk.bindFlags(&m_flags);
    m_talk.update(dt);
    tickStory();

    m_useIdx = -1;
    for (int i = 0; i < m_tn; ++i) {
        TriggerLive& L = m_trig[i];
        if (!L.def.enabled) {
            if (L.inside) {
                L.inside = false;
                pushEvent(TalkEventKind::Exit, L.def.id);
            }
            continue;
        }
        L.coolLeft = std::max(0.0f, L.coolLeft - dt);

        const bool now = L.inside ? stayInside(L.def, pos) : rawInside(L.def, pos);
        if (now && !L.inside) {
            L.inside = true;
            L.usedStay = false;
            L.periodLeft = L.def.period;
            pushEvent(TalkEventKind::Enter, L.def.id);
        } else if (!now && L.inside) {
            L.inside = false;
            L.usedStay = false;
            pushEvent(TalkEventKind::Exit, L.def.id);
        }

        if (!L.inside) continue;

        if (L.def.fire == TriggerFire::Use &&
            gated(L.def) && facingOk(L.def, pos, yaw) &&
            !(L.def.mode == TriggerMode::Once && L.used) &&
            L.coolLeft <= 0.0f) {
            if (m_useIdx < 0) m_useIdx = i;
        }

        if (canAuto(L) && gated(L.def) && facingOk(L.def, pos, yaw) && !m_talk.active())
            fire(L, TalkEventKind::Enter);

        if (L.def.mode == TriggerMode::While && L.def.fire == TriggerFire::Auto &&
            gated(L.def) && L.usedStay) {
            L.periodLeft -= dt;
            if (L.periodLeft <= 0.0f) {
                L.periodLeft = L.def.period;
                pushEvent(TalkEventKind::Pulse, L.def.id, L.def.actArg, L.def.actValue);
                doAction(L.def);
            }
        }
    }
}

bool TalkWorld::use() {
    if (m_talk.active()) {
        if (m_talk.hasChoices()) {
            if (!m_talk.canAdvance()) { m_talk.skip(); return true; }
            if (!m_talk.pick(0)) return false;
            tickStory();
            return true;
        }
        const bool ok = m_talk.advance();
        if (ok) tickStory();
        return ok;
    }
    if (m_useIdx < 0 || m_useIdx >= m_tn) return false;
    TriggerLive& L = m_trig[m_useIdx];
    if (!L.inside || !gated(L.def) || !facingOk(L.def, m_pos, m_yaw)) return false;
    if (L.def.mode == TriggerMode::Once && L.used) return false;
    if (L.coolLeft > 0.0f) return false;
    fire(L, TalkEventKind::Used);
    return true;
}

bool TalkWorld::pick(int choice) {
    if (!m_talk.active()) return false;
    if (!m_talk.pick(choice)) return false;
    tickStory();
    return true;
}

bool TalkWorld::nearUse() const {
    return m_useIdx >= 0 && !m_talk.active();
}

const char* TalkWorld::prompt() const {
    if (m_talk.active()) {
        if (m_talk.hasChoices() && m_talk.canAdvance()) return "E / Q  reply";
        if (m_talk.lineOpen()) return "E  continue";
        return "E  skip";
    }
    if (m_useIdx >= 0) {
        const char* p = m_trig[m_useIdx].def.prompt;
        return p[0] ? p : "E  talk";
    }
    return "";
}

bool TalkWorld::consumeFinished() {
    if (!m_talkEnded) return false;
    m_talkEnded = false;
    return true;
}

void TalkWorld::loadDemo(const Vec3& spawn) {
    clear();

    TalkScript welcome;
    copyStr(welcome.id, 32, "welcome");
    welcome.lineCount = 3;
    copyStr(welcome.lines[0].speaker, 32, "Voice");
    copyStr(welcome.lines[0].text, 256,
            "You there. This street is live - cars, weather, the lot.");
    welcome.lines[0].minHold = 0.30f;
    copyStr(welcome.lines[1].speaker, 32, "Voice");
    copyStr(welcome.lines[1].text, 256,
            "I can point you at a car, or you can just walk.");
    welcome.lines[1].minHold = 0.28f;
    copyStr(welcome.lines[2].speaker, 32, "Voice");
    copyStr(welcome.lines[2].text, 256, "What do you want?");
    welcome.lines[2].minHold = 0.20f;
    welcome.lines[2].choiceCount = 2;
    copyStr(welcome.lines[2].choices[0].label, 48, "I'll walk.");
    copyStr(welcome.lines[2].choices[0].setFlag, 32, "curious");
    welcome.lines[2].choices[0].setValue = 1;
    welcome.lines[2].choices[0].next = -1;
    copyStr(welcome.lines[2].choices[1].label, 48, "Where is the car?");
    copyStr(welcome.lines[2].choices[1].setFlag, 32, "wants_car");
    welcome.lines[2].choices[1].setValue = 1;
    welcome.lines[2].choices[1].next = -1;
    addScript(welcome);

    TalkScript hint;
    copyStr(hint.id, 32, "carhint");
    hint.lineCount = 1;
    copyStr(hint.lines[0].speaker, 32, "Voice");
    copyStr(hint.lines[0].text, 256,
            "The parked car is beside you. F gets in, V swaps the kind.");
    hint.lines[0].minHold = 0.35f;
    addScript(hint);

    // A pad a few steps ahead of spawn so a screenshot at t=0 is unchanged,
    // and so you have to walk into it on purpose.
    TriggerDef pad = makeBox("welcome",
                             spawn + Vec3(0.0f, 0.0f, 4.2f),
                             Vec3(1.8f, 1.5f, 1.6f));
    pad.fire = TriggerFire::Use;
    pad.mode = TriggerMode::Repeat;
    pad.cooldown = 0.8f;
    pad.needFacing = true;
    pad.facingDot = 0.15f;
    pad.act = TriggerAct::StartTalk;
    copyStr(pad.actArg, 32, "welcome");
    copyStr(pad.prompt, 40, "E  talk");
    addTrigger(pad);

    // A one-shot that stamps a flag when you actually leave the spawn disc -
    // useful as a "player has moved" bit for anything else that cares.
    TriggerDef left = makeDisc("left_spawn", spawn, 9.0f);
    left.mode = TriggerMode::Once;
    left.fire = TriggerFire::Auto;
    left.act = TriggerAct::SetFlag;
    copyStr(left.actArg, 32, "left_spawn");
    // Invert: we fire on EXIT of a volume that starts with the body inside.
    // The field itself is the spawn disc; leaving it is the event. The
    // action is applied on fire, so we treat Exit of a Repeat? Simpler:
    // a thin ring just outside spawn that you walk through.
    left.center = spawn + Vec3(0.0f, 0.0f, 10.5f);
    left.radius = 2.4f;
    addTrigger(left);
}

} // namespace pm
