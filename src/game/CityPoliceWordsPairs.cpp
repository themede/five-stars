// Two who walk a beat together, wait in an ambulance, ride round a pond. See CityPoliceWords.h.
#include "CityPoliceWords.h"

namespace pm {
using namespace policetemper;
namespace w = policewhen;

void policeWordsPairs(std::vector<PoliceChat>& all) {
    const std::vector<PoliceChat> chats = {
        { any, any, w::any, { "Did you eat?", "I had half a bagel.", "Which half?", "The hole, mostly." } },
        { any, any, w::any, { "My daughter wants to join up.", "What did you say?", "I said finish school first.", "She's six, no?", "It's never too early to say it." } },
        { any, tired, w::any, { "You look terrible.", "The baby doesn't sleep.", "At all?", "He sleeps now. That's the joke. He sleeps now." } },
        { funny, any, w::any, { "Guess how many steps so far.", "I don't want to know.", "Eleven thousand.", "I said I don't want to know." } },
        { funny, strict, w::any, { "If a man steals a clock, is he doing time?", "No.", "Because he's got the...", "I said no." } },
        { funny, keen, w::any, { "The captain wants to see you.", "What? Why? What did I do?", "Nothing. I just like your face when I say it." } },
        { keen, dry, w::any, { "Do you ever get nervous?", "No.", "Never?", "Once. They were giving out awards." } },
        { keen, any, w::any, { "I learned the whole code by heart.", "All of it?", "All but section nine.", "What's section nine?", "That's the thing, I don't know!" } },
        { keen, tired, w::any, { "I love mornings on the job!", "It's not morning.", "It's morning somewhere!", "Then go there." } },
        { keen, strict, w::any, { "Was that jaywalking?", "Yes.", "Should I...", "She's ninety. Let her get across first." } },
        { kind, any, w::any, { "Mrs. Ferro's shop is shut again.", "Is she ill?", "I'll knock on the way back. Take her some soup.", "You're not a policeman, you're a nephew." } },
        { kind, dry, w::any, { "That boy we picked up in March? He's got a job. Bakery.", "How do you know?", "I buy bread there.", "Every day?", "Every day." } },
        { kind, tired, w::any, { "Take my gloves.", "What about you?", "I've got pockets.", "You're a good man. It's annoying." } },
        { kind, keen, w::any, { "First week's the worst. It gets better.", "When?", "Around year four." } },
        { tired, tired, w::any, { "What day is it?", "Don't.", "I just want to know.", "It's not Friday. That's all you need." } },
        { tired, any, w::any, { "My feet hurt.", "Change your shoes.", "These are the changed ones." } },
        { tired, funny, w::any, { "Wake me when something happens.", "You're standing up.", "I've learned to." } },
        { strict, any, w::any, { "Your cap's crooked.", "It's how my head is.", "Then straighten your head." } },
        { strict, tired, w::any, { "We're four minutes behind.", "Behind who?", "Behind the schedule.", "The schedule doesn't have my knees." } },
        { strict, kind, w::any, { "You let that man off again.", "He was sorry.", "They're all sorry.", "He was sorry in a nice way." } },
        { dry, any, w::any, { "Twenty-two years.", "And?", "They still haven't fixed that lamp." } },
        { dry, keen, w::any, { "See that corner? In my first year a man sold me that corner.", "Sold you?", "I was twenty-three. I paid ten dollars down." } },
        { dry, funny, w::any, { "You ever think of retiring?", "Every day until lunch.", "And after lunch?", "After lunch I'm asleep." } },
        { dry, dry, w::any, { "Quiet.", "Don't say it.", "I only said...", "Now something's going to happen. Thank you." } },
        { any, any, w::any, { "The new captain talks a lot.", "What about?", "Listening." } },
        { any, any, w::any, { "They're cutting the overtime.", "Again?", "They cut the man who announced it, too." } },
        { any, any, w::any, { "You see the game?", "I heard it. Through the wall.", "Then you know we lost.", "I know my neighbour can sing when he's sad." } },
        { any, any, w::any, { "That coffee place changed owners.", "Is it better?", "It's four dollars.", "So it's the same, but further away." } },
        { any, funny, w::any, { "Somebody stole the soap from the locker room.", "Any suspects?", "Whoever smells good.", "Then we're all innocent." } },
        { any, any, w::any, { "Is that man selling watches?", "He's selling time.", "Let's go and have a look at his time." } },
        { any, kind, w::any, { "I got a letter from that lady with the dog.", "The one that bit you?", "The dog's sorry. She enclosed a paw print." } },
        { any, any, w::any, { "What would you do if you won the lottery?", "Same job.", "Really?", "Two days a week. With a chair." } },
        { any, dry, w::any, { "My mother-in-law's visiting.", "For how long?", "She brought curtains." } },
        { any, any, w::any, { "Wasn't there a cinema here?", "There was a cinema, then a bank, then a gym.", "And now?", "Now it's a place where you pay to be quiet." } },
        { any, any, w::day, { "Nice out.", "It'll bring them out.", "Who?", "Everybody. The nice ones too." } },
        { any, any, w::day, { "School's out in ten minutes.", "Then let's be at the crossing in nine." } },
        { any, tired, w::day, { "Sun's in my eyes.", "Turn round.", "Then I'd be walking backwards.", "Nobody would notice." } },
        { funny, any, w::day, { "That pigeon's following us.", "It is not.", "Same one since Tenth Street. I know the limp." } },
        { any, any, w::night, { "I like it at night.", "Why?", "You can hear the lights change." } },
        { any, any, w::night, { "Who's that in the doorway?", "Shadow.", "Shadows don't smoke.", "Then let's say good evening to it." } },
        { any, tired, w::night, { "Four hours to go.", "Four hours, eleven minutes.", "You count the minutes?", "The minutes count me." } },
        { keen, any, w::night, { "Did you hear that?", "Garbage lid.", "And that?", "The cat that did the garbage lid." } },
        { kind, any, w::night, { "Lights still on at the hospital.", "Always are.", "I like that. Somebody up, besides us." } },
        { dry, any, w::night, { "Every window's a story.", "You think so?", "No. Mostly it's television." } },
        { any, any, w::wet, { "It's coming down.", "It's been coming down since I joined." } },
        { any, tired, w::wet, { "Where's your raincoat?", "On my brother.", "Where's your brother?", "Dry." } },
        { funny, any, w::wet, { "They say rain's good for the skin.", "Who says?", "Frogs." } },
        { any, any, w::wet, { "No crime in this weather.", "They're waiting under awnings. Look at them.", "Those are shoppers.", "That's what I said." } },
        { any, any, w::cold, { "Can you feel your ears?", "Which ones?" } },
        { any, any, w::cold, { "My cocoa froze.", "You brought cocoa?", "I brought hope. It froze." } },
        { kind, any, w::cold, { "Let's go by the shelter. See if they've room.", "It isn't on our beat.", "It's on our way.", "It is not on our way.", "It is now." } },
        // ---- in the park, up on a horse -------------------------------------------------------------------
        { any, any, w::riders, { "He's eating the hedge again.", "Let him. It's a city hedge.", "We're the city.", "Then it's our hedge." } },
        { any, any, w::riders, { "Yours is slower.", "Mine's thinking.", "About what?", "The bucket." } },
        { funny, any, w::riders, { "That child asked if I'm a cowboy.", "What did you say?", "I said I'm in cattle management." } },
        { kind, any, w::riders, { "She's seventeen next month.", "The horse?", "We're having a cake. Carrots, mostly." } },
        { any, tired, w::riders, { "Best view in the department.", "Best view, worst chair." } },
        { any, any, w::riders, { "See that fellow by the pond?", "Feeding the ducks.", "He's feeding them pretzels. Salted.", "I'll talk to him." } },
        { strict, any, w::riders, { "Sit up straight.", "The horse doesn't mind.", "The public does." } },
        { dry, any, w::riders, { "They wanted to give us bicycles.", "What stopped them?", "The horses read the memo and ate it." } },
        // ---- medics, waiting ---------------------------------------------------------------------------------
        { any, any, w::medics, { "Pass me the tape.", "Which tape?", "The tape that sticks.", "We haven't got that one." } },
        { any, tired, w::medics, { "How long since you slept?", "What's the date?", "You're not driving." } },
        { funny, any, w::medics, { "He asked if he'd play the violin again.", "What did you say?", "I asked if he'd played it before." } },
        { kind, any, w::medics, { "That old man from Tuesday sent chocolates.", "Did you save me one?", "I saved you the box. It's a nice box." } },
        { any, any, w::medics, { "Everything back in the bag?", "Everything but the scissors.", "Where are the scissors?", "In somebody's trousers. Going to Harbor Hill." } },
        // ---- firemen, with a hydrant between them ------------------------------------------------------------------
        { any, any, w::firemen, { "Whose turn to cook?", "Yours.", "I cooked yesterday.", "And that's why the alarm went." } },
        { any, funny, w::firemen, { "The pole's got a squeak.", "Which end?", "Me." } },
        { any, any, w::firemen, { "This one's from nineteen thirty-one.", "Older than the chief.", "In better shape, too." } },
        { dry, any, w::firemen, { "Did you check the valve?", "Twice.", "Check it like it's your own street burning.", "Three times, then." } },
        { kind, keen, w::firemen, { "Nervous about tonight?", "A little.", "Good. The ones who aren't forget their gloves." } } };
    all.insert(all.end(), chats.begin(), chats.end());
}

} // namespace pm
