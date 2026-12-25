// Dogs, cats, the rat and the squirrel: one body plan. All measures but the lengths of
// the coat are in units of the height at the shoulder.
#include "NyAnimals.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyanimal {
namespace {
enum class Ear { Prick, Drop, Small, Round, Tuft };
struct Fur {
    float high;                    // the shoulder, metres
    float fore, aft;               // from the middle to the legs
    float wide, chest, waist;      // half widths, half heights
    float trunk;                   // the trunk's middle over the ground
    float neckUp, neckOut, neckR;
    float skull, skullLong, muzzle, muzzleR;
    Ear   ear; float earBig;
    float tail, tailR, tailTip, tailLift;      // lift: how far it curls up over its length
    float leg, legR;               // thickness at the top, at the paw
    float shaggy;                  // 0 smooth .. 1 hair hanging in tufts
    Vec3  back, belly, face, paw, ears, tip, nose;
};
Fur furOf(AnimalKind k, int look) {
    const Vec3 black(.030f, .028f, .027f), white(.60f, .58f, .54f), pink(.42f, .20f, .18f);
    switch (k) {
    case AnimalKind::Dog:
        switch (look % 4) {
        case 0:      // a small rough terrier, white with a tan saddle
            return { .31f, .46f, .50f, .150f, .235f, .19f, .74f, .34f, .20f, .13f, .150f, .17f, .20f, .080f, Ear::Drop, .15f, .42f, .050f, .030f, .34f, .085f, .052f, .5f, Vec3(.42f, .25f, .12f), white, Vec3(.46f, .29f, .15f), white, Vec3(.30f, .17f, .08f), white, black };
        case 1:      // a lean hound, brindled brown
            return { .60f, .43f, .47f, .115f, .230f, .125f, .76f, .36f, .26f, .085f, .095f, .14f, .23f, .052f, Ear::Drop, .13f, .62f, .030f, .012f, .10f, .070f, .034f, 0, Vec3(.27f, .16f, .09f), Vec3(.40f, .29f, .20f), Vec3(.24f, .14f, .08f), Vec3(.48f, .40f, .31f), Vec3(.17f, .10f, .06f), Vec3(.42f, .33f, .24f), black };
        case 2:      // a shepherd: black back, tan below, ears up
            return { .59f, .46f, .52f, .130f, .235f, .17f, .76f, .33f, .23f, .105f, .110f, .15f, .22f, .060f, Ear::Prick, .16f, .66f, .062f, .030f, -.10f, .085f, .042f, .25f, Vec3(.055f, .050f, .046f), Vec3(.40f, .25f, .12f), Vec3(.20f, .13f, .07f), Vec3(.42f, .27f, .14f), Vec3(.06f, .05f, .045f), Vec3(.05f, .045f, .04f), black };
        default:     // a big shaggy grey one
            return { .56f, .44f, .48f, .170f, .260f, .24f, .74f, .30f, .20f, .150f, .150f, .17f, .16f, .085f, Ear::Drop, .17f, .50f, .080f, .045f, .22f, .110f, .070f, 1, Vec3(.30f, .31f, .33f), Vec3(.58f, .57f, .54f), Vec3(.56f, .55f, .52f), white, Vec3(.27f, .28f, .30f), white, black };
        }
    case AnimalKind::Cat: {
        Fur f{ .245f, .50f, .56f, .150f, .215f, .205f, .74f, .22f, .20f, .125f, .165f, .16f, .085f, .080f, Ear::Prick, .15f, 1.10f, .046f, .036f, .42f, .085f, .052f, .1f, Vec3(.40f, .20f, .07f), Vec3(.56f, .42f, .28f), Vec3(.42f, .22f, .09f), white, Vec3(.38f, .19f, .08f), Vec3(.50f, .30f, .15f), pink };
        if (look == 1) { f.back = f.ears = f.tip = Vec3(.034f, .032f, .034f); f.belly = Vec3(.05f, .047f, .047f); f.face = f.back; f.paw = Vec3(.55f, .53f, .50f); f.nose = black; }
        if (look == 2) { f.back = Vec3(.22f, .20f, .175f); f.belly = Vec3(.42f, .38f, .33f); f.face = Vec3(.27f, .245f, .21f); f.paw = Vec3(.46f, .43f, .39f); f.ears = Vec3(.20f, .18f, .16f); f.tip = black; }
        return f;
    }
    case AnimalKind::Rat:
        return { .070f, .78f, .72f, .36f, .42f, .46f, .72f, .02f, .34f, .26f, .29f, .34f, .30f, .13f, Ear::Round, .22f, 2.4f, .085f, .025f, -.18f, .17f, .10f, 0, Vec3(.17f, .13f, .10f), Vec3(.28f, .24f, .20f), Vec3(.19f, .15f, .12f), pink, Vec3(.34f, .20f, .17f), Vec3(.30f, .18f, .15f), pink };
    default: {
        Fur f{ .090f, .56f, .52f, .30f, .36f, .40f, .72f, .30f, .28f, .22f, .27f, .28f, .20f, .13f, Ear::Tuft, .24f, 1.75f, .20f, .13f, 0, .19f, .085f, .3f, Vec3(.25f, .235f, .22f), Vec3(.56f, .54f, .50f), Vec3(.30f, .25f, .20f), Vec3(.36f, .30f, .24f), Vec3(.27f, .22f, .18f), Vec3(.42f, .41f, .39f), black };
        if (look == 1) { f.back = Vec3(.045f, .042f, .042f); f.belly = Vec3(.075f, .068f, .063f); f.face = f.back; f.paw = f.back; f.ears = f.back; f.tip = Vec3(.08f, .07f, .065f); }
        return f;
    }
    }
}
}

