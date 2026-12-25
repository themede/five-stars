// PhoneAppsNews.cpp - what the city desk makes of the player, and of days when nothing happens.
// See PhoneApps.h. All of it is invented.
#include "PhoneAppsPen.h"

namespace pm {

const std::vector<PhoneReport>& phoneReports() {
    static const std::vector<PhoneReport> all = {
        { "busted:1", "Newcomer meets police", "A person with good shoes was helped into the back of a police car yesterday. Officers called it routine. The person called it a misunderstanding. Both had the same car in mind." },
        { "busted:3", "Same shoes, same car", "Police have for the third time arrested somebody whom they now greet by name. The cell at Midtown has been given a cushion." },
        { "busted:8", "Eighth arrest in a row called a coincidence", "\"We do not have favourites,\" said a spokesman, holding the door. This paper counts %d arrests. The cushion has been replaced." },
        { "wasted:1", "Pedestrian repaired", "Doctors have put back together somebody who came in in several opinions. The patient left on foot and was seen crossing against the light." },
        { "wasted:5", "Hospital names bed", "After a fifth visit a bed on the second floor has been named after its most regular guest. Flowers are from the ward." },
        { "lost:3", "Pursuit ends in traffic", "A police pursuit through Midtown ended when everybody involved got stuck behind the same delivery van. The van driver has asked for it to be known that he was signalling." },
        { "moststars:4", "Helicopter up, washing down", "A police helicopter flew so low over the East Side on Tuesday that four lines of washing are missing. Residents are asked to look at what their neighbours are wearing." },
        { "cab.done:1", "New driver finds address", "A cab driver on his or her first day took a passenger to the place the passenger had asked for. The passenger was visibly moved." },
        { "cab.done:10", "Cab driver silent for whole journey", "For the tenth time a passenger has reported a cab in which nothing was said about the mayor. The company is looking into it." },
        { "cab.done:25", "Twenty-five fares, one cab", "\"I left my hat in it and it came back,\" says a satisfied customer. \"It came back brushed.\"" },
        { "courier.done:5", "Parcel arrives", "A parcel that was expected on Wednesday came on Wednesday. The addressee was out, as nobody had thought it possible." },
        { "courier.done:20", "Courier known to dogs", "Every dog between the river and Fifth Avenue has stopped barking at a certain courier. The dogs could not be reached for comment." },
        { "papers.done:3", "This paper thrown well", "The Lantern has been landing on the right steps lately. We say this without pride, but we have moved the piece up." },
        { "bus.done:3", "Bus on time, twice", "Passengers on a crosstown bus arrived when the timetable said that they would. Several got off a stop early to think about it." },
        { "bus.done:10", "Bus driver waits for running man", "He had stopped running by then and was pretending that he had never wanted it. The driver waited all the same." },
        { "tow.done:5", "Five fewer cars at the hydrant", "The fire brigade thanks an unknown driver with a hook. The owners of the cars have also asked for a name." },
        { "guide.done:3", "Visitors shown correct building", "A party of visitors was yesterday told the right name of every tower they pointed at. One of them wept. He had been here before." },
        { "photo.done:3", "Pictures in this paper now in focus", "Readers have written to ask what has changed. We have bought some pictures from somebody who stands still." },
        { "race.done:1", "Street race disturbs only everybody", "Several cars in a hurry went through several streets last night. The one in front was going no faster than the others, says a witness, only sooner." },
        { "race.done:6", "Residents sleep through sixth race", "\"One gets used to it,\" says Mrs Pell of 4th Street. \"It was the quiet on Sunday that woke me.\"" },
        { "trial.done:3", "Record on River Drive", "Somebody has crossed the bridge and come back in less time than it takes to boil an egg. The egg, supplied by this paper, was raw." },
        { "harbour.done:3", "Harbour quieter than feared", "Three boats came in without touching anything. A pilot of thirty years took off his cap, looked into it, and put it on again." },
        { "cards.done:5", "Winning streak at back table", "A player who sits very straight has won again in a room we may not name. The room is asking for its stools back." },
        { "found:10", "Lost things found", "Ten things that nobody had missed have been found by one person. The lost property office has asked for a day off." },
        { "found:25", "Finder finds more", "\"They look behind things,\" says an official. \"We had never thought of that.\" The tally stands at %d." },
        { "reputation:100", "A name begins to get about", "One hears it at counters and on platforms: ask that one, that one turns up. We print it here so that it cannot be said we did not know." },
        { "swims:1", "Bather in river", "A person was seen swimming in the East River. The river has issued no statement." },
        { "swims:10", "River regular", "The person in the river is there again. The ferry has begun to ring its bell in greeting, or in warning. With the captain it is hard to tell." },
        { "highest:200", "Figure on tower", "Office workers on a high floor report that somebody was standing outside, above them, looking at the view. The window is to be cleaned." },
        { "places:10", "Newcomer has seen more than residents", "Ten sights in and still walking. Most people who were born here have seen four, says the visitors' bureau, and two of those by accident." },
        { "places:30", "Thirty sights, no postcard", "\"I keep meaning to go,\" says every single person we asked." },
        { "driven:100", "A hundred kilometres, one parking space", "A driver has covered a hundred kilometres within the city limits. Of these, sixty were in search of somewhere to stop." },
        { "photo.found:12", "Amateur sees twelve things", "An amateur with a telephone has photographed a dozen of the city's sights and one of its rats. The rat came out best." },
        { "photo.stars:90", "Exhibition considered", "The Ashgrove Museum of Art has asked to see some pictures of pigeons. This has not happened before." },

        { "story.hole", "A word about page one", "Attentive readers will have seen a white space on page one. It is not a mistake. It is where something goes as soon as we know what." },
        { "story.nunn", "Library clock stopped, library denies hurry", "The clock of the Aldersey Library shows ten past four and has done so since last week. \"It is right twice a day,\" says the librarian. \"Can you say the same?\"" },
        { "story.rosa", "Third clock at ten past four", "The market clock has joined those of the terminal and the library. Flower sellers are giving the time by the sun and rounding up." },
        { "story.ferry", "Ferry clock stops, captain unsurprised", "\"I have been expecting it since I was a girl,\" says Captain Lindqvist of the Kings Ferry, which sailed four minutes late or early." },
        { "story.grey.hat", "Hats", "A shop on the West Side has sold four identical grey hats to four gentlemen who came in together and did not know each other." },
        { "story.winding", "Two clocks restart", "Two of the city's stopped clocks are going again. Nobody has sent a bill. The city has set up a committee to find out who should be thanked, and to stop him." },
        { "story.petition", "Nine hundred names", "The stallholders of Tannery Market have handed in a petition with nine hundred names. It took two men to lift it and one Rosa Delmar to write it." },
        { "story.front.page", "The hole is filled", "Our page one is complete for the first time in weeks. Readers who had got used to writing their shopping lists there are asked to use the margin." },
        { "story.third.line", "Model shown in lobby", "Crake and Vesper have shown a model of their plans. It has very small trees and no market. A spokesman says the market has been left out for reasons of scale." },
        { "story.six.tuns", "Six barrels, all empty", "A search of the cellar under Tannery Market has turned up six barrels, a glove and an old smell. The stallholders have no idea what anybody was looking for, and said so in chorus." },
        { "story.city.crake", "The city against Crake", "Judge Orme came back after lunch, as announced. She read the Hour Charter aloud, all of it, including the part about the goose. Crake and Vesper will consider their position." },
        { "story.lights", "Lights seen under Fifth Avenue", "Passengers between Terminal and Hamilton Green report a lit platform where there is a wall. The railway says that it is leaves on the line." },
        { "story.last.page", "Midnight, seven times", "Seven clocks struck twelve last night, all together, for the first time since anybody wrote it down. This paper has nothing to add, and ten past four is no longer free." },
        { "story.s.umbrella", "Umbrella reunited", "An umbrella of sentimental value has gone back to its owner. It rained at once, as if it had been waiting." },
        { "story.s.dog", "Fifth dog found", "All dogs that left Hamilton Green yesterday morning have come home. One of them went by cab." },
        { "story.s.sax", "Saxophone heard to finish", "A musician whom commuters know for the first half of a tune has played the second half. Several missed their trains." },
        { "story.s.boat", "Small boat, large pond", "A model boat has crossed the pond in the park against the wind. Its captain is seven, and wants it to be known that there was a plan." },
        { "story.s.chess", "Game in park resumes", "A game of chess by the bandstand has gone on after a break of some years. White has moved. Black is thinking about it." } };
    return all;
}

const std::vector<PhoneFiller>& phoneFiller() {
    static const std::vector<PhoneFiller> all = {
        { "Pigeon enters bank, leaves", "Nothing is missing. The branch at 7th Street has asked staff not to feed anybody who has not got an account." },
        { "Escalator admits defeat", "The escalator at Cathedral station is now officially a staircase. A ribbon was cut. The Mayor walked up it and had to sit down." },
        { "Man finds parking space", "He has decided to stay. Neighbours bring him hot meals and news of his family." },
        { "Committee on noise cannot hear itself", "The meeting was put off because of drilling. The drilling was ordered by the committee on drilling, which could not be reached." },
        { "Bagel dispute settled", "Two bakeries on the same corner have agreed that both are the oldest. The one with the longer queue agreed first." },
        { "Statue cleaned, turns out to be somebody else", "For ninety years the city has laid a wreath before the wrong general. His family has sent a card." },
        { "Traffic light stuck on green", "Drivers on 9th Street describe three minutes of joy, followed by the usual." },
        { "Lift between floors for good conversation", "Four strangers stuck in the lift of the Vandermeer Building have asked for another ten minutes. Two of them are now engaged to be partners in a laundry." },
        { "Weather bureau apologises for Tuesday", "It was meant for Wednesday. Residents who enjoyed it may keep it." },
        { "Rat seen with whole pizza", "Residents applauded. The rat, which was in a hurry, did not stop." },
        { "Restaurant removes fork from menu", "The new place on Fifth serves everything on slates. Guests are asked not to write on them." },
        { "Tree planted, sat on", "A young tree on 12th Street has been given a fence, and the fence has been given a sign, and the sign has been leaned on." },
        { "Twins meet on same train", "They had left the same house four minutes earlier by different doors. \"He looked familiar,\" says one of them." },
        { "Theatre loses its quiet matinee", "The two o'clock performance for people who cough is sold out until the spring." },
        { "Hot dog price steady", "Economists speak of the last fixed point in a turning world. The man with the cart speaks of mustard." },
        { "Doorman retires after one last door", "He held it for forty-four years. When he left, nobody knew how it worked." },
        { "Lost glove has admirer", "Somebody has hung the red glove on 16th Street a little higher, and given it a scarf." },
        { "Museum hangs picture upside down", "Attendance doubled. It will be put right as soon as the painter can say which way that is." },
        { "Office plant outlives office", "The firm has moved out of the twelfth floor. The plant has the corner room, and the lease." },
        { "Lady returns to queue she left in spring", "They had kept her place. She is now third." },
        { "Snow plough practises", "A plough was seen going up and down River Drive in fine weather. The driver says it is about the muscle memory." },
        { "Tenants' meeting elects cat", "It was the only candidate who had not spoken. Its first act was to leave." },
        { "Singer asks for silence, gets it", "The audience at the Mirror did not come back after the interval. She says that it was her best evening." },
        { "Barber gives same haircut to whole block", "\"They asked for the usual,\" he explains. It was not said whose." },
        { "Newspaper kiosk sells out of umbrellas", "It has never sold a newspaper on a wet day. The owner has given up saying so." },
        { "Water tower inspected, full of water", "Inspectors on the roofs of the West Side have had their worst fears confirmed. They will go up again in a year." },
        { "Taxi and bus agree to differ", "Both had right of way. Both still do. The corner of Third and 10th opens again tomorrow." },
        { "Chess player concedes to wind", "It took his bishop off the board and into the lake. Under the rules of the park the move stands." },
        { "New bench too comfortable", "The bench outside the Court House will be taken away for people to stand on it properly." },
        { "Pretzel seller changes corner", "He has moved forty steps south. Regulars have been told by letter." },
        { "Alarm clock industry worried", "With the drilling on Lexington now beginning at six, sales have dropped to nothing within a radius of four streets." },
        { "Goose blocks path in park", "It has been there since Friday. Runners go round it. One left a deposit of bread and has not been the same since." },
        { "Man reads terms and conditions", "He was found in his kitchen by relatives. He has agreed to nothing and is said to be resting." },
        { "Subway poem finished", "Somebody has written the last line under the poem at Orchard Row. The poet says it is better than hers and has asked to buy it." },
        { "Fire drill goes too well", "All six hundred employees left the Halloran Building in four minutes. None has come back." },
        { "Rooftop beehive files complaint", "Its keeper says that the bees dislike the new glass on Fifth: they keep meeting themselves." },
        { "City counts its steps", "There are two hundred and six on the way up from the old platform, or two hundred and seven. A second count begins on Monday." },
        { "Diner coffee finally cools", "A cup poured on Saturday could be drunk on Sunday. The waitress topped it up." },
        { "Tailor finds own tape", "It was round his neck. The shop had been closed for the search." },
        { "Weather vane points inwards", "The iron rooster on the Tavern has turned to face the bar. The landlord takes no blame." },
        { "Couple celebrates fifty years on hold", "They had rung the gas company as newlyweds. \"The music is nice,\" she says." },
        { "Juggler drops charges", "He then dropped two clubs and an orange. The case is closed." },
        { "Late edition early", "We regret the error, and are looking into how it was possible." },
        { "Violinist in tunnel earns more than orchestra", "The orchestra has asked which tunnel." },
        { "Window cleaner waves back", "After six years a clerk on the thirtieth floor has had her answer. She has bought a plant to have something to say." },
        { "Lost and found loses key", "Umbrellas can be seen through the glass. Owners are welcome to look." },
        { "Dog show won by man", "He had the shinier coat. The judges have asked for glasses." },
        { "Bridge painted, begins again", "The painters have reached the far end of Kings Bridge. They looked back, and went to fetch more paint." },
        { "Sandwich named after judge", "It comes after lunch." },
        { "Astronomer sees star", "It was a lamp on the Castellane Tower. He has written to it anyway." },
        { "Census taker counted", "He was at home for once. That makes one more of us." },
        { "Fog lifts, shows building", "The building has always been there, says its owner. Nobody had told the neighbours." },
        { "Laundry returns shirt with better buttons", "The customer has sent in the rest of his clothes, and an uncle." },
        { "Man on ledge was window box", "Firemen brought it down safely. It is a geranium." },
        { "Local clock right", "A reader writes to say that his is. We are glad for him." },
        { "Mime arrested, says nothing", "He has the right to it, and has used it. His lawyer was behind a wall that we could not see." },
        { "Old map found, city has moved", "By a metre and a half, to the left. Surveyors ask everybody to shuffle up." },
        { "Quiet carriage fight", "It was fought entirely in gestures. Witnesses could follow it very well." },
        { "Soup of the day unchanged since March", "\"It was a good day,\" says the cook." } };
    return all;
}

const char* phoneReason(const std::string& fact, bool income) {
    struct Why { const char* fact; const char* in; const char* out; };
    static const Why all[] = {
        { "cab.done", "Cab fares, less the garage", nullptr }, { "courier.done", "Small Errands, by hand", nullptr }, { "parcels.done", "Small Errands, parcels", nullptr }, { "bus.done", "Crosstown Buses, a shift", nullptr },
        { "papers.done", "Evening Lantern, the round", nullptr }, { "tow.done", "Reuben's yard, towing", nullptr }, { "guide.done", "Visitors, with tip", nullptr }, { "photo.done", "Evening Lantern, pictures", nullptr },
        { "race.done", "Cash, in an envelope", "A stake" }, { "trial.done", "A bet against the clock", nullptr }, { "harbour.done", "Pier 17, harbour work", nullptr }, { "finds.done", "Finder's reward", nullptr },
        { "cards.done", "Cards", "Cards" }, { "cards.failed", nullptr, "Cards" }, { "race.failed", nullptr, "A stake, lost" }, { "found", "Finder's reward", nullptr },
        { "bought", nullptr, "Across a counter" }, { "busted", nullptr, "City of New York, a fine" }, { "wasted", nullptr, "St Aldric's Hospital" }, { "cabs", nullptr, "A cab" }, { "trains", nullptr, "A token, subway" }, { "buses", nullptr, "Bus fare" } };
    for (const Why& w : all) if (fact == w.fact) return income ? w.in : w.out;
    if (income && fact.compare(0, 6, "story.") == 0) return "Evening Lantern, expenses";
    return nullptr;
}

} // namespace pm
