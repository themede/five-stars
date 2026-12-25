// What people talk about when nothing has happened: their work, each trade its own; the weather,
// the money, the children, the house. More of what is in SoulSayTalk.cpp and SoulSayYou.cpp, for those
// whose lives it is out of. See SoulSay.h.
#include "SoulSay.h"

namespace pm {
using namespace soulvoice;
using O = SoulOn;

const std::vector<SoulSheet>& soulSheetsLife() {
    static const std::vector<SoulSheet> all = {
    // ================================ work ================================
    { O::Work, {
        // at a desk
        { "They have moved my desk {again|nearer to the door}. {I think it is a hint.|The plant did not survive it.|}", office },
        { "{Forty|Sixty|A hundred} messages before lunch, and {all of them|half of them} urgent. {Not one was.|}", office },
        { "The lift is out, and we are on the {ninth|eleventh|fourteenth} floor. {I have calves like a cyclist.|}", office },
        { "We have a new form for asking for forms.", office | funny },
        { "Somebody {eats my lunch out of the fridge|takes my stapler}. {I have a list of suspects.|I have started to label things.|}", office },
        { "They want the figures by Thursday. {Which figures, they do not say.|The figures do not want to.|}", office },
        { "My chair squeaks. {It is the most interesting thing that happens there.|}", office | funny },
        { "We closed the quarter. {Nobody clapped.|There was cake, a small one.|}", office | formal },
        { "I typed the same letter {nine|twelve} times today. {With nine different mistakes.|}", office },
        // with the hands
        { "We are pouring concrete {tomorrow|on Friday}, if it stays dry. {It never stays dry.|}", hands },
        { "My back knows every {crate|beam|engine} of this week by name.", hands },
        { "They sent the wrong {pipes|bolts|parts} again. {So we drank coffee until noon.|We made them fit. Do not tell anybody.|}", hands },
        { "Up at five, there at six, and the {foreman|boss} turns up at nine {with a doughnut|and asks why it is not done}.", hands },
        { "The new boy {painted himself into a corner|hammered his own thumb|locked the keys in the van}. {On his first day!|We have all done it.|}", hands },
        { "It is a good crew. {Loud, but good.|You can turn your back on them.|}", hands | warm },
        { "Somebody parks in front of the gate {every|every single} morning. {Every morning I learn a new word.|}", hands | funny },
        { "We had the street open {for the third time|again}. {They ought to put in a zip.|}", hands },
        // behind a counter
        { "A woman tried on {eleven|fourteen} hats today and bought {a button|none}.", shop },
        { "They all want change, and nobody has any.", shop },
        { "I say \"can I help you\" {in my sleep|to my cat}. {She says no, too.|}", shop | funny },
        { "It was dead until noon, and then they {all came at once|came like a bus party}.", shop },
        { "One of them brought back {shoes he had worn for a year|half a cheese}. {\"They pinch,\" he says.|With a straight face!|}", shop },
        { "We are doing the shelves {tonight|tomorrow}. {Counting tins until midnight.|}", shop },
        { "Delivery came late, and half of it was {wet|somebody else's}.", shop },
        // at the stove and at the tables
        { "Table four sent the soup back {twice|three times}. {It was too much like soup.|The third time I sent him out to it.|}", food },
        { "{Eighty|A hundred and ten} lunches, and {one pair of hands|the dishwasher broke}.", food },
        { "The tips were good today. {One left me a poem.|One left a button.|}", food },
        { "We are out of onions. You cannot run a kitchen without onions. {I said so in March.|}", food },
        { "They want it without salt, without fat and {quickly|by yesterday}. {I bring them water.|}", food | funny },
        { "I burnt my hand {again|on the big pan}. {You should see the pan.|}", food },
        { "Somebody proposed at table {six|two}. {She said she would think about it. Over dessert!|She said yes. We all got champagne. A drop.|}", food | warm },
        // with the sick and the small
        { "{Two nights|Three shifts} in a row. {I talk to the coffee machine now.|}", care },
        { "An old man told me his whole life today{, and it was worth hearing|}. {I was late for everything after that.|}", care | warm },
        { "Everybody has got it at the moment, the coughing thing. {I hold my breath.|}", care },
        { "They are short of people on every floor. {And of floors.|}", care },
        { "One of the little ones asked me {where the sky ends|whether I sleep at the school|if I was there when they built the bridge}.", teach },
        { "{Thirty|Twenty-eight} essays about \"my holidays\". {All of them were at the beach. It rained the whole summer.|}", teach },
        { "They were quiet today. {Too quiet. I found the frog later.|I looked for the reason and did not find it.|}", teach | funny },
        { "Somebody brought back a book that was {eleven|thirty} years late. {I let him off.|With a sandwich in it.|}", teach },
        // out and about
        { "{Forty|Fifty-two} parcels, and not one lift that works.", street },
        { "A dog on {every|every second} landing. {They know me. They do not like me.|}", street },
        { "I know this town by its doorbells.", street },
        { "I have been all round the {park|quarter} twice since breakfast. {My shoes want a rise.|}", street },
        { "Nights are quiet. {You hear the building breathe.|You begin to talk to the keys.|}", street },
        { "They walked mud over my clean floor. {Eleven people, eleven pairs of boots.|I had only just done it.|}", street },
        { "I found {a ring|a set of teeth|forty dollars} while cleaning. {I handed it in. Of course I did.|Nobody has asked for it yet.|}", street },
        // with an idea
        { "I sold {a picture|a drawing|two}! {To my aunt, but still.|To a dentist.|}", art },
        { "I have been looking at the same {blue|line|white wall} for a week. {It is looking back.|}", art },
        { "They want something \"cheerful\" for a lobby. {I do not do cheerful.|I am doing cheerful. It pays.|}", art },
    } },
    { O::WorkBad, {
        { "They looked at the clock when I came in. {Nobody said anything. That is worse.|Then they looked at me.|}" },
        { "The {boss|manager} wants \"a word\" tomorrow. {It is never one word.|I have not slept since.|}" },
        { "My neighbour at the next desk gets the praise, and I get the {folders|phone}.", office },
        { "They want to do it with two men less. {Then they can carry it themselves.|}", hands },
        { "They took it out of my pay. {A broken plate! Four dollars!|}", food | shop },
        { "I said what I thought. {For once. We shall see.|}", sour | hands | young },
        { "If the phone rings once more, {I am throwing it in the river|I will eat it}.", office | shop | funny },
        { "I counted: {eleven|nine} days without one off.", care | food | street } } },
    { O::YouJob, {
        { "I carry things up and other people carry them down again. {It is called logistics.|}", street | hands },
        { "I feed people<at>. {It is honest.|They come back, so it cannot be so bad.|}", food },
        { "I sit<at> and look at a screen until it is dark. {Then I go home and do the same.|}", office },
        { "I sell people<at> what they did not know they wanted.", shop },
        { "I look after people. {They do not always want it.|Somebody has to look after me, some time.|}", care },
        { "I teach. {Or I talk, and they look out of the window.|}", teach },
        { "I make pictures. {You have not heard of me. Nobody has.|}", art } } },

    // ================================ weather ================================
    { O::Rain, {
        { "They said {a shower|dry until evening}. {They ought to look out of the window.|}" },
        { "The gutter in front of my door is a {river|lake}. {I jump. Every morning I jump.|}" },
        { "Good for the trees, they say. {I am not a tree.|}", funny | sour | old },
        { "I have been wet since {breakfast|I left the house|Tuesday}." },
        { "My umbrella went inside out{ at the corner|}. {It looked surprised.|I left it in the bin.|}" },
        { "The drains are up again on {my street|the avenue}." },
        { "I like it, you know. {Everybody walks faster and nobody talks.|The smell of it.|}", warm | art },
        { "You need gills in this town." , slang | funny },
        { "It rained like this {the year I was married|when I first came here}.", old } } },
    { O::Fair, {
        { "{Not a cloud|Look at that sky}. {One could forgive them almost anything.|}" },
        { "I came the long way round, for the sun." },
        { "They have put the chairs out{ in front of the cafe|}. {First come, first served.|}" },
        { "Even the pigeons look {washed|pleased with themselves}." },
        { "It cannot last. {Make the most of it.|}", sour | old },
        { "One should {call in sick|be a cat} on a day like this.", young | funny | office },
        { "The light is good today. {Between the houses, look.|}", art },
        { "I opened all the windows {this morning|at home}. {Now I have the whole street in the kitchen.|}" },
        { "The leaves are {turning|coming down} in the park. {You should go and see.|}" },
        { "Shirtsleeves, in this month!" , old | chatty } } },
    { O::Cold, {
        { "My {radiator|heating} {knocks|bangs|hisses} all night and stays cold. {It is all talk.|}" },
        { "There is ice on the {inside of the window|steps}." },
        { "I am wearing everything I own.", young | funny },
        { "{Soup weather|Bed weather}, that is what it is." },
        { "The wind comes up the avenue like a {knife|train}." } } },
    { O::Hot, {
        { "The tar sticks to my {shoes|heels}." },
        { "There is not a fan to be had in {the whole quarter|any shop}." },
        { "The {children|kids} have got the hydrant open. {I nearly joined them.|}", warm | funny },
        { "I moved my bed {next to the fridge|onto the fire escape}. {Do not laugh.|}", young | funny } } },
    { O::Snow, {
        { "Nobody has cleared {our steps|the pavement}. {They wait for spring.|}" },
        { "The buses have given up. {So I walk, like a polar explorer.|}" },
        { "It is so quiet when it snows. {Did you notice?|}", warm | art } } },

    // ================================ money, house, food ================================
    { O::Money, {
        { "I have <x> on me until payday. {It is an interesting sum.|Do not make me laugh, it costs energy.|}" },
        { "They want <x> for {a haircut|two bags of groceries|a pair of soles}. {I asked twice.|I put it back.|}" },
        { "{My landlord|The house} has written. {It was not a love letter.|I put it with the others.|}" },
        { "I found a {ten|five} in my winter coat. {I feel like a banker.|}", funny | young | chatty },
        { "One works, and one works, and where does it go?", old | hands | food },
        { "I keep a jar for {the holidays|bad days|a new stove}. {It is mostly buttons.|}", warm | old | funny },
        { "If I give up coffee I can have a holiday in {nine|eleven} years.", funny | office },
        { "They have put the {fare|bread|rent} up again. {A little. It is always a little.|}" } } },
    { O::Dinner, {
        { "I could murder a {dumpling|pie|sandwich}." , slang | hands },
        { "There is {half an onion|one egg} in my fridge, and it is {looking at me|not getting younger}.", young | art | funny },
        { "{Fish|Cabbage|Meatballs} tonight. {They complain, and then they eat it all.|}", old | warm },
        { "Somebody ought to cook for me for once.", food | care },
        { "I bought {a chicken|too many potatoes}. {Come round, if you like.|}", warm | chatty },
        { "It is my turn to cook. {They have already ordered.|God help us.|}", young | funny } } },
    { O::Kids, {
        { "He {asks why|wants a dog} from morning till night. {I have run out of becauses.|}" },
        { "She has learnt to slam doors. {Eight years old!|}" },
        { "They have {a play|a match|a concert} on Friday. {Mine is a tree.|Mine stands at the back and waves.|}", warm | chatty },
        { "One of them has a loose tooth, and the whole house has to look at it." },
        { "Homework! {I do not understand it either.|They count differently now.|}" },
        { "I found a {snail|sandwich} in the school bag. {From last week.|}", funny } } },
    { O::Plan, {
        { "I want to go <aim>, before {it gets dark|they close|I change my mind}." },
        { "I still have to go <aim>. {And I have not even had a coffee.|Today, if possible.|}" },
        { "If I get done in time I will go <aim>." } } },
    // ================================ on hearing it ================================
    { O::Shun, {
        { "And I {nearly went there today|had an appetite for it}." },
        { "That is one less, then." , sour | curt },
        { "I will tell {my people|the others}." , warm | chatty },
        { "Pity. It used to be {good|the best round here}.", old },
        { "Again? {They never learn.|}" } } },
    { O::JudgeGood, {
        { "{There is hope yet|You see}." }, { "And about time that somebody had some luck." }, { "I am almost jealous.", funny | young }, { "<He> [have] earned it." } } },
    { O::Judge, {
        { "One should not laugh. {But.|}", funny }, { "It is none of our business. {Go on.|}", chatty | funny }, { "What did <he> think would happen?" }, { "I would not want to be in <his> shoes." }, { "I always said so. {Well, I thought it.|}", old | sour } } },
    { O::WowGood, { { "{Look at that|Well, well}!" }, { "{Honestly|Really}? How nice." }, { "Then {congratulations|bravo} are in order." , warm | formal }, { "Ha! {I knew it.|}", slang | chatty | funny }, { "Yay!", kid } } },
    { O::Pity, { { "{And how is <he> taking it|What will <he> do now}?" }, { "That is not {fair|right}." }, { "I must {ring|write to} <him>.", old | warm }, { "Man. {Just when things were looking up.|}", slang | young } } },
    { O::Lead, {
        { "{You did not hear it from me|Between you and me}..." }, { "I nearly forgot:" }, { "Now this will interest you." , formal | old }, { "I have been carrying this about since {this morning|yesterday}.", chatty }, { "OK, so.", young | slang } } },
    { O::Nothing, { { "I have been {asleep|at work}. What would I know?" , hands | office | care } } },
    // ================================ hello and goodbye ================================
    { O::Hello, {
        { "{You look busy|You are miles away}, <you>." }, { "<You>! {Small town, isn't it?|Every time I turn a corner!|}" }, { "{Well, well|Aha}. <You>." }, { "<You>, {my dear|dear}.", old | warm }, { "{How's it going|What's good}, <you>?", young | slang | hands }, { "Oh, good, <you>. {I need somebody to complain to.|}", funny | sour | chatty },
        { "{Morning|Hello}, neighbour. {You are up and about.|}", old }, { "<You>! {Your coat is open.|You have something on your face. No, the other side.|}", funny | warm } } },
    { O::Bye, {
        { "{Well|So}, {the day is not getting longer|I have a pot on the stove|they are waiting for me}." }, { "{Do not be a stranger|Come round some time}.", warm | chatty | old }, { "{Until next time|So long}, <you>." }, { "{Peace|Laters}.", young | slang }, { "Right. {Back into it.|Onwards.|}", hands | office | care }, { "{Greetings|Regards} at home.", formal }, { "{Good talk|Well, that was cheerful}.", funny | sour } } },
    { O::HowAre, { { "How is life?" }, { "{Still at it|Holding up}?", hands | old }, { "How is the {knee|back|landlord}?", old | hands | funny }, { "{Did you sleep|Are you eating properly}?", warm | care | old } } },
    { O::FineSo, { { "I am {up, washed and dressed|awake}. {Do not ask for more.|}", funny }, { "It is {Monday inside me|a grey sort of day in here}.", art | funny }, { "One gets by. {One always gets by.|}", old }, { "{Middling|Could be worse}." }, { "Ask my feet.", hands | food | care | street } } },
    { O::FineGood, { { "{Splendid|Top form}. {It must be a mistake.|}", funny | old }, { "I slept, I ate, {nobody shouted at me|the sun is out}. What more do you want?" }, { "{Great|Brilliant}!", young | kid }, { "I have a day off tomorrow. {Can you tell?|}", hands | food | care | shop } } },
    { O::Knew, { { "{The whole street knows|They are all talking of it}." }, { "You are the {second|third|fourth} to tell me." }, { "I was going to tell YOU.", chatty | funny }, { "I know. {I have known for ages.|}", kid | young } } },
    { O::Doubt, { { "{Are you sure|You are making that up}?" }, { "From whom have you got that?" }, { "That does not sound like <him>." }, { "I will believe it when I see it." }, { "Pull the other one.", old | hands | funny } } },
    { O::Wow, { { "{You are joking|Go on}!" }, { "{Here|In our street}?" }, { "I leave the house for five minutes..." , funny }, { "{Blimey|Holy smoke}.", hands | slang | old }, { "And then? {What did they do?|}", kid | chatty | young }, { "I am speechless. {Nearly.|}", funny | formal } } },
    { O::Src, { { "Ask <from>, if you do not believe me." }, { "<From> let it slip." }, { "At least, that is how <from> tells it." }, { "<From> is telling everybody." }, { "I got it from <from>. {Do not say so.|}", nervy | young } } },
    { O::SrcSaw, { { "I happened to be {passing|there}." }, { "I was looking right at it." }, { "I have eyes in my head.", old | sour | hands } } },
    { O::Ask, { { "{And round your way|And what do you hear}?" }, { "Tell me something {nice|I do not know}." }, { "Give me {news|gossip}. {I have had a dull day.|}", chatty | funny | office } } },
    // ================================ to the player ================================
    { O::YouHello, { { "{Yes, dear|Hello, young man}. {What is it?|}", old | warm }, { "{Hey, boss|Hello, chief}. {Need something?|}", hands | shop | food }, { "Hi. {If it is about the noise, that was upstairs.|}", art | funny }, { "Can I help? {Are you hurt?|You look pale.|}", care } } },
    { O::YouNews, { { "{Come closer|Lean in}." , nervy | chatty | funny }, { "One hears {this and that|a thing or two}." }, { "Since you ask:" }, { "It depends what you call news.", formal | sour | old } } },
    { O::YouNoNews, { { "I have been {working|asleep|indoors}. {Ask somebody with time.|}", hands | food | care | office }, { "It has been {dead|as quiet as a library}. {I should know.|}", teach | shop }, { "Not a thing. {It worries me.|}", nervy | old } } },
    { O::YouBye, { { "{Safe home|Mind the traffic}." , warm | old | care }, { "{Nice meeting you|Well, that was that}." }, { "{Come by the shop|Come and eat with us} some time.", shop | food } } },
    };
    return all;
}

} // namespace pm
