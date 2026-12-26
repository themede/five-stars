#include "Session.h"
#include <cstdio>
#include <cstring>

namespace pm {

const char* onlinePhaseName(OnlinePhase p) {
    switch (p) {
    case OnlinePhase::Hosting:  return "hosting";
    case OnlinePhase::Joining:  return "joining";
    case OnlinePhase::Browsing: return "browsing";
    case OnlinePhase::InCity:   return "online";
    case OnlinePhase::Failed:   return "failed";
    default:                    return "offline";
    }
}

void Session::setName(const char* name) {
    onlineCopyName(m_name, (name && name[0]) ? name : "Player");
}

void Session::setAnchor(const Vec3& pos, float yaw) {
    m_anchor = pos;
    m_anchorYaw = yaw;
}

void Session::setClock(float hours) {
    m_clock = hours;
}

void Session::setWeather(uint8_t kind) {
    m_weather = kind;
}

void Session::setStatus(const char* s) {
    if (!s) { m_status[0] = 0; return; }
    int i = 0;
    for (; s[i] && i < 79; ++i) m_status[i] = s[i];
    m_status[i] = 0;
}

void Session::clearSlots() {
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        m_slot[i] = OnlinePeer();
        m_slot[i].id = (uint8_t)i;
    }
}

void Session::fail(const char* why) {
    setStatus(why);
    m_sock.close();
    m_phase = OnlinePhase::Failed;
}

int Session::freeSlot() const {
    for (int i = 1; i < kOnlineMaxPeers; ++i)
        if (!m_slot[i].alive) return i;
    return -1;
}

int Session::findAddr(uint32_t ip, uint16_t port) const {
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_slot[i].alive && m_slot[i].ip == ip && m_slot[i].port == port)
            return i;
    return -1;
}

const OnlinePeer* Session::peer(int id) const {
    if (id < 0 || id >= kOnlineMaxPeers) return nullptr;
    const OnlinePeer& p = m_slot[id];
    return p.alive ? &p : nullptr;
}

int Session::remoteCount() const {
    int n = 0;
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_slot[i].alive && i != m_self) ++n;
    return n;
}

const OnlinePeer* Session::remote(int i) const {
    int k = 0;
    for (int s = 0; s < kOnlineMaxPeers; ++s) {
        if (!m_slot[s].alive || s == m_self) continue;
        if (k == i) return &m_slot[s];
        ++k;
    }
    return nullptr;
}

void Session::fillWelcome(WelcomeInfo& w, int slot) const {
    w.yourId = (uint8_t)slot;
    onlineCopyName(w.hostName, m_name);
    w.spawn = m_anchor + onlineSpawnOffset(slot);
    w.spawnYaw = m_anchorYaw;
    w.timeOfDay = m_clock;
    w.weather = m_weather;
}

bool Session::host(uint16_t port, const char* name) {
    leave();
    setName(name);
    if (!m_sock.open(port ? port : kOnlinePort)) {
        fail("could not bind port");
        return false;
    }
    m_phase = OnlinePhase::Hosting;
    m_self = 0;
    m_time = 0.0f;
    m_seq = 1;
    m_sendAcc = 0.0f;
    m_localIp = UdpSocket::localIPv4();
    m_slot[0].alive = true;
    m_slot[0].id = 0;
    onlineCopyName(m_slot[0].name, m_name);
    char ip[32];
    UdpSocket::formatIPv4(m_localIp, ip, 32);
    char line[80];
    std::snprintf(line, sizeof(line), "host %s:%u", ip, (unsigned)m_sock.port());
    setStatus(line);
    return true;
}

bool Session::join(uint32_t ip, uint16_t port, const char* name) {
    leave();
    setName(name);
    if (!ip) {
        fail("bad address");
        return false;
    }
    if (!m_sock.open(0)) {
        fail("could not open socket");
        return false;
    }
    m_phase = OnlinePhase::Joining;
    m_self = -1;
    m_hostIp = ip;
    m_hostPort = port ? port : kOnlinePort;
    m_time = 0.0f;
    m_seq = 1;
    m_retry = 0.0f;
    m_tryFor = 0.0f;
    m_localIp = UdpSocket::localIPv4();
    sendHello();
    char ipbuf[32];
    UdpSocket::formatIPv4(m_hostIp, ipbuf, 32);
    char line[80];
    std::snprintf(line, sizeof(line), "joining %s:%u", ipbuf, (unsigned)m_hostPort);
    setStatus(line);
    return true;
}

