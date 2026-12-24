#include "BoneMap.h"
#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace pm {

static std::string stripPrefix(const std::string& s, const char* pre) {
    const size_t n = std::strlen(pre);
    if (s.size() >= n && s.compare(0, n, pre) == 0) return s.substr(n);
    return s;
}

std::string normalizeBoneName(const char* raw) {
    std::string s;
    if (!raw) return s;
    s.reserve(std::strlen(raw));
    for (const char* p = raw; *p; ++p) {
        unsigned char c = (unsigned char)*p;
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        if (c == ':' || c == '|' || c == '.' || c == ' ' || c == '/' || c == '\\') c = '_';
        s.push_back((char)c);
    }
    // mixamorig_Hips, Armature_Hips, Character1_Hips
    s = stripPrefix(s, "mixamorig_");
    s = stripPrefix(s, "armature_");
    s = stripPrefix(s, "character1_");
    s = stripPrefix(s, "character_");
    s = stripPrefix(s, "bip01_");
    s = stripPrefix(s, "bip_");
    // Collapse runs of '_' and trim.
    std::string out;
    out.reserve(s.size());
    bool us = false;
    for (char c : s) {
        if (c == '_') {
            if (!out.empty()) us = true;
            continue;
        }
        if (us) { out.push_back('_'); us = false; }
        out.push_back(c);
    }
    return out;
}

static const char* aliasLookup(const std::string& n) {
    // Keyed on normalizeBoneName() of the imported joint. Value is the engine
    // deform name (never a socket). Keep this table growing; do not rename the
    // values - they are the contract clothes and weapons bind against.
    static const struct { const char* alias; const char* engine; } kTab[] = {
        // generic / blender
        { "hips", "pelvis" }, { "hip", "pelvis" }, { "pelvis", "pelvis" },
        { "spine", "spine_01" }, { "spine1", "spine_01" }, { "spine_1", "spine_01" },
        { "spine01", "spine_01" }, { "spine_01", "spine_01" },
        { "spine2", "spine_02" }, { "spine_2", "spine_02" }, { "spine02", "spine_02" },
        { "spine_02", "spine_02" }, { "spine3", "chest" }, { "spine_3", "chest" },
        { "spine03", "chest" }, { "spine_03", "chest" }, { "chest", "chest" },
        { "torso", "chest" }, { "upperchest", "chest" },
        { "neck", "neck" }, { "neck1", "neck" }, { "neck_01", "neck" },
        { "head", "head" }, { "head_end", "head_end" }, { "headtop_end", "head_end" },
        { "root", "root" },

        // mixamo (prefix already stripped)
        { "lefthip", "thigh_l" }, { "leftupleg", "thigh_l" }, { "upleg_l", "thigh_l" },
        { "leftleg", "calf_l" }, { "leftshin", "calf_l" },
        { "leftfoot", "foot_l" }, { "lefttoebase", "toe_l" }, { "lefttoe", "toe_l" },
        { "righthip", "thigh_r" }, { "rightupleg", "thigh_r" }, { "upleg_r", "thigh_r" },
        { "rightleg", "calf_r" }, { "rightshin", "calf_r" },
        { "rightfoot", "foot_r" }, { "righttoebase", "toe_r" }, { "righttoe", "toe_r" },
        { "leftshoulder", "clavicle_l" }, { "rightshoulder", "clavicle_r" },
        { "leftarm", "upperarm_l" }, { "leftforearm", "lowerarm_l" }, { "lefthand", "hand_l" },
        { "rightarm", "upperarm_r" }, { "rightforearm", "lowerarm_r" }, { "righthand", "hand_r" },

        // unreal mannequin / engine-style sides
        { "clavicle_l", "clavicle_l" }, { "clavicle_r", "clavicle_r" },
        { "upperarm_l", "upperarm_l" }, { "upperarm_r", "upperarm_r" },
        { "lowerarm_l", "lowerarm_l" }, { "lowerarm_r", "lowerarm_r" },
        { "hand_l", "hand_l" }, { "hand_r", "hand_r" },
        { "hand_end_l", "hand_end_l" }, { "hand_end_r", "hand_end_r" },
        { "thigh_l", "thigh_l" }, { "thigh_r", "thigh_r" },
        { "calf_l", "calf_l" }, { "calf_r", "calf_r" },
        { "foot_l", "foot_l" }, { "foot_r", "foot_r" },
        { "ball_l", "toe_l" }, { "ball_r", "toe_r" },
        { "toe_l", "toe_l" }, { "toe_r", "toe_r" },
        { "upperarm_twist_01_l", "upperarm_l" }, { "upperarm_twist_01_r", "upperarm_r" },
        { "lowerarm_twist_01_l", "lowerarm_l" }, { "lowerarm_twist_01_r", "lowerarm_r" },

        // blender rigify
        { "shoulder_l", "clavicle_l" }, { "shoulder_r", "clavicle_r" },
        { "upper_arm_l", "upperarm_l" }, { "upper_arm_r", "upperarm_r" },
        { "forearm_l", "lowerarm_l" }, { "forearm_r", "lowerarm_r" },
        { "shin_l", "calf_l" }, { "shin_r", "calf_r" },
        { "spine_001", "spine_01" }, { "spine_002", "spine_02" },
        { "spine_003", "chest" }, { "spine_004", "neck" }, { "spine_006", "head" },

        // cesium man (sample human that ships with the repo)
        { "skeleton_torso_joint_1", "pelvis" },
        { "skeleton_torso_joint_2", "spine_02" },
        { "torso_joint_3", "chest" },
        { "skeleton_neck_joint_1", "neck" },
        { "skeleton_neck_joint_2", "head" },
        { "skeleton_arm_joint_r", "upperarm_r" },
        { "skeleton_arm_joint_r_2", "lowerarm_r" },
        { "skeleton_arm_joint_r_3", "hand_r" },
        { "skeleton_arm_joint_l_4", "upperarm_l" },
        { "skeleton_arm_joint_l_3", "lowerarm_l" },
        { "skeleton_arm_joint_l_2", "hand_l" },
        { "leg_joint_r_1", "thigh_r" },
        { "leg_joint_r_2", "calf_r" },
        { "leg_joint_r_3", "foot_r" },
        { "leg_joint_r_5", "toe_r" },
        { "leg_joint_l_1", "thigh_l" },
        { "leg_joint_l_2", "calf_l" },
        { "leg_joint_l_3", "foot_l" },
        { "leg_joint_l_5", "toe_l" },
    };

    // Filled as it is made, so two threads that load people at once are safe.
    static const std::unordered_map<std::string, const char*> map = [] {
        std::unordered_map<std::string, const char*> m;
        for (const auto& row : kTab) m[row.alias] = row.engine;
        return m;
    }();
    auto it = map.find(n);
    return (it == map.end()) ? nullptr : it->second;
}

