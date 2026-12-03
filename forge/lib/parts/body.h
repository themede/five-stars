// body.h - the reference body clothes are built on: the human rig, weights that
// follow it, and the lofts of the 1.80 m reference man (torso, legs, arms, head,
// feet). Moved out of the soldier recipe unchanged; the civilians share it.
#pragma once
#include "../../core/forge.h"
#include "../../../src/anim/Skeleton.h"
static HumanRig RIG;

// ---------------------------------------------------------------- weights ---
inline Wfn wTorso() { return chain({{RIG.pelvis,0,0},{RIG.spine1,1.10f,.07f},{RIG.spine2,1.22f,.07f},{RIG.chest,1.34f,.07f},{RIG.neck,1.535f,.03f}}, false); }
inline Wfn wNeck()  { return chain({{RIG.chest,0,0},{RIG.neck,1.525f,.035f},{RIG.head,1.60f,.03f}}, false); }
inline Wfn wArm(int i) { return chain({{RIG.clav[i],0,0},{RIG.upperarm[i],1.475f,.065f},{RIG.lowerarm[i],1.17f,.055f},{RIG.hand[i],.925f,.02f}}, true); }
inline Wfn wLeg(int i) { return chain({{RIG.pelvis,0,0},{RIG.thigh[i],.925f,.075f},{RIG.calf[i],.50f,.06f},{RIG.foot[i],.115f,.035f}}, true); }
inline Wfn wBoot(int i) { return [=](const Vec3& p) { BW w; float a = sst(.085f,.175f,p.y), t = sst(.095f,.145f,p.z)*(1-a); w.b[0]=RIG.foot[i]; w.b[1]=RIG.calf[i]; w.b[2]=RIG.toe[i]; w.w[1]=a; w.w[2]=t; w.w[0]=1-a-t; return w; }; }
// ------------------------------------------------------------------ lofts ---
static Loft LTorso, LLeg[2], LArm[2], LHead, LBoot[2];
inline void makeLofts() {
    LTorso = Loft({ {Vec3(0,.842f,-.004f),.012f,.016f,1,0},{Vec3(0,.852f,-.004f),.050f,.066f,1,0},{Vec3(0,.888f,-.004f),.124f,.106f,.95f,0},{Vec3(0,.94f,-.004f),.168f,.122f,.88f,0},
        {Vec3(0,1.00f,-.002f),.163f,.117f,.88f,0},{Vec3(0,1.06f,0),.155f,.112f,.88f,0},{Vec3(0,1.14f,.002f),.153f,.111f,.88f,0},{Vec3(0,1.24f,.004f),.160f,.117f,.86f,0},
        {Vec3(0,1.34f,.004f),.170f,.123f,.84f,0},{Vec3(0,1.41f,0),.172f,.117f,.82f,0},{Vec3(0,1.455f,-.006f),.150f,.098f,.85f,0},{Vec3(0,1.49f,-.008f),.105f,.078f,.95f,0},
        {Vec3(0,1.52f,-.004f),.070f,.066f,1,0},{Vec3(0,1.56f,.004f),.062f,.063f,1,0} });
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f, x = s*.095f;
        LLeg[i] = Loft({ {Vec3(s*.080f,.985f,-.002f),.070f,.080f,.9f,0},{Vec3(s*.086f,.95f,-.002f),.096f,.114f,.9f,0},{Vec3(x,.87f,0),.101f,.113f,.95f,0},{Vec3(x,.76f,.002f),.095f,.106f,1,0},
            {Vec3(x,.64f,.004f),.086f,.094f,1,0},{Vec3(x,.56f,.004f),.081f,.087f,1,0},{Vec3(x,.50f,.004f),.079f,.085f,1,0},{Vec3(x,.43f,-.006f),.080f,.088f,1,0},
            {Vec3(x,.34f,-.012f),.080f,.087f,1,0},{Vec3(x,.26f,-.010f),.080f,.086f,1,0},{Vec3(x,.215f,-.008f),.083f,.088f,1,0},{Vec3(x,.192f,-.008f),.078f,.083f,1,0},{Vec3(x,.176f,-.010f),.053f,.060f,1,0},{Vec3(x,.184f,-.008f),.050f,.056f,1,0} });
        LLeg[i].n.resize(13);  LLeg[i] = Loft(LLeg[i].n);
        float ax = s*.175f;
        LArm[i] = Loft({ {Vec3(s*.135f,1.520f,-.004f),.012f,.016f,1,0},{Vec3(s*.145f,1.513f,-.004f),.036f,.042f,.95f,0},{Vec3(s*.160f,1.490f,-.002f),.058f,.064f,.95f,0},{Vec3(s*.172f,1.445f,0),.068f,.075f,.95f,0},
            {Vec3(ax,1.38f,0),.067f,.074f,1,0},{Vec3(ax,1.30f,0),.063f,.069f,1,0},{Vec3(ax,1.23f,0),.059f,.063f,1,0},{Vec3(ax,1.17f,-.002f),.058f,.061f,1,0},{Vec3(ax,1.11f,0),.058f,.061f,1,0},
            {Vec3(ax,1.04f,.002f),.053f,.056f,1,0},{Vec3(ax,.985f,.002f),.046f,.049f,1,0},{Vec3(ax,.950f,.002f),.042f,.046f,1,0},{Vec3(ax,.938f,.002f),.0395f,.043f,1,0},{Vec3(ax,.934f,.002f),.034f,.038f,1,0} });
    }
    LHead = Loft({ {Vec3(0,1.50f,-.002f),.060f,.060f,1,0},{Vec3(0,1.555f,.004f),.060f,.062f,1,0},{Vec3(0,1.582f,.022f),.061f,.078f,.92f,0},{Vec3(0,1.61f,.024f),.068f,.088f,.92f,0},{Vec3(0,1.65f,.018f),.074f,.094f,.95f,0},
        {Vec3(0,1.69f,.012f),.077f,.097f,1,0},{Vec3(0,1.73f,.006f),.078f,.098f,1,0},{Vec3(0,1.77f,.002f),.070f,.090f,1,0},{Vec3(0,1.80f,0),.050f,.066f,1,0},{Vec3(0,1.815f,0),.016f,.022f,1,0} });
    for (int i = 0; i < 2; ++i) {
        float x = i ? .098f : -.098f;
        LBoot[i] = Loft({ {Vec3(x,.232f,-.010f),.050f,.056f,1,0},{Vec3(x,.200f,-.012f),.0505f,.057f,1,.02f},{Vec3(x,.155f,-.012f),.049f,.056f,1,.10f},{Vec3(x,.120f,-.008f),.047f,.067f,.98f,.36f},{Vec3(x,.085f,-.002f),.045f,.090f,.95f,.74f},
            {Vec3(x,.066f,.045f),.046f,.066f,.90f,1.15f},{Vec3(x,.055f,.085f),.049f,.050f,.86f,1.40f},{Vec3(x,.050f,.125f),.051f,.040f,.84f,1.52f},{Vec3(x,.047f,.160f),.047f,.035f,.86f,1.57f},{Vec3(x,.045f,.185f),.035f,.029f,.92f,1.57f},{Vec3(x,.043f,.195f),.018f,.016f,1,1.57f},{Vec3(x,.043f,.199f),.0006f,.0006f,1,1.57f} });
    }
}
