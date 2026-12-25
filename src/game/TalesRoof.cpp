// TalesRoof.cpp - Tomatoes, With a View: somebody grows a garden where nobody has said
// that one may. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleRoof(int& n) {
    static const char* const text[] = {
R"T(
@tale roof | Tomatoes, With a View | garden | On the roof of the Halloran Building, at the far end where nobody takes their drink, somebody has been seen reading aloud to a bucket.
@cast pip | Pip Osei | grows things | 86 | 0.62 0.94 0.60 | kneel | Twenty-six, earth under every nail. Rents a room on 13th Street that has no window. Talks to seedlings as other people talk to a landlord: politely, and with a plan.
@cast crumb | Mr Crumb | janitor of the Halloran Building | 88 | 0.76 0.74 0.66 | sweep | Has kept this building clean since before it was fashionable. Calls earth 'dirt', and dirt 'you'. Eats the same sandwich every day, and has never once been asked if he likes it.
@cast delphine | Delphine Roux | runs the Crow's Nest | 71 | 0.94 0.74 0.84 | tray | Sells the view, with a drink in front of it. Knows what a square metre of that roof is worth on a Friday night, to the olive.
@cast okoro | Mrs Okoro | has the window on Eighth Avenue | 73 | 0.90 0.66 0.48 | arms folded | Grows peppers on a fire escape, against the law, and brings the fireman some. Is never wrong about rain.
@cast bram | Bram | keeps bees, more or less | 90 | 0.96 0.88 0.46 | bags | Moves slowly, on principle. Has been stung so often that he no longer counts it as an opinion.
@cast tilda | Tilda Grey | structural engineer | 75 | 0.70 0.80 0.90 | paper | Has been asked to say how much a tomato weighs. Has asked for that in writing.
@later pip roof.school | Has a class of thirty on the roof of Public School 117, and one worm that belongs to everybody.
@later pip roof.share | Supplies the bar with mint and the view with a reason. Has been seen with a drink, sitting down.
@later pip roof.many | Has twelve roofs, eleven ladders, and a window now, but is never at home to look out of it.
@later crumb tomato | Has had his sandwich with tomato since August. Says that it has not changed his life. Has it cut in four, now, so that it lasts.
@page roof | The far end | The Halloran Building comes to a point like a slice of pie. At the thick end there is a bar. At the thin end there are eleven bath tubs, a bucket, and forty-one tomato plants, none of which are on the lease.
@page seeds | What they brought with them | Every seed on this street has come from somewhere else, in a coat lining or a shoe. Nobody ever asked for them at the border. The border does not know what it missed.
@page bees | Nine thousand and some | They moved out of the bell tower of St Aldric's, because of the bells, and took a traffic light. They do not want to hurt anybody. They only want to be asked.
@page frost | Four degrees | A tomato is a thing from somewhere warm that has been talked into it. At four degrees it starts to doubt you. At two it is gone.
@page weight | How heavy is a garden | Tilda Grey has worked it out. Wet earth, eleven tubs, one gardener: it is the same as fourteen people with a drink in their hand. On Fridays there are ninety.
@paper lease letter garden | TO THE PERSON WITH THE BUCKETS | It has come to our notice that there is Agriculture on the roof. / The roof is let for Drinks and Views. / Kindly remove the Agriculture by the first. | The Management. (Is that a pumpkin?)
@paper packet ledger garden | SEEDS, AND WHOSE | Bitter leaf: Mrs Okoro's grandmother. / Blue beans: a barber, from his father's hat. / A tomato with no name: 'ugly, but wait'. / Marigold: for the snails, 'as a compliment'. | Sow when the park smells of rain
@paper sums ledger garden | LOAD, HALLORAN ROOF, NORTH END | Earth, wet: 940 kg. / Tubs: 11. / Gardener: 1, light. / Tomatoes, at harvest: 'variable'. / Result: The building has not noticed. | T. Grey, C.E. I should like some of the blue beans.
@msg pip soil | It has all gone in. I slept up here to keep it company. You can hear it settle. Pip
@msg okoro seeds | Tell that child it will rain at four. Not five, whatever the radio says. FOUR. G. Okoro
@msg bram bees | They like it. They have started on the mint. They have been out to look at the Vandermeer Building and they were not impressed. Bram
@msg pip roof.school | Someone has given the worm a name. It is Kevin. We have had to have a talk about what happens if you cut Kevin in half. Pip
@msg delphine roof.share | There is a waiting list for the table beside the beans. Beside the BEANS. I have been selling the wrong view for nine years. D.
@msg pip roof.many | Number seven is on top of a bank! They made me sign for the ladder! P.
@trace soil | planter | roof.west | 0-24 | A bath tub on lion's feet, full of earth. A stick in it says: TOMATO, PROBABLY.
@trace bees | board | roof.west | 0-24 | A white box with a slot in it, and a card: NINE THOUSAND RESIDENTS. PLEASE USE THE OTHER ENTRANCE.
@trace roof.school | poster | school.beans | 0-24 | THIS WAY TO THE ROOF. Wear the boots. Close the hatch. Say good morning to Kevin.
@trace roof.share | pip | roof.west | 14-21 | The blue ones climb up the railing by themselves. You only have to be out of the way. | I read them the menu. They like it when it is in French.
@trace roof.many | planter | c.fifth.31 | 0-24 | A tub on the pavement with beans in it, and a painted hand that points upwards. LOOK UP. THERE ARE TWELVE OF US.
@trace tomato | crumb | halloran.door | 12-14 | With salt. Nobody told me about the salt. Forty years. | It is dirt. I still say that it is dirt. I only say it differently.
@end roof.school | Kevin | There is a garden on the roof of Public School 117, and thirty people under the age of ten who will tell you, if you have not got away in time, where a bean keeps its lunch.
@end roof.share | Table for Two, Beside the Beans | The thin end of the Halloran roof is on the lease now, under 'Views, edible'. On Fridays there are ninety people up there with a drink, and for minutes at a time not one of them looks at the skyline.
@end roof.many | Twelve Roofs | From the observatory one can see them all, if one knows where to look: twelve small green handkerchiefs, laid out on the top of the city to dry. It has made no difference at all to the temperature. Pip has measured it. Pip measures it every day.
)T",
R"T(
@mission soil | Dirt | pip roof.west | 0-24 | 50 |
= The garden on the Halloran roof is short of earth. Earth is the one thing that nobody sells on Fifth Avenue.
+ There are eleven bath tubs on the thin end of the Halloran roof. The earth goes up in the lift in a hat box.
+[crumb.true] I told Mr Crumb the truth about the hat box. He held the lift.
+[crumb.hat] I told Mr Crumb that it was a hat. He said that it must be a very heavy thought.
> talk pip roof.west page=roof | Talk to whoever is reading to a bucket
pip: '...with a south wind, moderate, and some cloud.' There. That is all. Good night.
you: Is that the weather report?
pip: It is only fair. They are going to be out in it. You would want to know.
pip: You are not from Management? You have not got a clipboard. You have not got a drink. Are you lost? Nobody ever comes round to this end. The bar is at the fat end. This is where they keep the wind.
you: What are you growing?
pip: At the moment, buckets. But they are going to be tomatoes. They only do not know it yet. That is a bath tub. They were throwing them out, on 13th Street, and I thought, eleven baths and not one of them has ever seen the sky.
pip: I have a room down there with no window. It is all right. It has a very good door. I went up one night to find out what the weather was, and here was all this. There was nobody using it! It was just lying on top of everything!
pip: But I need earth. You cannot get earth in this town. They have got it all covered up. The man at the glasshouse in the park says that he has some over, good and black, only it is a hundredweight, and I have got to be at work at noon. I wash windows. Yes, I know.
pip: If you could bring it to the front door. And if anybody should ask, it is a hat.
> talk crumb halloran.door | Somebody is sweeping the step. It might be as well to be polite
crumb: Feet.
you: I beg your pardon?
crumb: You have got feet. I have just done this. Forty years I have been doing it, and every day there are feet.
crumb: Are you going up? You have been up. You have got a bit of something on your sleeve. That is dirt.
crumb: There has been dirt in my lift. Every morning. Little crumbs. I said to myself, it is mice, with boots on. I am going to find out who it is, and I am going to have a word with them. I have got the word. I have had it ready since April.
> go park.glass | Fetch the earth from the glasshouse in Hamilton Green
you: A hundredweight. It is black, and warm in the middle. They have put it into a hat box, because that was what there was.
> carry halloran.door thing=a_hundredweight_of_earth,_in_a_hat_box shape=sack | Bring the hat box to the Halloran Building
~pip: Is it black? Does it smell like rain that has been thinking?
> talk crumb halloran.door | He is standing in front of the lift
crumb: And what is that?
? crumb.hat | It is a hat.
crumb: A hat. That is a hundredweight of hat.
crumb: It is leaking. Your hat is leaking. It is leaking on my MARBLE.
? crumb.true | It is earth. It is for the roof. There is somebody who grows things up there.
crumb: On my roof?
crumb: Things. What things? Is it flowers? I do not hold with flowers, they drop.
you: Tomatoes.
crumb: Hm. Stand still. You are dropping it out of the corner. You do not carry it like that, you carry it with your hand UNDER it. Were you never shown anything?
crumb: I shall be up there at six, to look at it. If I find one crumb outside of a bucket... Which floor? I know which floor. Get in.
> talk pip roof.west | Bring it round to the thin end
pip: Oh, smell that! Put your nose in it! That is a hundred years of leaves! That is every autumn that they have ever had!
pip: Did anybody stop you?
you: Mr Crumb. He has got a word for you.
pip: I know. I have heard him practise it, in the stair. It is 'You'.
pip: He is not so bad. Have you ever seen his lunch? He sits on the back stair, on the third step. It is one slice of white, and one slice of ham, and another slice of white. I went by once, and I thought, that man is waiting for something, and he does not know what it is called.
)T",
R"T(
@mission seeds | In the Lining of a Coat | pip roof.west | 0-24 | 60 |
= Seeds out of a shop have never been anywhere. Pip would like some that have a story, and will hold on.
+ Mrs Okoro, a barber, and a man who plays trains have all grown up with a garden, and have still got a little of it, in a matchbox.
> talk pip roof.west | Pip has raked everything twice
pip: It is ready. It is as soft as a cake. And I went to the shop, and they had seeds, with a picture on the packet, and I stood there and I could not do it. They looked like people who had never been told no.
pip: It is hard up here. It blows. There is salt in it, and soot, and on Fridays there are cherry stones. I need something stubborn. Something that has been carried a long way by someone who did not have much room.
pip: And there are people like that in every street. You only have to look up. On fire escapes! In coffee tins! It is against the law, all of it. I have seen beans at Aldo's in the back window. I clean it.
pip: Ask them. Only do not say 'seeds' straight away. Ask them what their grandmother cooked.
> talk okoro c.eighth.21 | There is a woman on Eighth Avenue with eleven coffee tins over her head
okoro: You want to stand further in. It will rain in four minutes.
you: The sky is blue.
okoro: It is very blue. That is the kind that does it.
okoro: What do you want? You are looking at my peppers. They are not peppers. The fire department has been here, and we have agreed that they are curtains.
you: What did your grandmother cook?
okoro: What did my... who has sent you?
okoro: Bitter leaf. In a black pot. You washed it seven times, and it was still bitter, and she said, 'So is life, eat.' I have some. I have always had some. I sewed it into my hem when I was nineteen. They asked me at the airport if I had anything to declare. I said, 'My opinion.'
okoro: Whose hands is it going into? Not yours. You have got driving hands.
? okoro.pip | Somebody who reads the weather report to a bucket.
okoro: Out loud?
okoro: Then that is all right. Mine like the football.
? okoro.roof | A roof, twenty floors up, where it always blows.
okoro: Good. It will be cross. It is better when it is cross.
> round blind paper=packet page=seeds | Find two more who have brought something with them
& hair.aldo | ask what his grandmother cooked | Look for beans in a back window: a man with a razor
you: 'Blue beans,' he said, and put down the razor. 'With a bit of fat. My father brought them in his hat. He never took it off at the border. They thought that he was being rude.' He keeps them in the drawer with the combs.
& hall.church | ask what his grandmother cooked | A man under the cathedral sweeps up what others drop. He has a tin in his pocket, and it rattles
you: 'It has not got a name,' said the man with the broom. 'It is a tomato. It is ugly. It is like somebody who has been in a fight. But she always said, wait.' He gave me nine of them. He has eleven. He said that nine was a better number for travelling.
& deli.star | ask what her grandmother cooked | At the top end of Tenth Avenue: marigolds in the window, between the soap and the bread
you: 'You plant that round the outside,' she said. 'It is for the snails. They come and look at it, and they feel that somebody has made an effort, and they leave the rest alone.'
> play pier17 game=fishing | And they ought to have a fish under them, Mrs Okoro says. Catch one, off a pier
~okoro: Under the roots! Head down! My grandmother did not have a rod, she had a cousin.
~pip: She says WHAT? Under the... does it have to be fresh? What do I say if someone asks?
> hand roof.west pip hand=needle times=6 | Sow them with Pip: one finger deep, and in time with the wind
~pip: Not now, it is gusting. Now. One. Do not push it. Just show it the hole.
~pip: That one is Aldo's. That is Mrs Okoro's, stand back. That one has not got a name.
pip: And now we do the worst part of it.
you: What is that?
pip: Nothing. We do nothing at all, for nine days. Go away. I cannot do it with somebody watching.
)T",
R"T(
@mission bees | Nine Thousand Residents | bram c.madison.31 | 0-24 | 70 |
= There is something on the traffic light at Madison Avenue and 31st Street. It is brown, it hums, and it has been on red for an hour.
+ The bees of St Aldric's live on the Halloran roof now, by the mint. They did not care for the bells.
> talk bram c.madison.31 | Talk to the man with the box
bram: Do not run.
you: I was not going to.
bram: No. You have the look. Most people run. It is not that they mind you running, they only want to know what the matter is.
bram: That is nine thousand. Give or take. They used to live in the tower at St Aldric's. And somebody has mended the big bell. So they had a talk about it, and they came out, and that was the first thing that they saw that was yellow.
bram: They are very calm. It is everybody else. There is a bus driver who has gone home.
bram: They need somewhere. By tonight, before it gets cold. It wants to be high up, and quiet, with something to eat. I have rung the park. The park has said that they have a policy.
bram: I am not a proper beekeeper, you know. I had an uncle. He left me the hat.
> call pip | Pip, at work, forty metres up on a rope
pip: Did you see the news? There is a SWARM! On Madison! I am hanging outside of the ninth floor and I am so jealous!
pip: I have forty-one plants up there, and nobody to introduce them to each other! I have been doing it with a paintbrush! One at a time! I say, 'This is Doris, this is Frank.'
? bees.ask | How would you feel about nine thousand of them?
pip: Oh. OH. Would they come? Do you think that they would come? What do they LIKE?
? bees.tell | They are coming to you. Tonight. In a box.
pip: I have to sit down. I am sitting down. I am always sitting down, it is a plank. NINE THOUSAND!
> hand c.madison.31 bram hand=steady size=16 | Hold the box under the traffic light, and keep it quite still while they walk in
~bram: They go in by themselves. You need only be furniture.
~bram: There is one on your ear. She is only reading it.
~bram: When the noise goes down like that, that is the old lady. She has gone in. Now they will all want to.
bram: Close the lid. Gently. There. It is like shutting a piano in which somebody is still playing.
> carry halloran.door thing=nine_thousand_bees,_in_a_box shape=hive | Walk down to the Halloran Building with the bees. Do not run. Really do not run
~bram: I shall go in front, and be a person whom people get out of the way of.
~you: It is warm. The box is warm, like a loaf.
> talk crumb halloran.door | Mr Crumb is standing in front of the lift with his broom held crosswise
crumb: What is it now? Is it another hat?
crumb: It is humming.
? crumb.bees | It is nine thousand bees. They are very calm.
crumb: Bees.
crumb: My mother had bees. She used to go out to them and tell them things. When my father died, she went out to tell them before she told us.
crumb: You will not get them round the corner by the boiler, not with that lid. We shall have to take the goods lift. Give me that end. GIVE me that end. What are you called? Not you. Them.
? crumb.hum | It is a radio.
crumb: It is a radio. With a leg sticking out of it.
crumb: I know what that is. You do not grow up where I grew up and not know what that is. Go on, up you go. If they want something swept they need only say.
> talk pip roof.west page=bees | Put the box down by the mint, and open it
pip: They are not coming out.
bram: They are looking. Give them a minute. You would look first.
pip: There is one! She is on Frank! She has gone from Frank to DORIS!
pip: I had the paintbrush in my hand. I have just put it down. I do not think that I have ever been so glad to be out of work.
crumb: I only came up to see about the lid.
crumb: Is that all of it? The dirt? It is very tidy. Who has done those edges?
)T",
R"T(
@mission frost | Four Degrees | okoro c.eighth.21 | 0-24 | 80 |
= The radio says that it will be a mild night. Mrs Okoro has taken in her tins.
+ It went down to one and a half. On the roof of the Halloran Building it was nine, all night long, and smelt of soup.
> talk okoro c.eighth.21 | Mrs Okoro has something to say about tonight
okoro: What does the radio say?
you: Mild. Some cloud.
okoro: Look at my knee. No, do not look at it. It says two. Before morning. It has not said two since the year when the river stopped.
okoro: Has that child got its tomatoes out? All of them? In the wind, on top of a building?
okoro: You will need lamps. The old sort, with a flame, and sacks, and as many people as you can get to stand close to each other. And soup. I shall do the soup. Go and get lamps. The man at Mertz has them for the blackouts. Go on! It is four o'clock already!
> buy shop=15 item=2 thing=a_lantern_for_the_cold shop.hardware | Buy a lantern at a hardware shop
~pip: She rang me! At work! She said, 'This is my knee speaking'! What do I DO?
> round slack=1.9 | Ask for whatever will keep a tomato warm, and quickly
& stage.wardrobe | ask for blankets
you: 'Will velvet do?' It is the curtain out of a play about Russia. It came off after three nights. 'It was a very warm play,' said the wardrobe. 'That was the only thing that they said.'
& wash.round | ask for sheets
you: Eleven sheets that nobody has come for, and they are still hot from the drier. 'Run,' said the woman, 'and they will be warm when you get there.'
& fire.door | ask for lamps
you: Nine storm lamps. 'You are going to put a FLAME on the roof of the Halloran Building?' they said. And then they said, 'We had better come and stand next to it.'
> hand roof.west pip hand=steady size=20 | Keep the lamps burning: not too high, not too low
~pip: Doris first! And then Frank! And that one that has not got a name!
~crumb: That window is draughty. I have got putty. I have had putty in my pocket since 1990.
~delphine: What is going on at that end? My customers have all gone round to look. There is a man in evening dress holding a SHEET.
pip: Three degrees. It says three, on the railing. It says seven, in here.
> watch roof.west pip with=okoro | Sit up with the lamps. Look round if one of them moves
~pip: That one is smoking. Turn it down. You need not whisper, they are not asleep.
~okoro: I am only bringing the soup round. Drink. That is for you, and not for the plants.
~pip: Look, over there. All of the windows. There must be someone behind each of them who is cold.
~okoro: Two. I told you. Now it will go up. My knee has gone to bed.
> talk pip roof.west page=frost | It is getting light
pip: They are all there. All forty-one. Look at them. They have not even noticed.
pip: I was just thinking. I came up here because I had not got a window. And then I looked round, at three o'clock, and there was a fireman, and a woman with a knee, and Mr Crumb with his putty. And that lady in the fur, who had only come up for a drink.
pip: I had thought that it was a garden. That one makes something, and then people can look at it. But it is more like a stove.
? frost.tea | (Give Pip the last of the soup.)
pip: You have it. No, half. Do you know, I did not read them the report last night. I was afraid that they would hear.
? frost.crumb | Mr Crumb is asleep in the ninth bath tub.
pip: Is he? Shh. Do not wake him. He has got a blanket on him. Who has put a blanket on him?
crumb: I am not asleep. I am looking at it from underneath.
)T",
R"T(
@mission rain | Old Rain | crumb halloran.door | 0-24 | 70 |
= There has been no water on the Halloran roof since Tuesday. Mr Crumb says that it is the pump. There is something else that he is not saying.
+ There is a green tank behind the lift house, with forty years of rain in it. The man who locked it gave the number away in three pieces, and did not tell any of them about the others.
+[rain.told] I told Pip who had been carrying water up at night. Pip did not say anything. Pip put out a second chair.
+[rain.dew] I told Pip that it must have been a heavy dew. Pip has left a clean cloth out for it.
> talk crumb halloran.door | Mr Crumb is leaning on his broom. He never leans on it
crumb: It is the pump. It has gone to the works. It has been to the works before, and they sent it back with a get-well card.
crumb: Eleven baths. That is forty cans, to do it properly. I counted.
you: You carried forty cans up there?
crumb: I was going up in any case. There was a bulb gone.
crumb: You are not to say anything. I do not hold with it. It is dirt, in a bath, with a plant in it. But one cannot just stand and look at a thing when its ears are hanging down.
crumb: There is a tank. It is behind the lift house, a green one. It is not on my list. It has been raining into it since 1978, and it is full, and there is a lock on it with three wheels, and nobody has got the number.
crumb: The man before me was called Osgood. He did not trust people. He gave one figure to each of three friends, and he told each of them that it was the only one. And at his funeral they all stood there and thought that they knew something.
> round blind | Find the three who have each got a figure from Mr Osgood
& lantern | ask the newspaper man | The first is in this very house, on the fifth floor. Osgood used to bring him his letters, and read the postcards on the way up
you: 'Osgood! He told me a nine, and then he made me eat the paper. I have not been able to look at a nine since. I write my nineties out in full.'
& hair.aldo | ask the barber | The second one shaved him, on Saturdays. Osgood said that one does not lie to a man with a razor
you: 'It was a four. He whispered it, with the soap on. I thought that he wanted four of something. I gave him four towels.'
& church.bells | look by the ropes | And the third one is not a person. On Sundays he used to pull on it, and it weighs a ton
you: On the wall by the third rope, very small, with a nail: 'Osgood. 7. Not a word to the tenor.'
> talk pip roof.west | See how it is, at the thin end
pip: I am not worried. I am only reading them something wet. It is about a whale.
pip: Somebody has been here in the night. They have all had a drink. I thought that it was dew. But dew does not leave a footmark with an iron on the heel.
? rain.told | It was Mr Crumb. It was forty cans.
pip: FORTY? Up from the twelfth? With his BACK?
pip: He said that he had come to see about a bulb. There is not a bulb up here. I have been meaning to tell him.
? rain.dew | It must have been a very heavy dew.
pip: Yes. That is what I thought.
pip: It wiped down the edges afterwards. I have never had dew like that.
> hand roof.east hand=lock code=947 | Open the green tank behind the lift house: the newspaper man, the barber, and the bell
~crumb: That is the way that he used to walk home. Up the avenue, and in for a shave, and round by the church.
you: It turned at once. Somebody had greased it, forty years ago, for whoever would be coming.
> talk pip roof.west | Pip has got a cupped hand under the pipe
pip: It is RAIN! It is all just old RAIN! Smell it! It smells like before there were so many buses!
pip: There is some in there from the day that my mother got married. It poured. She has told me. She said that the whole band was wet.
pip: Look at Doris! She is standing UP!
crumb: I have only come about the bulb.
pip[rain.told]: Mr Crumb. Would you like to do the first one?
crumb[rain.told]: I might as well. It so happens that I have my own can.
pip[rain.dew]: Oh, good. There is a cloth there, for the edges. It is for the dew.
crumb[rain.dew]: Is it? Well. It ought to go from left to right. If I was dew.
> carry c.eighth.21 slack=0 thing=a_can_of_rain_from_1978 shape=pot | Mrs Okoro ought to have some for her peppers. Try not to spill any
~pip: Tell her that it is from the top! It has never been in a pipe!
> talk okoro c.eighth.21 | Mrs Okoro is looking into the can
okoro: What is this? I have water. It comes out of the wall.
you: It is rain. It is from 1978.
okoro: Give that to me.
okoro: 1978. That was when I came here. I stood at this window, in my coat, and it rained for eleven days. And I thought: well, so that is what it is like. And on the twelfth day I put out a tin.
okoro: I never thought that I would see it again. It looks well.
okoro: You tell the young one: at the foot, and never over the head. In the morning, and not at night. And say thank you to it. I know that it is only water. Say it all the same.
)T",
R"T(
@mission lease | Agriculture | delphine halloran.roof | 0-24 | 80 |
= The Management has found out that there is Agriculture on the roof. Delphine Roux is as surprised as anybody. She only said something about a pumpkin.
+ A garden weighs as much as fourteen people with a drink in their hand. The Halloran Building can carry a hundred and ninety, and has done.
+[sums.shown] I showed Delphine the sums. She counted her Fridays, and went rather white.
> talk delphine halloran.roof paper=lease | Talk to Delphine at the Crow's Nest
delphine: I did not write that. I wish to say so straight away. I only mentioned it. I said, 'There is somebody down there with a pumpkin,' and it was a joke, and now there is a man in an office who has used the word Agriculture.
delphine: But I will be honest with you. I pay for this roof by the metre. On a Friday night I have ninety people up here, and I turn away sixty. And at that end there are forty square metres, with a view up two avenues at once, and there is a bath in it.
delphine: I have asked for it. For a terrace. I asked last year. I did not know that there was anybody there. I thought that it was only wind.
delphine: They are sending an engineer. If she says that it is too heavy, then it goes. And if she says that it is not, then I get my terrace. You see? It is nothing to do with me. I hate it when it is nothing to do with me.
> talk pip roof.west | Pip is sitting on the edge of a bath
pip: I knew that. I always knew that. It was only lent. I just never asked who by.
pip: You cannot move them now. They have got their feet in. You move a tomato in flower and it drops everything, it just stands there with its hands empty.
pip: She came up to look at us, the engineer. She has gone down again to measure the cellar. She wrote for eleven minutes, and she never said a word, and then she asked me what the blue ones were.
> go halloran.door | She has done with the cellar. Go down to the street door and wait for her
you: There she is, with a rule under one arm and the whole of the building under the other.
> follow tilda corner.fifth from=halloran.door | Follow the engineer, and see where she takes her sums
you: She stopped three times. The first time was to look up at the roof. The second time was to look up at the roof. The third time she walked into a hydrant.
> talk tilda corner.fifth paper=sums page=weight | Speak to Tilda Grey
tilda: You have been walking behind me for four hundred metres with a load of about eighty kilograms.
you: I am a friend of the tomatoes.
tilda: Ah. Then I can tell you. It is nothing. It is simply nothing, the building has not noticed. It was put up by people who did not trust anybody. One could keep an elephant up there. Several, if they were on good terms.
tilda: It is the other end. A tub is a tub, it stands still. People do not. Ninety of them, on a Friday, and there is a song that they all jump to. I have put it on the second page. I do not like to be the one who says it.
tilda: I have worked on eleven hundred buildings, and I have never been asked to weigh anything that was going to be heavier next week. 'Variable.' I wrote that. I sat there and looked at it. I do not think that I have ever written it before.
? sums.shown | May I show this to Delphine?
tilda: Please do. Page two. Show her page two sitting down.
? sums.kept | Say it to the Management yourself. You will do it better.
tilda: I? In a room? With people? I shall take a tomato. If I have something to point at I am all right.
> calm crumb roof.west with=delphine | Mr Crumb and Delphine have met, on the line where the bar ends and the garden begins
! crumb: That is my roof! I have swept it for forty years! I will say what is dirt and what is not!
* What is it, then, Mr Crumb, if it is not dirt?
crumb: It is... it is earth. It is a different thing. Dirt is when it has not got anywhere to go.
. The Management will decide.
crumb: The Management! He has been up here ONCE! He asked me where the lift was!
x It is not your roof. It belongs to the Halloran.
crumb: So do I!
! delphine: I have got sixty people a night on the stairs! What am I supposed to tell them? That there is no room, because of a BEAN?
* Have you ever sat down at this end, Delphine? With the lights off?
delphine: I have never sat down. At either end. I have a bar.
pip: There is a bucket. It is quite clean. You get both avenues, and then the mint.
. You could put up the prices.
delphine: I HAVE put up the prices! They think that it is part of the view!
x You have far too many people up here as it is.
delphine: They are PAYING!
! delphine: It is very pretty. I am not made of wood. But pretty does not pay the lease. Who is going to pay for it? Are they going to pay for it?
* What did your customers do on the night of the frost?
delphine: They came round. All of them, with their drinks. There was a judge, he had hold of a corner of a sheet. They did not look at the skyline once.
delphine: They stayed until four. They have asked me when we are doing it again.
. They will be ripe in a week or two.
delphine: In a week or two I shall be OUT of a week or two!
x Money is not everything.
delphine: People who say that have never bought ice!
crumb: Now you have all been standing about for a quarter of an hour. And nobody has trodden on anything. So.
crumb: So that is how much room there is.
)T",
R"T(
@mission ripe | Ugly, But Wait | pip roof.west | 0-24 | 120 | lease
= The one that has not got a name is ripe. Pip has asked everybody to come up, and to bring salt.
+[tomato] Mr Crumb ate one. It took him a quarter of an hour, and nobody spoke.
+ It was the size of a fist, and looked as though it had been one. It tasted of a whole summer in which nobody had told you to hurry.
> talk pip roof.west | Pip is pointing at something, and cannot speak
pip: Look at it. LOOK at it. It has got a nose.
you: Is it ripe?
pip: It has been ripe since six o'clock this morning. It went 'tick'. I was lying underneath. I have not dared to touch it.
pip: There are thirty-seven pounds of them. I weighed them with my eyes. I had wanted to have one. ONE. On a plate. And now there is all this. Would you take them to people? To those who gave us something. Tell them that it held on.
pip: And take one to the back stair, on the ground floor. The third step. He will not come up, he says that he does not go to parties. Take a knife.
> round | Take the first tomatoes to the people who had a hand in them
& c.eighth.21 okoro | give one to Mrs Okoro
okoro: What is this? It looks like my uncle.
okoro: Hm.
okoro: Hm! Well. That child listens. Tell it that it wants a little more fish.
& hair.aldo | give one to the barber
you: He cut it with the razor. Seven slices, for seven people in the row. There was not a sound in the shop. And then somebody at the end said, 'My mother had a balcony.'
& fire.door | give some to Engine 41
you: 'Is it sweet?' the cook asked me. I said that it was. She held one against her cheek for quite a time. She said that it was warm, anyway, and that this was half of it.
& c.madison.31 bram | give one to the beekeeper
bram: Doris and Frank. I hardly like to.
bram: They did that. With their feet. Nobody ever tells them.
> talk crumb halloran.door | Mr Crumb has opened his sandwich, and is looking into it
crumb: Forty years. White, ham, white. My wife used to make it. And then she died, and I went on making it the same. So as not to have to think about it.
? tomato | (Give him the tomato, and the knife.)
crumb: What do I want with that? It is a vegetable.
crumb: How thick? Like that? And then you just lay it on.
crumb: ...
crumb: That is what it was. She used to put one in. In the summer. I had forgotten that. I thought that it had just been better because it was then.
? tomato.leave | (Put it down next to him, and go on up.)
crumb: You have left something here.
crumb: I shall mind it for you. I am only going to mind it.
> carry roof.west thing=thirty_pounds_of_tomatoes_and_a_loaf shape=crate | Bring the rest up for everybody. They bruise
~delphine: I have put out the glasses. I have closed the bar. I have CLOSED it! On a Friday! What is the matter with me?
~crumb: If anyone wants the goods lift, I am holding it. I am not coming. I am only holding it.
> talk tilda roof.west | Tilda Grey has a slice in each hand
tilda: The Management has read it. Page two. He went quite quiet. There are to be no more than fifty at that end, and no jumping. So there is a good deal of roof over, all of a sudden, that somebody has to do something with.
tilda: And I was thinking. I have the drawings of eleven hundred buildings. I looked through them last night. Flat ones. Strong ones. There is nothing on them but gravel. One does not notice, from below. It is like finding out that everybody has a hat on, and that all of the hats are empty.
tilda: What are these? They are so UGLY. May I have some more?
> choose roof.west | Pip wants to know what you think it ought to be
pip: You carried the first bag of it. So you have to say. Everyone has got an idea. Miss Bell from the school has been up, and she wants a roof with thirty children on it. Delphine says that I can stay, if there is a table. And Tilda has got a LIST.
pip: I only ever wanted to know what the weather was.
? roof.school | The school. They have beans in the window that have never been outside.
pip: Thirty of them. With spades. They will pull everything up to see if it is growing.
pip: They will pull EVERYTHING up. Oh, they are going to be so good at it.
? roof.share | Here. With a table. Let people come for a drink, and forget to look at the skyline.
delphine: One table. No, two. And you will explain it to them. They ask me what the blue ones are, and I say that they are blue.
pip: I would have a lease. With my name on it. I have never had my name on anything that stayed where it was.
? roof.many | The list. All of the empty hats.
tilda: I have marked them in green. There is a bank. There is a bath house. There is a thing with a dome, but I think that it would slide off.
pip: Twelve. If I start at one end, then by the time that I get to the other... I shall need more bath tubs!
> wait roof.west pip hours=20-23 | Stay until the lights come on
~okoro: It will rain on Tuesday. At ten. Tell everybody. No, do not. Let them find out.
~bram: They go in when it gets dark. You can hear them tell each other what they saw.
~crumb: I have only come up to see about the edges.
pip: Listen. I always do this. Do you want to? You read it, tonight. It is on the back of that bill.
you: 'Tomorrow: wind from the south, moderate. Some cloud. Warm.'
pip: There. Good night, Doris. Good night, Frank. Good night, you.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
