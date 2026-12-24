// A real Crowd with some of it on the ground: how often and how deep the walkers
// are in them. Measures only; run it on a tree before and after touch_floor_wire.js.
//   touch_floor_crowd.exe <people> <down> <radius m>
//    cl /nologo /std:c++17 /EHsc /W4 /O2 tests\touch_floor_crowd.cpp src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\game\CarContact.cpp src\game\Character.cpp src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp src\touch\BodyShape.cpp src\touch\Underfoot.cpp src\body\BodyTypes.cpp
#include "../src/game/Crowd.h"
#include "../src/touch/BodyShape.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace pm;
int main(int argc, char** v) {
  static char d1[]="8", d2[]="2", d3[]="3"; char* def[]={v[0],d1,d2,d3}; if (argc<4) v=def;
  const int people=atoi(v[1]), down=atoi(v[2]); const float radius=(float)atof(v[3]);
  int walkers=0, deep=0, falls=0, nan=0, pairDeep=0; float worst=0, jump=0; double ms=0; int fr=0;
  for (uint32_t seed=1; seed<=4; ++seed) {
    HumanRig rig; rig.build(1.79f); Crowd c; c.init(&rig, people, seed*7717u, radius);
    Character hero; hero.init(Vec3(500,0,500),0); const float dt=1/60.f;
    for (int i=0;i<down;i++) c.knockDown(c.actor(i).entity, Vec3(i&1?3.f:-3.f,0,1), 1.2f);
    std::vector<BodyShape> s((size_t)people); std::vector<Vec3> was((size_t)people); std::vector<char> wasUp((size_t)people,1);
    for (int f=0; f<900; ++f) {
      for (int i=0;i<down;i++) if (c.actor(i).fall.phase()==FallPhase::Down) c.actor(i).fall.holdDown();
      c.think(dt, hero.state().pos, 0.3f);
      const auto t0=std::chrono::steady_clock::now();
      c.resolve(hero, 0.3f, dt); 
      ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); ++fr;
      c.animate(dt);
      for (int i=0;i<people;i++) { const Actor& a=c.actor(i); shapeFromPose(a.rig,a.pose,s[(size_t)i]);
        if (!(a.pos().x==a.pos().x)) ++nan;
        const bool up=!a.fall.active(); if (i>=down && wasUp[(size_t)i] && !up) ++falls; wasUp[(size_t)i]=up;
        if (f>150 && i>=down) jump=std::max(jump,lengthXZ(a.pos()-was[(size_t)i])/dt); was[(size_t)i]=a.pos(); }
      if (f<150) continue;
      for (int i=down;i<people;i++) { if (c.actor(i).fall.active()) continue;
        for (int j=0;j<down;j++) { if (!c.actor(j).fall.grounded() || lengthXZ(c.actor(i).pos()-c.actor(j).pos())>2) continue;
          const TouchContact t=nearestTouch(s[(size_t)i], s[(size_t)j]); ++walkers; if (t.depth>0.03f) ++deep; worst=std::max(worst,t.depth); } }
      for (int i=0;i<down;i++) for (int j=i+1;j<down;j++) if (f==899 && lengthXZ(c.actor(i).pos()-c.actor(j).pos())<2.5f && nearestTouch(s[(size_t)i],s[(size_t)j]).depth>0.02f) ++pairDeep;
    }
  }
  printf("people %d down %d r %.0f: near frames %d, deeper than 3 cm %d (%.1f%%), worst %.3f m, walkers fell %d, lying pairs inside %d, fastest move %.1f m/s, nan %d, resolve %.3f ms\n",people,down,radius,walkers,deep,100.0*deep/std::max(walkers,1),worst,falls,pairDeep,jump,nan,ms/fr);
}
