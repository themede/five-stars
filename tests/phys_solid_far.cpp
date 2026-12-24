// =============================================================================
//  phys_solid_far.cpp - the stacks and heaps of phys_solid_heap.cpp a kilometre
//  from the origin, where two neighbouring floats are 0.06 mm apart.
//
//  RED until RigidBody::owed (the travel a float this far out cannot show, kept
//  for the next sub step) is merged from the body sessions, and gapNow() in
//  Rigid.cpp adds it: without it a heap out here trembles by those 0.06 mm and
//  does not go to sleep. See docs/physics/solid.md.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_solid_far.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\phys\Hull.cpp src\phys\PhysMaterial.cpp
//       /Fobuild\tobj\ /Fe:build\phys_solid_far.exe
// =============================================================================
#define PHYS_SOLID_FAR
#include "phys_solid_heap.cpp"
