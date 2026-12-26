// PsycheWho.cpp - forty characters. A trait is 0..1; 0.5 is anybody. What somebody is out of
// these numbers and out of nothing else decides what they do (PsycheChoice.cpp).
#include "Psyche.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace {
//                 bold  kind  curio hurry socia hones hot   vain  nervy patie playf stubb
const PsyCharacter kWho[kPsyKinds] = {
    { "a born samaritan", 1.0f,        { .62f, .97f, .50f, .25f, .65f, .90f, .12f, .10f, .30f, .85f, .35f, .45f }, 16, 99, -1, "the nurse|the deacon|going to church|the pastry cook",
      "is at anybody's side before they have hit the ground" },
    { "somebody who steps in", 0.45f,  { .98f, .80f, .45f, .35f, .50f, .88f, .55f, .30f, .05f, .40f, .25f, .85f }, 20, 62, -1, "the docker|the lifter|the big man|the site engineer|the mechanic",
      "walks towards the noise while everybody else walks away from it" },
    { "a coward, and knows it", 0.9f,  { .03f, .45f, .40f, .55f, .40f, .55f, .10f, .35f, .92f, .35f, .30f, .10f }, 16, 80, -1, "the junior|tall and thin|the partner",
      "is round the corner before the echo" },
    { "somebody who films it", 1.0f,   { .55f, .25f, .95f, .20f, .60f, .50f, .10f, .75f, .30f, .60f, .55f, .30f }, 13, 38, -1, "a skater of thirteen|the student|with headphones|in pink from head to foot|the programmer",
      "sees the world the wrong way up on a small bright screen" },
    { "a gossip", 1.0f,                { .35f, .45f, .98f, .15f, .98f, .30f, .25f, .45f, .45f, .55f, .45f, .40f }, 30, 90, -1, "with groceries|the florist|at the till|a grandmother|the barber",
      "has it from somebody who was there, and tells it better than it was" },
    { "a grump", 1.0f,                 { .55f, .15f, .25f, .50f, .10f, .75f, .80f, .15f, .30f, .08f, .05f, .90f }, 40, 95, -1, "with a cane once|a grandfather|with a broom|behind the counter|the regular",
      "thinks it was quieter here before you came" },
    { "a charmer", 0.6f,               { .65f, .50f, .45f, .20f, .95f, .25f, .10f, .90f, .20f, .65f, .75f, .25f }, 20, 60, -1, "in a dinner jacket|in a broad hat|in linen|the singer|the bass player",
      "lifts a hat that is not there" },
    { "somebody with quick fingers", 0.35f, { .60f, .10f, .70f, .35f, .35f, .02f, .15f, .25f, .25f, .70f, .30f, .20f }, 15, 45, -1, "in a cap|the punk|sixteen and tall|in denim",
      "looks at the bag first, then at who holds it" },
    { "a busybody", 0.8f,              { .60f, .45f, .90f, .30f, .75f, .85f, .50f, .40f, .25f, .30f, .05f, .85f }, 35, 88, -1, "the librarian|the director|the doorman|the professor|a grandmother",
      "has written to the city about it, twice" },
    { "a dreamer", 0.9f,               { .30f, .60f, .55f, .10f, .30f, .75f, .05f, .20f, .30f, .90f, .50f, .20f }, 14, 80, -1, "the painter|the student of art|with a scarf too long|the potter|the bird watcher",
      "walks into lamp posts and says sorry to them" },
    { "somebody in a rush", 1.4f,      { .45f, .30f, .10f, .99f, .20f, .60f, .50f, .40f, .50f, .02f, .05f, .55f }, 22, 62, -1, "the banker|the lawyer|the broker|the courier|the analyst",
      "was due there ten minutes ago, wherever it is" },
    { "a peacemaker", 0.7f,            { .72f, .88f, .40f, .20f, .75f, .85f, .02f, .15f, .15f, .97f, .35f, .55f }, 25, 85, -1, "in a boubou|the deacon|the doctor|in a turban|the professor",
      "puts himself between two people with both palms open" },
    { "somebody spoiling for a fight", 0.5f, { .90f, .10f, .40f, .30f, .45f, .40f, .98f, .55f, .10f, .03f, .20f, .92f }, 17, 50, 0, "the big man|the punk|the docker|the drummer|in denim",
      "asks what you are looking at before you look" },
    { "a joker", 0.8f,                 { .55f, .55f, .60f, .20f, .92f, .45f, .10f, .55f, .25f, .60f, .99f, .30f }, 13, 75, -1, "the barista|the waiter|the cabbie|the drummer|with a mop",
      "has a line for it, whatever it is, and mostly too soon" },
    { "a philosopher", 0.5f,           { .45f, .55f, .60f, .02f, .55f, .80f, .05f, .40f, .10f, .95f, .40f, .65f }, 28, 95, -1, "the professor|the regular|the gallerist|with a cane once|in a thobe",
      "sees a crash and thinks about the word accident" },
    { "a peacock", 0.6f,               { .50f, .20f, .30f, .35f, .70f, .45f, .35f, .99f, .35f, .30f, .35f, .45f }, 18, 55, -1, "off to a party|in pink from head to foot|the dancer|the designer|in a dinner jacket",
      "knows where every shop window is, and what it shows of him" },
    { "a mother hen", 0.9f,            { .60f, .90f, .55f, .35f, .70f, .80f, .35f, .10f, .60f, .55f, .20f, .60f }, 28, 85, 1, "a mother|a grandmother|with groceries|at the till|the cook",
      "has a tissue, a plaster and an opinion" },
    { "a sceptic", 0.8f,               { .50f, .40f, .35f, .35f, .35f, .90f, .20f, .25f, .10f, .50f, .25f, .80f }, 25, 85, -1, "the analyst|the doctor|the regular|the site engineer|the bird watcher",
      "says it is a film, and is right one time in ten" },
    { "somebody who sees it all for the first time", 0.8f, { .40f, .65f, .98f, .10f, .75f, .80f, .02f, .30f, .45f, .80f, .55f, .15f }, 9, 80, -1, "the tourist|the tourist's wife|just landed|a girl of twelve|from the islands",
      "looks up, always up, and turns round while walking" },
    { "an old soldier", 0.35f,         { .85f, .60f, .25f, .15f, .30f, .90f, .25f, .15f, .02f, .80f, .10f, .85f }, 45, 95, 0, "the guard|a grandfather|with a cane once|the doorman|the cabbie",
      "is the only one who knows where the shot came from" },
    { "somebody shy", 1.0f,            { .12f, .70f, .45f, .35f, .02f, .80f, .02f, .15f, .75f, .60f, .20f, .15f }, 10, 70, -1, "the librarian|in a yellow mac|the programmer|with a violin lesson|in a kameez",
      "looks at you, then at the ground, then at you again" },
    { "a romantic", 0.6f,              { .50f, .70f, .55f, .10f, .70f, .70f, .10f, .55f, .35f, .75f, .55f, .30f }, 17, 85, -1, "the violinist|the singer|the florist|in linen|the waiter",
      "carries one flower, and has not decided for whom" },
    { "a hypochondriac", 0.5f,         { .10f, .35f, .55f, .25f, .50f, .70f, .15f, .30f, .95f, .25f, .10f, .50f }, 30, 88, -1, "the partner|expecting nobody|tall and thin|the tourist's wife|the gallerist",
      "counts his own pulse at every siren" },
    { "a hustler", 0.6f,               { .75f, .20f, .60f, .45f, .95f, .08f, .20f, .50f, .15f, .50f, .55f, .60f }, 18, 60, -1, "in a cap|selling fish|the broker|in a broad hat|the barber",
      "can get it for you, whatever it is, by Thursday" },
    { "somebody proud of this city", 0.5f, { .60f, .55f, .40f, .25f, .75f, .75f, .50f, .45f, .15f, .45f, .35f, .85f }, 25, 90, -1, "the cabbie|the doorman|the docker|the regular|the big woman",
      "will not hear a word against it, except his own" },
    { "somebody with a message", 0.3f, { .80f, .45f, .30f, .05f, .80f, .65f, .40f, .40f, .10f, .70f, .02f, .98f }, 35, 90, -1, "the deacon|going to church|in a boubou|with a broom",
      "takes a fire engine for a sign" },
    { "a sleuth", 0.5f,                { .55f, .40f, .99f, .15f, .35f, .85f, .10f, .35f, .15f, .85f, .20f, .70f }, 11, 85, -1, "the bird watcher|the librarian|a girl of twelve|the lawyer|with a cane once",
      "remembers number plates, and what time it was" },
    { "somebody who likes animals better", 0.6f, { .45f, .70f, .40f, .20f, .15f, .80f, .35f, .05f, .30f, .75f, .40f, .45f }, 8, 90, -1, "the dog walker|the bird watcher|the gardener|a girl of six",
      "greets the dog, and then, after some thought, the man" },
    { "somebody who mends people", 0.5f, { .70f, .85f, .35f, .45f, .45f, .88f, .10f, .10f, .05f, .75f, .20f, .55f }, 24, 68, -1, "the nurse|the doctor|on the night shift",
      "says let me through, and is let through" },
    { "somebody who is just tired", 1.3f, { .35f, .50f, .10f, .45f, .15f, .70f, .25f, .05f, .20f, .55f, .05f, .30f }, 20, 75, -1, "on the night shift|the waitress|with a mop|the cook|the builder",
      "has seen a man fall over before, and sat down herself" },
    { "a miser", 0.4f,                 { .40f, .08f, .45f, .40f, .20f, .30f, .45f, .10f, .50f, .40f, .05f, .80f }, 35, 95, -1, "the partner|behind the counter|with a cane once|the regular",
      "walks with a hand on his pocket" },
    { "somebody who gives it all away", 0.5f, { .50f, .95f, .40f, .20f, .85f, .60f, .05f, .30f, .10f, .70f, .60f, .15f }, 20, 90, -1, "in a kurta|the florist|the big woman|the waiter|from the islands",
      "owes money because of other people's troubles" },
    { "somebody who has nobody to talk to", 0.8f, { .35f, .70f, .75f, .05f, .80f, .75f, .10f, .20f, .40f, .90f, .20f, .30f }, 30, 98, -1, "with a cane once|expecting nobody|a grandfather|with groceries|the night owl",
      "makes a small question last a long way" },
    { "somebody who looks for famous faces", 0.5f, { .45f, .35f, .90f, .20f, .75f, .50f, .05f, .70f, .40f, .55f, .50f, .25f }, 12, 60, -1, "in pink from head to foot|off to a party|a girl of twelve|the barista|just landed",
      "is sure that was him. Is that him? That is him" },
    { "somebody who goes by signs", 0.5f, { .25f, .55f, .45f, .25f, .55f, .60f, .15f, .15f, .85f, .45f, .15f, .65f }, 22, 90, -1, "his grandmother|in printed cloth|the potter|all in black|selling fish",
      "goes round ladders, drains and people who have just been unlucky" },
    { "a rascal", 1.0f,                { .75f, .30f, .85f, .25f, .75f, .20f, .20f, .35f, .15f, .15f, .99f, .55f }, 7, 14, -1, "a boy of seven|a stout boy|a schoolboy|a skater of thirteen|with a scarf too long",
      "has done it already, and is looking innocent" },
    { "a timid child", 1.0f,           { .05f, .65f, .60f, .15f, .15f, .85f, .05f, .10f, .90f, .40f, .45f, .10f }, 3, 13, -1, "a girl of six|a very small one|in dungarees|a schoolgirl",
      "holds on to the nearest coat" },
    { "a poet", 0.3f,                  { .35f, .55f, .70f, .02f, .35f, .65f, .10f, .60f, .35f, .75f, .60f, .30f }, 17, 85, -1, "the painter|all in black|the student of art|the bass player|the night owl",
      "stops in the middle of a crossing for a word" },
    { "somebody who picks up after others", 0.5f, { .45f, .60f, .30f, .30f, .30f, .92f, .45f, .10f, .35f, .45f, .02f, .75f }, 25, 88, -1, "with a broom|the librarian|with a mop|the gardener|the pastry cook",
      "cannot pass a paper cup" },
    { "a night bird", 0.5f,            { .60f, .45f, .50f, .05f, .60f, .50f, .10f, .40f, .10f, .80f, .55f, .30f }, 19, 65, -1, "the night owl|the bass player|the singer|in a dinner jacket|all in black",
      "wakes up when the lamps do" },
};
} // namespace