AnimalShape beastShape(AnimalKind k, int look) {
    const Fur f = furOf(k, look);
    const float H = f.high;
    AnimalShape s;
    s.stand = f.trunk * H;
    s.length = (f.fore + f.aft + f.neckOut + f.skullLong + f.muzzle + .3f) * H; s.wide = 2 * f.wide * H; s.high = (f.trunk + f.neckUp + f.skull) * H;
    s.neck = Vec3(0, (.06f + f.neckUp) * H, (f.fore + f.neckOut) * H);
    s.tail = Vec3(0, f.waist * .55f * H, -(f.aft + .13f) * H);
    s.hip[0] = Vec3(f.wide * .62f, -.05f, f.fore - .02f) * H;
    s.hip[1] = Vec3(f.wide * .58f, .0f, -f.aft + .05f) * H;
    s.foot[0] = Vec3(f.wide * .60f, 0, f.fore) * H;
    s.foot[1] = Vec3(f.wide * .62f, 0, -f.aft - .04f) * H;
    s.ankle = f.legR * .75f * H;
    for (int i = 0; i < 2; ++i) {
        const float reach_ = s.stand + s.hip[i].y - s.ankle;
        s.thigh[i] = reach_ * (i ? .56f : .53f); s.shank[i] = reach_ * (i ? .60f : .53f);
    }
    s.walk = k == AnimalKind::Dog ? 1.1f : k == AnimalKind::Cat ? .65f : k == AnimalKind::Rat ? .45f : .7f;
    s.run = k == AnimalKind::Dog ? (look == 0 ? 4.4f : 6.5f) : k == AnimalKind::Cat ? 5.2f : k == AnimalKind::Rat ? 2.4f : 3.4f;
    s.climb = k == AnimalKind::Squirrel ? 2.2f : 0.0f;
    return s;
}

