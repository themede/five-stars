#include "JobProps.h"
#include "Traffic.h"

namespace pm {
using namespace nymesh;

namespace {
void parcel(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 card(.40f, .27f, .15f), tape(.52f, .42f, .27f), label(.66f, .66f, .62f), ink(.07f, .07f, .08f);
    box(m, Vec3(0, .17f, 0), Vec3(.24f, .17f, .18f), card);
    box(m, Vec3(0, .172f, 0), Vec3(.035f, .172f, .183f), tape);
    box(m, Vec3(.13f, .345f, .05f), Vec3(.075f, .003f, .05f), label);
    for (int i = 0; i < 4; ++i) box(m, Vec3(.13f, .349f, .02f + .02f * (float)i), Vec3(.05f - .008f * (float)(i % 2), .001f, .004f), ink);
}
void paper(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 page(.58f, .57f, .52f), ink(.12f, .12f, .13f);
    rod(m, Vec3(-.17f, .05f, 0), Vec3(.17f, .05f, 0), .05f, .05f, page, 10);      // rolled, with a band
    rod(m, Vec3(-.012f, .05f, 0), Vec3(.012f, .05f, 0), .053f, .053f, Vec3(.45f, .06f, .05f), 10);
    for (int i = -3; i <= 3; ++i) if (i) box(m, Vec3(.045f * (float)i, .101f, 0), Vec3(.004f, .001f, .02f), ink);
}
void crate(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Wood);
    const Vec3 board(.36f, .25f, .14f), dark(.20f, .14f, .08f);
    box(m, Vec3(0, .35f, 0), Vec3(.42f, .32f, .32f), dark);
    for (int k = 0; k < 4; ++k) {
        const float y = .08f + .18f * (float)k;
        box(m, Vec3(0, y, 0), Vec3(.45f, .075f, .35f), board);
    }
    for (float x : { -.40f, .40f }) for (float z : { -.355f, .355f }) box(m, Vec3(x, .35f, z), Vec3(.05f, .35f, .012f), board * 1.15f);
    box(p.of(NySkin::Metal), Vec3(0, .35f, 0), Vec3(.03f, .355f, .357f), Vec3(.10f, .10f, .11f));
}
// Two inflated legs and a beam over a street, a line on the road between them.
void gate(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 orange(.62f, .26f, .03f), white(.66f, .66f, .64f), black(.05f, .05f, .06f);
    const float half = 6.6f, high = 6.4f;
    for (float x : { -half, half }) {
        for (int i = 0; i < 8; ++i)
            drum(m, Vec3(x, .4f + .8f * (float)i, 0), i % 2 ? .40f : .43f, .4f, 0, i % 2 ? white : orange, 12);
        box(m, Vec3(x, .06f, 0), Vec3(.75f, .06f, .75f), black);
    }
    rod(m, Vec3(-half - .4f, high, 0), Vec3(half + .4f, high, 0), .48f, .48f, orange, 14);
    for (int side = -1; side <= 1; side += 2)
        for (int i = 0; i < 22; ++i)
            for (int j = 0; j < 2; ++j)
                box(m, Vec3(-3.15f + .3f * (float)i, high - .15f + .3f * (float)j, .49f * (float)side), Vec3(.15f, .15f, .02f), (i + j) % 2 ? black : white);
    for (int i = 0; i < 12; ++i)
        box(p.glow, Vec3(-half + 1.2f * (float)i, high + .5f, 0), Vec3(.06f, .06f, .06f), Vec3(1.0f, .62f, .18f));
}
// A mosaic the size of a hand on a stand, with light of its own: something to find.
void tile(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 tones[] = { { .08f, .28f, .42f }, { .62f, .60f, .50f }, { .55f, .34f, .06f }, { .10f, .40f, .30f } };
    lathe(p.of(NySkin::Metal), Vec3(), { { .16f, 0 }, { .16f, .03f }, { .03f, .05f }, { .025f, .80f }, { .07f, .82f } }, Vec3(.30f, .24f, .12f), 12);
    box(m, Vec3(0, 1.02f, 0), Vec3(.21f, .21f, .025f), Vec3(.10f, .10f, .11f));
    for (int side = -1; side <= 1; side += 2)
        for (int i = 0; i < 7; ++i)
            for (int j = 0; j < 7; ++j) {
                const int ring = std::max(std::abs(i - 3), std::abs(j - 3)), cross = i == 3 || j == 3;
                box(m, Vec3((float)(i - 3) * .056f, 1.02f + (float)(j - 3) * .056f, .027f * (float)side), Vec3(.024f, .024f, .006f),
                    tones[ring == 3 ? 0 : cross ? 2 : ring % 2 ? 1 : 3]);
            }
    box(p.glow, Vec3(0, 1.26f, 0), Vec3(.05f, .015f, .05f), Vec3(1.0f, .80f, .35f));
}
void table(NyPart& p) {
    SimpleMeshData& wood = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(wood, Vec3(0, .72f, 0), Vec3(.60f, .02f, .42f), Vec3(.28f, .18f, .10f));
    box(m, Vec3(0, .745f, 0), Vec3(.56f, .006f, .38f), Vec3(.03f, .20f, .10f));
    for (float x : { -.52f, .52f }) for (float z : { -.34f, .34f }) rod(p.of(NySkin::Metal), Vec3(x * .85f, 0, z), Vec3(x, .71f, z), .015f, .015f, Vec3(.2f, .2f, .21f), 6);
    for (int i = 0; i < 5; ++i)
        block(m, Vec3(-.26f + .12f * (float)i, .755f, .06f), Vec3(.031f, 0, .004f), Vec3(0, .002f, 0), Vec3(-.004f, 0, .044f), Vec3(.68f, .67f, .63f));
    for (int i = 0; i < 2; ++i) box(m, Vec3(.24f + .06f * (float)i, .765f, -.12f), Vec3(.014f, .014f, .014f), Vec3(.70f, .70f, .68f));
    for (int i = 0; i < 6; ++i) drum(m, Vec3(-.36f, .756f + .008f * (float)i, -.16f), .022f, .004f, 0, i % 2 ? Vec3(.5f, .05f, .05f) : Vec3(.6f, .6f, .56f), 10);
}
const Vec3 kRacers[] = { { .55f, .05f, .04f }, { .04f, .20f, .50f }, { .60f, .45f, .04f }, { .05f, .05f, .06f }, { .50f, .52f, .54f }, { .06f, .34f, .16f } };
}

