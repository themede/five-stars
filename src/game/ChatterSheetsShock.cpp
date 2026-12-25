// ChatterSheetsShock.cpp - what people say when something happens to them or in front
// of them: shoulders, stares, guns, crashes, sirens. See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;

const std::vector<ChatSheet>& chatSheetsShock() {
    static const std::vector<ChatSheet> all = {
        // ---- a shoulder ----
        { ChatOn::Bump, any, {}, {
            "Whoa. Plenty of pavement, friend.",
            "Sorry! No, wait. You are sorry.",
            "That was my good shoulder.",
            "Is that how we say hello now?",
            "Careful, I bruise like a pear.",
            "And a lovely day to you, too.",
            "Eyes up, feet down. It is not hard.",
            "I was walking there. I had plans for it." } },
        { ChatOn::Bump, office, {}, {
            "Watch it, I have a presentation in here.",
            "Unbelievable. Eleven floors of that and now you.",
            "If this coffee had been full, we would be talking lawyers.",
            "Pencil me in next time." } },
        { ChatOn::Bump, tourist, {}, {
            "Oh! My first shove! Harold, somebody shoved me!",
            "Excuse me. Sorry. Is it always like this?",
            "They told us about this in the brochure.",
            "Pardon us, we stopped in the middle again." } },
        { ChatOn::Bump, oldLady, {}, {
            "Young man, or whatever you are, look where you are going.",
            "I have hips older than you. Mind them.",
            "In my day one was knocked over by gentlemen.",
            "Do that again and you will meet this handbag." } },
        { ChatOn::Bump, oldMan, {}, {
            "Easy. They do not make parts for me any more.",
            "I stood up to three landlords and you nearly had me.",
            "Slow down. It will all still be there, believe me." } },
        { ChatOn::Bump, student, {}, {
            "Ow. That was my whole laundry arm.",
            "No worries, I was asleep anyway.",
            "Hey! My model of the bridge is in here." } },
        { ChatOn::Bump, builder, {}, {
            "You just walked into a wall, pal. I am the wall.",
            "Hard hat area, sunshine.",
            "I have been hit by scaffolding with better manners." } },
        { ChatOn::Bump, nurse, {}, {
            "Fourteen hours on my feet, and now this one.",
            "Does that hurt? Good. I mean, breathe in.",
            "If you want to see me at work, there are easier ways." } },
        { ChatOn::Bump, hustler, {}, {
            "Hey, hey, the merchandise!",
            "You bump it, you bought it. No? Worth a try.",
            "Check your pockets, friend. I am checking mine." } },
        { ChatOn::Bump, cabby, {}, {
            "No signal, nothing! You drive like that too?",
            "Ten minutes out of the cab and I get rear-ended." } },
        { ChatOn::Bump, parent, {}, {
            "Mind the little one! Oh, she is with her father today.",
            "I have two of those at home. They say sorry." } },
        { ChatOn::Bump, artist, {}, {
            "You have bumped into my process.",
            "Do that again, but slower. There was something in it." } },
        { ChatOn::Bump, waiter, {}, {
            "Behind you! That is what one says. Behind you!",
            "I carry nine plates through worse than you." } },
        { ChatOn::Bump, courier, {}, {
            "This says fragile. So do I.",
            "Four minutes to get to Madison. You just had one of them." } },
        { ChatOn::Bump, doorman, {}, {
            "I hold doors for people like you. I may stop.",
            "Sir. Madam. Whatever that was." } },
        { ChatOn::BumpAgain, any, {}, {
            "Again? Do we know each other?",
            "All right, that one was on purpose.",
            "What are you, a turnstile?",
            "Once is the city. Twice is you.",
            "Shall I just lie down and save you the trouble?",
            "You collect these, or what?",
            "Somebody come and get their friend.",
            "I am going to stand over here. Please do not follow.",
            "Three more and I get a free coffee.",
            "Push me again and I will tell my sister. You do not want that." } },
        { ChatOn::BumpAgain, rough, {}, {
            "Put one more on me and see what the change looks like.",
            "You got a problem, or just bad brakes?",
            "Keep it up. I am between jobs and I have the time." } },

        // ---- looked at too long ----
        { ChatOn::Stare, any, {}, {
            "Can I help you with something?",
            "Do I have mustard on me?",
            "It is a hat. People wear them.",
            "Either we went to school together or you are being odd.",
            "Take a picture. It will not need feeding.",
            "I can feel that, you know.",
            "Whoever you think I am, he owes me money too.",
            "All right. You blink first." } },
        { ChatOn::Stare, office, {}, {
            "If this is about the third floor printer, it was not me.",
            "I have a staring contest with a screen all day. I win those." } },
        { ChatOn::Stare, tourist, {}, {
            "Hello! Are you a local? You look like one.",
            "He is looking at us, dear. Hold the map lower." } },
        { ChatOn::Stare, oldLady, {}, {
            "Did your mother not tell you about that?",
            "I was somebody to look at once. You are fifty years late.",
            "If you are after my seat, I am not even sitting." } },
        { ChatOn::Stare, oldMan, {}, {
            "Yes, all my own teeth. Next question.",
            "You looking for somebody, or just at them?" } },
        { ChatOn::Stare, hustler, {}, {
            "You are interested. I can tell. What do you need? I have watches.",
            "Police? You look like police. You stand like police." } },
        { ChatOn::Stare, artist, {}, {
            "Hold that expression. No. It is gone.",
            "I charge for sitting. You may stand." } },
        { ChatOn::Stare, builder, {}, {
            "What? It is a sandwich.",
            "They pay me to be looked at while I lean. Go on." } },
        { ChatOn::Stare, student, {}, {
            "Um. Hi? Were you in Statistics?",
            "Is there something behind me? There is something behind me." } },
        { ChatOn::Stare, doorman, {}, {
            "Nobody in this building is at home to you.",
            "I have been looked at by professionals." } },
        { ChatOn::Stare, nurse, {}, { "You are a bit pale. Do you eat?" } },
        { ChatOn::Stare, cabby, {}, { "I am on my break. Look at somebody else's roof light." } },

        // ---- somebody running past ----
        { ChatOn::Rush, any, {}, {
            "Where is the fire?",
            "There goes somebody with a train to miss.",
            "Run! It will leave without you all the same!",
            "Good knees. I had knees.",
            "That one took nothing of yours, right? Check.",
            "Is it a race? Nobody told me it was a race.",
            "Slow down, the pretzels are the same on every corner!",
            "Late or guilty. It is always one of the two." } },
        { ChatOn::Rush, old, {}, {
            "At that pace you will be my age by Thursday.",
            "I ran once. It was for a bus. We do not speak of it." } },
        { ChatOn::Rush, courier, {}, {
            "Lift your knees! And breathe on the left!",
            "Amateur. No bag." } },
        { ChatOn::Rush, tourist, {}, { "Should we be running? Everybody look round. Should we be running?" } },
        { ChatOn::Rush, cabby, {}, { "Eight dollars and you could have sat down!" } },
        { ChatOn::Rush, nurse, {}, { "I will be seeing that one again. On a trolley." } },
        { ChatOn::Rush, office, {}, { "That is me on Mondays." } },

        // ---- somebody in the way ----
        { ChatOn::Block, any, {}, {
            "Are we dancing, or may I pass?",
            "You make a good door, but a poor window.",
            "Left. My left. No, stay. I will do it.",
            "Some of us have somewhere to be.",
            "Standing on the right would be a start.",
            "Is this the end of the queue? Then move.",
            "Hello? Pedestrian traffic, one lane closed?",
            "I will wait. I have only got the one life." } },
        { ChatOn::Block, office, {}, {
            "Walk and look at the building. Both. At once. Others can.",
            "I bill by the quarter of an hour, you know." } },
        { ChatOn::Block, oldLady, {}, {
            "I am coming through, and I am not steering.",
            "Either move or give me your arm, dear." } },
        { ChatOn::Block, courier, {}, { "Beep. Beep. That was polite. The next one is not." } },
        { ChatOn::Block, parent, {}, { "Pushchair! Well, shopping. It has wheels and no brakes." } },
        { ChatOn::Block, waiter, {}, { "Hot plate, coming through! It works even without the plate." } },
        { ChatOn::Block, builder, {}, { "They will pour a pavement round you if you stand there long enough." } },
        { ChatOn::Block, cabby, {}, { "Green means go. It is a general rule." } },

        // ---- a gun in the hand ----
        { ChatOn::Gun, any, {}, {
            "Is that real? Do not tell me. I do not want to know.",
            "I am going to cross the street now. Nice and slow.",
            "Nope. No. Not today.",
            "That is a gun. Keep walking. Keep walking.",
            "Put that away before somebody writes about it.",
            "Oh no. Oh no no no.",
            "I saw nothing. I am looking at a wall.",
            "Everybody out of the way, please and thank you." } },
        { ChatOn::Gun, tourist, {}, {
            "Honey, is that part of a film?",
            "We are leaving. Leave the pretzel. We are leaving." } },
        { ChatOn::Gun, oldLady, {}, {
            "Put that thing down this minute, you will catch something.",
            "I shall be telling somebody about this. Several people." } },
        { ChatOn::Gun, old, {}, { "Seen bigger. Seen it end the same way, too." } },
        { ChatOn::Gun, hustler, {}, {
            "Hey, I do not even know you. Remember that. I do not know you.",
            "I can get you a price for that. Later. From far away." } },
        { ChatOn::Gun, builder, {}, { "Tools down, lads. We are going home early." } },
        { ChatOn::Gun, nurse, {}, { "I know what those do. I sweep up afterwards. Put it away." } },
        { ChatOn::Gun, doorman, {}, { "Not in front of my building. Not in front of any building." } },
        { ChatOn::Gun, student, {}, { "Okay. Okay okay okay. Backing up." } },
        { ChatOn::HandsUp, any, {}, {
            "Take it easy! Hands are up! Look at them!",
            "The wallet is on the left. Please do not judge the wallet.",
            "I have got a cat. Think about the cat.",
            "Do not shoot! I only just paid the rent!",
            "Whatever it is, you are right.",
            "Okay. I am a statue. I am not even here.",
            "Please. I have not even had lunch.",
            "Up, they are up, how far up do you want them?",
            "You can have the watch. It runs slow." } },
        { ChatOn::HandsUp, oldLady, {}, {
            "They do not go any higher, dear. Arthritis.",
            "I have a purse, a prayer book and half a roll. Choose." } },
        { ChatOn::HandsUp, office, {}, { "Take the briefcase! It is all lunch and one stapler!" } },
        { ChatOn::HandsUp, hustler, {}, { "Real gold, real gold, take them all! All right, it is not gold!" } },
        { ChatOn::HandsUp, tourist, {}, { "We are only here until Thursday!" } },
        { ChatOn::HandsUp, waiter, {}, { "It is on the house! All of it! Whatever you had!" } },

        // ---- shots ----
        { ChatOn::Shot, any, {}, {
            "Down! Everybody down!",
            "Run! Run, run, run!",
            "That was a gun!",
            "Get inside! Any door!",
            "Leave the bags!",
            "Oh God, somebody is shooting!",
            "Head down and go!",
            "Not here! Not on this street!",
            "Move! What are you all looking at?",
            "Behind the car! Get behind the car!",
            "Is anybody hit?",
            "This way, come on, this way!",
            "I knew it! I knew I should have taken the bus!",
            "Stay down, stay down, stay down!" } },
        { ChatOn::Shot, oldLady, {}, { "Saints above! At my age!" } },
        { ChatOn::Shot, builder | cabby, {}, { "That is no backfire! Go!" } },
        { ChatOn::Shot, nurse, {}, { "Anybody hurt? Shout if you are hurt!" } },
        { ChatOn::Shot, doorman, {}, { "In here! In the lobby, all of you, quick!" } },
        { ChatOn::Shot, parent, {}, { "Give me your hand! Do not look back!" } },
        { ChatOn::Shot, tourist, {}, { "Where is the hotel? Which way is the hotel?" } },
        { ChatOn::ShotFar, any, {}, {
            "Was that a car?",
            "Tell me that was a car.",
            "Fireworks. On a weekday. Sure.",
            "That came from over there. I am going over here.",
            "Hear that? Two streets off, I would say.",
            "Somebody dropped a skip. Please let it be a skip.",
            "I am going to walk a little faster now. No reason." } },
        { ChatOn::ShotFar, old, {}, { "That was no car. I know what that was." } },
        { ChatOn::ShotFar, builder, {}, { "Not one of ours. Ours go on for longer." } },
        { ChatOn::Safe, any, {}, {
            "Is it over? Somebody tell me it is over.",
            "My heart. Feel that. No, do not feel that.",
            "I am moving. I am moving to a farm.",
            "Has it stopped? I think it has stopped.",
            "I left my hat back there. It can stay there.",
            "Legs. Nice work, legs.",
            "Everyone all right? I am all right. I think I am all right.",
            "I lay down in something. I am not going to look.",
            "Ten years in this city and I still duck the wrong way.",
            "Nobody is going to believe why I am late." } },
        { ChatOn::Safe, oldLady, {}, { "Well! I have not run like that since the sales." } },
        { ChatOn::Safe, office, {}, { "I am putting this down as overtime." } },
        { ChatOn::Safe, student, {}, { "That has to count for an extension. It has to." } },

        // ---- fists ----
        { ChatOn::Fist, any, {}, {
            "Break it up! There are children about! Somewhere!",
            "Oh, that is going to be blue in the morning.",
            "Hey! That is enough! Leave it!",
            "Somebody stop them. Not me. Somebody.",
            "Five dollars on the angry one.",
            "Is it about parking? It is always about parking.",
            "Use your words, you animals!",
            "That is a good coat you are ruining!" } },
        { ChatOn::Fist, oldLady, {}, {
            "Shame on the pair of you! In the street!",
            "I taught third grade. Do not make me come over there." } },
        { ChatOn::Fist, oldMan, {}, { "Keep the left up! The left! Nobody teaches them anything." } },
        { ChatOn::Fist, nurse, {}, { "Mind the hands! There are twenty-seven bones in there!" } },
        { ChatOn::Fist, builder, {}, { "Thumb outside the fist, genius!" } },
        { ChatOn::Fist, hustler, {}, { "Three to one on the big one! Who is in? Quick, who is in?" } },
        { ChatOn::Fist, tourist, {}, { "Do we clap? I feel that we should not clap." } },
        { ChatOn::Fist, student, {}, { "Fight. Actual fight. Okay, filming." } },
        { ChatOn::Fist, cabby, {}, { "And they say drivers are the rude ones." } },

        // ---- a crash ----
        { ChatOn::Crash, any, {}, {
            "Oh! Oh, that is a write-off.",
            "Is anybody hurt in there?",
            "He came out of nowhere. They both came out of nowhere.",
            "That noise. I felt that in my teeth.",
            "Stand back, it is dripping something.",
            "Well, there goes the crosstown for today.",
            "Everybody saw that, yes? I saw nothing. You saw it.",
            "Sit still, do not move your neck!",
            "Look at that bonnet. Like a paper bag.",
            "And I was going to cross right there." } },
        { ChatOn::Crash, cabby, {}, {
            "Private car. I would put my licence on it. Private car.",
            "Did he look? He did not look. They never look." } },
        { ChatOn::Crash, builder, {}, { "I could knock that out with a mallet. A big mallet. And a week." } },
        { ChatOn::Crash, nurse, {}, { "Let me through, please. I do this all day." } },
        { ChatOn::Crash, oldMan, {}, { "They had proper bumpers when I drove. You bounced." } },
        { ChatOn::Crash, oldLady, {}, { "This corner. I have written letters about this corner." } },
        { ChatOn::Crash, hustler, {}, { "Anybody need a lawyer? My cousin has a card. I have his card." } },
        { ChatOn::Crash, tourist, {}, { "That was not our rental. Harold? Tell me that was not our rental." } },
        { ChatOn::Crash, artist, {}, { "Horrible. Horrible. The colour of that glass, though." } },
        { ChatOn::Crash, courier, {}, { "See, that is why I keep to the pavement." } },
        { ChatOn::CrashFar, any, {}, {
            "That was somebody's no-claims bonus.",
            "Hear it? Glass. Always the glass last.",
            "Another one. They should put a light there. Is there a light there?",
            "You do not hear brakes any more. Only the end.",
            "Someone is having a worse day than me." } },
        { ChatOn::Driver, any, {}, {
            "Who taught you to drive, the sea?",
            "It has got brakes! They are the middle one!",
            "The road is the grey bit!",
            "Hand in your licence! If you have got one!",
            "Nice going! Want to try for the church as well?",
            "Look with your eyes, not with your bumper!" } },
        { ChatOn::Driver, cabby, {}, { "Twenty-two years without a scratch, and then there is you!" } },
        { ChatOn::Driver, oldLady, {}, { "I have your number! I have written it down! Twice!" } },

        // ---- on the pavement, with wheels ----
        { ChatOn::PavementCar, any, {}, {
            "This is a pavement! For feet!",
            "A car! On the pavement! Jump!",
            "Are you out of your mind?",
            "I live here! On the walking part!",
            "You missed me by a sandwich!",
            "Get back in the road, you lunatic!",
            "The one place! The one place we have left!",
            "That was my foot! Nearly! That was nearly my foot!" } },
        { ChatOn::PavementCar, oldLady, {}, { "I shall be hit by a car when I am ready!" } },
        { ChatOn::PavementCar, builder, {}, { "They are called kerbs! We put them there for you!" } },
        { ChatOn::PavementCar, doorman, {}, { "Deliveries round the back! Round the BACK!" } },
        { ChatOn::PavementCar, courier, {}, { "Finally somebody worse than the bicycles!" } },
        { ChatOn::PavementCar, tourist, {}, { "Which side do they drive on here? BOTH?" } },

        // ---- sirens, horns ----
        { ChatOn::Siren, any, {}, {
            "Somebody is having their worst day.",
            "What? I cannot hear you. I said, I cannot hear you.",
            "They always come through here. Always when I am on the telephone.",
            "Let them by, let them by!",
            "I sleep through those now. It is the birds that wake me.",
            "Hope it is only a cat up something.",
            "Third one since breakfast.",
            "Nobody moves over any more. Look at them. Nobody." } },
        { ChatOn::Siren, old, {}, { "They used to have bells. You could talk over a bell." } },
        { ChatOn::Siren, nurse, {}, { "That is one of ours. No, I am off. I am off. Keep walking." } },
        { ChatOn::Siren, hustler, {}, { "Not for me. It is not for me. Is it for me?" } },
        { ChatOn::Siren, tourist, {}, { "Listen! Just like on the television!" } },
        { ChatOn::Siren, parent, {}, { "Yes, darling, nee-naw. Every time, nee-naw." } },
        { ChatOn::Horn, any, {}, {
            "Yes, that will help. Everybody drive through each other.",
            "Honk again, I think the light heard you.",
            "Oh, be quiet, we all want to go home.",
            "There is a fine for that. There is a sign about the fine.",
            "Somebody ought to give that man a trumpet.",
            "He is not even first in the queue!" } },
        { ChatOn::Horn, cabby, {}, { "You do not lean on it. You tap it, like a friend." } },
        { ChatOn::Horn, artist, {}, { "B flat. Every one of them. You could write for that." } },
        { ChatOn::Horn, oldLady, {}, { "Same to you, dear!" } },
        { ChatOn::Horn, doorman, {}, { "Whatever he is late for, it has started." } },

        // ---- the first drops ----
        { ChatOn::Rain, any, {}, {
            "Was that a drop? That was a drop.",
            "Wonderful. I washed the windows this morning.",
            "And who left the umbrella at home? Me. Again.",
            "Here it comes. Under something, quick.",
            "They said dry until evening. Who are they, anyway?",
            "Not on the hair. Anything but the hair.",
            "Right. Newspaper on the head it is.",
            "I just want to say that my knee told me so.",
            "At least it will wash the street." } },
        { ChatOn::Rain, tourist, {}, { "Get the ponchos! The ponchos, Harold! They cost nine dollars!" } },
        { ChatOn::Rain, hustler, {}, {
            "Umbrellas! Five dollars! Now it is raining, six!",
            "I love this. A drop falls, and I am a businessman." } },
        { ChatOn::Rain, builder, {}, { "Cannot pour in this, lads. What a shame. Cards?" } },
        { ChatOn::Rain, artist, {}, { "At last. Now the street has a second half." } },
        { ChatOn::Rain, courier, {}, { "Wet socks by {time}. That is a record." } },
        { ChatOn::Rain, parent, {}, { "No, we are not jumping in it. All right. One." } },
        { ChatOn::Rain, cabby, {}, { "One minute of rain, and nobody can walk any more. Back to the cab." } },

        // ---- somebody lies there ----
        { ChatOn::Down, any, {}, {
            "Give them some air! Stand back a bit!",
            "Breathing? Yes. I think. Yes.",
            "Somebody put a coat under the head.",
            "Did anybody see what happened?",
            "Hello? Can you hear me? How many fingers?",
            "Poor soul. In the middle of the pavement, too.",
            "Do not pull. You are not supposed to pull.",
            "Everybody is looking and nobody is kneeling down." } },
        { ChatOn::Down, nurse, {}, { "Out of the way. I am a nurse. You with the hat, call it in." } },
        { ChatOn::Down, oldMan, {}, { "Get up slowly, that is the trick. First one knee. Then rest a year." } },
        { ChatOn::Down, tourist, {}, { "Is there a number here? What is the number here?" } },
        { ChatOn::Down, student, {}, { "I did a first aid course. I did half a first aid course." } },
        { ChatOn::HelpUp, any, {}, {
            "Here, take my hand. Slowly.",
            "Up you come. There we are.",
            "Steady. The street is not going anywhere.",
            "Anything broken? No? Then lean on me.",
            "Sit a minute first. Nobody is timing you.",
            "That was some fall. Can you feel your toes?",
            "I have got you. Mind the kerb.",
            "It happens to all of us. It happened to me on Tuesday." } },
        { ChatOn::HelpUp, nurse, {}, { "Follow my finger. Good. Now follow my advice, and sit down." } },
        { ChatOn::HelpUp, oldLady, {}, { "Come along, dear. I have a sweet somewhere. Take the sweet." } },
        { ChatOn::HelpUp, builder, {}, { "One, two, hup. You weigh nothing. You should eat." } },
        { ChatOn::Ambulance, any, {}, {
            "Yes, an ambulance please. {here}. As quick as you can.",
            "Somebody is hurt. No, nobody I know. {here}.",
            "On the ground, yes. Breathing, yes. {here}, send somebody.",
            "Hello, it is an accident. Where am I? {here}, I think.",
            "Of course I will stay here. Just hurry, will you? {here}!" } },

        // ---- music in the street ----
        { ChatOn::Music, any, {}, {
            "Oh, I know this one. I know it. What is it?",
            "That is good. Why is that out here?",
            "Two minutes. I can be two minutes late.",
            "My feet are doing it by themselves.",
            "That is worth a dollar. Who has got a dollar?",
            "Somebody ought to close the traffic for this.",
            "First nice thing I have heard all week.",
            "They played that at my cousin's wedding. The tune lasted longer." } },
        { ChatOn::Music, old, {}, { "We danced to this. The floor had a hole in it. We danced round the hole." } },
        { ChatOn::Music, artist, {}, { "Hear how it comes in late? That is the whole secret of it." } },
        { ChatOn::Music, tourist, {}, { "Get the hat in the picture. With the coins. Get the hat!" } },
        { ChatOn::Music, office, {}, { "I played the clarinet, you know. Before all this." } },

        // ---- a face from the front page ----
        { ChatOn::Famous, any, {}, {
            "Is that who I think it is?",
            "Do not look now. All right, look now.",
            "You are the one from the Lantern!",
            "Shorter than in the paper, I would say.",
            "Nobody at home will believe this. Say something for them.",
            "I cannot remember the name. I know the face. What is the name?",
            "I have read about you. Twice, because I was on the train.",
            "Good for you, friend. Good for you." } },
        { ChatOn::Famous, oldLady, {}, { "I cut you out and put you on the icebox. Next to my nephew." } },
        { ChatOn::Famous, tourist, {}, { "We do not know who you are, but everybody is looking. May we?" } },
        { ChatOn::Famous, student, {}, { "Could you sign my arm? I have no paper. I am a student." } },
        { ChatOn::Famous, hustler, {}, { "Sign ten of these, we split it. Fine. Sign one." } },
        { ChatOn::Famous, cabby, {}, { "You rode in my cab once. Or somebody with your coat did." } },
        { ChatOn::Famous, waiter, {}, { "Come in some time. We name a sandwich after anybody." } },
        { ChatOn::Famous, doorman, {}, { "I never forget a face. I do not say so, but I never forget one." } },

        // ---- police about, and the player wanted ----
        { ChatOn::Police, any, {}, {
            "They are looking for somebody. I can always tell.",
            "Everybody look innocent.",
            "Whatever it is, I was at my mother's.",
            "Which way did they go? I do not know which way. Do not ask me.",
            "When three of them get out of one car, something is going on.",
            "That one over there. Is that not the one they want?" } },
        { ChatOn::Police, oldLady, {}, { "Officer! Officer! That one! With the shoes!" } },
        { ChatOn::Police, hustler, {}, { "I am packing up. This is me, packing up. Good evening." } },
        { ChatOn::Police, tourist, {}, { "How exciting. How awful. How exciting." } },
        { ChatOn::Police, doorman, {}, { "I saw a coat, a hat and a hurry. That is what I will tell them." } },

        // ---- behind the telephone ----
        { ChatOn::Film, any, {}, {
            "Are you getting this? I am getting this.",
            "Wait, it is the wrong way round. That is my face.",
            "My brother is never going to believe it.",
            "Hold still, everybody! No? Fine.",
            "Out of the way, I cannot see the bad part.",
            "Eleven seconds. That is all my telephone has room for." } },
        { ChatOn::Film, student, {}, {
            "This is going straight to my flatmates.",
            "Nine per cent battery. Come on. Do something." } },
        { ChatOn::Film, tourist, {}, { "This one goes between the cathedral and the big sandwich." } },
        { ChatOn::Film, hustler, {}, { "The Lantern pays twenty for a good one. Lean a bit to the left!" } },
        { ChatOn::Film, artist, {}, { "The light is terrible. The light is perfect." } },
        { ChatOn::CallPolice, any, {}, {
            "Police? Yes. {here}. Come quickly.",
            "Hello, somebody is going mad here. {here}. Yes, now.",
            "I want to report a, what do you call it, a lunatic. {here}.",
            "Hold? No, I will not hold! {here}!",
            "I can see it from here. No, I am not going any closer. {here}.",
            "It is {here}. I am whispering because I am behind a postbox.",
            "Tall. No, medium. With a face. Just send somebody to {here}!",
            "Send a car to {here}. Send two. They can share." } },
        { ChatOn::CallPolice, oldLady, {}, { "Sergeant Banks? It is me again, dear. {here}. This time it is real." } },
        { ChatOn::CallPolice, office, {}, { "I would like to escalate something. {here}. Yes. Quite urgently." } },
        { ChatOn::HangUp, any, {}, {
            "Nobody! I was talking to nobody! Wrong number!",
            "I am putting it down. Look. It is down.",
            "It was my mother! She rings at bad times!",
            "I never even got to the street name, I swear." } } };
    return all;
}

} // namespace pm
