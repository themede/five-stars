// ChatterPairsNews.cpp - two who talk about what has happened: the clocks, the Lantern,
// the market, what the player has been up to, what is on in the streets today.
// The names of the facts are PhoneFacts' and Chatter's. See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;
namespace { constexpr ChatWhen about(const char* fact) { return { chatsky::any, 0.0f, 24.0f, chatat::any, fact }; } }

const std::vector<ChatScript>& chatPairsNews() {
    static const std::vector<ChatScript> all = {
        { local, local, about("story.hole"), {
            "Did you see page one? Half of it is white.", "Printing mistake.",
            "It says under it: watch this space.", "I watched it all through breakfast. Nothing.",
            "It is the most honest thing they have printed." } },
        { local, local, about("story.nunn"), {
            "The library clock has stopped.", "What time?",
            "Ten past four.", "No, what time did it stop?",
            "I just told you." } },
        { local, local, about("story.rosa"), {
            "Somebody is stopping the clocks.", "Who would do that?",
            "Somebody with a ladder.", "Or somebody who hates getting up.",
            "Then half the city is a suspect." } },
        { local, local, about("story.rosa"), {
            "Rosa at the market says that it is always ten past four.", "She also told me that my wife likes lilies.",
            "Does she?", "She does now. Never argue with Rosa." } },
        { local, local, about("story.keys"), {
            "There is an old man going round with a ring of keys.", "A burglar?",
            "He says good evening to the clocks.", "Then he is the last polite person in town. Leave him be." } },
        { local, local, about("story.ferry"), {
            "The ferry has lost its clock.", "How do they know when to sail?",
            "They sail when the captain is sure that it will go wrong.", "So, on time." } },
        { local, local, about("story.the.doors"), {
            "My train slowed right down under Fifth last night.", "Where?",
            "Where there is nothing. And I saw a light in it.", "In the nothing?",
            "With a clock on the wall. I have changed to the bus." } },
        { local, local, about("story.grey.hat"), {
            "That is the third grey hat today.", "It is a popular colour.",
            "They all bought a paper, and none of them opened it.", "Maybe they like the smell." } },
        { local, local, about("story.winding"), {
            "Listen! The terminal clock is going!", "It has always been going.",
            "It has not gone for weeks!", "That explains my boss." } },
        { local, local, about("story.petition"), {
            "Did you sign for the market?", "Twice.",
            "You cannot sign twice.", "Once for me, once for the cheese." } },
        { local, local, about("story.front.page"), {
            "Have you read it?", "I have read it, my wife has read it, the dog has eaten it.",
            "And what do you say?", "I say that I never trusted a man with a hat that clean." } },
        { local, local, about("story.extra"), {
            "They sold out of the Lantern by nine.", "I got one.",
            "How much do you want for it?", "It is not for sale. My shoes are drying on it." } },
        { local, local, about("story.famous"), {
            "You know the one from the paper?", "The one with the clocks?",
            "Bought a coffee next to me. Just like that.", "What kind of coffee?",
            "I will never tell. That is between me and history." } },
        { local, local, about("story.third.line"), {
            "Crake and Vesper have a model of the whole quarter.", "Is our house on it?",
            "There is a tree on it where our house is.", "What kind of tree?",
            "A very expensive one." } },
        { local, local, about("story.city.crake"), {
            "The judge read out the whole charter.", "All of it?",
            "Every citizen has a right to the hour. And to a goose.", "Where do I go for the goose?" } },
        { local, local, about("story.last.page"), {
            "Did you hear them at midnight?", "All seven. I counted twelve times seven.",
            "How much is that?", "I do not know. I was crying, and I am no good at sums." } },
        { local, local, about("story.lights"), {
            "What are leaves doing on the line under Fifth Avenue?", "Falling, I suppose.",
            "From what?", "You ask too much for somebody with a monthly ticket." } },
        { local, local, about("story.s.umbrella"), {
            "Somebody returned an umbrella.", "To whom?",
            "To the person whose umbrella it was.", "I do not know this city any more." } },
        { local, local, about("story.s.dog"), {
            "All five dogs came back.", "By themselves?",
            "One took a cab.", "Did he tip?" } },
        { local, local, about("busted"), {
            "They arrested somebody down the road.", "What for?",
            "The officer said, where shall I start?", "I like a man who loves his work." } },
        { local, local, about("wasted"), {
            "St Aldric's put somebody back together yesterday.", "Entirely?",
            "They had one piece left over. They said it was not important.", "I would want to know which." } },
        { local, local, about("lost"), {
            "Five police cars, one man, and they lost him.", "How do you lose a man?",
            "He turned left on Third.", "Nobody can turn left on Third." } },
        { local, local, about("cars"), {
            "Somebody took Mr Novak's car.", "The brown one?",
            "He has been trying to have it stolen for years.", "Did he report it?",
            "He sent a thank you card to the whole street." } },
        { local, local, about("cab.done"), {
            "I had a cab driver who did not say one word.", "Was he ill?",
            "He got me there, opened the door and wished me luck.", "You should have kept him." } },
        { local, local, about("courier.done"), {
            "The courier ran up five floors, and he was not even angry.", "New?",
            "Must be. Give it a month." } },
        { local, local, about("race.done"), {
            "Did you hear the cars last night?", "I came out in my slippers.",
            "To complain?", "To complain. Then the blue one took the corner, and I stayed for the second lap." } },
        { local, local, about("trial.done"), {
            "Somebody drove to the bridge and back in under five minutes.", "Impossible.",
            "In the middle of the night.", "With whose permission?",
            "With nobody's. That is where the time went." } },
        { local, local, about("fish"), {
            "They are catching fish off the pier again.", "To eat?",
            "To show each other. Then they put them back.", "What do the fish say?",
            "They are getting to know the regulars." } },
        { any, any, about("event.0"), {
            "Is that the parade?", "That is the end of it. That is the man with the broom.",
            "People are clapping.", "He has been doing it for thirty years. He is the best part." } },
        { any, any, about("event.0"), {
            "Can you see anything?", "The back of a head.",
            "What is it doing?", "It is having a lovely time." } },
        { any, any, about("event.1"), {
            "What did you get at the fair?", "A sausage, a scarf, and somebody else's child.",
            "What?", "We gave him back. He did not want to go. He had won the sausage." } },
        { any, any, about("event.2"), {
            "They stopped me from walking down my own street.", "The film people?",
            "They said I did not look like somebody who lives there.", "And then?",
            "They gave me a hat. Now I do." } },
        { any, any, about("event.5"), {
            "Is everybody out of that house?", "Everybody, and a canary.",
            "What happened?", "He was frying fish.",
            "Is he all right?", "He is asking whether anybody saved the fish." } },
        { any, any, about("event.7"), {
            "Why do they run?", "To get to the end.",
            "But they start from there as well.", "Do not say that so loud. They have eight miles left." } },
        { any, any, about("event.8"), {
            "What do we want?", "Benches!",
            "When do we want them?", "Now! My feet are killing me!" } },
        { any, any, about("event.10"), {
            "Where do you watch the fireworks from?", "The roof.",
            "Is one allowed on the roof?", "One is not allowed to ask." } },
        { any, any, about("event.12"), {
            "Do you know them?", "Not at all.",
            "Then why are you crying?", "He tripped on her dress, and she laughed. They will be fine." } },
        { any, any, about("event.13"), {
            "It is so dark that you can see the stars.", "Which ones are they?",
            "The small ones.", "I thought that they would be bigger. For the fuss people make." } } };
    return all;
}

} // namespace pm