bool Session::browseLan(const char* name) {
    leave();
    setName(name);
    if (!m_sock.open(0)) {
        fail("could not open socket");
        return false;
    }
    m_phase = OnlinePhase::Browsing;
    m_self = -1;
    m_time = 0.0f;
    m_seq = 1;
    m_retry = 0.0f;
    m_tryFor = 0.0f;
    m_localIp = UdpSocket::localIPv4();
    sendDiscover();
    setStatus("searching lan");
    return true;
}

void Session::leave() {
    if (m_sock.valid() && (m_phase == OnlinePhase::Hosting ||
                           m_phase == OnlinePhase::InCity)) {
        uint8_t buf[kOnlinePktMax];
        const int n = wrLeave(buf, kOnlinePktMax, m_seq++,
                              m_self >= 0 ? (uint8_t)m_self : 0xFF);
        if (n > 0) {
            if (m_phase == OnlinePhase::Hosting)
                sendToAll(buf, n, m_self);
            else if (m_hostIp)
                sendTo(m_hostIp, m_hostPort, buf, n);
        }
    }
    m_sock.close();
    clearSlots();
    m_phase = OnlinePhase::Off;
    m_self = 0;
    m_hitN = 0;
    m_spawnReady = false;
    m_timeReady = false;
    m_worldReady = false;
    m_worldAcc = 0.0f;
    setStatus("offline");
}

void Session::sendTo(uint32_t ip, uint16_t port, const uint8_t* d, int n) {
    if (n > 0) m_sock.sendTo(ip, port, d, n);
}

void Session::sendToAll(const uint8_t* d, int n, int exceptId) {
    if (m_phase != OnlinePhase::Hosting) return;
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        if (!m_slot[i].alive || i == exceptId || i == 0) continue;
        if (!m_slot[i].ip) continue;
        sendTo(m_slot[i].ip, m_slot[i].port, d, n);
    }
}

void Session::sendHello() {
    uint8_t buf[kOnlinePktMax];
    const int n = wrHello(buf, kOnlinePktMax, m_seq++, m_name);
    if (n > 0) sendTo(m_hostIp, m_hostPort, buf, n);
}

void Session::sendDiscover() {
    uint8_t buf[kOnlinePktMax];
    const int n = wrDiscover(buf, kOnlinePktMax, m_seq++);
    if (n > 0) m_sock.broadcast(kOnlinePort, buf, n);
}

void Session::sendRoster() {
    if (m_phase != OnlinePhase::Hosting) return;
    uint8_t ids[kOnlineMaxPeers];
    char names[kOnlineMaxPeers][kOnlineName];
    int n = 0;
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        if (!m_slot[i].alive) continue;
        ids[n] = (uint8_t)i;
        onlineCopyName(names[n], i == 0 ? m_name : m_slot[i].name);
        ++n;
    }
    uint8_t buf[kOnlinePktMax];
    const int sz = wrRoster(buf, kOnlinePktMax, m_seq++, n, ids, names);
    if (sz > 0) sendToAll(buf, sz, -1);
}

void Session::sendWorld() {
    if (m_phase != OnlinePhase::Hosting) return;
    uint8_t buf[kOnlinePktMax];
    const int n = wrWorld(buf, kOnlinePktMax, m_seq++, m_clock, m_weather);
    if (n > 0) sendToAll(buf, n, -1);
}

void Session::takeRoster(int count, const uint8_t* ids, const char names[][kOnlineName]) {
    if (m_phase == OnlinePhase::Hosting) return;
    if (!ids || !names || count < 0) return;
    for (int i = 0; i < count; ++i) {
        const int id = (int)ids[i];
        if (id < 0 || id >= kOnlineMaxPeers) continue;
        if (id == m_self) continue;
        onlineCopyName(m_slot[id].name, names[i]);
        m_slot[id].id = (uint8_t)id;
    }
}

void Session::takeWorld(float hours, uint8_t weather) {
    if (m_phase == OnlinePhase::Hosting) return;
    m_worldHours = hours;
    m_worldWeather = weather;
    m_worldReady = true;
    m_timeHours = hours;
    m_timeReady = true;
}

