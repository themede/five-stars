// StoryProps.cpp - the few things of the story that can be found lying about.
#include "StoryProps.h"

namespace pm {
using namespace nymesh;

namespace {
const Vec3 kPage(.58f, .57f, .51f), kInk(.10f, .10f, .11f), kBrass(.46f, .34f, .12f);

// A bound year of newspapers, open on the floor.
void papers(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(m, Vec3(0, .012f, 0), Vec3(.34f, .012f, .25f), Vec3(.24f, .07f, .06f));
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side;
        block(m, Vec3(.165f * s, .042f, 0), Vec3(.160f, .010f * -s, 0), Vec3(0, .016f, 0), Vec3(0, 0, .235f), kPage);
        box(m, Vec3(.165f * s, .062f, -.17f), Vec3(.120f, .001f, .022f), kInk);                        // a headline
        for (int c = 0; c < 3; ++c)
            for (int i = 0; i < 9; ++i) box(m, Vec3(.165f * s + .09f * (float)(c - 1), .0615f, -.11f + .034f * (float)i), Vec3(.034f, .001f, .005f), kInk * 2.2f);
    }
}
// Four hundred strokes in fives on a slab against the wall, and a lamp left before it.
void marks(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(m, Vec3(0, .70f, -.04f), Vec3(.80f, .70f, .04f), Vec3(.16f, .15f, .14f));
    for (int r = 0; r < 8; ++r)
        for (int g = 0; g < 10; ++g) {
            const float x = -.70f + .148f * (float)g, y = 1.28f - .155f * (float)r;
            for (int i = 0; i < 4; ++i) box(m, Vec3(x + .022f * (float)i, y, .003f), Vec3(.0035f, .046f, .003f), Vec3(.56f, .55f, .50f));
            beam(m, Vec3(x - .014f, y - .036f, .005f), Vec3(x + .080f, y + .036f, .005f), .0035f, Vec3(.56f, .55f, .50f));
        }
    SimpleMeshData& iron = p.of(NySkin::Metal);
    drum(iron, Vec3(.55f, .02f, .30f), .075f, .02f, 0, Vec3(.12f, .12f, .12f), 12);
    drum(p.glow, Vec3(.55f, .11f, .30f), .045f, .07f, 0, Vec3(1.0f, .70f, .30f), 10);
    drum(iron, Vec3(.55f, .20f, .30f), .075f, .02f, .03f, Vec3(.12f, .12f, .12f), 12);
}
// Volume ninety-three, upright, with its neighbours fallen over.
void book(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 calf(.30f, .15f, .06f), red(.40f, .05f, .04f);
    box(m, Vec3(0, .15f, 0), Vec3(.036f, .15f, .11f), calf);
    box(m, Vec3(0, .151f, .006f), Vec3(.030f, .143f, .110f), kPage);
    for (float y : { .06f, .16f, .25f }) box(m, Vec3(0, y, -.110f), Vec3(.037f, .014f, .003f), y == .16f ? red : kBrass);
    box(m, Vec3(.17f, .036f, .01f), Vec3(.15f, .036f, .11f), calf * .8f);
    block(m, Vec3(-.15f, .075f, 0), Vec3(.10f, .055f, 0), Vec3(-.017f, .031f, 0), Vec3(0, 0, .11f), calf * 1.2f);
}
// Off the end of a choir stall: a cat that has been asleep since the oak was cut.
void cat(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Wood);
    const Vec3 oak(.27f, .16f, .08f), worn(.40f, .26f, .14f);
    box(m, Vec3(0, .45f, 0), Vec3(.09f, .45f, .17f), oak);
    box(m, Vec3(0, .92f, 0), Vec3(.13f, .025f, .23f), oak * 1.2f);
    ball(m, Vec3(0, 1.02f, -.04f), Vec3(.09f, .085f, .15f), worn, 7, 12);
    ball(m, Vec3(.02f, 1.03f, .13f), Vec3(.060f, .055f, .060f), worn, 6, 10);
    for (float x : { -.012f, .052f }) drum(m, Vec3(x, 1.092f, .13f), .018f, .018f, .036f, worn, 4);
    for (int i = 0; i < 7; ++i) {                     // the tail, round to the nose
        const float a = 3.3f - .36f * (float)i, b = a - .36f;
        rod(m, Vec3(.115f * std::sin(a), .965f, .02f + .185f * std::cos(a)), Vec3(.115f * std::sin(b), .965f, .02f + .185f * std::cos(b)), .021f, .021f, worn, 6);
    }
}
// On its cradle, with the letter on its head.
void barrel(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Wood);
    const Vec3 oak(.33f, .21f, .11f), iron(.13f, .12f, .12f);
    const float ring[] = { .30f, .36f, .39f, .39f, .36f, .30f };
    for (int i = 0; i < 5; ++i) rod(m, Vec3(0, .52f, -.50f + .20f * (float)i), Vec3(0, .52f, -.30f + .20f * (float)i), ring[i], ring[i + 1], oak * (i % 2 ? 1.0f : .93f), 18);
    for (float z : { -.46f, -.20f, .20f, .46f }) { const float r = std::fabs(z) > .3f ? .325f : .388f; rod(p.of(NySkin::Metal), Vec3(0, .52f, z - .02f), Vec3(0, .52f, z + .02f), r, r, iron, 18); }
    for (float z : { -.32f, .32f }) { box(m, Vec3(0, .06f, z), Vec3(.36f, .06f, .05f), oak * .6f); for (float x : { -.30f, .30f }) box(m, Vec3(x, .16f, z), Vec3(.05f, .12f, .05f), oak * .6f); }
    SimpleMeshData& paint = p.of(NySkin::Plaster);    // a D, in lime
    const Vec3 lime(.62f, .61f, .56f);
    box(paint, Vec3(-.07f, .52f, .503f), Vec3(.018f, .13f, .004f), lime);
    for (int i = 0; i < 8; ++i) {
        const float a = PI * (float)i / 8.0f, b = PI * (float)(i + 1) / 8.0f;
        beam(paint, Vec3(-.07f + .15f * std::sin(a), .52f + .115f * std::cos(a), .503f), Vec3(-.07f + .15f * std::sin(b), .52f + .115f * std::cos(b), .503f), .016f, lime);
    }
}
// Furled, leaning on nothing in particular; its handle is a duck.
void umbrella(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 cloth(.05f, .12f, .24f), duck(.62f, .42f, .05f);
    drum(p.of(NySkin::Metal), Vec3(0, .02f, 0), .13f, .02f, 0, Vec3(.20f, .20f, .21f), 14);
    rod(p.of(NySkin::Metal), Vec3(0, .03f, 0), Vec3(0, .86f, 0), .008f, .008f, Vec3(.3f, .3f, .3f), 6);
    lathe(m, Vec3(), { { .010f, .10f }, { .034f, .30f }, { .052f, .62f }, { .040f, .70f }, { .012f, .72f } }, cloth, 9);
    rod(m, Vec3(0, .565f, 0), Vec3(0, .585f, 0), .054f, .054f, cloth * 2.0f, 9);
    rod(m, Vec3(0, .84f, 0), Vec3(0, .93f, .015f), .018f, .022f, duck, 8);
    ball(m, Vec3(0, .955f, .02f), Vec3(.034f, .034f, .038f), duck, 6, 10);
    box(m, Vec3(0, .945f, .070f), Vec3(.018f, .006f, .024f), Vec3(.60f, .20f, .03f));
    for (float x : { -.028f, .028f }) ball(m, Vec3(x, .966f, .036f), Vec3(.006f, .006f, .006f), kInk, 4, 6);
}
// Senator: the size of a loaf, and convinced of it.
void dog(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 coat(.46f, .33f, .19f), pale(.60f, .52f, .40f);
    ball(m, Vec3(0, .165f, 0), Vec3(.065f, .062f, .125f), coat, 7, 12);
    ball(m, Vec3(0, .158f, .085f), Vec3(.050f, .055f, .050f), pale, 6, 10);
    ball(m, Vec3(0, .255f, .130f), Vec3(.050f, .048f, .054f), coat, 7, 12);
    ball(m, Vec3(0, .240f, .185f), Vec3(.022f, .020f, .032f), pale, 5, 8);
    ball(m, Vec3(0, .250f, .215f), Vec3(.009f, .008f, .007f), kInk, 4, 6);
    for (float x : { -1.0f, 1.0f }) {
        ball(m, Vec3(.022f * x, .270f, .175f), Vec3(.007f, .007f, .006f), kInk, 4, 6);
        block(m, Vec3(.045f * x, .300f, .118f), Vec3(.013f, 0, 0), Vec3(.012f * x, .032f, 0), Vec3(0, 0, .010f), coat * .7f);
        for (float z : { -.075f, .080f }) rod(m, Vec3(.036f * x, 0, z), Vec3(.036f * x, .13f, z), .013f, .019f, pale, 6);
    }
    rod(m, Vec3(0, .195f, -.110f), Vec3(0, .285f, -.150f), .013f, .006f, coat, 6);
    rod(m, Vec3(0, .205f, .098f), Vec3(0, .222f, .106f), .051f, .049f, Vec3(.50f, .05f, .05f), 10);      // the collar of office
}
// Over the head of somebody the case goes on with: ten past four.
void clock(NyPart& p) {
    const Vec3 gold(1.0f, .66f, .18f);
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (int i = 0; i < 20; ++i) {
        const float a = TWO_PI * (float)i / 20.0f, b = TWO_PI * (float)(i + 1) / 20.0f;
        beam(p.glow, Vec3(.15f * std::sin(a), .15f + .15f * std::cos(a), 0), Vec3(.15f * std::sin(b), .15f + .15f * std::cos(b), 0), .012f, gold);
    }
    rod(m, Vec3(0, .15f, -.008f), Vec3(0, .15f, .008f), .142f, .142f, Vec3(.05f, .06f, .08f), 20);
    for (float z : { -.012f, .012f }) {
        const float s = z > 0.0f ? 1.0f : -1.0f;      // right from behind as well
        beam(p.glow, Vec3(0, .15f, z), Vec3(.075f * std::sin(2.18f) * s, .15f + .075f * std::cos(2.18f), z), .009f, gold);
        beam(p.glow, Vec3(0, .15f, z), Vec3(.115f * std::sin(1.047f) * s, .15f + .115f * std::cos(1.047f), z), .007f, gold);
    }
}
// Over a stranger's: something to say.
void bubble(NyPart& p) {
    const Vec3 pale(.70f, .86f, 1.0f);
    box(p.of(NySkin::Metal), Vec3(0, .16f, 0), Vec3(.155f, .095f, .008f), Vec3(.05f, .06f, .08f));
    for (float y : { .06f, .26f }) box(p.glow, Vec3(0, y, 0), Vec3(.165f, .010f, .010f), pale);
    for (float x : { -.160f, .160f }) box(p.glow, Vec3(x, .16f, 0), Vec3(.010f, .10f, .010f), pale);
    for (float x : { -.08f, 0.0f, .08f }) box(p.glow, Vec3(x, .16f, 0), Vec3(.018f, .018f, .013f), pale);
    beam(p.glow, Vec3(-.05f, .055f, 0), Vec3(-.09f, 0, 0), .010f, pale);
    beam(p.glow, Vec3(-.09f, 0, 0), Vec3(.02f, .055f, 0), .010f, pale);
}
}

