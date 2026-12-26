// =============================================================================
//  online_city.cpp - do two sessions share one street?
//
//  The city is the same binary on every machine. These checks are why an
//  online module exists: a pose packed into bytes comes back with the same
//  metres, a host on loopback hands a client a slot, that client's walk
//  shows up on the host, a sample between two snapshots is the midpoint,
//  a silent peer is dropped, and a hit lands on the body it was aimed at.
//
//  No GPU. Two UDP sockets on 127.0.0.1.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\online_city.cpp ^
//       src\net\Socket.cpp src\net\Session.cpp ^
//       /Fobuild\tobj\ /Fe:build\online_city.exe /link ws2_32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/net/Session.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-52s %.4f\n", what, got);
}

static void pumpBoth(Session& a, Session& b, float seconds) {
    const float dt = 1.0f / 60.0f;
    const int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) {
        a.pump(dt);
        b.pump(dt);
    }
}

static OnlinePose at(float x, float z, float yaw) {
    OnlinePose p;
    p.pos = Vec3(x, 0.0f, z);
    p.vel = Vec3();
    p.yaw = yaw;
    p.health = 100.0f;
    p.gait = 1;
    return p;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::printf("[wire is metres]\n");
    {
        uint8_t buf[kOnlinePktMax];
        OnlinePose p = at(12.5f, -3.25f, 0.40f);
        p.vel = Vec3(1.5f, 0.0f, 0.25f);
        p.health = 77.0f;
        p.gait = 2;
        p.flags = OnlineAim | OnlineUnarmed | OnlineDriving;
        p.weapon = 3;
        p.carKind = 2;
        p.steer = 200;
        const int n = wrState(buf, kOnlinePktMax, 7, 1, p);
        check(n > 10, "a state packet has a body", (double)n);
        Pkt type = Pkt::Hello;
        uint16_t seq = 0;
        uint8_t sender = 0;
        int atb = rdHeader(buf, n, type, seq, sender);
        OnlinePose q;
        atb = rdState(buf, n, atb, q);
        check(atb > 0 && type == Pkt::State && sender == 1 && seq == 7,
              "header survives the trip", (double)seq);
        check(std::fabs(q.pos.x - 12.5f) < 1e-5f &&
              std::fabs(q.pos.z + 3.25f) < 1e-5f,
              "position metres come back", q.pos.x);
        check(std::fabs(q.yaw - 0.40f) < 1e-5f, "yaw comes back", q.yaw);
        check(std::fabs(q.health - 77.0f) < 1e-5f, "health comes back", q.health);
        check(q.gait == 2 && q.weapon == 3 && (q.flags & OnlineAim),
              "gait, weapon and flags come back", (double)q.flags);
        check(q.carKind == 2 && q.steer == 200,
              "the car and the rim come back", (double)q.steer);
    }

    std::printf("[welcome names a slot]\n");
    {
        uint8_t buf[kOnlinePktMax];
        WelcomeInfo w;
        w.yourId = 3;
        onlineCopyName(w.hostName, "Anton");
        w.spawn = Vec3(4.0f, 0.0f, 1.0f);
        w.spawnYaw = 1.2f;
        w.timeOfDay = 21.5f;
        w.weather = 5;
        const int n = wrWelcome(buf, kOnlinePktMax, 1, w);
        Pkt type = Pkt::Hello;
        uint16_t seq = 0;
        uint8_t sender = 0;
        int atb = rdHeader(buf, n, type, seq, sender);
        WelcomeInfo r;
        atb = rdWelcome(buf, n, atb, r);
        check(atb > 0 && r.yourId == 3, "assigned slot is 3", (double)r.yourId);
        check(onlineSameName(r.hostName, "Anton"), "host name is Anton", 1.0);
        check(std::fabs(r.timeOfDay - 21.5f) < 1e-5f, "clock travels with welcome",
              r.timeOfDay);
        check(r.weather == 5, "weather travels with welcome", (double)r.weather);

        uint8_t ids[3] = { 0, 1, 2 };
        char names[3][kOnlineName] = {};
        onlineCopyName(names[0], "Alpha");
        onlineCopyName(names[1], "Bravo");
        onlineCopyName(names[2], "Charlie");
        const int rn = wrRoster(buf, kOnlinePktMax, 2, 3, ids, names);
        check(rn > 40 && rn <= kOnlinePktMax, "a roster of three fits the packet",
              (double)rn);
        Pkt rtype = Pkt::Hello;
        uint16_t rseq = 0;
        uint8_t rsend = 0;
        int rat = rdHeader(buf, rn, rtype, rseq, rsend);
        int rcount = 0;
        uint8_t rids[8] = {};
        char rnames[8][kOnlineName] = {};
        rat = rdRoster(buf, rn, rat, rcount, rids, rnames);
        check(rat > 0 && rtype == Pkt::Roster && rcount == 3,
              "roster count is 3", (double)rcount);
        check(onlineSameName(rnames[2], "Charlie") && rids[2] == 2,
              "the third name is Charlie", 1.0);

        const int wn = wrWorld(buf, kOnlinePktMax, 3, 6.25f, 4);
        float hours = 0.0f;
        uint8_t wk = 0;
        Pkt wtype = Pkt::Hello;
        uint16_t wseq = 0;
        uint8_t wsend = 0;
        int wat = rdHeader(buf, wn, wtype, wseq, wsend);
        wat = rdWorld(buf, wn, wat, hours, wk);
        check(wat > 0 && wtype == Pkt::World && std::fabs(hours - 6.25f) < 1e-5f &&
              wk == 4,
              "world packet carries clock and weather", hours);
    }

    std::printf("[lerp is the street between two packets]\n");
    {
        OnlinePose a = at(0.0f, 0.0f, 0.0f);
        OnlinePose b = at(10.0f, 0.0f, 0.0f);
        const OnlinePose m = onlineLerp(a, b, 0.5f);
        check(std::fabs(m.pos.x - 5.0f) < 1e-5f, "halfway is 5 m", m.pos.x);
        const OnlinePose e = onlineExtrapolate(b, 0.10f);
        check(std::fabs(e.pos.x - 10.0f) < 1e-5f, "zero vel does not invent motion",
              e.pos.x);
        b.vel = Vec3(2.0f, 0.0f, 0.0f);
        const OnlinePose x = onlineExtrapolate(b, 0.10f);
        check(std::fabs(x.pos.x - 10.2f) < 1e-4f, "extrapolate is vel * dt", x.pos.x);
    }

    std::printf("[loopback handshake]\n");
    Session host, client;
    host.setAnchor(Vec3(8.0f, 0.0f, 4.0f), 0.5f);
    host.setClock(19.0f);
    host.setWeather(4);
    check(host.host(27111, "Host"), "host binds a port", 1.0);
    check(host.bindPort() == 27111, "the bound port is the one we asked for",
          (double)host.bindPort());
    check(host.hosting(), "phase is hosting", 1.0);
    check(client.join(UdpSocket::parseIPv4("127.0.0.1"), host.bindPort(), "Guest"),
          "client opens a socket", 1.0);

    OnlinePose walk = at(8.0f, 4.0f, 0.5f);
    for (int i = 0; i < 90; ++i) {
        host.publish(walk);
        client.publish(at(10.0f, 4.0f, 0.0f));
        host.pump(1.0f / 60.0f);
        client.pump(1.0f / 60.0f);
    }

    check(client.phase() == OnlinePhase::InCity, "client is in the city",
          (double)client.phase());
    check(client.selfId() == 1, "first guest is slot 1", (double)client.selfId());
    check(host.remoteCount() == 1, "host sees one other body",
          (double)host.remoteCount());
    check(client.remoteCount() == 1, "client sees the host",
          (double)client.remoteCount());

    Vec3 spawn;
    float spawnYaw = 0.0f;
    check(client.consumeSpawn(spawn, spawnYaw), "welcome carried a spawn", 1.0);
    const Vec3 expect = Vec3(8.0f, 0.0f, 4.0f) + onlineSpawnOffset(1);
    check(lengthXZ(spawn - expect) < 0.05f, "spawn is the offset around the host",
          lengthXZ(spawn - expect));
    float hours = 0.0f;
    const bool gotClock = client.consumeTime(hours);
    check(gotClock && std::fabs(hours - 19.0f) < 1e-4f,
          "client clock matches the host evening", hours);
    float worldH = 0.0f;
    uint8_t worldW = 99;
    const bool gotWorld = client.consumeWorld(worldH, worldW);
    check(gotWorld && std::fabs(worldH - 19.0f) < 1e-4f && worldW == 4,
          "welcome world is the host clock and weather", (double)worldW);

    std::printf("[poses cross the street]\n");
    walk.pos = Vec3(20.0f, 0.0f, 6.0f);
    walk.vel = Vec3(2.0f, 0.0f, 0.0f);
    walk.yaw = 1.10f;
    for (int i = 0; i < 45; ++i) {
        host.publish(walk);
        client.publish(at(11.0f, 5.0f, -0.4f));
        host.pump(1.0f / 60.0f);
        client.pump(1.0f / 60.0f);
    }
    OnlinePose seen;
    check(client.sample(0, seen, 0.0f), "client can sample the host", 1.0);
    check(lengthXZ(seen.pos - walk.pos) < 0.15f, "host pose arrives on the client",
          lengthXZ(seen.pos - walk.pos));
    check(std::fabs(wrapPi(seen.yaw - walk.yaw)) < 0.05f, "and the facing with it",
          std::fabs(wrapPi(seen.yaw - walk.yaw)));

    OnlinePose back;
    check(host.sample(1, back, 0.0f), "host can sample the guest", 1.0);
    check(lengthXZ(back.pos - Vec3(11.0f, 0.0f, 5.0f)) < 0.15f,
          "guest pose arrives on the host",
          lengthXZ(back.pos - Vec3(11.0f, 0.0f, 5.0f)));

    const OnlinePeer* guest = host.remote(0);
    check(guest && onlineSameName(guest->name, "Guest"), "host kept the guest name",
          guest ? 1.0 : 0.0);

    std::printf("[interpolation sits between snapshots]\n");
    {
        Session a, b;
        a.setAnchor(Vec3(), 0.0f);
        check(a.host(27112, "A") && b.join(UdpSocket::parseIPv4("127.0.0.1"),
                                           a.bindPort(), "B"),
              "second pair comes up", 1.0);
        pumpBoth(a, b, 0.35f);
        check(b.phase() == OnlinePhase::InCity, "second guest joined",
              (double)b.phase());

        // Drain the send clock so the next two publishes each emit one packet.
        pumpBoth(a, b, 0.10f);
        OnlinePose p0 = at(0.0f, 0.0f, 0.0f);
        a.publish(p0);
        pumpBoth(a, b, 1.0f / 60.0f);
        pumpBoth(a, b, 0.10f);
        OnlinePose p1 = at(10.0f, 0.0f, 0.0f);
        a.publish(p1);
        pumpBoth(a, b, 1.0f / 60.0f);
        OnlinePose mid;
        check(b.sample(0, mid, 0.05f), "there is a host pose to sample", 1.0);
        check(mid.pos.x > 0.5f && mid.pos.x < 9.5f,
              "a mid-delay sample is between the two packets", mid.pos.x);
        a.leave();
        b.leave();
    }

    std::printf("[three names on one street]\n");
    {
        Session a, b, c;
        a.setAnchor(Vec3(), 0.0f);
        check(a.host(27113, "Alpha") &&
              b.join(UdpSocket::parseIPv4("127.0.0.1"), a.bindPort(), "Bravo"),
              "alpha hosts, bravo joins", 1.0);
        pumpBoth(a, b, 0.40f);
        check(c.join(UdpSocket::parseIPv4("127.0.0.1"), a.bindPort(), "Charlie"),
              "charlie opens a socket", 1.0);
        for (int i = 0; i < 90; ++i) {
            a.publish(at(0.0f, 0.0f, 0.0f));
            b.publish(at(1.0f, 0.0f, 0.0f));
            c.publish(at(2.0f, 0.0f, 0.0f));
            a.pump(1.0f / 60.0f);
            b.pump(1.0f / 60.0f);
            c.pump(1.0f / 60.0f);
        }
        check(c.phase() == OnlinePhase::InCity, "charlie is in the city",
              (double)c.phase());
        check(b.remoteCount() == 2 && c.remoteCount() == 2,
              "each guest sees two other bodies", (double)b.remoteCount());
        const OnlinePeer* bc = b.peer(c.selfId());
        check(bc && onlineSameName(bc->name, "Charlie"),
              "bravo has charlie's name", bc ? 1.0 : 0.0);
        const OnlinePeer* cb = c.peer(b.selfId());
        check(cb && onlineSameName(cb->name, "Bravo"),
              "charlie has bravo's name", cb ? 1.0 : 0.0);
        const OnlinePeer* ab = a.peer(b.selfId());
        const OnlinePeer* ac = a.peer(c.selfId());
        check(ab && onlineSameName(ab->name, "Bravo") &&
              ac && onlineSameName(ac->name, "Charlie"),
              "the host kept both names", 1.0);
        a.leave();
        b.leave();
        c.leave();
    }

    std::printf("[a hit is a number on the other body]\n");
    host.sendHit(1, 22.0f, Vec3(11.0f, 1.2f, 5.0f));
    pumpBoth(host, client, 0.10f);
    OnlineHit hit;
    check(client.consumeHit(hit), "guest received the hit", 1.0);
    check(std::fabs(hit.damage - 22.0f) < 1e-4f, "damage is 22", hit.damage);
    check(hit.src == 0, "it came from the host", (double)hit.src);
    check(!client.consumeHit(hit), "one hit is consumed once", 0.0);

    std::printf("[silence drops a peer]\n");
    client.leave();
    // Host still pumps; the guest is gone, and if Leave arrived they are
    // already empty. Either the datagram or the timeout must clear the slot.
    for (int i = 0; i < 30; ++i) {
        host.publish(walk);
        host.pump(1.0f / 20.0f);
    }
    check(host.remoteCount() == 0, "host is alone after the guest leaves",
          (double)host.remoteCount());

    host.leave();
    check(host.phase() == OnlinePhase::Off, "leave returns to offline",
          (double)host.phase());

    std::printf("[a server says what it is]\n");
    {
        ServerCard mine;
        mine.district = 2;
        std::snprintf(mine.build, sizeof(mine.build), "0.2.0");
        std::snprintf(mine.title, sizeof(mine.title), "\xD0\x94\xD0\xB2\xD0\xBE\xD1\x80");
        Session h;
        h.setCard(mine);
        check(h.host(27231, "Boris"), "a host with a card", 1.0);
        UdpSocket ask;
        check(ask.open(0), "somebody choosing", 1.0);
        uint8_t buf[kOnlinePktMax];
        int n = wrDiscover(buf, kOnlinePktMax, 1);
        ask.sendTo(0x7F000001u, 27231, buf, n);
        uint32_t ip = 0; uint16_t port = 0;
        n = 0;
        for (int i = 0; i < 100000 && n <= 0; ++i) { h.pump(1.0f / 60.0f); n = ask.recvFrom(buf, kOnlinePktMax, ip, port); }
        Pkt type = Pkt::Hello; uint16_t seq = 0, at16 = 0; uint8_t from = 0, players = 0;
        char name[kOnlineName] = {};
        int at = n > 0 ? rdHeader(buf, n, type, seq, from) : -1;
        check(type == Pkt::Announce, "answers", (double)n);
        const int old = at = rdAnnounce(buf, n, at, name, players, at16);
        ServerCard got;
        at = rdCard(buf, n, at, got);
        check(at == n, "the whole packet is read", (double)at);
        check(got.district == 2 && got.most == kOnlineMaxPeers && players == 1 && at16 == 27231, "district, places, port", (double)got.district);
        check(!std::strcmp(got.build, "0.2.0") && !std::strcmp(got.title, mine.title), "version and title", 1.0);
        check(rdCard(buf, old, old, got) == old && got.district == kOnlineDistrictUnknown, "an older host has no card", 1.0);
        check(rdCard(buf, old + 5, old, got) < 0, "a cut card is refused", 1.0);

        Session guests[kOnlineMaxPeers];
        for (Session& g : guests) g.join(0x7F000001u, 27231, "Guest");
        for (int i = 0; i < 60; ++i) { h.pump(1.0f / 60.0f); for (Session& g : guests) g.pump(1.0f / 60.0f); }
        int in = 0, told = 0;
        for (Session& g : guests) { in += g.phase() == OnlinePhase::InCity; told += !std::strcmp(g.status(), "the city is full"); }
        check(in == kOnlineMaxPeers - 1, "seven guests fit", (double)in);
        check(told == 1, "the eighth is told why", (double)told);
        for (Session& g : guests) g.leave();
        h.leave();
    }

    std::printf("[address parse]\n");
    check(UdpSocket::parseIPv4("127.0.0.1") == 0x7F000001u,
          "127.0.0.1 is loopback", (double)UdpSocket::parseIPv4("127.0.0.1"));
    check(UdpSocket::parseIPv4("10.0.0.2") == 0x0A000002u,
          "10.0.0.2 parses", (double)UdpSocket::parseIPv4("10.0.0.2"));
    char dotted[32];
    UdpSocket::formatIPv4(0xC0A8010Au, dotted, 32);
    check(std::strcmp(dotted, "192.168.1.10") == 0, "format is dotted decimal", 1.0);

    if (g_fail) {
        std::printf("\n%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
