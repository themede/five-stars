// Everything round the news: how two begin and end, how they are, what they make of what they
// hear, the weather, the plans. See SoulSay.h.
#include "SoulSay.h"

namespace pm {
using namespace soulvoice;
using O = SoulOn;

const std::vector<SoulSheet>& soulSheetsTalk() {
    static const std::vector<SoulSheet> all = {
    // ================================ to begin ================================
    { O::Hello, {
        { "{Hello|Hi|Hey}, <you>." }, { "<You>! {Hello.|Hi there.|Fancy that.|}" }, { "{Look who it is.|There you are.|} <You>." },
        { "<You>! {I was just thinking of you.|Talk of the devil.|What are you doing here?}", chatty | warm }, { "Hey{ hey|}, <you>. {What's up?|All good?|}", slang | young },
        { "Good day, <you>.", formal | old }, { "<You>.", curt }, { "Hi <you>! {Guess what!|Look at my shoes!|}", kid }, { "Oh! <You>. {You gave me a start.|}", nervy }, { "<You>, {as I live and breathe|in the flesh}.", funny | old } } },
    { O::HelloLate, { { "<You>! {At this hour?|Still up?|You are out late.}" }, { "Evening, <you>. {Cannot sleep?|}", old | formal }, { "<You>, hey. {Night's young.|}", young | slang } } },
    { O::HelloKin, { { "There you are{, <you>|}." }, { "<You>! {Have you eaten?|You are not wearing a scarf.|Come here.}", warm | old }, { "{Hey|Hi}, <you>. {Mom is looking for you.|}", kid | young }, { "Oh, it's you. {Good.|}" }, { "<You>. {You could call, you know.|}", sour | old } } },
    { O::HelloCool, { { "<You>." }, { "Oh. <You>. {Hello.|}" }, { "Hm. {You.|<You>.}", sour | curt }, { "<You>. {I nearly went the other way.|I did not see you. I tried.|}", funny | sour } } },
    { O::HowAre, { { "How are you?" }, { "{How's things|How goes it|You well}?" }, { "{How have you been|What's new with you}?", chatty | warm }, { "{All right|You good}?", slang | curt | young }, { "{And the family|And at home}? {All well?|}", old | formal }, { "You look {tired|well|as if you had slept}. {Are you?|}", warm | funny } } },
    { O::FineGood, { { "{Good|Fine|Very well}, {thanks|thank you}. {You?|And you?|}" }, { "Could not be better. {Do not tell anybody.|}" , funny | chatty }, { "{Can't complain|Never better}. {So I won't.|}", slang | old }, { "I woke up singing. {The neighbours banged.|}", funny | warm }, { "Good! {I am seven centimetres taller.|I got a star.|}", kid }, { "Well, I am glad to say.", formal }, { "One of those days when {everything works|even the bus comes}.", chatty } } },
    { O::FineSo, { { "{So-so|Getting by|Not bad|You know how it is}. {You?|}" }, { "{Alive|Upright|Still here}. {It is a start.|}", funny | sour | old }, { "{Busy|Tired|Fine}. {Ask me on Sunday.|}", curt }, { "Same as ever. {Same shoes, same stairs.|}" }, { "Meh.", kid | young } } },
    { O::FineBad, { { "{Do not ask|Better not ask|Could be worse, I suppose}." }, { "It has been {a week|one of those days|a rotten day}." }, { "How do I look? {That is how I am.|}", sour }, { "Not great{, to be honest|}. {Thanks for asking.|}", warm | young } } },
    { O::FineIll, { { "I have got {a cold|this cough|something}. {Do not come too near.|}" }, { "{Ill|Half dead|Streaming}. I should be in bed." }, { "It is my chest. {And my back. And my feet.|}", old }, { "I threw up! {Twice!|}", kid } } },
    { O::FineTired, { { "{Dead on my feet|Worn out|I could sleep standing}. {You?|}" }, { "I have slept {four hours|not at all|like a cat on a radiator: badly}.", chatty | funny }, { "Tired. {Next question.|}", curt | sour } } },
    { O::FineHungry, { { "{Starving|Hungry}. {Have you eaten?|I have had a coffee and a mint today.|}" }, { "I could eat the {menu|table}.", funny | slang | young }, { "Hungry! {Always.|}", kid } } },
    { O::FineBroke, { { "Broke{, but standing|}. {You?|}" }, { "Ask me again on payday." }, { "I am living on {toast|soup|good will}.", funny | young | old }, { "Money, money. {There is none.|}", sour } } },
    { O::FineAngry, { { "{Furious|Fuming}, if you want to know." }, { "Do not get me started." }, { "I could {bite somebody|kick a bin}. {Not you.|}", funny | slang }, { "I am trying to be calm. {It is not working.|}", formal | warm } } },
    { O::FineAfraid, { { "{Jumpy|Nervous}. {With all that is going on.|}" }, { "I keep looking over my shoulder{, to tell you the truth|}." }, { "I do not like being out just now.", nervy | old } } },
    { O::FineSad, { { "{A bit low|Not so good}. {It passes.|They say it passes.|}" }, { "I am all right. {I am not, but I am all right.|}" }, { "It is quiet at home. {Too quiet.|}", old | warm } } },
    { O::FineLove, { { "{Wonderful|Floating}. {Do not ask why.|You can ask why.|}" }, { "I have not slept, and I do not care.", young | chatty }, { "I am {grinning like a fool|humming again}. {You noticed?|}", old | funny | warm } } },
    { O::Off, { { "I am {on my way|off} <aim>." }, { "{Where am I going?|Me?|} <Aim>." }, { "I have to go <aim>, and {then home|then we shall see}.", chatty }, { "Just <aim>. {And you?|}" } } },
    { O::OffLate, { { "I have to run, I am late." }, { "{Sorry|Can't stop}, I am late{ again|}." }, { "They will {have my head|dock me} if I am late {again|once more}.", slang | chatty | nervy } } },
    { O::Bye, { { "{Well|Right|Anyway}, {I must be off|see you|take care}." }, { "{Bye|See you}, <you>." }, { "{Look after yourself|Be good|Mind how you go}.", warm | old }, { "{Later|See you around|Take it easy}.", slang | young | curt }, { "Bye! Bye bye! {Bye!|}", kid }, { "Give my {best|love} to {everybody|the others}.", old | formal | warm }, { "I would stay, but {my feet have voted|then I would have to be interesting}.", funny } } },
    { O::ByeCool, { { "{Well|Right}." }, { "I will not keep you." }, { "That is all, then.", sour | formal }, { "{Go on, then|Bye}.", curt } } },

    // ================================ news ================================
    { O::Ask, { { "{Anything new|What's new|Heard anything}?" }, { "{So, tell me|Come on, what do you know}." , chatty | warm }, { "{Any news|What do they say}?", old | formal }, { "{What's the word|What did I miss}?", slang | young } } },
    { O::Lead, {
        { "{Have you heard|Did you hear}?" }, { "{You will not believe this|Listen to this}." }, { "{By the way|Oh, and}..." }, { "Listen." , curt }, { "{Sit down|Hold on to something}.", funny | chatty }, { "I should not say it, {but|only}...", formal | old }, { "{Get this|Yo, listen}.", slang | young },
        { "Guess what! {Guess! No, guess!|}", kid }, { "I was going to tell you:" }, { "It is none of my business, {but|of course}...", sour | old | chatty } } },
    { O::Nothing, { { "{Nothing|Not a thing}. {You?|}" }, { "Nothing ever happens. {Thank goodness.|}", old | nervy }, { "Same old, same old.", slang }, { "I am always the last to hear." }, { "{Quiet|All quiet}. {For once.|}" } } },
    { O::Src, {
        { "<From> told me." }, { "<From> says so." }, { "I have it from <from>." }, { "{So <from> says|That is what <from> says}, anyway." }, { "I am only {saying what <from> said|passing it on}.", nervy | formal }, { "<From> {knows somebody who was there|had it from somebody}.", chatty }, { "<From> said. {And you know <from>.|}", sour | funny } } },
    { O::SrcSaw, { { "I was there." }, { "I saw it {myself|with my own eyes}." }, { "I was {standing as near as I am to you|just across the street}.", chatty | nervy }, { "I saw. {I wish I had not.|}", warm | nervy }, { "Saw it.", curt | slang } } },
    { O::SrcAir, { { "It was on the {radio|news}." }, { "{They said it on the radio|It is in the paper}. {So it must be half true.|}", old | funny | sour }, { "It is all over the news.", young | chatty } } },
    { O::Judge, { { "{Terrible|Dreadful}." }, { "{What is the world coming to|Where will it end}?", old | formal }, { "{Unbelievable|I mean, come on}.", young | slang }, { "{It had to happen|I saw it coming}.", sour }, { "And nobody says anything." }, { "{Serves <him> right.|I never liked the look of it.|}", sour | curt }, { "People have their reasons. {I suppose.|}", warm } } },
    { O::JudgeGood, { { "{Good for <him>.|About time.}" }, { "I am glad. {Really.|}", warm | old }, { "{Some people have all the luck.|It will not last.}", sour }, { "{Nice|Sweet}.", slang | young }, { "It does one good to hear {something like that|it} for once.", old | chatty } } },
    { O::JudgeMine, { { "{But we manage.|It will work out.|What can you do?}" }, { "I do not want to talk about it. {I just did, I know.|}", funny | young }, { "{That is how it is.|There we are.}", old | curt }, { "Do not tell {anybody|everybody}.", nervy | formal } } },
    { O::Wow, { { "{No|Really|You don't say}!" }, { "{Get out of here|No way|Shut up}!", slang | young }, { "{Good heavens|My goodness|Lord}.", old | formal }, { "What? {When?|Where?|Who?}" }, { "{Serious|For real}?", young | curt }, { "WHAT!", kid }, { "I have to sit down.", funny | nervy }, { "And you only tell me now?", chatty } } },
    { O::WowGood, { { "{Oh, how lovely|That is good news|Good for them}!" }, { "{Nice one|Good stuff}.", slang | young | curt }, { "{Finally|At last}. {I had given up.|}", sour | funny }, { "{I am so glad|That makes my day}.", warm | old } } },
    { O::Pity, { { "{Poor thing|Oh no|How awful}." }, { "{I am sorry to hear that|That is hard}.", warm | formal | old }, { "{Rough|That stinks}.", slang | young }, { "Is there anything one can do?", warm }, { "I will look in. {With soup.|}", warm | old } } },
    { O::Doubt, { { "{I do not believe it|I find that hard to believe}." }, { "Who says so?" }, { "{Nah|Come off it}.", slang | curt }, { "That is not how I heard it." }, { "{People talk|They say a lot}.", sour | old }, { "Hm. {I would like to see that first.|}", formal } } },
    { O::Knew, { { "{I know|I heard|Yes, I heard}." }, { "{Old news|That is yesterday's|Everybody knows that}.", curt | sour | young }, { "<From> told me. {Terrible.|}" }, { "I know, I know. {My phone has not stopped.|}", chatty } } },
    { O::NoLike, { { "No, no. It was {different|not like that}. I was there." }, { "{That is not right|Wrong}. {I saw it.|I should know.}" }, { "Who told you that? {It was nothing of the kind.|}", old | formal }, { "{Nope|Uh-uh}. I saw it. {Listen:|}", slang | young | kid } } },
    { O::NoNotMe, { { "That is not true! {Who says so?|Who told you that?}" }, { "Me? {Never!|I never did!|Say that again.}" }, { "So that is what they are saying. {Well, it is a lie.|}", sour | old }, { "I beg your pardon? {Not one word of it is true.|}", formal }, { "I did not! {I DID NOT!|}", kid } } },
    { O::Sorry, { { "{Sorry|Oh}. {I only said what I heard.|I should have known.}" }, { "Then I will not say it again." }, { "{My mistake|My bad}.", slang | young | curt }, { "Forgive me. People talk such rubbish.", formal | old | warm } } },
    { O::Swear, { { "{I swear|On my life|Cross my heart}." }, { "Ask anybody." }, { "Would I {lie to you|make that up}?", funny | chatty } } },
    { O::Advice, { { "{Watch yourself|Be careful}." }, { "I would keep {out of it|away from there} if I were you." }, { "Lock your door. {I do.|}", nervy | old } } },
    { O::Shun, { { "Then I will not go there." }, { "{Good to know|Thanks for telling me}. I was going to go there." }, { "I have been saying so for years.", old | sour } } },

    // ================================ what else there is ================================
    { O::Rain, { { "{This rain|What weather}. {My shoes!|Not a dry thread on me.|}" }, { "{Wet enough for you|Lovely weather}, {isn't it|for ducks}.", funny | old | sour }, { "It is going right through my coat." }, { "I have three umbrellas at home. {At home.|}", chatty | funny } } },
    { O::Hot, { { "This heat. {I am melting.|You could fry an egg on the pavement.|}" }, { "I sleep with the window open and the fan on. {I do not sleep.|}" } } },
    { O::Cold, { { "{It is freezing|This cold}. {I cannot feel my ears.|}" }, { "I have got two sweaters on. {Can you tell?|}", funny | warm | chatty }, { "It gets into the bones.", old } } },
    { O::Snow, { { "Snow! {Look at it!|}", kid | warm | young }, { "It is pretty for an hour. {Then it is slush.|}", sour | old }, { "Mind the steps, they are like glass." } } },
    { O::Fair, { { "{Nice day|Lovely out}, {isn't it|for once}." }, { "One ought to {sit in the park|be outside} on a day like this." }, { "{Sun's out|Finally some sun}.", slang | curt | young } } },
    { O::Money, { { "{Have you seen what they want for eggs?|Everything costs more.} {And one gets less.|}" }, { "The rent is due on Monday. {It is always due on Monday.|}", funny | sour | chatty }, { "I am putting something by. {A little.|For the winter.|}", old | formal } } },
    { O::Work, { { "{Work is work|They keep us busy}. {You know.|}" }, { "We are {two men short|run off our feet}.", slang | curt }, { "I like my work, {strange as it sounds|I must say}.", warm | funny }, { "Another meeting about meetings.", formal | funny } } },
    { O::WorkBad, { { "My boss had a go at me. {Over five minutes!|In front of everybody.|}" }, { "One more time and I am out of a job. {They said so.|}", nervy }, { "I ought to look for something else." }, { "They think one is made of iron.", sour | old | slang } } },
    { O::Kids, { { "The {little one|kids}! {Not one quiet minute.|They grow while you look.|}" }, { "{School rang|They want new shoes}. {Again.|}", chatty | sour }, { "Mine can {count to a hundred|whistle} now. {All day.|}", warm | funny } } },
    { O::Memory, { { "Do you remember <when>? {<X>.|}" }, { "I keep thinking of <when>. {<X>.|}" , warm | old }, { "<When> I <x>. {Still smiling.|Still.|}" } } },
    { O::Plan, { { "I am {going|off} <aim> later. {Come along?|}" }, { "And {then|afterwards} I want to go <aim>. {If I get round to it.|}" } } },
    { O::Late, { { "{Is it that late?|Look at the time.}" }, { "I should have been there {ten minutes ago|already}." } } },
    { O::Dinner, { { "{What are you eating tonight|Have you got anything in the house}?" }, { "I am making soup. {Enough for the whole street, as always.|}", old | warm }, { "Pizza. {Again.|I regret nothing.|}", young | slang } } },

    // ================================ between two ================================
    { O::DateAsk, { { "{Shall we|How about|Do you feel like} <x>? {<When>?|}" }, { "We should {see each other properly|do this again}. <X>?", warm | chatty }, { "<X>. {My treat.|You and me.|What do you say?}", slang | young | curt }, { "Would you do me the pleasure? <X>.", formal | old } } },
    { O::DateYes, { { "{Gladly|Yes, let's|Good idea}." }, { "{I'm in|Deal|Sure}.", slang | young | curt }, { "I would like that. {Very much.|}", warm | old | formal }, { "I will bring {an appetite|the bad jokes}.", funny } } },
    { O::DateNo, { { "{I can't then|That is no good for me}. {Another time.|}" }, { "{I would love to, but|Ah,} I have {something on|promised already}." , warm | formal }, { "Nah. {Not this week.|}", slang | curt } } },
    { O::DateRemind, { { "{We are still on|You have not forgotten}? <X>." }, { "<X>, {remember|you promised}." }, { "See you then! <X>!", chatty | young } } },
    { O::OweAsk, { { "{Listen|I do not like to ask}: the <sum>." }, { "When do I {see my money|get my <sum> back}?", curt | sour | slang }, { "You still owe me <sum>. {I am only mentioning it.|}" } } },
    { O::OweSorry, { { "{I know, I know|I have not forgotten}. {Friday.|As soon as they pay me.|Next week, I swear.}" }, { "You will get it. {Every cent.|}" }, { "Do not look at me like that. {I will have it on Friday.|}", funny | slang } } },
    { O::Thanks, { { "{Thanks for the other day|I have not thanked you properly}. {I mean it.|}" }, { "I will not forget what you did." , warm | old | formal }, { "I owe you one.", slang | curt | young } } },
    { O::Love, { { "I {missed you|have been looking forward to this all day}." }, { "You look {lovely|good|like trouble, the nice sort}." }, { "Come here.", curt | slang }, { "How is it that you get {better|prettier} every {day|week}? {It is not fair.|}", funny | chatty | old } } },
    { O::LoveBack, { { "{I missed you, too|So have I}." }, { "{Stop it|You say that to everybody}. {Do not stop.|}", funny | young }, { "You old {charmer|fool}.", old | warm }, { "{Mm|You}.", curt } } },
    };
    return all;
}

} // namespace pm