StoryProps::StoryProps() {
    void (*const make[Count])(NyPart&) = { papers, marks, book, cat, barrel, umbrella, dog, clock, bubble };
    models.resize(Count);
    for (int i = 0; i < Count; ++i) {
        make[i](models[(size_t)i].part);
        models[(size_t)i].part.range = i >= Clock ? 160.0f : 80.0f;
    }
}

void StoryProps::show(const StoryState& s) {
    m_props = s.props;
    m_people.clear();
    for (const StoryProp& p : m_props) if (p.thing == StoryThing::Person) m_people.push_back({ p.pos, p.yaw, p.id });
}

void StoryProps::update(double seconds, float, const Vec3&) {
    for (NyModel& m : models) m.at.clear();
    const float turn = (float)std::fmod(seconds * 0.9, 6.283185307), swing = (float)std::sin(std::fmod(seconds * 5.0, 6.283185307));
    for (const StoryProp& p : m_props) {
        if (p.thing == StoryThing::Person || p.thing == StoryThing::Car) continue;
        const bool marker = p.thing == StoryThing::Marker;
        const int model = marker ? (p.id ? Clock : Bubble) : (int)p.thing - (int)StoryThing::Papers;
        const float yaw = marker ? turn : p.thing == StoryThing::Dog ? p.yaw + 0.12f * swing : p.yaw;       // he is glad to be found
        models[(size_t)model].at.push_back(matFromQuatPos(Quat::rotY(yaw), p.pos + Vec3(0, marker ? 0.03f * swing : 0.0f, 0)));
    }
}

} // namespace pm
