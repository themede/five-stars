// =============================================================================
//  NyUnderRender.h - the subway on the card, but only the piece one is in.
//
//  Thirty stations and nine kilometres of tunnel are seven million vertices, and
//  nobody has ever seen more than a hundredth of them at once: a tunnel bends, a
//  platform ends. So the whole of it stays in ordinary memory, packed, and what is
//  near the eye goes up a few patches a frame. Above ground, away from the stairs,
//  nothing of it is on the card and nothing is asked about it.
// =============================================================================
#pragma once
#include <chrono>
#include <vector>
#include "NewYorkRender.h"

namespace pm {

class NyUnderRender {
public:
    ~NyUnderRender() { release(); }
    // Takes the subway out of the district's parts; before NewYorkRender::create.
    void take(NyDetail& detail);
    void setTiles(const NyTiles& tiles) { m_tiles = tiles; }
    // `wait`: everything in reach before it returns, for pictures.
    void update(Renderer& gfx, const Vec3& eye, bool wait);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye);
    void release();

    struct Stats { int patches = 0, loaded = 0, drawn = 0, draws = 0; size_t kept = 0, onCard = 0, onCardMost = 0; };
    const Stats& stats() const { return m_stats; }

    // How a vertex is kept: the normal and the tint in ten bits an axis each. Where it
    // is on the texture nymesh works out from the tangent, and so does unpack.
    struct Small { Vec3 pos; uint32_t nrm, col; int8_t tan[4]; };
    static Small    pack(const SimpleVertex& v);
    static SimpleVertex unpack(const Small& s);

private:
    static constexpr int kSkins = (int)NySkin::Count + 1;    // the last is what glows
    struct Patch {
        Vec3 lo, hi;
        float range = 0;
        std::vector<Small> verts[kSkins];
        std::vector<uint32_t> idx[kSkins];
        GpuMesh mesh[kSkins];
        bool up = false;
        size_t bytes = 0;
    };
    float away(const Patch& p, const Vec3& eye) const;
    bool  awake(const Vec3& eye) const;
    NyTiles m_tiles;
    std::vector<Patch> m_all;
    std::vector<int> m_up;
    bool m_awake = false;
    Stats m_stats;
};

// What the subway takes of a frame, for -bench: one of these round each call into it.
struct NyUnderCost {
    static inline double spent = 0.0;      // milliseconds, all of them so far
    std::chrono::steady_clock::time_point from = std::chrono::steady_clock::now();
    ~NyUnderCost() { spent += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count(); }
};

} // namespace pm
