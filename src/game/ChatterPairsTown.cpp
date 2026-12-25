// ChatterPairsTown.cpp - two who talk about the city: its trains, rents, weather,
// quarters, buildings and pigeons. A question and its answer stand on one row.
// See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;
namespace { constexpr ChatWhen kAlways{}; }

const std::vector<ChatScript>& chatPairsTown() {
    static const std::vector<ChatScript> all = {
        // ---- trains ----
        { any, any, kAlways, {
            "The train stopped between stations again.", "Did they say why?",
            "They said it was because of a train.", "Whose?",
            "Ours." } },
        { any, any, kAlways, {
            "What did the loudspeaker say?", "Mind the something.",
            "Mind the what?", "The something. Everybody nodded, so I nodded." } },
        { any, any, kAlways, {
            "I got a seat this morning.", "On the subway? Before nine?",
            "I did not even need to go to work. I just did not want to give it up.", "Where did you end up?",
            "Uptown. Twice." } },
        { any, any, kAlways, {
            "You take the El or the subway?", "The El. I like to look into people's kitchens.",
            "That is a strange reason.", "The lady at 14th Street waves. She held up a baby last week." } },
        { any, any, kAlways, {
            "I have been riding this line for thirty years.", "And?",
            "I still do not know where Cooper Gate is.", "It is closed.",
            "Thirty years I have been getting ready to get off there." } },
        { any, any, kAlways, {
            "A man on the train was eating an artichoke.", "Leaf by leaf?",
            "Leaf by leaf. Four stops.", "What did people do?",
            "By the third stop we were behind him. When he got to the heart they clapped." } },
        { any, any, kAlways, {
            "Does this train go to Hamilton Green?", "It goes there. It does not always stop there.",
            "How does one get off?", "With regret, two stations later." } },
        { any, any, kAlways, {
            "They are fixing the escalator at Cathedral.", "They were fixing it when I got married.",
            "How is the marriage?", "Same. Closed for repairs, open on Sundays." } },
        { any, any, kAlways, {
            "I left my hat on the train.", "Ask at the lost property.",
            "I did. They have four hundred hats.", "So was it there?",
            "No. But look at this one!" } },
        { local, tourist, kAlways, {
            "You swipe it. Not like that. Like you are cross with it.", "Like this?",
            "Crosser.", "Like THIS?",
            "Now you live here." } },

        // ---- rents and flats ----
        { any, any, kAlways, {
            "They want two thousand for it.", "What does it have?",
            "A door.", "Just one?",
            "The second one is extra." } },
        { any, any, kAlways, {
            "How is the new flat?", "Cosy.",
            "How cosy?", "I open the oven, and the bed has to go out.",
            "And the view?", "Of the oven." } },
        { any, any, kAlways, {
            "The landlord is painting the hall.", "What colour?",
            "The rent colour.", "What colour is that?",
            "Higher." } },
        { any, any, kAlways, {
            "We have no hot water.", "Did you tell the super?",
            "He came up and looked at it.", "And?",
            "He said he has none either. Then he asked for a towel." } },
        { any, any, kAlways, {
            "My upstairs neighbour tap dances.", "Good or bad?",
            "That is the thing. He is getting good. I cannot complain any more." } },
        { any, any, kAlways, {
            "I found a place for six hundred a month.", "In this city? What is wrong with it?",
            "Nothing. It is a parking space.", "Does it get the sun?",
            "In the afternoon. I am going to put a chair in it." } },
        { any, any, kAlways, {
            "You still live with your sister?", "There is a curtain between us.",
            "That is not so bad.", "She put a bell on it. I have to ring.",
            "And if she says no?", "I live in the kitchen until Thursday." } },
        { any, any, kAlways, {
            "They say this quarter is up and coming.", "It was up and coming when my mother moved here.",
            "Then what is it now?", "Still coming. It lives on the fifth floor, and there is no lift." } },
        { any, any, kAlways, {
            "What did the ad say?", "Sunny, spacious, close to the park.",
            "And what is it?", "One of those. If you lean out." } },
        { any, any, kAlways, {
            "Who lives in the penthouse?", "Nobody. They bought it to own it.",
            "All those rooms and nobody in them?", "There is a man who comes to water the silence." } },

        // ---- weather ----
        { any, any, { chatsky::rain }, {
            "You call that an umbrella?", "It is a very small rain.",
            "It is a cocktail umbrella.", "The olive is dry." } },
        { any, any, { chatsky::rain }, {
            "Will it stop?", "It has always stopped so far.",
            "When?", "Afterwards." } },
        { any, any, { chatsky::rain }, {
            "You are soaked.", "I ran between the drops.",
            "How did that go?", "They ran, too." } },
        { any, any, { chatsky::rain }, {
            "I love the smell of rain.", "That is the drains.",
            "Do you have to?", "I worked for the city. I know every one of them by name." } },
        { any, any, { chatsky::snow }, {
            "They ploughed our street.", "That is good.",
            "They ploughed it on to my car.", "Which one is your car?",
            "It is under the one with the carrot in it." } },
        { any, any, { chatsky::snow }, {
            "Remember the winter it came up to the windows?", "Which floor were you on?",
            "Never mind which floor.", "The basement.",
            "It still counts." } },
        { any, any, { chatsky::cold }, {
            "Cold enough for you?", "If one more person asks me that.",
            "Sorry.", "No, go on. It is the only warm thing anybody says." } },
        { any, any, { chatsky::cold }, {
            "Are those my gloves?", "They were in the drawer.",
            "In my drawer.", "Drawers are a very loose idea in this weather." } },
        { any, any, { chatsky::hot }, {
            "How did you sleep?", "On the fire escape.",
            "Was it cool?", "It was the whole building. We had breakfast together. I am somebody's godfather now." } },
        { any, any, { chatsky::hot }, {
            "Go to the cinema. They have cold air.", "What is on?",
            "Cold air." } },
        { any, any, { chatsky::hot }, {
            "I am melting.", "Stand closer to the fish stall. They have ice.",
            "And the smell?", "You will be cool and lonely. You cannot have everything." } },
        { any, any, { chatsky::wind }, {
            "There goes a hat.", "And there goes the man.",
            "He is quick.", "He is not. The hat stopped at the light." } },
        { any, any, { chatsky::fair }, {
            "Nice day.", "What do you mean by that?",
            "I mean it is a nice day.", "Oh. Sorry. I have been in meetings." } },
        { any, any, { chatsky::fair }, {
            "Look at that sky.", "Where?",
            "Up.", "Oh, there it is. Has that always been there?" } },

        // ---- pigeons, rats and other residents ----
        { any, any, kAlways, {
            "That pigeon has one leg.", "He is doing better than me. He has a balcony.",
            "How do you know?", "He is on mine." } },
        { any, any, kAlways, {
            "I saw a rat on the platform with a whole bagel.", "Plain?",
            "Everything.", "Well. Good for him." } },
        { any, any, kAlways, {
            "A goose chased me in the park.", "What did you do?",
            "I gave it my lunch.", "And then?",
            "It gave the lunch back. It did not care for the mustard." } },
        { any, any, kAlways, {
            "Whose cat is that in the shop window?", "It is the shop's.",
            "It is not a pet shop.", "No, it is the cat's shop. The man just works there." } },
        { oldLady, any, kAlways, {
            "I feed them every day. That one is Winston.", "How can you tell?",
            "He is the only one who looks sorry.", "And that one?",
            "That one is Winston, too. I have a lot of Winstons." } },
        { any, any, kAlways, {
            "There is a hawk on the Castellane Tower.", "What does he eat?",
            "Pigeons, mostly. And once a toupee.", "Was the man in it?",
            "Under it. He says it was like being tipped a hat, but the other way about." } },

        // ---- the bridge, the ferry, the buildings ----
        { any, any, kAlways, {
            "Did you hear they are painting the bridge?", "They are always painting the bridge.",
            "They have nearly finished.", "They nearly finished in my father's day. Then they saw the beginning." } },
        { any, any, kAlways, {
            "The ferry was late.", "What did the captain say?",
            "She said late is when you do not arrive. This is only slow.", "That is a philosopher.",
            "She said that too. Then we hit the pier." } },
        { any, any, kAlways, {
            "Have you ever been up the Vandermeer?", "I was born here.",
            "So, no.", "Nobody who was born here has been up there. We are saving it." } },
        { any, any, kAlways, {
            "What do they do in that glass thing on Thorne Plaza?", "Nobody knows. They come out at six with folders.",
            "What is in the folders?", "My cousin dropped one once. It was full of smaller folders." } },
        { any, any, kAlways, {
            "Why is the Halloran so thin at the front?", "The street was there first.",
            "And at the back?", "At the back it was lunch." } },
        { any, any, kAlways, {
            "I went to the Ashgrove on Sunday.", "Did you like it?",
            "There was a bench that I liked.", "Was it a bench, or was it art?",
            "I sat on it, a bell rang, and I met four guards. So, art." } },
        { any, any, kAlways, {
            "There is a new building on Tenth.", "What was there before?",
            "I cannot remember.", "You walked past it every day for twenty years!",
            "So did you. What was it?", "It was brown. I think it was brown." } },
        { any, any, kAlways, {
            "They have closed the Moonrise Diner.", "No!",
            "For an hour. To mop.", "Do not ever do that to me again." } },
        { any, any, kAlways, {
            "Meet you under the clock?", "Which side of the clock?",
            "It has four sides.", "I know. I once waited there for a man for an hour. He was on the other three." } },
        { any, any, kAlways, {
            "You can hear all of Harlan Terminal if you stand in the right corner.", "What do people say?",
            "Mostly: where are you standing?" } },

        // ---- quarters ----
        { any, any, { chatsky::any, 0, 24, chatat::village }, {
            "He opened a poetry bar.", "How does it make money?",
            "You pay to leave.", "That is very good. That is the first poem I have understood." } },
        { any, any, { chatsky::any, 0, 24, chatat::village }, {
            "What is that shop?", "They only sell one kind of olive.",
            "Is it a good olive?", "It is a very sure olive." } },
        { any, any, { chatsky::any, 0, 24, chatat::village | chatat::heights }, {
            "Who is playing the piano up there?", "That is Mrs Feld's boy.",
            "It is always the same four bars.", "He has been at bar five since Easter. We are all hoping." } },
        { any, any, { chatsky::any, 0, 24, chatat::midtown }, {
            "How many people work in there?", "About half.",
            "That is an old joke.", "They are old people. The young ones are at lunch." } },
        { office, office, { chatsky::any, 0, 24, chatat::midtown }, {
            "Which floor are you now?", "Thirty-one.",
            "That is up!", "It is the same desk. They renumbered.",
            "Do you get the thirteenth floor pay?", "There is no thirteenth floor. That is where they keep the pay." } },
        { any, any, { chatsky::any, 0, 24, chatat::east }, {
            "Her dog has a coat, a hat and a doctor.", "And what is he called?",
            "Spot.", "After all that?" } },
        { any, any, { chatsky::any, 0, 24, chatat::west }, {
            "They say Tenth Avenue will be the next big thing.", "What is it now?",
            "A big thing. It is just that nobody wants it.", "I want it. I park here." } },
        { any, any, { chatsky::any, 0, 24, chatat::uptown }, {
            "You moved downtown, and you come up here for a haircut?", "You do not change your barber. You change your name first.",
            "How long is the wait?", "I sat down on Saturday. I got an uncle out of it." } },
        { any, any, { chatsky::any, 0, 24, chatat::yards }, {
            "There is a party in the warehouse tonight.", "Which warehouse?",
            "That is the thing. If you have to ask, you are standing on it." } },
        { artist, any, { chatsky::any, 0, 24, chatat::yards }, {
            "I have a studio here with twelve windows.", "How many have glass?",
            "Be fair. It is mostly about the light.", "And in winter?",
            "In winter it is about the coat." } },
        { any, any, { chatsky::any, 0, 24, chatat::river }, {
            "Do you ever just stand here and look at the water?", "I am doing it now.",
            "What do you think about?", "That is a very good shoe floating there.",
            "Where?", "It is the left one. The right one went by at noon." } },
        { any, any, { chatsky::any, 0, 24, chatat::park }, {
            "Have they finished that game?", "White moved on Tuesday.",
            "And Black?", "Black has gone home to ask his wife." } },
        { any, any, { chatsky::any, 0, 24, chatat::park }, {
            "Do you want to rent a boat?", "Where would we go?",
            "Round.", "And then?",
            "Round the other way, or we get dizzy." } },
        { any, any, { chatsky::any, 0, 24, chatat::cooperage }, {
            "They turned the old barrel works into flats.", "Nice ones?",
            "Round ones. She cannot find a wall for the wardrobe." } },
        { any, any, { chatsky::any, 0, 24, chatat::plaza }, {
            "He gives you a price, you laugh, you walk away.", "And then?",
            "Then he runs after you.", "He did not run after me.",
            "What did you laugh at?", "The mattress was lying on him." } },
        { any, any, { chatsky::any, 0, 24, chatat::breakwater }, {
            "Did you win anything at the fair?", "A goldfish.",
            "Where is it?", "It won somebody else on the way out." } },
        { any, any, { chatsky::any, 0, 24, chatat::breakwater }, {
            "I am going in.", "It is ice cold.",
            "My grandfather went in every day until he was ninety.", "What happened then?",
            "He got out." } },
        { any, any, { chatsky::any, 0, 24, chatat::el }, {
            "I said I LOVE YOU!", "WHAT?",
            "The train has gone. You can stop shouting.", "What did you say before?",
            "I said, have you got the keys." } },
        { any, any, { chatsky::any, 0, 24, chatat::kings }, {
            "You never come over to visit.", "It is a whole river!",
            "It is one stop on the ferry.", "I have seen that ferry. It is one stop, or none." } },
        { any, any, { chatsky::any, 0, 24, chatat::city }, {
            "My brother moved to Kings.", "Can one still reach him?",
            "He writes. He says they have trees, and that they mean it." } },

        // ---- traffic and parking ----
        { cabby, any, kAlways, {
            "You know what is wrong with this city?", "What?",
            "Traffic. You know what makes it?", "Cars?",
            "Turning left. Give me a town with only right turns, and I will give you Paris." } },
        { any, any, kAlways, {
            "Where did you park?", "I did not. I stopped, and the town grew round me.",
            "And the car?", "It has tenants now." } },
        { any, any, kAlways, {
            "You got a ticket.", "I was sitting in the car!",
            "And?", "He gave me one for the car and one for the sitting." } },
        { any, any, kAlways, {
            "How is the drive in?", "I listen to a whole opera.",
            "It is six kilometres.", "I know who dies before I get to the bridge." } },
        { courier, courier, kAlways, {
            "What have you got?", "Two for Madison, one for the Yards and a cake.",
            "I will swap you the Yards for the cake.", "Nobody swaps the cake.",
            "Is it a good cake?", "I am carrying it. I have not asked." } },
        { doorman, doorman, kAlways, {
            "How is your building?", "Standing.",
            "And your people?", "Coming and going. Mostly going. Then they come.",
            "It is a deep job.", "It is a revolving one." } },
        { builder, builder, kAlways, {
            "What does it say on the plan?", "Coffee.",
            "Under the coffee.", "That is either a beam or a very strong coffee.",
            "Put a beam there. We can always drink it." } },
        { builder, builder, kAlways, {
            "Who dug this one?", "We did.",
            "When?", "Last week.",
            "And who filled it in?", "We did. Then they rang and said they had left something in it." } },
        { builder, any, kAlways, {
            "It will be done by Friday.", "Which Friday?",
            "Nobody has ever asked me that before." } },
        { tourist, local, kAlways, {
            "Is it safe here at night?", "It is safe. It is just loud about it.",
            "And in the day?", "In the day you want to watch out for the salad prices." } },
        { tourist, tourist, kAlways, {
            "That man was rude to me!", "What did he say?",
            "He said, have a nice day.", "That does not sound rude.",
            "You should have heard the way he said nice." } },
        { tourist, tourist, kAlways, {
            "Which way is north?", "The sun is there, so north is the other way.",
            "That is a street lamp.", "Then we are somewhere else altogether." } },
        { tourist, tourist, kAlways, {
            "We have not done the museum.", "We have done a museum.",
            "That was the hotel lobby.", "They had a rope and a vase. I was very moved." } },
        { any, any, kAlways, {
            "They put a bench there.", "They took a bench away over there.",
            "Do you think it is the same bench?", "I think it is walking to the river." } },
        { any, any, kAlways, {
            "The mayor says he will fix the potholes.", "Has he seen them?",
            "He was in one when he said it." } },
        { any, any, kAlways, {
            "Do you vote?", "Every time.",
            "For whom?", "For the one who did not ring my bell at dinner.",
            "Who was that?", "It was never anybody. I write in my sister." } } };
    return all;
}

} // namespace pm
