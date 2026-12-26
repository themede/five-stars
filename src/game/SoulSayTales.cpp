// The news itself: a mould for each thing that can be said of somebody, of a place, of the
// street. <who> may be "I", "you", "my sister" or "some fellow in a red jacket", so the verb is
// always in brackets. See SoulSay.h.
#include "SoulSay.h"

namespace pm {
using namespace soulvoice;
using T = SoulTale;
static constexpr SoulOn on(T t) { return (SoulOn)((int)SoulOn::Tale + (int)t); }

const std::vector<SoulSheet>& soulSheetsTales() {
    static const std::vector<SoulSheet> all = {
    { on(T::Quarrel), {
        { "<Who> and <whom> {had words|had a row|were at each other's throats} <when><at>." },
        { "<When>, <who> and <whom>. {Shouting|Not a kind word|You could hear it across the street}." },
        { "<Who> [be] not {talking to|on speaking terms with} <whom> any more." },
        { "It was {quite a scene|not pretty|loud}<at> <when>: <who> and <whom>.", chatty },
        { "<Who>, <whom>, big fight, <when>.", curt | slang },
        { "There has been {some unpleasantness|a disagreement} between <who> and <whom>.", formal | old },
        { "<Who> yelled at <whom>! {For real!|I am not even making it up!|}", kid } } },
    { on(T::MadeUp), {
        { "<Who> and <whom> have made it up{ again|, at last|}." },
        { "<Who> and <whom> are {friends again|talking again|as thick as thieves again}." },
        { "All forgiven between <who> and <whom>. {For now.|Until the next time.|}", sour | funny },
        { "<Who> went and said sorry to <whom>. {That takes something.|Good.|}", warm | old } } },
    { on(T::Pair), {
        { "<Who> and <whom> are {seeing each other|together now|a couple}." },
        { "<Who> [be] going out with <whom>. {Since <when>, I think.|}" },
        { "<Who> and <whom>! {Hand in hand|Holding hands|Arm in arm}<at>!", chatty | young },
        { "<Who> and <whom>, sitting in a tree. {Eww.|}", kid },
        { "<Who> [have] found somebody. <Whom>, of all people.", sour | funny },
        { "<Who> and <whom> have {found each other|taken a liking to each other}. {It does one good to see.|}", warm | old } } },
    { on(T::Parted), {
        { "<Who> and <whom> have {split up|broken up|gone separate ways}." },
        { "It is over between <who> and <whom>. {Since <when>.|}" },
        { "<Who> and <whom>: finished. {Bags on the stairs and everything.|}", chatty | slang },
        { "<Who> and <whom> could not make it work. {A shame.|}", warm | formal | old },
        { "<Who> [be] single again. {Do not all run at once.|}", funny } } },
    { on(T::Wed), {
        { "<Who> and <whom> got married{ <when>|}!" },
        { "<Who> [have] married <whom>. {Quietly, just like that.|There was cake.|}" },
        { "There is a ring on <whos> finger. <Whom>!", chatty | young },
        { "<Who> and <whom> have tied the knot. {May it hold.|}", old | formal } } },
    { on(T::Affair), {
        { "<Who> and <whom>... {there is something going on|they are carrying on|behind everybody's back}." },
        { "<Who> [have] been seen with <whom>. {More than once.|At an hour when one is not seen by accident.|}" },
        { "{You did not hear it from me, but|Not a word to anybody:} <who> and <whom>.", chatty },
        { "I do not like to repeat it. <Who>, and <whom>.", formal | old },
        { "<Who> [be] fooling around with <whom>.", slang | young } } },
    { on(T::StoodUp), {
        { "<Who> left <whom> {standing|waiting}<at> {for an hour|the whole evening|}." },
        { "<Who> did not {turn up|come}. <Whomn> waited <when>, like an umbrella nobody fetches.", funny | chatty },
        { "<When> <who> [was] supposed to meet <whom>. {Well.|Never came.|No sign.}" },
        { "<Who> forgot all about <whom>. {Forgot, or said so.|}", sour } } },
    { on(T::Fired), {
        { "<Who> [have] {lost the job|been let go|been fired}{ <when>|}." },
        { "They have {thrown <whoo> out|given <whoo> the sack|shown <whoo> the door}<at>." },
        { "<Who> [be] out of work{ since <when>|}. {From one day to the next.|}" },
        { "<Who>: fired. {Box on the arm and out.|}", curt | slang },
        { "They have dispensed with <whos> services, as they call it.", formal } } },
    { on(T::Hired), {
        { "<Who> [have] {found work|got a job|been taken on}<at>." },
        { "<Who> [be] working again. {Since <when>.|}" },
        { "<Who> got the job! {You should see the face.|}", warm | young | chatty } } },
    { on(T::Raise), {
        { "<Who> got a raise{ <when>|}." },
        { "They are paying <whoo> more<at>. {It happens.|}" },
        { "<Who> [have] been moved up. {More money, less sleep.|}", funny | sour } } },
    { on(T::Debt), {
        { "<Who> [owe] <whom> <sum>{ and [do] not pay|, still|}." },
        { "<Who> borrowed <sum> and [have] {forgotten all about it|a very bad memory since}.", chatty | funny | sour },
        { "<Whomn> can whistle for that money. <Who> will not pay it back." },
        { "<Who> [be] in debt. Up to here. {<Sum>, they say.|}" } } },
    { on(T::Broke), {
        { "<Who> [be] {broke|out of money|short this month}." },
        { "<Who> [have] not got two coins to rub together.", old | slang | chatty },
        { "Money is tight with <whoo>. {You did not hear it from me.|}" },
        { "<Who> [be] counting coins<at>. {I saw it.|}", chatty } } },
    { on(T::Ill), {
        { "<Who> [be] {ill|in bed|down with something}{ since <when>|}." },
        { "<Who> [be] not well. {A cough you can hear through the wall.|Fever.|The doctor has been.|}" },
        { "<Who> caught that thing that is going round." },
        { "<Who> [be] sick and [do] not have to go anywhere. {Lucky.|}", kid },
        { "<Whos> chest again. {At this time of year.|}", old } } },
    { on(T::Moved), {
        { "<Who> [have] moved{ <when>|}." },
        { "<Who> [have] a new address. {Four flights, no lift.|Smaller, and dearer.|Nice light, they say.|}" },
        { "<Who> packed up and went{ <when>|}. {Two suitcases and a lamp.|}", chatty } } },
    { on(T::Birthday), {
        { "It is <whos> birthday{ today|}." },
        { "<Who> [be] a year older. {It happens to the best.|}", funny | old },
        { "It is <whos> birthday and there is CAKE.", kid } } },
    { on(T::Party), {
        { "<Who> had people round <when>. {Till all hours.|Music and all.|}" },
        { "There was a party<at> <when>. <Who> [was] there{ and how|}." },
        { "I heard <whos> party through two walls. {Good songs, at least.|}", sour | funny } } },
    { on(T::Kind), {
        { "<Who> helped <whom> out{ <when>|}. {Just like that.|Would not hear of thanks.|}" },
        { "<Who> [have] a good heart. {Ask <whom>.|}" },
        { "Say what you like about <whoo>, but <he> [have] helped <whom> when nobody else did.", sour | old },
        { "<Who> [be] {good people|all right}. {Looked after <whom>.|}", slang | curt } } },
    { on(T::Crook), {
        { "<Who> [be] not {straight|to be trusted}. {Count your change.|Watch your pockets.|}" },
        { "{They say|I have it from somebody who knows:} <who> [have] a hand in the till." },
        { "I would not leave <whoo> alone with my coat.", funny | sour | old },
        { "<Who> [be] a crook. {There, I said it.|}", curt | slang } } },
    { on(T::Drinks), {
        { "<Who> [drink]. {More than is good for <him>.|In the mornings, too.|}" },
        { "<Who> [have] been at the bottle again{ <when>|}." },
        { "One can smell it on <whoo> before lunch.", sour | formal },
        { "<Who> could not find <his> own door <when>.", funny | chatty } } },
    { on(T::Shut), {
        { "<Place> is shut. {I stood at the door like a fool.|A note on the door, and that is all.|Do not walk there for nothing.|}" },
        { "They were closed<at> <when>. {In broad daylight.|}" },
        { "Do not bother with <place> today. {Dark inside.|}", curt | slang } } },
    { on(T::Sold), {
        { "<Place> {has|had} nothing left <when>. {Empty shelves.|}" },
        { "If you were going to <place>: they are out of everything." } } },
    { on(T::GoodFood), {
        { "You should eat<at>. {I had seconds.|I would go back tomorrow.|It was that good.|}" },
        { "I ate<at> <when>. {A dream.|Like my mother's, and she could cook.|They know what they are doing.}" , warm | old | chatty },
        { "The food<at>! {Trust me.|Go.|You have to.}", curt | slang | young },
        { "They are cooking properly<at> these days." }, { "One eats well<at>. {People queue for it.|Go hungry, they give you plenty.|}" }, { "<Place> has a new cook, {they say|and one notices}. {Worth the walk.|}" }, { "There is a {pie|stew|noodle soup}<at> that people cross the {river|park} for." },
        { "Try the {fish|dumplings|soup}<at>, before {everybody finds out|the prices go up}.", chatty | young | funny }, { "<Place> is good again. {It had a bad year.|}", old | formal } } },
    { on(T::BadFood), {
        { "Do not eat<at>. {I am still paying for it.|I have a stomach like a boot and even I...|}" },
        { "{The soup|The meat|Whatever that was}<at> {had seen better weeks|was older than I am|was a mistake}.", funny | sour | old },
        { "<Place> has gone downhill. {It was not high up before.|}" },
        { "It was yuck<at>. I hid mine in a napkin.", kid }, { "Somebody found a {button|hair|bus ticket} in the {soup|stew}<at>. {It was not even theirs.|}" }, { "Give <place> a miss. {Bring your own sandwich.|Everything tastes of the pan.|}" }, { "They {have saved on the salt|water the soup|warm up last week}<at>. {And charge the same.|}" },
        { "The {fish|meat pie|gravy}<at>! {One could sole shoes with it.|It moved.|}", funny | slang | sour }, { "I would not send a dog to <place>.", old | sour } } },
    { on(T::Danger), {
        { "Keep away from <place>. {It is not safe there.|There was something bad <when>.|}" },
        { "Something {blew up|went up with a bang}<at> <when>. {The windows shook.|}" },
        { "I take the long way round <place> now. {Since <when>.|}", nervy | old } } },
    { on(T::Fight), {
        { "There was a fight<at> <when>. <Who>{ hit somebody|, fists and all| went for a man}." },
        { "<Who> [was] {beating somebody up|hitting people}<at>. {In front of everybody.|}" },
        { "Fists<at>, <when>. {Blood on the pavement.|Nobody stepped in.|}", curt | slang },
        { "<Who> punched a man. Bam! {Just like that!|}", kid } } },
    { on(T::Shot), {
        { "There was shooting<at> <when>. <Who>, {they say|with a gun|right there in the street}." },
        { "<Who> fired a gun<at>. {I thought it was a car.|People were lying flat.|}" },
        { "Shots. <When>.<At>. {In this neighbourhood!|}", curt | nervy },
        { "Somebody was shooting<at> <when>. {One is not safe on the way to the baker.|In my day they used their fists.|}", old | formal } } },
    { on(T::Killed), {
        { "Somebody was killed<at> <when>. {<Who> did it.|They say it was <who>.|}" },
        { "There is a man dead<at>. {<Who>, and then he walked off.|}" },
        { "<Who> killed a man. <When>. {A man!|I cannot get it out of my head.|}", nervy | warm },
        { "Somebody died. <At>. {They put a sheet over.|}", kid } } },
    { on(T::Crash), {
        { "There was a crash<at> <when>. {Glass everywhere.|Two cars, and a lot of shouting.|}" },
        { "Did you see the cars<at>? {Folded up like paper.|}" },
        { "Two of them ran into each other<at>. {Both were right, of course.|}", funny | sour } } },
    { on(T::Fire), {
        { "There {is|was} a fire<at>{ <when>|}. {Smoke right over the roofs.|Three engines.|}" },
        { "It burned<at> <when>. {They got everybody out, I hope.|}", warm | nervy },
        { "Fire<at>! With engines! {And a ladder!|}", kid } } },
    { on(T::Theft), {
        { "<Who> robbed somebody<at> <when>. {In broad daylight.|}" },
        { "There is a thief about. <Who>,<at>, <when>." },
        { "Hold on to your bag<at>. {Somebody was robbed there <when>.|}", old | nervy | warm },
        { "<Who> took a car<at>. {Got in and off.|}", slang | young } } },
    { on(T::Damage), {
        { "<Who> {smashed something|was breaking things}<at> <when>." },
        { "Have you seen what it looks like<at>? {<Who>, they say.|Somebody will have to pay for that.|}" } } },
    { on(T::Threat), {
        { "<Who> pulled a gun on somebody<at> <when>." },
        { "<Who> [was] waving a gun about<at>. {I went in at the first door.|}" },
        { "There is a man with a gun<at>. {Or there was, <when>.|}", nervy | curt } } },
    { on(T::Reckless), {
        { "<Who> [drive] like {a madman|the devil}. {On the pavement, <when>!|}" },
        { "<Who> nearly ran people over<at> <when>." },
        { "One takes one's life in one's hands crossing the street. <Who>,<at>, <when>.", old | formal } } },
    { on(T::Hurt), {
        { "Somebody was run over<at> <when>. {<Who>, and did not even stop.|}" },
        { "<Whomn> got hurt<at> <when>. {It was <who>.|The ambulance came.|}" },
        { "<Who> hurt somebody badly<at>. {<When>.|}" } } },
    { on(T::Rescue), {
        { "<Who> pulled somebody out<at> <when>. {Did not think twice.|Just went in.|}" },
        { "<Who> saved a life<at>. {There are still such people.|}", warm | old },
        { "Do you know what <who> did? Saved somebody. {Properly saved.|}<When>." , chatty | young | kid } } },
    { on(T::Arrest), {
        { "They have arrested somebody<at> <when>. {<Who>.|High time.|}" },
        { "The police took <whoo> away<at>. {In cuffs.|}" } } },
    { on(T::Event), {
        { "There is something on<at>{ today|}. {Music, people, the lot.|}" },
        { "You should go and look<at>. {Half the street is there.|}" } } },
    };
    return all;
}

} // namespace pm
