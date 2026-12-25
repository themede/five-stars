#include "Shadows.h"
#include <cmath>
#include <algorithm>

namespace pm {

// Practical split scheme: a blend of the logarithmic split, which is correct
// for a perspective projection, and a uniform one, which stops the first
// cascade from collapsing to a few centimetres. lambda 0 = uniform, 1 = log.
static float splitDistance(float n, float f, int i, int count, float lambda) {
    const float p = (float)(i + 1) / (float)count;
    const float logSplit = n * std::pow(f / n, p);
    const float uniform  = n + (f - n) * p;
    return lambda * logSplit + (1.0f - lambda) * uniform;
}

void ShadowCascades::fit(const CascadeView& v, int mapSize, bool lastOnly) {
    // A zoomed optic collapses tanH and every cascade shrinks with it, so the
    // shadow crawls while the player aims. Fit to at least a gameplay FOV.
    const float tanH = std::max(v.tanHalfFovY, 0.45f);
    const float tanW = tanH * v.aspect;
    const float a2   = tanW * tanW + tanH * tanH;
    const float size = (float)std::max(mapSize, 1);

    const Vec3 lightDir = normalizeSafe(v.lightDir, Vec3(0, 1, 0));
    // Light basis. The up reference flips near the poles so the cross product
    // never degenerates when the sun is directly overhead.
    const Vec3 lz = -lightDir;
    const Vec3 upRef = (std::fabs(lz.y) > 0.95f) ? Vec3(0, 0, 1) : Vec3(0, 1, 0);
    const Vec3 lx = normalizeSafe(cross(upRef, lz), Vec3(1, 0, 0));
    const Vec3 ly = cross(lz, lx);

    float near_ = v.nearZ;
    for (int i = 0; i < kShadowCascades; ++i) {
        if (lastOnly && i + 1 < kShadowCascades) { m_split[i] = 0.0f; m_texel[i] = 1.0f; m_viewProj[i] = Mat4::identity(); continue; }
        const float far_ = splitDistance(v.nearZ, v.farZ, i, kShadowCascades, 0.75f);
        m_split[i] = far_;

        // Bounding sphere of this frustum slice, in closed form. Solving
        // |nearCorner - C| = |farCorner - C| for a centre on the view axis.
        float z = (far_ + near_) * (1.0f + a2) * 0.5f;
        float radius;
        if (z > far_) {
            z = far_;
            radius = far_ * std::sqrt(a2);
        } else {
            const float dz = far_ - z;
            radius = std::sqrt(dz * dz + a2 * far_ * far_);
        }
        radius = std::max(radius, 0.05f);

        Vec3 center = v.camPos + v.camFwd * z;

        // Snap to whole texels of this cascade, in light space.
        const float texel = (2.0f * radius) / size;
        const float cx = std::floor(dot(center, lx) / texel) * texel;
        const float cy = std::floor(dot(center, ly) / texel) * texel;
        const float cz = dot(center, lz);
        center = lx * cx + ly * cy + lz * cz;
        m_texel[i] = texel;

        // Pull the eye back far enough that anything between the light and the
        // slice still casts into it. A tall building outside the slice is the
        // usual casualty of getting this wrong.
        const float back = radius + 40.0f;
        const Vec3 eye = center + lightDir * back;
        m_viewProj[i] = matLookAtLH(eye, center, upRef) *
                        matOrthoLH(2.0f * radius, 2.0f * radius, 0.05f, back + radius * 2.0f);

        near_ = far_;
    }
}

} // namespace pm