void Session::publish(const OnlinePose& me) {
    m_local = me;
    if (!m_sock.valid()) return;
    if (m_phase != OnlinePhase::Hosting && m_phase != OnlinePhase::InCity) return;
    if (m_self < 0) return;

    const float period = 1.0f / kSendHz;
    if (m_sendAcc < period) return;
    m_sendAcc -= period;
    if (m_sendAcc > period) m_sendAcc = 0.0f;

    uint8_t buf[kOnlinePktMax];
    const int n = wrState(buf, kOnlinePktMax, m_seq++, (uint8_t)m_self, m_local);
    if (n <= 0) return;
    if (m_phase == OnlinePhase::Hosting)
        sendToAll(buf, n, m_self);
    else
        sendTo(m_hostIp, m_hostPort, buf, n);
}

void Session::sendHit(uint8_t targetId, float damage, const Vec3& at) {
    if (!active() || m_self < 0 || damage <= 0.0f) return;
    uint8_t buf[kOnlinePktMax];
    const int n = wrHit(buf, kOnlinePktMax, m_seq++, (uint8_t)m_self,
                        targetId, damage, at);
    if (n <= 0) return;
    if (m_phase == OnlinePhase::Hosting)
        takeHit((uint8_t)m_self, targetId, damage, at);
    else
        sendTo(m_hostIp, m_hostPort, buf, n);
}

bool Session::consumeHit(OnlineHit& out) {
    if (m_hitN <= 0) return false;
    out = m_hits[0];
    for (int i = 1; i < m_hitN; ++i) m_hits[i - 1] = m_hits[i];
    --m_hitN;
    return true;
}

bool Session::consumeSpawn(Vec3& pos, float& yaw) {
    if (!m_spawnReady) return false;
    pos = m_spawn;
    yaw = m_spawnYaw;
    m_spawnReady = false;
    return true;
}

bool Session::consumeTime(float& hours) {
    if (!m_timeReady) return false;
    hours = m_timeHours;
    m_timeReady = false;
    return true;
}

bool Session::consumeWorld(float& hours, uint8_t& weather) {
    if (!m_worldReady) return false;
    hours = m_worldHours;
    weather = m_worldWeather;
    m_worldReady = false;
    return true;
}

void Session::rememberSnap(int id, uint16_t seq, const OnlinePose& p) {
    if (id < 0 || id >= kOnlineMaxPeers) return;
    OnlinePeer& s = m_slot[id];
    if (s.hasSnap && !onlineSeqNewer(seq, s.lastSeq)) return;
    if (s.hasSnap) {
        s.snap[0] = s.snap[1];
        s.snapT[0] = s.snapT[1];
    } else {
        s.snap[0] = p;
        s.snapT[0] = m_time;
    }
    s.snap[1] = p;
    s.snapT[1] = m_time;
    s.lastSeq = seq;
    s.hasSnap = true;
    s.lastHeard = m_time;
    s.alive = true;
    s.id = (uint8_t)id;
}

bool Session::sample(int id, OnlinePose& out, float delay) const {
    if (id < 0 || id >= kOnlineMaxPeers) return false;
    const OnlinePeer& s = m_slot[id];
    if (!s.alive || !s.hasSnap) return false;
    const float t = m_time - delay;
    if (t <= s.snapT[0] || s.snapT[1] <= s.snapT[0] + 1e-5f) {
        out = s.snap[1];
        return true;
    }
    if (t >= s.snapT[1]) {
        const float extra = clampf(t - s.snapT[1], 0.0f, kExtraMax);
        out = onlineExtrapolate(s.snap[1], extra);
        return true;
    }
    const float u = (t - s.snapT[0]) / (s.snapT[1] - s.snapT[0]);
    out = onlineLerp(s.snap[0], s.snap[1], u);
    return true;
}

void Session::dropSlot(int id, bool tell) {
    if (id <= 0 || id >= kOnlineMaxPeers) return;
    if (!m_slot[id].alive) return;
    if (tell && m_phase == OnlinePhase::Hosting) {
        uint8_t buf[kOnlinePktMax];
        const int n = wrLeave(buf, kOnlinePktMax, m_seq++, (uint8_t)id);
        if (n > 0) sendToAll(buf, n, id);
    }
    m_slot[id] = OnlinePeer();
    m_slot[id].id = (uint8_t)id;
}

