// =============================================================================
//  SkinState.h - what the blood, the sweat and the sun do to somebody's skin.
//
//  Slow numbers, 0 .. 1, eased towards what the body is going through; the
//  pixel shader turns them into colour, shine and relief (living.hlsli).
//  A blow is not among the inputs: nobody flashes red here.
//
//    SkinDrive d;                          // all of it optional: a calm person at 18 C
//    d.effort = hero.effort(); d.coreC = heat.coreC(); ...
//    skin.update(dt, d, shape);
//    gfx.setBones(..., &skin.look());
//
//  Every step is an exact decay, so any frame rate gives the same skin.
// =============================================================================
#pragma once
#include <cstdint>
#include "../anim/SoftFlesh.h"
#include "../core/Math.h"

namespace pm {

enum SkinRegion : uint8_t { kSkinHead, kSkinForearm, kSkinUpperArm, kSkinTrunk, kSkinLeg, kSkinRegions };

struct SkinDrive {
    float effort = 0;                     // Character::effort(): 0 fresh, 1 spent
    float coreC = 37, skinC = 32.5f;      // BodyHeat
    float sweat = 0;                      // BodyHeat::sweat()
    float shiver = 0;                     // BodyHeat::shiver()
    float fear = 0;                       // 0 .. 1
    float shame = 0;                      // 0 .. 1: embarrassed or angry, the face alone
    float bloodLoss = 0;                  // BodyWounds::shock()
    float rinse = 0;                      // rain or the sea: takes the sweat off
    float sun = 0;                        // 0 .. 1 on the skin, already without shade
    float days = 0;                       // how much game time this step was, in days
    float cover[kSkinRegions] = { 0, 1, 1, 1, 1 };       // 1: under cloth
};

// Sixteen bytes for the shader, all 0 .. 255. All zero (`on` is the last one): the skin as it was painted.
struct SkinLook {
    uint8_t blush = 0, pallor = 0, blue = 0, goose = 0;
    uint8_t sweat = 0, run = 0, veinArm = 0, veinNeck = 0;
    uint8_t tan[kSkinRegions] = {};
    uint8_t face = 0;                     // the part of the blush that only the face has
    uint8_t seed = 0, on = 0;
};
static_assert(sizeof(SkinLook) == 16, "the shader reads four uints");

// The tan the maps were painted with: at this value the shader changes nothing.
constexpr float kPaintedTan = 0.35f;

class SkinState {
public:
    // `seed` tells two sweating people apart. The tan starts as somebody has it who wears a T-shirt.
    void init(uint32_t seed, float tanned = kPaintedTan);
    void update(float dt, const SkinDrive& d, const FigureShape& shape);
    const SkinLook& look() const { return m_look; }

    float blush() const { return m_blush; }
    float pallor() const { return m_pallor; }
    float blue() const { return m_blue; }
    float goose() const { return m_goose; }
    float sweat() const { return m_sweat; }
    float run() const { return m_run; }
    float veins() const { return m_vein; }
    float tan(int region) const { return m_tan[region]; }

    // For pictures and the test: "sweat=1,blush=.6,tan=.9" holds these values. Names as above, and
    // calm, spent, cold, afraid. False: a word it does not know.
    bool stage(const char* text);

private:
    void publish();
    float m_blush = 0, m_face = 0, m_pallor = 0, m_blue = 0, m_goose = 0, m_sweat = 0, m_run = 0, m_vein = 0;
    float m_tan[kSkinRegions] = { kPaintedTan, kPaintedTan, .15f, .05f, .10f };
    float m_held[9] = {}; uint32_t m_holds = 0;
    uint8_t m_seed = 0;
    SkinLook m_look;
};

// Somebody nobody computes a BodyHeat for: what air and work make of the skin once it has settled.
SkinDrive skinInAir(float airC, float effort, float fear);
// What an outfit leaves bare, by the names in WardrobeItems.h ("tee_crew", "shorts_chino").
void skinCover(const char* top, bool outer, const char* legs, float cover[kSkinRegions]);

// A shape for somebody who only has a share of fat (bodyFatShare in Physique.h): ordinary muscle.
FigureShape shapeFromFat(float fatShare, float female);

// Flesh and skin of one person together: what the drawing code keeps beside the bones.
struct LivingBody {
    SoftFlesh flesh;
    SkinState skin;
    FigureShape shape;
    FleshBody hang;
    bool born = false;
    void be(const FigureShape& s, float female, float hold, uint32_t seed) {
        shape = s; hang = fleshBody(s, female, hold);
        if (!born) skin.init(seed);
        born = true;
    }
};

} // namespace pm
