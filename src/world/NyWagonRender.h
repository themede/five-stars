// NyWagonRender.h - puts the models of the working vehicles where CityService says they
// are: every piece near by, one mesh far off, and the heaps of bags on the kerb.
#pragma once
#include <vector>
#include "NyWagon.h"

namespace pm {
class Renderer;
class NewYorkRender;
class CityService;

class NyWagonRender {
public:
    bool create(Renderer& gfx, NewYorkRender& render);
    void update(NewYorkRender& render, const CityService& service, const Vec3& eye);

    float nearSight = 70.0f;             // m: all the pieces inside this
    float farSight = 420.0f;             // ... and nothing outside this
    size_t drawn() const { return m_drawn; }

private:
    struct Piece { WagonPiece how; int model = -1; std::vector<Mat4> at; };      // `how.part` is empty: it is in the renderer
    struct Model { std::vector<Piece> pieces; int whole = -1, trailer = -1; std::vector<Mat4> wholeAt, trailerAt; };
    std::vector<Model> m_models;         // kind * kLooks + look
    int m_piles[3] = { -1, -1, -1 };
    std::vector<Mat4> m_pileAt[3];
    std::vector<uint8_t> m_near;         // of each unit: which one it had, so the change does not flicker
    size_t m_drawn = 0;
};
} // namespace pm
