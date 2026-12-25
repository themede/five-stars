// The two hundred: who they are, where they live and work, and what they do all day.
#include "MindsRegulars.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
// Names, ages and lives are made up.
struct Who { const char* name; bool woman; int age; MindLife life; const char* about; };
const Who kWho[] = {
    { "Sal Benedetto", false, 74, MindLife::Pensioner, "tuned pianos for forty years and still hears every wrong note" },
    { "Dottie Marsh", true, 69, MindLife::Widow, "knows who moved into every house on the row, and why" },
    { "Oren Falk", false, 71, MindLife::Player, "has lost to the same man every morning since spring" },
    { "Lionel Baptiste", false, 66, MindLife::Player, "plays white, always, and hums" },
    { "Ruth Abelman", true, 77, MindLife::Pensioner, "taught arithmetic to half the avenue" },
    { "Mickey Doolan", false, 52, MindLife::Porter, "has the keys to nine front doors" },
    { "Carmela Rizzo", true, 58, MindLife::Shop, "will not sell you a bad pear" },
    { "Teddy Wozniak", false, 34, MindLife::Yard, "drives a forklift and sings while he does" },
    { "June Halloran", true, 41, MindLife::Nurse, "walks home the long way after a night shift" },
    { "Desmond Pryce", false, 47, MindLife::Desk, "counts other people's money and carries his lunch in a bag" },
    { "Ines Carvalho", true, 29, MindLife::Artist, "paints water tanks, nothing else" },
    { "Walt Kessler", false, 63, MindLife::Barkeep, "remembers what you had last time" },
    { "Priya Raman", true, 33, MindLife::Desk, "is always four minutes early" },
    { "Gus Papadakis", false, 56, MindLife::Cook, "has burnt his left hand the same way twice" },
    { "Nettie Coles", true, 81, MindLife::Widow, "wears a hat on every day of the year" },
    { "Felix Aronson", false, 27, MindLife::Student, "is writing about bridges and has yet to cross one" },
    { "Marguerite Dunn", true, 45, MindLife::Mother, "has three children and one umbrella" },
    { "Hector Villanueva", false, 38, MindLife::Runner, "knows which doormen will sign for you" },
    { "Blanche Toomey", true, 62, MindLife::Shop, "sells buttons, and has an opinion on yours" },
    { "Arlo Finch", false, 31, MindLife::Artist, "draws people on napkins and forgets to pay" },
    { "Rosalind Okafor", true, 36, MindLife::Broker, "sells flats she could not live in" },
    { "Cyrus Whitlock", false, 59, MindLife::Preacher, "speaks on the corner whether or not there is anybody" },
    { "Tomasz Gorski", false, 44, MindLife::Yard, "mends lorries, and a violin on Sundays" },
    { "Esther Klein", true, 70, MindLife::Pensioner, "does the crossword in ink" },
    { "Lou Castellano", false, 67, MindLife::Player, "says he let you win" },
    { "Wanda Pruitt", true, 53, MindLife::Cook, "starts the soup at five" },
    { "Bernard Achebe", false, 49, MindLife::Desk, "irons his own shirts and is proud of it" },
    { "Kit Sorensen", true, 24, MindLife::Student, "has two jobs and a plant" },
    { "Ray Mulvaney", false, 61, MindLife::Night, "watches a building that nobody has ever tried to rob" },
    { "Adela Quintero", true, 39, MindLife::Nurse, "can sleep anywhere for eleven minutes" },
    { "Morris Stein", false, 79, MindLife::Pensioner, "cut suits for men who are all dead now" },
    { "Loretta Hines", true, 55, MindLife::Barkeep, "does not take tips from the sad ones" },
    { "Ivo Petrov", false, 42, MindLife::Porter, "waters the plants in a lobby of black stone" },
    { "Clara Whitcombe", true, 73, MindLife::Widow, "feeds a cat that belongs to nobody" },
    { "Dominic Farrow", false, 35, MindLife::Broker, "talks to three people at once, none of them there" },
    { "Yolanda Pierce", true, 48, MindLife::Shop, "fixes watches while you wait" },
    { "Abe Rosenthal", false, 72, MindLife::Player, "carries his own chess clock" },
    { "Maisie Doyle", true, 26, MindLife::Artist, "plays the cello to a wall because of the neighbours" },
    { "Jerome Tillman", false, 51, MindLife::Yard, "has loaded ships that no longer exist" },
    { "Sunita Bose", true, 44, MindLife::Mother, "walks two to school and comes back with none" },
    { "Pat Garrity", false, 65, MindLife::Dog, "was a fireman, and the dog thinks it still is" },
    { "Vera Lindqvist", true, 60, MindLife::Dog, "has the smallest dog on the street and the loudest" },
    { "Emil Kovacs", false, 54, MindLife::Cook, "makes one dish well" },
    { "Hazel Barrow", true, 37, MindLife::Desk, "reads the last page first" },
    { "Otis Greene", false, 68, MindLife::Pensioner, "played second trumpet in a band you have heard of" },
    { "Consuelo Rey", true, 50, MindLife::Shop, "sells flowers and gives away the broken ones" },
    { "Nate Fischer", false, 28, MindLife::Late, "has never seen the office before ten" },
    { "Imogen Hart", true, 32, MindLife::Broker, "closes with her left shoe off" },
    { "Rufus Boone", false, 46, MindLife::Runner, "has worn out four pairs of shoes this year" },
    { "Alma Delgado", true, 75, MindLife::Widow, "sits where her husband used to" },
    { "Curtis Yates", false, 40, MindLife::Porter, "carries pianos up, never down" },
    { "Mina Farouk", true, 30, MindLife::Nurse, "laughs in her sleep, they say" },
    { "Eli Brandt", false, 22, MindLife::Student, "owes the library more than his rent" },
    { "Peg Donnelly", true, 64, MindLife::Shop, "keeps the keys she has cut wrong in a jar" },
    { "Silvio Marchetti", false, 57, MindLife::Barkeep, "polishes one glass all evening" },
    { "Thelma Watkins", true, 71, MindLife::Pensioner, "has been to every hearing at the Court House since she retired" },
    { "Joon Seo", false, 36, MindLife::Cook, "cuts onions faster than you can look" },
    { "Beatrix Lund", true, 43, MindLife::Desk, "has a spare key to everybody's desk" },
    { "Archie Flood", false, 58, MindLife::Idle, "is waiting for a man about a boat" },
    { "Odette Marchand", true, 35, MindLife::Artist, "sews costumes for a theatre with no money" },
    { "Frank Zielinski", false, 62, MindLife::Yard, "knows which crane will fail next" },
    { "Lydia Voss", true, 54, MindLife::Late, "edits other people's memoirs and sighs" },
    { "Monty Pike", false, 70, MindLife::Player, "has a theory about the knight" },
    { "Grace Adeyemi", true, 42, MindLife::Nurse, "hums hymns in the lift" },
    { "Leo Santangelo", false, 33, MindLife::Shop, "cuts hair, badly on Mondays" },
    { "Viola Crane", true, 78, MindLife::Widow, "writes to the mayor every Friday" },
    { "Hank Dressler", false, 55, MindLife::Night, "cleans forty floors and has seen the sun rise from all of them" },
    { "Paloma Ortiz", true, 28, MindLife::Runner, "rides when it is dry and runs when it is not" },
    { "Sidney Marks", false, 66, MindLife::Pensioner, "sold hats until heads went bare" },
    { "Joanna Reed", true, 38, MindLife::Mother, "has a list, and a list of lists" },
    { "Kofi Mensah", false, 45, MindLife::Desk, "bows slightly when he says good morning" },
    { "Trudy Ames", true, 59, MindLife::Barkeep, "was a singer and will tell you so" },
    { "Anton Beck", false, 29, MindLife::Artist, "photographs doors" },
    { "Bridie Cullen", true, 67, MindLife::Pensioner, "knits on benches in all weathers" },
    { "Winston Clarke", false, 53, MindLife::Porter, "stands so still that people nod at him by mistake" },
    { "Daphne Orlov", true, 31, MindLife::Broker, "has sold the same corner twice" },
    { "Manny Lopes", false, 60, MindLife::Cook, "fries fish on Fridays and talks about it on the other days" },
    { "Irene Szabo", true, 49, MindLife::Shop, "mends umbrellas, and prays for rain" },
    { "Clyde Harper", false, 73, MindLife::Player, "cheats, and everybody knows" },
    { "Nora Finnegan", true, 25, MindLife::Student, "is going to be a judge" },
    { "Emmett Shaw", false, 41, MindLife::Yard, "builds boats in a room too small to get them out of" },
    { "Louisa Tran", true, 34, MindLife::Desk, "has a different scarf for every day of the month" },
    { "Barney Glick", false, 76, MindLife::Pensioner, "feeds the meter for strangers" },
    { "Selma Hastings", true, 56, MindLife::Late, "draws maps of places that have been pulled down" },
    { "Rico Navarro", false, 37, MindLife::Barkeep, "can carry nine plates and a grudge" },
    { "Constance Webb", true, 80, MindLife::Widow, "takes the same walk at the same hour and says good evening to the same lamp" },
    { "Dale Unger", false, 48, MindLife::Idle, "used to be in insurance" },
    { "Fatima Zahra", true, 40, MindLife::Mother, "always has an apple for somebody" },
    { "Percy Bloom", false, 64, MindLife::Preacher, "carries a sign that says only PERHAPS" },
    { "Greta Halvorsen", true, 52, MindLife::Shop, "sells records by people nobody remembers" },
    { "Jamal Whitaker", false, 26, MindLife::Runner, "is faster than the bus on Third" },
    { "Edith Moroz", true, 74, MindLife::Pensioner, "has seen the bridge painted four times" },
    { "Vince Tarrant", false, 50, MindLife::Yard, "weighs things for a living and people for fun" },
    { "Colette Byrne", true, 27, MindLife::Artist, "dances in shop windows after closing time" },
    { "Harold Yee", false, 69, MindLife::Player, "has the only board with all its pieces" },
    { "Marla Stroud", true, 46, MindLife::Nurse, "is on first names with every ambulance" },
    { "Stan Bielski", false, 57, MindLife::Night, "bakes bread while you sleep" },
    { "Tess Holloway", true, 30, MindLife::Late, "writes jokes for a man who is not funny" },
    { "Reuben Lasker", false, 75, MindLife::Pensioner, "was a printer, and his thumbs show it" },
    { "Opal Jennings", true, 63, MindLife::Dog, "walks two greyhounds that hate walking" },
    { "Niall Corrigan", false, 39, MindLife::Desk, "has a boat somewhere he has not seen since he bought it" },
    { "Zelda Roth", true, 68, MindLife::Widow, "goes to the pictures twice a week and to the same picture" },
    { "Marco Bellini", false, 43, MindLife::Cook, "will not cut spaghetti for anybody" },
    { "Phyllis Grant", true, 51, MindLife::Shop, "has read every book she sells but one" },
    { "Eugene Tate", false, 54, MindLife::Porter, "once stopped a robbery by saying hello" },
    { "Rhoda Silver", true, 72, MindLife::Pensioner, "has two sisters and speaks to one" },
    { "Dimitri Laskaris", false, 47, MindLife::Yard, "can tie a knot with one hand" },
    { "Kim Alvarado", true, 23, MindLife::Student, "falls asleep on the bus and wakes at her stop" },
    { "Chester Mills", false, 61, MindLife::Idle, "is an inventor, he says" },
    { "Bonnie Aldrich", true, 58, MindLife::Barkeep, "has thrown out two aldermen" },
    { "Lars Nyberg", false, 35, MindLife::Broker, "bought at the top" },
    { "Agnes Doherty", true, 76, MindLife::Widow, "lights a candle for the wrong saint" },
    { "Theo Baxter", false, 32, MindLife::Artist, "plays the saw" },
    { "Miriam Gold", true, 41, MindLife::Mother, "teaches the violin to the unwilling" },
    { "Roscoe Lamb", false, 65, MindLife::Player, "has never finished a game before noon" },
    { "Juanita Cruz", true, 55, MindLife::Cook, "puts lemon in it, whatever it is" },
    { "Alvin Schultz", false, 44, MindLife::Desk, "knows the timetable by heart" },
    { "Heidi Brandt", true, 37, MindLife::Dog, "has a dog that has bitten a lawyer" },
    { "Nico Ferraro", false, 21, MindLife::Runner, "wants to be a singer" },
    { "Pearl Washington", true, 79, MindLife::Pensioner, "ran the best kitchen on the row" },
    { "Gordon Pell", false, 56, MindLife::Night, "drives an empty train to the yard" },
    { "Ada Kowalska", true, 33, MindLife::Nurse, "collects lost gloves" },
    { "Jasper Noone", false, 29, MindLife::Late, "is between two novels" },
    { "Lena Fitzgerald", true, 47, MindLife::Shop, "pierces ears and gives advice" },
    { "Boris Antonov", false, 62, MindLife::Yard, "has a bear of a voice and a canary" },
    { "Cecily Drew", true, 66, MindLife::Widow, "paints her door a new colour every year" },
    { "Raymond Osei", false, 38, MindLife::Porter, "studies law behind the desk" },
    { "Martha Quill", true, 59, MindLife::Desk, "has worked for four firms without changing her chair" },
    { "Joey Capaldi", false, 25, MindLife::Cook, "drops one plate a week, on Thursdays" },
    { "Vivian Locke", true, 42, MindLife::Broker, "has never been seen to eat" },
    { "Homer Tibbs", false, 70, MindLife::Pensioner, "rode the last tram and has the bell" },
    { "Anya Volkov", true, 28, MindLife::Artist, "carves soap" },
    { "Dennis O'Hara", false, 49, MindLife::Dog, "talks to the dog about baseball" },
    { "Lucille Fontaine", true, 73, MindLife::Widow, "had a hat shop, and a duke" },
    { "Marvin Kaye", false, 53, MindLife::Barkeep, "waters nothing but the plants" },
    { "Sofia Mendes", true, 36, MindLife::Mother, "runs everywhere, late" },
    { "Ezra Cohn", false, 67, MindLife::Player, "sighs before a good move" },
    { "Gloria Bates", true, 60, MindLife::Shop, "has sold the same wedding dress three times" },
    { "Dwight Sample", false, 42, MindLife::Yard, "eats his lunch on the river wall" },
    { "Fern Caldwell", true, 24, MindLife::Student, "counts pigeons for a professor" },
    { "Alonzo Reyes", false, 58, MindLife::Porter, "whistles, but only going up" },
    { "Hilda Braun", true, 77, MindLife::Pensioner, "has a chair by the window and one in the park" },
    { "Seth Rowan", false, 34, MindLife::Desk, "has the smallest office with the largest clock" },
    { "Ramona Diaz", true, 50, MindLife::Nurse, "was born in the ward she runs" },
    { "Ike Turnbull", false, 71, MindLife::Pensioner, "boxed once, and lost, and tells it well" },
    { "Josie Lang", true, 31, MindLife::Late, "photographs food and never eats it" },
    { "Mort Feingold", false, 63, MindLife::Shop, "buys gold, sells silver" },
    { "Dolores Penn", true, 65, MindLife::Dog, "has a dog named after her second husband" },
    { "Terrence Bligh", false, 46, MindLife::Preacher, "counts sins, mostly parking" },
    { "Una Gallagher", true, 39, MindLife::Cook, "bakes at four and is in bed by nine" },
    { "Wes Harding", false, 27, MindLife::Runner, "has been bitten by eleven dogs" },
    { "Philippa Stone", true, 44, MindLife::Broker, "walks fast because of the shoes" },
    { "Zoltan Fekete", false, 69, MindLife::Player, "learnt chess in a cellar" },
    { "Candace Moore", true, 29, MindLife::Desk, "waters a cactus that is made of plastic" },
    { "Rudy Alcott", false, 55, MindLife::Idle, "knows a shortcut to everywhere" },
    { "Bettina Krauss", true, 70, MindLife::Widow, "plays bridge for money" },
    { "Lamont Price", false, 40, MindLife::Yard, "has painted every hydrant on the avenue" },
    { "Sylvie Arnaud", true, 26, MindLife::Artist, "draws the same tree in the park each month" },
    { "Clarence Dodd", false, 74, MindLife::Pensioner, "repairs radios that only get one station" },
    { "Naomi Fielding", true, 45, MindLife::Mother, "carries a kite in case" },
    { "Victor Salgado", false, 51, MindLife::Cook, "has a scar and seven stories for it" },
    { "Winifred Cope", true, 68, MindLife::Pensioner, "has not missed a sermon or a sale in years" },
    { "Andre Fontenot", false, 33, MindLife::Barkeep, "mixes something green" },
    { "Marta Jelinek", true, 57, MindLife::Shop, "sells cheese by weight and by character" },
    { "Earl Simmons", false, 59, MindLife::Night, "guards a hole in the road" },
    { "Tilly Norcross", true, 22, MindLife::Student, "is afraid of lifts and lives on nine" },
    { "Philip Aquino", false, 48, MindLife::Nurse, "carries old men like glass" },
    { "Greer Mallory", true, 35, MindLife::Late, "designs signs that nobody reads" },
    { "Solomon Weiss", false, 78, MindLife::Player, "taught the others, and regrets it" },
    { "Roxanne Ives", true, 43, MindLife::Dog, "lets the dog decide" },
    { "Kenji Mori", false, 37, MindLife::Desk, "folds his paper into birds" },
    { "Maud Everly", true, 75, MindLife::Widow, "remembers when it was all chimneys" },
    { "Bruno Haas", false, 52, MindLife::Yard, "cooks for eight and eats for four" },
    { "Leticia Gomez", true, 34, MindLife::Nurse, "has forty colouring pens" },
    { "Grover Nash", false, 66, MindLife::Idle, "was nearly a senator" },
    { "Simone Achterberg", true, 40, MindLife::Artist, "makes clocks without hands" },
    { "Tito Bracco", false, 45, MindLife::Shop, "sells one kind of ham" },
    { "Harriet Pym", true, 61, MindLife::Desk, "stamps things" },
    { "Jonah Keller", false, 30, MindLife::Runner, "sings on stairs, for the echo" },
    { "Lorna McBride", true, 53, MindLife::Barkeep, "can hear a lie from the far end" },
    { "Osgood Fenn", false, 72, MindLife::Pensioner, "measures the river every day with a string" },
    { "Elena Petrakis", true, 38, MindLife::Mother, "knows every swing in the park" },
    { "Dexter Cole", false, 28, MindLife::Broker, "has one good suit" },
    { "Mabel Thornton", true, 80, MindLife::Widow, "crosses when she likes" },
    { "Ignacio Paz", false, 56, MindLife::Porter, "has a cousin in every building" },
    { "Stella Romano", true, 32, MindLife::Cook, "swears in three languages, softly" },
    { "Warren Tully", false, 47, MindLife::Desk, "goes to work by the river because of the light" },
    { "Bea Lockhart", true, 64, MindLife::Shop, "keeps a drawer of single gloves" },
    { "Yusuf Demir", false, 41, MindLife::Cook, "roasts his own coffee and yours too" },
    { "Daisy Prentice", true, 23, MindLife::Runner, "has a map tattooed, of another city" },
    { "Norbert Vogel", false, 60, MindLife::Night, "tends boilers and orchids" },
    { "Charlotte Ames", true, 36, MindLife::Late, "dubs the voices of cartoon ducks" },
    { "Saul Rabin", false, 73, MindLife::Player, "wants his bishop back" },
    { "Ivy Chen", true, 27, MindLife::Student, "builds a radio telescope on a roof" },
    { "Moses Carter", false, 58, MindLife::Yard, "has a key to the pier" },
    { "Gwen Paddock", true, 49, MindLife::Dog, "has the only dog that uses the crossing" },
    { "Lew Hathaway", false, 71, MindLife::Pensioner, "grows tomatoes where nobody can see them" },
    { "Rita Malone", true, 47, MindLife::Barkeep, "closes when she feels like it" },
    { "Ossie Drummond", false, 63, MindLife::Dog, "is walked by the dog" },
    { "Hanna Weil", true, 30, MindLife::Broker, "measures rooms by dancing across them" },
};
constexpr int kMany = (int)(sizeof(kWho) / sizeof(kWho[0]));

