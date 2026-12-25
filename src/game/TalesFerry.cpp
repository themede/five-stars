// TalesFerry.cpp - Mostly True: the captain of the excursion boat River Belle, who has
// told four hundred thousand visitors things about this city that are not so. See
// TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleFerry(int& n) {
    static const char* const text[] = {
R"T(
@tale ferry | Mostly True | boat | At Pier 19 the captain of the River Belle has had a letter. Somebody has gone through her guided tour with a red pencil.
@cast oriel | Captain Oriel Bascombe | master of the River Belle | 85 | 0.70 0.86 0.98 | on hips | Sixty-two, a voice that carries to both banks. Thirty-one years of the same loop: out, round, and home. Has never told it twice in the same way, and has been wrong about nearly everything.
@cast teo | Jem Rusk | the whole of the crew | 108 | 0.66 0.92 0.76 | pole | Twenty-three. Ropes, tickets, engine, soup. Believed every word of the tour until he was nineteen, and still believes the one about the whale.
@cast quill | Mr Quill | Harbor Office, Accuracy | 110 | 0.82 0.80 0.62 | paper | Owns three red pencils, and sharpens them in the order in which he bought them. Has never been on a boat for pleasure. Has never been asked.
@cast amory | Mr Amory | a regular passenger | 112 | 0.90 0.78 0.70 | gaze | Seventy-eight. Comes on the first of each month, buys two tickets, and sits on the left. Nobody sits next to him, because it is taken.
@cast wren | Wren Bascombe | makes maps, in Kings | 87 | 0.92 0.72 0.86 | arms folded | Thirty-three, exact, ink on one cuff. Knows the depth of the river in four hundred places. Knows her mother's telephone number, too.
@cast gil | Gil | sells recorded tours | 114 | 0.74 0.72 0.84 | phone | Has a box, the size of a loaf, that never catches cold and never waits for anyone. Calls it Bob.
@later oriel tour.true | Says 'I am told' now, and points with her whole arm. Has bought a book of facts, and is having a fight with it.
@later oriel tour.lies | Has a licence to be wrong, signed and stamped. It hangs in the wheelhouse, beside the lifebelt.
@later oriel tour.two | Shares the wheelhouse with her daughter. They have one microphone between them, and four elbows.
@later quill bell | Comes on the first of the month. Buys one ticket. Has left the pencils at home, except for one.
@page belle | The River Belle | Out, round, and home. She was built to carry cabbages, and still leans a little to the left when anybody mentions soup. She has lost her bell, two chairs, and one mayor, for an afternoon.
@page facts | What she says | That the Vandermeer Building sways to music. That there is a piano in the river. That the bridge was built from both ends by two brothers who were not speaking. Mr Quill has underlined all of it.
@page amory | The seat on the left | Forty years ago she told a young couple that anybody who holds hands under the Kings Bridge will never lose each other. She had made it up on the spot. It had been raining, and they had looked cold.
@page wren | The other voice | There used to be two of them on that boat. A girl of nine did the left bank, and her mother did the right. The girl grew up, and began to look things up.
@page lie | The first one | Wren's father went out one night in fog and did not come home. The child asked where he was. 'He has gone to see where the river starts,' said Oriel. Everything that she has made up since then was so that this one should not stand there all by itself.
@paper letter letter boat | HARBOR OFFICE, ACCURACY | Madam, / of the 114 statements in your tour, 109 are false, 4 cannot be checked, and one is a song. / Kindly tell the truth by the end of the month, or be replaced by a machine. | A. Quill. (Is there a piano?)
@paper ticket photo boat | Two tickets | Two paper tickets for the River Belle, punched, from a day in April forty years ago. They have been folded together so many times that they have become one. | On the back: 'She says it works.'
@paper chart ledger boat | THE RIVER, BY W. BASCOMBE | Off Pier 17: 11 metres, mud. / Under the bridge: 19 metres, rock. / Off Stevens Dock: 8 metres, mud, and one object, hard, with strings. | I have been over it three times. It has got strings. W.
@paper licence poster boat | LICENCE TO BE WRONG | The bearer may say what she likes about the city, / between the pier and the bridge and home again, / provided that she says at the start that it is mostly true. | A. Quill, Accuracy. Stamped twice
@msg teo loop | She has done the whole tour without one word. Just pointed. A lady asked for her money back and then she cried and said it was the best one. Jem
@msg quill facts | For the record: I have found the two brothers. They WERE building a bridge. They were not speaking. It was a different bridge. A.Q.
@msg teo bell | Three long, one short. She rang it before breakfast. All of the gulls have gone to Kings. Jem
@msg wren wren | Object, hard, with strings. Tell her. Do not tell her that I went back twice to check. W.
@msg oriel tour.two | We have had a complaint!! A gentleman could not get a word in!!! O. and W. BASCOMBE (Capts.)
@msg quill tour.lies | I told a waiter today that I had once been a dancer. I do not know what came over me. A.Q.
@msg oriel tour.true | Did you know that the lighthouse is EXACTLY as tall as they say it is? What is the use of that? O.B.
@trace loop | poster | tour.pier | 0-24 | RIVER BELLE. OUT, ROUND, AND HOME. Under it, in red pencil: 'This much is correct. A.Q.'
@trace bell | bell | tour.pier | 0-24 | A ship's bell on a post, green at the edges. Somebody has polished just the one place where a hand goes.
@trace tour.lies | board | tour.pier | 0-24 | Painted on a board, two metres high: A TOUR, MOSTLY. Licensed for errors. Children under ten may add their own.
@trace tour.true | oriel | tour.pier | 9-18 | That there is the Vandermeer Building. It is... it has got... I have it written down here. | People ask questions, now. I say, I do not know. You would be surprised how much they like that.
@trace tour.two | wren | tour.pier | 9-18 | She says that there is a piano, and I say how deep it is. That is how we do it. | Nine metres on the left, eight on the right, and my mother in the middle.
@trace facts | plaque | tour.pier | 0-24 | A small plate on the second bench: HOLD HANDS UNDER THE BRIDGE. IT WORKS. 
@end tour.true | What Is There | She tells it as it is, now. It takes eleven minutes, and then there is nothing but the engine and the water. She had always been afraid of that part. It has turned out to be the part that they come for.
@end tour.lies | A Tour, Mostly | It is the only boat in any harbour that is licensed to be wrong. On the first of every month a man with a pencil sits in the second row. He has never again underlined anything. Now and then he writes something down, to tell at home.
@end tour.two | Left Bank, Right Bank | They do it together. The mother says what might have been, and the daughter says how deep it is. Under the bridge both of them stop talking, at the same moment, and they have never agreed to do that.
)T",
R"T(
@mission loop | One Hundred and Nine Errors | teo tour.pier | 0-24 | 50 |
= The captain of the River Belle is not speaking. That has never happened before, and Jem is frightened.
+ The Harbor Office says that Captain Bascombe has told 109 untruths about the city, every hour, for thirty-one years.
> talk teo tour.pier | Talk to the boy with the boat hook
teo: Have you got a ticket? You do not need a ticket. Can you make her say something?
you: Who?
teo: The captain! She has not said one word since the post came! She did the ten o'clock tour in DUMB SHOW! She pointed at the bridge, and then she just did like that with her shoulders!
teo: I have worked here for five years, and I have never heard the engine before. Did you know that it goes 'potato'? It goes potato, potato, potato. I do not like it.
> talk oriel tour.pier paper=letter page=belle | Talk to the captain
oriel: ...
you: Good morning, Captain.
oriel: IS IT? Have you got that in WRITING?
oriel: There. Read that. A hundred and nine! I did not know that I knew a hundred and nine things!
you: 'And one is a song.'
oriel: It is a very good song.
oriel: Thirty-one years. Do you know what this boat was before? She carried cabbages. And they stood there on my deck, those people, with their coats on, and they looked at all that, and they said, 'What is that?' And I did not know! I had come up from carrying CABBAGES! So I told them something.
oriel: And they looked again. You see? You say, 'That is a warehouse,' and they look at their shoes. You say, 'In that warehouse there lives a man who has not come down since the coronation,' and they WAVE.
? loop.piano | Is there really a piano in the river?
oriel: There has to be. Look at the size of it.
oriel: That one is not even mine. My daughter... no. Somebody else came up with that one.
? loop.never | Did nobody ever ask if it was true?
oriel: One man did. In the second year. I told him that it was a secret, and he went as red as a lamp and gave me five dollars.
oriel: So. He says that by the end of the month I have got to tell the truth. The truth! It is a WAREHOUSE!
> round page=facts | Check three of the hundred and nine. Jem would like to know, and is afraid to ask
& deck | does the Vandermeer Building sway to music?
you: 'It sways,' says the guide. 'In the wind. Up to here.' And to music? He looked round first. 'On New Year's Eve,' he said, 'there was a band on the plaza, and my coffee went from side to side in three-four time. I have never told anybody.'
& park.pond | is there a duck here that is older than the mayor?
you: There is a duck. It looked at me in the way in which one looks at somebody who has asked for one's age.
& museum.sea | was the river once sold for a hat?
you: There is a glass case with a deed in it: 'The water, from bank to bank, for one hat, beaver.' And under that, the curator has put: 'Not valid.' It was a very nice hat, he says. They have got it in the back.
> talk teo tour.pier | Tell Jem
teo: So the hat is true?
you: It was not valid.
teo: But there was a HAT!
teo: Then he is wrong! Then it is a hundred and eight! I have got to tell her! CAPTAIN! There was a HAT!
~oriel: OF COURSE THERE WAS A HAT!
teo: She said something. Did you hear that? Oh, thank goodness.
)T",
R"T(
@mission bell | Three Long, One Short | oriel tour.pier | 0-24 | 60 |
= The rules say that a boat has to have a bell. The River Belle has got a hook, and a round clean patch where a bell has been.
+ Captain Bascombe pawned the ship's bell eleven years ago to pay for coal and a school of cartography.
> talk oriel tour.pier | The captain is looking at a hook
oriel: He has been again. Mr Accuracy. He walked round her with a tape. He has found out that we have not got a bell.
you: What happened to it?
oriel: It was carried off by a giant squid.
you: Captain.
oriel: It was a small squid.
oriel: I pawned it. There. That is a fact, how do you like it? Eleven years ago this winter. It was only to be for a month. I have not got the ticket any more. I do not even remember which shop, I had my collar up.
oriel: It has a voice, that bell. You could tell it out of a hundred. Three long, one short, that was us. If you were lost in fog out there you only had to stand still, and it came and got you.
~teo: She rings a saucepan. When it is foggy. We tell people that it is a tradition.
> round blind | Find the bell of the River Belle
& pawn.max | ask about a ship's bell | She remembers three balls over the door. They all have that. And that he called her 'my dear', and was somebody's uncle
you: 'Eleven years? A lady with her collar up? She told me that it had belonged to a pirate.' He turned over the pages. 'I had it in the window for a year. It was too loud. When a truck went by, it answered. I sold it for a door bell. To a man with small ears and a very big door.'
& hotel.desk | ask about a very loud door bell | A big door, and a man with small ears who opens it. People arrive there with their luggage
you: 'It said DONG,' says the clerk. 'We wanted ting. Two guests fell out of bed. We gave it to somebody who had asked for something that one could hear over eleven people hitting things.'
& gym.southpaw | ask what they ring between the rounds | Eleven people, hitting things. And every three minutes somebody rings to make them stop
you: And there it hangs, between two lamps. RIVER BELLE is written round the rim. 'It is the best bell in the business,' says the trainer. 'I have seen it get a man up again who was asleep.'
> play park.court game=hoops times=2 | He would let it go to somebody who can hit something. Put two through the hoop, at the court in Hamilton Green
~teo: Is it for the BELL? You are playing basketball for a BELL? That is just the kind of thing that she would make up!
> carry tour.pier thing=the_bell_of_the_River_Belle shape=bell slack=0 | Fetch it back to Pier 19. Try not to walk in step
~you: It says something at each step. People are getting out of the way, and some of them are taking off their hats.
> talk oriel tour.pier | Give the captain her bell
oriel: That is the dent! That is where I dropped it on Jem's foot! No. That was somebody else's foot. That was a much smaller foot.
oriel: She used to ring it. She had to stand on a box. Three long and one short, and she would shout, 'And on your LEFT!'
? bell.who | Who did?
oriel: The sea. The sea did.
oriel: My daughter. Wren. I pawned it for her. She had got a place at that school where they teach you how to draw what is there. It cost more than a boat. I told her that I had won it at cards.
? bell.ring | (Ask nothing. Hold the rope out to her.)
oriel: ...
you: Three long. One short. A window went up on the far side of the pier. Somebody in Kings must have heard that.
oriel: That is what I have been afraid of.
)T",
R"T(
@mission facts | A Very Small Pencil | quill library.maps | 0-24 | 60 |
= Mr Quill of Accuracy has asked for a witness. He wants somebody to watch him find out that there is nothing in the river.
+ Mr Quill has not been able to stop thinking about the piano.
+[quill.bridge] Mr Quill told me that he has always wanted to be told something, and never knew how one asks.
> talk quill library.maps | Meet Mr Quill in the Municipal Library
quill: You are late by two minutes. I do not hold it against you. I only write it down.
quill: I wish to be fair. I am always fair, it is all that I have. I have been through the hundred and nine, one at a time. 'The river was sold for a hat.' I had put 'false'. And I hear now that there is a hat. In a museum. In the BACK!
quill: So I have had to sharpen the pencil again. Do you understand what that means? If there is a hat, there may be others. I have not slept. I lay there, and I thought about that duck.
quill: You will take me to three places, and I will look at what is there, and I will write down that it is not so. And then I shall be able to sleep.
> photo sight.bridge size=900 | Take a picture of the Kings Bridge for him: he wants to see if the two halves match
~quill: 'Built from both ends by two brothers who were not speaking.' It is a preposterous... is it lower on that side? It is lower. By the thickness of a hand.
~quill: That proves nothing. A hand is not a brother.
> find library.papers shape=notebook thing=the_minutes_of_the_bridge_company | He would like the minutes of the Bridge Company. They are somewhere among the old newspapers
you: 'Mr Aldous Kerr, engineer for the east side, asks that it be written down that he will address the engineer for the west side only by post.'
~quill: Not brothers! They are not brothers! They were... it says here, they were cousins.
~quill: That is very nearly a brother.
> listen quill lantern with=amory | He has met somebody on a bench at the Lantern Building. Stand near enough to hear
~amory: You are the gentleman with the pencil. I have seen you on the pier. I always sit on the left.
~quill: I have to inform you, sir, that what is said about holding hands under the bridge has got no basis whatsoever.
~amory: Oh, no. No, it works.
~quill: There is no evidence for that.
~amory: We were married for thirty-nine years. How many would you need?
~quill: You buy two tickets. I looked at the books. You buy two, and you come alone.
~amory: Well, you see, I still have to hold it.
> talk quill lantern page=amory paper=ticket | Mr Quill has not written anything down
quill: He gave me these to look at. He said that I might want to check the date.
quill: I have been at the Accuracy desk for twenty-six years. Everybody is very civil to me. They stop talking when I come in. There is a sort of click. They all think, now he will ask how we know.
? quill.bridge | What would you like to be told, Mr Quill?
quill: I beg your pardon?
quill: Nobody has ever asked me that. As a boy I had an uncle. He told me that there was a small man in the clock. I took it apart. I was so careful. I laid out all of the pieces on a cloth.
quill: I have never been told anything since.
? quill.false | So will you strike that one off your list?
quill: I cannot strike it off. It is not true. And I cannot leave it on.
quill: I shall need another column.
)T",
R"T(
@mission fog | The Saucepan | teo tour.pier | 0-24 | 80 |
= Fog has come up the river. The River Belle went out in it with forty school children on board, and her radio does not work.
+ I rang the bell from the river walk until she answered. She came home on three long and one short.
> talk teo tour.pier | Jem is standing on the pier without a boat
teo: She went without me! I had only gone for the soup! It was quite clear, and then it came up all at once, like when somebody sits down on you!
teo: There are forty children on there! From the school! And she has not got the bell with her, it is HERE, I had it on the bench, I was polishing it! She has only got the SAUCEPAN!
teo: She cannot see where the shore is. If one of us was up there, by the lighthouse, on the bend, and rang it. She would hear that. She would know that bell in her sleep. You take it! You are quicker than me! I will light every lamp that there is!
> reach walk.light slack=1.9 | Run up the river walk with the bell, as far as the place across from the lighthouse
~teo: Three long and one short! Do not forget the short! The short is US!
> hand walk.light hand=echo times=4 | Ring to her, and answer as she answers
~you: That was a saucepan. That was quite definitely a saucepan. Over there, on the right.
~you: Again. It is nearer. There are children counting out loud with it: 'One! Two! Three! and ONE!'
> watch walk.light teo with=quill size=60 | Keep looking out. Turn wherever something shows in the fog
~quill: I heard the bell. I was in bed. I live just over there. I have come in my slippers, and I do not know why.
~teo: There! No. That is a buoy.
~quill: There is something. It is singing. It is the one that is a song!
~teo: I can hear the engine! It goes potato! It goes POTATO!
> talk oriel tour.pier | She is in. She is counting children on to the pier
oriel: Thirty-eight. Thirty-nine. That is a duck, who let that on? Forty!
oriel: They were as good as gold. I told them that we had gone into a cloud, to fetch the rain. There was one that began to cry, and I said, 'You are the lookout.' He has seen eleven whales.
quill: Madam. You told forty children that they were in a CLOUD?
oriel: What would you have told them?
quill: That... that visibility was below... that one had every reason to...
quill: I would have told them about the cloud.
? fog.oriel | You are shaking, Captain.
oriel: It is the engine.
oriel: It is off, is it not?
oriel: There was another fog. It is a good while ago. There was somebody out in it, and I had the bell in my hand, and I rang until it was light. That was the only time it did not work.
? fog.soup | Jem has got soup.
teo: I have! It is cold! It is from before!
oriel: Give it here. Give one to the gentleman in the slippers. That is a very good colour for a slipper.
)T",
R"T(
@mission wren | Object, Hard, With Strings | oriel tour.pier | 0-24 | 70 |
= There is somebody in Kings who rang back that night. Three long, one short, on a bicycle bell.
+ Wren Bascombe has measured the river in four hundred places. She has never told her mother what she found off Stevens Dock.
+[wren.told] I told Wren what the bell had been pawned for.
> talk oriel tour.pier | The captain is standing with her back to the river
oriel: You were up there. On the bend. Did you hear anything? After I was in?
you: There was a bicycle bell. A long way off. Three long and one short.
oriel: That will have been a bicycle.
oriel: She lives over there. In Kings, by the quay. I can see her roof, from the wheel, on the 3 o'clock. I say to them, 'And there on the right is the house of the most exact woman in the world.' They think that it is one of mine.
oriel: Seven years. I would go over. But what does one say? She does not like it when I say things.
~teo: You go. You could take her a... take her the soup! No. Do not take her the soup.
> sail from=ferry kings.house | Take the Kings Ferry over to the other side
~you: From the water one sees it as she must see it, every hour. There really is a window over there where one could imagine that a man has never come down.
~you: The ferry has a loudspeaker. It says: 'Please keep behind the yellow line.' That is the entire tour.
> talk wren kings.view page=wren | There is a woman on the quay, letting down a string with a lead weight on it
wren: Eleven metres forty. Do not step on the string.
you: Wren Bascombe?
wren: That depends. Did she tell you that I was brought by a pelican?
you: She says that you are the most exact woman in the world.
wren: She SAYS that? To people?
wren: I did the left bank. From when I was six. She did the right one, and I did the left, and I believed all of it. Then I went to school, and I put up my hand, and I told them about the piano. In front of everybody. The teacher was very nice about it. That was the worst part.
wren: And I came home, and I began to ask. What about the hat? What about the brothers? And she laughed, each time. And then I asked her about my father.
> talk wren kings.view page=lie | Sit down on the quay with her
wren: She had said that he had gone to see where the river starts. I was seven. I thought that that was wonderful. I drew it for him. I drew maps, so that he should find the way back. That is how it began, all this.
wren: I was twenty-six when I looked it up. It was four lines, in the paper. Fog, a small boat. She had known that since the same night. And I had been drawing him MAPS.
? wren.told | She pawned the ship's bell to send you to that school.
wren: She won that at cards.
wren: She did not win it at cards.
wren: Eleven years without a bell? In THAT? She went out in fog with a SAUCEPAN?
? wren.kind | Perhaps she could not bear to say it out loud.
wren: No. I know that. I am not stupid, I am only accurate.
wren: I could have forgiven her for it in a minute, if she had just once said it. She has told me a hundred and nine things. She never told me that one.
> choose kings.view paper=chart | She has got a map rolled up under her arm
wren: You may as well see this. I did the whole river last year, for the Harbor Office. I went up and down with a string for eleven weeks. Look there. Off Stevens Dock.
you: 'Object, hard, with strings.'
wren: I went over it three times. It is about so long. It has got a lid.
wren: I was the one who came up with it. The piano. I was eight, I said, 'Mama, there should be a piano.' And she said, 'So there is, then.' And there IS one! I sat in that boat, and I laughed until I had to hold on, and there was nobody there whom I could tell!
? wren.map | Give me the map. I shall take it to her.
wren: Take it. It is only a copy. I made two. I do not know why I made two.
? wren.come | Come and tell her yourself.
wren: With what face?
wren: There is a hearing about the boat, on Friday. They asked me for the depths. I have to be there in any case. I shall be there on business.
)T",
R"T(
@mission hearing | Bob | quill library.papers | 0-24 | 80 | wren
= The harbor hearing is today. A man called Gil has brought along a box that knows everything, and it is called Bob.
+ Bob told the truth for forty minutes. Two of the committee fell asleep, and one of them asked if there was a piano.
> talk quill library.papers | Mr Quill is walking up and down between two shelves of old newspapers
quill: I have made a mistake. I wrote a report. I have never regretted a report before. It has gone up to the committee, and they have read page one. No one ever reads page two. On page two there is the new column!
quill: They want to put in a machine. The gentleman there, with the telephone. It is quite accurate. I tested it myself. It is accurate from beginning to end.
quill: I got off in the middle.
> talk gil court.rotunda | Hear what Bob has got to say
gil: Say hello to Bob! Bob, say hello.
gil: He says, 'The river is 740 metres wide.' He always starts with that. He never gets hoarse, he never gets old, and he will never, ever tell you about his mother.
you: What does he say about the bridge?
gil: How long it is. How high. How many rivets. There are a LOT of rivets. We have him in forty harbours, and it is the same Bob in every one of them! You could go round the world and never notice!
? gil.whale | And if a child asks him something?
gil: He says the thing about the rivets again.
? gil.you | Have you ever listened to all of it?
gil: All of it? No. Why, does something happen?
> round slack=1.8 | The committee sits in half an hour. Fetch those who can say what the River Belle is good for
& lantern | fetch Mr Amory
you: 'Will I be needing both tickets?' he asked. I said that I thought so. He had them on him.
& school.class | fetch the lookout
you: He is eight. He asked if he should bring the drawing. There are eleven whales in it, and a lady with a saucepan, and she is bigger than the boat.
& museum.sea | fetch the hat
you: 'It must not get wet,' said the curator, 'and nobody is to put it on.' The lookout has put it on.
> calm wren court.gallery with=oriel | They have both come, by two different doors. They have seen each other
! wren: I am here for the DEPTHS. I have got the depths. I have nothing to say about anything else.
* What did you find off Stevens Dock?
wren: That is... it is not relevant. It is an object.
oriel: What kind of an object?
. Thank you for coming, Wren.
wren: I was asked to. In writing.
x She is your mother.
wren: I know what she is. I have looked it up.
! oriel: I suppose that they have asked you to say how many I have got wrong. You always had a very good head for it. You had them all in a little book.
* She made up one of them herself, Captain. Ask her which.
oriel: The piano. That was hers. She was so high. She said, 'It must be lonely down there without any music.'
wren: You REMEMBER that?
. It is not about you. It is about a machine.
oriel: It has got a very nice voice, that machine. It has got a voice like cold tea.
x A hundred and nine is rather a lot.
oriel: It is a hundred and EIGHT! There was a HAT!
! wren: I drew him maps. For four years. I put them in the river, in bottles. You WATCHED me. You gave me the bottles!
* (Look at the captain, and say nothing.)
oriel: I gave you the bottles. Yes.
oriel: Because I could not say it. If I had once said it, then it would have been so. And you came running, with those pencils, and you were so sure. There was one person left in the world for whom he was only late.
. That was a long time ago.
wren: It is four hundred soundings ago. I count in soundings.
x He would have wanted you two to get on.
wren: Nobody can say what he would have wanted! That is the POINT!
! oriel: He drowned, Wren. It was in the fog. I rang all night. That is all. There is not any more of it. It is such a short one. I never could tell it, it is so SHORT.
* (Take the bell out of the bag, and put it down between them.)
wren: That is the dent. That was MY foot.
oriel: You did not cry. You said, 'It rings better now.'
. Now you have said it.
oriel: Yes. And it is still standing there. The ceiling. I had thought that it would come down.
x And why did you not tell her that twenty years ago?
wren: Leave her be! She is saying it NOW!
> talk quill court.gallery paper=chart | The committee would like to put a question to Mr Quill
quill: Gentlemen. I put it to you that there are three columns. 'True.' 'False.' And I have had to rule a third one. I have been two nights over what to write at the top of it.
quill: Exhibit one. A hat. Exhibit two, two tickets: thirty-nine years. Exhibit three, this young man has drawn eleven whales. I have looked for the error in it. I cannot find it.
quill: And here is the river, surveyed by the most exact woman in the world. 'One object, hard, with strings.'
quill: At the top of the column I have written: 'Not yet.'
gil: Bob would like to say something about the rivets.
)T",
R"T(
@mission home | Out, Round, and Home | oriel tour.pier | 0-24 | 140 | hearing
= The committee has let her keep her boat. What she is to say from it, they have left to the captain, and the captain has left it to you.
+ In thirty-one years she had never been a passenger. She held on to the rail and asked me what everything was.
> talk oriel tour.pier | The captain is in her best coat, and does not know what to do with her hands
oriel: They voted. Five to one. And the one was asleep, he only fell over to that side.
oriel: And now I have got it all back, and I stand there with that thing in front of my mouth, and nothing comes. I open it, and I think, is that so? I never had that before. It is like when somebody asks you how you walk.
oriel: I have never heard it, you know. The tour. I have only ever said it. I would like to be taken over that water, just once, by somebody else, and stand on the side, with my coat on. And you can tell me what is there.
> sail oriel from=ferry kings.house | Go over on the ferry with the captain, as passengers
~oriel: Where does one stand? Does one just STAND here? What do people do with their arms?
~oriel: What is that? There. The tall one. Go on. What would you say?
~oriel: No, do not tell me that. I know what it is. I want to know what you would SAY.
~oriel: It is so big. I had not noticed. I always had my back to it. I have been looking at the people. They have such faces on, when they look up. I thought that it was me.
> talk wren kings.house | Wren is waiting on the landing, with a box to stand on
wren: I brought it with me. I do not need it any more. I do not know why I kept it. It says 'Cabbages' on it.
oriel: You had it all this time?
wren: I keep my pencils on it.
wren: He wrote to me, Mr Quill. He has asked if he might come along when I go back to Stevens Dock. He has bought a rubber coat. He would like to put his hand on it. He says, 'only to be sure', and then he has crossed that out.
~amory: Is there room for two? No, no. I only need the one side.
> choose kings.house | They are both looking at you
oriel: So. You have checked me. You know what is true, and you know what is not, and you have been in the fog with me. When they stand there now with their coats on, and say, 'What is that?' What do I tell them?
? tour.true | Tell them what is there. And when you do not know, say so.
oriel: Just like that? With nothing on it?
wren: Eleven metres forty. That is beautiful, Mama. It does not need a pelican.
oriel: I would have to be quiet, then, in between.
? tour.lies | Tell them the lot. Only say it first: mostly true.
quill: There would have to be a licence. I have drafted something. I drafted it on Tuesday, before the vote. I have never done anything before the vote.
oriel: Mostly! What a word! You could sail a boat through that!
? tour.two | Both of you. She does the left bank, and you do the right.
wren: I have a post. I have a pension. I have four hundred soundings that have got to be...
wren: And on your LEFT...
oriel: LOUDER! They cannot hear you in the back!
> sail from=kings.house ferry | Go home
~you: She rang when we were half way: three long, one short. The ferry has got a horn. It answered.
~you: They stood at the rail, the two of them, and I heard only bits of it. 'Nineteen metres.' 'And a mermaid.' 'Mama.' 'A SMALL one.'
> go tour.pier need=tour.lies paper=licence | Mr Quill has nailed something up in the wheelhouse
you: It is stamped twice. The second time he did not need to. I think that he only liked the noise.
> wait tour.pier teo hours=19-22 | Sit on the pier with Jem until she has come round
~teo: There she is! Listen! Potato, potato! And somebody is TALKING! I shall never say again that I want to hear the engine.
~amory: They went slowly, under the bridge. They stopped the engine. I do not know if you have ever been there, when it is off. It is quite warm, on that side.
~quill: I should like to state that I held on to the rail. It was only the rail. But I noticed that I had taken off my glove.
teo: I have got to ask you something, and you have to say it to me straight. The whale. The one off Pier 19. That was not one of hers, was it?
you[crier.last]: No, Jem. That one I saw myself.
you[!crier.last]: I do not know, Jem. Not yet.
teo: I KNEW it!
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
