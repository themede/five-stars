// =============================================================================
//  SignLights.h - what glows in a street lights the street.
//
//  Neon, lit letters and shop windows are drawn as bright surfaces, and a bright
//  surface alone throws no light: the pavement under a red sign stayed grey. This
//  reads the very triangles that glow, once, and makes lamps of them:
//
//    gather()  every few metres of wall become one lamp - as strong as its glass is
//              large and bright, as wide as it is, shining the way it faces
//    pick()    the few that matter most from where the eye is. The weakest of them
//              fade in and out, so walking down a street nothing pops
//
//  A lamp here is a flat glowing patch: radiance times area is what it sends
//  straight ahead (PunctualLight::intensity), so a sign and its light agree.
//  No renderer in here: tests/sign_lights.cpp runs it alone.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"

namespace pm {

struct SimpleMeshData;

struct SignLight {
    Vec3  pos, out;                 // the middle of the patch, and where it faces
    Vec3  light;                    // colour times area at a radiance of one, square metres
    float radius = 0.5f;            // half its size
    bool  window = false;           // a shop window: its glass is dimmer, and rays find it by themselves
};

struct SignLightPick { SignLight lamp; float share = 1; };       // share: 0..1, faded near the cut

class SignLights {
public:
    static constexpr float kPatch = 3.0f;        // metres of wall to one lamp
    static constexpr float kLeast = 0.012f;      // square metres of white: less is a button, not a lamp
    // What the renderer lets them emit at full night is 26 and 0.85. Judged by eye in the street:
    // tubes stand in troughs and light a little less, a shop's lamps shine out past what is seen of it.
    static constexpr float kGlow = 18.0f, kWindow = 1.25f;

    void clear() { m_all.clear(); m_cells.clear(); }
    // `known` are lamps the game lights already: what glows within `bulb` metres of one is its bulb.
    void gather(const SimpleMeshData& glow, const std::vector<Vec3>& known, float bulb = 0.9f);
    // The panes of shops among a facade's glass (CityRender keeps the kind of room in blue).
    void gatherWindows(const SimpleMeshData& glass);
    void finish();                               // once, after the last gather

    // At most `most`, strongest first. `ahead` is where the eye looks.
    void pick(const Vec3& eye, const Vec3& ahead, size_t most, bool windows, std::vector<SignLightPick>& out) const;
    // How far a patch is worth lighting, metres.
    static float reach(const SignLight& l);
    static float strength(const SignLight& l) { return (l.window ? kWindow : kGlow) * luma(l.light); }

    size_t size() const { return m_all.size(); }
    const std::vector<SignLight>& all() const { return m_all; }

private:
    static float luma(const Vec3& c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
    struct Cell { int x, z; unsigned first, count; };
    static constexpr float kCell = 32.0f;
    std::vector<SignLight> m_all;
    std::vector<Cell> m_cells;                   // sorted by x, then z
};

} // namespace pm