void Session::takeHello(uint32_t ip, uint16_t port, const char* name) {
    if (m_phase != OnlinePhase::Hosting) return;
    int slot = findAddr(ip, port);
    if (slot < 0) {
        slot = freeSlot();
        if (slot < 0) {                            // told so, not left to wait for nothing
            uint8_t no[kOnlinePktMax];
            const int len = wrLeave(no, kOnlinePktMax, m_seq++, 0);
            if (len > 0) sendTo(ip, port, no, len);
            return;
        }
    }
    OnlinePeer& p = m_slot[slot];
    p.alive = true;
    p.id = (uint8_t)slot;
    p.ip = ip;
    p.port = port;
    p.lastHeard = m_time;
    onlineCopyName(p.name, name);

    WelcomeInfo w;
    fillWelcome(w, slot);
    uint8_t buf[kOnlinePktMax];
    const int n = wrWelcome(buf, kOnlinePktMax, m_seq++, w);
    if (n > 0) sendTo(ip, port, buf, n);
    sendRoster();
    sendWorld();
}

void Session::takeState(uint8_t sender, uint16_t seq, const OnlinePose& p,
                        uint32_t ip, uint16_t port) {
    if (sender >= kOnlineMaxPeers) return;
    if ((int)sender == m_self) return;

    if (m_phase == OnlinePhase::Hosting) {
        if (!m_slot[sender].alive) return;
        // The address on a State is the owner. Keep it fresh so a client
        // that changed ports (some NATs do) still gets the next pose.
        if (ip) {
            m_slot[sender].ip = ip;
            m_slot[sender].port = port;
        }
        rememberSnap(sender, seq, p);
        uint8_t buf[kOnlinePktMax];
        const int n = wrState(buf, kOnlinePktMax, seq, sender, p);
        if (n > 0) sendToAll(buf, n, sender);
        return;
    }

    if (m_phase == OnlinePhase::InCity)
        rememberSnap(sender, seq, p);
}

void Session::takeHit(uint8_t src, uint8_t target, float damage, const Vec3& at) {
    if (m_phase == OnlinePhase::Hosting) {
        uint8_t buf[kOnlinePktMax];
        const int n = wrHit(buf, kOnlinePktMax, m_seq++, src, target, damage, at);
        if (n > 0) sendToAll(buf, n, -1);
    }
    if ((int)target != m_self || m_self < 0) return;
    if (m_hitN >= 4) {
        for (int i = 1; i < 4; ++i) m_hits[i - 1] = m_hits[i];
        m_hitN = 3;
    }
    m_hits[m_hitN].src = src;
    m_hits[m_hitN].damage = damage;
    m_hits[m_hitN].at = at;
    ++m_hitN;
}

