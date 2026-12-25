// =============================================================================
//  UnderGame.h - everything that goes on below the pavement, as main.cpp sees it:
//  one thing to feed once a frame, and a few to read afterwards.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "TrainRide.h"
#include "UnderRiders.h"
#include "UnderMap.h"
#include "UnderTrouble.h"
#include "../render/Renderer.h"

namespace pm {

struct UnderFeed {
    double seconds = 0.0;
    float  dt = 0.0f, hour = 12.0f, rain = 0.0f;
    int    day = 0;
    Vec3   eye, fwd = Vec3(0, 0, 1), player;
    bool   afoot = true;                   // on his own feet and nobody else's business
    bool   weekend = false;
    int    cash = 0;
    float  speed = 0.0f;                   // his own
    bool   marked = false;                 // he has a mark on the map, and it is there
    Vec3   mark;
};
struct UnderBlow { float damage = 0.0f; Vec3 push; };
struct UnderSpeech { uint32_t id; std::string text; Vec3 head; float age, lasts, carry; };

class UnderGame {
public:
    void init(const NewYork& city, const NyDetail& detail);
    void update(const UnderFeed& f, TrainRide& ride);

    // How light it is where the eye is, in place of the sky's share of a room.
    bool ambient(const Vec3& eye, const TrainRide& ride, float room, float& out) const;
    // The tubes in the cars: of the one he is in, else of those that stand before him.
    void lights(Renderer& gfx, double seconds, const Vec3& eye, const TrainRide& ride) const;

    // ---- people --------------------------------------------------------------------
    void show(std::vector<EventPerson>& out) const;
    const std::vector<UnderSpeech>& speech() const { return m_speech; }
    const std::vector<UnderRiders::Sound>& sounds() const { return m_sounds; }
    const UnderRiders& riders() const { return m_riders; }

    // ---- the player ------------------------------------------------------------------
    // F, aboard, with the doors shut: down on the seat beside him, or up again.
    bool sit(TrainRide& ride) const;
    bool canSit(const TrainRide& ride) const;
    // How he sits: the palette for the player's own mesh.
    void seated(const TrainRide& ride, const HumanRig& mesh, float scale, const Vec3& at, float yaw, std::vector<Mat4>& bones) const;
    bool offer(char* out, int n) const;    // what F would do here, on foot
    bool press();                          // he pressed it; true when it was ours
    int  takeMoney() { const int m = m_money; m_money = 0; return m; }                   // earned, or spent
    bool notice(char* out, int n);
    // A train, or the third rail. True once for each.
    bool struck(UnderBlow& out);
    // Metres the floor under him moved this frame: a moving stair.
    Vec3 carried(const Vec3& feet, double seconds, float dt) const;
    // How to get to the mark by subway, when that is worth saying here; else empty.
    const std::string& way() const { return m_wayLine; }
    const std::vector<EventSolid>& solids() const { return m_solidNow; }                 // the trestle before a shut stair
    UnderTrouble& trouble() { return m_trouble; }

    // For pictures: the n-th of a round of views, some to every station. False past the last.
    static bool tour(int n, Vec3& feet, float& yaw);

private:
    const NewYork* m_city = nullptr;
    std::vector<NewYork::Solid> m_solids;  // those under the ground
    UnderFeed m_now;
    double m_was = -1.0e9;
    UnderRiders m_riders;
    std::vector<UnderSpeech> m_speech;
    std::string m_note;
    int   m_money = 0;
    UnderTrouble m_trouble;
    std::vector<UnderRiders::Sound> m_sounds;
    std::vector<EventSolid> m_solidNow;
    std::vector<int> m_shut;               // stairs, today
    UnderBlow m_blow;
    double m_blowAt = -1e9, m_hornAt = -1e9;
    struct Pa { std::string text; double at = -1e9, lasts = 0; Vec3 pos; } m_pa, m_car;
    double m_paNext = 0.0, m_wayAt = -1e9;
    int   m_said = -1, m_carSaid = -1, m_day = -1;
    double m_told = -1e9;                 // the start of the trouble the conductor spoke of last
    double m_toldAt = -1e9;
    std::string m_wayLine;
    Vec3  m_wayFrom, m_wayTo;
    UnderRoute m_route;
    int   m_thanked = 0;
    void  danger(const TrainRide& ride);
    void  announce(const TrainRide& ride);
    void  today();
    void  guide(const TrainRide& ride);
    bool  m_paid = false;                  // through the turnstile since he was last in the street
    void  gates();
    UnderPerson* player_();                // whom he could do something with
};

} // namespace pm
