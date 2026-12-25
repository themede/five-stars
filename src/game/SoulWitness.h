// =============================================================================
//  SoulWitness.h - what those who stood by really saw, and whether they tell the police.
//
//  Forty metres off, at dusk, with the telephone at the ear, a red jacket is "something
//  dark". Whoever was looking the other way has only heard it. So everybody has his own
//  picture, right in some things and wrong in others, and that is what an officer gets
//  from him and what he tells his wife in the evening.
//
//  Whether he rings is another matter: he must be sure enough, not too frightened, not in
//  the player's debt; and with twenty people about, somebody else will surely have rung.
//  Some think better of it in an hour.
//
//      sight()       one soul's picture of one deed
//      rings()       for CityPolice: does this one call, and what does he say
//      officerAsks() a policeman stands before him: and now?
//      take()        those who have thought about it, and go to the police by themselves
// =============================================================================
#pragma once
#include <deque>
#include <string>
#include <vector>
#include "SoulYou.h"

namespace pm {

struct SoulStand {                       // where somebody stood, and what he was at
    Vec3  pos;
    float yaw = 0.0f;
    bool  busy = false;                  // on the telephone, in a talk, at a window
    bool  clear = true;                  // no wall between
};
struct SoulLight { float light = 1.0f, rain = 0.0f, fog = 0.0f; };     // light: 1 day .. 0.4 a lit street at night

struct SoulSight {
    int      soul = -1, fact = -1, deed = -1;        // deed: a number of deed(), or what the caller says
    bool     saw = false;                // else only heard
    float    sure = 0.0f;
    SoulLooks looks;                     // as they have it, right or wrong
    bool     plate = false, face = false;
    bool     wrong = false;              // something in it is not so
    Vec3     where, stood;
    float    away = 0.0f;
    double   at = 0.0;
    enum State : uint8_t { Open = 0, Told, Silent, Thinking } state = Open;
    enum Why : uint8_t { None = 0, Afraid, Fond, Others, Unsure, NoTrust, Busy, Child } why = None;     // Silent: what keeps him from it
    double   again = 0.0;                // Thinking: when he goes
};
const char* soulSilentWhy(SoulSight::Why w);

class SoulWitness {
public:
    void init(Souls& souls, SoulKnow& know, SoulYou& you, uint32_t seed = 0x3177u);
    void update();

    // `grade` 1 a trifle .. 5 murder, `heard` metres it is heard over. -1: neither seen nor heard.
    int  sight(int soul, int fact, int deed, int grade, float heard, const SoulStand& s, const Vec3& where, const Vec3& him, const SoulSeen& as, const SoulLight& l);
    // The last one of theirs about such a deed near there.
    const SoulSight* of(int soul, int deed, double within = 0.2) const;
    const std::vector<SoulSight>& all() const { return m_all; }

    // How likely he is to ring, and what keeps him from it.
    float wants(const SoulSight& s, int grade, int others, bool asked, SoulSight::Why& why) const;
    // The police want to know whether this one is on the telephone. Others: how many stand about.
    bool  rings(int soul, int deed, int grade, int others);
    bool  officerAsks(int soul, SoulSight& out);             // true: he tells; the picture is `out`
    bool  take(SoulSight& out);

    struct Counts { long long sights = 0, heard = 0, wrong = 0, rang = 0, silent = 0, later = 0, asked = 0, told = 0; long long why[8] = {}; } counts;

private:
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }
    SoulSight* find(int soul, int deed, double within);
    void  keepQuiet(SoulSight& s, SoulSight::Why w, int grade);
    Souls* m_souls = nullptr;
    SoulKnow* m_know = nullptr;
    SoulYou* m_you = nullptr;
    uint32_t m_rng = 1;
    std::vector<SoulSight> m_all;
    std::deque<SoulSight>  m_out;
};

} // namespace pm
