#include "Phone.h"
#include <cstdio>

namespace pm {

const char* phonePhaseName(PhonePhase p) {
    switch (p) {
        case PhonePhase::Closed:  return "closed";
        case PhonePhase::Idle:    return "idle";
        case PhonePhase::Dialing: return "dialing";
        case PhonePhase::Ringing: return "ringing";
        case PhonePhase::Call:    return "call";
        default:                  return "?";
    }
}

const char* phoneHangName(PhoneHang h) {
    switch (h) {
        case PhoneHang::None:     return "none";
        case PhoneHang::Done:     return "done";
        case PhoneHang::Hangup:   return "hangup";
        case PhoneHang::Declined: return "declined";
        case PhoneHang::Missed:   return "missed";
        case PhoneHang::Busy:     return "busy";
        case PhoneHang::Rejected: return "rejected";
        default:                  return "?";
    }
}

void Phone::reset() {
    m_phase = PhonePhase::Closed;
    m_hang = PhoneHang::None;
    m_n = 0;
    m_sel = 0;
    m_other = -1;
    m_stars = 0;
    m_t = 0.0f;
    m_pinReady = false;
    m_pin = Vec3();
}

int Phone::addContact(const PhoneContact& c) {
    if (m_n >= kMaxContacts) return -1;
    const int i = m_n++;
    m_book[i] = c;
    if (!m_book[i].name) m_book[i].name = "unknown";
    if (m_book[i].talkFor < 0.15f) m_book[i].talkFor = 0.15f;
    return i;
}

const PhoneContact& Phone::contact(int i) const {
    static PhoneContact empty;
    if (i < 0 || i >= m_n) return empty;
    return m_book[i];
}

void Phone::cycle(int dir) {
    if (m_n <= 0) return;
    if (m_phase != PhonePhase::Idle && m_phase != PhonePhase::Closed) return;
    int s = m_sel + (dir >= 0 ? 1 : -1);
    s %= m_n;
    if (s < 0) s += m_n;
    m_sel = s;
}

bool Phone::refused(int i, int stars) const {
    if (i < 0 || i >= m_n) return true;
    const PhoneContact& c = m_book[i];
    if (!c.canCall) return true;
    return stars > c.maxStars;
}

void Phone::connect() {
    m_phase = PhonePhase::Call;
    m_t = 0.0f;
    m_hang = PhoneHang::None;
}

void Phone::endCall(PhoneHang h) {
    m_hang = h;
    if (h == PhoneHang::Done && m_other >= 0 && m_other < m_n) {
        const PhoneContact& c = m_book[m_other];
        if (c.dropsPin) {
            m_pin = c.pin;
            m_pinReady = true;
        }
    }
    m_other = -1;
    m_t = 0.0f;
    m_phase = opened() || h == PhoneHang::Done || h == PhoneHang::Hangup
            ? PhonePhase::Idle
            : PhonePhase::Closed;
    // A missed or declined incoming leaves the brick as it was: closed
    // stays closed so a ring you ignored does not open the phone.
    if (h == PhoneHang::Missed || h == PhoneHang::Declined)
        m_phase = PhonePhase::Closed;
    if (h == PhoneHang::Rejected)
        m_phase = PhonePhase::Idle;
}

bool Phone::toggle() {
    if (m_phase == PhonePhase::Closed) return open();
    if (m_phase == PhonePhase::Idle)   return close();
    return false;
}

bool Phone::open() {
    if (m_phase == PhonePhase::Ringing || m_phase == PhonePhase::Call ||
        m_phase == PhonePhase::Dialing)
        return false;
    m_phase = PhonePhase::Idle;
    m_hang = PhoneHang::None;
    return true;
}

bool Phone::close() {
    if (m_phase == PhonePhase::Call || m_phase == PhonePhase::Dialing ||
        m_phase == PhonePhase::Ringing)
        return false;
    m_phase = PhonePhase::Closed;
    return true;
}

bool Phone::callSelected() {
    if (m_phase == PhonePhase::Call || m_phase == PhonePhase::Dialing ||
        m_phase == PhonePhase::Ringing) {
        m_hang = PhoneHang::Busy;
        return false;
    }
    if (m_phase == PhonePhase::Closed) return false;
    if (m_n <= 0) return false;
    if (refused(m_sel, m_stars)) {
        m_hang = PhoneHang::Rejected;
        return false;
    }
    m_other = m_sel;
    m_t = 0.0f;
    m_hang = PhoneHang::None;
    m_phase = PhonePhase::Dialing;
    return true;
}

bool Phone::ring(int contact) {
    if (contact < 0 || contact >= m_n) return false;
    if (m_phase == PhonePhase::Call || m_phase == PhonePhase::Dialing ||
        m_phase == PhonePhase::Ringing) {
        m_hang = PhoneHang::Busy;
        return false;
    }
    m_other = contact;
    m_sel = contact;
    m_t = 0.0f;
    m_hang = PhoneHang::None;
    m_phase = PhonePhase::Ringing;
    return true;
}

bool Phone::answer() {
    if (m_phase != PhonePhase::Ringing) return false;
    connect();
    return true;
}

bool Phone::decline() {
    if (m_phase != PhonePhase::Ringing) return false;
    endCall(PhoneHang::Declined);
    return true;
}

bool Phone::hangup() {
    if (m_phase != PhonePhase::Call && m_phase != PhonePhase::Dialing)
        return false;
    endCall(PhoneHang::Hangup);
    return true;
}

void Phone::update(float dt, int stars) {
    if (dt < 0.0f) dt = 0.0f;
    m_stars = stars > 0 ? stars : 0;

    if (m_phase == PhonePhase::Dialing) {
        m_t += dt;
        if (refused(m_other, m_stars)) {
            endCall(PhoneHang::Rejected);
            return;
        }
        const float need = cfg.dialSeconds > 1.0e-3f ? cfg.dialSeconds : 1.0e-3f;
        if (m_t >= need) connect();
        return;
    }

    if (m_phase == PhonePhase::Ringing) {
        m_t += dt;
        const float need = cfg.ringSeconds > 1.0e-3f ? cfg.ringSeconds : 1.0e-3f;
        if (m_t >= need) endCall(PhoneHang::Missed);
        return;
    }

    if (m_phase == PhonePhase::Call) {
        m_t += dt;
        float need = 4.0f;
        if (m_other >= 0 && m_other < m_n) need = m_book[m_other].talkFor;
        if (need < 0.15f) need = 0.15f;
        if (m_t >= need) endCall(PhoneHang::Done);
    }
}

float Phone::callT() const {
    if (m_phase == PhonePhase::Dialing) {
        const float need = cfg.dialSeconds > 1.0e-3f ? cfg.dialSeconds : 1.0e-3f;
        return saturate(m_t / need);
    }
    if (m_phase != PhonePhase::Call) return 0.0f;
    float need = 4.0f;
    if (m_other >= 0 && m_other < m_n) need = m_book[m_other].talkFor;
    if (need < 0.15f) need = 0.15f;
    return saturate(m_t / need);
}

float Phone::ringT() const {
    if (m_phase != PhonePhase::Ringing) return 0.0f;
    const float need = cfg.ringSeconds > 1.0e-3f ? cfg.ringSeconds : 1.0e-3f;
    return saturate(m_t / need);
}

bool Phone::consumePin(Vec3& out) {
    if (!m_pinReady) return false;
    out = m_pin;
    m_pinReady = false;
    return true;
}

const char* Phone::prompt() const {
    static char buf[72];
    const char* who = (m_other >= 0 && m_other < m_n) ? m_book[m_other].name
                    : (m_sel >= 0 && m_sel < m_n)     ? m_book[m_sel].name
                    : "phone";
    switch (m_phase) {
        case PhonePhase::Closed:
            return "phone";
        case PhonePhase::Idle:
            if (m_hang == PhoneHang::Rejected) {
                std::snprintf(buf, sizeof(buf), "%s  refused", who);
                return buf;
            }
            std::snprintf(buf, sizeof(buf), "phone  %s", who);
            return buf;
        case PhonePhase::Dialing:
            std::snprintf(buf, sizeof(buf), "calling  %s", who);
            return buf;
        case PhonePhase::Ringing:
            std::snprintf(buf, sizeof(buf), "incoming  %s", who);
            return buf;
        case PhonePhase::Call:
            std::snprintf(buf, sizeof(buf), "on call  %s", who);
            return buf;
        default:
            return "phone";
    }
}

} // namespace pm