const char* engineBoneName(const char* importedName) {
    const std::string n = normalizeBoneName(importedName);
    if (n.empty()) return nullptr;
    // A socket or locator name is a marker, not a deform joint.
    if (n.rfind("socket_", 0) == 0) return nullptr;
    if (n.rfind("plant_", 0) == 0 || n.rfind("grasp_", 0) == 0 ||
        n.rfind("pole_", 0) == 0) return nullptr;
    if (n == "com" || n == "look" || n == "sit") return nullptr;
    if (const char* a = aliasLookup(n)) return a;
    return nullptr;
}

int findEngineBone(const HumanRig& rig, const char* importedName) {
    if (!importedName) return -1;
    int id = rig.skel.find(importedName);
    if (id >= 0 && rig.skel.bones[(size_t)id].isDeform()) return id;
    const char* eng = engineBoneName(importedName);
    if (!eng) {
        // Already an engine name, just differently cased / separated.
        const std::string n = normalizeBoneName(importedName);
        id = rig.skel.find(n.c_str());
        if (id >= 0 && rig.skel.bones[(size_t)id].isDeform()) return id;
        return -1;
    }
    id = rig.skel.find(eng);
    if (id >= 0 && !rig.skel.bones[(size_t)id].isDeform()) return -1;
    return id;
}

BoneRemap mapJointsToHuman(const std::vector<std::string>& jointNames, const HumanRig& rig) {
    BoneRemap m;
    m.srcToDst.assign(jointNames.size(), -1);
    for (size_t i = 0; i < jointNames.size(); ++i) {
        const int dst = findEngineBone(rig, jointNames[i].c_str());
        m.srcToDst[i] = dst;
        if (dst >= 0) ++m.mapped;
        else          ++m.unmapped;
    }
    return m;
}

void remapJointWeights(uint8_t bone[4], uint8_t weight[4],
                       const BoneRemap& map, const int* srcParent, int fallback) {
    float accW[256];
    for (int i = 0; i < 256; ++i) accW[i] = 0.0f;
    float dumped = 0.0f;

    auto resolve = [&](int src) -> int {
        if (src < 0 || src >= (int)map.srcToDst.size()) return fallback;
        int d = map.srcToDst[(size_t)src];
        if (d >= 0) return d;
        if (srcParent) {
            int p = srcParent[src];
            int guard = 0;
            while (p >= 0 && p < (int)map.srcToDst.size() && guard++ < 64) {
                d = map.srcToDst[(size_t)p];
                if (d >= 0) return d;
                p = srcParent[p];
            }
        }
        return fallback;
    };

    for (int i = 0; i < 4; ++i) {
        const float w = (float)weight[i] / 255.0f;
        if (w <= 0.0f) continue;
        const int dst = resolve((int)bone[i]);
        if (dst < 0 || dst > 255) dumped += w;
        else accW[dst] += w;
    }
    if (dumped > 0.0f && fallback >= 0 && fallback <= 255)
        accW[fallback] += dumped;

    int idx[256];
    int n = 0;
    for (int b = 0; b < 256; ++b) if (accW[b] > 0.0f) idx[n++] = b;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (accW[idx[j]] > accW[idx[i]]) std::swap(idx[i], idx[j]);

    const int take = n < 4 ? n : 4;
    if (take <= 0) {
        const int fb = fallback < 0 ? 0 : (fallback > 255 ? 255 : fallback);
        bone[0] = (uint8_t)fb;
        weight[0] = 255;
        bone[1] = bone[2] = bone[3] = 0;
        weight[1] = weight[2] = weight[3] = 0;
        return;
    }
    float sum = 0.0f;
    for (int i = 0; i < take; ++i) sum += accW[idx[i]];
    int leftover = 255;
    for (int i = 0; i < 4; ++i) {
        if (i >= take) { bone[i] = 0; weight[i] = 0; continue; }
        bone[i] = (uint8_t)idx[i];
        int w = (int)(accW[idx[i]] / sum * 255.0f + 0.5f);
        if (w > leftover) w = leftover;
        weight[i] = (uint8_t)w;
        leftover -= w;
    }
    weight[0] = (uint8_t)(weight[0] + leftover);
}

} // namespace pm