JobProps::JobProps() {
    models.resize(Count);
    void (*const make[Count])(NyPart&) = { parcel, paper, crate, gate, tile, table };
    for (int i = 0; i < Count; ++i) {
        make[i](models[(size_t)i].part);
        models[(size_t)i].part.range = i == Gate ? 0.0f : 120.0f;
    }
}

void JobProps::show(const JobState& s) {
    m_props.clear();
    m_people.clear();
    m_damage = s.kind == JobKind::Tow && s.mood >= 0.0f ? 1.0f - s.mood : 0.0f;
    if (!s.running()) return;
    m_props = s.props;
    for (const JobProp& p : m_props)
        if (p.thing == JobThing::Person) m_people.push_back({ p.pos, p.yaw, p.id * 3 + (int)s.kind * 5 + 1 });
}

void JobProps::update(double seconds, float, const Vec3&) {
    for (NyModel& m : models) m.at.clear();
    for (const JobProp& p : m_props) {
        int model = -1;
        Mat4 turn = matFromQuatPos(Quat::rotY(p.yaw), p.pos);
        switch (p.thing) {
        case JobThing::Parcel: model = Parcel; break;
        case JobThing::Paper:  model = Paper; break;
        case JobThing::Crate:  model = Crate; break;
        case JobThing::Gate:   model = Gate; break;
        case JobThing::Table:  model = Table; break;
        case JobThing::Tile:
            model = Tile;
            turn = matFromQuatPos(Quat::rotY((float)std::fmod(seconds * 0.7, 6.283185307)), p.pos);
            break;
        default: break;
        }
        if (model >= 0) models[(size_t)model].at.push_back(turn);
    }
}

void JobProps::drawCars(Renderer& gfx, const Traffic& traffic, const Vec3& eye, bool shadowPass) const {
    const Vec3 up(0, 0.52f, 0);          // a car's place is its centre of mass
    for (const JobProp& p : m_props) {
        const int n = std::abs(p.id);
        if (p.thing == JobThing::Rival)
            traffic.drawCar(gfx, shadowPass, eye, n % 2 ? CarKind::Muscle : CarKind::Hatchback, p.pos + up, p.yaw, 0, 0, kRacers[n % 6]);
        else if (p.thing == JobThing::Ghost)
            traffic.drawCar(gfx, shadowPass, eye, CarKind::Muscle, p.pos + up, p.yaw, 0, 0, Vec3(.55f, .60f, .66f));
        else if (p.thing == JobThing::DeadCar || p.thing == JobThing::TowedCar)
            traffic.drawCar(gfx, shadowPass, eye, n % 2 ? CarKind::Muscle : CarKind::Hatchback, p.pos + up, p.yaw, 0, 0, kRacers[(n + 3) % 6],
                            0, std::max(m_damage, n == 2 ? 0.30f : 0.05f));
    }
}

} // namespace pm
