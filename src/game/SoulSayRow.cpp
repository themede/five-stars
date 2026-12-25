// Quarrels and what comes after them; what is said to oneself, and into the telephone. A row has
// a reason, and the reason is what they really have against each other. See SoulSay.h.
#include "SoulSay.h"

namespace pm {
using namespace soulvoice;
using O = SoulOn;

const std::vector<SoulSheet>& soulSheetsRow() {
    static const std::vector<SoulSheet> all = {
    { O::Row, { { "{You know what|Actually}? I have had {enough|it up to here}." }, { "{Do not start|Here we go again}." }, { "You never {listen|let one finish}! {Never!|}" }, { "And there is that tone again.", formal | sour | old }, { "What is your {problem|deal}?", slang | young }, { "You are mean! {And you smell!|}", kid }, { "I was in a good mood until {a minute ago|you came}." } } },
    { O::RowDebt, { { "{Where is my money|My <sum>, where is it}? {You have been eating out, I hear.|}" }, { "You owe me <sum>, and you stand there {smiling|in new shoes}!" }, { "I lent you <sum>. LENT!", slang | sour }, { "It is not the <sum>. It is that you {look the other way|think I would not notice}.", formal | warm | old } } },
    { O::RowStood, { { "I waited for you. {An hour! In the cold!|Like an idiot.|I ordered for two!}" }, { "You could have {called|said something}. {One word.|}" }, { "Where were you <when>? {Do not say you forgot.|}" }, { "The waiter felt sorry for me. The WAITER.", funny | chatty } } },
    { O::RowTold, { { "You have been {talking about me|telling stories about me}!" }, { "I know what you {say|said} about me. {<From> told me.|It comes back, you know.|}" }, { "Keep my name out of your mouth.", slang | sour | curt }, { "I had thought better of you than that.", formal | old | warm } } },
    { O::RowJealous, { { "Who is <whom>? {Look at me. Who?|}" }, { "People have seen you with <whom>. {PEOPLE HAVE SEEN YOU.|}" }, { "And <whom>? {You were working late, were you?|}", sour }, { "I am not jealous. I am asking about <whom>. {For the ninth time.|}", funny | formal | nervy } } },
    { O::RowHome, { { "{Who left the dishes|The sink|The rent, the dishes, everything}! {Me again, I suppose?|}" }, { "Do I look like {the maid|your mother}?" }, { "One thing. I asked you for ONE thing." }, { "You are never home{, and when you are, you are asleep|}." } } },
    { O::RowBack, { { "Oh, {now it is me|so it is my fault}!" }, { "{Lower your voice|People are looking}!", formal | nervy | old }, { "{You are one to talk|Look who's talking}!" }, { "That is {not true|a lie} and you know it." }, { "{Whatever|Yeah, yeah}.", young | curt | slang }, { "I do not have to listen to this." }, { "Did NOT!", kid } } },
    { O::RowEnd, { { "I am going. {Do not follow me.|}" }, { "{Forget it|Leave me alone}. {Just forget it.|}" }, { "We have nothing more to say to each other.", formal | old }, { "{You can|Go and} {get lost|jump in the river}!", slang | young | sour }, { "I am telling Mom!", kid }, { "Good BYE!" } } },
    { O::MakeUp, { { "{Listen|Look}. {I am sorry.|I was wrong.|About the other day.} {I mean it.|}" }, { "I should not have said that. {Any of it.|}" }, { "Can we {stop this|start again}?" }, { "I practised this on the way and now it is gone. I am sorry.", nervy | warm | young }, { "I was an ass. {There.|}", slang | funny | old } } },
    { O::MakeUpYes, { { "{Me, too|It is all right}. {Come here.|}" }, { "Forget it. {I have.|}" }, { "It takes two. {I was no better.|}", warm | old | formal }, { "You were. {But I missed you.|Buy me a coffee.|}", funny | slang } } },
    { O::MakeUpNo, { { "{It is not that simple|Not today}." }, { "Words, words." , sour | old | curt }, { "I need {more time|a bit longer}." } } },

    { O::MutterLate, { { "{Late, late, late|Come on, come on}." }, { "{Seven minutes|They will notice this time}. {Seven!|}" }, { "Why is every light red when I am late?" }, { "If I run now I will be {late and wet|late and out of breath}.", funny | sour } } },
    { O::MutterShut, { { "{Shut|Closed}! {Naturally.|On a day like this!|}" }, { "Now where do I go?" }, { "They could put up a sign{ where one can see it from the corner|}.", old | sour } } },
    { O::MutterMoney, { { "Twenty, thirty... {and that is it|until Friday}." }, { "If I skip lunch {and walk|}, it works out." } } },
    { O::MutterHappy, { { "{Hm-hm-hmm|La la la}." }, { "{What a day|Well, well, well}." }, { "I should {buy myself something|tell somebody}." } } },
    { O::MutterSad, { { "{Well|So}. {That is that.|One foot, then the other.|}" }, { "I should have said something." }, { "It will be {better|different} tomorrow." } } },
    { O::MutterAngry, { { "{Unbelievable|The nerve}." }, { "And I stood there and said nothing. NOTHING." }, { "What I should have said was..." }, { "Next time I will {say it to <his> face|not be so polite}." } } },
    { O::MutterCold, { { "Brr. {The other coat. I should have taken the other coat.|}" }, { "Who invented {winter|this wind}?" } } },
    { O::MutterHungry, { { "Something {hot|with cheese}. {Anything.|}" }, { "That smell. {That is not fair.|}" } } },
    { O::MutterPlan, { { "Right. {First <aim>, then home.|<Aim>.}" }, { "<Aim>, <aim>... {what else was there?|do not forget}." }, { "Keys, money, phone. {Good.|}" } } },

    { O::PhoneHello, { { "{Hello|Yes, hello}, <you>? {It's me.|}" }, { "<You>! {Can you hear me?|I am in the street.|}" }, { "Hey, <you>. {Quick one.|}", curt | slang | young } } },
    { O::PhoneWhere, { { "I am {out|on my way} <aim>." }, { "No, I am outside. {<Aim>.|}" }, { "I will be there in {ten|twenty} minutes. {Fifteen. Twenty.|}", funny | chatty } } },
    { O::PhoneBye, { { "{All right|OK}. {Bye.|See you.|}" }, { "{Kisses|Yes. Yes. Bye.}", warm | old }, { "I have to hang up. {Bye.|}" } } },
    };
    return all;
}

} // namespace pm
