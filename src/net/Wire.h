// =============================================================================
//  Wire.h - the bytes two cities send each other.
//
//  The town is already the same on every machine: Greenwich Village is code,
//  not a map file. What was missing is the other body. This is that body as
//  numbers: who is in the session, where their feet are, which way they face,
//  and whether a punch or a round just landed on them.
//
//  UDP, little-endian, one small datagram. No stream, no JSON, no hidden
//  handshake library. A test can pack a pose, unpack it, and ask whether the
//  metres came back. If they did not, nobody is walking the same street.
// =============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include "../core/Math.h"

namespace pm {

constexpr uint32_t kOnlineMagic   = 0x31304D50u;   // 'PM01' little-endian
constexpr uint8_t  kOnlineVersion = 1;
constexpr int      kOnlineMaxPeers = 8;
constexpr uint16_t kOnlinePort    = 27015;
constexpr int      kOnlineName    = 16;
constexpr int      kOnlinePktMax  = 192;
constexpr int      kOnlineTitle   = 64;            // bytes of UTF-8, the zero included
constexpr int      kOnlineEntity0 = 200;           // weapon-world ids 200..207
constexpr uint8_t  kOnlineOnFoot  = 0xFF;          // State.carKind: not in a car

enum class Pkt : uint8_t {
    Hello    = 1,
    Welcome  = 2,
    State    = 3,
    Leave    = 4,
    Discover = 5,
    Announce = 6,
    Hit      = 7,
    Roster   = 8,
    World    = 9
};

enum OnlineFlag : uint8_t {
    OnlineAim     = 1,
    OnlineDown    = 2,
    OnlineDriving = 4,
    OnlinePunch   = 8,
    OnlineUnarmed = 16
};

struct OnlinePose {
    Vec3    pos;
    Vec3    vel;
    float   yaw    = 0.0f;
    float   health = 100.0f;
    uint8_t gait    = 1;
    uint8_t flags   = 0;
    uint8_t weapon  = 0;
    uint8_t carKind = kOnlineOnFoot;
    uint8_t steer   = 128;             // 0..255 maps to -1..1 at the rim
};

// What a host says about itself to somebody who is still choosing. It follows the
// old Announce, whose readers stop before it; a host that sends none is an older
// game, and its district stays unknown. The launcher reads the same bytes
// (launcher/src-tauri/src/servers.rs).
constexpr uint8_t kOnlineDistrictUnknown = 0xFF;
struct ServerCard {
    uint8_t district = kOnlineDistrictUnknown;     // 0 the Village, 1 Times Square, 2 New York
    uint8_t most     = kOnlineMaxPeers;
    char    build[kOnlineName]  = {};              // the version the launcher installed, or empty
    char    title[kOnlineTitle] = {};              // what the player called it, UTF-8
};

struct WelcomeInfo {
    uint8_t yourId = 0;
    char    hostName[kOnlineName] = {};
    Vec3    spawn;
    float   spawnYaw  = 0.0f;
    float   timeOfDay = 15.0f;
    uint8_t weather   = 0;
};

inline void onlineCopyName(char* dst, const char* src) {
    int i = 0;
    if (src) {
        for (; src[i] && i < kOnlineName - 1; ++i) {
            const unsigned char c = (unsigned char)src[i];
            dst[i] = (c >= 32 && c < 127) ? (char)c : '?';
        }
    }
    dst[i] = 0;
    for (; i < kOnlineName; ++i) dst[i] = 0;
}

inline bool onlineSameName(const char* a, const char* b) {
    if (!a || !b) return a == b;
    for (int i = 0; i < kOnlineName; ++i) {
        if (a[i] != b[i]) return false;
        if (!a[i]) return true;
    }
    return true;
}

// Slot 0 is the host, on the village spawn. Everyone else stands a couple of
// metres around that point so two bodies do not start inside each other.
inline Vec3 onlineSpawnOffset(int slot) {
    const float a = (float)slot * 0.70f;
    return Vec3(std::sin(a), 0.0f, std::cos(a)) * 2.20f;
}

inline uint8_t onlineSteerU8(float steer01) {
    return (uint8_t)std::lround(clampf(steer01 * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
}
inline float onlineSteerF(uint8_t u) {
    return (u / 255.0f) * 2.0f - 1.0f;
}

// A colour that is the name, so two people do not share a paint by accident.
inline Vec3 onlinePaint(const char* name) {
    uint32_t h = 2166136261u;
    if (name) {
        for (int i = 0; name[i]; ++i)
            h = (h ^ (uint8_t)name[i]) * 16777619u;
    }
    return Vec3(0.28f + ((h       ) & 255u) / 255.0f * 0.55f,
                0.28f + ((h >>  8) & 255u) / 255.0f * 0.55f,
                0.28f + ((h >> 16) & 255u) / 255.0f * 0.55f);
}

inline OnlinePose onlineLerp(const OnlinePose& a, const OnlinePose& b, float t) {
    t = saturate(t);
    OnlinePose o = b;
    o.pos = a.pos + (b.pos - a.pos) * t;
    o.vel = a.vel + (b.vel - a.vel) * t;
    o.yaw = a.yaw + wrapPi(b.yaw - a.yaw) * t;
    o.health = lerpf(a.health, b.health, t);
    o.steer = (uint8_t)std::lround(lerpf((float)a.steer, (float)b.steer, t));
    return o;
}

inline OnlinePose onlineExtrapolate(const OnlinePose& s, float dt) {
    OnlinePose o = s;
    o.pos = s.pos + s.vel * dt;
    return o;
}

// ---- byte IO --------------------------------------------------------------
// Offset in, offset out. -1 means the buffer ran out. Every field is written
// little-endian so a test on this machine is the same packet the wire carries.

inline int wrU8(uint8_t* d, int cap, int at, uint8_t v) {
    if (at < 0 || at + 1 > cap) return -1;
    d[at] = v;
    return at + 1;
}
inline int wrU16(uint8_t* d, int cap, int at, uint16_t v) {
    if (at < 0 || at + 2 > cap) return -1;
    d[at] = (uint8_t)(v & 0xFF);
    d[at + 1] = (uint8_t)((v >> 8) & 0xFF);
    return at + 2;
}
inline int wrU32(uint8_t* d, int cap, int at, uint32_t v) {
    if (at < 0 || at + 4 > cap) return -1;
    d[at]     = (uint8_t)(v & 0xFF);
    d[at + 1] = (uint8_t)((v >> 8) & 0xFF);
    d[at + 2] = (uint8_t)((v >> 16) & 0xFF);
    d[at + 3] = (uint8_t)((v >> 24) & 0xFF);
    return at + 4;
}
inline int wrF32(uint8_t* d, int cap, int at, float v) {
    uint32_t u = 0;
    std::memcpy(&u, &v, 4);
    return wrU32(d, cap, at, u);
}
inline int wrVec3(uint8_t* d, int cap, int at, const Vec3& v) {
    at = wrF32(d, cap, at, v.x);
    at = wrF32(d, cap, at, v.y);
    return wrF32(d, cap, at, v.z);
}
inline int wrName(uint8_t* d, int cap, int at, const char* name) {
    if (at < 0 || at + kOnlineName > cap) return -1;
    char tmp[kOnlineName];
    onlineCopyName(tmp, name);
    std::memcpy(d + at, tmp, kOnlineName);
    return at + kOnlineName;
}

inline int rdU8(const uint8_t* d, int n, int at, uint8_t& v) {
    if (at < 0 || at + 1 > n) return -1;
    v = d[at];
    return at + 1;
}
inline int rdU16(const uint8_t* d, int n, int at, uint16_t& v) {
    if (at < 0 || at + 2 > n) return -1;
    v = (uint16_t)d[at] | ((uint16_t)d[at + 1] << 8);
    return at + 2;
}
inline int rdU32(const uint8_t* d, int n, int at, uint32_t& v) {
    if (at < 0 || at + 4 > n) return -1;
    v = (uint32_t)d[at]
      | ((uint32_t)d[at + 1] << 8)
      | ((uint32_t)d[at + 2] << 16)
      | ((uint32_t)d[at + 3] << 24);
    return at + 4;
}
inline int rdF32(const uint8_t* d, int n, int at, float& v) {
    uint32_t u = 0;
    at = rdU32(d, n, at, u);
    if (at < 0) return -1;
    std::memcpy(&v, &u, 4);
    return at;
}
inline int rdVec3(const uint8_t* d, int n, int at, Vec3& v) {
    at = rdF32(d, n, at, v.x);
    at = rdF32(d, n, at, v.y);
    return rdF32(d, n, at, v.z);
}
inline int rdName(const uint8_t* d, int n, int at, char* name) {
    if (at < 0 || at + kOnlineName > n || !name) return -1;
    std::memcpy(name, d + at, kOnlineName);
    name[kOnlineName - 1] = 0;
    return at + kOnlineName;
}

inline int wrHeader(uint8_t* d, int cap, Pkt type, uint16_t seq, uint8_t sender) {
    int at = wrU32(d, cap, 0, kOnlineMagic);
    at = wrU8(d, cap, at, kOnlineVersion);
    at = wrU8(d, cap, at, (uint8_t)type);
    at = wrU16(d, cap, at, seq);
    at = wrU8(d, cap, at, sender);
    return wrU8(d, cap, at, 0);
}

inline int rdHeader(const uint8_t* d, int n, Pkt& type, uint16_t& seq, uint8_t& sender) {
    uint32_t magic = 0;
    uint8_t  ver = 0, t = 0, pad = 0;
    int at = rdU32(d, n, 0, magic);
    at = rdU8(d, n, at, ver);
    at = rdU8(d, n, at, t);
    at = rdU16(d, n, at, seq);
    at = rdU8(d, n, at, sender);
    at = rdU8(d, n, at, pad);
    if (at < 0 || magic != kOnlineMagic || ver != kOnlineVersion) return -1;
    type = (Pkt)t;
    return at;
}

inline int wrHello(uint8_t* d, int cap, uint16_t seq, const char* name) {
    int at = wrHeader(d, cap, Pkt::Hello, seq, 0xFF);
    return wrName(d, cap, at, name);
}
inline int rdHello(const uint8_t* d, int n, int at, char* name) {
    return rdName(d, n, at, name);
}

inline int wrWelcome(uint8_t* d, int cap, uint16_t seq, const WelcomeInfo& w) {
    int at = wrHeader(d, cap, Pkt::Welcome, seq, 0);
    at = wrU8(d, cap, at, w.yourId);
    at = wrName(d, cap, at, w.hostName);
    at = wrVec3(d, cap, at, w.spawn);
    at = wrF32(d, cap, at, w.spawnYaw);
    at = wrF32(d, cap, at, w.timeOfDay);
    return wrU8(d, cap, at, w.weather);
}
inline int rdWelcome(const uint8_t* d, int n, int at, WelcomeInfo& w) {
    at = rdU8(d, n, at, w.yourId);
    at = rdName(d, n, at, w.hostName);
    at = rdVec3(d, n, at, w.spawn);
    at = rdF32(d, n, at, w.spawnYaw);
    at = rdF32(d, n, at, w.timeOfDay);
    w.weather = 0;
    if (at < 0) return at;
    if (at >= n) return at;
    return rdU8(d, n, at, w.weather);
}

inline int wrState(uint8_t* d, int cap, uint16_t seq, uint8_t sender, const OnlinePose& p) {
    int at = wrHeader(d, cap, Pkt::State, seq, sender);
    at = wrVec3(d, cap, at, p.pos);
    at = wrVec3(d, cap, at, p.vel);
    at = wrF32(d, cap, at, p.yaw);
    at = wrF32(d, cap, at, p.health);
    at = wrU8(d, cap, at, p.gait);
    at = wrU8(d, cap, at, p.flags);
    at = wrU8(d, cap, at, p.weapon);
    at = wrU8(d, cap, at, p.carKind);
    return wrU8(d, cap, at, p.steer);
}
inline int rdState(const uint8_t* d, int n, int at, OnlinePose& p) {
    at = rdVec3(d, n, at, p.pos);
    at = rdVec3(d, n, at, p.vel);
    at = rdF32(d, n, at, p.yaw);
    at = rdF32(d, n, at, p.health);
    at = rdU8(d, n, at, p.gait);
    at = rdU8(d, n, at, p.flags);
    at = rdU8(d, n, at, p.weapon);
    p.carKind = kOnlineOnFoot;
    p.steer = 128;
    if (at < 0) return at;
    if (at + 2 > n) return at;
    at = rdU8(d, n, at, p.carKind);
    return rdU8(d, n, at, p.steer);
}

inline int wrLeave(uint8_t* d, int cap, uint16_t seq, uint8_t sender) {
    return wrHeader(d, cap, Pkt::Leave, seq, sender);
}

inline int wrDiscover(uint8_t* d, int cap, uint16_t seq) {
    return wrHeader(d, cap, Pkt::Discover, seq, 0xFF);
}

inline int wrAnnounce(uint8_t* d, int cap, uint16_t seq, const char* name,
                      uint8_t players, uint16_t port) {
    int at = wrHeader(d, cap, Pkt::Announce, seq, 0);
    at = wrName(d, cap, at, name);
    at = wrU8(d, cap, at, players);
    return wrU16(d, cap, at, port);
}
inline int rdAnnounce(const uint8_t* d, int n, int at, char* name,
                      uint8_t& players, uint16_t& port) {
    at = rdName(d, n, at, name);
    at = rdU8(d, n, at, players);
    return rdU16(d, n, at, port);
}

inline int wrCard(uint8_t* d, int cap, int at, const ServerCard& c) {
    at = wrU8(d, cap, at, c.district);
    at = wrU8(d, cap, at, c.most);
    at = wrName(d, cap, at, c.build);
    if (at < 0 || at + kOnlineTitle > cap) return -1;
    std::memcpy(d + at, c.title, kOnlineTitle);
    d[at + kOnlineTitle - 1] = 0;
    return at + kOnlineTitle;
}
inline int rdCard(const uint8_t* d, int n, int at, ServerCard& c) {
    c = ServerCard();
    if (at < 0 || at >= n) return at;              // an older game says nothing more
    at = rdU8(d, n, at, c.district);
    at = rdU8(d, n, at, c.most);
    at = rdName(d, n, at, c.build);
    if (at < 0 || at + kOnlineTitle > n) return -1;
    std::memcpy(c.title, d + at, kOnlineTitle);
    c.title[kOnlineTitle - 1] = 0;
    return at + kOnlineTitle;
}

inline int wrHit(uint8_t* d, int cap, uint16_t seq, uint8_t sender,
                 uint8_t target, float damage, const Vec3& atPos) {
    int at = wrHeader(d, cap, Pkt::Hit, seq, sender);
    at = wrU8(d, cap, at, target);
    at = wrF32(d, cap, at, damage);
    return wrVec3(d, cap, at, atPos);
}
inline int rdHit(const uint8_t* d, int n, int at,
                 uint8_t& target, float& damage, Vec3& atPos) {
    at = rdU8(d, n, at, target);
    at = rdF32(d, n, at, damage);
    return rdVec3(d, n, at, atPos);
}

inline int wrRoster(uint8_t* d, int cap, uint16_t seq, int count,
                    const uint8_t* ids, const char names[][kOnlineName]) {
    if (count < 0 || count > kOnlineMaxPeers || !ids || !names) return -1;
    int at = wrHeader(d, cap, Pkt::Roster, seq, 0);
    at = wrU8(d, cap, at, (uint8_t)count);
    for (int i = 0; i < count; ++i) {
        at = wrU8(d, cap, at, ids[i]);
        at = wrName(d, cap, at, names[i]);
    }
    return at;
}
inline int rdRoster(const uint8_t* d, int n, int at, int& count,
                    uint8_t* ids, char names[][kOnlineName]) {
    uint8_t c = 0;
    at = rdU8(d, n, at, c);
    if (at < 0 || c > kOnlineMaxPeers || !ids || !names) return -1;
    count = (int)c;
    for (int i = 0; i < count; ++i) {
        at = rdU8(d, n, at, ids[i]);
        at = rdName(d, n, at, names[i]);
    }
    return at;
}

inline int wrWorld(uint8_t* d, int cap, uint16_t seq, float hours, uint8_t weather) {
    int at = wrHeader(d, cap, Pkt::World, seq, 0);
    at = wrF32(d, cap, at, hours);
    return wrU8(d, cap, at, weather);
}
inline int rdWorld(const uint8_t* d, int n, int at, float& hours, uint8_t& weather) {
    at = rdF32(d, n, at, hours);
    return rdU8(d, n, at, weather);
}

// 16-bit sequence: accept if it is ahead, including wrap.
inline bool onlineSeqNewer(uint16_t incoming, uint16_t last) {
    return (int16_t)(incoming - last) > 0;
}

} // namespace pm
