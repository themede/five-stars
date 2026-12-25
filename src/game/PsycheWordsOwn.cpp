// PsycheWordsOwn.cpp - with nothing the matter: to the watch, to a pigeon, to a shop window.
#include "PsycheWords.h"

namespace pm {
using W = PsyWhat;
using A = PsyAct;
using K = PsyKind;
using namespace psywho;

const std::vector<PsySheet>& psySheetsOwn() {
    static const std::vector<PsySheet> s = {
    { 0, A::CheckTime, 0, any, { "Is that the time?", "Late. Late, late, late.", "Ten minutes. I can do it in ten minutes.", "It can't be that late already.", "They'll have started without me.", "If I skip the coffee, I'm on time.", "Where does it go?" } },
    { 0, A::CheckTime, 0, bit(K::Rusher), { "Six minutes. Four, if I don't breathe.", "Move the ten o'clock to eleven. Move eleven to never.", "I'm not late. The others are early.", "If the lights are kind. They're never kind." } },
    { 0, A::CheckTime, 0, bit(K::Weary), { "Three more hours. Three.", "It said that an hour ago." } },
    { 0, A::CheckTime, 0, bit(K::Lonely), { "Only two. It's always only two.", "Four hours till the programme." } },
    { 0, A::LookUp, 0, any, { "I never noticed that up there.", "Somebody lives behind that window.", "Who puts a face on a roof?", "Look at that sky.", "There's a tree up there. On the roof!" } },
    { 0, A::LookUp, 0, bit(K::WideEyed), { "It just keeps going up!", "How do they wash the windows?", "Forty-one, forty-two... I lost count again.", "At home that would be a mountain.", "My neck hurts. I don't care.", "Do people really live up there? All the time?" } },
    { 0, A::LookUp, 0, bit(K::Poet, K::Dreamer), { "The sky, cut in strips.", "All those windows, and in each one a kettle.", "That cloud's in the wrong street.", "The light only comes down here at noon, to look at us." } },
    { 0, A::LookUp, 0, bit(K::Sleuth), { "Third floor, second window. That curtain moved.", "Lights on at noon. Why lights on at noon?" } },
    { 0, A::LookUp, 0, kids, { "I can see a bird! It's as big as a dog!", "If I spat from up there, would it be rain?" } },
    { 0, A::Yawn, 0, any, { "Oh, I need my bed.", "Excuse me.", "What a night.", "One more coffee. Then I'm human." } },
    { 0, A::Yawn, 0, bit(K::Weary), { "Fourteen hours. My feet have resigned.", "I could sleep standing. I have.", "I dreamt I was at work. Then I was." } },
    { 0, A::Yawn, 0, bit(K::NightBird), { "What is this? Daylight? Disgusting.", "Nothing worth seeing before nine. In the evening." } },
    { 0, A::Yawn, 0, kids, { "I'm not tired. I'm NOT.", "Are we there yet?" } },
    { 0, A::Stretch, 0, any, { "Ooh. That was a bone.", "Twenty minutes standing. My back's counting.", "Straight. Stand up straight.", "I used to touch my toes. I used to see my toes." } },
    { 0, A::WaveTo, 0, any, { "Hey! Over here!", "Hello! How's your mother?", "Long time!", "Look who it is!", "We must have that coffee!", "Say hello at home!", "You look well!", "I'll ring you! I mean it this time!" } },
    { 0, A::WaveTo, 0, bit(K::Gossip), { "I've got something to tell you! You won't believe it!", "Not a word to anybody! I'll come by at four!" } },
    { 0, A::WaveTo, 0, bit(K::Generous), { "Lunch is on me! Bring everybody!", "You still have my ladder! Keep it!" } },
    { 0, A::WaveTo, 0, bit(K::Miser), { "You still have my ladder!", "Hello! You owe me for the taxi!" } },
    { 0, A::WaveTo, 0, bit(K::Shy), { "Hello... no. Too late.", "Hi. Hi! Oh. Hi." } },
    { 0, A::WaveTo, 0, kids, { "Hey! HEY! It's me!", "Come and play later!" } },
    { 0, A::PickUp, 0, any, { "Look at this. Somebody just drops it.", "One less.", "There's a bin. Right there." } },
    { 0, A::PickUp, 0, bit(K::Tidy), { "Forty-one today. Forty-one!", "A cup. Of course a cup. It's always a cup.", "It's not hard. Hand, bin. Hand, bin.", "If everybody took one. Just one.", "I clean this street and I don't even live on it." } },
    { 0, A::PickUp, 0, kids, { "Finders keepers!", "A button! A blue one!" } },
    { 0, A::Hum, 0, any, { "Hm-hm, hm-hmm...", "La-di-da...", "Dum, da-dum, da-dee...", "What's that song? It's been in there all day." } },
    { 0, A::Hum, 0, bit(K::Romantic), { "And the lamps came on, and you were gone...", "Oh, to be seventeen, and it's raining, and I don't care..." } },
    { 0, A::Hum, 0, bit(K::NightBird), { "Four in the morning, and nobody's home...", "Low light, slow night..." } },
    { 0, A::PetTalk, 0, any, { "Hello, you.", "And how's the family?", "Shoo. No? All right, stay.", "You've got a good life, you know that?" } },
    { 0, A::PetTalk, 0, bit(K::AnimalLover), { "There's my beauty. Yes, you. Grey is a lovely colour.", "One foot, and still faster than the rest of us.", "Don't eat that. That's a chip. That's... all right, eat it.", "I like you better than anybody on this street.",
        "You're Walter. I'd know you anywhere." } },
    { 0, A::PetTalk, 0, bit(K::Lonely), { "You came back. You always come back.", "I'll be here tomorrow. Will you?" } },
    { 0, A::PetTalk, 0, kids, { "I'm going to catch you.", "Come here, bird. Bird. Bird!" } },
    { 0, A::Rehearse, 0, any, { "'I'd like to talk about my salary.' No. 'We need to talk.' No.", "Milk, eggs, the thing for the thing.", "I should have said: 'And so are you!' Yes. That's what I should have said.", "It's not you, it's... no, it is you.", "Left at the bank. Or was it right?",
        "Dear sir. Dear madam. Dear idiots.", "I'll call her. No. Yes. Tomorrow.", "Seven times eight. Fifty-six. Still got it." } },
    { 0, A::Rehearse, 0, bit(K::Philosopher), { "Everybody's going somewhere. Nobody asks the pavement.", "If I turn back now, I'm still going forward. Only the other way.", "A crowd is just a lot of people being alone at once.", "Does a red light mean stop, or only wait?" } },
    { 0, A::Rehearse, 0, bit(K::Poet), { "Grey... away... today. No. Too easy.", "What rhymes with scaffolding?", "Steam from the grating, like a thought... like a thought of what?" } },
    { 0, A::Rehearse, 0, bit(K::Preacher), { "You run, and you run, and where to? Ask yourselves!", "I stand here for you! Yes, for you with the bag!", "It's never too late! It's ten past, but it's never too late!" } },
    { 0, A::Rehearse, 0, bit(K::Hustler), { "Watches, tickets, umbrellas. What don't you need?", "Two for ten. Three for ten. Who's counting?", "It fell off a truck. It climbed on again. Now it's yours." } },
    { 0, A::Rehearse, 0, bit(K::Grump), { "They've moved the bus stop again. Nobody asked me.", "Four dollars. For a coffee. With foam on it.", "Drilling. Always drilling. What are they looking for?", "That was a butcher's. Now it's candles." } },
    { 0, A::Rehearse, 0, bit(K::Gossip), { "Wait till she hears. Oh, wait till she hears.", "And he says it's his cousin. Cousin!", "Third floor's getting divorced. The plants are gone from the sill." } },
    { 0, A::Rehearse, 0, bit(K::Charmer), { "'Excuse me, did it hurt? When you...' No. Nobody says that.", "Good evening. Good EVENING. Yes, lower." } },
    { 0, A::Rehearse, 0, bit(K::Dreamer), { "And then I'd open a small shop. For kites.", "Was I going there, or coming back?", "If I had a boat, I'd call it Thursday." } },
    { 0, A::Rehearse, 0, bit(K::Busybody), { "Two bins out, on a Wednesday. On a WEDNESDAY.", "That's the same van as yesterday. I've got it written down.", "Third letter. This time I'm using capitals." } },
    { 0, A::Rehearse, 0, bit(K::Weary), { "Sleep, work, sleep. Somewhere there was a middle bit.", "Just my feet. I'd just like new feet." } },
    { 0, A::Rehearse, 0, bit(K::Superstitious), { "Left foot first. Always the left foot.", "Not the drain. Round the drain. Good.", "Three red cars. That means a letter." } },
    { 0, A::Rehearse, 0, bit(K::Hypochondriac), { "It ticks when I swallow. It shouldn't tick.", "Is that eye twitching? Is it twitching?", "Wash hands. Touch nothing. Wash hands." } },
    { 0, A::Rehearse, 0, bit(K::Miser), { "Forty-one, forty-two... there was another dime.", "Walk. Walking's free. For now." } },
    { 0, A::Rehearse, 0, bit(K::OldSoldier), { "Left, right. It never quite leaves you.", "Exits: two. Good. Old habit." } },
    { 0, A::Rehearse, 0, bit(K::Romantic), { "She smiled. On the train. Tuesday. I'll take the train every Tuesday.", "One flower, or two? One. One's a question." } },
    { 0, A::Rehearse, 0, bit(K::Sleuth), { "Green van, twice round the block. Once is lost. Twice is looking.", "He came out in a different hat. Why?" } },
    { 0, A::Rehearse, 0, bit(K::Shy), { "'A coffee, please.' 'A coffee, please.' Loud enough? 'A coffee...'", "Nobody's looking. Nobody's looking. Walk normally." } },
    { 0, A::Rehearse, 0, bit(K::Patriot), { "Greatest city on earth. If they'd fix that one hole.", "Smell that? That's home. And the drains." } },
    { 0, A::Rehearse, 0, bit(K::Brawler), { "I should have hit him. Politely.", "Next time I'm not saying anything. Next time I'm just going to look." } },
    { 0, A::Rehearse, 0, kids, { "If I only step on the lines, I win.", "I'm a spy. Nobody knows I'm a spy.", "Lava, lava, lava, safe!", "When I'm big I'm going to have six dogs." } },
    { 0, A::Window, 0, any, { "Hm. Not bad.", "Is that what I look like?", "Collar. There.", "I'd go in, if I had the money. Or the shoes." } },
    { 0, A::Window, 0, bit(K::Peacock), { "Hello, gorgeous.", "The hat makes it. The hat always makes it.", "From this side. Yes. Always from this side.", "They should put me in the window." } },
    { 0, A::Window, 0, bit(K::StarGazer), { "If they discovered me now. Just like this.", "I've got the profile for it. Everybody says so." } },
    { 0, A::Fret, 0, any, { "Did I lock the door? I locked the door. Did I?", "The iron. Oh no. The iron.", "I've forgotten something. I know I have.", "It's her birthday. It's today. It's TODAY.", "Where did I park?" } },
    { 0, A::Fret, 0, bit(K::Coward), { "What was that? Nothing. It was nothing.", "He's been behind me since the corner." } },
    { 0, A::Fret, 0, bit(K::Shy), { "I said 'you too' to the waiter. Why did I say 'you too'?", "She waved. Not at me. I waved back." } },
    { 0, A::Fret, 0, bit(K::MotherHen), { "He went out without a scarf. In this!", "They'll be hungry. They're always hungry. I should go." } },
    { 0, A::Fret, 0, kids, { "I lost my mitten.", "I need the toilet." } },
    { 0, A::Snub, 0, any, { "Hmpf. Him.", "I haven't seen anybody.", "Pretend you're looking at the bus.", "After what was said at that wedding? No.", "Oh, for heaven's sake. Not {him}." } },
    };
    return s;
}

} // namespace pm