// Where a stay is: at home, at work, their stall, bench, table or bar; a shop; a church;
// or no stay but a round on foot.
struct Hours { float from, to; char where; float metres; };
constexpr int kStays = 9;
struct Week { Hours work[kStays]; };              // `to` 0 ends it
// Half an hour at least between two stays, for the way.
const Week kWeek[(int)MindLife::Count] = {
    /* Desk      */ {{ { 0, 7.6f, 'H', 0 }, { 8.2f, 8.4f, 'S', 0 }, { 8.9f, 12.2f, 'W', 0 }, { 12.7f, 13.4f, 'B', 0 }, { 13.9f, 17.6f, 'W', 0 }, { 18.6f, 24, 'H', 0 } }},
    /* Late      */ {{ { 0, 9.6f, 'H', 0 }, { 10.2f, 10.5f, 'T', 0 }, { 11.0f, 14.5f, 'W', 0 }, { 15.0f, 15.4f, 'S', 0 }, { 15.9f, 20.0f, 'W', 0 }, { 20.6f, 22.6f, 'R', 0 }, { 23.2f, 24, 'H', 0 } }},
    /* Shop      */ {{ { 0, 7.9f, 'H', 0 }, { 8.4f, 12.9f, 'W', 0 }, { 13.4f, 13.8f, 'S', 0 }, { 14.3f, 19.2f, 'W', 0 }, { 19.8f, 24, 'H', 0 } }},
    /* Yard      */ {{ { 0, 5.9f, 'H', 0 }, { 6.5f, 11.8f, 'W', 0 }, { 12.3f, 12.9f, 'N', 0 }, { 13.4f, 16.0f, 'W', 0 }, { 16.6f, 18.0f, 'R', 0 }, { 18.6f, 24, 'H', 0 } }},
    /* Cook      */ {{ { 0, 9.0f, 'H', 0 }, { 9.6f, 14.6f, 'W', 0 }, { 14.9f, 15.5f, 'N', 0 }, { 15.8f, 22.4f, 'W', 0 }, { 23.0f, 24, 'H', 0 } }},
    /* Nurse     */ {{ { 0, 6.2f, 'W', 0 }, { 6.8f, 7.2f, 'S', 0 }, { 7.8f, 15.2f, 'H', 0 }, { 15.8f, 16.8f, 'B', 0 }, { 17.4f, 20.6f, 'H', 0 }, { 21.2f, 24, 'W', 0 } }},
    /* Porter    */ {{ { 0, 6.4f, 'H', 0 }, { 7.0f, 10.4f, 'W', 0 }, { 10.6f, 11.0f, 'N', 0 }, { 11.2f, 15.0f, 'W', 0 }, { 15.6f, 16.6f, 'B', 0 }, { 17.2f, 24, 'H', 0 } }},
    /* Barkeep   */ {{ { 0, 2.6f, 'W', 0 }, { 3.2f, 11.6f, 'H', 0 }, { 12.2f, 13.0f, 'T', 0 }, { 13.6f, 15.2f, 'B', 0 }, { 15.8f, 24, 'W', 0 } }},
    /* Runner    */ {{ { 0, 7.6f, 'H', 0 }, { 8.2f, 9.2f, 'W', 0 }, { 9.7f, 10.0f, 'G', 0 }, { 10.6f, 11.4f, 'W', 0 }, { 12.0f, 12.6f, 'S', 0 }, { 13.2f, 13.5f, 'G', 0 }, { 14.1f, 17.4f, 'W', 0 }, { 18.0f, 24, 'H', 0 } }},
    /* Pensioner */ {{ { 0, 8.6f, 'H', 0 }, { 9.2f, 9.5f, 'S', 0 }, { 10.0f, 12.3f, 'B', 0 }, { 12.9f, 14.6f, 'H', 0 }, { 15.2f, 17.0f, 'B', 0 }, { 17.6f, 24, 'H', 0 } }},
    /* Player    */ {{ { 0, 9.2f, 'H', 0 }, { 9.8f, 13.0f, 'B', 0 }, { 13.5f, 14.2f, 'T', 0 }, { 14.7f, 17.8f, 'B', 0 }, { 18.4f, 24, 'H', 0 } }},
    /* Widow     */ {{ { 0, 7.2f, 'H', 0 }, { 7.8f, 8.6f, 'C', 0 }, { 9.2f, 10.0f, 'G', 0 }, { 10.6f, 15.0f, 'H', 0 }, { 15.0f, 16.2f, 'J', 420 }, { 16.2f, 24, 'H', 0 } }},
    /* Dog       */ {{ { 0, 7.0f, 'H', 0 }, { 7.0f, 8.0f, 'D', 520 }, { 8.0f, 12.4f, 'H', 0 }, { 12.4f, 13.2f, 'D', 380 }, { 13.2f, 17.8f, 'H', 0 }, { 17.8f, 19.0f, 'D', 640 }, { 19.0f, 21.9f, 'H', 0 }, { 21.9f, 22.6f, 'D', 300 }, { 22.6f, 24, 'H', 0 } }},
    /* Mother    */ {{ { 0, 7.6f, 'H', 0 }, { 8.4f, 8.6f, 'K', 0 }, { 9.2f, 9.9f, 'G', 0 }, { 10.5f, 14.2f, 'H', 0 }, { 14.9f, 15.2f, 'K', 0 }, { 15.8f, 17.0f, 'B', 0 }, { 17.6f, 24, 'H', 0 } }},
    /* Student   */ {{ { 0, 8.4f, 'H', 0 }, { 9.0f, 9.3f, 'S', 0 }, { 9.9f, 12.6f, 'L', 0 }, { 13.2f, 14.2f, 'B', 0 }, { 14.8f, 18.4f, 'L', 0 }, { 19.0f, 21.6f, 'R', 0 }, { 22.2f, 24, 'H', 0 } }},
    /* Artist    */ {{ { 0, 10.2f, 'H', 0 }, { 10.8f, 11.4f, 'T', 0 }, { 12.0f, 14.0f, 'V', 0 }, { 14.6f, 18.6f, 'W', 0 }, { 19.2f, 22.8f, 'R', 0 }, { 23.4f, 24, 'H', 0 } }},
    /* Broker    */ {{ { 0, 7.0f, 'H', 0 }, { 7.0f, 7.8f, 'J', 700 }, { 7.8f, 8.6f, 'H', 0 }, { 9.2f, 12.0f, 'W', 0 }, { 12.6f, 13.8f, 'T', 0 }, { 14.4f, 18.6f, 'W', 0 }, { 19.2f, 21.6f, 'R', 0 }, { 22.2f, 24, 'H', 0 } }},
    /* Preacher  */ {{ { 0, 6.6f, 'H', 0 }, { 7.2f, 9.2f, 'C', 0 }, { 9.8f, 13.4f, 'N', 0 }, { 14.0f, 14.8f, 'T', 0 }, { 15.4f, 18.4f, 'N', 0 }, { 19.0f, 24, 'H', 0 } }},
    /* Night     */ {{ { 0, 5.8f, 'W', 0 }, { 6.4f, 6.8f, 'S', 0 }, { 7.4f, 16.4f, 'H', 0 }, { 17.0f, 18.2f, 'B', 0 }, { 18.8f, 20.6f, 'H', 0 }, { 21.2f, 24, 'W', 0 } }},
    /* Idle      */ {{ { 0, 9.4f, 'H', 0 }, { 10.0f, 12.0f, 'N', 0 }, { 12.6f, 13.4f, 'S', 0 }, { 14.0f, 16.6f, 'N', 0 }, { 17.2f, 21.8f, 'R', 0 }, { 22.4f, 24, 'H', 0 } }},
};
// A day off, one way or another.
const Week kRest[3] = {
    {{ { 0, 9.6f, 'H', 0 }, { 10.2f, 11.2f, 'T', 0 }, { 11.8f, 13.6f, 'B', 0 }, { 14.2f, 15.0f, 'G', 0 }, { 15.6f, 19.2f, 'H', 0 }, { 19.8f, 22.0f, 'R', 0 }, { 22.6f, 24, 'H', 0 } }},
    {{ { 0, 8.8f, 'H', 0 }, { 9.4f, 10.8f, 'C', 0 }, { 11.4f, 13.0f, 'B', 0 }, { 13.6f, 15.6f, 'H', 0 }, { 15.6f, 16.8f, 'J', 600 }, { 16.8f, 24, 'H', 0 } }},
    {{ { 0, 10.4f, 'H', 0 }, { 11.0f, 11.3f, 'S', 0 }, { 11.9f, 13.4f, 'V', 0 }, { 14.0f, 15.4f, 'T', 0 }, { 16.0f, 17.4f, 'B', 0 }, { 18.0f, 24, 'H', 0 } }},
};
constexpr bool worksSundays(MindLife l) { return l == MindLife::Player || l == MindLife::Pensioner || l == MindLife::Dog || l == MindLife::Barkeep || l == MindLife::Cook || l == MindLife::Nurse || l == MindLife::Idle || l == MindLife::Night; }
} // namespace

