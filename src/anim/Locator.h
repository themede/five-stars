// =============================================================================
//  Locator.h - one table of named support points on a finished pose.
//
//  The skeleton already has empty nodes: socket_* for assets, plus plant / com /
//  look / sit / pole markers that are not deform joints. This is the query
//  layer a rigger would recognise - locators - so gameplay asks for "plant_l"
//  or "socket_weapon_r" the same way and gets a world matrix.
//
//  grasp_l / grasp_r are aliases of the weapon sockets, not a second pair of
//  bones. Evaluate after the pose (and after AssetKit if a grip was overridden).
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "AnimalRig.h"
#include <string>
#include <vector>

namespace pm {

class AssetKit;

enum class LocatorKind : int {
    Socket = 0,     // attach (socket_*)
    Plant,          // sole / ground contact
    Grasp,          // hand (alias of socket_weapon_*)
    Com,            // pelvis / centre of mass
    Look,           // head aim
    Sit,            // hip seat
    Pole            // IK elbow / knee
};

struct LocatorDef {
    std::string  name;
    LocatorKind  kind = LocatorKind::Socket;
    int          bone = -1;     // skeleton index this marker rides
};

struct LocatorXform {
    Vec3 pos;
    Quat rot = Quat::identity();
    bool valid = false;
};

class LocatorSet {
public:
    std::vector<LocatorDef>   locs;
    std::vector<LocatorXform> world;

    void bindHuman(const HumanRig& rig);
    void bindAnimal(const AnimalRig& rig);

    int  find(const char* name) const;

    // After pose.computeWorld(). Pass the kit so an aimed grip written over
    // socket_weapon_r shows up on both that socket and grasp_r.
    void evaluate(const Pose& pose, const AssetKit* kit = nullptr);

    const LocatorXform* get(const char* name) const;
    bool worldMatrix(const char* name, Mat4& out) const;

    static const char* kindName(LocatorKind k);
    static Vec3        kindColor(LocatorKind k);
    static LocatorKind kindFromName(const char* name);

private:
    void add(const char* name, LocatorKind kind, int bone);
};

} // namespace pm
