// TalesCook.cpp - Table for Nine: whoever cooks for a fire house has to know when it
// tastes right. Mags Dunleavy has a secret about that. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleCook(int& n) {
    static const char* const text[] = {
R"T(
@tale cook | Table for Nine | pot | The door of Engine 41 is open, there is a smell of onions right across 25th Street, and a voice inside is asking who has had the good spoon.
@cast mags | Mags Dunleavy | cook, Engine Company 41 | 63 | 0.96 0.66 0.50 | cook | Fifty-eight, forearms like a sailor, an apron that has been through three captains. Has cooked for nine people every day for twenty-six years, and has had to throw it away half-eaten four thousand times, because of the bell.
@cast ruben | Captain Ruben Ochoa | Engine Company 41 | 68 | 0.74 0.80 0.92 | arms folded | Afraid of nothing that burns. Afraid of forms, and of Mags.
@cast june | June Tilly | the newest at Engine 41 | 65 | 0.72 0.94 0.70 | sweep | Twenty-one, three weeks in the company. Has cleaned the engine so often that one can see the future in it. Eats like somebody filling a well.
@cast hal | Old Hal | retired, still comes for lunch | 70 | 0.86 0.78 0.62 | sit | Left the company nine years ago. Nobody has mentioned it to him.
@cast griff | Griff | cook, Engine Company 12 | 72 | 0.92 0.60 0.60 | cook | Makes a chili that has been known to put fires out by itself. Has won the Ladle four years running, and sleeps with it.
@cast dunn | Mr Dunn | from the City, Catering | 74 | 0.76 0.76 0.74 | paper | Has a tray with four holes in it, and believes in it.
@cast boy | Danny | nephew of the champion | 76 | 0.80 0.88 0.60 | bags | Twelve, fast, and on nobody's side for longer than a street.
@later mags cook.stay | Cooks for nine, with a tenth who tastes. They fight about pepper. It is the best that the food has ever been.
@later mags cook.stall | Has eleven stools in the gallery of Tannery Market, and nobody has ever rung a bell in the middle of it. She says that she misses the bell.
@later mags cook.book | Sits at the table now, and is served. It is the hardest thing that she has ever had to do.
@later june cook.book | Can do seven things with an onion. Is not allowed to do the eighth until she is thirty.
@page nine | Table for nine | Nine places every day at noon, if there are nine there or not. Then the bell goes, and it is a table for nobody. She puts plates on top of the plates, and waits by the door.
@page taste | What Mags has not said | There was a fire in a paint store, a year ago last March. She ran in with the coffee. Since then she has not been able to taste a thing. She cooks by ear, and by how people hold their forks.
@page card | The brown card | The stew is her mother's. The card has been wet, and burnt at one corner, and the last line of it is gone: '...and at the very end, a spoon of'. She used to know it by the taste.
@page ladle | The Golden Ladle | Every year the fire houses cook against each other. It is a soup ladle, painted yellow. A lieutenant was once found crying over it in a cupboard.
@page knew | Everybody knew | They have known since last April. Ochoa salted it when she turned round, and so did June, and so did Hal. That was three times. They ate it. Somebody had seconds.
@paper list letter pot | SHOPPING, FOR NINE | Beef, shin, NOT what he says is shin. / Carrots, ten. Snap one. / Eggs, thirty. / Something in brine. / Saffron, a pinch, do not sneeze. / Cheese for Hal, soft, his teeth. | If the bell goes, drop it all and stand against a wall
@paper card ledger pot | MY MOTHER'S STEW | Brown the meat till it is sorry. / Onions, more. No, more. / Let it alone for as long as it takes to have a quarrel and make it up. / And at the very end, a spoon of | (the corner is burnt)
@paper tray letter pot | CITY CATERING, A NEW DAWN | Dear Company 41. From the first of the month your meals will come to you, in a tray, at the correct temperature. / There are four compartments. / There is no need for a cook. | Please return the trays
@paper cookbook ledger pot | HOW TO FEED NINE | 1. Count them. Then count them again when they come back. / 2. Nobody is ever 'not hungry'. / 3. Salt, but ask somebody. / 4. If it is burnt, you were needed elsewhere. / 5. Keep it warm. | By M. Dunleavy, and all of them
@msg june market | She ate the carrot and she said 'is that sweet?' and I said YES and she wrote it down. Why would you write it down? June
@msg ruben docks | Nine men and women ate standing up in the road at four in the morning and not one of them said a word. In this job that is a standing ovation. Ochoa
@msg griff ladle | Tell her I let her. Griff. (I did not let her.)
@msg mags cook.stay | The girl says it wants lemon. LEMON! In my mother's stew! It did want lemon. Mags
@msg mags cook.stall | A gentleman had two bowls, sitting down, all the way to the end. I did not know where to look. Mags
@msg june cook.book | I made it for all nine. She had three spoons of it and she put her fork down and looked out of the window. HAL SAYS THAT IS GOOD. IS THAT GOOD? June
@trace market | board | fire.door | 0-24 | On the board at the door: TODAY: STEW. TOMORROW: WHAT IS LEFT. If you smell onions, you are late.
@trace cook.stay | mags | fire.kitchen | 8-14 | Taste that. No, not politely. Taste it like somebody who has been up a ladder. | She says pepper. I say when I was her age I did not say pepper to my elders. She put it in while I was saying it.
@trace cook.stall | mags | market.gallery | 9-18 | Sit. Eat. Nobody is going anywhere. | I still put out nine spoons. I cannot help it. The other two stools can share.
@trace cook.book | board | fire.kitchen | 0-24 | A list on the wall, one name for each day, in nine different hands. Under Thursday: RUBEN. IT WAS NOT AS BAD AS LAST THURSDAY.
@trace cook.book | mags | fire.door | 11-14 | I am only standing here. I am not smelling anything. I cannot, can I? | He has burnt the onions. I can hear it. That is not a sizzle, that is an apology.
@trace ladle | plaque | fire.kitchen | 0-24 | On a nail over the stove: a soup ladle, painted yellow. The paint has come off where it has been held. It has been held a good deal.
@end cook.stay | And Ask Somebody | She cooks, and June tastes. It turns out that this is what it had needed for years: somebody to argue with at the stove. The trays are used for nails. They have four compartments.
@end cook.stall | Eleven Stools | There is a counter in the gallery over Tannery Market, and on Sundays nine people come in heavy boots, and sit all the way to the end of a meal. If a bell rings anywhere, all of them put down their spoons, and then remember.
@end cook.book | How to Feed Nine | It is only sixteen pages, and all of the fire houses have it now. The stew is on page nine. After 'a spoon of' there is a line for everybody to fill in themselves.
)T",
R"T(
@mission market | Shopping for Nine | mags fire.door | 0-24 | 40 |
= Mags Dunleavy cooks for Engine 41. Lunch is at noon, and she has not got anybody to send to the market.
+ Engine 41 eats at noon, all nine of them, if the bell lets them. Mags buys nothing that she has not heard snap.
> talk mags fire.door | Talk to the woman in the apron
mags: Not in the doorway! If that bell goes, you will be a pattern on the road!
mags: Stand there. Against the wall. Good. Now, who are you, and why are you empty-handed?
you: I smelt onions.
mags: Everybody smells onions. They come round that corner with their noses in the air like dogs in a cart. What do they smell like?
you: Like onions. A bit burnt?
mags: Burnt, or brown?
you: Brown.
mags: Good. Brown. I thought so.
mags: I am a person short. I have a girl, June, she is new, and the Captain has her polishing the pole. The pole! We have not used the pole since Hal got stuck! I have nine to feed at noon, and I have got onions.
mags: Tannery Market, on Third Avenue. I have written it all down. They will try to give you things. Do not take what they give you. Take the one behind it.
~mags: And if the carrot does not SNAP, put it back!
> round slack=1.9 paper=list | Do the shopping in Tannery Market, and be back before noon
& market.meat | a shin of beef, please, the real one
you: 'For Mags? Why did you not say?' The first piece went back under the counter. 'I only keep that one for people who do not know her.'
& market.roots | ten carrots, and snap one
you: It snapped. The whole aisle turned round. 'She did that once with a leek,' says the woman, 'and a man fainted.'
& market.eggs | thirty eggs
you: He has tied them up in a tea towel. 'If the bell goes,' he says, 'sit down on the ground first, and then let go.'
& market.brine | something in brine
you: 'What does she want it for?' I do not know. 'Then I know,' said the man, and gave me the small ones from the bottom of the barrel.
& market.saffron | saffron, a pinch
you: It is weighed on a scale that would do for a letter. It costs as much as the beef. I am not to sneeze until the corner of 25th Street.
& market.cheese | something soft, for Hal
you: 'Is it for his teeth?' She knows about the teeth. Half of the market seems to know about Hal's teeth.
> talk mags fire.kitchen | Bring it all to the kitchen of Engine 41
mags: On the table. Let me see. That is shin. That is really shin. You are a serious person.
mags: And the carrots? What are they like?
you: Orange.
mags: I can see that they are orange. I am asking what they are LIKE. Have one. Go on. Is it sweet?
you: Very.
mags: Very. Good. Then I will not put any sugar.
hal: She used to know that by looking at them.
mags: You have been retired for nine years, Hal. You are not here.
hal: I am only waiting for my hat.
> talk june fire.kitchen page=nine | June has laid the table
june: Nine! And there is a tenth if somebody squeezes. Are you staying? You ought to stay. I have been here for three weeks, and I have not finished a single lunch. I had half a potato on Monday. I still think about it.
june: You see, it always goes when the plates are... oh, no.
june: That is it! That is the bell! Mind the wall! MIND THE WALL!
you: Eleven seconds. Nine chairs pushed back, nine forks down, and an engine going away. There is still steam coming off the stew.
mags: That is lunch.
mags: You put a plate on each. Like so. Upside down. And then you wait. I am quite good at it. I am not very good at it.
? nine.wait | I will wait with you.
mags: Will you? Sit in Hal's place, he has gone home for his hat.
mags: You know, nobody has ever done that. They say, 'I am sure that they will be all right.' Yes. I am sure too. I have been sure for twenty-six years. It is very tiring.
? nine.eat | It smells wonderful. Would it be wrong to eat mine?
mags: Wrong! It is the only right thing that has happened in this kitchen since breakfast. Sit. Eat. And tell me what it is like. No. Not 'good'. What is it LIKE?
mags: You just take your time. Is it... would you say that it had enough salt?
)T",
R"T(
@mission salt | Is It Sweet? | june fire.door | 0-24 | 50 |
= June has eaten all of her lunch for the first time, and something was the matter with it. She does not know whom one tells.
+ Mags has not been able to taste anything since the fire in the paint store. She cooks from memory, by sound, and by watching their forks.
+[mags.promise] I promised Mags to say nothing. I have been tasting for her since, whenever I come by.
+[mags.captain] I told her that the Captain ought to know. She said that he would be kind about it, and that this was exactly what she could not stand.
> talk june fire.door | June would like a word, behind the engine
june: Can she hear us? She can hear a yolk break.
june: Yesterday there was no bell. A whole lunch! I was so happy! And I took a big spoonful, and it was... it was like eating the SEA.
you: Too much salt?
june: There was salt in it like there is salt in a road! And I looked round, and nobody said a word. They all just ate it. The Captain had tears running down his face, and he said, 'Good stew, Mags.' And he had SECONDS!
june: And today there is none in it at all! None! I thought, is it a test? Is it because I am new? They sent me to buy a left-handed hose, last week.
june: You bring her the shopping. She likes you. Could you see what it is? I do not want to get her into trouble. I want to get her into whatever is the opposite.
> talk mags fire.kitchen | See Mags in the kitchen
mags: You are just in time. Stir that. No, the other way. It is my mother's stew, she was from the north, it goes against the clock.
mags: I have to see to the bread. Keep it just moving. If it stops it will catch, and if it boils then I shall have to say something to it that is not fit for the Captain's ears.
> hand fire.kitchen mags hand=steady size=18 | Keep the stew just moving
~mags: Hear that? That is a simmer. It talks to itself. If it starts to argue, take it off.
~hal: She has got her back to us. Have you got the salt? No? June has it. JUNE! PSST!
~mags: What is that whispering?
~hal: Mice, Mags!
mags: That will do. Now, before I put it on the table. Have a spoon. What does it need?
> choose fire.kitchen | Taste it
you: It has no salt in it at all. Not a grain. She is watching the spoon, and not my face.
? salt.none | It has no salt, Mags.
mags: None?
mags: I put it in. I am sure that I put it in. I heard it go in.
? salt.you | You taste it. You tell me.
mags: I have... I have a cold.
mags: I have had it for a year and a half.
> talk mags fire.kitchen page=taste | Sit down with her
mags: Shut that door.
mags: You remember that paint store on First Avenue? No. You were not here. It went on for two days. I brought them coffee, and there was a wall between me and them, and I thought, it is only smoke. I have been in smoke all my life, I was married to a man who smoked fish.
mags: I had a cough for a week. And then one morning I bit into an apple, and it was wet. That was all. It was a wet thing that made a noise.
you: And since then?
mags: Nothing. Not a thing. I could eat your hat. I know it all by heart, I know what I ought to put, I do it by the sound, and I look at how they hold their forks. When it is good they hold it low down. But my hand forgets if it has been. Did I salt it? I cannot ask the pot.
mags: Twenty-six years, and I am a deaf woman who conducts the band.
? mags.promise | I will not tell anybody. And I shall come by, and taste.
mags: You would do that? Every day?
mags: No, not every day, you have a life, I hope. But now and then. If you should be hungry anyway. I am a proud woman, but I am not a stupid one.
? mags.captain | You ought to tell the Captain. He eats it with tears in his eyes.
mags: He does? He told me that it was the onions.
mags: If I tell him, he will be kind. He will sit down there with his big hands and be KIND. And then it will be, 'Take a rest, Mags.' I have seen people take a rest. They took the clock with them.
mags: Pass me the salt. No. You do it. I will turn round, and you say when.
)T",
R"T(
@mission docks | Soup for the Fourth Alarm | ruben fire.door | 0-24 | 80 |
= There is a warehouse burning at Stevens Dock. They have been there since yesterday noon, and nobody has eaten.
+ The soup went eleven streets in the back of a car and arrived with its lid on. They ate it standing up in the road.
> talk ruben fire.door | The Captain has come back alone, black to the eyebrows
ruben: Is she in there? Good. Listen. I have only come for hose. It is Stevens Dock, it is rope, two floors of it, tarred. It has been going since noon. Rope does not burn, it sulks.
ruben: I have eight people down there who have had nothing in them since yesterday but smoke and one roll of mints. And June went up a ladder four times, and I looked at her hands just now, and they were shaking. It is not nerves. It is lunch.
ruben: I cannot order it. There is no form for soup. I am only standing here and saying it aloud, near a kitchen.
mags: I HEARD YOU!
> talk mags fire.kitchen | Mags has already got her biggest pot out
mags: It is on. It has been on since I smelt the rope. I cannot smell rope. Hal smelt it, I made him stand on the roof.
mags: Fifty pounds of it, and it is as hot as sin. You have a car? You can find a car. It goes in the back, on the floor, with a coat round it. You brake for nobody and you turn like a priest.
mags: Have you ever carried soup? It waits. It waits until you think that you are there. It is a very patient thing, soup.
mags: And taste it first. Quickly. Does it want anything?
? docks.salt | Salt. And a little pepper.
mags: Say when. Say it louder than that. My hand is shaking. WHEN! All right!
? docks.right | Nothing. It is exactly right.
mags: Do not you be nice to me, not with eight people out there.
mags: You mean it? You are holding the spoon low down. You do mean it.
> carry drive stevens slack=2.2 thing=fifty_pounds_of_soup shape=pot | Drive the soup to Stevens Dock while it is hot. Gently, and quickly
~mags: I can hear it, over the telephone! It is slopping! Lean the other way!
~hal: We got a pot of beans to the big one in '71. In a taxi. The man charged for two.
~mags: Tell them there is bread in the coat! In the sleeves!
> go stevens | Find a place to put the pot down
you: There they are, sitting on the kerb with their helmets off, in a row, like bottles. Nobody has got up. They are looking at the pot.
you: June drank the first one straight from the ladle. Then she put her face in the steam, and stayed there.
> protect june stevens size=40 | Everybody on the dock has smelt it now. Keep them off until the company has eaten
~june: Is there more? Is there really more? Nobody is going to ring anything?
~ruben: Let them have what is left. When MINE have had it. I counted. That is nine.
~hal: What did they say? Did they say anything? What do you mean, nothing? Nothing is GOOD!
> talk june stevens | June has a crust in each hand
june: I had a whole bowl. I had TWO whole bowls. From the top to the bottom! There is a picture on the bottom, did you know? It is a little ship!
june: I thought, up there, the fourth time... I thought, I do not think that I can feel my knees. And then I thought, she has got the lid on, back there. She always puts the plates on. So then I have to come back, have I not? Or it will be cold.
june: Is that silly?
? june.no | No. I think that it is what the lid is for.
june: I am going to tell her that.
june: I am not going to tell her that. I would cry. I will just eat everything.
? june.tell | You should tell her that yourself.
june: Me? She calls me 'you with the feet'!
june: All right. I will. When I have got my knees back.
)T",
R"T(
@mission card | A Spoon Of | mags fire.kitchen | 0-24 | 60 |
= The last line of her mother's recipe is burnt away. She never needed it, because she knew it by the taste.
+ The last word on the card was not an ingredient at all, or not one that can be bought.
> talk mags fire.kitchen paper=card page=card | Mags has something in her hand, and is holding it up to the light
mags: Do you read well?
you: '...and at the very end, a spoon of'. And then it is burnt.
mags: That was the stove, in '94. I did not even mind. What did I need a card for? I had it here. On the tongue. I would put in this and that, and then there it was, it was as if my mother had come into the room and taken off her gloves.
mags: And now I cannot find it. I have tried vinegar, and I have tried mustard, and a bit of chocolate. And I look at their forks. And they are holding them, you know, in the middle.
mags: The Ladle is next week. All the houses. Griff has had it for four years, he brings it to parties. I would like to win it. Just once more. I would like to go out on a clean plate.
mags: She bought in three places, my mother. She would never say. She used to say, 'You go to the one who sings, and the one who swears, and then to the one who says nothing at all.' I have not got the time to go and listen to shopkeepers. You go.
> round blind | Find out what Mags's mother used to buy
& market.fish | ask about old Mrs Dunleavy's stew | The one who swears: he has cold hands
you: He swore for a while, and then he said that she used to take the heads. For nothing. 'For the cat,' she said. She did not have a cat. That is one thing, then: she began it with fish.
& bake.adler | ask about old Mrs Dunleavy's stew | The one who sings, and is up before anybody else
you: 'Nora Dunleavy? She took the burnt crusts!' The baker sang it, more or less. 'She said that there is no thickening like a crust that has had a hard life!'
& church.sea | ask about old Mrs Dunleavy's stew | The one who says nothing at all. She went there every day
you: Candles for those at sea. The woman who looks after them did not say anything. She took me by the sleeve and showed me a small brass plate: M. DUNLEAVY, STOKER. LOST WITH THE 'CORMORANT'. And then she looked at me until I understood.
> go market.soup | There is a kitchen in the gallery of the market. Somebody there may know a northern stew
you: 'Fish heads, crusts, beef,' says the woman. 'That is a stoker's wife's stew. They all made it. I will tell you the last thing, my grandmother did it too. It is not to eat. They put in a spoon of water from the harbour. So that he would find his way.'
> talk mags fire.kitchen | Tell Mags what it was
mags: The heads! I remember the heads, looking at me! And the crusts, that is what that was! But at the end? What did she put in at the end?
? card.sea | Seawater, Mags. For your father.
mags: From the river steps. She had a little bottle. She told me that it was for her knees.
mags: She never said. She never said a word about it. We ate it every Friday, and I said, 'It is salty, Mam,' and she said, 'Is it, love?'
? card.salt | Something salt. I think that she would have wanted to tell you herself.
mags: Salt? It was in a little bottle. She always turned her back.
mags: From the river steps. Oh. Oh, you kind creature, you have found it out, and you do not want to say. It was for Da.
mags: He was a stoker. On the Cormorant. I was five.
mags: Well, I cannot put harbour water into nine people. They would be on the roof. But I know what it was now. It was not a taste. She was setting a place.
mags: What is it that you are doing? Get up. We have a stew to make. I have been putting in the plates for twenty-six years, and I never knew where I had it from.
)T",
R"T(
@mission ladle | The Golden Ladle | june fire.door | 0-24 | 80 |
= Six fire houses, six pots, one ladle. Griff of Engine 12 has been seen to smile.
+ Mags took the Ladle by one vote. The one vote was Griff's.
+[griff.told] I told Mags what Griff had been saying on the corner. She put it in the stew, she says, along with everything else.
> talk june fire.door page=ladle | June is out of breath
june: Somebody has got our spice jar! It was on the sill, to cool! Mags does not cool it, but I washed it, I thought that I was being helpful, and there was a boy, in an Engine 12 cap, and it is GONE!
june: It is the only one! It has not even got a label on it, she calls it 'the jar'! And they start in two hours, and if she finds out that I WASHED it...
june: He is hanging about at the corner, on Third, at 22nd Street, I can see him from the hose tower! I would go myself. I have got one boot on.
> chase boy c.third.29 from=c.third.22 | Catch the boy with the jar
~boy: He only said to BORROW it!
~boy: It smells of FEET!
> talk boy c.third.29 | He holds it out before you have said a word
boy: Here! Take it! I was going to bring it back! It is only for sniffing, he said! He said, bring it here, I will have one sniff, and you can take it back again!
you: Who said?
boy: My uncle. Griff. He has not slept since she put her name down. He walks up and down. He has put a lock on his beans.
boy: He is on the corner by St Aldric's, talking to himself. I mean, he is talking to Sully, but Sully never says anything.
> listen griff corner.fifth with=boy | Hear what the champion has to say
~griff: Four years. Four years, I have had that thing on my wall. Do you know what they say when they come in? 'Oh, the Ladle.' Nobody has said a word about the chili.
~boy: You ought to have put less in, Uncle Griff.
~griff: I learnt on her stew. I was at 41 when I was the new one. I dropped the pot. The whole pot. Nine people, and it was on the floor. And she said, 'Well, now it is on the floor,' and she made eggs.
~boy: Then why do you want to beat her?
~griff: Because she would KNOW, Danny. She is the only one who would know. If Mags says that it is good, then it is good.
> talk mags fire.kitchen | Bring back the jar
mags: That jar is clean.
you: It has been out.
mags: Somebody has WASHED it. There was thirty years in that jar. It did not even have to have anything in it.
? griff.told | Griff sent for it. He says that you are the only one who would know if his was good.
mags: Griff? He said that?
mags: He dropped a pot once. He stood there and he cried like a tap. I never had a better one, he used to taste things with his eyes shut. And I am going to stand there with a spoon of his chili in my mouth, and it will be a hot wet thing. And he will look at me.
? griff.not | It is a long story, and it has one boot on.
mags: Then it can wait. We go on in an hour, and I have got to work out how one judges a chili by its noise.
> hand fire.kitchen mags hand=needle times=6 | Chop with her: the knife comes down on the beat
~mags: On the beat! It is not wood! It is a carrot! It has got feelings, and they are all in the one direction!
~june: Heads! Crusts! I have got the crusts! They have had a HARD LIFE, Mags!
~hal: I would only like to say that nobody has asked me, and that it is coming along.
> carry market.gallery thing=the_pot,_with_a_towel_round_it shape=pot | Bring it to the table, up in the gallery of Tannery Market. Nobody is to jog your elbow
~june: Excuse me! Hot! Excuse me! It is my FIRST one!
> talk griff market.gallery | Griff has got a spoon in his hand, and has gone pale
griff: Is that it? Is that hers?
griff: I am not supposed to. It is not until they have all... give it here.
griff: Heads. She has gone back to the heads. And there is something, right at the end. What is that? It is like when somebody opens a door, and it is cold out, and you are in.
griff: She has just had mine. She put down the spoon, and she said, 'That is how it should be, Griff. You can stop now.' And she patted me. She PATTED me.
griff: What am I going to do with a ladle? I have got no wall left that I like.
)T",
R"T(
@mission tray | Four Compartments | ruben fire.door | 0-24 | 80 |
= The City has written to say that from the first of the month food will come in trays. There is no need for a cook.
+ Mr Dunn of Catering ate lunch at Engine 41. He has asked for the recipe, and for the afternoon off.
+ They had all known since last April.
> talk ruben fire.door paper=tray | The Captain is reading a letter for the ninth time
ruben: 'There is no need for a cook.' I have carried a piano out of a burning house, and I do not know how to carry this up those stairs.
ruben: He is coming today. A Mr Dunn. He has got a sample. I said that I would have to consult the company. The company has locked itself in the hose tower.
you: Does Mags know?
ruben: She knows that there is something. I said, 'Good stew, Mags,' and she looked at me, and she said, 'What have you broken?'
ruben: Do you know why they have written now? Somebody has filled in a form. 'Quality of meals.' It says: 'Salt, irregular.' It was not one of mine. It was the doctor, he had lunch here. So it is about that. It is about the salt.
? ruben.knows | You know why it is irregular, do you not?
ruben: Do I look like a man who does not know what he has got in his mouth?
? ruben.ask | What is wrong with the salt?
ruben: Nothing is wrong with it. There is only sometimes a good deal of it.
ruben: I was there, you know, at the paint store. She came through that smoke with a coffee pot. I took the cup out of her hand. I have thought about it every day since. You do not write that down on a form.
> calm mags fire.kitchen with=dunn | Mr Dunn has brought his tray into the kitchen. Mags has got a ladle
! dunn: It is quite simple. Meat goes here. Vegetable goes here. Here there is a sweet. And this one is for general purposes!
* Mr Dunn, how many of them are eating today?
dunn: How many? Nine, I believe. It says nine.
mags: It says nine. And if there are six, because three are at the hospital? What does it do then, your tray? Does it go and stand by the door?
. It is a very well-made tray.
dunn: Thank you. It stacks!
x That is an insult to a decent table.
dunn: It has won a prize!
! mags: I have been in this kitchen for twenty-six years! I have fed three captains! I have fed this one when he could not hold the spoon!
* And how do you know when they have had enough, Mags?
mags: They put the fork down, and they look at the window. Every one of them. I never told them that. You can see it from the stove.
dunn: That is... we have a questionnaire for that. It is not as good as that.
. The Captain is very grateful, I am sure.
ruben: I am. I am standing here being it.
x Then perhaps it is time that you had a rest.
mags: That is it! That is the WORD! I was waiting to see who would be the one to say it!
! dunn: There has been a complaint. I am only here because there has been a complaint. The salt is irregular. It is in the file.
* Have you had lunch, Mr Dunn?
dunn: I had... there was a tray.
mags: Oh, you poor man. Sit down. Not there, that is Hal's.
. Everybody forgets the salt sometimes.
hal: Not eleven days running.
june: HAL!
x Who told you that? Which one of them was it?
ruben: It was not one of MINE!
dunn: He is eating it. I mean, I am. I am eating it. What is this? There is something right at the end.
mags: Is it salty?
dunn: No. It is... my mother had a blue door.
> talk mags fire.kitchen page=knew | Mags is looking at the shelf over the table
mags: There are four salt cellars up there.
mags: I have got ONE salt cellar. I counted. There is one behind the bread. There is one in the Captain's boot. And June has one on a string round her neck, I thought that it was a saint.
you: They all have one.
mags: They KNEW.
mags: They have known since April. They each thought that they were the only one. So he salted it, and then she did, and then Hal did. That is what that was. That was the day that it tasted of the sea.
mags: And they ate it. Nine of them, and they sat there, and they ate it to the bottom. And he had SECONDS.
mags: Go outside for a minute, will you? I want to be angry with somebody, and I cannot find anybody.
)T",
R"T(
@mission ninth | The Ninth Chair | mags fire.kitchen | 0-24 | 130 | tray
= There will be a supper tonight for all nine. Nobody has told them what it is for, and she says that she does not know either.
+ That night there was no bell. It was so quiet, towards the pudding, that Ochoa went and tested it.
> talk mags fire.kitchen purse=40 | Mags has taken her apron off
mags: I have put it on the chair. I wanted to see what it looks like there. It looks like somebody who has gone out for a moment.
mags: That Dunn has rung up. He has torn up his letter. He wants to know what goes into the fourth compartment. I said, a bread roll, and he said that nobody had ever told him.
mags: So nobody is making me do anything. That is worse, is it not? Now I have to know what I want.
mags: Here is forty dollars. There is a bakery on Madison, Gold Crust. Get a cheesecake. I have never in my life had pudding that I did not make. And ask Griff to come. He is standing on the other side of the street, he thinks that he is behind a tree.
> buy shop=4 item=5 thing=a_cheesecake shop.pastry | Buy a cheesecake
~june: Is it a birthday? Is it hers? Nobody knows when it is! I looked it up, it says 'mind your own business'!
~ruben: I have pressed my trousers. Hal has got his hat. He has had it all this time.
> talk griff fire.door | Ask Griff to come in
griff: Me? In there? I have not been in there since the pot.
griff: I brought it with me. The Ladle. She has won it, but she forgot to take it, she went off home with the towel. I polished it. I thought that I would leave it on the step and run.
griff: She cannot taste, can she? I saw it. I saw it when she tried mine. She looked at my hand. She told me that it was good, by my HAND.
griff: And it was good. That is the thing. She was right.
> hand fire.kitchen mags hand=steady size=16 | Make the last sauce, with her hand on yours
~mags: I am not going to help. I am only going to hold on.
~mags: Listen to it. There. You can hear it thicken. It goes from talking to thinking.
> go fire.kitchen | Carry it to the table
you: Nine chairs, and a tenth, and one for Griff on a bucket. She has sat down. I do not think that any of them had ever seen her sit. They did not know where to look.
you: She picked up her fork. She looked round at all of them, one after the other, at their hands. And every one of them was holding it low down.
> talk mags fire.kitchen paper=cookbook | She has put her fork down, and is looking out of the window
mags: Twenty-six years. And it is warm. I have never had it warm.
mags: They have all made me offers. June wants to be my tongue. That Dunn says that there is a counter free in the market, up in the gallery, eleven stools. And Ruben, who cannot boil an egg, says, 'Write it down for us, Mags, so that we can go wrong by ourselves.'
mags: You found the card. You have had more spoons of mine than anybody who does not own a helmet. What does it need?
? cook.stay | It needs somebody to ask. You have the hands, and June has the tongue.
june: ME?
mags: 'You with the feet.' Come here. What is that? What is in that?
june: Salt. And there is something that is... it wants a bit of a... it wants lemon?
mags: LEMON? In my mother's...
mags: Go and get a lemon.
? cook.stall | It needs people who can stay to the end of it.
mags: Eleven stools. And no bell.
mags: I would see the bottom of the plates. I have never seen anybody get to the ship.
ruben: We shall come on Sundays. All of us. We shall sit on them until we have to be cut off.
? cook.book | It needs to be written down, and then you need to sit in that chair, and be brought things.
mags: Be brought things! By HIM?
ruben: I have been practising. I can do toast. I can do both sides of it.
mags: Number one. Count them. Write that down. Then count them again when they come back. That is really all there is, the rest is onions.
> wait fire.door june hours=20-23 | Stand at the open door with June for a while
~june: It has not gone. All evening! It is never this quiet. I keep listening to it not ringing.
~june: I ate the whole thing. All five. I got to the ship on every single plate. There is a different one on Hal's, it has got a flag!
june: Do you want to know what I put in it? At the end, when nobody was looking? I had a little bottle. I went down to the river steps. It was only one drop. It is not to eat.
june: It is so that they find their way.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
