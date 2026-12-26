// TowerWords.cpp - what there is to read in the towers. See TowerDoings.h.
//
// Every memo is put together from who writes, about what, and how it ends, so that a floor
// of forty desks has forty papers on it; the boards and the logs say what is true of the house.
#include "TowerDoings.h"
#include <algorithm>
#include <cstdio>

namespace pm {
namespace {
struct Office { const char* from[4]; const char* about[8]; const char* end[4]; };
const Office& office(TowerKind k) {
    static const Office any = {
        { "From the desk of R. Halloran", "To all staff", "Mr. Orlo to Miss Fenn", "A note, unsigned" },
        { "The third drawer is not a place for sandwiches. There have been mice, and one of them has been given a name.",
          "Somebody has been setting the clock in the hall five minutes fast in the morning and five minutes slow in the evening. We have worked out who gains by it.",
          "The Whitlow account has paid. It has paid in stamps. Kindly count them.",
          "Would whoever borrowed the good stapler in March consider that it is no longer March.",
          "The new blotting paper is to be used on both sides.",
          "The gentleman from the ministry came again and was told again that we are at lunch.",
          "Button samples A to F are approved. G is not a button.",
          "The rent is due on the first. The first was last week." },
        { "Burn this. Not in the waste basket.", "Please initial and pass on.", "With regret, as always.", "There is cake at four." } };
    static const Office money = {
        { "Compliance to all desks", "Research, morning note", "H. Voss, head of the floor", "Settlements to dealers" },
        { "Oil will go up unless it goes down. We are confident of both.",
          "A trade was booked last night for a hundred thousand tons of tea. Would whoever wanted ten please come forward.",
          "The tape is ahead of the price by half a minute. Read it. That is what it is there for.",
          "Shouting is to be kept below the level at which the glass rings.",
          "The bonus is a matter between you and me, and I have forgotten it.",
          "Northern Wool has bought back its own shares. Ask yourself what they know, then ask me.",
          "If the screens go dark, do not trade from memory. Somebody did. He has a boat stand now.",
          "The vault is closed for counting. It has been closed for counting since Tuesday." },
        { "Not for clients.", "Delete after reading.", "Act before the bell.", "This is not advice." } };
    static const Office paper = {
        { "City desk to reporters", "The night editor", "Letters page, for the file", "Copy desk" },
        { "It is not news that it rained. It is news if it did not.",
          "The word 'very' has been used forty times on page three. It is very tired.",
          "A reader in Kings has written to say that the crossword is right and the news is wrong.",
          "Hold the front page until the bridge story is confirmed by somebody who has seen the bridge.",
          "We called the councillor a goat. We meant to call him a boat. Neither will do.",
          "The horoscope is late because its author did not see it coming.",
          "Photograph on page nine is upside down. Nobody has complained. Leave it.",
          "Three sources or none. Two sources is a conversation." },
        { "Cut by a third.", "Run it.", "Spike it.", "Ask Legal, then ask somebody braver." } };
    static const Office law = {
        { "Privileged and confidential", "Quarrier to associates", "Memorandum to file", "Records room" },
        { "Our client denies the horse. He denies there was a horse. He would like the saddle back.",
          "The other side has sent four hundred boxes. We believe the document is in one of them, and so do they.",
          "Time is written down in sixths of an hour. Thinking in the lift is time.",
          "The witness will say what he saw if he is asked what he heard.",
          "The judge dislikes the word 'clearly'. Clearly, avoid it.",
          "The will is in order apart from the date, the name and the signature.",
          "Whoever took volume nine has the only law on bees in the building.",
          "Settle. The alternative is winning." },
        { "Shred.", "Two copies, one for the cabinet.", "Do not telephone.", "Bill accordingly." } };
    static const Office ward = {
        { "Matron to the night staff", "Theatre list, note", "Pharmacy", "From the kitchens" },
        { "The patient in four says he is a doctor. The doctor in five says so too. Check both.",
          "Visitors leave at eight. This includes the uncle under the bed.",
          "Grapes are not a treatment, though we have seen worse results.",
          "Somebody has drawn a face on the spare lung poster. It is a good likeness of the registrar.",
          "Clean hands, short nails, kind voice, in that order.",
          "The lift is for beds first, people second and pianos not at all.",
          "The blue bottles are for eyes. The other blue bottles are for floors.",
          "Mr. Abel has gone home well. He left his teeth and his thanks." },
        { "Sign the sheet.", "Quietly.", "Ask before you pull.", "Tea is at three." } };
    static const Office air = {
        { "Floor manager to crew", "Wardrobe", "The producer, by hand", "Continuity" },
        { "In the first half he has a moustache. In the second he does not. The viewers have written in.",
          "Nobody is to touch the red button. The green one is also red.",
          "The kitchen on set two is not a kitchen. The gas is not gas. The cook has been told.",
          "The audience will laugh when the lamp is lit and not before, however funny it is.",
          "Take fourteen was the good one. We taped over it with fifteen.",
          "The singer asks for a room without a smell. Find one.",
          "Live means live. Think of your mothers.",
          "The dog has a better contract than the presenter. Do not mention it to either." },
        { "Quiet please.", "On air at eight.", "From the top.", "Nobody saw this." } };
    static const Office house = {
        { "Housekeeping", "The manager to the front desk", "Left by a guest", "To the residents" },
        { "Room nine has asked for a softer pillow, a harder pillow and a different city.",
          "The gentleman on the eleventh pays by the week and has not been seen by the day.",
          "Towels are counted. Bathrobes are counted twice.",
          "The piano is not to be played after eleven, nor by anybody from the third floor at any hour.",
          "Somebody waters the plastic fern. Let them.",
          "If the lady asks whether her husband is staying here, there are no husbands staying here.",
          "The boiler has been spoken to.",
          "I left the key, the umbrella and Harold. Please forward the umbrella." },
        { "With compliments.", "Kindly knock.", "Until noon.", "Do not disturb." } };
    static const Office site = {
        { "Foreman to all trades", "Delivery note", "The architect, by hand", "Safety board" },
        { "The stairs on fourteen go up. They were drawn going down. Leave them.",
          "Hats. On heads.",
          "Forty tons of steel for thirty-one, delivered to thirteen. Somebody swapped two figures, and we have a crane.",
          "The client wishes the building to be 'more like a cloud'. Pour as drawn.",
          "Whoever signed the wet slab on nineteen: your spelling will outlive us all.",
          "No rivets are to be thrown to anybody who is not looking.",
          "The wind stops the crane at eight. The crane driver stops at five.",
          "A door has been fitted to nothing on level sixteen. It is locked. Please find the key." },
        { "Check, then check.", "By Friday.", "Mind the edge.", "Days since last accident: 3" } };
    switch (k) {
    case TowerKind::Trading: return money;
    case TowerKind::Newspaper: return paper;
    case TowerKind::LawFirm: return law;
    case TowerKind::Hospital: return ward;
    case TowerKind::Studio: return air;
    case TowerKind::GrandHotel: case TowerKind::CheapHotel: case TowerKind::GrandFlats: case TowerKind::PlainFlats: return house;
    case TowerKind::Site: return site;
    default: return any;
    }
}
}

std::string towerMemo(TowerKind kind, uint32_t seed, int day) {
    const Office& o = office(kind);
    TowerDice g(seed + (uint32_t)day * 31u);
    return std::string(o.from[g.n(4)]) + "\n\n" + o.about[g.n(8)] + "\n\n" + o.end[g.n(4)];
}

std::string towerWords(int tower, int storey, int id, uint32_t seed) {
    const TowerAt& t = towers()[(size_t)tower];
    const std::vector<TowerStoreyPlan>& all = towerPlans(tower);
    TowerDice g(seed);
    char line[128];
    if (id == 1) {                                               // the directory in the lobby: who is where, as it is
        std::string s;
        for (size_t i = 1; i + 1 < all.size(); ++i) {
            std::snprintf(line, sizeof line, "%2d   %s", (int)i + 1, all[i].tenant[0] ? all[i].tenant : all[i].name);
            s += line;
            s += "\n";
        }
        return s;
    }
    if (id >= 300 && id < 400) {                                 // the engineer's log, the lift card
        static const char* const did[] = { "greased the guides", "changed a fuse the size of a loaf", "listened to it. It listened back", "bled the pipes", "found a hat in the pit", "replaced lamp over door", "tightened everything that turns", "loosened one thing that should not have been tight" };
        std::string s = id >= 320 && id < 330 ? "LIFT ENGINEER'S CARD\n\n" : "ENGINEER'S LOG\n\n";
        for (int i = 0; i < 5; ++i) { std::snprintf(line, sizeof line, "%02d:%02d  car %d  %s.\n", 6 + 3 * i + g.n(2), g.n(60), 1 + g.n(6), did[g.n(8)]); s += line; }
        std::snprintf(line, sizeof line, "\nIn a power cut the cars stand where they are. If you are near a landing, lean on the doors. Storeys served: %d.", (int)all.size() - 1);
        return s + line;
    }
    if (id >= 200 && id < 300) {                                 // a board in a meeting room, half wiped
        static const char* const head[] = { "PLAN", "Q3", "WHO?", "IDEAS (GOOD)", "PHASE TWO" };
        static const char* const item[] = { "bigger sign", "ask Hal", "fewer pigeons", "raise prices, softly", "the other lift", "sell the boat", "hire somebody who can spell", "lunch", "rename it", "say sorry" };
        std::string s = std::string(head[g.n(5)]) + "\n\n";
        int k = g.n(10);
        for (int i = 0; i < 4; ++i) { std::snprintf(line, sizeof line, "%d. %s%s\n", i + 1, item[k % 10], g.n(4) == 0 ? "   (NO)" : ""); s += line; k += 3; }
        return s + "\nDO NOT WIPE";
    }
    (void)storey;
    return towerMemo(t.kind, seed, 0);
}

} // namespace pm