void MindsRegulars::build(const MindsNet& net, const MindsPlaces& places, uint32_t seed) {
    m_net = &net; m_places = &places;
    m_all.clear();
    m_done.assign((size_t)kMany, -1);
    m_cache.assign((size_t)kMany, Cache());
    auto pieceOf = [&](int i) { return net.piece(places.at(i).on.strip); };
    // Those who meet every day: up to four at one place.
    int gang = -1, inGang = 0;
    std::vector<int> lead;
    for (int i = 0; i < kMany; ++i) {
        MindRegular r;
        r.name = kWho[i].name; r.woman = kWho[i].woman; r.age = kWho[i].age; r.life = kWho[i].life; r.about = kWho[i].about;
        r.seed = mix(seed, 0x9000u + (uint32_t)i);
        const uint32_t n = r.seed;
        // Two in three live on this side of the river. The parks and the halls are here.
        const bool kings = i % 3 == 2 && r.life != MindLife::Player && r.life != MindLife::Student;
        const Vec3 about = kings ? Vec3(2330.0f + 380.0f * folk::both(n, 1), 0, 780.0f * folk::both(n, 2)) : Vec3(60.0f + 560.0f * folk::both(n, 1), 0, 820.0f * folk::both(n, 2));
        r.home = places.pick(MindPlace::House, about, 0.0f, 400.0f, 12.0f, mix(n, 3));
        if (r.home < 0) r.home = places.nearest(MindPlace::House, about, 3000.0f);
        if (r.home < 0) continue;
        const Vec3 h = places.at(r.home).at;
        const int piece = pieceOf(r.home);
        auto find = [&](MindPlace k, const Vec3& at, float most, uint32_t m) { return places.pick(k, at, 12.0f, most, k == MindPlace::Bar ? 21.0f : 12.0f, mix(n, m), piece); };
        MindPlace job = MindPlace::Office;
        switch (r.life) {
        case MindLife::Shop: case MindLife::Runner: job = MindPlace::Shop; break;
        case MindLife::Yard: case MindLife::Night: case MindLife::Artist: job = MindPlace::Works; break;
        case MindLife::Cook: job = MindPlace::Eatery; break;
        case MindLife::Barkeep: job = MindPlace::Bar; break;
        default: break;
        }
        r.work = find(job, h, 700.0f, 4);
        if (r.work < 0) r.work = find(job, h, 1900.0f, 5);
        if (r.work < 0) r.work = find(MindPlace::Shop, h, 1500.0f, 6);
        if (r.work < 0) r.work = r.home;
        const Vec3 w = places.at(r.work).at, mid = lerp(h, w, 0.5f);
        r.stall = find(MindPlace::Stall, r.life == MindLife::Desk || r.life == MindLife::Night ? w : h, 500.0f, 7);
        r.table = find(MindPlace::Eatery, mid, 700.0f, 8);
        r.bar = find(MindPlace::Bar, mid, 900.0f, 9);
        r.seat = find(MindPlace::Bench, r.life == MindLife::Desk ? w : h, 600.0f, 10);
        if (r.seat < 0) r.seat = find(MindPlace::Bench, h, 1500.0f, 11);
        m_all.push_back(r);
        const int me = (int)m_all.size() - 1;
        if (r.life == MindLife::Player || r.life == MindLife::Pensioner) {
            // Three or four share the benches by the same path.
            if (gang < 0 || inGang >= 4 || r.seat < 0 || m_all[(size_t)gang].seat < 0 || pieceOf(m_all[(size_t)gang].seat) != piece) { if (r.seat >= 0) { gang = me; inGang = 1; } }
            else {
                MindRegular& mine = m_all.back();
                const int base = m_all[(size_t)gang].seat;
                for (int o : { inGang, -inGang, inGang + 1, -inGang - 1 }) {
                    const int s = base + o;
                    if (s < 0 || s >= (int)places.all().size() || places.at(s).kind != MindPlace::Bench || lengthXZ(places.at(s).at - places.at(base).at) > 9.0f) continue;
                    mine.seat = s;
                    break;
                }
                for (int k = gang; k < me; ++k) if (m_all[(size_t)k].seat >= 0 && lengthXZ(places.at(m_all[(size_t)k].seat).at - places.at(base).at) < 10.0f) { mine.friends.push_back(k); m_all[(size_t)k].friends.push_back(me); }
                ++inGang;
            }
        }
    }
    // And everybody has a friend or two from the same bar, stall or stair.
    for (int a = 0; a < (int)m_all.size(); ++a)
        for (int b = a + 1; b < (int)m_all.size(); ++b) {
            MindRegular &p = m_all[(size_t)a], &q = m_all[(size_t)b];
            if (friends(a, b) || p.friends.size() > 6 || q.friends.size() > 6) continue;
            const bool same = (p.bar >= 0 && p.bar == q.bar) || (p.stall >= 0 && p.stall == q.stall) || (p.work == q.work && p.work >= 0) || lengthXZ(places.at(p.home).at - places.at(q.home).at) < 60.0f;
            if (same && unit(mix(p.seed, q.seed), 1) < 0.6f) { p.friends.push_back(b); q.friends.push_back(a); }
        }
}

