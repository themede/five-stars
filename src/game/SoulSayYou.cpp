// What they say to him, and of him while he stands there: out of what he has done to them, what
// they have heard, and whether they know that it is he. See SoulSay.h.
#include "SoulSay.h"

namespace pm {
using namespace soulvoice;
using O = SoulOn;

const std::vector<SoulSheet>& soulSheetsYou() {
    static const std::vector<SoulSheet> all = {
    { O::YouHello, { { "{Hello|Hi|Good day}. {Can I help you?|Yes?|}" }, { "{Hey|Hi there}. {What's up?|}", slang | young }, { "Hello! {Are you lost? People who stop me are mostly lost.|}", chatty | funny }, { "Yes? {I am in a hurry.|}", curt }, { "Good day to you.", old | formal }, { "Oh. Hello. {You startled me.|}", nervy }, { "Hello mister! {Is that your real coat?|My name is <me>.|}", kid } } },
    { O::YouHelloKnown, { { "{You again|Oh, it's you}. {Hello.|How are you?|}" }, { "{Hey|Hi}, {I know you|we have met, haven't we}." }, { "Back again? {You must like it here.|}", chatty | warm | funny }, { "{Hello, hello|There you are}. I was wondering whether I would see you.", warm | old } } },
    { O::YouHelloFond, { { "There {you are|he is}! {It is good to see you.|How are you?|}" }, { "My friend! {What can I do for you?|Anything you need.|}", warm | chatty | slang }, { "It's you! {I tell everybody about you.|}", kid | old | chatty }, { "I have not forgotten, you know. {Hello.|}", formal | old } } },
    { O::YouHelloAfraid, { { "{Please|Oh}. {I do not want any trouble.|What do you want?|}" }, { "I have {nothing on me|not said anything}. {To anybody.|}" }, { "{Yes|Hello}. {I was just going.|}", curt | formal }, { "I have children. {Please.|}", warm | nervy } } },
    { O::YouHelloGrudge, { { "You. {You have got a nerve.|}" }, { "{What do you want|You again}? {Have you not done enough?|}" }, { "I know you. {And not because I want to.|}", sour | old | formal }, { "Oh no. {Not him.|Go away.|}", kid | nervy } } },
    { O::YouHelloSour, { { "{What|Yes}?" }, { "{I am not buying anything|Whatever it is, no}." }, { "Must you? {Today?|}", funny | formal | old } } },
    { O::YouWho, { { "I am <me>. {And you?|}" }, { "<Me>. {Everybody here knows me.|I live round here.|}" }, { "The name is <me>. {Yours?|}", slang | old | formal } } },
    { O::YouFine, { { "{Me|I}? {Nice of you to ask.|Nobody asks that and waits for it.|}" }, { "{Kind of you to ask|Since you ask}." }, { "Me? {OK.|All right.|}", curt | young | slang } } },
    { O::YouOff, { { "I am on my way <aim>." }, { "<Aim>. {Why?|You?|}" }, { "<Aim>, {if you must know|not that it is any of your business}.", sour | curt | formal }, { "Where am I going? <Aim>. {Nice of you to take an interest.|Do you want to come? No, I am joking.|}", chatty | funny | warm } } },
    { O::YouNews, { { "{Well|Let me think}..." }, { "You have come to the right person.", chatty | funny }, { "You did not hear this from me.", nervy | formal | chatty }, { "{Round here|Lately}?" }, { "Something, yes.", curt } } },
    { O::YouNoNews, { { "{Nothing|Not that I know of}. {It is quiet.|}" }, { "I {keep to myself|do not listen to talk}.", curt | formal | nervy }, { "I am the last to hear of anything. {I only live here.|}", funny | sour | old } } },
    { O::YouNotTell, { { "I do not know you well enough for that." }, { "Who is asking? {Are you the police?|}", slang | sour | nervy }, { "One hears things. {One does not repeat them to everybody.|}", old | formal } } },
    { O::YouThanks, { { "I still have to thank you. {You <x>. That is not nothing.|I mean it.}" }, { "You <x>. {I have not forgotten it.|I tell people about it.|}" }, { "If you ever need anything: <me>. {You ask for <me>.|}", warm | slang | old } } },
    { O::YouGrudge, { { "You <x>. {You think I forget?|I do not forget.}" }, { "You <x>! {And now you stand there and talk about the weather?|}" }, { "First you <x>, and then \"hello\"." , sour | funny | old } } },
    { O::YouAfraid, { { "{Please, just go|I do not want to talk to you}." }, { "I do not know anything. {I did not see anything. I do not know anything.|}" }, { "I have heard about you. {Do not come any nearer.|}", nervy | old } } },
    { O::YouSorryYes, { { "{Well|All right}. {It takes something to say that.|Forgotten.|}" }, { "{Fine|OK}. {But do not do it again.|We are good.|}", slang | young | curt }, { "Apology accepted. {One hears it so seldom.|}", formal | old }, { "OK. {Friends?|}", kid } } },
    { O::YouSorryNo, { { "{Sorry|\"Sorry\"}. {That does not make it good.|You can keep it.|}" }, { "Words. {Show me.|}", curt | sour | old }, { "You <x>, and you say sorry? {It is not enough.|}" } } },
    { O::YouSorryWhat, { { "What for? {Do we know each other?|You have not done anything. Have you?|}" }, { "Sorry? {About what?|}" }, { "{It is all right, whatever it is|I forgive you. For what?}", funny | warm } } },
    { O::YouPraise, { { "{Oh|Me}? {Thank you!|You have made my day.|}" }, { "{Stop it|Go on}. {No, go on.|}", funny | chatty | young }, { "That is kind. {Nobody has said that since <when>.|}", old | warm }, { "Cool. {Thanks.|}", slang | young | kid | curt } } },
    { O::YouPraiseSour, { { "{What do you want|Is this a trick}?" }, { "Yes, yes. {And now?|}", sour | curt }, { "I am {spoken for|too old for this}.", funny | old | formal } } },
    { O::YouInsult, { { "{Excuse me|What did you say}?" }, { "And what are you, then? {Look at yourself.|}" }, { "{Say that again|Oh, you want to go}?", slang | young }, { "I shall pretend that I did not hear that. {I heard it.|}", formal | old | funny }, { "My mom says people who say that are {sad inside|stupid}.", kid }, { "Was that necessary?", warm | nervy } } },
    { O::YouName, { { "{Nice to meet you|Pleased to meet you}. I am <me>." }, { "<Me>. {Now we know each other.|}", chatty | warm | slang }, { "I will remember it. {I am good with names. It is faces.|}", funny | old | formal }, { "OK. <Me>.", curt | young | kid } } },
    { O::YouNameAgain, { { "You told me. {I am <me>, in case you forgot.|}" }, { "I know, I know. {I am not that old.|}", old | funny } } },
    { O::YouRumour, { { "{They say it was you|People say things about you}." }, { "I have heard about you. {From <from>.|}" }, { "Is it true, what they say? {About <place>?|}", chatty | young | nervy }, { "You are the one they talk about. {I thought you would be taller.|}", funny | old | kid } } },
    { O::YouLooks, { { "{There is talk of somebody in a <x>|They are looking for a man in a <x>}. {Like yours.|I am only saying.|}" }, { "Nice <x>. {There was a man in one just like it, <when>.|}", sour | funny | slang }, { "I would not go about in that <x> just now{, if I were you|}.", warm | old | nervy } } },
    { O::YouSaw, { { "{I was there|I saw it}." }, { "I saw something, yes." }, { "{Did I see it?|See it?} I was {standing right there|on the other side of the street}.", chatty | nervy } } },
    { O::YouSawNot, { { "{No|I did not see anything}. {I only heard it.|I was not there.|}" }, { "I came afterwards. {As always.|}", funny | sour | old } } },
    { O::YouSawFraid, { { "I saw nothing. {Nothing at all.|And I shall go on seeing nothing.}" }, { "You know very well what I saw. {I have said nothing. I will say nothing.|}" } } },
    { O::YouAsked, { { "The police were asking. {About a man in a <x>.|About somebody like you.|}" }, { "There was an officer here with a notebook. {I said I was new here.|}", warm | funny | slang | chatty } } },
    { O::YouBye, { { "{Bye|See you|Good day}." }, { "{Take care|Look after yourself}.", warm | old }, { "Right. {Later.|}", slang | young | curt }, { "Bye, mister!", kid } } },
    { O::YouEnough, { { "I {have to go|must be off}. {<Aim>.|}" }, { "{That is enough for one day|I have things to do}." }, { "It was nice, but {I am expected|the day has only so many hours}.", formal | old | chatty } } },
    { O::YouKnow, { { "<Who>? {Yes, I know <him>.|Of course.}" }, { "<Who>, <who>... {oh, <who>! Yes.|yes.}", old | funny | chatty } } },
    { O::YouKnowNot, { { "Never heard of <him>." }, { "The name says nothing to me." , formal | old }, { "Nope.", curt | slang | young | kid } } },
    { O::YouLocal, { { "I have lived {here all my life|round the corner for years}. {You see things.|}", old | chatty }, { "I live {just there|up the block}." } } },
    { O::YouJob, { { "I work<at>. {Somebody has to.|It pays the rent.|}" }, { "I am <x>. {For my sins.|}" }, { "What I do? {I am <x>.|}" } } },
    { O::YouAdvice, { { "{A piece of advice|If I may}: {eat somewhere else than <place>|do not go near <place> after dark}." }, { "You should try <place>. {Say <me> sent you. It does not help, but say it.|}", chatty | warm | funny } } },
    { O::YouLetGo, { { "Let me go. {Please.|}" }, { "Take what you want. {Only do not hurt me.|}" } } },

    { O::ThereHeIs, { { "{Do not look now|Psst}. {Is that not him?|That is him.|}" }, { "That one there. {In the <x>.|Look. No, do not look!|}" }, { "Is that the one from <place>?", old | chatty | nervy } } },
    { O::ThereGood, { { "That is the one who <x>. {A decent man.|}" }, { "See him? {He is all right. Trust me.|He <x>.}", slang | young | warm } } },
    { O::ThereBad, { { "Him. {He <x>.|I would cross the street.|}" }, { "Let us go over {there|to the other side}. {He <x>.|}", nervy | old | warm }, { "That is the one. {He <x>, and he walks about as if nothing had happened.|}", sour | formal } } },
    };
    return all;
}

} // namespace pm
