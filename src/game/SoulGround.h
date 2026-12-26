// =============================================================================
//  SoulGround.h - the city as somebody has it in his head: places, and how far they are.
//
//  Made once from MindsPlaces, or by hand for a test. Nothing here knows of pavements;
//  what it answers is "a bakery not too far from here that is open at nine" and "a quarter
//  of an hour, by train", some hundred thousand times a game day.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "MindsPlaces.h"

namespace pm {

struct SoulSpot {
    MindPlace kind = MindPlace::House;
    Vec3      at;
    int       shop = -1;                 // ShopKind
    float     from = 0.0f, to = 0.0f;    // open; the same: always
    int       piece = 0;                 // what one can walk to from here
    int       stairs = -1;               // the nearest way down to a train
    std::string name;
    bool always() const { return from == to; }
    bool open(float hour) const { if (from == to) return true; return from < to ? hour >= from && hour < to : hour >= from || hour < to; }
    // Hours until it shuts, 0 when it is shut, 24 when it never does.
    float left(float hour) const { if (from == to) return 24.0f; if (!open(hour)) return 0.0f; float l = to - hour; return l < 0.0f ? l + 24.0f : l; }
    float until(float hour) const { if (open(hour)) return 0.0f; float l = from - hour; return l < 0.0f ? l + 24.0f : l; }
};

enum class SoulBy : uint8_t;

class SoulGround {
public:
    SoulGround() = default;
    static SoulGround of(const MindsPlaces& places, const MindsNet& net);
    void add(const SoulSpot& s) { m_all.push_back(s); }
    void index();                        // after the last add

    int  size() const { return (int)m_all.size(); }
    const SoulSpot& at(int i) const { return m_all[(size_t)i]; }
    const std::vector<int>& kind(MindPlace k) const { return m_of[(int)k]; }

    struct Ask {
        MindPlace kind = MindPlace::Shop;
        int   shop = -1;                 // of that ShopKind only
        Vec3  from;
        float least = 0.0f, most = 600.0f;
        float hour = -1.0f;              // open then; less than 0: no matter
        float stays = 0.0f;              // ... and for so long after it
        uint32_t n = 1;                  // the same number, the same answer
        const int* not_ = nullptr; int nots = 0;        // but none of these
        int   piece = -1;
        float pull = 1.0f;               // how much nearer is better: 0 not at all
    };
    int  pick(const Ask& a) const;       // -1: none
    int  nearest(MindPlace k, const Vec3& p, float most) const;
    template <class F> void around(MindPlace k, const Vec3& p, float radius, F f) const {
        const Kind& c = m_cells[(int)k];
        if (c.first.empty()) return;
        const int x0 = clampCell((int)std::floor((p.x - radius - m_x0) / kCell), m_w), x1 = clampCell((int)std::floor((p.x + radius - m_x0) / kCell), m_w);
        const int z0 = clampCell((int)std::floor((p.z - radius - m_z0) / kCell), m_h), z1 = clampCell((int)std::floor((p.z + radius - m_z0) / kCell), m_h);
        for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x)
            for (int i = c.first[(size_t)(z * m_w + x)]; i < c.first[(size_t)(z * m_w + x) + 1]; ++i) f(c.list[(size_t)i]);
    }

    // The way from one place to another, in hours; how one goes.
    float way(int a, int b, SoulBy* by = nullptr, float pace = 1.0f) const;
    float metres(int a, int b) const { const Vec3 d = at(a).at - at(b).at; return std::fabs(d.x) + std::fabs(d.z); }

private:
    static constexpr float kCell = 96.0f;
    static int clampCell(int i, int n) { return i < 0 ? 0 : i >= n ? n - 1 : i; }
    struct Kind { std::vector<int> first, list; };
    std::vector<SoulSpot> m_all;
    std::vector<int> m_of[kMindPlaces];
    Kind  m_cells[kMindPlaces];
    float m_x0 = 0.0f, m_z0 = 0.0f;
    int   m_w = 0, m_h = 0;
};

} // namespace pm
