// thing.h - what a thing carries for the game besides its look.
//
// A thing in an open world is used, not only seen: people sit on it, open it,
// get into it, bump into it, hear it. So a recipe declares, next to the shape:
//   mass and sound material;
//   collision: boxes, capsules, spheres, convex hulls, each with a surface
//     material (the physics plan's phys_materials names);
//   edges: kerb and step lips as segments, where feet trip;
//   sockets: named frames other things attach to (hinge, seat, steering wheel,
//     wheel hub, grip). A car's seat and hinge sockets come from its phys_car
//     nodes (docs/physics/PLAN.md section 5), they are not invented twice;
//   action points: where a person stands to do something (sit, open, enter),
//     which way they face, and the socket the action uses.
//
// THE THING FILE (<name>.thing) is text, one record per line, metres and kg,
// the thing's own frame (+Y up, +Z forward, origin on the ground):
//   thing 1
//   name <name>
//   mesh <file> parts <n>
//   atlas <index> <dir> <prefix>
//   mass <kg>
//   sound <material>
//   bounds <lo x y z> <hi x y z>
//   box <material> <centre xyz> <half xyz> <quat xyzw>
//   capsule <material> <a xyz> <b xyz> <radius>
//   sphere <material> <centre xyz> <radius>
//   hull <material> <n> <x y z>*n
//   edge <a xyz> <b xyz>
//   socket <name> <kind> <pos xyz> <quat xyzw>
//   action <kind> <pos xyz> <facing xyz> <radius> <socket|->
// Stage 4 packs this file, the mesh and the maps into one .fpk.
#pragma once
#include "base.h"

struct Shape3 {
    enum Kind { Box, Capsule, Sphere, Hull } kind = Box;
    std::string material = "default";
    Vec3 a, b;                 // box: centre, half size; capsule: ends; sphere: centre
    Quat rot;                  // box only
    float r = 0;               // capsule, sphere
    std::vector<Vec3> pts;     // hull
};
struct Socket { std::string name, kind; Vec3 pos; Quat rot; };
struct Action { std::string kind; Vec3 pos, facing; float radius = .5f; std::string socket; };
struct ThingData {
    std::string name;
    float mass = 0; std::string sound = "default";
    std::vector<Shape3> collision;
    std::vector<std::pair<Vec3,Vec3>> edges;
    std::vector<Socket> sockets;
    std::vector<Action> actions;
};
extern ThingData THING;          // filled by the recipe while it builds

// Recipe helpers (they write into THING; call them in the level 0 build only,
// guarded by `if (LOD == 0)`, or use them from Recipe::data).
void mass(float kg);
void sound(const std::string& material);
void collideBox(const std::string& material, const Vec3& c, const Vec3& half, const Quat& rot = Quat());
void collideCapsule(const std::string& material, const Vec3& a, const Vec3& b, float r);
void collideSphere(const std::string& material, const Vec3& c, float r);
void collideHull(const std::string& material, const std::vector<Vec3>& pts);
void edgeLine(const Vec3& a, const Vec3& b);
void socket(const std::string& name, const std::string& kind, const Vec3& pos, const Quat& rot = Quat());
void action(const std::string& kind, const Vec3& pos, const Vec3& facing, float radius = .5f, const std::string& socket = "");

// File: written next to the mesh; `extra` carries the mesh/atlas/bounds lines.
bool writeThing(const std::string& path, const ThingData& t, const std::vector<std::string>& extra);
bool readThing(const std::string& path, ThingData& t, std::vector<std::string>& extra, std::string& error);
// Checks a thing's data makes sense: mass > 0, every action's socket exists,
// facing is horizontal-ish and unit, collision inside the bounds (+5 cm).
std::vector<std::string> checkThing(const ThingData& t, const Vec3& lo, const Vec3& hi);
