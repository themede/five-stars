// Build with the same inputs as gait_turn.cpp:
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\crouch.cpp
//        src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\crouch.exe
#include "../src/anim/Locomotion.h"
#include <cstdio>
#include <cmath>

using namespace pm;

static int failures;
static void check(bool ok, const char* what, float value) {
    if (ok) return;
    std::printf("FAIL %s %.6f\n", what, value);
    ++failures;
}

static void run(int hz, float height) {
    const float dt = 1.f / hz;
    Physique shape;
    shape.height = height;
    shape.mass = 23.f * height * height;
    Character body;
    body.init(Vec3(),0);
    body.applyPhysique(shape);
    HumanRig rig;
    rig.build(height);
    Locomotion loco;
    loco.init(&rig);
    loco.reset(body.state());
    Pose pose;
    pose.init(rig.skel);

    float maxSpeed=0, maxIK=0, airIK=0, maxDrift=0, lastY=0, headDrop=0;
    int plants=0;
    bool finite=true;
    for (int i=0; i<12*hz; ++i) {
        const float t = i * dt;
        // Stand, lower, walk and turn low, stop, then rise. Re-enter
        // from a sprint and interrupt the rise with a second key press.
        bool held = (t>=1 && t<6) || (t>=9 && t<10.2f) || (t>=10.35f && t<10.7f);
        Vec3 move;
        if (t>=2 && t<4) move.z=1;
        if (t>=4 && t<5) move.x=1;
        if (t>=7 && t<9.7f) move.z=1;
        const auto left = loco.legDebug(0), right = loco.legDebug(1);
        body.setCrouch(held);
        body.update(move,2,dt);
        const auto& cs = body.state();
        loco.update(cs,dt,pose);
        float y=pose.worldPos[rig.pelvis].y;
        if (i && t<7) maxSpeed=std::max(maxSpeed,std::fabs(y-lastY)/dt);
        lastY=y;
        for (const Vec3& p : pose.worldPos) finite &= std::isfinite(length(p));
        if (i==2*hz-1) {
            headDrop = height-pose.worldPos[rig.headEnd].y;
            check(headDrop>height*.185f && headDrop<height*.30f,"head drop",headDrop);
            check(pose.worldPos[rig.pelvis].z<-.09f,"hips back",pose.worldPos[rig.pelvis].z);
            check(pose.worldPos[rig.calf[0]].z>.14f,"knee forward",pose.worldPos[rig.calf[0]].z);
            check(std::fabs(rotate(pose.worldRot[rig.head],Vec3(0,0,1)).y)<.18f,
                  "eyes forward",cs.crouch);
        }
        if (i==3*hz) {
            check(body.gaitUsed()==0 && cs.speed<body.config.walkSpeed*.75f &&
                  cs.speed>body.config.walkSpeed*.46f,"low walk speed",cs.speed);
            check(loco.duty()>.60f,"double support",loco.duty());
        }
        if (i==7*hz-1)
            check(cs.crouch<.005f && pose.worldPos[rig.headEnd].y>height*.97f,
                  "returned upright",cs.crouch);
        if (i==9*hz)
            check(cs.crouch<.05f,"brake before crouch",cs.crouch);
        for (int j=0; j<2; ++j) {
            const auto& prev=j==0?left:right;
            const auto& leg=loco.legDebug(j);
            if (i && !prev.swinging && !leg.swinging)
                maxDrift=std::max(maxDrift,lengthXZ(prev.contact-leg.contact));
            // A leg in the air falls short on purpose, so that it does not pull the hips down.
            float& miss = leg.swinging ? airIK : maxIK;
            miss=std::max(miss,length(pose.worldPos[rig.foot[j]]-leg.ankleTarget));
        }
        Locomotion::Footstep event;
        while (loco.consumeFootstep(event)) {
            if (t>=2.5f && t<5.f) {
                ++plants;
                check(event.loudness<loco.feel().loudness*event.strength*.5f,
                      "softer footsteps",event.loudness);
            }
        }
    }
    check(finite && maxIK<.002f,"finite pose and ankle error",maxIK);
    check(airIK<.05f*rig.legReach,"a foot in the air near its way",airIK);
    check(maxDrift<.0001f && plants>=3,"grounded contact",maxDrift);
    check(maxSpeed<2.1f,"smooth pelvis",maxSpeed);
    check(body.state().crouch<.001f,"released after interruption",body.state().crouch);
    std::printf("%d Hz %.2f m: drop %.3f m, pelvis %.3f m/s, ankle error %.6f, drift %.6f\n",
                hz,height,headDrop,maxSpeed,maxIK,maxDrift);
}

int main() {
    for (int hz : {15,30,60,120})
        for (float h : {1.55f,1.79f,1.96f}) run(hz,h);
    std::printf("%d failures\n",failures);
    return failures ? 1 : 0;
}
