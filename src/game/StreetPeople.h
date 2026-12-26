// =============================================================================
//  StreetPeople.h - the people of the street as people and not as dolls.
//
//  Townsfolk says who somebody is and what they have on; this makes them out of
//  what the player is made of: the bare body and the garments of the wardrobe
//  (WardrobeFit.h), the residents' heads and skin maps. Every look is somebody of
//  their own: the build, the face, the tone of the skin, the hair and the colours
//  come out of its TfPersona and TfOutfit.
//
//  Somebody is cooked once, on a thread of its own, when first drawn; until that is
//  done draw() says no and the old mesh stands in for a moment. Four levels:
//    near   to kNear, brought up for the few who are that close
//    mid    to kMid, cloth, skin and head in one draw each
//    far    one mesh with its colours in the vertices, about as cheap as the old folk
//    speck  the same in some hundreds of triangles; shadows take the last two
//
//  Nothing is loaded twice: the maps belong to the residents and the wardrobes.
//  The design and its numbers: docs/forge/STREET_PEOPLE.md
// =============================================================================
#pragma once
#include "TownsfolkBody.h"
#include "Wardrobe.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

namespace pm {

class Soldier;

namespace street {

// ---- who, in the numbers of this module --------------------------------------------------
struct Who {
    int  look = 0;
    uint32_t salt = 0;                        // two of the same look are told apart by it
    tfolk::TfPersona person;
    tfolk::TfOutfit  wear;                    // its colours already the ones of this look
    bool woman() const { return person.fig.female > .5f; }
};

constexpr int kMats = 48;                     // CLOTH_MATS in street_cloth.hlsl
struct ClothMats { WearMatCB m[kMats]; float thread[4] = {}; };

// Cooked for the card. Cloth is one mesh whatever is worn.
struct Level {
    std::vector<WardVertex> cloth; std::vector<uint32_t> clothIdx;
    std::vector<SkinVertex> skin, head; std::vector<uint32_t> skinIdx, headIdx;
};
struct Coarse { std::vector<SkinVertex> v; std::vector<uint32_t> i; };

// The garments of the wardrobe for an outfit, with the colours it asks for.
struct Piece { int item; int dye; Vec3 main; bool recolour; };
std::vector<Piece> dressFor(const Who& w);                                          // StreetDress.cpp
void paintPieces(const std::vector<Piece>& on, const std::vector<WornPiece>& order, ClothMats& out, std::vector<Vec3>& mean);

// What is round the bones. The same for skin and for everything over it, so nothing comes through.
class Build {                                                                       // StreetBody.cpp
public:
    Build(const HumanRig& rig, const Who& w);
    Vec3 operator()(const Vec3& p, const uint8_t bone[4], const uint8_t weight[4]) const;
    float headSize() const { return m_head; }
private:
    Vec3 round(int bone, const Vec3& p) const;
    float torso(float y, float front) const;
    float m_fat, m_muscle, m_child, m_woman, m_head = 1, m_stoop = 0;
    Vec3  m_joint[32]; Vec3 m_axis[32]; float m_len[32]; int m_kind[32];
};
// Millimetres in the head, eyes and lips where the marks of the portraits lie: portraitLocal() in common.hlsli, and back.
Vec3 headIn(bool woman, const Vec3& p);
Vec3 headOut(bool woman, const Vec3& q);
void shapeFace(const Who& w, std::vector<SkinVertex>& head);                        // StreetBody.cpp
// The lower edge of the head on the upper edge of the body. Found in the bind pose, before anything is shaped; close() puts
// the one back on the other afterwards and hangs a strip of skin behind the joint, for the points of the two do not meet.
class NeckSeam {                                                                    // StreetBody.cpp
public:
    void find(const std::vector<SkinVertex>& head, const std::vector<uint32_t>& headIdx, const std::vector<SkinVertex>& skin, const std::vector<uint32_t>& skinIdx);
    void close(std::vector<SkinVertex>& head, std::vector<uint32_t>& headIdx, const std::vector<SkinVertex>& skin) const;
    size_t size() const { return m_on.size(); }
private:
    struct On { uint32_t v, a, b; float t; };
    std::vector<On> m_on; std::vector<std::pair<uint32_t, uint32_t>> m_edge;
};
void growHair(const Who& w, int level, std::vector<SkinVertex>& v, std::vector<uint32_t>& i);   // StreetHair.cpp
// What the wardrobe has not got: a sari, a turban, a peaked cap, an apron. Added to `out` in the bind pose
// before the build is put on, with its materials from `firstMat` on.
void sewExtras(const HumanRig& rig, const Who& w, int level, Level& out, ClothMats& mats, int firstMat);      // StreetExtras.cpp
bool hidesHair(const Who& w);                 // under a headscarf or a turban none is grown
Coarse coarser(const Coarse& fine, float cell, float headCell);                     // StreetFar.cpp

} // namespace street

class StreetPeople {
public:
    static constexpr float kNear = 4.5f, kMid = 14.0f, kFar = 32.0f;
    // The bodies and heads are borrowed and have to outlive this: men first.
    struct Lent { const Wardrobe* wardrobe[2] = {}; const Soldier* head[2] = {}; std::string wardrobeDir, resident[2]; };   // resident: the folder of the body and head
    bool load(Renderer& gfx, const HumanRig& rig, const Lent& lent, std::string& error);
    void release();
    bool valid() const { return m_ready; }
    ~StreetPeople() { release(); }