bool MindsRegulars::friends(int a, int b) const {
    if (a < 0 || b < 0) return false;
    const std::vector<int>& f = at(a).friends;
    return std::find(f.begin(), f.end(), b) != f.end();
}

void MindsRegulars::day(int who, int day_, std::vector<MindStint>& out) const {
    out.clear();
    const MindRegular& r = at(who);
    const int w = ((day_ % 7) + 7) % 7;
    const bool off = w == 6 || (w == 5 && unit(r.seed, 31) < 0.7f);
    const Week& week = off && !worksSundays(r.life) ? kRest[mix(r.seed, 32u + (uint32_t)w) % 3u] : kWeek[(int)r.life];
    // Everybody has hours of their own, and is five minutes early or late.
    const float shift = 0.30f * folk::both(r.seed, 33);
    const uint32_t n = mix(r.seed, 0x7000u + (uint32_t)day_);
    for (int i = 0; i < kStays && week.work[i].to > 0.0f; ++i) {
        const Hours& h = week.work[i];
        MindStint s;
        s.from = h.from <= 0.0f ? 0.0f : h.from + shift + 0.07f * folk::both(n, 2u * (uint32_t)i);
        s.to = h.to >= 24.0f ? 24.0f : h.to + shift + 0.07f * folk::both(n, 2u * (uint32_t)i + 1u);
        const Vec3 home = m_places->at(r.home).at;
        const int piece = m_net->piece(m_places->at(r.home).on.strip);
        auto near_ = [&](MindPlace k, float most, uint32_t m) { return m_places->pick(k, home, 10.0f, most, 0.5f * (s.from + s.to), mix(r.seed, m), piece); };
        switch (h.where) {
        case 'H': s.place = r.home; break;
        case 'W': s.place = r.work; break;
        case 'S': s.place = r.stall; break;
        case 'B': s.place = r.seat; break;
        case 'T': s.place = r.table; break;
        case 'R': s.place = r.bar; break;
        case 'N': { s.place = near_(MindPlace::Nook, 90.0f, 41); if (r.work >= 0 && r.life != MindLife::Idle) { const int k = m_places->pick(MindPlace::Nook, m_places->at(r.work).at, 0.5f, 40.0f, 12.0f, mix(r.seed, 42), piece); if (k >= 0) s.place = k; } break; }
        case 'G': s.place = m_places->pick(MindPlace::Shop, home, 10.0f, 600.0f, 0.5f * (s.from + s.to), mix(n, 43u + (uint32_t)i), piece); break;
        case 'C': s.place = near_(MindPlace::Church, 1500.0f, 44); break;
        case 'K': s.place = near_(MindPlace::School, 1200.0f, 45); break;
        case 'L': s.place = near_(MindPlace::Hall, 1200.0f, 46); break;
        case 'V': s.place = near_(MindPlace::Sight, 700.0f, 47); break;
        case 'D': case 'J': s.place = r.home; s.metres = h.metres; break;
        default: break;
        }
        // Benches are wet, and some things are too far from here: they stay where they were.
        if (s.place < 0) { if (!out.empty()) out.back().to = s.to; continue; }
        if (!out.empty() && out.back().place == s.place && s.metres == 0.0f && out.back().metres == 0.0f) { out.back().to = s.to; continue; }
        out.push_back(s);
    }
}