void buildBeast(AnimalKind k, int look, Pieces& out) {
    const Fur f = furOf(k, look);
    const AnimalShape s = beastShape(k, look);
    const float H = f.high;
    auto of = [&](AnimalPart q) -> SimpleMeshData& { return out[(size_t)q].of(NySkin::Plaster); };
    uint32_t rng = 77u + (uint32_t)look * 13u + (uint32_t)k;
    // Hair that hangs: flat locks on a skin that is there already.
    auto locks = [&](SimpleMeshData& m, const Vec3& c, float rx, float ry, float lz, int n, const Vec3& col) {
        for (int i = 0; i < n; ++i) {
            const float a = pick(rng, .9f, TWO_PI - .9f), z = pick(rng, -lz, lz);
            const Vec3 o = c + Vec3(rx * std::sin(a), ry * std::cos(a), z), dir = normalize(Vec3(.45f * std::sin(a), -1, -.35f)), side = Vec3(0, 0, 1) * (.045f * H);
            const Vec3 out_(std::sin(a), .1f, 0);
            const Vec3 tip = o + dir * (pick(rng, .09f, .15f) * H);
            for (float e : { 1.0f, -1.0f }) tri(m, out_ * e, o - side, o + side, tip, col * pick(rng, .8f, 1.1f));
        }
    };
    {
        SimpleMeshData& m = of(AnimalPart::Body);
        const Vec3 n = s.neck;
        const float w = f.wide * H, c = f.chest * H, b = f.waist * H, rump = (f.aft + .13f) * H, front = f.fore * H;
        const Vec3 nape = lerp(f.back, f.face, .5f);
        loft(m, { { Vec3(0, b * .35f, -rump - .03f * H), w * .28f, b * .30f, f.back, f.belly }, { Vec3(0, b * .15f, -rump + .05f * H), w * .74f, b * .78f, f.back, f.belly },
                  { Vec3(0, b * .02f, -rump + .24f * H), w * .92f, b, f.back, f.belly }, { Vec3(0, (c - b) * .45f, -.02f * H), w * .88f, lerpf(b, c, .35f), f.back, f.belly },
                  { Vec3(0, 0, front - .20f * H), w, c, f.back, f.belly }, { Vec3(0, .01f * H, front + .02f * H), w * .84f, c * .84f, f.back, f.belly },
                  { lerp(Vec3(0, .02f * H, front + .06f * H), n, .38f), lerpf(w * .7f, f.neckR * H, .5f), lerpf(c * .7f, f.neckR * H, .5f), f.back, lerp(f.belly, f.face, .2f) },
                  { lerp(Vec3(0, .02f * H, front + .06f * H), n, .78f), f.neckR * H, f.neckR * H * 1.06f, nape, f.belly }, { n + Vec3(0, 0, .02f * H), f.neckR * H * .82f, f.neckR * H * .84f, f.face, lerp(f.face, f.belly, .4f) } }, 11);
        if (k == AnimalKind::Cat && look != 1)
            for (SimpleVertex& v : m.verts) if (v.nrm.y > -.25f) v.col = lerp(v.col, f.back * .55f, .55f * smoothstep01(std::sin(v.pos.z / H * 26.0f)));      // a tabby's bars
        if (f.shaggy > .4f) locks(m, Vec3(0, 0, -.03f * H), w * .98f, c * .92f, (f.fore + f.aft) * .5f * H, (int)(90 * f.shaggy), lerp(f.back, f.belly, .5f));
        if (k == AnimalKind::Dog) lathe(m, lerp(Vec3(0, .02f * H, front + .06f * H), n, .70f), { { f.neckR * H * 1.10f, -.018f * H }, { f.neckR * H * 1.17f, 0 }, { f.neckR * H * 1.10f, .018f * H } }, Vec3(.42f, .07f, .06f), 10);
    }
    {
        // From the back of the skull to the nose, pivoted where the neck ends.
        SimpleMeshData& m = of(AnimalPart::Head);
        const float r = f.skull * H, l = f.skullLong * H, z = f.muzzle * H, q = f.muzzleR * H;
        const Vec3 chin = lerp(f.face, f.belly, .7f);
        loft(m, { { Vec3(0, r * .25f, -l * .55f), r * .45f, r * .42f, f.face, f.face }, { Vec3(0, r * .38f, -l * .22f), r * .92f, r * .86f, f.face, f.face }, { Vec3(0, r * .42f, l * .22f), r, r * .90f, f.face, chin },
                  { Vec3(0, r * .22f, l * .70f), r * .72f, r * .68f, f.face, chin }, { Vec3(0, r * .04f, l * .85f), q * 1.18f, q * 1.10f, f.face, chin }, { Vec3(0, -r * .04f, l * .85f + z * .62f), q * .95f, q * .86f, f.face, chin },
                  { Vec3(0, -r * .02f, l * .85f + z), q * .50f, q * .46f, f.nose, chin } }, 9);
        ball(m, Vec3(0, q * .28f, l * .85f + z * .97f), Vec3(q * .42f, q * .32f, q * .34f), f.nose, 4, 6);
        for (float e : { -1.0f, 1.0f }) {
            const float cat = k == AnimalKind::Cat ? 1.45f : 1.0f, er = r * (k == AnimalKind::Rat ? .13f : k == AnimalKind::Squirrel ? .19f : .125f) * cat;
            const Vec3 at(e * r * .60f, r * .52f, l * .60f);
            ball(m, at, Vec3(er, er, er), k == AnimalKind::Cat ? Vec3(.42f, .50f, .10f) : Vec3(.055f, .030f, .016f), 4, 7);
            if (k == AnimalKind::Cat) ball(m, at + Vec3(e * er * .30f, 0, er * .72f), Vec3(er * .28f, er * .74f, er * .40f), Vec3(.010f, .010f, .010f), 4, 5);
            else ball(m, at + Vec3(e * er * .30f, er * .45f, er * .66f), Vec3(er, er, er) * .24f, Vec3(.55f, .55f, .55f), 3, 4);
            const float g = f.earBig * H;
            const Vec3 root(e * r * .62f, r * 1.02f, -l * .05f), in(e * -.35f, .1f, .95f);
            auto ear = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& front) {
                // Two sheets with a little between them: fur behind, skin in front.
                const Vec3 t = normalize(front) * (g * .09f);
                tri(m, front, a + t, b + t, c, lerp(f.ears, Vec3(.40f, .24f, .20f), k == AnimalKind::Cat || k == AnimalKind::Rat ? .5f : .15f));
                tri(m, -front, a - t, b - t, c, f.ears);
                for (int i = 0; i < 2; ++i) { const Vec3 &p0 = i ? b : a, &o = i ? a : b; tri(m, p0 - o, p0 + t, p0 - t, c, f.ears); }
            };
            switch (f.ear) {
            case Ear::Prick: case Ear::Small: ear(root - Vec3(e * g * .42f, 0, 0), root + Vec3(e * g * .40f, -g * .25f, -g * .12f), root + Vec3(e * g * .12f, g, -g * .05f), in); break;
            case Ear::Drop: {
                // Folds over and hangs beside the cheek.
                const Vec3 top = root + Vec3(e * g * .22f, 0, 0), out_(e, .15f, .1f);
                const Vec3 a = top + Vec3(0, 0, -g * .42f), b = top + Vec3(0, 0, g * .42f), low = top + Vec3(e * g * .16f, -g * 1.02f, g * .16f), m0 = lerp(a, low, .55f) + Vec3(e * g * .16f, 0, -g * .16f), m1 = lerp(b, low, .55f) + Vec3(e * g * .16f, 0, g * .12f);
                for (float side : { 1.0f, -1.0f }) { const Vec3 t = normalize(out_) * (side * g * .06f); facing(m, out_ * side, a + t, b + t, m1 + t, m0 + t, f.ears); tri(m, out_ * side, m0 + t, m1 + t, low + t, f.ears * .92f); }
                facing(m, kUp, root - Vec3(e * g * .25f, g * .05f, g * .35f), root + Vec3(-e * g * .25f, -g * .05f, g * .35f), b, a, f.ears);
                break;
            }
            case Ear::Round: ball(m, root + Vec3(e * g * .18f, 0, 0), Vec3(g * .42f, g * .46f, g * .12f), f.ears, 4, 8); break;
            case Ear::Tuft: ball(m, root + Vec3(0, g * .05f, 0), Vec3(g * .24f, g * .44f, g * .14f), f.ears, 4, 7); break;
            }
            if (k == AnimalKind::Cat || k == AnimalKind::Rat)
                for (int w = -1; w <= 1; ++w) { const Vec3 a(e * q * .7f, -r * .02f, l * .85f + z * .55f), b = a + Vec3(e * r * 1.05f, (float)w * r * .20f, -r * .25f); tri(m, Vec3(0, .3f, 1), a, a + Vec3(0, r * .03f, 0), b, Vec3(.60f, .58f, .55f)); tri(m, Vec3(0, -.3f, -1), a, a + Vec3(0, r * .03f, 0), b, Vec3(.60f, .58f, .55f)); }
        }
        if (f.shaggy > .4f) {
            // A fringe and a beard.
            locks(m, Vec3(0, r * .55f, l * .30f), r * .80f, r * .55f, l * .30f, (int)(18 * f.shaggy), f.face);
            locks(m, Vec3(0, -r * .05f, l * .85f + z * .35f), q, q * .8f, z * .40f, (int)(22 * f.shaggy), chin);
        }
    }
    {
        SimpleMeshData& m = of(AnimalPart::Tail);
        std::vector<Ring> r;
        const int n = 10;
        for (int i = 0; i <= n; ++i) {
            const float t = (float)i / (float)n, L = f.tail * H;
            Vec3 c;
            float w = lerpf(f.tailR, f.tailTip, t) * H;
            if (k == AnimalKind::Squirrel) {
                // Up along the back, over at the top, and thickest in the middle.
                c = Vec3(0, L * (.92f * t - .20f * t * t * t), -L * (.34f * std::sin(PI * std::min(t * 1.15f, 1.0f)) + .22f * std::max(t - .7f, 0.0f) * 3));
                w = H * f.tailR * (.35f + 1.05f * std::sin(PI * (.12f + .74f * t)));
            } else c = Vec3(0, L * f.tailLift * t * t, -L * t * (1 - .15f * std::fabs(f.tailLift) * t));
            if (f.shaggy > .2f && k == AnimalKind::Dog) w *= .55f + .75f * std::sin(PI * (.12f + .80f * t));
            if (i == n) w *= .30f;
            const Vec3 col = lerp(f.back, f.tip, smoothstep01((t - .45f) * 2.2f));
            r.push_back({ c, w, w, col, k == AnimalKind::Squirrel ? lerp(col, f.tip, .5f) : lerp(col, f.belly, f.shaggy * .5f) });
        }
        loft(m, r, 7);
    }
    for (int i = 0; i < 2; ++i) {
        const float a = f.leg * H * (i ? 1.35f : 1.0f), p = f.legR * H;
        const Vec3 low = lerp(f.back, f.paw, .55f), top = lerp(f.back, f.belly, .25f);
        loft(of(i ? AnimalPart::HindThigh : AnimalPart::Thigh), { { Vec3(0, 0, -.14f), a * .75f, a * 1.05f, top, top }, { Vec3(0, 0, .16f), a, a * (i ? 1.45f : 1.25f), top, top }, { Vec3(0, 0, .62f), a * .74f, a * .90f, top, lerp(top, low, .5f) }, { Vec3(0, 0, 1.03f), p * 1.12f, p * 1.20f, low, low } }, 8);
        loft(of(i ? AnimalPart::HindShank : AnimalPart::Shank), { { Vec3(0, 0, -.03f), p * 1.12f, p * 1.20f, low, low }, { Vec3(0, 0, .5f), p * .88f, p * .92f, lerp(low, f.paw, .6f), f.paw }, { Vec3(0, 0, 1), p * .92f, p * .92f, f.paw, f.paw } }, 7);
        if (f.shaggy > .8f) locks(of(i ? AnimalPart::HindThigh : AnimalPart::Thigh), Vec3(0, 0, .5f), a, a, .4f, 10, f.belly);
    }
    {
        SimpleMeshData& m = of(AnimalPart::Foot);
        const float p = f.legR * H;
        ball(m, Vec3(0, p * .62f, p * .42f), Vec3(p * 1.12f, p * .62f, p * 1.50f), f.paw, 5, 8);
        for (int t = -1; t <= 1; ++t) ball(m, Vec3((float)t * p * .62f, p * .40f, p * 1.62f), Vec3(p * .40f, p * .40f, p * .48f), f.paw * .94f, 3, 5);
    }
}
}
} // namespace pm