const PsyCharacter& psyCharacter(PsyKind k) { return kWho[std::min((int)k, kPsyKinds - 1)]; }

const char* psyTraitName(PsyTrait t) {
    static const char* const n[] = { "bold", "kind", "curious", "in a hurry", "sociable", "honest", "hot-tempered", "vain", "nervous", "patient", "playful", "stubborn" };
    return t < PsyTrait::Count ? n[(int)t] : "?";
}
const char* psyNeedName(PsyNeed n) {
    static const char* const t[] = { "to sit down", "something to eat", "a roof", "company", "quiet", "to be somewhere", "some fun", "to feel safe" };
    return n < PsyNeed::Count ? t[(int)n] : "?";
}

// Out of the face and the quarter, so it is the same tomorrow. The clothes, the age and what they
// are doing here all have a say in it: a nurse is more often one who mends people than a thief is.
void Psyche::meet(PsySelf& s, const PsyPerson& p) {
    s.key = p.key; s.life = p.life; s.body = p;
    s.age = p.child ? std::min(p.age, 13) : std::max(p.age, 14); s.woman = p.woman; s.child = p.child;
    // Quarters of two hundred metres: nobody has the whole city for a beat.
    const int qx = (int)std::floor(p.pos.x / 200.0f), qz = (int)std::floor(p.pos.z / 200.0f);
    uint32_t id = ((p.face * 2654435761u) ^ (uint32_t)(qx * 73856093) ^ (uint32_t)(qz * 19349663) ^ m_seed) | 1u;
    // Two with one face on one corner are two people.
    for (int again = 0; again < 6; ++again) {
        bool taken = false;
        for (const auto& o : m_all) taken = taken || (o.first != p.key && o.second.there && o.second.soul == id);
        if (!taken) break;
        id = id * 1664525u + 1013904223u; id |= 1u;
    }
    s.soul = id; s.seed = id; s.rng = (id ^ p.life * 747796405u ^ (uint32_t)m_f.day * 40503u) | 1u;
    for (int i = 0; i < 4; ++i) s.roll();
    if (only >= 0) s.kind = (PsyKind)only;
    else {
        float w[kPsyKinds], sum = 0.0f;
        for (int k = 0; k < kPsyKinds; ++k) {
            const PsyCharacter& c = kWho[k];
            w[k] = c.often;
            if (s.age < c.from || s.age > c.to) w[k] = 0.0f;
            if (c.sex >= 0 && c.sex != (p.woman ? 1 : 0)) w[k] = 0.0f;
            if (p.cast && std::strstr(c.like, p.cast)) w[k] *= 7.0f;
            if (p.works && (k == (int)PsyKind::Thief || k == (int)PsyKind::WideEyed)) w[k] = 0.0f;
            if (p.sits) w[k] *= 1.4f - 0.9f * c.is[(int)PsyTrait::Hurried];
            if (k == (int)PsyKind::NightBird) w[k] *= m_f.hour > 20.0f || m_f.hour < 5.0f ? 5.0f : 0.15f;
            if (k == (int)PsyKind::Rusher && m_f.hour > 7.0f && m_f.hour < 10.0f) w[k] *= 1.8f;
            sum += w[k];
        }
        float u = psyUnit(id, 1) * sum;
        s.kind = PsyKind::Dreamer;
        for (int k = 0; k < kPsyKinds; ++k) { if (w[k] <= 0.0f) continue; s.kind = (PsyKind)k; if (u < w[k]) break; u -= w[k]; }
    }
    recast(p.key, s.kind);
    // How the day has been so far.
    s.joy = saturate(0.25f + 0.5f * psyUnit(s.rng, 3) + 0.15f * s.trait(PsyTrait::Playful) - 0.2f * m_f.rain);
    s.anger = 0.12f * psyUnit(s.rng, 4) * s.trait(PsyTrait::Hot);
    s.think = 0.2f * psyUnit(s.rng, 5);
    s.idle = m_f.seconds + 3.0 + 25.0 * psyUnit(s.rng, 6);
    const float h = m_f.hour;
    auto bell = [&](float at, float wide) { const float d = std::fabs(h - at); return std::exp(-d * d / (wide * wide)); };
    s.need[(int)PsyNeed::Food] = saturate(0.9f * bell(12.7f, 1.2f) + 0.7f * bell(19.0f, 1.5f) + 0.5f * bell(8.0f, 0.8f)) * (0.4f + 0.6f * psyUnit(s.rng, 7));
    s.need[(int)PsyNeed::Rest] = saturate(0.15f + 0.5f * bell(18.0f, 2.0f) + (h > 22.0f || h < 5.0f ? 0.4f : 0.0f) + 0.006f * (float)std::max(s.age - 45, 0)) * (0.5f + 0.5f * psyUnit(s.rng, 8));
    s.need[(int)PsyNeed::Time] = s.trait(PsyTrait::Hurried) * (0.5f + 0.5f * std::max(bell(8.6f, 1.0f), bell(17.5f, 1.2f)));
    s.need[(int)PsyNeed::Company] = s.trait(PsyTrait::Sociable) * (p.pair ? 0.15f : 0.35f + 0.5f * psyUnit(s.rng, 9));
    s.need[(int)PsyNeed::Fun] = s.trait(PsyTrait::Playful) * (0.3f + 0.6f * psyUnit(s.rng, 10));
    s.regard = regard(id);
    if (p.soul >= 0 && p.is && only < 0) {
        s.soul = id = 0x53000000u + (uint32_t)p.soul;
        s.kind = p.kind;
        for (int i = 0; i < kPsyTraits; ++i) s.is[i] = p.is[i];
        s.joy = p.joy; s.anger = 0.6f * p.anger; s.fear = 0.7f * p.fear; s.sorrow = p.sorrow; s.regard = p.regard;
        return;
    }
    if (PsySoul* o = soul(id, false)) if (o->lastDay != m_f.day) { ++o->met; o->lastDay = m_f.day; }
}

void Psyche::recast(uint32_t key, PsyKind k) {
    PsySelf* s = find(key);
    if (!s) return;
    s->kind = k;
    for (int i = 0; i < kPsyTraits; ++i) s->is[i] = saturate(kWho[(int)k].is[i] + 0.13f * (psyUnit(s->seed, 20u + (uint32_t)i) + psyUnit(s->seed, 40u + (uint32_t)i) - 1.0f));
}

} // namespace pm
