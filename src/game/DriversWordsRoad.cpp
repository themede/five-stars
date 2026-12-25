// DriversWordsRoad.cpp - said among cars: at lights, in jams, at vans, to oneself.
// Anybody may say these; what only one kind says is in DriversWordsKinds.cpp.
#include "DriversWords.h"

namespace pm {
using O = DriverOn;
using namespace driverwho;

const std::vector<DriverSheet>& driverSheetsRoad() {
    static const std::vector<DriverSheet> s = {
    { O::Asleep, any, {
        "It's green!", "It won't get any greener!", "Green! The colour of grass! Go!", "Good morning up there!", "Which shade are you waiting for?", "Hello? Anybody at the wheel?",
        "That's the one at the bottom. Bottom means go!", "Today, please!", "We've all got one light, and you're wasting it!", "Off you go, sleeping beauty!", "Put the thing down and drive!",
        "It's not a painting, it's a traffic light!", "There goes our green.", "Four seconds of green, and you take three!" } },
    { O::Blocked, any, {
        "You can't leave that there!", "Is this a road or a car park?", "Some of us live on the other side of you!", "One minute, he says. It's always one minute.", "Two lanes, and one of them's yours, is it?",
        "Hazard lights don't make it a parking space!", "Move it or sell it!", "Oh, lovely. Right in the middle.", "Could you stop any wider?", "Who stops there? Who?", "I'm not angry. I'm just loud.",
        "Take your time! Take mine too!" } },
    { O::Jam, any, {
        "I could have walked. I could have crawled.", "That pigeon has overtaken me twice.", "Forty horses under the bonnet, and all of them asleep.", "We've moved a metre. I'll write home about it.",
        "Same lamp post. Hello again.", "The other lane. It's always the other lane.", "I left early. That was my mistake.", "By the time I'm there it'll be tomorrow, and I'm on time again.",
        "If everybody went at once, we'd all be gone.", "I know this shop window by heart now.", "Somewhere up there, one person is looking for a street.", "And this is the short cut.",
        "I'm going to grow old behind that bus.", "Nothing moves but the meter." } },
    { O::Sing, any, {
        "La la, all the way downtown ...", "Every light green. Nobody will believe me.", "Hm hm hmmm ...", "Now that's what I call a street.", "Window down, elbow out. There we are.", "Look at that. Like a Sunday in August.",
        "Da-dum, da-dum, and round we go ...", "This town likes me today." } },
    { O::LetIn, any, {
        "Go on, in you come.", "After you.", "One of you, one of us. Easy.", "Come on, there's room.", "Go, go, before I change my mind.", "You first. I'm in no hurry.", "Like a zip. See? Works.", "In you hop." } },
    { O::Thanks, any, {
        "Cheers!", "Thank you!", "Very kind!", "Thanks, boss!", "You're a gentleman!", "Much obliged!", "Ta!", "There are still people, then." } },
    { O::Siren, any, {
        "Where's it coming from? Left? Left.", "All right, all right, I'm going over.", "Somebody's having a worse day than me.", "Let him by. Let him by!", "Over to the side, everybody, come on.",
        "I hope it's nothing.", "Every time I hear that I check the oven in my head." } },
    { O::Gawp, any, {
        "Oh dear. Look at the door.", "Who hit whom?", "Is anybody hurt? No. No, they're shouting.", "That'll be dear.", "I bet he was on the phone.", "I'm not looking. I'm driving slowly.", "And on a Friday, too." } },
    { O::Lost, any, {
        "Fourteen, sixteen ... where's fifteen?", "It should be here. It was here last time.", "Is that a street or a yard?", "That sign was behind a tree. That's not my fault.", "They've turned the whole city round.",
        "One more. If it's not that one, I'll ask.", "Was that it? That was it.", "No name on it. Why is there no name on it?" } },
    { O::Stall, any, {
        "No. No, no, no. Not now.", "Come on, old thing.", "It's the clutch. It's always the clutch.", "One moment! One moment!", "It never does that.", "Sorry! Sorry, everybody!", "Start. Please start. Good car." } },
    { O::Parked, any, {
        "One minute!", "I'm gone before you've counted to ten!", "Lights are on, that makes it legal.", "Just a drop! Go round, go round!", "Where else? Show me where else.", "Two minutes, boss, two!" } },
    { O::Dozed, any, {
        "What? Oh. Green.", "Yes, yes, I saw it.", "I was thinking.", "All right! I'm going!", "How long has that been green?", "I had my eyes open. Mostly.", "Oops." } },
    { O::Shots, any, {
        "Was that a gun?", "Get down! Get down!", "Go, go, go!", "Drive! Why is nobody driving?", "I'm not here. I was never here.", "Oh no. Oh no, oh no.", "Reverse! There's no reverse, there's a van!",
        "That was no exhaust!" } },
    { O::GoneQuiet, any, {
        "Is it over?", "I think they've gone.", "Right. Hands on the wheel. Breathe.", "Is there a hole in the car? There's no hole in the car.", "I'm moving to the country." } },
    { O::Rain, any, {
        "Wipers one, wipers two, and I still see nothing.", "One drop, and they all forget how to drive.", "That's not a puddle, that's a lake.", "Mind that kerb. Where's the kerb?" } },
    { O::Other, any, {
        "Where were you looking?", "I was in my lane. This is my lane. You are in it.", "You had the whole street!", "Did you not see me? I'm two metres wide!", "That was red. Red as your bonnet!",
        "You came out of there like a cork!", "Don't touch it. Leave it as it is.", "I indicated!", "And who pays me for the afternoon?", "Look at that. Look at it. It was new!" } },
    { O::OtherBack, any, {
        "Me? You stood on the brake for nothing!", "You indicated! For six streets!", "Your lane? Have you got it in writing?", "It was yellow, and I'm not colour blind.", "New? There's moss on it!",
        "If you'd been going at all, I'd have missed you!", "You were on your telephone!", "I've driven for thirty years without a scratch!", "Fine. Call them. Call everybody.", "It's a bumper. It's there to be bumped!" } },
    };
    return s;
}

} // namespace pm
