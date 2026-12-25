// PsycheTalks.cpp - what those who belong together talk about, by turns.
//
// Every talk is a small thing with an end, so that whoever walks past hears either a whole
// one or a piece that makes them wish they had. The signs before a line are in PsychePlays.h.
#include "PsychePlays.h"

namespace pm {
using On = PsyTalkOn;
using I = PsyTie;

static constexpr uint32_t kPair = psyTie(I::Couple), kOld = psyTie(I::Married), kKin = psyTie(I::Family), kPals = psyTie(I::Friends), kWork = psyTie(I::Colleagues);
static constexpr uint32_t kGrown = kPair | kOld | kPals | kWork, kEverybody = kGrown | kKin;

const std::vector<PsyTalk>& psyTalks() {
    static const std::vector<PsyTalk> s = {
    // ---- couples, not for long yet ----
    { kPair, On::Any, { "What are you thinking?", "Nothing.", "Nothing good or nothing bad?", "~Nothing soup." } },
    { kPair, On::Any, { "You remembered the flowers.", "I did.", "They're for your mother, aren't they?", "#She's in hospital with a toe." } },
    { kPair, On::Any, { "If we had a dog, what would we call it?", "Gerald.", "That's my father's name.", "~I know. It's got his eyes." } },
    { kPair, On::Any, { "My sister wants to meet you.", "Is that good?", "@She's across the road. Since ten minutes.", "#That's who that is?" } },
    { kPair, On::Any, { "Say it again.", "Which bit?", "The bit with my name.", "+You're impossible. And your name." } },
    { kPair, On::Any, { "You're walking too fast.", "You're walking too slow.", "+Then we meet in the middle.", "That's called standing still." } },
    { kPair, On::Any, { ">We could live up there.", "With what money?", "With the curtains open.", "~Then I'll start saving for curtains." } },
    { kPair, On::Any, { "Do you even like museums?", "I like you in museums.", "What do I do in museums?", "You whisper. You never whisper." } },
    // ---- married, for a long time ----
    { kOld, On::Any, { "=You said left.", "I said right.", "Then why are we here?", "^Because you went left, dear." } },
    { kOld, On::Any, { "Did you turn the oven off?", "What oven?", "!The one with the roast in it.", "#Oh, THAT oven." } },
    { kOld, On::Any, { "Thirty-one years.", "Thirty-two.", "One of them was the year with the boat.", "~We don't count the boat." } },
    { kOld, On::Any, { "Your brother rang.", "What does he want?", "He wants to know how you are.", "So how much does he want?" } },
    { kOld, On::Any, { "You're not listening.", "I am.", "=What did I say?", "You said I'm not listening." } },
    { kOld, On::Any, { "That hat.", "What about the hat?", "~Nothing. It's a hat.", "=You've been wanting to say that since March." } },
    { kOld, On::Any, { "We should go dancing again.", "We never went dancing.", "Then who was that?", "^Eat your sandwich, Harold." } },
    { kOld, On::Any, { "The doctor said walk.", "He said walk. He didn't say uphill.", ">It's flat.", "It's uphill in the knees." } },
    { kOld, On::Any, { "I dreamt you left me.", "Where did I go?", "To the shop.", "~Did I get the milk?" } },
    // ---- a parent and a child, or a grandmother ----
    { kKin, On::Any, { "How much further?", "Two blocks.", "You said that two blocks ago.", "+And I was right, wasn't I?" } },
    { kKin, On::Any, { "Can I have one?", "No.", "You don't know what I want.", "~I know what it costs." } },
    { kKin, On::Any, { "Why is that man shouting?", "He's selling something.", "What?", "Shouting, mostly." } },
    { kKin, On::Any, { "I'm cold.", "I told you to bring the coat.", "!You told me I'd be sorry.", "And?" } },
    { kKin, On::Any, { "Do pigeons have grandmothers?", "Of course.", "Which one is it?", ">The one who's telling the others off." } },
    { kKin, On::Any, { "You never ring.", "I rang on Sunday.", "That was your brother.", "#...I'll ring on Sunday." } },
    { kKin, On::Any, { "Hold my hand.", "I'm not a baby.", "I know. It's for me.", "+Fine. Till the corner." } },
    { kKin, On::Any, { "When I was your age this was all fish.", "Fish?", ">A fish market. You could smell it in church.", "You can still smell it a bit." } },
    { kKin, On::Any, { "What did they teach you today?", "Nothing.", "All day?", "~They were very thorough." } },
    { kKin, On::Any, { "Are you eating?", "Yes.", "=What?", "Food. Mostly food." } },
    // ---- friends ----
    { kPals, On::Any, { "I'm going to tell him.", "You said that in June.", "It wasn't the right moment.", "=It was June all month." } },
    { kPals, On::Any, { "Lend me twenty.", "You owe me forty.", "&Then make it sixty, it's a round number.", "#How do you even... all right." } },
    { kPals, On::Any, { "Don't look now.", "Where?", "!I said don't look!", "~You can't say where and then don't look." } },
    { kPals, On::Any, { "I've stopped drinking coffee.", "Since when?", "@Since this morning.", "It's nine o'clock." } },
    { kPals, On::Any, { "He's writing a book.", "What about?", "About a man who's writing a book.", "~Does he finish?" } },
    { kPals, On::Any, { "I joined a gym.", "And?", "It's a lovely building.", "#You've never been inside." } },
    { kPals, On::Any, { "She said maybe.", "That's a no.", "It had a yes in it. In the tone.", "^Sit down with me a minute." } },
    { kPals, On::Any, { "Who won?", "Don't ask.", "That bad?", "~I'm wearing the scarf inside out. That bad." } },
    { kPals, On::Any, { "You've had your hair cut.", "Does it show?", "Is it meant to?", "=What does that mean?" } },
    { kPals, On::Any, { "They found another one under the sink.", "Alive?", "It had a family.", "#I'm never coming to your place." } },
    { kPals, On::Any, { "If you could live anywhere?", "Here. With a bigger kitchen.", "~You don't cook.", "I'd stand in it." } },
    { kPals, On::Any, { "Remember the summer with no water?", "We washed in lemonade.", "I still attract wasps.", "&That was the best summer." } },
    // ---- colleagues ----
    { kWork, On::Any, { "The meeting's been moved.", "To when?", "To before it was.", "@So we're late for something that was tomorrow." } },
    { kWork, On::Any, { "He wants it by Friday.", "Which Friday?", "~He didn't say.", "Then we've got all the Fridays in the world." } },
    { kWork, On::Any, { "Did you read my report?", "I read the first page.", "And?", "It made me want to read the first page." } },
    { kWork, On::Any, { "They're putting plants in.", "Instead of the raise?", "They're very big plants.", "#One of them has a better chair than me." } },
    { kWork, On::Any, { "I told him no.", "You did? To his face?", "To his door.", "^It's a start." } },
    { kWork, On::Any, { "Who took my lunch?", "Did it have your name on it?", "!In red. Twice.", "~Then it was somebody who can't read. That's the fourth floor." } },
    { kWork, On::Any, { "I've got eleven years, two months and a week.", "Till what?", "Till the pension.", "@You started in spring." } },
    { kWork, On::Any, { "The new one asks questions.", "What questions?", "Why we do it like that.", "#Oh no. What did you say?" } },
    { kWork, On::Any, { "The lift's broken.", "Again?", "They say it's resting.", "=I'm on thirty-four." } },
    // ---- after a fright ----
    { kGrown, On::Fright, { "Are you all right?", "I think so. Are you?", "#My hands won't stop.", "+Give them here." } },
    { kGrown, On::Fright, { "That was a shot. That was a real shot.", "^It's over. Breathe.", "How do you know it's over?", "~I don't. Breathe anyway." } },
    { kPals | kWork, On::Fright, { "You ran.", "You ran first.", "I was showing you the way.", "~And I was very grateful." } },
    { kOld, On::Fright, { "I told you we should have stayed at home.", "You say that at home as well.", "And has anybody shot at us there?", "+No, dear. Come here." } },
    { kPair, On::Fright, { "You stood in front of me.", "Did I?", "You didn't even think.", "#If I'd thought, I'd have stood behind you." } },
    { kKin, On::Fright, { "Was that a firework?", "+Yes. A very bad one.", "Why did everybody run?", "Because it was a very bad one. Hold my hand." } },
    { kKin, On::Fright, { "Let me look at you. Turn round.", "I'm fine.", "I'll say when you're fine.", "...am I fine?" } },
    { kGrown, On::Fright, { "Did you see his face?", "I saw the pavement. Close up.", "Should we tell somebody?", "^Let's get round the corner first." } },
    { kWork, On::Fright, { "Do we still have to go back in?", "Somebody was shooting.", "@It's ten to two.", "#...we've got ten minutes, then." } },
    // ---- after something else ----
    { kGrown, On::Sight, { "Did you see that?", "I saw the end of it.", "The beginning was better.", "^Somebody could have died." } },
    { kPals | kWork, On::Sight, { "We should have done something.", "I did something. I said oh no.", "I mean something useful.", "~It was a very sincere oh no." } },
    { kOld, On::Sight, { "He came from the left.", "He came from the right.", "!I was looking straight at it!", "^And that's why we never go to court, dear." } },
    { kPair, On::Sight, { "Would you have stopped?", "For a stranger?", "For anybody.", "+For anybody you were looking at." } },
    { kKin, On::Sight, { "Will he be all right?", "They're looking after him.", "But will he?", "+I hope so. I really do." } },
    { kGrown, On::Sight, { "That's why I walk.", "You were nearly hit walking.", "Yes, but for free.", "#I'm calling us a taxi." } },
    { kPals, On::Sight, { "And everybody just stood there.", "We stood there.", "~I know. That's what I'm saying.", "Next time, then. Together." } },
    // ---- in the rain, at night ----
    { kEverybody, On::Rain, { "You said it wouldn't rain.", "It isn't raining. It's spitting.", "=I'm wet.", "~You're spat on." } },
    { kPair, On::Rain, { "Share?", "It's a very small umbrella.", "+Exactly.", "Oh. Oh! Yes." } },
    { kOld, On::Rain, { "Where's the umbrella?", "At home. Dry.", "#At least somebody is.", "We'll get it a card." } },
    { kPals | kWork, On::Rain, { "Under there, quick!", ">That's a bank.", "Banks have roofs.", "~That's about all they give you." } },
    { kKin, On::Rain, { "Where does the rain go?", "Into the river.", "And then?", "~Up, and it starts again. Like washing up." } },
    { kGrown, On::Night, { "It's better at night.", "What is?", "You can't see what needs painting.", "~That's why I like candles." } },
    { kPair, On::Night, { "Last train's gone.", "Has it?", "@Ten minutes ago. I saw it.", "+And you didn't say. I noticed." } },
    { kPals, On::Night, { "One more?", "We said that at the last one.", "And we were right!", "#I've got to get up. In four hours." } },
    { kOld, On::Night, { "Look at us. Out after ten.", "They'll arrest us.", "&I hope they do. I've got my good shoes on.", "+Come on, then. Once round the block." } },
    { kKin, On::Night, { "I'm not tired.", "It's very late.", "The lights aren't tired.", "^The lights sleep in the daytime. Come." } },
    // ---- about him, who is standing right there ----
    { kEverybody, On::HimGood, { ">That's him. The one who helped.", "Him? He looks so ordinary.", "They always do.", "&We should say something. Should we say something?" } },
    { kGrown, On::HimGood, { "I know that one.", "From where?", "He did somebody a good turn. I was there.", "Then there are two of us left. Three." } },
    { kOld | kKin, On::HimGood, { "You see that young person there?", "What about them?", "!That's how it's done.", "~I held a door yesterday." } },
    { kPals | kWork, On::HimGood, { "Don't stare. That's the one I told you about.", "The nice one or the one with the boat?", "The nice one.", "Pity. I've got questions about the boat." } },
    { kEverybody, On::HimBad, { "Don't turn round.", "Why? Who is it?", "The one from before. You know.", "^Just keep walking. Slowly." } },
    { kGrown, On::HimBad, { "They let that one walk about.", "Which one?", "!Don't point! You'll be next.", "~YOU were pointing." } },
    { kPals | kWork, On::HimBad, { "I could take him.", "You couldn't take the stairs.", "If I had to, I could.", "^Lower your voice while you could." } },
    { kOld | kKin, On::HimBad, { "Isn't that...", "It is. Hold on to your bag.", "He's looking over here.", "+Then look at the shop. Lovely shop." } },
    };
    return s;
}

} // namespace pm
