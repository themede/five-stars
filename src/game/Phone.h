// =============================================================================
//  Phone.h - the brick in the pocket.
//
//  Talk is a volume you walk into. Wanted is heat. Taxi is a wave at a cab.
//  None of those is a number you carry that can ring while you are somewhere
//  else. A GTA phone is a contact list, a ring you can miss, a call that
//  lasts a known time, and a pin they drop on the map when they hang up.
//
//  This is that brick:
//
//      Closed    in the pocket. Incoming still rings; outgoing will not start.
//      Idle      open, browsing. Cycle the list. Call the selected name.
//      Dialing   outgoing connect. They can still refuse (stars, dead line).
//      Ringing   somebody called you. Answer, decline, or let it die (missed).
//      Call      connected. Timer runs. A pin may be waiting when it ends.
//
//  Nobody here draws an LCD or plays a ringtone. The readout is phase, the
//  selected name, a prompt, and consumePin(). Minimap, if it wants the pin,
//  reads that once. Units: seconds, metres. Same LH coords as the rest.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

enum class PhonePhase : uint8_t {
    Closed = 0,
    Idle,
    Dialing,
    Ringing,
    Call
};

enum class PhoneHang : uint8_t {
    None = 0,
    Done,       // they finished talking
    Hangup,     // you cut it
    Declined,   // you refused an incoming
    Missed,     // it rang out
    Busy,       // already on a line
    Rejected    // they will not talk (stars, or a dead contact)
};

struct PhoneContact {
    const char* name = "unknown";
    Vec3  pin;
    bool  dropsPin = false;     // after a finished call they send a waypoint
    int   maxStars = 5;         // hotter than this and they refuse
    float talkFor  = 4.0f;      // seconds once connected
    bool  canCall  = true;      // false: incoming-only / disconnected
};

struct PhoneConfig {
    float dialSeconds = 0.85f;
    float ringSeconds = 4.20f;
};

const char* phonePhaseName(PhonePhase p);
const char* phoneHangName(PhoneHang h);

class Phone {
public:
    PhoneConfig cfg;

    void reset();

    int  addContact(const PhoneContact& c);
    int  contactCount() const { return m_n; }
    const PhoneContact& contact(int i) const;
    int  selected() const { return m_sel; }
    void cycle(int dir);

    void update(float dt, int stars);

    bool toggle();
    bool open();
    bool close();
    bool opened() const { return m_phase != PhonePhase::Closed; }

    // Outgoing. False if closed, already on a line, empty book, or they
    // refuse. A refuse still leaves lastHang == Rejected.
    bool callSelected();
    // Incoming. False if the index is bad or we are already on a line
    // (lastHang == Busy). A closed phone still rings.
    bool ring(int contact);

    bool answer();
    bool decline();
    bool hangup();

    PhonePhase phase() const { return m_phase; }
    PhoneHang  lastHang() const { return m_hang; }
    int   other() const { return m_other; }     // who is on the line, or -1
    float callT() const;                        // 0..1 while Dialing / Call
    float ringT() const;                        // 0..1 while Ringing
    bool  missed() const { return m_hang == PhoneHang::Missed; }

    // True once after a finished call whose contact drops a pin.
    bool  consumePin(Vec3& out);

    const char* prompt() const;

    static constexpr int kMaxContacts = 12;

private:
    void connect();
    bool refused(int i, int stars) const;
    void endCall(PhoneHang h);

    PhonePhase m_phase = PhonePhase::Closed;
    PhoneHang  m_hang  = PhoneHang::None;
    PhoneContact m_book[kMaxContacts];
    int   m_n = 0;
    int   m_sel = 0;
    int   m_other = -1;
    int   m_stars = 0;
    float m_t = 0.0f;
    bool  m_pinReady = false;
    Vec3  m_pin;
};

} // namespace pm
