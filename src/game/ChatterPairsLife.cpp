// ChatterPairsLife.cpp - two who talk about everything else: food, families, work,
// love, health, money and who said what to whom. See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;
namespace { constexpr ChatWhen kAlways{}; }

const std::vector<ChatScript>& chatPairsLife() {
    static const std::vector<ChatScript> all = {
        // ---- food ----
        { any, any, kAlways, {
            "Best pizza in the city?", "Old Stone.",
            "Old Stone? With that crust?", "What is wrong with the crust?",
            "Nothing. If you are building a house." } },
        { any, any, kAlways, {
            "I am on a diet.", "What is that in your hand?",
            "This is my last bagel.", "You said that on Monday.",
            "It is a long goodbye." } },
        { any, any, kAlways, {
            "The deli has changed its pickle.", "Do not joke about that.",
            "It is sweet now.", "I have to sit down. Hold my bag." } },
        { any, any, kAlways, {
            "What did you have?", "I do not know. It came on a slate, with a flower.",
            "Did it taste good?", "The flower did." } },
        { any, any, kAlways, {
            "She makes a soup that would raise the dead.", "That good?",
            "That salty." } },
        { any, any, kAlways, {
            "Are you going to finish that?", "Yes.",
            "All of it?", "You have been asking me that for eleven years.",
            "And one day the answer will be no, and I will be here." } },
        { any, any, kAlways, {
            "You put ketchup on it?", "It is my hot dog.",
            "The man with the cart is crying.", "Let him cry. It will bring out the onions." } },
        { any, any, kAlways, {
            "I made your mother's meatballs.", "How did they turn out?",
            "I rang her. She laughed for a while.", "She left something out of the recipe.",
            "She said so. She said it was me." } },
        { waiter, any, kAlways, {
            "Tonight we have the fish.", "Is it fresh?",
            "It is not here yet. It is still thinking about it." } },
        { any, any, kAlways, {
            "One coffee, six dollars.", "Did it come with anything?",
            "A little wooden stick and a feeling." } },
        { any, any, { chatsky::any, 11.5f, 14.5f }, {
            "Where shall we eat?", "I do not mind.",
            "The diner?", "Not the diner.",
            "The noodle place?", "No.",
            "You said you did not mind!", "I do not mind where. I mind what." } },
        { any, any, { chatsky::any, 22.0f, 4.0f }, {
            "Are you hungry?", "It is the middle of the night.",
            "That was not a no.", "Extra cheese. And we never speak of it." } },

        // ---- families ----
        { any, any, kAlways, {
            "My mother is coming to stay.", "How long for?",
            "She has sent her armchair ahead." } },
        { any, any, kAlways, {
            "How is your brother?", "Which one?",
            "The one who does not work.", "You will have to be more exact." } },
        { parent, parent, kAlways, {
            "Does yours sleep?", "On the bus. In the shop. On the dog.",
            "And in bed?", "In bed he plans." } },
        { parent, any, kAlways, {
            "She said her first word.", "What was it?",
            "Taxi.", "They grow up so fast." } },
        { parent, parent, kAlways, {
            "What is he going as?", "A lobster.",
            "Did you make it yourself?", "Four evenings, two oven gloves.",
            "It is lovely.", "This morning he told me that he wants to be a cloud." } },
        { oldLady, oldLady, kAlways, {
            "How is Harriet?", "Which Harriet?",
            "The one with the leg.", "They both have a leg, Mildred." } },
        { oldLady, oldLady, kAlways, {
            "He asked me to dance.", "The one with the teeth?",
            "He had them in.", "Then it is serious." } },
        { oldLady, any, kAlways, {
            "You should wear a scarf.", "It is not cold.",
            "I did not say that it was cold. I said that you should wear a scarf.", "Yes, ma'am." } },
        { oldMan, oldMan, kAlways, {
            "What did the doctor say?", "He said I have the heart of a young man.",
            "Good!", "He asked me where I had got it." } },
        { oldMan, oldMan, kAlways, {
            "You owe me forty cents.", "Since when?",
            "Since the year of the big snow.", "I thought that you had forgotten.",
            "I had. I went to a class for it." } },
        { oldMan, any, kAlways, {
            "I used to be able to walk round the whole park.", "And now?",
            "Now I can still do it, but I have to start on the other side." } },
        { any, any, kAlways, {
            "I had dinner with her parents.", "How did it go?",
            "The father showed me his hammers.", "Is he a carpenter?",
            "He is a dentist." } },
        { any, any, kAlways, {
            "My aunt left me a parrot.", "Does it talk?",
            "It does my aunt.", "Oh.",
            "It says I look tired. She would have liked that." } },
        { any, any, kAlways, {
            "We are twins, you know.", "You do not look alike.",
            "He is the evil one.", "He seems nice.",
            "That is how he does it." } },

        // ---- love ----
        { any, any, kAlways, {
            "How was the date?", "He brought his own spoon.",
            "Why?", "I was afraid to ask, and now I am afraid that I will never know.",
            "So you are going to see him again.", "On Friday." } },
        { any, any, kAlways, {
            "She said she needed space.", "And?",
            "Do you know what space costs in this city?" } },
        { any, any, kAlways, {
            "You two are back together?", "It was the flat. Neither of us wanted to move.",
            "And now?", "Now I like him again. He fixed the tap." } },
        { any, any, kAlways, {
            "How did you two meet?", "We took the same cab.",
            "That is romantic.", "We both said it was ours. We are still in court about it.",
            "And the wedding?", "In May." } },
        { any, any, kAlways, {
            "I wrote her a poem.", "What rhymes with Deborah?",
            "That was the trouble. I met a girl called Kate instead." } },
        { any, any, kAlways, {
            "Fifty years married. What is the secret?", "He works nights.",
            "And?", "I work days." } },
        { any, any, kAlways, {
            "He is tall, he is funny, he cooks.", "So what is wrong with him?",
            "He lives at the far end of the El.", "Oh, honey. Let him go." } },
        { student, student, kAlways, {
            "Did you talk to her?", "I said, is this seat taken.",
            "And?", "It was. By her. She was sitting in it." } },

        // ---- work and money ----
        { office, office, kAlways, {
            "Did you get my message?", "Which one?",
            "The one asking if you got my message.", "I answered it. Did you get my answer?" } },
        { office, office, kAlways, {
            "They are bringing in somebody from outside.", "To do what?",
            "To find out what we do.", "Good. Then he can tell me." } },
        { office, office, kAlways, {
            "What did you think of the meeting?", "It could have been a letter.",
            "It could have been a wink." } },
        { office, office, kAlways, {
            "I am taking a day off.", "What will you do?",
            "I am going to sit across the road and watch the windows.", "Wave to me. I am the one asleep." } },
        { office, any, kAlways, {
            "What do you do?", "I am in solutions.",
            "To what?", "Nobody has ever got that far." } },
        { student, student, kAlways, {
            "What are you going to do after?", "After what?",
            "After university.", "There is an after?" } },
        { student, student, kAlways, {
            "Did you do the reading?", "I did the looking at it.",
            "What is it about?", "It is about four hundred pages." } },
        { student, any, kAlways, {
            "I am studying the history of glue.", "Is there a lot of it?",
            "You would be surprised how one thing leads to another." } },
        { hustler, any, kAlways, {
            "You look like somebody who could use a clock.", "I have a clock.",
            "Does it go backwards?", "No.",
            "This one does. Exclusive." } },
        { hustler, hustler, kAlways, {
            "How is business?", "I sold a man his own hat.",
            "How?", "He put it down.",
            "That is beautiful.", "He said that it fitted as if it had been made for him." } },
        { hustler, hustler, kAlways, {
            "I have a plan.", "How much does it cost?",
            "It costs nothing.", "How much do I have to lend you?",
            "Forty." } },
        { nurse, nurse, kAlways, {
            "You look terrible.", "Thank you. Night shift.",
            "How was it?", "A man came in with a saxophone on his foot.",
            "How do you get it off?", "He had to play something sad." } },
        { nurse, any, kAlways, {
            "I have a pain here.", "I am not at work.",
            "When I do this.", "Then do not do that. That will be ten dollars." } },
        { waiter, waiter, kAlways, {
            "Table six wants to speak to the chef.", "To say what?",
            "That it was wonderful.", "Do not let them. He will want a raise." } },
        { artist, artist, kAlways, {
            "What are you working on?", "Silence.",
            "Is it finished?", "It was, until you asked." } },
        { artist, any, kAlways, {
            "What is it a picture of?", "What do you see?",
            "A horse.", "Then it is my mother, and you are not invited to dinner." } },
        { any, any, kAlways, {
            "I won ten dollars on the horses.", "What did you put on?",
            "Forty.", "That is not winning.",
            "Tell that to the horse. It was so pleased." } },
        { any, any, kAlways, {
            "Can you lend me five dollars?", "I lent you five dollars last week.",
            "Then you know that I am good for it.", "Are you?",
            "I am good for asking." } },
        { any, any, kAlways, {
            "They have cut my hours.", "Which ones?",
            "The good ones. The ones with lunch in them." } },

        // ---- health, sleep, age ----
        { any, any, kAlways, {
            "I joined a gym.", "How is it going?",
            "It is going very well. I have not been.", "Then how do you know?",
            "They still take the money. That is a kind of exercise." } },
        { any, any, kAlways, {
            "I have stopped drinking coffee.", "Since when?",
            "Since the last one.", "When was the last one?",
            "What time is it now?" } },
        { any, any, kAlways, {
            "You have to breathe from the stomach.", "I breathe from the nose.",
            "Who taught you that?", "My face." } },
        { any, any, kAlways, {
            "Did you sleep?", "Like a baby.",
            "That is good.", "I woke up every two hours and cried." } },
        { any, any, kAlways, {
            "Do I look older?", "Than what?",
            "Than last year.", "It was a very long year. You both look tired." } },
        { any, any, kAlways, {
            "I am learning to meditate.", "What do you do?",
            "You think of nothing.", "I was married to a man who did that." } },

        // ---- who said what to whom ----
        { any, any, kAlways, {
            "Do not turn round.", "Why?",
            "It is Marvin.", "Which one is Marvin?",
            "The one you just waved to." } },
        { any, any, kAlways, {
            "She is not talking to me.", "What did you do?",
            "I do not know. She is not talking to me." } },
        { any, any, kAlways, {
            "Do you know who I saw today?", "Who?",
            "You will never guess.", "Then tell me.",
            "Nobody. All day. It was wonderful." } },
        { any, any, kAlways, {
            "That is a lovely coat.", "It was in the bin.",
            "Which bin?", "That is what everybody asks." } },
        { any, any, kAlways, {
            "I told him exactly what I think.", "To his face?",
            "To his door.", "Was he in?",
            "I checked first that he was not." } },
        { any, any, kAlways, {
            "What was that film called?", "Which film?",
            "With the man.", "Oh, THAT one. With the thing at the end.",
            "Do not tell me the end!" } },
        { any, any, kAlways, {
            "I am reading a book about patience.", "Is it good?",
            "It takes too long to get going." } },
        { any, any, kAlways, {
            "Say something in French.", "Croissant.",
            "More.", "Two croissants." } },
        { any, any, kAlways, {
            "If you could live anywhere, where would you live?", "Here.",
            "But you complain all day.", "And where else would I get the material?" } },
        { any, any, kAlways, {
            "You are humming.", "I am not humming.",
            "Somebody is humming.", "That is the lamp.",
            "The lamp is flat." } },
        { any, any, kAlways, {
            "I lost my glasses.", "Where did you last see them?",
            "Think about that question.", "I am sorry." } },
        { any, any, kAlways, {
            "I am thinking of moving to the country.", "What is in the country?",
            "Nothing.", "And what would you do there?",
            "I would think of moving to the city." } },
        { any, any, kAlways, {
            "Is that your real laugh?", "What is wrong with it?",
            "Three dogs have come." } },
        { any, any, kAlways, {
            "It is my birthday.", "Congratulations! How old?",
            "Thirty-nine.", "Again?",
            "It went so well the first time." } },
        { any, any, kAlways, {
            "Were you ever on television?", "Once. I was behind a man who was in front of a fire.",
            "How were you?", "My mother says that I stole it." } },
        { any, any, { chatsky::any, 6.0f, 9.5f }, {
            "Good morning.", "Is it?",
            "It is what one says.", "Then say it more quietly." } },
        { any, any, { chatsky::any, 19.0f, 23.0f }, {
            "What is the play about?", "Two people who wait for a third.",
            "Does he come?", "He was sitting next to me. He had the wrong ticket." } },
        { any, any, { chatsky::any, 21.0f, 3.0f }, {
            "One more, and then home.", "You said that at the last place.",
            "That was in another quarter. It does not count across the avenue." } },
        { any, any, { chatsky::any, 16.0f, 20.0f }, {
            "Long day?", "It started yesterday.",
            "Do you want to talk about it?", "I want to lie face down on something that is not a desk." } } };
    return all;
}

} // namespace pm