MindWhere MindsRegulars::where(int who, int day_, float hour) const {
    // The day is asked for at every look; it is worked out once.
    Cache& c = m_cache[(size_t)who];
    if (c.day != day_) { c.day = day_; day(who, day_, c.stints); c.leg = -1; }
    MindWhere w;
    const std::vector<MindStint>& d = c.stints;
    for (int i = 0; i < (int)d.size(); ++i) {
        const MindStint& s = d[(size_t)i];
        if (hour < s.from) {                                  // on the way to it
            const MindStint& b = d[(size_t)std::max(i - 1, 0)];
            w.stint = i; w.from = b.place; w.to = s.place;
            w.gone = clampf((hour - b.to) / std::max(s.from - b.to, 0.01f), 0.0f, 0.999f);
            w.left = s.to - hour;
            return w;
        }
        if (hour <= s.to || i + 1 == (int)d.size()) {
            w.stint = i; w.from = w.to = s.place; w.metres = s.metres;
            w.gone = s.metres > 0.0f ? clampf((hour - s.from) / std::max(s.to - s.from, 0.01f), 0.0f, 0.999f) : 1.0f;
            w.left = s.to - hour;
            return w;
        }
    }
    return w;
}

// The plan of somebody who has just been given legs, or whose hour has struck.
void MindsRegulars::lead(Minds& m, MindPerson& p, const MindWhere& w) const {
    const MindSpot& to = m_places->at(w.to);
    if (w.metres > 0.0f) {
        MindTask r;
        r.what = MindDo::Round; r.metres = w.metres;
        p.plan.push_back(r);
    }
    m.goTo(p, w.to, 1e6f);
    if (mindDoor(to.kind)) { p.plan.pop_back(); p.plan.back().last = true; p.plan.back().buys = false; }
}

