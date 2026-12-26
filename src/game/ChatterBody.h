// =============================================================================
//  ChatterBody.h - Folk's people doing what Chatter tells them.
//
//  Folk walks people along their ways and poses them where they stand; it knows of
//  no fright. This takes over whoever has an order, from outside and right after
//  Folk::update: moves them along the same ways, on the same feet, gives them the
//  poses Folk has and three it has not, turns heads, and when the order is over hands
//  them back where a walk goes on, or walks them back to the bench they came from.
//  Nothing in Folk has to be changed for it.
//
//  A person that is held has Person::walks false, so that Folk leaves the legs alone.
//
//      after folk.update(ff, dt):   body.update(folk, chat.orders(), feed, dt);
//
//  One of these for each Folk. `salt` keeps the keys of two Folks apart.
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "Chatter.h"
#include "Folk.h"

namespace pm {

class StandTops;

struct ChatBodyFeed {
    double seconds = 0.0;
    Vec3   eye, player;
    bool   afoot = true;
};

class ChatterBody {
public:
    // The poses Folk does not know.
    enum class Pose : int { None = 0, HandsUp, Duck, Help };

    void init(const HumanRig& mesh, const StandTops& tops, uint32_t salt = 0);
    // Doors people run in at: the shops' and lobbies' openings on the pavement.
    void addDoor(const Vec3& threshold) { m_doors.push_back(threshold); }
    void findDoors(const NewYork& city);
    size_t doors() const { return m_doors.size(); }

    void update(Folk& folk, const std::vector<ChatOrder>& orders, const ChatBodyFeed& f, float dt);
    int  held() const { return (int)m_held.size(); }
    // Gives everybody back at once: another district, a load.
    void release(Folk& folk);
    uint32_t salt() const { return m_salt; }

    static void pose(Pose p, float t, const FolkWho& who, FolkPose& out);
    // Turns the head of a finished pose towards a yaw and a pitch in body space, as far as a neck goes.
    static void turnHead(FolkPose& p, float yaw, float pitch);

private:
    struct Held {
        uint32_t life = 0, number = 0;
        bool     owns = false, seen = false, back = false, hidden = false;
        // as they were
        bool     walked = false;
        FolkAct  act = FolkAct::Stand;
        FolkCarry carry = FolkCarry::Free;
        Vec3     home; float homeYaw = 0.0f, pace = 1.1f, scaled = 1.0f;
        // now
        ChatOrder order;
        bool     on = false;                                      // the order is still given
        int      path = -1;
        float    s = 0.0f, side = 0.0f, dir = 1.0f, speed = 0.0f;
        Vec3     aim; bool aimed = false;                         // a place to step to
        int      door = -1;
        float    headYaw = 0.0f, headPitch = 0.0f;
        Pose     shown = Pose::None; bool strides = false;
        FolkPose from; float fade = 0.0f;                         // the pose they came out of
        int      drawn = 0;                                       // which sort of pose was last drawn
    };
    struct Floor : FolkFeet::Floor {
        const StandTops* tops = nullptr; float flat = 0.0f; bool level = true;
        Vec3 at;                                                  // relief: where the ground is `flat`
        float under(float x, float z, float near_) const override;
    };

    void begin(const Folk& folk, Folk::Person& p, Held& h);
    bool findWay(const Folk& folk, const Folk::Person& p, Held& h) const;
    void run(const Folk& folk, Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt);
    bool offRoad(const Folk& folk, Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt);       // true: still getting out of the traffic
    bool step(Folk::Person& p, Held& h, const Vec3& to, float pace, float dt);         // towards a place; true: there
    bool along(const Folk& folk, Folk::Person& p, Held& h, float pace, const ChatBodyFeed& f, float dt);       // false: no further
    void show(Folk::Person& p, Held& h, const ChatBodyFeed& f, float dt);
    void give(Folk::Person& p, Held& h) const;                    // back to Folk

    HumanRig m_mesh;
    const StandTops* m_tops = nullptr;
    uint32_t m_salt = 0;
    std::vector<Vec3> m_doors;
    std::vector<int>  m_inside;
    std::unordered_map<uint32_t, Held> m_held;
    FolkPose m_work;
};

// Folk's people as Chatter wants them; adds to `out`.
void chatPeople(const Folk& folk, uint32_t salt, std::vector<ChatPerson>& out);

} // namespace pm
