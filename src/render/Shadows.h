// =============================================================================
//  Shadows.h - cascaded shadow map fitting. Pure maths, no D3D.
//
//  One shadow map stretched over the whole view distance wastes almost all of
//  its resolution on ground the camera can barely see, so the frustum is split
//  by distance and each slice gets its own map. The two decisions that matter
//  are both about stability rather than quality:
//
//   * each cascade is fitted to the BOUNDING SPHERE of its frustum slice, not
//     to the corners. A sphere does not change size when the camera turns, so
//     the projection stays constant under rotation - fit to the corners and the
//     shadow crawls every time the player looks around.
//   * the centre is then snapped to whole texels of that cascade. Without it
//     the map shifts by sub-texel amounts each frame and every shadow edge
//     shimmers, which is far more distracting than a slightly softer edge.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

constexpr int kShadowCascades = 4;

struct CascadeView {
    Vec3  camPos;
    Vec3  camFwd, camRight, camUp;
    float tanHalfFovY = 0.5f;
    float aspect = 1.777f;
    float nearZ = 0.1f;
    float farZ  = 120.0f;   // how far shadows are wanted, not the camera's far
    Vec3  lightDir = Vec3(0, 1, 0);   // direction TO the light
};

class ShadowCascades {
public:
    void fit(const CascadeView& v, int mapSize);

    const Mat4& viewProj(int i) const { return m_viewProj[i]; }
    // Far distance of each cascade, along the camera's forward axis.
    float split(int i) const { return m_split[i]; }
    // World size of one shadow texel in that cascade - the scale the normal
    // offset bias has to be expressed in.
    float texelWorld(int i) const { return m_texel[i]; }
    // The sphere the cascade was fitted to, and how many metres of depth its
    // zero to one range spans - what turns a depth difference into a distance.
    const Vec3& center(int i) const { return m_center[i]; }
    float radius(int i)     const { return m_radius[i]; }
    float depthRange(int i) const { return m_depth[i]; }

private:
    Mat4  m_viewProj[kShadowCascades];
    float m_split[kShadowCascades] = {};
    float m_texel[kShadowCascades] = {};
    Vec3  m_center[kShadowCascades];
    float m_radius[kShadowCascades] = {};
    float m_depth[kShadowCascades] = {};
};

} // namespace pm
