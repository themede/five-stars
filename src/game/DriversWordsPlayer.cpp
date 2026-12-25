// DriversWordsPlayer.cpp - said to the player: in the way, in front, in the door of the car;
// and what is said standing in the road with a dent between the two of them.
#include "DriversWords.h"

namespace pm {
using O = DriverOn;
using namespace driverwho;

const std::vector<DriverSheet>& driverSheetsPlayer() {
    static const std::vector<DriverSheet> s = {
    { O::Wave, any, {
        "Go on, cross!", "After you!", "Over you go, I'm waiting.", "It's all yours!", "Come on, before somebody honks.", "You first, I've got brakes.", "Go ahead, dear.", "Quick, while they're all standing!" } },
    { O::InWay, any, {
        "Mind your back, please!", "Are you crossing or are you thinking?", "There's a pavement for that!", "Excuse me! Car here!", "You're standing in a street!", "Hello! Down here! Behind the wheel!",
        "Left or right, I don't mind which!", "Would you mind? I live over there.", "Have you lost something?", "It's for driving, this bit!" } },
    { O::InWayAgain, mild, {
        "I'll wait. I'm waiting. This is me, waiting.", "I don't want to press you, but there's a queue.", "Shall I turn the engine off?", "If it's about me, I'm sorry.", "You've chosen a funny place for it." } },
    { O::InWayAgain, loud, {
        "Still there? Still there.", "I can do this all day. No, I can't.", "What is this, a protest?", "Is there a statue going up? Is it you?", "I'm counting to three. I'm at two!", "I've got people waiting! You've got nothing!",
        "Move! There's a whole city beside you!", "Do you want an autograph or a tow?", "All right, whose friend is this?" } },
    { O::Slow, any, {
        "The pedal's on the right!", "Are you driving it or walking it?", "Is something broken, or is that you?", "Thirty! Thirty is allowed!", "I've seen hearses go faster!", "Pull over if you want to look at the shops!",
        "Second gear! Try it!", "A nice car. Does it go?" } },
    { O::Cut, mild, {
        "Oh! Hello. There you are.", "That was tight. That was very tight.", "He's in a hurry, poor man.", "Goodness. Was there room? There was room." } },
    { O::Cut, loud, {
        "Oh, come in, make yourself at home!", "Did you buy that lane?", "Where did you learn that? At a fairground?", "I have brakes! Lucky you!", "Mirrors! Two on the outside, one on the inside!",
        "That was my bumper you nearly took home!", "Who gave you a key?", "Don't thank me! Oh, you didn't." } },
    { O::NearMiss, any, {
        "Are you mad?", "You nearly wore my headlamps!", "Look! Then walk! In that order!", "I've got children!", "My heart! You've stopped my heart!", "Do you want to die on a weekday?", "Eyes! In your head! Use them!",
        "One metre. That was one metre." } },
    { O::Bumped, any, {
        "Hey! That's attached to me!", "Did you just ... you did!", "Oi! Mind the paint!", "That's a bumper, not a doorbell!", "I'm sitting in here, you know!", "What was that for?", "Easy! Easy!", "I felt that!" } },
    { O::BumpedHard, any, {
        "My neck!", "My car! Look at my car!", "Are you blind?", "You could have killed somebody!", "Stop! Stay there! Don't you move!", "That's going to cost you!", "Where did you come from?",
        "What have you done? What have you done?" } },
    { O::HitHim, any, {
        "Oh God. Are you all right?", "I didn't see you!", "Don't move! No, do move! Can you move?", "I'm so sorry!", "You came out of nowhere!", "It was the sun!", "Say something! Anything!" } },
    { O::ToHisFace, any, {
        "Right. I'm out. Now what?", "Can you hear me now?", "What are you doing? No, really. What is it you're doing?", "Is this your road? Did you buy it?", "You move, I drive, we're both happy. Yes?",
        "There are eleven people behind me!", "I'm going to stand next to you, shall I? See how you like it.", "I could be home by now. I could be eating.", "Give me one reason. A short one.", "You've got feet! There! Two of them!" } },
    { O::Concern, any, {
        "Are you all right?", "Is something the matter? You're standing in the road.", "Can I ring somebody for you?", "Come on, let's get you to the side.", "Have you hurt yourself?", "Do you know where you are?",
        "There's a bench over there. It's better for sitting than this is for standing.", "It's none of my business, but there are cars." } },
    { O::MyCar, any, {
        "Oh no. Oh, look at that.", "It was perfect this morning.", "That's not polish, that's metal.", "Eleven years without a scratch.", "You can put a hand in it.", "How do I explain this at home?",
        "It still shuts. It doesn't, no.", "That's the third one this year." } },
    { O::Argue, mild, {
        "Well, there it is. We'd better talk about it.", "I'm not going to shout. But look at it.", "Did you not see me at all?", "It was a nice day until about a minute ago.", "Somebody has to pay for it, and I'd rather it wasn't me.",
        "I only wanted to get home.", "Can you just say you're sorry? It would help.", "What were you looking at? I'd like to know, I'm curious.", "It's not the money. It's a bit the money." } },
    { O::Argue, loud, {
        "Do you see that? Do you see it?", "I was standing still! How do you hit something that stands still?", "Who's going to pay for this?", "I want to hear one word. It begins with S.",
        "Don't tell me it was the brakes.", "Have you even got a licence?", "That's a whole door! Do you know what a door costs?", "I've got to be somewhere, and look at me, I'm here!",
        "You drive like you're alone in the world!", "I'm not shouting! This is my voice!", "You looked right at me!", "And don't laugh. Are you laughing?" } },
    { O::Sorry, any, {
        "I'm sorry. I'm really sorry. Is it bad?", "It was my fault. I looked away for a second.", "Let me give you something for it.", "Are you hurt? Sit down, if you like.", "Please, we don't need anybody for this, do we?",
        "I've never done that before. Not to a person.", "I'll pay. Of course I'll pay.", "Tell me your arm bends like that anyway." } },
    { O::Papers, any, {
        "Right. Name, number, and the name of whoever insures you.", "Have you got a pen that writes?", "I'll put: it was him.", "One copy for you, one for me. Press harder.", "Is that a one or a seven?",
        "Good. Now we're both unhappy, but in writing.", "Sign there. And there. And we never meet again." } },
    { O::PaidWell, any, {
        "Fine. That's fair. More or less.", "All right. Forget it.", "Pleasure doing business. No, it wasn't.", "Well. That's decent of you.", "I'll tell them it was a trolley.", "Good. Mind how you go. Really, mind.",
        "Done. And look in the mirror next time." } },
    { O::Refused, mild, {
        "Oh. I see. That's how it is.", "I had hoped you were somebody else.", "Then I'll have to write it down. I hate writing it down.", "You know that's not true. You do know it.", "All right. I'm not going to fight. I'm going to remember." } },
    { O::Refused, loud, {
        "My fault? MY fault?", "Oh, you're one of those.", "Then we'll do it the long way.", "I've got your number. It's on the back of your car!", "You'll hear from me!", "Right. Smile for the picture.",
        "Unbelievable. Did anybody see that? You, did you see that?" } },
    { O::Tail, any, {
        "Pull over!", "I'm still here!", "Stop the car!", "You think I've got nowhere to be? I haven't!", "I see you! I see you in there!", "Look in your mirror! That's me!", "Round every corner, my friend!" } },
    { O::DriveOff, any, {
        "Well, that's my day.", "It drives. That's something.", "Never mind. Never mind. It's only a car.", "Now I'm late as well.", "I need a coffee.", "And nobody hurt. That's the main thing." } },
    { O::CallLaw, any, {
        "Yes, hello, I'd like to report an idiot.", "There's been an accident. No, I'm fine, he isn't, he's rude.", "Yes, he's still here. He's looking at me.", "I need somebody with a notebook.",
        "Corner of ... I don't know, there's a hydrant.", "He refuses. Yes. Refuses.", "I'll wait. I've nothing else to do, thanks to him." } },
    { O::KnowsHim, any, {
        "It's him. The one with the bumper.", "Lock the doors, that's that fellow.", "I know that face. I know it from my door.", "They talk about you at the rank, you know." } },
    };
    return s;
}

} // namespace pm
