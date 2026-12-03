#include "Animal.h"
#include <cmath>

namespace pm {

static const float kG = 9.81f;

// ---------------------------------------------------------------------------
//  The species table.
//
//  Masses, shoulder heights and top speeds are the real ones as far as they
//  are known: a roe deer really does outrun a dog, a cat really does beat both
//  of them over ten metres and then stop, and a rat really is 350 grams of
//  nerves. Getting those right is most of why the town feels populated rather
//  than decorated - everything downstream (gait, flight distance, who chases
//  whom) is computed FROM them.
// ---------------------------------------------------------------------------
static AnimalSpec makeDog() {
    AnimalSpec s;
    s.name = "dog"; s.group = "mammal";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.55f; b.bodyLength = 0.58f; b.bodyHalfWidth = 0.105f;
    b.chestDepth = 0.26f;
    b.neckLength = 0.20f; b.neckRise = 0.50f;
    b.headLength = 0.20f; b.headRise = -0.10f;
    b.earLength = 0.070f; b.earSpread = 0.30f;
    b.tailLength = 0.32f; b.tailRise = 0.45f;
    b.footLength = 0.075f; b.stanceHalfWidth = 0.095f;
    s.gait.stepHeightF = 0.20f; s.gait.tailWagHz = 3.6f; s.gait.spineFlex = 0.22f;
    s.mass = 22.0f;
    s.walkSpeed = 1.15f; s.trotSpeed = 3.30f; s.runSpeed = 11.0f;
    s.turnRate = 6.5f; s.accel = 13.0f; s.stamina = 26.0f;
    s.sight = 38.0f; s.hearing = 70.0f;
    s.alertDist = 18.0f; s.fleeDist = 3.5f; s.personalSpace = 0.9f;
    s.boldness = 0.72f; s.sociability = 0.65f; s.aggression = 0.30f;
    s.curiosity = 0.85f; s.appetite = 0.45f;
    s.scavenges = true; s.huntsMass = 6.0f;       // cats, rats, anything that runs
    s.habitat = Habitat::Street;
    s.groupMin = 1; s.groupMax = 3; s.sizeVar = 0.16f;
    s.coatA = Vec3(0.40f, 0.29f, 0.19f); s.coatB = Vec3(0.22f, 0.16f, 0.11f);
    s.belly = Vec3(0.66f, 0.58f, 0.48f); s.furFluff = 0.14f;
    return s;
}

static AnimalSpec makeCat() {
    AnimalSpec s;
    s.name = "cat"; s.group = "mammal";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.26f; b.bodyLength = 0.36f; b.bodyHalfWidth = 0.055f;
    b.chestDepth = 0.125f;
    b.neckLength = 0.085f; b.neckRise = 0.35f;
    b.headLength = 0.105f; b.headRise = -0.05f;
    b.earLength = 0.048f; b.earSpread = 0.55f;
    b.tailLength = 0.27f; b.tailRise = 0.55f;
    b.footLength = 0.038f; b.stanceHalfWidth = 0.046f;
    s.gait.bounds = true; s.gait.stepHeightF = 0.22f; s.gait.spineFlex = 0.34f;
    s.gait.trotFr = 2.0f; s.gait.tailFreq = 3.2f; s.gait.tailWagHz = 1.4f;
    s.mass = 4.2f;
    s.walkSpeed = 0.80f; s.trotSpeed = 2.40f; s.runSpeed = 12.0f;
    s.turnRate = 9.0f; s.accel = 17.0f; s.stamina = 7.0f;   // sprints, then stops
    s.recovery = 0.22f;
    s.sight = 34.0f; s.hearing = 55.0f;
    s.alertDist = 14.0f; s.fleeDist = 5.5f; s.personalSpace = 0.7f;
    s.boldness = 0.42f; s.sociability = 0.18f; s.aggression = 0.22f;
    s.curiosity = 0.95f; s.appetite = 0.40f;
    s.huntsMass = 0.70f;                          // rats, and pigeons if careless
    s.habitat = Habitat::Yard;
    s.groupMin = 1; s.groupMax = 1; s.sizeVar = 0.10f;
    s.coatA = Vec3(0.28f, 0.26f, 0.25f); s.coatB = Vec3(0.13f, 0.12f, 0.12f);
    s.belly = Vec3(0.70f, 0.68f, 0.64f); s.furFluff = 0.16f;
    return s;
}

static AnimalSpec makeRat() {
    AnimalSpec s;
    s.name = "rat"; s.group = "mammal";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.075f; b.bodyLength = 0.150f; b.bodyHalfWidth = 0.030f;
    b.chestDepth = 0.055f;
    b.neckLength = 0.022f; b.neckRise = 0.20f;
    b.headLength = 0.052f; b.headRise = -0.05f;
    b.earLength = 0.020f; b.earSpread = 0.70f;
    b.tailLength = 0.170f; b.tailRise = 0.05f;
    b.footLength = 0.020f; b.stanceHalfWidth = 0.022f;
    s.gait.bounds = true; s.gait.stepHeightF = 0.30f; s.gait.spineFlex = 0.40f;
    s.gait.tailFreq = 6.0f; s.gait.tailWagHz = 0.8f; s.gait.trotFr = 1.6f;
    s.mass = 0.35f;
    s.walkSpeed = 0.35f; s.trotSpeed = 1.10f; s.runSpeed = 3.20f;
    s.turnRate = 12.0f; s.accel = 16.0f; s.stamina = 9.0f;
    s.sight = 9.0f; s.hearing = 22.0f;            // poor eyes, good ears
    s.alertDist = 8.0f; s.fleeDist = 5.0f; s.personalSpace = 0.20f;
    s.boldness = 0.22f; s.sociability = 0.70f; s.aggression = 0.05f;
    s.curiosity = 0.35f; s.appetite = 0.75f;
    s.scavenges = true;
    s.habitat = Habitat::Street;
    s.groupMin = 2; s.groupMax = 5; s.sizeVar = 0.14f;
    s.coatA = Vec3(0.26f, 0.23f, 0.21f); s.coatB = Vec3(0.15f, 0.13f, 0.12f);
    s.belly = Vec3(0.48f, 0.44f, 0.42f); s.furFluff = 0.20f;
    return s;
}

// Unguligrade: the goat and the deer stand on the tips of their toes, so the
// cannon bone is long and the hock and the wrist sit high up the leg. It is
// four numbers, not a second rig.
static void makeHoofed(AnimalProportions& b) {
    // A hoofed leg is a column, not a zigzag: small angles and a long cannon
    // bone standing on the tip of the toe. It buys less stride room than a
    // dog's crouch, which is why a deer takes longer steps rather than more.
    b.frontSeg[0] = 0.30f; b.frontSeg[1] = 0.34f; b.frontSeg[2] = 0.36f;
    b.frontAng[0] = 0.85f; b.frontAng[1] = 0.70f; b.frontAng[2] = 0.25f;
    b.hindSeg[0]  = 0.30f; b.hindSeg[1]  = 0.33f; b.hindSeg[2]  = 0.37f;
    b.hindAng[0]  = 0.95f; b.hindAng[1]  = 0.95f; b.hindAng[2]  = 0.35f;
    b.pawYF = 0.065f;
}

static AnimalSpec makeGoat() {
    AnimalSpec s;
    s.name = "goat"; s.group = "mammal";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.66f; b.bodyLength = 0.70f; b.bodyHalfWidth = 0.125f;
    b.chestDepth = 0.32f;
    b.neckLength = 0.20f; b.neckRise = 0.72f;
    b.headLength = 0.21f; b.headRise = -0.30f;
    b.earLength = 0.095f; b.earSpread = 0.85f;
    b.tailLength = 0.11f; b.tailRise = 0.60f;
    b.footLength = 0.048f; b.stanceHalfWidth = 0.100f;
    makeHoofed(b);
    s.gait.stepHeightF = 0.15f; s.gait.spineFlex = 0.12f; s.gait.tailWagHz = 2.0f;
    s.mass = 45.0f;
    s.walkSpeed = 0.95f; s.trotSpeed = 2.60f; s.runSpeed = 7.0f;
    s.turnRate = 4.5f; s.accel = 8.0f; s.stamina = 20.0f;
    s.sight = 40.0f; s.hearing = 40.0f;
    s.alertDist = 22.0f; s.fleeDist = 8.0f; s.personalSpace = 1.0f;
    s.boldness = 0.50f; s.sociability = 0.85f; s.aggression = 0.15f;
    s.curiosity = 0.60f; s.appetite = 0.85f;
    s.grazes = true;
    s.habitat = Habitat::Field;
    s.groupMin = 2; s.groupMax = 5; s.sizeVar = 0.12f;
    s.coatA = Vec3(0.62f, 0.58f, 0.50f); s.coatB = Vec3(0.30f, 0.26f, 0.22f);
    s.belly = Vec3(0.74f, 0.71f, 0.65f); s.hornLength = 0.20f; s.furFluff = 0.13f;
    return s;
}

static AnimalSpec makeDeer() {
    AnimalSpec s;
    s.name = "deer"; s.group = "mammal";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.74f; b.bodyLength = 0.76f; b.bodyHalfWidth = 0.105f;
    b.chestDepth = 0.30f;
    b.neckLength = 0.28f; b.neckRise = 0.88f;
    b.headLength = 0.20f; b.headRise = -0.34f;
    b.earLength = 0.115f; b.earSpread = 0.80f;
    b.tailLength = 0.085f; b.tailRise = 0.30f;
    b.footLength = 0.045f; b.stanceHalfWidth = 0.085f;
    makeHoofed(b);
    s.gait.stepHeightF = 0.18f; s.gait.spineFlex = 0.20f; s.gait.trotFr = 2.8f;
    s.mass = 24.0f;
    s.walkSpeed = 1.05f; s.trotSpeed = 3.40f; s.runSpeed = 14.0f;
    s.turnRate = 5.5f; s.accel = 12.0f; s.stamina = 30.0f;
    s.sight = 60.0f; s.hearing = 80.0f;
    // A roe deer leaves at forty metres and does not come back for an hour.
    s.alertDist = 48.0f; s.fleeDist = 26.0f; s.personalSpace = 1.2f;
    s.boldness = 0.12f; s.sociability = 0.70f; s.aggression = 0.02f;
    s.curiosity = 0.30f; s.appetite = 0.80f;
    s.grazes = true;
    s.habitat = Habitat::Field;
    s.groupMin = 1; s.groupMax = 3; s.sizeVar = 0.11f;
    s.coatA = Vec3(0.48f, 0.33f, 0.20f); s.coatB = Vec3(0.30f, 0.21f, 0.13f);
    s.belly = Vec3(0.80f, 0.76f, 0.68f); s.hornLength = 0.17f; s.furFluff = 0.10f;
    return s;
}

// The birds. `shoulderHeight` is the height of the back of a standing bird and
// the hind legs are the only ones that reach the ground; the front limb chain
// becomes the wing.
static void makeBirdLegs(AnimalProportions& b) {
    // A bird keeps its thigh folded up inside the body and stands on a long
    // tarsometatarsus - which is why the joint halfway up looks like a knee
    // bending the wrong way. It is an ankle, and it is meant to.
    b.hipYF = 0.86f; b.hipZF = -0.04f;
    b.hindSeg[0] = 0.28f; b.hindSeg[1] = 0.33f; b.hindSeg[2] = 0.39f;
    b.hindAng[0] = 1.25f; b.hindAng[1] = 1.05f; b.hindAng[2] = 0.20f;
    b.pawYF = 0.035f;
}

static AnimalSpec makePigeon() {
    AnimalSpec s;
    s.name = "pigeon"; s.group = "bird";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.135f; b.bodyLength = 0.150f; b.bodyHalfWidth = 0.045f;
    b.chestDepth = 0.095f;
    b.neckLength = 0.048f; b.neckRise = 0.60f;
    b.headLength = 0.052f; b.headRise = -0.10f;
    b.earLength = 0.008f; b.tailLength = 0.115f; b.tailRise = -0.10f;
    b.footLength = 0.028f; b.stanceHalfWidth = 0.020f;
    b.winged = true; b.wingSpan = 0.66f; b.wingChord = 0.115f;
    makeBirdLegs(b);
    s.gait.flapHz = 6.5f; s.gait.glideSpeed = 14.0f; s.gait.headBob = 1.0f;
    s.gait.dutyWalk = 0.60f; s.gait.stepHeightF = 0.22f; s.gait.tailFreq = 6.0f;
    s.mass = 0.36f;
    s.walkSpeed = 0.45f; s.trotSpeed = 0.90f; s.runSpeed = 1.40f;
    s.turnRate = 7.0f; s.accel = 6.0f; s.stamina = 40.0f;
    s.flies = true; s.flySpeed = 13.0f; s.flyMax = 20.0f; s.flyClimb = 4.0f;
    s.cruiseAlt = 9.0f;
    s.sight = 45.0f; s.hearing = 30.0f;
    s.alertDist = 9.0f; s.fleeDist = 3.2f; s.personalSpace = 0.22f;
    s.boldness = 0.55f; s.sociability = 0.95f; s.aggression = 0.04f;
    s.curiosity = 0.35f; s.appetite = 0.70f;
    s.scavenges = true;
    s.habitat = Habitat::Street;
    s.groupMin = 4; s.groupMax = 9; s.sizeVar = 0.08f;
    s.coatA = Vec3(0.40f, 0.43f, 0.48f); s.coatB = Vec3(0.20f, 0.22f, 0.27f);
    s.belly = Vec3(0.52f, 0.54f, 0.58f); s.furFluff = 0.10f;
    return s;
}

static AnimalSpec makeSeagull() {
    AnimalSpec s;
    s.name = "seagull"; s.group = "bird";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.185f; b.bodyLength = 0.240f; b.bodyHalfWidth = 0.058f;
    b.chestDepth = 0.120f;
    b.neckLength = 0.080f; b.neckRise = 0.55f;
    b.headLength = 0.075f; b.headRise = -0.08f;
    b.earLength = 0.008f; b.tailLength = 0.140f; b.tailRise = -0.05f;
    b.footLength = 0.042f; b.stanceHalfWidth = 0.028f;
    b.winged = true; b.wingSpan = 1.26f; b.wingChord = 0.175f;
    makeBirdLegs(b);
    s.gait.flapHz = 3.4f; s.gait.glideSpeed = 7.0f;   // gulls glide at the least excuse
    s.gait.headBob = 0.25f; s.gait.tailFreq = 5.0f;
    s.mass = 1.05f;
    s.walkSpeed = 0.55f; s.trotSpeed = 1.10f; s.runSpeed = 1.80f;
    s.turnRate = 6.0f; s.accel = 6.0f; s.stamina = 60.0f;
    s.flies = true; s.flySpeed = 11.0f; s.flyMax = 17.0f; s.flyClimb = 3.0f;
    s.cruiseAlt = 14.0f; s.waterShy = 0.0f;           // sits on the sea quite happily
    s.sight = 70.0f; s.hearing = 40.0f;
    s.alertDist = 14.0f; s.fleeDist = 4.0f; s.personalSpace = 0.40f;
    s.boldness = 0.68f; s.sociability = 0.80f; s.aggression = 0.18f;
    s.curiosity = 0.70f; s.appetite = 0.85f;
    s.scavenges = true;
    s.habitat = Habitat::Shore;
    s.groupMin = 3; s.groupMax = 7; s.sizeVar = 0.09f;
    s.coatA = Vec3(0.86f, 0.87f, 0.88f); s.coatB = Vec3(0.44f, 0.48f, 0.53f);
    s.belly = Vec3(0.92f, 0.92f, 0.92f); s.furFluff = 0.12f;
    return s;
}

static AnimalSpec makeCrow() {
    AnimalSpec s;
    s.name = "crow"; s.group = "bird";
    AnimalProportions& b = s.body;
    b.shoulderHeight = 0.170f; b.bodyLength = 0.215f; b.bodyHalfWidth = 0.052f;
    b.chestDepth = 0.105f;
    b.neckLength = 0.062f; b.neckRise = 0.50f;
    b.headLength = 0.090f; b.headRise = -0.06f;
    b.earLength = 0.008f; b.tailLength = 0.160f; b.tailRise = -0.08f;
    b.footLength = 0.038f; b.stanceHalfWidth = 0.026f;
    b.winged = true; b.wingSpan = 1.00f; b.wingChord = 0.165f;
    makeBirdLegs(b);
    s.gait.flapHz = 4.2f; s.gait.glideSpeed = 11.0f; s.gait.headBob = 0.45f;
    s.gait.tailFreq = 5.5f;
    s.mass = 0.52f;
    s.walkSpeed = 0.50f; s.trotSpeed = 1.20f; s.runSpeed = 2.00f;
    s.turnRate = 7.0f; s.accel = 6.0f; s.stamina = 50.0f;
    s.flies = true; s.flySpeed = 12.0f; s.flyMax = 18.0f; s.flyClimb = 3.6f;
    s.cruiseAlt = 12.0f;
    s.sight = 60.0f; s.hearing = 50.0f;
    s.alertDist = 20.0f; s.fleeDist = 6.0f; s.personalSpace = 0.45f;
    s.boldness = 0.58f; s.sociability = 0.60f; s.aggression = 0.25f;  // mobs cats
    s.curiosity = 1.00f; s.appetite = 0.65f;
    s.scavenges = true;
    s.habitat = Habitat::Roof;
    s.groupMin = 2; s.groupMax = 4; s.sizeVar = 0.08f;
    s.coatA = Vec3(0.085f, 0.085f, 0.098f); s.coatB = Vec3(0.045f, 0.045f, 0.055f);
    s.belly = Vec3(0.11f, 0.11f, 0.12f); s.furFluff = 0.11f;
    return s;
}

const AnimalSpec& animalSpec(Species sp) {
    static const AnimalSpec table[(int)Species::Count] = {
        makeDog(), makeCat(), makeRat(), makeGoat(),
        makeDeer(), makePigeon(), makeSeagull(), makeCrow()
    };
    int i = (int)sp;
    if (i < 0 || i >= (int)Species::Count) i = 0;
    return table[i];
}

const char* speciesName(Species s) { return animalSpec(s).name; }

bool huntsSpecies(Species a, Species b) {
    if (a == b) return false;
    const AnimalSpec& pa = animalSpec(a);
    const AnimalSpec& pb = animalSpec(b);
    return pa.huntsMass > 0.0f && pb.mass <= pa.huntsMass;
}

float threatOf(Species predator, Species prey) {
    if (predator == prey) return 0.0f;
    const AnimalSpec& pp = animalSpec(predator);
    const AnimalSpec& py = animalSpec(prey);
    if (huntsSpecies(predator, prey)) return 1.0f;
    // Anything much bigger is worth getting out of the way of even when it has
    // no interest in eating you.
    float ratio = pp.mass / std::max(py.mass, 0.01f);
    if (ratio < 2.0f) return 0.0f;
    return saturate((ratio - 2.0f) / 14.0f) * 0.65f;
}

// ---------------------------------------------------------------------------
void AnimalBody::build(Species s, float sizeScale, uint32_t seed) {
    species = s;
    const AnimalSpec& sp = animalSpec(s);
    size = clampf(sizeScale, 0.55f, 1.8f);
    rig.build(sp.body, size);
    gait.setConfig(sp.gait);
    gait.init(&rig, seed);
    pose.init(rig.skel);

    // Mass follows volume, so a big individual of a species is heavier by the
    // cube of its size - the same rule the people use.
    mass = sp.mass * size * size * size;
    radius = std::max(rig.bodyLength * 0.42f, rig.halfWidth * 1.35f);
    health = 20.0f + sp.mass * 1.6f;
    stamina = 1.0f;
}

void AnimalBody::place(const Vec3& p, float yaw, float groundY) {
    st = AnimalState();
    st.pos = Vec3(p.x, groundY, p.z);
    st.groundY = groundY;
    st.groundN = Vec3(0, 1, 0);
    st.yaw = yaw;
    m_traction = 1.0f;
    gait.reset(st);
    gait.update(st, 0.0f, pose);
}

void AnimalBody::setGroundNormal(const Vec3& n) {
    Vec3 u = normalizeSafe(n, Vec3(0, 1, 0));
    st.groundN = (u.y < 0.20f) ? Vec3(0, 1, 0) : u;
}

Vec3 AnimalBody::windAccel(const Vec3& vel) const {
    const Vec3 rel(m_wind.x - vel.x, 0.0f, m_wind.z - vel.z);
    const float relS = lengthXZ(rel);
    // Same ½ ρ Cd A |v| v the shoes and the chassis already use.
    const float q = 0.5f * 1.225f * 1.15f * dragArea() / std::max(mass, 0.05f);
    return rel * (q * relS);
}

// ---------------------------------------------------------------------------
//  Motion. Two integrators behind one call, because an animal that can fly is
//  the same animal when it lands.
// ---------------------------------------------------------------------------
void AnimalBody::move(const AnimalDrive& d, float dt) {
    if (dt <= 0.0f) return;
    const AnimalSpec& sp = spec();
    const float prevYaw = st.yaw;

    Vec3 want = Vec3(d.desired.x, 0.0f, d.desired.z);
    float wantLen = lengthXZ(want);
    bool  hasInput = wantLen > 0.05f;
    if (hasInput) want = want * (1.0f / wantLen);

    // Powered flight is a choice. A dead bird, or a deer that walked off
    // a lip, is a falling body - snapping them to the new groundY is the
    // same cheat the walker used to do with a cliff. standY is the crust
    // minus the sink: a pad on sand lands in the sand, not on a hover.
    const float plantY = st.standY();
    const bool flying = sp.flies && !d.lying &&
                        (d.wantAir || st.pos.y > plantY + 0.04f);
    const bool falling = !flying && st.pos.y > plantY + 0.35f;

    if (falling) {
        st.vel.y -= kG * dt;
        const Vec3 aW = windAccel(st.vel);
        st.vel.x += aW.x * dt;
        st.vel.z += aW.z * dt;
        st.pos = st.pos + st.vel * dt;
        if (st.pos.y <= plantY) {
            const Vec3 n = st.groundN.y > 0.20f ? st.groundN : Vec3(0, 1, 0);
            const float vn = dot(st.vel, n);
            if (vn < 0.0f) st.vel -= n * vn;
            st.vel.y = 0.0f;
            st.pos.y = plantY;
            st.climb = 0.0f;
            st.bank = damp(st.bank, 0.0f, 8.0f, dt);
            st.airborne = false;
        } else {
            st.airborne = true;
            st.climb = st.vel.y;
        }
        st.speed = lengthXZ(st.vel);
    } else if (flying) {
        // ---- air -----------------------------------------------------------
        // A bird turns by rolling: the horizontal component of the lift is the
        // entire turning force, so the bank angle and the turn rate are the
        // same fact twice - omega = g * tan(bank) / v. Flying flat and yawing
        // is the single most obvious way to make a bird look wrong.
        float wantYaw = hasInput ? std::atan2(want.x, want.z) : st.yaw;
        float err = wrapPi(wantYaw - st.yaw);
        float wantBank = clampf(err * 1.6f, -1.15f, 1.15f);
        st.bank = damp(st.bank, wantBank, 6.0f, dt);

        float v = std::max(st.speed, 2.5f);
        float omega = kG * std::tan(st.bank) / v;
        omega = clampf(omega, -sp.turnRate, sp.turnRate);
        st.yaw = wrapPi(st.yaw + omega * dt);

        // Climbing costs airspeed, diving buys it. The cruise is what is left
        // when the wings are just holding height.
        float topSpeed = (d.gear >= 2) ? sp.flyMax : sp.flySpeed;
        float climbWish = clampf(d.climbWish, -sp.flyClimb * 2.2f, sp.flyClimb);
        float target = topSpeed - 0.9f * std::max(climbWish, 0.0f)
                     + 0.5f * std::max(-climbWish, 0.0f);
        // Banked flight bleeds speed too; a hard turn is a slow turn.
        target *= (1.0f - 0.25f * std::fabs(st.bank));
        st.speed = moveTowards(st.speed, std::max(target, 2.0f), sp.accel * 0.9f * dt);
        st.climb = damp(st.climb, climbWish, 3.5f, dt);

        Vec3 fwd(std::sin(st.yaw), 0.0f, std::cos(st.yaw));
        // speed is airspeed. World track is that plus the air itself, or a
        // pigeon flying into a gale hangs over one roof.
        st.vel = fwd * st.speed + Vec3(m_wind.x, st.climb, m_wind.z);
        st.pos = st.pos + st.vel * dt;

        if (st.pos.y <= plantY + 0.02f && st.climb <= 0.0f) {
            st.pos.y = plantY;                      // touchdown
            st.climb = 0.0f;
            st.bank = 0.0f;
            st.speed = std::min(st.speed, sp.runSpeed);
            st.airborne = false;
        } else {
            st.airborne = true;
        }
    } else {
        // ---- ground --------------------------------------------------------
        float top = (d.gear <= 0) ? sp.walkSpeed : (d.gear == 1 ? sp.trotSpeed : sp.runSpeed);
        // A tired animal cannot hold its top speed. Stamina is the reason a
        // chase ends with the cat up a tree instead of going on forever.
        top *= lerpf(0.45f, 1.0f, saturate(stamina * 1.4f));

        float wantYaw = hasInput ? std::atan2(want.x, want.z) : st.yaw;
        float err = wrapPi(wantYaw - st.yaw);
        float speedNorm = saturate(st.speed / std::max(sp.runSpeed, 0.5f));
        float turnCap = sp.turnRate * lerpf(1.0f, 0.22f, speedNorm);
        float turn = clampf(err * 6.0f, -turnCap, turnCap);
        st.yaw = wrapPi(st.yaw + turn * dt);

        // Running at a right angle to where you are pointed is not a thing a
        // four legged animal does: the speed follows the facing, and a sharp
        // turn costs speed.
        float align = hasInput ? saturate(std::cos(err) * 1.15f) : 0.0f;
        float target = hasInput ? top * align : 0.0f;

        // Gravity along the ground, and what the pads can hold. Reconstructing
        // velocity from facing*speed every frame was the walker's old lie:
        // it killed the downhill leftover and held any slope.
        const Vec3 n = st.groundN.y > 0.20f ? st.groundN : Vec3(0, 1, 0);
        const Vec3 gTan = Vec3(0.0f, -kG, 0.0f) - n * dot(Vec3(0.0f, -kG, 0.0f), n);
        const Vec3 gXZ(gTan.x, 0.0f, gTan.z);
        const float gH = lengthXZ(gXZ);
        const float hold = m_traction * 0.70f * kG * std::max(n.y, 0.15f);
        const Vec3 aWind = windAccel(st.vel);
        const Vec3 pull = gXZ + aWind;
        const float pullLen = lengthXZ(pull);
        const Vec3 pullDir = (pullLen > 1.0e-4f) ? pull * (1.0f / pullLen) : Vec3();

        if (hasInput && gH > 0.02f) {
            const float climb = -dot(want, gXZ) / kG;
            target *= clampf(1.0f - climb * 0.65f, 0.42f, 1.22f);
        }
        {
            const float wS = lengthXZ(m_wind);
            if (hasInput && wS > 1.5f) {
                const float into = -dot(want, m_wind) / wS;
                target *= clampf(1.0f - into * saturate((wS - 2.0f) / 16.0f) * 0.48f,
                                  0.45f, 1.12f);
            }
        }

        Vec3 fwd(std::sin(st.yaw), 0.0f, std::cos(st.yaw));
        Vec3 targetVel = hasInput ? fwd * target : Vec3();
        const bool sliding = !hasInput && pullLen > hold + 0.05f;
        if (sliding)
            targetVel = pullDir * std::max(0.0f, dot(Vec3(st.vel.x, 0.0f, st.vel.z), pullDir));

        float rate = (target > st.speed) ? sp.accel : sp.accel * 1.6f;
        if (sliding) rate *= 0.15f;

        Vec3 horiz(st.vel.x, 0.0f, st.vel.z);
        const Vec3 dv = targetVel - horiz;
        const float dvLen = lengthXZ(dv);
        const float maxDv = rate * dt;
        horiz = (dvLen <= maxDv || dvLen < 1.0e-6f) ? targetVel
                                                    : horiz + dv * (maxDv / dvLen);
        if (pullLen > 0.02f) {
            const float leftover = std::max(0.0f, pullLen - hold);
            if (leftover > 0.0f)
                horiz += pullDir * (leftover * dt);
        }

        st.vel = horiz;
        st.speed = lengthXZ(st.vel);
        st.pos = st.pos + st.vel * dt;
        st.pos.y = plantY;
        st.climb = 0.0f;
        st.bank = damp(st.bank, 0.0f, 8.0f, dt);
        st.airborne = false;

        // Take off: a bird that wants air but is still on the ground gets one
        // shove upwards and is flying from the next frame.
        if (sp.flies && d.wantAir) {
            st.pos.y = plantY + 0.05f;
            st.climb = sp.flyClimb;
            st.speed = std::max(st.speed, 2.5f);
            st.airborne = true;
        }
    }

    st.angVel = wrapPi(st.yaw - prevYaw) / dt;

    // Stamina. Running spends it, standing about gets it back, and the rate is
    // the species' own - a cat empties in seven seconds and a deer in thirty.
    float effort = saturate(st.speed / std::max(sp.runSpeed, 0.5f));
    if (st.airborne) effort = std::max(effort * 0.6f, 0.25f);
    if (effort > 0.55f) stamina -= (effort - 0.45f) * dt / std::max(sp.stamina, 1.0f) * 3.0f;
    else                stamina += sp.recovery * dt * (1.0f - effort);
    stamina = saturate(stamina);

    st.tired = saturate(1.0f - stamina * 1.35f);
    st.hasLook = d.hasLook;
    st.lookAt = d.lookAt;
    st.fear = d.fear; st.alert = d.alert; st.happy = d.happy;
    st.crouch = d.crouch;
    st.feeding = d.feeding; st.lying = d.lying;
}

void AnimalBody::animate(float dt, const Skeleton* meshBind, float meshScale) {
    st.speed = lengthXZ(st.vel);
    gait.update(st, dt, pose);
    if (meshBind) pose.skinningMatrices(*meshBind, meshScale, bones);
    else          pose.skinningMatrices(rig.skel, bones);
}

} // namespace pm
