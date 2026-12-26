// =============================================================================
//  Quality.h - the four picture presets, in one place.
//
//  The launcher starts the game with `-quality <name>`, the studio panel has a
//  button for each, and both have to mean the same picture. A preset only
//  switches effects that cost frame time; how the image is graded - exposure,
//  contrast, the tone mapper - is taste, and is left alone. Ray tracing is left
//  alone too: it costs milliseconds and half a gigabyte that no preset may take
//  without being asked (docs/render/RAYTRACING.md).
// =============================================================================
#pragma once
#include "Renderer.h"
#include <cwchar>

namespace pm {

struct QualityPreset {
    const wchar_t* flag;        // what the command line calls it
    bool bloom, taa, ssr, ao, dof, motionBlur, pointShadows, lampHaze;
};

inline constexpr int kQualityCount = 4;
inline constexpr QualityPreset kQuality[kQualityCount] = {
    //  flag         bloom   taa    ssr    ao     dof    blur   lamp shadows, haze
    { L"low",        false,  true,  false, false, false, false, false, false },
    { L"medium",     true,   true,  false, true,  false, false, false, false },
    { L"high",       true,   true,  true,  true,  false, true,  false, true  },
    { L"ultra",      true,   true,  true,  true,  true,  true,  true,  true  },
};

inline void applyQuality(Renderer& g, int level) {
    if (level < 0 || level >= kQualityCount) return;
    const QualityPreset& q = kQuality[level];
    PostSettings& p = g.post();
    p.bloom = q.bloom; p.taa = q.taa; p.ssr = q.ssr; p.dof = q.dof; p.motionBlur = q.motionBlur;
    g.ao().enabled = q.ao;
    g.setPointShadows(q.pointShadows);
    g.lampHaze = q.lampHaze;
}

// Which preset the renderer is on right now, or -1 once a switch was flipped
// by hand.
inline int currentQuality(Renderer& g) {
    const PostSettings& p = g.post();
    for (int i = 0; i < kQualityCount; ++i) {
        const QualityPreset& q = kQuality[i];
        if (p.bloom == q.bloom && p.taa == q.taa && p.ssr == q.ssr && p.dof == q.dof &&
            p.motionBlur == q.motionBlur && g.ao().enabled == q.ao && g.pointShadows() == q.pointShadows && g.lampHaze == q.lampHaze)
            return i;
    }
    return -1;
}

inline int qualityFromName(const wchar_t* name) {
    for (int i = 0; i < kQualityCount; ++i)
        if (name && _wcsicmp(name, kQuality[i].flag) == 0) return i;
    return -1;
}

} // namespace pm
