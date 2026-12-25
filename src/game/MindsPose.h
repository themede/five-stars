// =============================================================================
//  MindsPose.h - the body of somebody with a mind: what FolkPose has no word for.
//
//  FolkPose knows how to stand, sit and work; FolkGait how to walk. This adds what
//  people do to each other and on the way: a wave, a handshake, a hug, a cigarette, an
//  arm that shows the way, a hand held, a pram pushed, a dog led, a run. Most of these
//  are an arm or two and a head put over the legs of folkWalk, so whoever waves while
//  walking goes on walking, and whoever turns on the spot does it in steps.
//
//  From one thing to the next a body goes in a third of a second: MindFigure keeps the
//  picture it came from. It is the only thing kept; the rest is a function of MindBody.
//
//      figure.step(dt, body, floor);              // every frame: the feet
//      figure.pose(body, mate, t, out, place);    // whenever it is looked at
// =============================================================================
#pragma once
#include "FolkGait.h"
#include "Minds.h"

namespace pm {

// The one whose hand it is, if there is one.
struct MindMate { bool on = false; Vec3 pos; float yaw = 0.0f, scale = 1.0f; };

struct MindFigure {
    void step(float dt, const MindBody& b, const FolkFeet::Floor& floor);
    void pose(const MindBody& b, const MindMate& mate, float t, FolkPose& out, Mat4& place);
    void forget() { m_on = false; m_kind = -1; }

    // Where hands are that hold something of ours (world), after pose().
    bool  hand[2] = { false, false };           // 0 left, 1 right: free for a bag
    Vec3  palm[2];
    Quat  grip[2];
    float ember = 0.0f;                         // the cigarette is drawn on
    float puff = -1.0f;                         // 0..1: smoke on its way, -1 none
    Vec3  mouth;
    int   smokes = -1;                          // the hand the cigarette is in

private:
    static int kindOf(const MindBody& b);
    void run(const MindBody& b, const FolkWho& who, float t, FolkPose& out) const;
    void gesture(const MindBody& b, const MindMate& mate, const FolkWho& who, float t, const Vec3& look, FolkPose& out);

    FolkFeet m_feet;
    FolkPose m_from, m_last;
    float    m_blend = 1.0f, m_stride = 0.0f, m_was = 0.0f, m_gaze = 0.0f;
    Vec3     m_look;                            // where the head is turned to, body space, a unit
    Vec3     m_at;
    int      m_kind = -1;
    bool     m_on = false;
};

// Between two pictures of one body.
void mindMix(const FolkPose& a, const FolkPose& b, float t, FolkPose& out);

} // namespace pm
