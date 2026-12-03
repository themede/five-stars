#include "Wound.h"
#include <cmath>

namespace pm {

const char* woundKindName(WoundKind k) {
    switch (k) {
        case WoundKind::Cut:    return "cut";
        case WoundKind::Stab:   return "stab";
        case WoundKind::Bullet: return "bullet";
        case WoundKind::Blunt:  return "blunt";
        case WoundKind::Burn:   return "burn";
        default:                return "?";
    }
}

const char* hitZoneName(HitZone z) {
    switch (z) {
        case HitZone::Body: return "body";
        case HitZone::Head: return "head";
        case HitZone::Neck: return "neck";
        case HitZone::Arm:  return "arm";
        case HitZone::Hand: return "hand";
        case HitZone::Leg:  return "leg";
        case HitZone::Foot: return "foot";
        default:            return "?";
    }
}

void BodyWounds::init(const Physique& body) {
    m_body = body;
    reset();
}

void BodyWounds::setBody(const Physique& body) {
    const float oldCap = capacityL();
    m_body = body;
    const float newCap = capacityL();
    if (oldCap > 1.0e-4f)
        m_blood = m_blood * (newCap / oldCap);
    m_blood = clampf(m_blood, 0.0f, newCap);
}

void BodyWounds::reset() {
    m_n = 0;
    m_blood = capacityL();
    m_shock = 0.0f;
}

float BodyWounds::capacityL() const {
    return std::max(m_body.mass, 8.0f) * (kMlPerKg * 0.001f);
}

float BodyWounds::blood01() const {
    const float cap = capacityL();
    return cap > 1.0e-4f ? saturate(m_blood / cap) : 0.0f;
}

float BodyWounds::zoneBleedMul(HitZone z) const {
    switch (z) {
        case HitZone::Neck: return 3.40f;   // carotid
        case HitZone::Leg:  return 1.70f;   // femoral
        case HitZone::Head: return 1.15f;
        case HitZone::Body: return 1.00f;
        case HitZone::Arm:  return 0.70f;
        case HitZone::Hand: return 0.32f;
        case HitZone::Foot: return 0.28f;
        default:            return 1.00f;
    }
}

float BodyWounds::kindBleedMul(WoundKind k) const {
    switch (k) {
        case WoundKind::Stab:   return 1.35f;
        case WoundKind::Cut:    return 0.85f;
        case WoundKind::Bullet: return 1.00f;
        case WoundKind::Burn:   return 0.22f;
        case WoundKind::Blunt:  return 0.10f;
        default:                return 1.00f;
    }
}

float BodyWounds::zonePainMul(HitZone z) const {
    switch (z) {
        case HitZone::Head: return 1.45f;
        case HitZone::Neck: return 1.20f;
        case HitZone::Hand: return 1.10f;
        case HitZone::Body: return 1.00f;
        case HitZone::Arm:  return 0.75f;
        case HitZone::Leg:  return 0.80f;
        case HitZone::Foot: return 0.55f;
        default:            return 1.00f;
    }
}

float BodyWounds::woundBleedLpm(const Wound& w) const {
    // A fully open body bullet is ~0.38 L/min before the zone. That is
    // a serious hole, not a drip: packed it almost stops (the square),
    // open it empties a body in minutes, not an afternoon.
    const float open = w.severity * (1.0f - w.packed) * (1.0f - w.packed);
    return 0.38f * open * zoneBleedMul(w.zone) * kindBleedMul(w.kind);
}

float BodyWounds::bleedLpm() const {
    float s = 0.0f;
    for (int i = 0; i < m_n; ++i) s += woundBleedLpm(m_w[i]);
    return s;
}

float BodyWounds::pain() const {
    float s = 0.0f;
    for (int i = 0; i < m_n; ++i)
        s += m_w[i].severity * (1.0f - 0.55f * m_w[i].packed) * zonePainMul(m_w[i].zone);
    return saturate(s * 0.55f + (1.0f - blood01()) * 0.35f);
}

float BodyWounds::hit(HitZone zone, WoundKind kind, float energyJ, int side) {
    energyJ = std::max(energyJ, 0.0f);
    float sev = 0.0f;
    float cavity = 0.0f;
    switch (kind) {
        case WoundKind::Blunt:
            sev = saturate(energyJ / 280.0f);
            cavity = 0.004f * sev;
            break;
        case WoundKind::Burn:
            sev = saturate(energyJ / 420.0f);
            cavity = 0.0f;
            break;
        case WoundKind::Cut:
            sev = saturate(0.20f + energyJ / 900.0f);
            cavity = 0.012f * sev * zoneBleedMul(zone);
            break;
        case WoundKind::Stab:
            sev = saturate(0.28f + energyJ / 700.0f);
            cavity = 0.028f * sev * zoneBleedMul(zone);
            break;
        default: // Bullet
            sev = saturate(0.18f + energyJ / 1500.0f);
            cavity = (0.018f + energyJ * 4.0e-5f) * zoneBleedMul(zone);
            break;
    }
    if (zone == HitZone::Head) cavity *= 0.70f;   // bone, not a hose

    if (m_n < kMax && sev > 0.02f) {
        Wound& w = m_w[m_n++];
        w.zone = zone;
        w.kind = kind;
        w.severity = sev;
        w.packed = 0.0f;
        w.age = 0.0f;
        w.side = (int8_t)((side < 0) ? -1 : (side > 0) ? 1 : 0);
    }

    // A hit is also a shove to the nervous system. Head and neck pay more;
    // a packed wound does not, because it has not landed yet.
    const float jolt = saturate(sev * zonePainMul(zone) * 0.40f);
    m_shock = saturate(m_shock + jolt);

    m_blood = clampf(m_blood - cavity, 0.0f, capacityL());
    return cavity;
}

bool BodyWounds::pack(int index) {
    if (index < 0 || index >= m_n) return false;
    m_w[index].packed = 1.0f;
    return true;
}

int BodyWounds::packZone(HitZone z) {
    int n = 0;
    for (int i = 0; i < m_n; ++i) {
        if (m_w[i].zone == z) { m_w[i].packed = 1.0f; ++n; }
    }
    return n;
}

int BodyWounds::packAll() {
    for (int i = 0; i < m_n; ++i) m_w[i].packed = 1.0f;
    return m_n;
}

void BodyWounds::update(float dt) {
    if (dt <= 0.0f) return;
    dt = clampf(dt, 1.0f / 480.0f, 0.25f);

    const float loss = bleedLpm() * (dt / 60.0f);
    m_blood = clampf(m_blood - loss, 0.0f, capacityL());

    for (int i = 0; i < m_n; ++i) {
        Wound& w = m_w[i];
        w.age += dt;
        // Clotting is slow and wants pressure. An open arterial wound
        // does not close because a minute passed.
        if (w.packed > 0.80f)
            w.severity = std::max(0.0f, w.severity - dt * 0.035f);
        else if (w.packed > 0.20f)
            w.severity = std::max(0.0f, w.severity - dt * 0.008f);
    }

    // Shock tracks blood that is already gone, plus pain, and eases
    // once the bleeding has been packed.
    const float want = saturate((1.0f - blood01()) * 1.15f + pain() * 0.40f);
    const float lambda = (bleedLpm() < 0.04f) ? 0.18f : 0.55f;
    m_shock = damp(m_shock, want, lambda, dt);
}

bool BodyWounds::conscious() const {
    return alive() && blood01() > 0.58f && m_shock < 0.88f;
}

bool BodyWounds::alive() const {
    return blood01() > 0.42f;
}

float BodyWounds::speedMul() const {
    if (!alive()) return 0.0f;
    float m = 0.35f + 0.65f * blood01();
    m *= 1.0f - 0.45f * m_shock;
    float legs = 0.0f;
    for (int i = 0; i < m_n; ++i) {
        if (m_w[i].zone == HitZone::Leg || m_w[i].zone == HitZone::Foot)
            legs = std::max(legs, m_w[i].severity * (1.0f - 0.50f * m_w[i].packed));
    }
    m *= 1.0f - 0.40f * legs;
    return saturate(m);
}

float BodyWounds::limp() const {
    if (!alive()) return 1.0f;
    float legs = 0.0f;
    for (int i = 0; i < m_n; ++i) {
        if (m_w[i].zone != HitZone::Leg && m_w[i].zone != HitZone::Foot)
            continue;
        legs = std::max(legs, m_w[i].severity * (1.0f - 0.45f * m_w[i].packed));
    }
    // Blood and shock do not pick a side. They just take the push-off.
    const float empty = (1.0f - blood01()) * 0.42f + m_shock * 0.22f;
    return saturate(std::max(legs, empty));
}

int BodyWounds::limpSide() const {
    float left = 0.0f, right = 0.0f;
    for (int i = 0; i < m_n; ++i) {
        if (m_w[i].zone != HitZone::Leg && m_w[i].zone != HitZone::Foot)
            continue;
        const float s = m_w[i].severity * (1.0f - 0.45f * m_w[i].packed);
        if (m_w[i].side < 0)      left  = std::max(left, s);
        else if (m_w[i].side > 0) right = std::max(right, s);
        else { left = std::max(left, s * 0.50f); right = std::max(right, s * 0.50f); }
    }
    if (left < 0.04f && right < 0.04f) return -1;
    return (left >= right) ? 0 : 1;
}

float BodyWounds::fineMul() const {
    if (!conscious()) return 0.0f;
    float m = 0.30f + 0.70f * blood01();
    m *= 1.0f - 0.50f * m_shock;
    float hands = 0.0f;
    for (int i = 0; i < m_n; ++i) {
        if (m_w[i].zone == HitZone::Arm || m_w[i].zone == HitZone::Hand)
            hands = std::max(hands, m_w[i].severity * (1.0f - 0.40f * m_w[i].packed));
    }
    m *= 1.0f - 0.55f * hands;
    return saturate(m);
}

} // namespace pm