void Session::pump(float dt) {
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.25f) dt = 0.25f;
    m_time += dt;
    m_sendAcc += dt;

    if (!m_sock.valid()) return;

    if (m_phase == OnlinePhase::Joining) {
        m_tryFor += dt;
        m_retry += dt;
        if (m_tryFor > kHelloGiveUp) {
            fail("join timed out");
            return;
        }
        if (m_retry >= kHelloRetry) {
            m_retry = 0.0f;
            sendHello();
        }
    } else if (m_phase == OnlinePhase::Browsing) {
        m_tryFor += dt;
        m_retry += dt;
        if (m_tryFor > kHelloGiveUp) {
            fail("no host on lan");
            return;
        }
        if (m_retry >= kBrowseRetry) {
            m_retry = 0.0f;
            sendDiscover();
        }
    }

    for (;;) {
        uint8_t buf[kOnlinePktMax];
        uint32_t ip = 0;
        uint16_t port = 0;
        const int n = m_sock.recvFrom(buf, kOnlinePktMax, ip, port);
        if (n == 0) break;
        if (n < 0) break;

        Pkt type = Pkt::Hello;
        uint16_t seq = 0;
        uint8_t sender = 0;
        int at = rdHeader(buf, n, type, seq, sender);
        if (at < 0) continue;

        switch (type) {
        case Pkt::Hello: {
            char name[kOnlineName];
            if (rdHello(buf, n, at, name) < 0) break;
            takeHello(ip, port, name);
            break;
        }
        case Pkt::Welcome: {
            if (m_phase != OnlinePhase::Joining) break;
            WelcomeInfo w;
            if (rdWelcome(buf, n, at, w) < 0) break;
            if (w.yourId >= kOnlineMaxPeers) break;
            m_self = (int)w.yourId;
            m_hostIp = ip;
            m_hostPort = port;
            m_slot[0].alive = true;
            m_slot[0].id = 0;
            m_slot[0].ip = ip;
            m_slot[0].port = port;
            m_slot[0].lastHeard = m_time;
            onlineCopyName(m_slot[0].name, w.hostName);
            m_spawn = w.spawn;
            m_spawnYaw = w.spawnYaw;
            m_spawnReady = true;
            m_timeHours = w.timeOfDay;
            m_timeReady = true;
            m_worldHours = w.timeOfDay;
            m_worldWeather = w.weather;
            m_worldReady = true;
            m_phase = OnlinePhase::InCity;
            char line[80];
            std::snprintf(line, sizeof(line), "online as %s", m_name);
            setStatus(line);
            break;
        }
        case Pkt::State: {
            OnlinePose p;
            if (rdState(buf, n, at, p) < 0) break;
            takeState(sender, seq, p, ip, port);
            break;
        }
        case Pkt::Leave: {
            if (m_phase == OnlinePhase::Hosting) {
                const int who = findAddr(ip, port);
                if (who > 0) dropSlot(who, true);
            } else if (sender < kOnlineMaxPeers && (int)sender != m_self) {
                dropSlot(sender, false);
                if (sender == 0) fail(m_phase == OnlinePhase::Joining ? "the city is full" : "host left");
            }
            break;
        }
        case Pkt::Discover: {
            if (m_phase != OnlinePhase::Hosting) break;
            uint8_t out[kOnlinePktMax];
            const uint8_t players = (uint8_t)(remoteCount() + 1);
            int on = wrAnnounce(out, kOnlinePktMax, m_seq++, m_name,
                                players, m_sock.port());
            on = wrCard(out, kOnlinePktMax, on, m_card);
            if (on > 0) sendTo(ip, port, out, on);
            break;
        }
        case Pkt::Announce: {
            if (m_phase != OnlinePhase::Browsing) break;
            char name[kOnlineName];
            uint8_t players = 0;
            uint16_t hostPort = 0;
            if (rdAnnounce(buf, n, at, name, players, hostPort) < 0) break;
            if (!hostPort) hostPort = kOnlinePort;
            // Same socket, now it has someone to Hello.
            m_phase = OnlinePhase::Joining;
            m_hostIp = ip;
            m_hostPort = hostPort;
            m_retry = 0.0f;
            m_tryFor = 0.0f;
            sendHello();
            char ipbuf[32];
            UdpSocket::formatIPv4(ip, ipbuf, 32);
            char line[80];
            std::snprintf(line, sizeof(line), "joining %s:%u",
                          ipbuf, (unsigned)hostPort);
            setStatus(line);
            break;
        }
        case Pkt::Hit: {
            uint8_t target = 0;
            float dmg = 0.0f;
            Vec3 where;
            if (rdHit(buf, n, at, target, dmg, where) < 0) break;
            takeHit(sender, target, dmg, where);
            break;
        }
        case Pkt::Roster: {
            int count = 0;
            uint8_t ids[kOnlineMaxPeers] = {};
            char names[kOnlineMaxPeers][kOnlineName] = {};
            if (rdRoster(buf, n, at, count, ids, names) < 0) break;
            takeRoster(count, ids, names);
            break;
        }
        case Pkt::World: {
            float hours = 0.0f;
            uint8_t weather = 0;
            if (rdWorld(buf, n, at, hours, weather) < 0) break;
            takeWorld(hours, weather);
            break;
        }
        }
    }

    if (m_phase == OnlinePhase::Hosting || m_phase == OnlinePhase::InCity) {
        for (int i = 0; i < kOnlineMaxPeers; ++i) {
            if (!m_slot[i].alive || i == m_self) continue;
            if (m_time - m_slot[i].lastHeard <= kTimeout) continue;
            if (m_phase == OnlinePhase::InCity && i == 0) {
                fail("host silent");
                return;
            }
            dropSlot(i, m_phase == OnlinePhase::Hosting);
        }
    }

    if (m_phase == OnlinePhase::Hosting) {
        m_worldAcc += dt;
        if (m_worldAcc >= 0.50f) {
            m_worldAcc = 0.0f;
            sendWorld();
        }
        char ip[32];
        UdpSocket::formatIPv4(m_localIp, ip, 32);
        char line[80];
        std::snprintf(line, sizeof(line), "host %s:%u  %d in city",
                      ip, (unsigned)m_sock.port(), remoteCount() + 1);
        setStatus(line);
    } else if (m_phase == OnlinePhase::InCity) {
        char line[80];
        std::snprintf(line, sizeof(line), "online %d  %s",
                      remoteCount() + 1, m_name);
        setStatus(line);
    }
}

} // namespace pm
