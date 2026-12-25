// ChatterSheetsTown.cpp - the city itself: its weather, its hours, its quarters, its
// news, and what is shouted in its streets. See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;

const std::vector<ChatSheet>& chatSheetsTown() {
    static const std::vector<ChatSheet> all = {
        // ================================ weather ================================
        { ChatOn::Sky, any, { chatsky::rain }, {
            "It is not the wet, it is the umbrellas at eye level.",
            "My shoes are drinking.",
            "The gutters are singing. I will give them that.",
            "Every cab is full the moment it rains. Where do those people go in summer?",
            "This is my good coat's last public appearance.",
            "I bought this umbrella in the rain. It melted.",
            "You could float a sandwich down this street.",
            "The awnings are full. Standing room only.",
            "If it keeps this up, the ferry can stop at my door.",
            "It smells better, though. Admit that it smells better.",
            "One dry sock. I would give a dollar for one dry sock.",
            "The whole town smells of wet dog, and there is no dog.",
            "They sing about it. Nobody who sings about it has my shoes." } },
        { ChatOn::Sky, builder | courier, { chatsky::rain }, {
            "Skin is waterproof. That is what the foreman says, from inside.",
            "I stopped feeling the rain about an hour ago. We are one now." } },
        { ChatOn::Sky, old, { chatsky::rain }, {
            "Good for the garden, my husband used to say. We never had a garden.",
            "This is nothing. In the big storm we rowed to the baker." } },
        { ChatOn::Sky, any, { chatsky::snow }, {
            "Look at it. For one minute the whole place is clean.",
            "It will be soup by noon. Enjoy it now.",
            "Listen. You can hear nothing at all. In this city!",
            "Somebody has put a hat on the hydrant.",
            "I walk like a penguin. It is the only safe way.",
            "Not one of them salted the step. Not one.",
            "It gets in from above, from below, and by the sleeves.",
            "I saw a grown man lie down and make an angel. In a suit.",
            "They have closed the school. You can hear that they have closed the school.",
            "My car is under one of those. I am waiting for spring to find out which." } },
        { ChatOn::Sky, parent | student, { chatsky::snow }, { "A tray. All we need is a hill and a tray." } },
        { ChatOn::Sky, any, { chatsky::cold }, {
            "I cannot feel my face. Is it still doing something?",
            "It is the kind of cold that asks for your papers.",
            "I am wearing everything I own.",
            "The steam from that grating is the best thing that happened to me today.",
            "Hands in the pockets. Whose pockets? Anybody's.",
            "My breath got to the corner before I did.",
            "The radiator at home has two moods: off and volcano.",
            "Even the pigeons are standing on one another." } },
        { ChatOn::Sky, any, { chatsky::hot }, {
            "You could fry an egg on that car. Somebody has.",
            "The air has already been breathed by six people.",
            "I stood in front of the open icebox until my wife asked who I was.",
            "They have opened the hydrant on our street. The children run the block now.",
            "The pavement is soft. I left a heel in it.",
            "Shade! You take that side, I take this side.",
            "The subway platform is a soup, and we are the noodles.",
            "Lemonade. A bucket of it. I will not need a glass.",
            "All right, who brought the whole sun?" } },
        { ChatOn::Sky, any, { chatsky::wind }, {
            "That was my newspaper. It lives in the river now.",
            "Hold on to your hat! That was your hat.",
            "Every avenue is a flute today.",
            "I walked round the corner and the corner pushed back.",
            "The wind comes down from Uptown without stopping for lights." } },
        { ChatOn::Sky, any, { chatsky::fair }, {
            "On a day like this I forgive the city everything. Until about four.",
            "Look at that light on the water towers. Free, that is.",
            "Somebody should tell the office about this weather.",
            "I took the long way. There was sun on it.",
            "Both sides of the street are the sunny side. When does that happen?",
            "Blue sky. I had forgotten what they kept behind the clouds.",
            "I ate lunch on a wall today. Best table in town.",
            "Everybody is walking slower. Did you notice? It is almost polite.",
            "I am going to sit on a bench and do absolutely nothing about it.",
            "The windows are open. I can hear three radios and an argument. Lovely." } },
        { ChatOn::Sky, any, { chatsky::dry }, {
            "Is it me, or has the sky been thinking about something all day?",
            "It is neither coat weather nor jacket weather. I am wearing the mistake.",
            "Grey, grey, a bit of grey. My mother's favourite dress.",
            "They promised sun. I would like to speak to them." } },

        // ================================ hours ================================
        { ChatOn::Hour, any, { chatsky::any, 5.0f, 8.0f }, {
            "The bakers have been up for hours. You can smell how long.",
            "At this hour the city belongs to the pigeons and the vans.",
            "Good morning. I am told it is morning.",
            "The street has just been washed. Give it ten minutes.",
            "I like it like this, before they all come and use it.",
            "They are stacking the papers. Still warm, some of them.",
            "One light on in every building. Hello, whoever you are." } },
        { ChatOn::Hour, any, { chatsky::any, 8.0f, 10.0f }, {
            "Everybody is walking in the same direction. It is not mine.",
            "The bagel queue is round the corner. The corner has a queue as well.",
            "That was three trains I could not get on. I waved to them.",
            "Who eats a whole fish on the subway before nine?",
            "{time} already, and I am still on the wrong street." } },
        { ChatOn::Hour, any, { chatsky::any, 11.5f, 14.0f }, {
            "Lunch. The only meeting I look forward to.",
            "The cart on the corner has mustard that could wake a statue.",
            "Half an hour for lunch, twenty minutes of it in the queue.",
            "I say salad, and my feet walk to the pizza.",
            "Every bench is taken, and every step, and most of the hydrants.",
            "He cut it in half. Then he cut the half in half. Then he charged extra." } },
        { ChatOn::Hour, any, { chatsky::any, 14.0f, 17.0f }, {
            "The day has a hole in it round about now. I am in it.",
            "Coffee number four. It is not for the taste any more.",
            "School is out. You can hear it coming.",
            "At {time} the whole building is asleep with its eyes open.",
            "Too late to start, too early to stop. My favourite hour." } },
        { ChatOn::Hour, any, { chatsky::any, 17.0f, 19.5f }, {
            "Here they all come out again. Like somebody tipped the box.",
            "A seat! There was a seat! I looked at it for too long.",
            "The bridge is one long red light. Look at it.",
            "Pick up dinner, pick up the shirts, pick up my feet.",
            "They let the whole Vandermeer Building out at once. Mind your toes.",
            "Home before dark. That is the ambition." } },
        { ChatOn::Hour, any, { chatsky::any, 19.5f, 22.0f }, {
            "The signs are coming on. Now it looks like the postcard.",
            "We have a table at eight. It is {time}. They will say, what table.",
            "Every kitchen window is a different country at this hour.",
            "Somebody on this street is learning the trumpet. God bless him, and stop him.",
            "I only came out for a walk. I am carrying a cake." } },
        { ChatOn::Hour, any, { chatsky::any, 22.0f, 1.5f }, {
            "One more, he said. That was four ones ago.",
            "The last train is always the one with the singing in it.",
            "Nobody here looks as if tomorrow were a Monday. Is tomorrow a Monday?",
            "Pizza after midnight is not a meal, it is a decision.",
            "I should have been in bed for {time}. My bed knows it.",
            "The city does not sleep. It lies there and thinks about its rent." } },
        { ChatOn::Hour, any, { chatsky::any, 1.5f, 5.0f }, {
            "It is so quiet that I can hear the traffic lights change.",
            "Four sorts of people about: bakers, drivers, lovers and me.",
            "Whoever is laughing up there, it is {time}.",
            "The lorries come in at this hour. That is tomorrow, in boxes.",
            "The street lamps hum. You only notice it now." } },

        // ================================ quarters ================================
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::village }, {
            "In the Village even the streets are late.",
            "That stoop has had a poet on it since before the war. Same poet.",
            "There is a new cafe where the old cafe was, with a photograph of the old cafe.",
            "He lives in what used to be a stable. He says you get used to it. The hay.",
            "Every basement here has a band in it. Some have two, and a truce.",
            "Orchard Row. Not a tree. I asked. There was one. It left.",
            "She pays that much for a room with a view of a tree. It is a nice tree.",
            "A bookshop, a bookshop, and a man reading outside both." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::midtown }, {
            "Midtown. Where the sun shines from eleven to a quarter past.",
            "The Vandermeer has a spike on it so that nobody sits there.",
            "Meet me under the clock in the Terminal. Everybody in this town says that.",
            "Thorne Plaza has a fountain, and a man whose job is to say no sitting.",
            "I have worked across from the Castellane for years. I have never looked up. I did today.",
            "They say from the deck of the Vandermeer you can see your own mistakes.",
            "The Halloran is so narrow at the front, the editor has to go in sideways.",
            "Forty thousand people on this block, and I meet my dentist." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::east }, {
            "The East Side: quiet, clean, and somebody is watching you from a curtain.",
            "They walk the dogs here in order of income.",
            "Tannery Market. Go hungry, come back broke.",
            "You can smell the river at low tide. The agents call it a maritime touch.",
            "First Avenue used to be all breweries. Now it is all people who talk about beer.",
            "The awnings here have more gold on them than my wedding." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::west }, {
            "Tenth Avenue. If it is heavy, it lives here.",
            "The West Side wind has already been to the river and is telling everybody.",
            "Those water towers up there are full of water. I checked with a man.",
            "My grandfather unloaded meat on this street. Now it is lamps. Expensive lamps.",
            "Every building here has four families, a cat, and a lawsuit.",
            "Eighth Avenue never closes. It only turns round." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::uptown }, {
            "Uptown. Where the numbers get bigger and the rents do not. Yet.",
            "My aunt can shout a recipe across this street, with the quantities.",
            "Best barbers in the city. You go in for a trim, you come out with a nickname.",
            "On Sundays you hear six choirs on one block, and they are all ahead.",
            "Tell somebody downtown that you live here, they ask if there is a train. There is a train.",
            "They play dominoes on that corner in the snow. In gloves." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::yards }, {
            "Alphabet Yards. We have rats, artists, and rats who paint.",
            "Third time this month they have found a ghost in that warehouse. It pays no rent.",
            "The El goes by the bedroom window. I have waved to the same woman for a year.",
            "It is all changing. There is a shop here that sells one candle.",
            "Do not park by that wall. It is not the police. It is the wall.",
            "This was the last cheap block. I say was, because I told somebody." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::river }, {
            "The ferry is in. You can tell by the gulls, and by the captain complaining.",
            "That river goes both ways, you know. Twice a day it changes its mind.",
            "Smell that? Salt, diesel, chestnuts. I would bottle it.",
            "The bridge hums when there is wind. In G, my nephew says.",
            "You can hire a rowing boat over there. You can also lie down until it passes.",
            "They have an old barque at Pier 17. It leaks beautifully." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::park }, {
            "Listen to that. Leaves. They let us have leaves.",
            "The same two men have been playing that game of chess since spring.",
            "That goose thinks this path is his. I am not going to argue.",
            "The carousel has a lion with one ear. You have to ask for him.",
            "It is the only place in the city where nobody can sell you anything. Pretzel?",
            "Somebody planned all of this. Every rock. It took a lot of work to look like nobody did.",
            "Joggers. Nobody is behind them, and yet.",
            "I come here to be alone with four thousand people." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::cooperage }, {
            "They made barrels here. Now they make coffee, and serve it on barrels.",
            "You hear the bridge all day under here. At night you hear that it has stopped.",
            "Gravel Basin. It is not a pretty name, but it is an honest one.",
            "Cobbles. Lovely to look at. Ask my ankles.",
            "From this quay the city looks like something you could afford." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::heights }, {
            "Ropewalk Heights. You can hear a piano lesson from every third window.",
            "They sit on the stoops here until the lamps come on. Then they bring out cushions.",
            "Trees on both sides, and a cat for every tree.",
            "My street has a Hazel, an Ivy and a Laurel in it. None of them speak to each other.",
            "She moved here for the quiet. Then she bought a drum." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::plaza }, {
            "On Larkin Avenue you can buy a mattress, a wig and a goat pie. Same shop.",
            "The Kings Plaza roundabout has no way out. My uncle is still on it.",
            "Every shop here has been closing down since I was born.",
            "People over there ask why anybody lives in Kings. Good. Let them ask.",
            "On this avenue they argue about the price even when it is free." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::breakwater }, {
            "Sand in the bed until October. That is the price of living here.",
            "The big wheel has a squeak. If they oil it, we will all wake up.",
            "At the end of the Long Pier there is a man who has never caught a fish. Go and say hello.",
            "Sausage, onions, sea air. My doctor lives inland, and he shows it.",
            "In winter the whole boardwalk belongs to six old men and the wind.",
            "My grandmother won a plate at the fair. We have eaten off that plate for forty years." } },
        { ChatOn::Quarter, any, { chatsky::any, 0, 24, chatat::el }, {
            "Wait for the train to pass. What was I saying? Wait. Another one.",
            "Under the El you only ever get half a sentence.",
            "It drips. There has been no rain for a week, and it drips.",
            "The light comes down in stripes here. I look good in stripes." } },

        // ================================ news ================================
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.hole" }, {
            "There was a white space on page one of the Lantern. I read it twice.",
            "What do they mean, a hole in the news? I could fill it. Ask me about my boiler." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.nunn" }, {
            "Ten past four, says the library. It is not ten past four. It is {time}.",
            "The library clock has stopped. The librarian says it is the rest of us that are wrong." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.rosa" }, {
            "Three clocks, all at ten past four. That is not a fault, that is a hobby.",
            "I bought roses at Tannery Market, and got the whole story of the clock for nothing." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.ferry" }, {
            "The ferry has no clock now. The captain says she never trusted it.",
            "Now it is the ferry's clock, too. I set my watch by that. What do I set it by now?" } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.grey.hat" }, {
            "Grey hats. I counted two today. Same hat, different man underneath.",
            "If a man in a grey hat asks you the time, do not tell him. That is what I heard." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.winding" }, {
            "Two of the clocks are going again! I heard it strike and I nearly cried.",
            "Somebody is winding them up at night. Not officially. Good." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.petition" }, {
            "I signed for the market. My husband signed. The dog has no surname, or he would have.",
            "Nine hundred names for the market. That is more than voted." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.front.page" }, {
            "So it was Crake all along. With those manners!",
            "Page one, from edge to edge! I had to buy a second one for the fish." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.third.line" }, {
            "I saw the model in the lobby. Where the market is there was a small green sponge.",
            "Crake and Vesper want to build over the lot. Very politely, they say." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.city.crake" }, {
            "The judge came back after lunch! In my lifetime!",
            "They read the whole charter out in court. There is a goose in it." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.lights" }, {
            "There is a lit platform where there is no station. I saw it. I had not been drinking.",
            "Leaves on the line, says the railway. Under Fifth Avenue! What leaves?" } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "story.last.page" }, {
            "Seven clocks at midnight, all at once. I opened the window in my nightshirt.",
            "Now that they all go right, I have no excuse left." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "busted" }, {
            "They took somebody off in a car round here. Very polite about the head, they were.",
            "There was an arrest. Good shoes, my neighbour said. That was all she saw." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "lost" }, {
            "Six police cars went by after somebody. Then six came back, slower.",
            "Somebody got clean away from the police. They got stuck behind a van." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "cab.done" }, {
            "I had a new driver today. Did not mention the mayor once. I tipped him.",
            "There is a cab about that actually goes where you say." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "courier.done" }, {
            "My parcel came. On the day! I have not opened it. I am just looking at it." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "bus.done" }, {
            "The crosstown bus was on time. I missed it, of course. Who expects that?" } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "papers.done" }, {
            "The paper hit my step this morning. The step! Not the geraniums!" } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "tow.done" }, {
            "They finally towed the green one from the hydrant. I used to set my watch by it." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "photo.done" }, {
            "Did you see the pictures in the Lantern? You could tell which way was up." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "race.done" }, {
            "They raced down our street again last night. My windows came second." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "harbour.done" }, {
            "Three boats in, and not a scratch on the pier. The harbour master is lying down." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "cards.done" }, {
            "There is somebody at the back table who never blinks. Do not sit down there." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "swims" }, {
            "Somebody swam in the East River. On purpose. They should be studied." } },
        { ChatOn::News, local, { chatsky::any, 0, 24, 0, "found" }, {
            "Things that were lost for years keep turning up. I have put in for my youth." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.0" }, {
            "The parade is on! There is a balloon the size of our house, and a better colour.",
            "Six brass bands, one street, six tunes. I love a parade." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.1" }, {
            "Street fair! I went in for a sausage and came out with a chair." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.2" }, {
            "They are shooting a film round the corner. They have made it rain. Why? We have rain." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.3" }, {
            "A water main went. There is a fountain now where the crossing was. Nicer, really." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.4" }, {
            "That is not fog over there, that is a steam pipe. Go round." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.5" }, {
            "There is a house on fire. Everybody got out, thank heaven. Even the piano teacher." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.6" }, {
            "A water tank is going up on a crane, and half the street stands under it. Geniuses." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.7" }, {
            "The marathon is on. Twenty-six miles, and they paid to do it." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.8" }, {
            "They are marching for more benches. About time. I would join them, if I could sit." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.9" }, {
            "The farmers are in town. I touched a carrot that still had its hair on." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.10" }, {
            "Fireworks over the river tonight! Find a roof. Find somebody with a roof." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.11" }, {
            "There is a ball game in the park. Our side is losing with great dignity." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.12" }, {
            "A wedding! I do not know them at all, and I cried anyway." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.13" }, {
            "Three streets have no light. I met my neighbours. They seem nice." } },
        { ChatOn::News, any, { chatsky::any, 0, 24, 0, "event.15" }, {
            "Lantern night at the fair. The whole beach glows. Take the late train." } },

        // ================================ cries ================================
        { ChatOn::Cry, hustler, {}, {
            "Watches! Same time as the expensive ones!",
            "Sunglasses, scarves, chargers, hope! All must go!",
            "Belts! Hold up your trousers and your head!",
            "Two for five! Do not ask two what! Two for five!",
            "Roses for the lady! Roses for the gentleman! Roses for the guilty!",
            "Batteries! Real ones! They have been alive once!",
            "Step up, step up, find the lady, she is dying to meet you!",
            "Theatre tickets! Good seats! Behind the pillar, but good!",
            "Socks! Three pair a dollar! Some of them match!",
            "Perfume! Smells like Fifth Avenue, costs like Third!" } },
        { ChatOn::Cry, hustler, { chatsky::rain }, {
            "Umbrella, umbrella, umbrella! You look wet, my friend!",
            "Stay dry for five! Stay sorry for nothing!" } },
        { ChatOn::Cry, hustler | student, { chatsky::any, 6.0f, 20.0f }, {
            "Lantern! Evening Lantern! Read it before it happens!",
            "Paper! All the news, and the crossword as good as solved!",
            "Get your Lantern! Mayor says no! Everybody else says yes!",
            "Extra! Extra! Nothing blamed on nobody yet!" } },
        { ChatOn::Cry, waiter | hustler, { chatsky::any, 10.0f, 23.0f }, {
            "Pretzels! Hot, twisted, and just like you!",
            "Get them while they are hot! Get them when they are not, half price!",
            "Hot dogs! With everything! Without everything is the same money!",
            "Chestnuts! Mind your fingers! Chestnuts!",
            "Knishes! Potato, or potato!",
            "Ice! Lemon ice! Cherry ice! Blue! Nobody knows what blue is!",
            "Coffee! Hot and brown and one dollar!",
            "Peanuts! Warm nuts! Warm the hands, then eat them!" } },
        { ChatOn::Cry, builder, { chatsky::any, 7.0f, 18.0f }, {
            "Mind your backs! Long one coming through!",
            "Hold her there! HOLD her there! All right, now down!",
            "Not that one, the other one! The other other one!" } },
        { ChatOn::Cry, cabby, {}, {
            "Taxi! Anybody! Terminal, bridge, Kings, your mother's!",
            "Hey, Lou! LOU! Your light is on!" } },
        { ChatOn::Cry, parent, { chatsky::any, 8.0f, 21.0f }, {
            "Stay where I can see you! No! Where I CAN see you!",
            "Tommy! Put it down! You do not know where it has been!" } },
        { ChatOn::Cry, doorman, {}, {
            "Taxi for the lady! Taxi! That one! No, THAT one!",
            "Clear the step, please, clear the step!" } },
        { ChatOn::Cry, oldLady | oldMan, { chatsky::any, 7.0f, 21.0f }, {
            "Mario! Your mother wants the ladder back!",
            "You dropped something! Hello! You with the back!" } } };
    return all;
}

} // namespace pm
