// =============================================================================
//  HeadHair.h - strand hair on the head of the player: which style, which colour,
//  and the head without its cards while the strands are there.
//
//    HeadHair h;  h.load(gfx, "assets/character/man", err);     // the heads and what styles there are
//    h.wear(gfx, look, err);                                    // reads the pieces, a few milliseconds
//    h.update(gfx, seen);                                       // every frame, before the shadow passes
//    soldier.drawHead(gfx, far, depth, h.heads(far, cards));    // the bald head, or `cards` when it is far
//    h.draw(gfx);                                               // after it, in every pass
//
//  A person comes to the frame as a skinning matrix of the head and one of the
//  chest: standing, driving and falling are the same to it. docs/anatomy/HAIR.md.
// =============================================================================
#pragma once
#include "../render/StrandHair.h"
#include <string>
#include <vector>

namespace pm {

struct HeadLook {
    std::string style, beard, colour;         // names of files in hair/ and of hairColours(); empty style: bald, empty beard: none
    bool operator!=(const HeadLook& o) const { return style != o.style || beard != o.beard || colour != o.colour; }
    static HeadLook standard(bool woman);
    // One line of the save file, and back.
    std::string line() const { return (style.empty() ? "-" : style) + " " + (beard.empty() ? "-" : beard) + " " + colour; }
    void read(const std::string& line);
    // The next style (1), beard (2) or colour (3) out of what is there; false: no other.
    bool next(int what, const std::vector<std::string>& files);
    std::wstring words() const;               // for the clothes page
};

struct HeadSeen {
    Mat4 head, chest;                         // skinning matrices, bind pose to world
    Vec3 wind; float gust = 0, wet = 0;
    Vec3 sun = Vec3(0, 1, 0), eye; float pixel = .00077f;
    float dt = 1/60.f, clock = 0;
    const FacePose* face = nullptr;
    const float* hat = nullptr; float cloth = 0;       // Wardrobe::hatField(), Wardrobe::shoulders()
    bool hidden = false;                      // the camera sits in this head
};

class HeadHair {
public:
    ~HeadHair() { release(); }
    // `dir`: a folder with resident.mesh and hair/. False when either is missing: the cards stay.
    bool load(Renderer& gfx, const std::string& dir, std::string& error);
    void release();
    bool wear(Renderer& gfx, const HeadLook& look, std::string& error);
    const HeadLook& worn() const { return m_worn; }
    bool valid() const { return m_hair.valid(); }
    void update(Renderer& gfx, const HeadSeen& s);
    // The three levels of the head to draw at this distance: bald under strands, `cards` otherwise (null: the soldier's own).
    const GpuMesh* const* heads(const GpuMesh* const cards[3]) const { return m_shown ? m_bald : cards; }
    void draw(Renderer& gfx);
    bool shown() const { return m_shown; }
    // The styles found in the folder, by kind.
    const std::vector<std::string>& styles() const { return m_styles; }
    bool readGuides(Renderer& gfx, std::vector<HairF4>& out) { return m_hair.readGuides(kit(), gfx, out); }      // for the check
    const StrandHair& strands() const { return m_hair; }
    StrandHair& strands() { return m_hair; }
    float share = 1;                          // of the hairs, for slower cards
    static void shutdownKit();                // before the renderer goes

private:
    static StrandHairKit& kit();
    StrandHair m_hair; HeadLook m_worn; std::string m_dir;
    GpuMesh m_mesh[3]; const GpuMesh* m_bald[3] = {};
    HairFaceMesh m_face; Vec3 m_headBind, m_chestBind;
    std::vector<std::string> m_styles;
    bool m_shown = false, m_far = true;
};

} // namespace pm