void MindsRegulars::tend(Minds& m, float dt, bool fresh) {
    m_t -= dt;
    if (m_t > 0.0f && !fresh) return;
    m_t = 0.7f;
    const MindFeed& f = m.m_f;
    for (int i = 0; i < (int)m_all.size(); ++i) {
        const MindRegular& r = at(i);
        const MindWhere w = where(i, f.day, f.hour);
        if (w.stint < 0) continue;
        const int now = f.day * 16 + w.stint;
        MindPerson* p = m.find(keyOf(i));
        if (p) {
            m_done[(size_t)i] = p->stint;                     // when he is gone, that much is behind him
            if (p->stint == now || p->hidden || p->loose) { if (p->stint == now || p->hidden) continue; }
            const MindTask* t = p->task();
            if (!t || t->what == MindDo::Enter || t->what == MindDo::Leave || p->aside != MindAside::None) continue;
            if (t->what == MindDo::Go && t->place >= 0 && lengthXZ(m_places->at(t->place).at - p->pos) < 60.0f && p->phase == 1) continue;
            // The hour has struck: up, and on to the next.
            p->stint = now;
            if (t->what == MindDo::Go || t->what == MindDo::Round) { m.release(*p); p->plan.clear(); p->step = 0; p->phase = 0; p->clock = 0.0f; }
            else { p->plan.resize((size_t)p->step + 1); p->plan.back().secs = 0.0f; p->plan.back().last = false; }
            lead(m, *p, w);
            continue;
        }
        if (m_done[(size_t)i] == now) continue;
        const MindSpot &a = m_places->at(w.from), &b = m_places->at(w.to);
        // Somewhere near at all?
        const Vec3 lo = minV(a.at, b.at), hi = maxV(a.at, b.at);
        const float reach = m.reach + 20.0f + w.metres * 0.5f;
        const float dx = std::max({ lo.x - f.eye.x, f.eye.x - hi.x, 0.0f }), dz = std::max({ lo.z - f.eye.z, f.eye.z - hi.z, 0.0f });
        if (dx * dx + dz * dz > reach * reach) continue;
        if (w.there() && mindDoor(b.kind)) continue;                                  // indoors
        Vec3 at = b.at;
        const bool leaves = !w.there() && mindDoor(a.kind) && w.gone < 0.4f && lengthXZ(a.at - f.eye) < m.reach;
        std::vector<MindLeg> way;
        if (leaves) at = a.in;
        else if (!w.there()) {
            const bool ok = w.metres > 0.0f ? m_net->loop(a.on, w.metres, mix(r.seed, 0x4C4Fu), way) : m_net->route(a.on, b.on, r.seed, way);
            if (!ok) continue;
            at = m_net->along(way, w.gone * MindsNet::longOf(way));
        }
        if (lengthXZ(at - f.eye) > m.reach + 15.0f || (!fresh && !leaves && m.looked(at))) continue;
        if (!leaves && (!m_net->free(at, 0.26f) || !m_net->paved(at, 0.15f))) continue;
        bool full = false;
        m.nearTo(at, [&](const MindPerson& o) { full |= !o.hidden && lengthXZ(o.pos - at) < 0.7f; });
        if (full && !leaves) continue;

        MindRole role = MindRole::Resident;
        switch (r.life) {
        case MindLife::Desk: case MindLife::Late: case MindLife::Broker: role = MindRole::Office; break;
        case MindLife::Yard: case MindLife::Night: role = MindRole::Worker; break;
        case MindLife::Pensioner: case MindLife::Player: case MindLife::Widow: role = MindRole::Elder; break;
        case MindLife::Dog: role = MindRole::DogWalker; break;
        case MindLife::Idle: case MindLife::Preacher: role = MindRole::Idler; break;
        case MindLife::Runner: role = MindRole::Courier; break;
        default: break;
        }
        const uint32_t key = keyOf(i);
        p = m.born(role, r.seed);
        m.m_by.erase(p->key);
        p->key = key; p->number = i; p->stint = now;
        m.m_by[key] = p;
        p->woman = r.woman; p->old = r.age >= 66; p->child = false;
        p->dog = r.life == MindLife::Dog; p->pram = false;
        p->pace = (p->old ? 0.92f : 1.28f) + 0.25f * unit(r.seed, 51);
        m.dress(*p);
        ++m.counts.regulars;
        p->pos = at;
        if (leaves) {
            MindTask out;
            out.what = MindDo::Leave; out.place = w.from;
            p->hidden = true; p->inside = w.from;
            p->plan.push_back(out);
            lead(m, *p, w);
        } else {
            lead(m, *p, w);
            p->block = m_net->blockAt(at);
            p->yaw = w.there() ? b.yaw() : TWO_PI * p->roll() - PI;
        }
    }
}

} // namespace pm
