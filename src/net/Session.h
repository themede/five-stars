// =============================================================================
//  Session.h - who is in this city, and what they last said they were doing.
//
//  One machine hosts. Everyone else talks only to the host, and the host
//  repeats each pose to the others. That is a star, not a mesh: NAT punches
//  and "who has whose address" stay out of the pose path. The pose itself is
//  still the owner's - the host does not rewind your walk.
//
//  A remote is two snapshots and a clock. Sampling at now minus a tenth of a
//  second is what stops a lost datagram from tearing a stride; extrapolating
//  a little past the newest snapshot is what stops a hitch from freezing
//  someone in the road. Both are numbers a test can ask for.
//
//  Bodies, drawing, fists: not here. Remotes.h reads the sampled pose.
// =============================================================================
#pragma once
#include "Wire.h"
#include "Socket.h"

namespace pm {

enum class OnlinePhase : uint8_t {
    Off = 0,
    Hosting,
    Joining,
    Browsing,
    InCity,
    Failed
};

const char* onlinePhaseName(OnlinePhase p);

struct OnlinePeer {
    char     name[kOnlineName] = {};
    uint8_t  id = 0;
    uint32_t ip = 0;
    uint16_t port = 0;
    float    lastHeard = 0.0f;
    OnlinePose snap[2];
    float    snapT[2] = {};
    uint16_t lastSeq = 0;
    bool     alive = false;
    bool     hasSnap = false;
};

struct OnlineHit {
    uint8_t src = 0;
    float   damage = 0.0f;
    Vec3    at;
};

class Session {
public:
    static constexpr float kSendHz      = 20.0f;
    static constexpr float kInterpDelay = 0.10f;
    static constexpr float kTimeout     = 4.00f;
    static constexpr float kHelloRetry  = 0.40f;
    static constexpr float kHelloGiveUp = 5.00f;
    static constexpr float kBrowseRetry = 0.50f;
    static constexpr float kExtraMax    = 0.15f;

    ~Session() { leave(); }

    void setName(const char* name);
    void setAnchor(const Vec3& pos, float yaw);
    void setClock(float hours);
    void setWeather(uint8_t kind);
    void setCard(const ServerCard& c) { m_card = c; }      // what a list of servers shows

    bool host(uint16_t port, const char* name);
    bool join(uint32_t ip, uint16_t port, const char* name);
    bool browseLan(const char* name);
    void leave();

    void pump(float dt);
    void publish(const OnlinePose& me);
    void sendHit(uint8_t targetId, float damage, const Vec3& at);

    bool consumeHit(OnlineHit& out);
    bool consumeSpawn(Vec3& pos, float& yaw);
    bool consumeTime(float& hours);
    bool consumeWorld(float& hours, uint8_t& weather);

    OnlinePhase phase() const { return m_phase; }
    bool active() const { return m_phase == OnlinePhase::Hosting ||
                                 m_phase == OnlinePhase::InCity; }
    bool hosting() const { return m_phase == OnlinePhase::Hosting; }

    int         selfId() const { return m_self; }
    const char* selfName() const { return m_name; }
    const char* status() const { return m_status; }
    uint16_t    bindPort() const { return m_sock.port(); }
    uint32_t    localIPv4() const { return m_localIp; }
    const OnlinePose& local() const { return m_local; }
    float       time() const { return m_time; }

    int  remoteCount() const;
    const OnlinePeer* remote(int i) const;     // i among live remotes
    const OnlinePeer* peer(int id) const;      // by slot, or null
    bool sample(int id, OnlinePose& out, float delay = kInterpDelay) const;

private:
    void clearSlots();
    void dropSlot(int id, bool tell);
    void rememberSnap(int id, uint16_t seq, const OnlinePose& p);
    void takeHello(uint32_t ip, uint16_t port, const char* name);
    void takeState(uint8_t sender, uint16_t seq, const OnlinePose& p,
                   uint32_t ip, uint16_t port);
    void takeHit(uint8_t src, uint8_t target, float damage, const Vec3& at);
    void sendTo(uint32_t ip, uint16_t port, const uint8_t* d, int n);
    void sendToAll(const uint8_t* d, int n, int exceptId);
    void sendHello();
    void sendDiscover();
    void sendRoster();
    void sendWorld();
    void takeRoster(int count, const uint8_t* ids, const char names[][kOnlineName]);
    void takeWorld(float hours, uint8_t weather);
    void fail(const char* why);
    void setStatus(const char* s);
    int  freeSlot() const;
    int  findAddr(uint32_t ip, uint16_t port) const;
    void fillWelcome(WelcomeInfo& w, int slot) const;

    UdpSocket   m_sock;
    OnlinePhase m_phase = OnlinePhase::Off;
    char        m_name[kOnlineName] = "Player";
    char        m_status[80] = "offline";
    int         m_self = 0;
    uint16_t    m_seq = 1;
    float       m_time = 0.0f;
    float       m_sendAcc = 0.0f;
    float       m_retry = 0.0f;
    float       m_tryFor = 0.0f;
    uint32_t    m_hostIp = 0;
    uint16_t    m_hostPort = kOnlinePort;
    uint32_t    m_localIp = 0;
    Vec3        m_anchor;
    float       m_anchorYaw = 0.0f;
    float       m_clock = 15.0f;
    uint8_t     m_weather = 0;
    ServerCard  m_card;
    float       m_worldAcc = 0.0f;
    bool        m_worldReady = false;
    float       m_worldHours = 15.0f;
    uint8_t     m_worldWeather = 0;
    OnlinePose  m_local;
    OnlinePeer  m_slot[kOnlineMaxPeers];
    bool        m_spawnReady = false;
    Vec3        m_spawn;
    float       m_spawnYaw = 0.0f;
    bool        m_timeReady = false;
    float       m_timeHours = 15.0f;
    OnlineHit   m_hits[4];
    int         m_hitN = 0;
};

} // namespace pm
