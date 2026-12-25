// CityRadioTalk.cpp - everything on the air that is not music: the seven stations and
// who talks on them, the names of pieces and of those who play them, advertisements
// for the shops of the district. All of it is made up.
//
// Nobody recorded a voice. An announcer is a throat that hums the vowels of what he
// says, at the pace he would say it, and the words are on the screen.
#include "CityRadioScore.h"
#include <algorithm>
#include <cctype>

namespace pm {
namespace cityradio {

const StationDef& station(int i) {
    static const StationDef all[kStations] = {
        { "ESCAPE",    "The Fire Escape",       "Loud horns, small rooms.",                 Style::HardBop, "Wendell Oakes",    false, 45.0f, { 0, 2, 4, 7, 8 }, 0.92f },
        { "STOOP",     "Stoop Radio",           "Sit down. You are among friends.",         Style::Soul,    "Miss Lorraine",    true,  55.0f, { 4, 5, 4, 2, 0 }, 0.70f },
        { "MIRROR",    "Mirror Ferry",          "It turns, it shines, it runs all night.",  Style::Disco,   "Dizzy Fontanelle", true,  59.0f, { 0, 4, 7, 9, 7 }, 0.76f },
        { "BASEMENT",  "Basement Door",         "Mind the third step.",                     Style::Beats,   "Quiet Marcus",     false, 41.0f, { 0, 2, 0, 4, 2 }, 1.08f },
        { "AZOTEA",    "Radio Azotea",          "From a roof uptown, over the laundry.",    Style::Salsa,   "Tito Marrero-Paz", false, 48.0f, { 4, 4, 2, 4, 7 }, 0.71f },
        { "QUIET CAR", "The Quiet Car",         "Four people, four instruments, one lamp.", Style::Chamber, "Honoria Whitlock", true,  53.0f, { 0, 4, 2, 4, 0 }, 1.75f },
        { "LAST TRAIN","After the Last Train",  "Nothing will happen now. Listen.",         Style::Ambient, "somebody at the desk", false, 40.0f, { 0, 4, 1, 2, 0 }, 0.52f } };
    return all[i < 0 || i >= kStations ? 0 : i];
}

// ---- names ----------------------------------------------------------------------------
namespace {
// A pattern takes a word from each list where it says 1 or 2.
struct Names { const char* pattern[6]; const char* one[18]; const char* two[18]; const char* band[8]; };
const Names kNames[kStations] = {
    { { "1 2", "The 1 2", "2 for Three", "Not My 2", "1 and a 2", "Who Moved the 2" },
      { "Crooked", "Borrowed", "Tar Beach", "Eleven Cent", "Late", "Rusted", "Uptown", "Sideways", "Hot", "Third Rail", "Lopsided", "Short", "Hungry", "Second Hand", "Seven Flight", "Unpaid", "Slippery", "Overnight" },
      { "Ladder", "Landlord", "Sandwich", "Overcoat", "Alibi", "Doorbell", "Shuffle", "Radiator", "Subpoena", "Elevator", "Umbrella", "Mustard", "Stairwell", "Handshake", "Collar", "Pigeon", "Receipt", "Hydrant" },
      { "the Otis Fennimore Five", "Lyle Cassadine and his Quintet", "Big Proctor Tibbs", "the Alma Dray Combo", "Hollis Quarrie", "the Water Tower Five", "Cornelius Bask", "the Ninth Floor Unit" } },
    { { "1 2", "My 1 2", "1 Me, 2", "2 on My Mind", "That 1 2 Again", "Leave the 2 On" },
      { "Sweet", "Patient", "Hold", "Sunday", "Forgive", "Slow", "Honest", "Walk", "Warm", "Tell", "Tender", "Wait for", "Steady", "Front Step", "Lonely", "Easy", "Remind", "Long Way" },
      { "Kitchen", "Lamplight", "Baby", "Morning", "Telephone", "Promise", "Window", "Weather", "Brother", "Porch", "Darling", "Rain", "Supper", "Letter", "Hallway", "Trouble", "Blanket", "Radio" },
      { "Verna Lovelace-Hurd", "the Stoop Sisters", "Deacon Ray Tolliver", "Clarence and the Kindly", "Odessa Fairweather", "the Amsterdam Doves", "Leroy Pinkerton Jones", "the Good Intentions" } },
    { { "1 2", "1 the 2", "2 Fever", "All Night 2", "Do the 1 2", "1 Under the 2" },
      { "Shake", "Silver", "Spin", "Electric", "Satin", "Midnight", "Roller", "Glitter", "Taxi", "Higher", "Champagne", "Dizzy", "Neon", "Velvet", "Catch", "Lightning", "Platform", "Boogie" },
      { "Mirror", "Ferry", "Heel", "Staircase", "Hustle", "Ceiling", "Elevator", "Avenue", "Heartbeat", "Weekend", "Bridge", "Collar", "Spotlight", "Subway", "Cloakroom", "Rooftop", "Thunder", "Skyline" },
      { "Champagne Traffic", "Lady Marvelline", "the Third Avenue Glide", "Velour Machine", "Gloria Vantage", "Platform Nine Orchestra", "Sateen", "the Coat Check Girls" } },
    { { "1 2", "2 (1)", "1 2 Tape", "2 No. 1", "Untitled 2, 1", "1, Then 2" },
      { "Foggy", "Leftover", "Seven", "Brown", "Dusty", "Quarter", "Laundromat", "Four", "Corner", "Nobody's", "Mellow", "Rooftop", "Eleven", "Sleepy", "Loose", "Bodega", "Twelve", "Grandma's" },
      { "Cassette", "Tangerine", "Radiator", "Noodles", "Staircase", "Change", "Slippers", "Pigeons", "Milk Crate", "Puddle", "Turnstile", "Incense", "Hoodie", "Cereal", "Extension Cord", "Headlights", "Umbrella", "Tuesday" },
      { "Mild Sauce", "Professor Lint", "Tall Kevin", "Basement Nadia", "DJ Second Breakfast", "Crate Uncle", "Soft Knuckles", "Milk Crate Theory" } },
    { { "1 2", "La 2 1", "Mi 2 1", "2 y Sabor", "Que Venga la 2", "2 en la Azotea" },
      { "Caliente", "del Barrio", "Bonita", "sin Permiso", "de Medianoche", "Perdida", "de Mi Abuela", "Traviesa", "del Domingo", "Sabrosa", "que Camina", "de Colores", "sin Zapatos", "Valiente", "de la Esquina", "Celosa", "del Tren", "Prestada" },
      { "Rumba", "Sarten", "Ventana", "Guagua", "Candela", "Vecina", "Paloma", "Trompeta", "Escalera", "Clave", "Guitarra", "Luna", "Cocina", "Lluvia", "Azucar", "Sombra", "Campana", "Camisa" },
      { "Orquesta Azotea", "Chucho Belmar y su Combo", "La Vecina Orchestra", "Nelson Quintanar", "Los Hijos del Conserje", "Yolanda Ferran", "Conjunto Escalera", "El Primo Rafa" } },
    { { "1 in 2", "1 for Four Players, 2", "1 No. 3, 2", "2, a 1", "Small 1 in 2", "1, Slowly, 2" },
      { "Serenade", "Quartet", "Divertimento", "Intermezzo", "Bagatelle", "Nocturne", "Rondo", "Sonatina", "Pastoral", "Cradle Song", "Fantasy", "Air", "Romance", "Prelude", "Country Dance", "Barcarolle", "Capriccio", "Elegy" },
      { "an Empty House", "Winter Light", "Grey", "the Morning Room", "a Borrowed Key", "Late October", "the Garden, Closed", "Candlelight", "an Upper Window", "Rain", "Good Company", "Another Country", "the Long Corridor", "Early Snow", "Blue Ink", "the Reading Room", "a Small Boat", "Old Lace" },
      { "the Whitlock Quartet", "the Aldersey Players", "the Morning Room Ensemble", "Four Friends and a Cello", "the Lindenau Quartet", "the Halloran Street Strings", "the Upper Window Trio, and one more", "the Candle End Consort" } },
    { { "1 2", "1, 2", "2 at 1", "The 1 2", "2, 1", "1 as 2" },
      { "Empty", "3:40", "Far", "Slow", "Under", "Drifting", "Lit", "Half", "Snowed-In", "Distant", "4:10", "Unmanned", "Wide", "Silent", "Low", "Blue", "Last", "Floating" },
      { "Platform", "River", "Escalator", "Harbour", "Signal", "Tunnel", "Lamp", "Ferry", "Window", "Turnstile", "Tide", "Overpass", "Fog", "Waiting Room", "Antenna", "Skylight", "Track", "Lighthouse" },
      { "Cold Station", "Margit Ohlsdotter", "Lamp Hours", "the Unmanned", "Tide Table", "Ferrous Moon", "Slow Escalator", "Halden & Reed" } } };

std::string put(std::string t, const std::string& what, const std::string& with) {
    for (size_t at = t.find(what); at != std::string::npos; at = t.find(what, at + with.size())) t.replace(at, what.size(), with);
    return t;
}

// ---- what is said -------------------------------------------------------------------------
// {next} {by} what comes, {last} {was} what was, {name} the station.
struct Chat { const char* after[4]; const char* aside[9]; const char* before[4]; };
const Chat kChat[kStations] = {
    { { "That was {was}, with {last}. The drummer has since apologised.", "{last}. {was}. Recorded in one take, because the janitor wanted to go home.", "You have been hearing {was}. They will never play it that way again, and they know it.", "{last}, by {was}. I counted four choruses. The trumpet counted five." },
      { "It is wet on the bridge tonight. Good. Stay off it and keep the window open.", "Somebody wrote in to ask what a walking bass is walking to. The deli, sir. It is always the deli.", "The heat is off in this studio. The band on the next side did not have that problem.", "My upstairs neighbour has asked me to say that he is also a listener, and has no choice.",
        "I was told to keep the talk short. I have been told that since I was seven.", "A caller says all of these tunes sound alike. A caller has been listening to his refrigerator.", "If you can hear a saxophone and your radio is off, that is my cousin, on Third Avenue, and he takes requests.", "The Halloran Building has a new flag. That is the news. We now return to the truth.", "They have fixed the clock in the terminal. I miss knowing what time it was not." },
      { "Here come {by}, and {next}. Hold on to your hat, or to somebody else's.", "Next, {next}. {by}. Do not try to whistle it in traffic.", "Five people in a room the size of a coat: {by}, {next}.", "This is {next}. If your foot does not move, see a doctor. {by}." } },
    { { "That was {was}, honey, and that was {last}. I had to put my coffee down.", "{last}. {was} sang that at my cousin's wedding. The wedding was off by the second verse.", "Mm. {was}. {last}. Some of you should call somebody.", "{was} with {last}. She does not raise her voice. She does not have to." },
      { "Take the plate back to your neighbour. It has been two weeks, and she counts them.", "If you are driving over the bridge, somebody at home is keeping it warm. If nobody is, I am.", "Mr. Alvarez on the second floor is ninety today. He says that the secret is stairs.", "I see all of you in the laundromat pretending not to sing. Sing.",
        "Whoever lost one red glove at the Seventh Street station: it is on the railing. Your hand must be cold.", "A young man asks how to say he is sorry. You start with the word sorry, baby, and then you stop.", "It is going to rain, my knee tells me. My knee has never worked for the weather bureau, and it shows.", "We do not take requests after ten. We take confessions.", "Eat something. I can hear you not eating." },
      { "Now move over. Here is {by}, with {next}.", "This one is for whoever is still up washing dishes. {next}. {by}.", "Close the window, open the door. {by}. {next}.", "I am not going to say anything about {next}. Just listen to what {by} did with it." } },
    { { "{last}! {was}! I have lost an earring and I am not looking for it.", "That was {was}, and {last}, and my left shoe.", "Somebody check on the ceiling. {was} just went through it with {last}.", "{last}. We played it twice yesterday. We regret nothing. {was}!" },
      { "The coat check is full. We are putting coats on people now.", "To the gentleman in the white suit on the Kings Ferry: we saw. All of us saw. Magnificent.", "It is a Tuesday somewhere. Not here. Here it is never a Tuesday.", "Our mirror ball has been cleaned. It took two men, a ladder, and an argument.",
        "If you are stuck in a cab, dance from the waist up. The driver has seen worse.", "The management asks you not to dance on the turnstiles. The management has clearly never tried.", "The dress code is: a dress. Or not. The code is loose.", "A caller asks when we close. Darling. What a sad question.", "The bridge is lit tonight. I like to think it is for me." },
      { "Shoes on! {by}! {next}!", "Here is {next}. {by} says to stretch first.", "It starts with the drums, and then you are lost. {next}, from {by}.", "Take somebody's hand. Anybody's. {by}, {next}." } },
    { { "That was {last}. {was} made it on a machine with two broken keys.", "{was}. {last}. The crackle is real. So is the cat, at the end.", "{last}, by {was}. It is a loop. So is everything, if you think about it. Do not think about it.", "Yeah. {was}. {last}." },
      { "The bodega cat on my corner has had kittens. That is the whole news.", "Somebody left soup outside the studio door. Thank you. We will need the pot explained.", "I said good morning to a pigeon today. It is that kind of a week.", "If your upstairs is loud, sample it.",
        "It is three in the morning in at least one of you.", "Drink some water. That is my entire advice segment.", "We got a letter that says turn it up, and one that says turn it down. They have the same address.", "The step is fixed. I still jump it. You will too.", "Buses are running. Mostly past me." },
      { "Next one is {next}. {by}. Head down, hood up.", "This is {by}. It is called {next}. Nobody knows why.", "{next}. {by}. Good for walking home the long way.", "Low lights. {by}. {next}." } },
    { { "Eso! {last}! {was}, in one breath, and the conga player had a cold!", "That was {was} with {last}. The lady on the fourth floor is applauding with a pan.", "{last}! Somebody tell {was} that the police liked it too.", "{was}, my people. {last}. I burned the rice, and I do not care." },
      { "The laundry is dry on this roof, so if one of these shirts is yours, come up. Bring your hips.", "My mother is listening. Hello, Mami. Yes, I ate. No, not enough.", "They say there will be wind tonight. Hold on to your hat, your wife and your antenna.", "A man wants to know how to find the one. Do not look for it, my friend. It finds you.",
        "The dominoes on 14th Street go into the third day. Nobody has been hurt. Nobody has slept, either.", "The train is late, so dance on the platform. It comes faster. This is science.", "To whoever is grilling two roofs over: we can smell it, and we are coming.", "Hamilton Green, Sunday, bring a drum. If you do not have a drum, bring a chair. It is the same thing.", "I have been told that I shout. This is not shouting. THIS is shouting." },
      { "And now move the table! {by}! {next}!", "{next}, with {by}. If you are driving, pull over. Be responsible.", "Listen to the piano on this one, how rude it is. {by}, {next}.", "Two bars and you will know. {by}. {next}. Vamos!" } },
    { { "{last}, played by {was}. The cellist has asked not to be told how long it was.", "We heard {last}. The performers were {was}, and a chair that creaks in the slow part.", "That was {was}, in {last}. Nobody coughed. I thought you should know.", "{last}. I have always felt that it ends too soon, and always at the same place. {was}." },
      { "A listener asks what the second violin does. He listens. Somebody has to.", "It is raining on the skylight, in three-four time, approximately.", "The museum is open until six. The bench in front of the harbour picture is free on most weekdays.", "I am asked to announce that a grey umbrella was left in the reading room. It is raining. Somebody must know.",
        "We have received a complaint about the pauses. They are part of the music. This one was not.", "A gentleman writes that he falls asleep to this programme. I take it as it was meant.", "The bells you may hear at the hour are St Aldric's. They are not in the score, but they are usually in key.", "My colleague on the roof has asked me to dance. I have told him that I shall consider it until March.", "Turn your lamp a little to the left. There. That is better." },
      { "And now {next}. The players are {by}.", "There follows {next}. Do give the slow bars time; they have nowhere else to be. {by}.", "{by} will now play {next}. I shall sit down.", "Here is {next}. It begins before you notice. {by}." } },
    { { "{last}. {was}.", "That was {last}. Or it still is.", "{was} left that one running and went for a walk. {last}.", "It ended a while ago. {last}." },
      { "The last train has gone. The next one is the first.", "Somewhere a man is washing a very long floor.", "All stations are quiet. One of them is lit.", "If you are awake for a good reason, good. If not, also good.",
        "The river is going the other way now. It does that.", "There is a light on in the Vandermeer, forty-first floor. There usually is.", "You can turn this down as far as you like. It does not mind.", "Nobody has called. The telephone is a comfort all the same.", "It is ten past four. It is often ten past four." },
      { "{next}.", "This is {by}. {next}. It takes its time.", "Next, or soon: {next}.", "{by}, and a window, slightly open. {next}." } } };

// Advertisements: who for, who reads it, and what.
struct Advert { const char* shop; bool woman; const char* line[4]; };
const Advert kAdverts[] = {
    { "Olmo Deli & Grocery", false, { "Are you hungry? You are hungry. Olmo Deli.", "A hero as long as your arm. We measured. It was my arm.", "Olmo Deli and Grocery. The coffee is hot, the beer is cold, and the cat is not for sale." } },
    { "Three Brothers Deli", false, { "Three Brothers Deli. There are four of us.", "We argue about the mustard so that you do not have to.", "Three Brothers. Ask for the other one." } },
    { "Night Owl Deli", true, { "Four in the morning. You want soup. Do not ask yourself why.", "Night Owl Deli never closes. We lost the key in the spring and it worked out.", "Night Owl. We are up anyway." } },
    { "Silver Spoon Diner", true, { "Breakfast all day at the Silver Spoon Diner.", "We asked what you call it at six in the evening. We call it breakfast.", "Two eggs, any way you like, as long as it is fried. The Silver Spoon." } },
    { "Moonrise Diner", true, { "He has a booth. He has pie. He has nobody to argue with about the bill.", "Moonrise Diner. Sit with us. We will argue." } },
    { "Sal & Nina Pizza", false, { "Sal makes the dough. Nina makes the sauce. Neither will tell the other how.", "Thirty-one years, one slice at a time. Fold it. We are watching.", "Sal and Nina Pizza. They are very happy, thank you for asking." } },
    { "Uncle Peppe Pizza", false, { "Uncle Peppe is nobody's uncle. We looked into it.", "But the pizza is real. Uncle Peppe Pizza. Do not call him that to his face." } },
    { "Kettle & Crane", true, { "Our beans are from one hill. From one side of the hill. The left.", "You may have milk in it. We will say nothing. You will notice us saying nothing.", "Kettle and Crane Coffee." } },
    { "Paper Lantern Coffee", true, { "Paper Lantern Coffee. Small tables, large cups.", "Stay as long as you like. The chairs have been chosen so that you will not." } },
    { "Mrs. Adler Bakery", true, { "Mrs. Adler has been up since two. She would like you to know that.", "Rye, rolls, and a look over the glasses, all fresh each morning.", "Mrs. Adler Bakery. Take a number. Not that number." } },
    { "Flour & Salt", false, { "Flour. Salt. Water. Time. We have left out the talking.", "Flour and Salt. Bread." } },
    { "Kilbride Tavern", false, { "The Kilbride has had the same dartboard since the war. Nobody will say which.", "Come in, sit down, lose the thread of what you were saying.", "Kilbride Tavern. The stool on the end is taken. It is always taken." } },
    { "The Eleventh Hour", true, { "One more? It is what we are called.", "The Eleventh Hour. Ales, spirits, and second thoughts." } },
    { "Aldo's Barber Shop", false, { "What will it be? Aldo knows what it will be.", "Haircut and shave. Opinions are free, and you cannot have a haircut without them.", "Aldo's Barber Shop. He once cut a judge. He is over it." } },
    { "Round & Round Laundry", true, { "Where does the other sock go? We have it. We have all of them.", "Round and Round Laundry. Ask at the desk. Bring the first sock." } },
    { "Iron Bell Boxing Club", false, { "You are soft. It is all right. We have a rope, a bag and a man called Gus.", "Iron Bell Boxing Club. The first lesson is stairs." } },
    { "Post Time Betting", false, { "Somebody is going to win this race. It has happened before.", "Post Time Betting. Please bring only what you were going to lose anyway.", "Post Time reminds you that the horse does not know your name." } },
    { "Foxed Page Books", true, { "Foxed Page Books. Forty thousand volumes and one ladder.", "We can find any book in a week. If it is on the top shelf, two.", "Foxed Page. The one you lent out in college is here. It has your name in it." } },
    { "Harrow Street Books", false, { "Harrow Street Books is not on Harrow Street. There is a book about why.", "It is on the top shelf." } },
    { "B-Side Records", false, { "Everybody knows the hit. Turn it over.", "B-Side Records. If you hum it, we have it. If you dance it, we have it and we will watch." } },
    { "Needle & Groove", true, { "Needle and Groove. We will not judge what you buy.", "We will put it in a plain bag. That is all we will say." } },
    { "Marlow & Finch", true, { "A suit should fit like an alibi.", "Marlow and Finch. Mens, womens, and one cape, reduced." } },
    { "Plain Coat Co.", false, { "It is a coat.", "It is plain.", "Plain Coat Company. This has cost us less than any other advertisement on this station." } },
    { "Sole Survivor Shoes", false, { "This city has eleven thousand stairs, and you are wearing those?", "Sole Survivor Shoes. Your feet called. They were crying." } },
    { "Rosen Flowers", true, { "You know what you did.", "Rosen Flowers. Open late." } },
    { "The Green Hour", true, { "Roses say love. Lilies say sorry. A cactus says that you have met.", "The Green Hour. Fresh cut daily. The cactus we leave alone." } },
    { "Mertz & Son Hardware", false, { "Mertz and Son Hardware. Mertz is out. I am the son. I am sixty-eight.", "If we do not have it, you do not need it. If you do need it, it is in the back, and so is Mertz." } },
    { "Handy Corner Hardware", true, { "It only wants a tap with a hammer. That is how it began.", "Handy Corner Hardware. We also sell the wall." } },
    { "Three Globe Pawn", false, { "Everybody has a trumpet they are not playing.", "Three Globe Pawn. We will look at it, we will sigh, and we will name a figure." } },
    { "Goodwell Pharmacy", true, { "Side effects may include feeling well, and telling people about it.", "Goodwell Pharmacy. Prescriptions, bandages, and a chair to sit on while you wait." } },
    { "Loose Wire Electronics", false, { "Is it broken? Did you hit it? Did you hit it on the left side?", "Loose Wire Electronics. We hit things professionally." } },
    { "Crazy Voltage", false, { "These prices are CRAZY! The owner is quite calm! He did the arithmetic!", "Crazy Voltage! Televisions, radios, cameras! He is lying down now!" } },
    { "Depot Army & Navy", false, { "Boots that have been somewhere. Coats that would rather not talk about it.", "Depot Army and Navy. If it rains, you were warned, by us, just now." } },
    { "Tannery Market", true, { "Fish, flowers, and forty people who knew your grandmother.", "Tannery Market. Under the clock. Rosa says that you look thin." } },
    { "the Kings Ferry", true, { "The Kings Ferry crosses the river every day, in all weathers, so far.", "Come aboard. There is a rail to hold. Captain Lindqvist recommends the rail." } },
    { "the Evening Lantern", true, { "All the news that would fit, and one hole where the best of it goes.", "The Evening Lantern. Final edition. Ten cents, or whatever you have." } } };
constexpr int kAdvertCount = (int)(sizeof kAdverts / sizeof kAdverts[0]);

// Spelling to vowels, near enough for a hum.
int vowelOf(char a, char b) {
    switch (a) {
    case 'a': return b == 'i' || b == 'y' ? VowelE : b == 'u' || b == 'w' ? VowelO : VowelA;
    case 'e': return b == 'e' || b == 'a' ? VowelI : VowelE;
    case 'i': case 'y': return VowelI;
    case 'o': return b == 'o' ? VowelU : VowelO;
    default:  return VowelU;
    }
}
bool isVowel(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'; }

// Seconds a line takes to say: by the syllable, with a stop at each mark.
struct Syllable { float at, len; int vowel; float up; };
float speak(const std::string& text, std::vector<Syllable>* out) {
    float t = 0;
    const float all = (float)std::max<size_t>(text.size(), 1);
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = (char)std::tolower((unsigned char)text[i]);
        if (c == '.' || c == '!' || c == '?') { t += 0.34f; continue; }
        if (c == ',' || c == ':' || c == ';' || c == '-') { t += 0.16f; continue; }
        if (c == ' ') { t += 0.045f; continue; }
        if (std::isdigit((unsigned char)c)) { if (out) out->push_back({ t, 0.17f, VowelE, 0.0f }); t += 0.21f; continue; }
        if (!isVowel(c)) { t += 0.022f; continue; }
        const char next = i + 1 < text.size() ? (char)std::tolower((unsigned char)text[i + 1]) : ' ';
        const bool mute = c == 'e' && !std::isalpha((unsigned char)next) && i > 1 && !isVowel((char)std::tolower((unsigned char)text[i - 1]));
        if (mute) continue;
        // A question goes up at the end; everything else comes down.
        const size_t stop = text.find_first_of(".!?", i);
        const bool asks = stop != std::string::npos && text[stop] == '?', ends = stop != std::string::npos && stop - i < 7;
        const float len = ends ? 0.19f : 0.115f;
        if (out) out->push_back({ t, len, vowelOf(c, next), (ends ? (asks ? 4.0f : -3.0f) : 0.0f) - 2.0f * (float)i / all });
        t += len + 0.012f;
        while (i + 1 < text.size() && isVowel((char)std::tolower((unsigned char)text[i + 1]))) ++i;
    }
    return t;
}

void talkShape(Piece& p, int st, uint32_t seed, const Piece& like) {
    const StationDef& d = station(st);
    p.style = d.style; p.seed = seed;
    p.key = like.key; p.minor = like.minor; p.meter = like.meter; p.tempo = like.tempo; p.swing = like.swing; p.pair = like.pair;
    p.room = like.room; p.dust = like.dust; p.air = like.air;
    p.title = d.name; p.by = d.host;
}
void timeLines(Piece& p, float lead, float after) {
    float t = lead;
    for (Line& l : p.lines) { l.at = t; l.len = speak(l.text, nullptr); t += l.len + 0.30f; }
    p.tail = 0.8f;
    const float bar = 60.0f * (float)p.meter / p.tempo;
    p.sections.clear();
    lay(p, { { "talk", std::max((int)std::ceil((t + after) / bar), 2) } });
}
}

int advertCount() { return kAdvertCount; }

std::string pieceTitle(Style s, uint32_t seed) {
    Rng r(seed * 2246822519u + 11u);
    const Names& n = kNames[(int)s];
    std::string t = r.pick(n.pattern);
    // Both at once: a word may have a digit in it.
    const std::string one = r.pick(n.one), two = r.pick(n.two);
    std::string out;
    for (char c : t) out += c == '1' ? one : c == '2' ? two : std::string(1, c);
    return out;
}
std::string pieceBand(Style s, uint32_t seed) { Rng r(seed * 3266489917u + 5u); return r.pick(kNames[(int)s].band); }

Piece planTalk(int st, uint32_t seed, const Piece& before, const Piece& after) {
    Piece p;
    Rng r(seed);
    talkShape(p, st, seed, after);
    p.kind = ItemKind::Talk;
    const Chat& c = kChat[st];
    const StationDef& d = station(st);
    auto say = [&](const char* text) {
        std::string t = put(text, "{next}", after.title);
        t = put(put(put(t, "{by}", after.by), "{last}", before.title), "{was}", before.by);
        // A sentence may begin with a band that begins with a small letter.
        for (size_t i = 0; i < t.size(); ++i) if ((i == 0 || (i > 1 && t[i - 1] == ' ' && std::string(".!?").find(t[i - 2]) != std::string::npos))) t[i] = (char)std::toupper((unsigned char)t[i]);
        p.lines.push_back({ 0, 0, false, d.host, t });
    };
    say(r.pick(c.after));
    say(r.pick(c.aside));
    if (r.chance(0.5f)) p.lines.push_back({ 0, 0, false, d.host, std::string("This is ") + d.name + ". " + d.line });
    say(r.pick(c.before));
    timeLines(p, 0.5f, 0.2f);
    return p;
}
Piece planAdvert(int st, uint32_t seed) {
    Piece p;
    Rng r(seed);
    // The advertisement has music of its own, from anywhere.
    const Advert& a = kAdverts[r.below(kAdvertCount)];
    const Style other = (Style)r.below(kStations - 1);
    talkShape(p, st, seed, planPiece(other, seed));
    p.kind = ItemKind::Advert; p.style = other; p.dust = 0;
    p.title = a.shop; p.by = "advertisement";
    for (const char* l : a.line) if (l) p.lines.push_back({ 0, 0, true, a.shop, l });
    p.form = a.woman;
    timeLines(p, 0.45f, 0.1f);
    return p;
}
Piece planJingle(int st, uint32_t seed) {
    Piece p;
    const StationDef& d = station(st);
    talkShape(p, st, seed, planPiece(d.style, seed));
    p.kind = ItemKind::Jingle;
    p.minor = d.style == Style::Beats || d.style == Style::Ambient;
    p.key = (int)(uint32_t)(st * 5) % 12;
    p.meter = 4;
    p.sections.clear();
    p.lines.push_back({ 0.3f, 0, false, d.name, std::string(d.name) + ". " + d.line });
    lay(p, { { "jingle", d.style == Style::Ambient ? 2 : p.tempo > 150.0f ? 4 : 2 } });
    p.tail = 1.0f;
    p.lines[0].len = (float)p.seconds() - 0.9f;
    return p;
}

void writeTalk(Piece& p, int st) {
    p.notes.clear(); p.parts.clear();
    const StationDef& d = station(st);
    if (p.kind == ItemKind::Jingle) {
        // The station's five notes, by whoever plays there, and voices on the last.
        writeBed(p, 0.55f);
        Score s(p, 0x1166u);
        static const Ins kWho[kStations] = { Ins::Trumpet, Ins::Rhodes, Ins::Strings, Ins::Vibes, Ins::Horns, Ins::Violin, Ins::Bell };
        const int lead = s.add(kWho[st], 0.85f, 0.1f, 0.35f), choir = s.add(Ins::Choir, 0.60f, 0.0f, 0.35f);
        const float step = s.barBeat(p.bars()) / 8.0f;
        const int key = 1 << p.key, scale = p.minor ? 0x5AD : 0xAB5, mask = ((scale << p.key) | (scale >> (12 - p.key))) & 0xFFF;
        const float base = Score::snap(68, key);
        for (int i = 0; i < 5; ++i) {
            const float q = d.logo[i] ? Score::move(base, mask, d.logo[i]) : base, l = i == 4 ? 3.6f * step : 0.9f * step;
            s.put(lead, step * (float)i, l, q, 0.9f);
            if (i == 4) for (float k : { -5.0f, 0.0f }) s.put(choir, step * 4.0f, l, Score::snap(q + k, mask), 0.8f, VowelA);
        }
        s.finish();
        return;
    }
    writeBed(p, 0.34f);
    Score s(p, 0x7A1Cu);
    const bool advert = p.kind == ItemKind::Advert, woman = advert ? p.form != 0 : d.woman;
    const float base = advert ? (woman ? 57.0f : 46.0f) : d.pitch;
    const int mouth = s.add(Ins::Mouth, d.style == Style::Ambient && !advert ? 0.75f : 1.05f, 0.0f, 0.06f);
    const float beats = p.tempo / 60.0f;
    std::vector<Syllable> said;
    for (const Line& l : p.lines) {
        said.clear();
        speak(l.text, &said);
        for (const Syllable& y : said) s.put(mouth, (l.at + y.at) * beats, y.len * beats, base + y.up + s.r.in(-1.2f, 1.6f), s.r.in(0.65f, 0.9f), y.vowel);
    }
    s.finish();
}

// ---- the running order ----------------------------------------------------------------------
// Eleven things, over and over, and no two of them alike.
uint32_t Guide::seedOf(int st, int index) { Rng r((uint32_t)(st + 1) * 7919u + (uint32_t)index * 104729u); return r.next(); }
ItemKind Guide::kindOf(int index) {
    static const ItemKind kOrder[11] = { ItemKind::Music, ItemKind::Talk, ItemKind::Music, ItemKind::Jingle, ItemKind::Music, ItemKind::Advert, ItemKind::Advert, ItemKind::Music, ItemKind::Talk, ItemKind::Music, ItemKind::Advert };
    return kOrder[((index % 11) + 11) % 11];
}
Piece Guide::plan(int index) const {
    const uint32_t seed = seedOf(m_station, index);
    switch (kindOf(index)) {
    case ItemKind::Talk:   return planTalk(m_station, seed, planPiece(cityradio::station(m_station).style, seedOf(m_station, index - 1)), planPiece(cityradio::station(m_station).style, seedOf(m_station, index + 1)));
    case ItemKind::Advert: {
        Piece p = planAdvert(m_station, seed);
        // Not the same shop twice in a row.
        if (kindOf(index - 1) == ItemKind::Advert)
            for (uint32_t k = 1; p.title == planAdvert(m_station, seedOf(m_station, index - 1)).title; ++k) p = planAdvert(m_station, seed + k);
        return p;
    }
    case ItemKind::Jingle: return planJingle(m_station, seed);
    default:               return planPiece(cityradio::station(m_station).style, seed);
    }
}
double Guide::length(int index) const { return (double)plan(index).samples() / (double)kRate; }
Guide::Spot Guide::at(double clock) {
    const double t = std::fmax(clock, 0.0) + joined(m_station);
    if (!m_known || t < m_at.start) { m_at = Spot{}; m_at.length = length(0); m_known = true; }
    while (t >= m_at.start + m_at.length) { m_at.start += m_at.length; m_at.length = length(++m_at.index); }
    Spot out = m_at;
    out.start -= joined(m_station);     // told by the caller's clock
    return out;
}

} // namespace cityradio
} // namespace pm