    // Once a frame before any pass: what has been cooked goes up, who has not been seen for longest goes.
    void tend(Renderer& gfx);
    // The bones are set. False: not cooked yet, draw something else. `who` is called only for somebody new.
    template <class F> bool draw(Renderer& gfx, int look, float away, bool depthOnly, F&& who) {
        Slot* s = find(look); if (!s) { if (wants(look, away)) ask(who(), false, away); return false; }
        return show(gfx, *s, away, depthOnly);
    }
    // Everybody asked for is up: for pictures and tests.
    bool settled();
    void speak(int look, float how);          // the mouth of that one moves, until it is told otherwise or some time has passed

    size_t bytesUp() const { return m_bytes; }
    int    people() const { return (int)m_slots.size(); }
    float  cookMs() const { return m_cookMs; }
    int    triangles(int look, int level) const;

private:
    struct Mesh { gpu::DeviceBuffer* vb = nullptr; gpu::DeviceBuffer* ib = nullptr; uint32_t count = 0; };
    struct Up { Mesh cloth; GpuMesh skin, head; bool ready = false; size_t bytes = 0; };
    struct Slot {
        street::Who who; Up level[2];         // near, mid
        GpuMesh coarse[2];
        gpu::ConstantBuffer* clothCB = nullptr; gpu::ConstantBuffer* skinCB = nullptr;
        float head = 1; uint32_t seen = 0, nearSeen = 0; bool nearAsked = false; int map = 0; size_t bytes = 0;
        float speech = 0, speechAt = -1e9f;
    };
    struct Cooked {
        int look = 0; bool near_ = false; street::Who who; street::Level level; street::Coarse coarse[2];
        street::ClothMats mats; float skin[16 * 4] = {}; float head = 1; int map = 0; float ms = 0;
    };
    struct Job { street::Who who; bool near_; float away; };

    Slot* find(int look) { auto it = m_slots.find(look); if (it == m_slots.end()) return nullptr; it->second->seen = m_frame; return it->second.get(); }
    bool wants(int look, float away);         // false: already waiting; whoever has come nearer moves up in the queue
    void ask(const street::Who& w, bool near_, float away);
    bool show(Renderer& gfx, Slot& s, float away, bool depthOnly);
    std::unique_ptr<Cooked> cook(const Job& j);
    const ClothData* garment(bool woman, int item);
    void work();
    void drop(Slot& s); void dropLevel(Slot& s, int l);

    bool m_ready = false;
    HumanRig m_rig;
    Lent m_lent;
    std::vector<SkinVertex> m_headV[2][3]; std::vector<uint32_t> m_headI[2][3];        // by who and level, the face and the eyes only
    std::vector<SkinVertex> m_beardV; std::vector<uint32_t> m_beardI;                 // cards of the beard the player can grow (src/hair)
    int m_cloth = -1, m_skin = -1;
    std::unordered_map<int, std::unique_ptr<Slot>> m_slots;
    std::unordered_map<int, uint32_t> m_asked;                                        // when, by look
    uint32_t m_frame = 1; float m_time = 0; size_t m_bytes = 0; float m_cookMs = 0; int m_near = 0;

    std::vector<std::thread> m_threads; std::mutex m_lock; std::condition_variable m_wake; bool m_stop = false; int m_busy = 0;
    std::deque<Job> m_jobs; std::deque<std::unique_ptr<Cooked>> m_done;
    std::mutex m_shelf; std::unordered_map<int, std::unique_ptr<ClothData>> m_garments;
};

} // namespace pm
