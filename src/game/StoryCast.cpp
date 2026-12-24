// StoryCast.cpp - the people of the story, what the notebook holds, the papers one
// can hold up to the eye. All names and all events are made up.
#include "Story.h"

namespace pm {

const StoryPerson& storyPerson(StoryWho w) {
    static const StoryPerson all[(int)StoryWho::Count] = {
        { "You", "legs of the Evening Lantern",
          "New in town, good shoes, no fixed opinions. Hired on a Tuesday because nobody else had come about the job.",
          "The one the clocks were waiting for, as it turned out.", "last.page", 0 },
        { "Constance Peel", "editor, the Evening Lantern",
          "Runs the last evening paper in the city from the fifth floor of a building shaped like a slice of pie. Counts words, including yours. Talks as if every line had to fit over two columns.",
          "Has kept a hole in page one for eleven nights. It is filled now, and she has started to miss it.", "last.page", 1 },
        { "Ambrose Tull", "keeper of clocks, retired",
          "Seventy-four, a brown coat, and a ring of keys the size of a dinner plate. Says good evening to clocks and waits to see if they answer. Always knows the time and is always sorry about it.",
          "Has wound the seventh clock every night since his mother could no longer manage the stairs.", "four.hundred", 14 },
        { "Josephine Abara", "motorwoman, night shift",
          "Drives the last train on Third Avenue and the first one under Fifth. Speaks the way the loudspeakers would if they were on your side. Has never in her life been in a hurry, because the timetable is.",
          "Slowed a train to walking pace through a station that does not exist, eleven nights running, and logged it as leaves on the line.", "the.doors", 5 },
        { "Percival Nunn", "librarian, the Aldersey Library",
          "Answers every question with a better one. Whispers out of doors, too. Knows where everything is and is unhappy about most of it.",
          "Sold the wording of the Hour Charter to Everett Crake for the price of a roof. The roof was never mended.", "librarian", 22 },
        { "Rosa Delmar", "cut flowers, Tannery Market",
          "Has the stall her grandmother had, and her grandmother's opinion of landlords. Tells you what flowers mean and what people mean, at the same price. Never lets a stranger leave without something in his hand.",
          "Got nine hundred names on a petition in one afternoon. Two hundred of them were customers she had been owed by.", "petition", 9 },
        { "Hedda Lindqvist", "captain, the Kings Ferry",
          "Expects every crossing to be the last. Has made about ninety thousand. Regards good weather as a trick.",
          "Agreed once that a thing had gone rather well, and has asked that this not be repeated.", "all.hands", 27 },
        { "Everett Crake", "of Crake and Vesper, property",
          "Beautiful manners and a very clean hat. Thanks people for things they have not agreed to yet. Calls a building an opportunity, and the people inside it a delay.",
          "Sent the paper a handwritten note of congratulation. The handwriting was his secretary's.", "last.page", 10 },
        { "Sergeant Theodora Banks", "police, Midtown",
          "Twenty-six years on the same feet. Is always about to eat something. Keeps a list of what is wrong with the day and has never got to the bottom of it.",
          "Finished a sandwich, sitting down, on the morning after. There were witnesses.", "last.page", 13 },
        { "Man in a grey hat", "nobody will say",
          "There are three or four of him. The hats are all from the same shop.", nullptr, nullptr, 12 },
        { "Judge Orme", "Part I, the Court House",
          "Will be back after lunch, says the card on the bench. It has said so for as long as anyone has worked there. She does, in fact, come back after lunch.", nullptr, nullptr, 17 },
        { "", "", "", nullptr, nullptr, 1 },
        { "", "", "", nullptr, nullptr, 2 } };
    return all[(int)w];
}

const StoryChapter& StoryScript::chapter(int n) {
    static const StoryChapter c[kChapters + 1] = {
        { "Ten Past Four", "Somebody is stopping the clocks of the city, one at a time, and always at the same minute." },
        { "The Keeper", "A man with a ring of keys, a station with no trains, and a clock that nobody ever counted." },
        { "Short Notice", "Six clocks are known. The paper knows of a seventh. So, soon, will others." },
        { "The Seventh Clock", "From one midnight to the next. That is all he needs." },
        { "The Evening Lantern", "goes to press at ten past four." } };
    return c[n < 1 ? 0 : n > kChapters ? kChapters : n - 1];
}

const std::vector<StoryClue>& StoryScript::clues() {
    static const std::vector<StoryClue> all = {
        { "tenpast",  "Ten past four", "The terminal clock stopped at ten past four. So did the one in the library, on another day. Clocks that break do not agree about when." },
        { "restart",  "They start again", "The stopped clocks do not stay stopped. A day or two later they are going again, and right to the minute. Nobody has sent a bill." },
        { "wound31",  "The winter of 1931", "Bound volumes of the Lantern: in January 1931 the city paid a keeper to go round seven clocks every night. The list names six of them." },
        { "keys",     "The man with the keys", "Old, brown coat, a ring of keys like a dinner plate. Seen at the market clock, the terminal and the library. Rosa says he bought a carnation and apologised to it." },
        { "freeride", "He rides for nothing", "Jo Abara lets the old man ride the elevated line without a ticket. She will say when he gets on. She will not say why." },
        { "greyhats", "Grey hats on the river", "Two men by the river walk count clocks as others count sheep: four down, two to go, and then the whole lot in one night." },
        { "light",    "A light in Cooper Gate", "The station under 23rd Street has been shut since the trains grew longer. From the window of a slow train one can see a lit clock on the platform. It is right." },
        { "timetable","A timetable of clocks", "The book the grey hat dropped has six clocks in it, with the hours when nobody is near them. It is printed for Crake and Vesper, property." },
        { "offer",    "An offer", "Everett Crake would like the paper to lose interest in clocks. He offers a great deal for very little, which is how one can tell what it is worth." },
        { "marks",    "Four hundred nights", "On a wall under Fifth Avenue somebody crossed off four hundred nights in fives. Edith Tull, who swept the station, and wound its clock when the city stopped paying for it." },
        { "seventh",  "The seventh clock", "It hangs in Cooper Gate and has never stopped. Ambrose Tull winds it every night, as his mother did. Nobody else knows that it is there. That is to say: nobody did." },
        { "mark410",  "What ten past four means", "It is the keepers' own sign. Hands set at ten past four say: found stopped, being seen to, back soon. The last train left Cooper Gate at ten past four." },
        { "reporter", "A page cut out", "The Hour Charter is in the county reports, or was. Somebody has taken the page out with a very sharp knife and, to judge by the edge, with regret." },
        { "midnight", "From one midnight to the next", "Josiah Harbeck left the city the ground under the market, the ferry house and the closed station, for as long as it keeps the hour. If all the clocks are silent for one whole day it goes back to his heirs." },
        { "heirs",    "Heirs, bought cheap", "Crake has bought the rights of the last Harbeck, a dentist in another state who thought it was about a garden." },
        { "painting", "Harbour, evening", "In the museum hangs a picture of the ferry house in 1881. In the window of it, very small, a man holds up a sheet with a seal. There was a second copy, and it was kept by the river." },
        { "office",   "The model in the lobby", "In the glass lobby at Thorne Plaza stands a model with no market in it, no ferry house, and a very tall tower on top of Cooper Gate." },
        { "catnote",  "The cat in the choir", "Sixty saints and one cat are carved in the choir of St Aldric's. The keepers left each other notes behind the cat. The last one says: the page is with D." },
        { "thirdline","A rumour of a third", "There is a third line. It is four hundred metres long, it runs from Cooper Gate to nowhere, and old Harbeck's money dug it. The tower cannot stand unless it is filled in." },
        { "nunn",     "What the librarian did", "Percival Nunn cut out the page and sold what it said. He kept the page itself out of the sale, because it was library property." },
        { "tun",      "D is always empty", "Six barrels in the market cellar, A to F. D has been empty for ninety years. It has a false bottom, and the charter itself was under it, with the seal on." },
        { "wholelot", "The whole lot in one night", "Every known clock stopped between midnight and one. They need to stay silent until the next midnight. They have forgotten one, or think that they have it." } };
    return all;
}

const std::vector<StoryPaper>& StoryScript::papers() {
    using K = StoryPaperKind;
    using P = StoryPicture;
    static const std::vector<StoryPaper> all = {
        { "ph.terminal", K::Photograph, "Harlan Terminal, the clock on the kiosk", "Stopped. Around it some four hundred people who know perfectly well what time it is.", "Your first picture for the Lantern. Peel: 'In focus. Good. Do it again.'", P::Clock, 4.1667f },
        { "keepers",     K::Ledger, "City of New York, Bureau of Public Time, January 1931",
          "Round of the keeper, nightly:\n1  Terminal\n2  Library\n3  Court House\n4  St Aldric's\n5  Tannery Market\n6  Ferry house\n7  as before", "Signed for the bureau: E. Tull. The bureau was closed in March. Nobody told the clocks." },
        { "ph.bridge",   K::Photograph, "Kings Bridge, from the river walk", "Two men in the lower left corner did not want to be in it.", "On the back, in Peel's hand: 'CROP? No. ENLARGE.'", P::Bridge },
        { "timetable",   K::Ledger, "Crake and Vesper, property. For internal use",
          "Terminal       03:50   guard at the far gate\nLibrary        04:00   nobody, ever\nMarket         03:30   before the fish\nCourt House    02:00   try the side door\nSt Aldric's    01:00   mind the ringers\nFerry house    04:40   the captain sleeps badly", "All six on one night. Then hold until midnight." },
        { "card",        K::Letter, "Everett Crake, Crake and Vesper", "Thank you so much for understanding.\n\nShould you ever tire of stairs, there is a desk here with a view of the river and very little on it.", "Fortieth floor. Ask for me by name; they will pretend to look." },
        { "ph.platform", K::Photograph, "Cooper Gate, the platform", "Tiles, dust, and one clock, going. It is the only thing down here that has been cleaned.", "Not printed. Not yet.", P::Platform },
        { "warrant",     K::Letter, "Midtown precinct. To whom it may concern, and to whom it may not", "Wanted for questioning: one elderly man, brown coat, keys. Suspected of interfering with public clocks.\n\nPlease be nice about it.", "Sgt. T. Banks, badge 2204, off duty since six o'clock and still here" },
        { "front.print", K::Front, "THE MAN WHO KEEPS THE HOUR",
          "For thirty-one years Ambrose Tull, 74, has gone round the clocks of this city by night, unpaid, and set them right. Somebody has been going round behind him. The Lantern knows who sent them. Turn to page two.", "THE EVENING LANTERN. Final edition. Ten cents, or whatever you have", P::Clock, 4.1667f },
        { "front.hold",  K::Front, "CLOCKS: EXPERTS BLAME DAMP",
          "An expert, who asked not to be named and will not be, has told the Lantern that the recent trouble with public clocks is due to damp. It is expected to pass. There is nothing more to be said about it, and the Lantern is not going to.", "THE EVENING LANTERN. Final edition. Ten cents, or whatever you have", P::None },
        { "letter.edie", K::Letter, "To the Editor, the Evening Lantern",
          "Dear Miss Peel,\n\nI am ninety-one and was the last ticket clerk at Cooper Gate. Edie Tull had a friend at the ferry who painted. If you want to know where the paper went, look at the picture, not at the frame.\n\nYou spelled carburettor wrong on Friday.", "Yours truly, Miss A. Voss, Third Avenue" },
        { "ph.painting", K::Photograph, "'Harbour, evening, the ferry late', 1881", "In the window of the ferry house, no bigger than a grain of rice, somebody holds up a page with a seal on it.", "Oil on canvas. The label does not mention the window.", P::Ferry },
        { "catnote",     K::Letter, "Found behind the ninth stall, under the cat", "A. -\n\nIf they ask, there is no page. If they ask nicely, there is still no page.\n\nThe page is with D, who is always empty.", "- E." },
        { "tunnelmap",   K::Ledger, "Harbeck Improvement Company, sheet 7 of 7",
          "COOPER GATE     built\nTANNERY MARKET  built above, not below\nKINGS FERRY     to follow\n\nLength driven: 1,312 feet.\nWork stopped by order of nobody in particular.", "In pencil: 'A third line is a promise. A promise is a kind of tunnel.' J.H." },
        { "nunn.letter", K::Letter, "To whom I have let down",
          "There were eleven buckets in the reading room that winter. He said that he only wished to know the wording. I told myself that a wording is a public thing.\n\nI should have asked him what the question was for. I ask everybody that.", "P. Nunn" },
        { "charter",     K::Letter, "The Hour Charter, 1881",
          "I, Josiah Harbeck, give this ground to the City for a market, a landing and a railway, to have and to hold for as long as she shall keep the hour in seven public places.\n\nBut should they all be silent from one midnight to the next, let it go back to mine; for a city that cannot tell the time has no business with my land.", "Witnessed by a ferryman, a florist and a sweeper" },
        { "ph.deck",     K::Photograph, "From the observatory, 254 m", "The whole of it. If one knows where to look there are six dark dials in it.", "The seventh does not show from up here. That is rather the point of it.", P::Tower },
        { "front.court", K::Front, "CITY MAY KEEP ITS GROUND, SAYS JUDGE",
          "Judge Orme needed nine minutes yesterday to find that one clock is enough. 'The charter says all of them,' she told counsel for Crake and Vesper. 'All is a short word. I suggest that you look it up.'", "THE EVENING LANTERN. Final edition. No hole", P::Clock, 12.0f },
        { "front.open",  K::Front, "NEXT STOP, COOPER GATE",
          "At one minute to midnight yesterday some two thousand people stood on a platform that is on no map and counted backwards. The clock struck twelve. A train stopped, for the first time in ninety years. It was, the motorwoman announced, on time.", "THE EVENING LANTERN. Final edition. No hole", P::Platform },
        { "crake.note",  K::Letter, "With compliments", "My warmest congratulations to everybody at the Lantern.\n\nOne must know when a thing is over. I did so admire the clocks.", "E. Crake. Dictated, not read" } };
    return all;
}

const StoryClue* StoryScript::clue(const std::string& key) {
    for (const StoryClue& c : clues()) if (key == c.key) return &c;
    return nullptr;
}
const StoryPaper* StoryScript::paper(const std::string& key) {
    for (const StoryPaper& p : papers()) if (key == p.key) return &p;
    return nullptr;
}

int StoryScript::find(const std::string& key) const {
    for (int i = 0; i < (int)missions.size(); ++i) if (key == missions[(size_t)i].key) return i;
    return -1;
}
const StoryScript& StoryScript::get() {
    static const StoryScript all = [] {
        StoryScript s;
        storyChapter1(s.missions);
        storyChapter2(s.missions);
        storyChapter3(s.missions);
        storyChapter4(s.missions);
        storyStreet(s.missions);
        storyStreetNight(s.missions);
        return s;
    }();
    return all;
}

} // namespace pm
