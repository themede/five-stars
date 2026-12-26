// =============================================================================
//  Townsfolk.h - what the people of New York look like.
//
//  Some eighty people were thought of one by one: a face, a build, hair, an age, and
//  what they put on when it is warm, when it is not, when it freezes and when it
//  pours. All of it is cut at load on the folk's own rig (TownsfolkBody.h), so every
//  pose of FolkPose.h and every step of FolkGait.h fits it, and each piece that has
//  the most to say - a coat, a dress, a shirt - comes in several colours besides.
//
//      town.build(rig);                         // no card needed; a second or less
//      town.init(gfx);                          // up they go
//      p.town = town.lookFor(seed, moment);     // when somebody arrives, once
//      p.who.scale = town.stature(p.town, seed);     // children too: before the feet are placed
//      each frame: town.tend(gfx);              // before the first pass
//      each pass:  gfx.setBones(...); town.draw(gfx, p.town, metres, depthOnly);
//
//  A look is a number: the same seed in the same weather gives the same one, and the
//  same seed in other weather the same person in other clothes.
//
//  A child is a stature of 0.60 to 0.87. The pose code takes that as it takes any
//  other scale; the head, which is not that much smaller, is made bigger in the mesh.
//  Below 0.75 nobody reaches a strap or a bar stool: fits() says what suits whom.
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "FolkGait.h"
#include "FolkPlan.h"
#include "StreetPeople.h"
#include "TownsfolkBody.h"

namespace pm {

enum class NyZone : int;
class NewYork;

// Where somebody is seen, as far as clothes are concerned.
enum class TownsfolkPlace : uint8_t { Downtown = 0, Lofts, Homes, Park, Shops, Works, Station, Market, Gym, Worship, Night, Culture, Desk, Kitchen, Tables, Counter, Cleaning, Music, Barber, Count };

struct TownsfolkMoment {
    float          degrees = 18.0f;            // of the air, Celsius
    float          rain = 0.0f;                // 0..1
    float          hour = 12.0f;
    bool           outdoors = true;
    TownsfolkPlace place = TownsfolkPlace::Shops;
    FolkAct        act = FolkAct::Stand;
    bool           walks = false;
    int            sex = -1;                   // 0 only men, 1 only women: for who has a voice already
};
// Somebody who has just been thought of, and what follows from who it turned out to be.
struct TownsfolkGuest {
    int       look = 0;
    bool      woman = false, child = false;
    float     scale = 1.0f;                    // for FolkWho::scale, before the feet are placed
    FolkAct   act = FolkAct::Stand;            // as it was, unless they are too short for it
    FolkCarry carry = FolkCarry::Free;         // nothing for whoever has a bag of their own, or is a child
};

class Townsfolk {
public:
    // ---- who there is ---------------------------------------------------------------------
    enum Dress { Warm = 0, Mild, Cold, Wet, kDresses };
    struct Member {
        const char*      name = "";
        tfolk::TfPersona  who;
        tfolk::TfOutfit   wear[kDresses];
        bool             has[kDresses] = { false, false, false, false };
        std::vector<Vec3> dyes[kDresses];      // what the tinted part comes in
        uint32_t         places = 0;           // bit by TownsfolkPlace
        float            share = 1.0f;         // how many of them there are
        float            from = 0.0f, to = 24.0f;             // when they are about
        int              model[kDresses] = { -1, -1, -1, -1 };
    };
    static std::vector<Member> cast();         // TownsfolkCast.cpp

    void build(const HumanRig& rig);
    bool built() const { return !m_models.empty(); }

    // Which place a hall or a block of houses is; a job at work comes before both.
    static TownsfolkPlace placeOf(FolkHall hall, FolkJob job, FolkAct act, NyZone zone);
    int   lookFor(uint32_t seed, const TownsfolkMoment& m) const;
    // A grown-up, for whoever is posed at full height; remembered, so that it can be asked every frame.
    int   grown(uint32_t seed, const TownsfolkMoment& m, int sex = -1) const;
    int   named(const char* member, uint32_t seed) const;     // that very one, in the first clothes they have
    TownsfolkGuest arrive(uint32_t seed, const TownsfolkMoment& m, FolkCarry carry = FolkCarry::Free) const;
    static NyZone zoneAt(const NewYork& city, const Vec3& p);                                      // of the nearest block
    float stature(int look, uint32_t seed) const;             // for FolkWho::scale
    bool  child(int look) const { return memberOf(look).who.fig.child; }
    bool  bagged(int look) const { return m_models[(size_t)modelOf(look)].bagged; }        // has a bag already: give them no other
    static bool fits(FolkAct act, bool child);                // is this for a child
    const Member& memberOf(int look) const { return m_cast[(size_t)m_models[(size_t)modelOf(look)].member]; }
    Vec3  tintOf(int look) const;

    // ---- on the card (TownsfolkDraw.cpp) ------------------------------------------------------
    static constexpr float kNear = 6.5f, kMid = 20.0f;        // metres to which the finer two are drawn
    static int levelFor(float away, bool shadow) { return shadow || away >= kMid ? 2 : away >= kNear ? 1 : 0; }
    bool init(Renderer& gfx);
    // Everybody made of what the player is made of (StreetPeople.h). Without it, or until somebody is
    // cooked, the tailor's meshes are drawn.
    bool dress(Renderer& gfx, const HumanRig& rig, const StreetPeople::Lent& lent, std::string& error);
    StreetPeople* people() { return m_street.get(); }
    bool oldLook = false;           // draws the old figures although the new ones are there: to weigh one against the other in one run
    street::Who whoIs(int look) const;
    void release();
    // Once a frame, before any pass: brings up the finest meshes of whoever came close, a few
    // at a time, and drops those nobody has seen for longest.
    void tend(Renderer& gfx);
    // The bones are set. `depthOnly` in the prepass and in shadow maps, as for Soldier.
    void draw(Renderer& gfx, int look, float away, bool depthOnly) const;

    // ---- for tests and pictures -----------------------------------------------------------------
    static constexpr int kTints = 16, kFaces = 24;      // look = face << 16 | model * kTints + tint: the same clothes, somebody else
    static int faceOf(int look) { return look < 0 ? 0 : look >> 16; }
    struct Model {
        int  member = 0, dress = 0;
        bool bagged = false;
        tfolk::TfMesh mesh[3];
    };
    const std::vector<Model>& models() const { return m_models; }
    const std::vector<Member>& members() const { return m_cast; }
    int  modelOf(int look) const { return look < 0 ? 0 : std::min((look & 0xFFFF) / kTints, (int)m_models.size() - 1); }
    int  looksOf(int model) const;             // how many colours it comes in
    size_t bytesUp() const { return m_bytes; }

private:
    struct Up { GpuMesh part[3][2], depth; mutable uint32_t seen = 0; bool fine = false; };
    std::vector<Member> m_cast;
    std::vector<Model>  m_models;
    std::vector<Up>     m_up;
    std::unique_ptr<StreetPeople> m_street;
    mutable std::unordered_map<uint32_t, int> m_grown;
    mutable std::vector<int> m_wanted;         // models drawn coarser than they should have been
    uint32_t m_frame = 1;
    int      m_fine = 0;                       // how many have their finest mesh up
    size_t   m_bytes = 0;
};

} // namespace pm
