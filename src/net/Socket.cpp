#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include "Socket.h"
#include <cstdio>
#include <cstring>

namespace pm {

static int g_wsa = 0;

bool UdpSocket::startup() {
    if (g_wsa > 0) { ++g_wsa; return true; }
    WSADATA w;
    if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return false;
    g_wsa = 1;
    return true;
}

void UdpSocket::shutdown() {
    if (g_wsa <= 0) return;
    if (--g_wsa == 0) WSACleanup();
}

static SOCKET asSock(std::uintptr_t s) { return (SOCKET)s; }

bool UdpSocket::valid() const {
    return m_sock != (std::uintptr_t)INVALID_SOCKET;
}

bool UdpSocket::open(uint16_t port) {
    close();
    if (!startup()) return false;

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return false;

    BOOL yes = TRUE;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof(yes));
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);

    sockaddr_in a;
    std::memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(port);
    if (bind(s, (sockaddr*)&a, sizeof(a)) != 0) {
        closesocket(s);
        shutdown();
        return false;
    }

    m_port = port;
    sockaddr_in got;
    int glen = (int)sizeof(got);
    if (getsockname(s, (sockaddr*)&got, &glen) == 0) {
        const uint16_t bound = ntohs(got.sin_port);
        if (bound) m_port = bound;
    }

    m_sock = (std::uintptr_t)s;
    return true;
}

void UdpSocket::close() {
    if (!valid()) return;
    closesocket(asSock(m_sock));
    m_sock = (std::uintptr_t)INVALID_SOCKET;
    m_port = 0;
    shutdown();
}

bool UdpSocket::sendTo(uint32_t ipv4, uint16_t port, const void* data, int n) const {
    if (!valid() || !data || n <= 0) return false;
    sockaddr_in a;
    std::memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(ipv4);
    a.sin_port = htons(port);
    const int sent = sendto(asSock(m_sock), (const char*)data, n, 0,
                            (sockaddr*)&a, sizeof(a));
    return sent == n;
}

bool UdpSocket::broadcast(uint16_t port, const void* data, int n) const {
    return sendTo(0xFFFFFFFFu, port, data, n);
}

int UdpSocket::recvFrom(void* data, int max, uint32_t& ipv4, uint16_t& port) const {
    if (!valid() || !data || max <= 0) return -1;
    sockaddr_in a;
    int alen = sizeof(a);
    const int n = recvfrom(asSock(m_sock), (char*)data, max, 0,
                           (sockaddr*)&a, &alen);
    if (n == SOCKET_ERROR) {
        const int e = WSAGetLastError();
        if (e == WSAEWOULDBLOCK || e == WSAECONNRESET) return 0;
        return -1;
    }
    ipv4 = ntohl(a.sin_addr.s_addr);
    port = ntohs(a.sin_port);
    return n;
}

uint32_t UdpSocket::parseIPv4(const char* s) {
    if (!s || !s[0]) return 0;
    in_addr a;
    if (inet_pton(AF_INET, s, &a) == 1)
        return ntohl(a.s_addr);
    // "a.b.c.d" by hand, so a test does not depend on locale.
    unsigned b[4] = {};
    int n = 0, i = 0;
    while (s[i] && n < 4) {
        if (s[i] < '0' || s[i] > '9') return 0;
        unsigned v = 0;
        while (s[i] >= '0' && s[i] <= '9') {
            v = v * 10u + (unsigned)(s[i] - '0');
            if (v > 255) return 0;
            ++i;
        }
        b[n++] = v;
        if (s[i] == '.') { ++i; continue; }
        break;
    }
    if (n != 4 || s[i]) return 0;
    return (b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3];
}

void UdpSocket::formatIPv4(uint32_t ipv4, char* out, int n) {
    if (!out || n <= 0) return;
    std::snprintf(out, (size_t)n, "%u.%u.%u.%u",
                  (ipv4 >> 24) & 255u, (ipv4 >> 16) & 255u,
                  (ipv4 >> 8) & 255u, ipv4 & 255u);
}

uint32_t UdpSocket::localIPv4() {
    if (!startup()) return 0;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) { shutdown(); return 0; }
    sockaddr_in dst;
    std::memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons(53);
    dst.sin_addr.s_addr = htonl(0x08080808u);
    // connect on UDP writes a route, it does not send a packet.
    uint32_t ip = 0;
    if (connect(s, (sockaddr*)&dst, sizeof(dst)) == 0) {
        sockaddr_in local;
        int n = sizeof(local);
        if (getsockname(s, (sockaddr*)&local, &n) == 0)
            ip = ntohl(local.sin_addr.s_addr);
    }
    closesocket(s);
    shutdown();
    return ip;
}

} // namespace pm
