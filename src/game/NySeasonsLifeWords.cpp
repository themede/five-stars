// What people say when the player comes near: a line at a time, by the season they are out
// for. No line needs an answer, none tells him what to press.
#include "NySeasonsLifeStage.h"

namespace pm {
namespace seasonlife {
namespace {
struct Lines { const char* const* first; int n; };
#define PM_LINES(NAME, ...) const char* const NAME[] = { __VA_ARGS__ };
PM_LINES(kHoliday,
    "I said six feet. That is not six feet, that is a hedge.",
    "Every year I untangle them. Every year they win.",
    "Two punches, please, and one without the punch.",
    "My ankles go in different directions, but they get there.",
    "Hold on to the seal, love. Everybody starts with the seal.",
    "She wants the one in the window. It is not for sale. It is a window.",
    "It smells of oranges down here, have you noticed?",
    "You carry the pointed end. I carried it last year.",
    "I told them four o'clock at the tree. Which side of the tree?",
    "Wool, gingerbread, candles. I came out for a light bulb.",
    "He has been looking at that train for an hour. He is forty-six.",
    "They light it with a lever. My uncle built the lever.",
    "Do not lick the railing. I mean it. Not again.",
    "One more round, then home. That was my last one more round.",
    "If we wrap it, it could be anything. It is a frying pan.",
    "The low notes are Bertram. All of them.")
PM_LINES(kSnow,
    "I dug this car out. Then the plough came. Then I dug it out again.",
    "That is my space. See the chair? The chair means it is my space.",
    "Lift with your knees, they say. My knees have an opinion.",
    "No school! No school! No school!",
    "He needs a nose. Whose lunch has a carrot in it?",
    "Three buckets of salt and still I walk like a penguin.",
    "Not in the face! ...All right, that was fair.",
    "It was so quiet this morning I thought I had gone deaf.",
    "Mind the corner, it is deeper than it looks. Ask my left boot.",
    "You take the steps, I will take the credit.",
    "The boiler gave up at five. I gave up at six.",
    "This side is dug, that side is Mr. Halloran's. You can tell.")
PM_LINES(kYearEnd,
    "I have been standing here since four. I can no longer feel who I am.",
    "Is it moving? I think it is moving. It is not moving.",
    "This year I will be on time. Starting at midnight.",
    "Ten blocks for a hot drink and I lost my place.",
    "Whoever is behind me, that is my hood you are leaning on.",
    "My mother stood right here for the first one. It got stuck.",
    "Blow it into the air, Desmond, not into the lady.",
    "If you see a man in a silver hat, tell him Nadia went home.",
    "I promised the dog I would be back by one.",
    "It is only a ball. Why am I crying?")
PM_LINES(kLunar,
    "Sweep before, never after. After, you sweep the luck out.",
    "Eat the long ones whole. No, whole.",
    "The one at the tail runs twice as far. I am always the tail.",
    "My grandmother folded these. Four hundred of them. By lunch.",
    "Red, red, red. You cannot have too much red.",
    "Watch the head! The head cannot see, that is the secret of it.",
    "An envelope from auntie, an envelope from uncle, and a handshake from Leonard.",
    "Two oranges, always two. One is just an orange.",
    "They drummed until eleven. I have a drum where my head was.",
    "Come round the back, the good dumplings are at the back.",
    "He fed the lion a cabbage and the lion gave it back.")
PM_LINES(kBlossom,
    "Two weeks. Then you sweep it up with a wet broom.",
    "Stand still, there is one on your nose.",
    "I painted this tree last spring too. It has moved.",
    "First day without a coat. I will be ill on Thursday.",
    "They planted these the year I was born. They have held up better.",
    "It is not a weed if I say hello to it.",
    "Windows open on the whole street. You can hear three suppers.",
    "I only came to post a letter.",
    "Smells like soap and honey. And a little like a bus.",
    "The sparrows have taken the box over number nine.")
PM_LINES(kRainbow,
    "My dad came. He made his own flag. It has eight colours.",
    "We are the ones with the trombones. You will know when we are near.",
    "I have glitter in places I will find in October.",
    "Forty years ago there were eleven of us. Look at it now.",
    "Take one, take two, take one for the cat.",
    "She said yes! Under the arch! With a balloon in her hair!",
    "If you lose me, look for the tall one in the cape.",
    "Water, everybody. Drink your water.")
PM_LINES(kHarbour,
    "The hydrant is on till six. The captain said so. He is in it.",
    "One scoop of the pink, one of the other pink.",
    "Fourth floor, no lift, no breeze. I live on the stoop now.",
    "It is not a pool, it is a tub with ambitions.",
    "Fifty cents. A dollar if you want it cold.",
    "The bench is mine until the shade moves. Then it is yours.",
    "I fried an egg on the bonnet. For science.",
    "Get him! No, not with the hose, that is cheating!",
    "You can see the boats from the roof, if you lean, so do not lean.",
    "The fan does nothing. It moves the hot about.",
    "He has fallen asleep with the hat on his face. Let him cook.")
PM_LINES(kNational,
    "Whose potato salad is that? Who made that? Be honest.",
    "We put all the tables together. That one is from the bank.",
    "Move down, move down, there is room for the Petrovs.",
    "It is not burnt. It is founded.",
    "Three hundred years and still nobody has fixed that drain.",
    "I wave it at everybody. It is a very friendly flag.",
    "Speeches at four. We are eating at half past three.",
    "The band knows two songs. This is the other one.",
    "Get the little ones a sparkler each, and a bucket.")
PM_LINES(kLeaves,
    "I rake them there, the wind rakes them here. We have an arrangement.",
    "One, two, three... jump!",
    "There was a hat in this heap yesterday.",
    "This one is red on one side and yellow on the other. I am keeping it.",
    "The light at five o'clock. That is all I want from the year.",
    "Soup weather. Finally, soup weather.",
    "He only raked it so that they could jump in it. He will deny that.",
    "Mind the wet ones, they are worse than ice.")
PM_LINES(kPumpkins,
    "Boo. No? I will work on it.",
    "Are you a real ghost? You have trainers on.",
    "One each, one each... all right, two. Go.",
    "That spider was not there this morning, was it?",
    "I am not a bat. I am a very sad umbrella.",
    "We have run out of caramels. Tell nobody.",
    "Number fourteen gives whole bars. WHOLE bars.",
    "He carved his own face. It is uncanny. It is also crooked.",
    "Stir it to the left. To the left! Now look.",
    "She has been a pirate for four years running. She is seventy.",
    "What are you meant to be? A grown-up? Terrifying.",
    "Hold my pail, my head has come round backwards.")
PM_LINES(kHarvest,
    "Eleven people, one oven, and it is on fire.",
    "Take a plate, take two, nobody counts here.",
    "She brought a pie. He brought a pie. We are all pie.",
    "Gravy on everything. That is not a question.",
    "The bird is bigger than the door. We are taking the door off.",
    "I am thankful for the lady with the ladle.",
    "My brother carves. That is why there is soup.",
    "Sit anywhere, that is the whole idea.",
    "We have done two hundred dinners, and there goes Moira with fifty more.")
PM_LINES(kElection,
    "Have you a minute for the drains? Everybody has a minute for the drains.",
    "I vote for whoever shuts up first.",
    "My sister is for one, I am for the other. Supper is loud.",
    "Take a badge. You need not wear it. You need not even like it.",
    "He shook my hand. Both hands. For a long time.",
    "The queue goes round the corner. Then it goes round the corner.",
    "They promised a bench. I would like to sit on this bench.",
    "Same faces on every fence. I dream of them now.",
    "I have voted in every one since the ferry. Never picked a winner.")
PM_LINES(kTitle,
    "LAN-TERNS! LAN-TERNS!",
    "Thirty-one years! I had hair when it started!",
    "Bottom of the ninth. I was in the bathroom. I heard you all.",
    "I am never washing this shirt. My wife is moving out.",
    "He hit it over the clock. Over the CLOCK!",
    "I hugged a policeman. He started it.",
    "Scarves! Scarves! Last scarves! There are four boxes of last scarves!",
    "My voice went on Tuesday. This is somebody else's.",
    "Next year too. No? Too soon? Next year too!")
#undef PM_LINES

template <size_t N> constexpr Lines all(const char* const (&t)[N]) { return { t, (int)N }; }
const Lines kLines[kSeasonSets] = { all(kHoliday),  all(kSnow),   all(kYearEnd),  all(kLunar),   all(kBlossom),  all(kRainbow), all(kHarbour),
                                    all(kNational), all(kLeaves), all(kPumpkins), all(kHarvest), all(kElection), all(kTitle) };

const char* const kSweets[] = { "Two caramels and a plastic ring.",         "A toffee apple. It weighs as much as a real one.",
                                "A handful of liquorice. Somebody has to.", "Chocolate coins, slightly soft.",
                                "A whole bar! It must be number fourteen.", "Peppermints and a leaflet about teeth.",
                                "Gum, a gum wrapper, and more gum.",        "Sugar mice. They look at you.",
                                "Popcorn in a twist of paper, still warm.", "A satsuma. It is good for you, they said." };
}

const char* line(uint8_t set, uint32_t pick) { return set < kSeasonSets ? kLines[set].first[pick % (uint32_t)kLines[set].n] : ""; }
int         lines(uint8_t set) { return set < kSeasonSets ? kLines[set].n : 0; }
const char* sweet(uint32_t pick) { return kSweets[pick % (uint32_t)(sizeof kSweets / sizeof kSweets[0])]; }

} // namespace seasonlife
} // namespace pm
