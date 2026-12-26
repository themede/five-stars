// =============================================================================
//  MindsStage.h - from people with an aim to bodies one can draw.
//
//  Minds says where everybody is and what they do; this keeps the picture of each from
//  one frame to the next - feet, the turn of a head, a dog - and lays out what they
//  carry, push and lead. It knows no graphics card. Folk::follow (MindsFolk.cpp) puts
//  the result where the folk of the pavements have always been drawn from.
//
//      stage.init(&minds, &tops);
//      movers.push_back(stage.makeThings());
//      each frame, by Folk:  stage.begin(eye, seconds, dt);  stage.play(body, due);  stage.end();
//      each frame, after the animals:  for (const AnimalPose& d : stage.dogs()) animals.add(d);
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "MindsThings.h"

namespace pm {

class StandTops;

class MindsStage {
public:
    struct Actor {
        MindFigure figure;
        MindDog    dog;
        FolkPose   pose;
        Mat4       place;
        uint32_t   life = 0, frame = 0;
        float      owed = 0.0f;                // seconds the feet are behind
        bool       posed = false;              // there is a picture of them already
    };
    void init(const Minds* minds, const StandTops* tops) { m_minds = minds; m_tops = tops; }
    std::unique_ptr<NyMover> makeThings();     // call once; keep it as long as the stage

    const Minds* minds() const { return m_minds; }
    void begin(const Vec3& eye, double seconds, float dt);
    // `b` with the stature the clothes were made for. `due`: a new picture is wanted, not only the feet.
    Actor& play(const MindBody& b, bool due);
    void end();                                // whoever was not played is forgotten

    const std::vector<AnimalPose>& dogs() const { return m_dogs; }
    int  actors() const { return (int)m_actors.size(); }

private:
    struct Ground : FolkFeet::Floor {
        const StandTops* tops = nullptr;
        bool  level = true;
        float flat = 0.0f, land = 0.0f;        // MindBody's; `flat` with the land in it
        Vec3  at, slope, hill;
        float under(float x, float z, float near_) const override;
    };
    void things(const MindBody& b, Actor& a);

    const Minds* m_minds = nullptr;
    const StandTops* m_tops = nullptr;
    MindsThings* m_things = nullptr;
    std::unordered_map<uint32_t, std::unique_ptr<Actor>> m_actors;
    std::unordered_map<uint32_t, const MindBody*> m_by;
    std::vector<AnimalPose> m_dogs;
    Vec3     m_eye;
    float    m_t = 0.0f, m_dt = 0.0f;
    uint32_t m_frame = 0;
};

} // namespace pm
