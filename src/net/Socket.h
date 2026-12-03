// =============================================================================
//  Socket.h - one UDP datagram, nothing else.
//
//  The session talks in packets. This file is the hole in the wall those
//  packets go through: bind a port, send a blob to an address, read whatever
//  arrived. Winsock stays in the .cpp so a test can include this header
//  without pulling windows.h into the protocol.
//
//  IPv4 is stored in host order. The conversion lives next to send/recv, which
//  is the only place the wire's byte order matters.
// =============================================================================
#pragma once
#include <cstdint>

namespace pm {

class UdpSocket {
public:
    static bool startup();
    static void shutdown();

    bool open(uint16_t port);          // 0 = ephemeral
    void close();
    bool valid() const;
    uint16_t port() const { return m_port; }

    bool sendTo(uint32_t ipv4, uint16_t port, const void* data, int n) const;
    bool broadcast(uint16_t port, const void* data, int n) const;
    // 0 = nothing waiting, -1 = hard error, >0 = bytes.
    int  recvFrom(void* data, int max, uint32_t& ipv4, uint16_t& port) const;

    static uint32_t parseIPv4(const char* s);
    static void     formatIPv4(uint32_t ipv4, char* out, int n);
    // Best guess at the LAN address this machine would use to leave the box.
    static uint32_t localIPv4();

private:
    std::uintptr_t m_sock = (std::uintptr_t)-1;
    uint16_t m_port = 0;
};

} // namespace pm
