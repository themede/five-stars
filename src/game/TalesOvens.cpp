// TalesOvens.cpp - Two Ovens: Uncle Peppe's, and Sal & Nina's, who have not spoken to
// him for nine years, and shout at him on Sundays. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleOvens(int& n) {
    static const char* const text[] = {
R"T(
@tale ovens | Two Ovens | oven | There are two pizza ovens from one family in this city, as far apart as the avenues allow. Somebody has broken into one of them, and has taken nothing but a jar.
@cast nina | Nina Castellano | half of Sal & Nina | 81 | 0.98 0.72 0.54 | cook | Thirty-four, quick hands, a short fuse and a long memory. Throws the dough higher when she is thinking.
@cast sal | Sal Castellano | the other half | 100 | 0.84 0.80 0.60 | counter | Her brother. Runs the till, the telephone and the peace. Would like once in his life to eat a slice sitting down.
@cast peppe | Uncle Peppe | of Uncle Peppe Pizza | 102 | 0.92 0.62 0.46 | cook | Sixty-eight, a moustache with its own opinions. Is not on speaking terms with anybody whom he loves.
@cast rocco | Rocco | delivers, for both of them | 104 | 0.66 0.88 0.74 | bags | Nineteen, one bicycle, two hats. Neither of them knows about the other hat.
@cast lena | Aunt Lena | lights a candle | 83 | 0.88 0.76 0.90 | bags | Peppe's sister, and everybody's aunt. Knows how it began, and has been waiting for nine years to be asked.
@cast stone | Mr Garland | of Old Stone Pizza | 106 | 0.74 0.76 0.80 | on hips | Has eleven shops with a stone in the name, and has never touched an oven. Smells opportunity, and nothing else.
@later nina ovens.nina | Has her name over a door of her own. It says only 'Nina'. The line goes round the corner, and Peppe stands in it.
@later nina ovens.one | Has the left oven. He has the right one. They have a line on the floor between them, in flour, and it is swept up every night.
@later peppe ovens.truce | Shuts on Mondays, now, and eats at Sal and Nina's. Sends back the crust, with remarks.
@page mother | The Mother | A jar of sour dough, a hundred and one years old. It came over in a hat box, wrapped in a petticoat. It has to be fed every morning, at five. All the dough in both shops has come out of it.
@page quarrel | Nine years | One Sunday Nina put basil on after the oven, and not before. Peppe took his coat. That is what they say. It is a great deal of quarrel for so little basil.
@page rocco | Two hats | Rocco takes out pizzas for both. He changes his hat on the corner of 24th Street. He knows that they both ask him, every single evening, how it was over there.
@page recipe | It was the same | We had four people try them with their eyes shut. All of them said that one was better. All of them pointed at a different one. It was the same dough, and the same hand.
@page lena | What the basil was about | Their father's oven went to Peppe. It ought to have been half and half. He never said a word about it. He was so ashamed that he had to find something to be angry about, and there was a leaf.
@paper note letter oven | I HAVE GOT THE OLD LADY | She is well. / She has been fed. / If you want to see her again then you will have to come yourselves, BOTH of you, and ask nicely. | No signature, but there is flour on it
@paper menu poster oven | UNCLE PEPPE | PIZZA. / With tomato. With cheese. With both. / No pineapple. Do not ask. / No basil after the oven. / THIS MEANS YOU, NINA. | Established before you were born
@paper photo photo oven | Opening day | Two small children on an upturned crate in front of an oven. A man with a black moustache is holding up a disc of dough so high that it is out of the picture. All three of them are looking up. | The Mother, bottom left, in a jar
@paper sign poster oven | OLD STONE PIZZA | SOON HERE / AND HERE / AND OVER THERE / Now with that 'family' feeling | A division of Garland Holdings
@msg sal jar | She has not thrown anything since you were here. Not even dough. I am worried. Sal
@msg rocco taste | he asked me what she said and she asked me what he said. i said NICE THINGS. i made them up. it was easy. rocco
@msg lena lena | I have lit two candles, one for each. They are leaning towards each other. It is the draught, but still. L.
@msg peppe ovens.truce | Tell her that the crust was acceptable. Do not tell her that I said so. Tell her that somebody said so. P.
@msg nina ovens.one | He has moved the flour line four centimetres to the left while I was at the bank. I am so happy. N.
@msg nina ovens.nina | I burnt the first one. He was outside with his nose on the glass. He held up nine fingers. NINE. Out of ten!! N.
@trace jar | poster | c.eighth.21 | 0-24 | LOST: ONE JAR, GREY, ALIVE. Answers to 'Mother'. Do not put a lid on it.
@trace ovens.one | peppe | pizza.peppe | 11-22 | You see that? She puts it on afterwards. I have turned my back. I see nothing. | It is not bad, the basil. I did not say that. Who said that?
@trace ovens.truce | plaque | pizza.sal | 0-24 | On the last table a small brass plate: RESERVED ON MONDAYS FOR A DIFFICULT OLD MAN.
@trace ovens.nina | board | c.third.22 | 0-24 | A slate: NINA. Eleven to eleven. The basil goes on when I say so.
@trace taste | rocco | corner.fifth | 17-23 | I only need the one hat now. I do not know what to do with my hands on the corner. | She gives me a slice for him and he gives me a slice for her. I have put on nine pounds.
@end ovens.one | Two Ovens, One Roof | They have knocked through nothing, because there was nothing to knock through, only a street. They shut both and opened one. There are two ovens in it, and a line of flour, and the noise is terrible. People come from other boroughs to be shouted past.
@end ovens.truce | Mondays | There are still two shops. But he is closed on Mondays, and she keeps a table. He says that it is to see what the competition is up to. He has been seen to wipe his plate.
@end ovens.nina | Nina | She has got a door of her own, and an oven that nobody ever left to her. She took nothing from them but a cup of the Mother. At five in the morning three people get up now in three kitchens, and feed the same old lady.
)T",
R"T(
@mission jar | The Old Lady Is Missing | nina pizza.sal | 0-24 | 50 |
= Somebody has broken into Sal & Nina's during the night, and stolen a jar of old dough. The till was open, and full.
+ The Mother is a hundred and one years old, and lives in a jar. There is no pizza without her, on either side of town.
> talk nina pizza.sal page=mother | Ask why they are closed
nina: CLOSED! It says CLOSED! Can you READ?
sal: She does not mean you. Nina, this is a customer.
nina: Then he can customer somewhere else! No! Wait! You, did you see anybody? Last night? With a jar?
you: What kind of a jar?
nina: About so high. Grey. Breathing.
sal: It is the Mother. The dough. It is what makes the other dough. Our great-grandmother brought her over in a hat box, she is a hundred and one. She is older than the building. One takes a bit off her every morning, and feeds her, and she grows again. Without her we have got flour and water and a hot room.
nina: They left the TILL! Four hundred dollars! They left that and they took my MOTHER! That was not a thief! That was a RELATION!
sal: Nina.
nina: Nine years he has been waiting to do that! With his moustache! He has the other half of her! He has let his half die, that is what it is! He forgot to feed her, and he came here at night, like a CAT!
sal: She means our Uncle Peppe. He has a place, over on First Avenue. We do not say his name in here. We say 'over there'.
nina: She has to be fed by FIVE! If she is not fed she goes sour, and then she goes flat, and then she just looks at you!
? jar.calm | When did you see her last?
nina: At midnight. I said good night to her.
sal: She does say good night to it.
nina: And the lid was on loosely, with a cloth, because she likes to hear the street.
? jar.uncle | Has anybody asked your uncle?
nina: ASKED him? I have not spoken to him since the basil!
sal: That was nine years ago.
nina: It was a SUNDAY!
> round blind | The thief left a trail of flour. Find out where it goes
& cafe.crane | ask whether anybody went by at night with a jar | He stopped for something hot, just down the avenue. Somebody there sings to the coffee
you: 'There was a boy,' says the singer. 'He put a jar on the counter, and asked if it could have a little warm water with sugar. I said, the jar? He said that she was a hundred and one.'
& c.eighth.21 | look at the bicycle marks on the pavement | One wheel, and flour. It goes over to the next avenue, and round the corner of 21st Street
you: A tyre mark in the flour, and next to it a small round patch, where something was put down. He has changed hands. It must have been heavy. Next to it there is a paper hat. It says 'Sal & Nina'.
& c.rank | ask the cab drivers | Then right across town. Cab drivers see everything, and like to be asked
you: 'Bicycle, no lights, jar in the basket, with a scarf on. The JAR had the scarf on. He was singing to it.' He went off to the east, they say, and he was wearing another hat.
> talk rocco market.coffee paper=note | There is a young man with a bicycle at the coffee stall in the market. He has flour on his ear
rocco: I did not steal her! I took her for a walk!
you: You left a note.
rocco: It was a good note! I practised it! I wrote 'she is well', so that they should not worry!
rocco: I ride for them. And I ride for him. They do not know it. I have got two hats. And every single night she says to me, 'So? What is he doing over there?' And he says, 'So? What is she doing over there?' And I say, 'She is fine.' 'He is fine.' And they both go like that, 'Hm,' and turn round, and hit the dough.
rocco: For two YEARS I have been doing this! I am nineteen! I thought, if they both had to come and get her. In one place. Then they would have to stand next to each other.
rocco: Only, now I have got her at home, and she is GROWING. She has come over the edge. She has got my alarm clock.
? jar.keep | Keep her for two days. Feed her at five. I shall see what I can do.
rocco: At FIVE? In the MORNING?
rocco: What does she eat?
? jar.back | Take her back tonight. We will find another way.
rocco: I will put her on the step. I will ring, and run. You will not tell them that it was me? She throws things. She has got a very good arm.
)T",
R"T(
@mission peppe | Over There | sal pizza.sal | 0-24 | 60 | jar
= Sal would like to know how their uncle is. Nobody is to say that it was he who asked.
+ Uncle Peppe has still got the chairs from the old shop, and two of them are very small.
> talk sal pizza.sal | Sal has come out from behind the till
sal: Shh. She is in the back, she is explaining something to the mozzarella.
sal: You are going about, are you not? You get around. If you should be over there. On First. I do not need to know anything. I would only like to know if he is thin.
sal: He taught us. Both of us. On two crates. She used to stand on hers and throw it up, and he would shout 'HIGHER!' She is still doing that. She does not notice. When she is unhappy they hit the ceiling. We have had to repaint.
sal: I am the one who writes the birthday card. Every year. I put it in the drawer. There are nine of them now.
> talk peppe pizza.peppe paper=menu | Go and order something from Uncle Peppe
peppe: What do you want?
you: What have you got?
peppe: It is on the wall! Tomato! Cheese! Both!
you: What would you recommend?
peppe: Both. But not in that voice.
peppe: Sit down there. Not on that. That is for children. I have not got any children. It is there because I have not thrown it out.
~peppe: Do not talk to me while it is in the oven. Ninety seconds. A person can be quiet for ninety seconds!
> hand pizza.peppe peppe hand=needle times=5 | Turn it for him, each time that he says so. He has hurt his wrist
~peppe: Now! A quarter turn! Now! What are you doing, are you stirring it? NOW!
peppe: Hm. You have burnt it a little there. That is not a mistake. That is where the taste is.
> talk peppe pizza.peppe | Eat, and say something
peppe: Well?
? peppe.good | It is the best that I have ever had.
peppe: Of course it is. And have you ever been to that other place? Over there? With the girl?
you: Once.
peppe: And you say this is better? Or do you say that to everybody? What does she do with the crust? Is it still a bit... does it sing? When you break it?
? peppe.basil | It could do with a leaf of basil. At the end.
peppe: WHAT did you say?
peppe: Afterwards? You want to put a leaf on it AFTERWARDS? So that it lies there, all green, and says, look at me, I have not suffered?
peppe: Who sent you? That is what SHE says. She said that to me in my own kitchen, when she was twenty-five. She said, 'Uncle, it is fresher.' FRESHER!
peppe: Is she eating? She does not eat when she is busy. One has to put it into her hand.
peppe: I have not asked you that. I was asking about the weather.
peppe: Take this. It is a slice. It is for your way home. If you should happen to go by over there with it, and it should happen to be still warm, that would be nothing to do with me.
> carry pizza.sal slack=2.4 thing=a_slice,_still_warm shape=pizza | Carry the slice right across town before it is cold
~rocco: You are doing my JOB! Do you know how strange it is to see that?
> talk nina pizza.sal | It so happens that it is still warm
nina: What is that?
you: A slice.
nina: Whose is it? I can see whose it is. Look at that edge. He still folds it under with his thumb. Nobody does that any more, it takes too long.
nina: I am not going to eat that.
nina: It is a bit burnt there. He has done that on purpose, that is where the...
sal: That is where the taste is.
nina: Do not tell me what it is! I am not eating it! I am only looking to see how he does it!
nina: He is thin, is he not? You can taste it. That is how somebody cooks who has nobody to shout at.
)T",
R"T(
@mission taste | With Your Eyes Shut | rocco c.third.29 | 0-24 | 70 |
= Rocco has a new plan. It takes two pizzas, four honest people, and a bicycle that has not got any brakes.
+ Four people tried both with their eyes shut. All four were certain. There were two votes for each.
> talk rocco c.third.29 page=rocco | Rocco has on both of his hats at once
rocco: Listen! I have it! They both say that theirs is better! So we find out! We do a test! With people who do not know which is which!
you: And then?
rocco: And then one of them is better! And then... no. That is not good. Then the other one never speaks again.
rocco: But what if it is NOT better? What if they are the same? I have eaten four thousand slices, and I cannot tell! I thought that it was because of my cold!
rocco: You have to be quick. It is no good cold, he says so, and so does she, they say it in the same WORDS. I shall fetch his, you fetch hers, and we meet at the first one. You do the talking. When I talk, people check their pockets.
> buy shop=2 item=4 thing=a_whole_pie pizza.sal purse=30 | Buy a whole pie at a pizza counter
~nina: Who is that for? Is it for somebody nice? Then wait. That one is not round enough.
> round slack=1.7 | Take them to four people who cannot be bribed. Their eyes have to be shut
& c.madison.13 | ask the piano mover
you: 'That one,' he said. 'That one has been made by someone who is angry.' And the other? 'That one, too. But he is angry more slowly.' He took the second one. One vote for Peppe.
& bake.flour | ask the baker
you: He did not even eat it. He knocked on it, and held it up to his ear. 'It is the same dough,' he said. 'I would swear to it. But this one has been thrown higher.' One vote for Nina.
& baths.desk | ask at the public baths
you: She ate both of them, and then she began to cry. She said that it was the steam. She said that the one on the left had tasted of being called in for supper. One for Peppe.
& church.door | ask the verger
you: 'I am not permitted to have a favourite,' he said. He had one, though. He had it again, to make sure. One for Nina. That is two and two.
> talk rocco market.coffee page=recipe | Count the votes with Rocco
rocco: Two and TWO?
you: The baker says that it is the same dough.
rocco: It IS the same dough! It is the same old lady! It is the same HANDS, even, he taught her, she only has them on the other way round!
rocco: So who is wrong? If nobody is wrong, then what are they so angry about? It cannot be the basil. Nobody is angry about basil for nine years. I looked it up. It is a kind of mint!
? taste.tell | We should tell them. Both of them. Tonight.
rocco: They would say that the verger was drunk.
? taste.ask | There must be somebody who was there, on that Sunday.
rocco: Aunt Lena was. She is always there. She was sitting in the corner with a plate on her knees. She never says anything, she only goes...
rocco: She goes like that, with her eyebrows. For nine YEARS she has been going like that. And I never asked her!
rocco: And there is something else. I did not want to say it. There is a man. He has been to see her, and he has been to see him. He has got a very nice coat. He said to each of them that the other one had already signed.
)T",
R"T(
@mission school | The Same Table | rocco school.lunch | 0-24 | 80 |
= Public School 117 has ordered pizza, and to be on the safe side it has ordered it twice. Rocco was at both of the telephones.
+ There were twenty from Nina and twenty from Peppe in one lunch room. Two hundred children sorted it out in four minutes, by a method of their own.
+[school.names] We put both of the names on the wall, next to each other. They had not been on one wall for nine years.
+[school.plain] We turned the boxes over, so that there were no names. It was only pizza, as it used to be.
> talk rocco school.lunch | Rocco is standing on a very small chair
rocco: I have done something. I have not done it yet. But it is on its way.
rocco: They want forty. It is the school's birthday. And the lady looked in the book, and there were two of us, so she rang up both, to be safe. Twenty and twenty! And I was THERE! I took the one, and I got on the bicycle, and I took the other one!
rocco: And they are all going to be HERE! On the one TABLE! His and hers! And there are two hundred of them, and they TALK! They have got brothers, they have got aunts!
rocco: And my bicycle takes six.
> talk nina pizza.sal | Fetch the first twenty
nina: Twenty, for children! Do you know what that is? They do not lie. A grown person eats, and says 'delicious', and thinks about his car. A child puts it DOWN.
nina: I have made them a little smaller. And quite round. I was up at four. You need not tell Sal that I was up at four.
sal: She was up at three.
nina: Keep them flat! If they slide, it is soup!
> carry drive school.lunch slack=2.4 thing=twenty_from_Nina shape=pizza | Drive Nina's twenty to the school, flat, and while they are hot
~nina: Was that a corner? I FELT that!
> call peppe | Your telephone is ringing. It is Peppe, about the other twenty
peppe: Is that the quiet one? Listen. Twenty, for children. I have not cooked for children for a good while. The last time, there were only the two of them. They used to sit on crates.
peppe: What do they like? Now? Do they eat the edge? The small one never ate the edge. I used to eat it for her, so that her mother should not see.
you: Put on what you used to put on.
peppe: Then it is going to have a face. You are not to laugh. Two olives, and a bit of pepper. It is a FACE. It is for CHILDREN.
> talk rocco school.lunch | Rocco has brought the rest, and is out of breath
rocco: Six, and six, and six, and then two on my head.
rocco: Look at them! He has done FACES! They are all smiling. No, that one there has had some bad news.
rocco: And hers are as round as a plate! Anybody can see that there are two sorts! What do we SAY?
? school.names | Put up both of the names. Next to each other.
rocco: On the WALL? 'Nina', and then 'Peppe'?
rocco: I was ten when I last saw that. It was over a door.
? school.plain | Turn the boxes over. No names.
rocco: Only pizza?
rocco: Only pizza. Like when there was just the one.
> round slack=1.9 | Some of them have not come down. Take each of them a slice, before it is cold
& school.class | the one who has been kept in
you: He is writing out 'I must not bark', a hundred times. He took the slice in his left hand, and went on with the right. 'Mine has got a face,' he said. 'It looks like Miss Bell.'
& school.gym | the one at the top of the rope
you: She would not come down, so it went up to her, on a string. After a while the string came down again. There was a note on it. It said, 'More.'
& school.beans | the one with the beans
you: He has taken off the olives, and planted them. He says that one has to try.
& school.music | the one with the triangle
you: 'I cannot stop now,' he said. 'I have eleven bars' rest, and then it is me.' He ate for eleven bars. He came in a little late, with his mouth full, and it was very good.
> talk rocco school.lunch | Rocco has been counting something
rocco: I have counted the edges! I have a system! There ARE none! Not his, and not hers!
rocco: And I asked them which was the best. And they said, 'The round ones are for eating, and the ones with faces are for swapping.' And then they swapped them. There is nobody in there who has not had both!
> call nina | Ring Nina. She will be standing next to it
nina: Did they put it down?
you: Nobody put it down.
nina: Was there something else on the table? I have a feeling that there was something else on the table.
you: There were some with faces.
nina: Two olives, and a bit of pepper.
nina: He did that when I had a tooth out. The mouth was always crooked. He said that it had been to the dentist too.
nina: I do not want to hear any more about it. Did they eat the edges?
you: All of them.
nina: That is because it rises for two days. That is me. That is not him.
nina: It is a bit him.
> talk peppe pizza.peppe | Peppe is wiping a table that is clean
peppe: Well? Was anybody ill?
you: They swapped them.
peppe: For WHAT?
you: For hers.
peppe: Were they round? Hers? She never could do a round one. She was only so high. She threw it up, and it came down like a map of somewhere.
peppe: I have still got one of those. No. I have not. Forget that I said it. It is as hard as a roof, and it is behind the flour.
peppe: So. Children. They will eat anything. You can go home.
peppe: The edges as well?
)T",
R"T(
@mission lena | What the Basil Was About | sal market.eggs | 0-24 | 70 |
= Aunt Lena lights a candle at St Aldric's every day at the same time. In nine years nobody has asked her what for.
+ The oven had been their father's. It ought to have been shared. Peppe had kept it, and had never known how to say so.
> talk sal market.eggs | Sal has brought his nine cards
sal: She is over at St Aldric's. I cannot ask her. I have tried. I say, 'Aunt Lena,' and she does that with her eyebrows, and I am seven again, and have broken something.
sal: A man was here, with a coat. Garland. He wants to buy us. He says that Peppe has signed already. I do not believe it. But I saw Nina's face. She went quite white, and she said, 'He would not. Would he?' And then she threw one, and it stayed up there.
> talk lena church.sea page=quarrel | Sit down next to Aunt Lena
lena: Shh. I am on the second one. This is Peppe's. It smokes. It has always smoked.
you: And that one there?
lena: That is hers. Look at it. It is burning at twice the speed.
lena: You are the one who has been carrying slices about. I have heard. You have a very quiet way of walking. You had better ask me, then. I am eighty, I cannot wait for the family for ever.
you: What was the basil about?
lena: THERE. Was that so hard?
lena: It was not about any basil. When our father died, there was the oven, and there was me, and Peppe, and our brother Vito. Vito was the father of those two. And the paper said, the oven to Peppe and to Vito, half and half. And then Vito died, and he was so young, and there were two children on two crates.
lena: And Peppe did not say anything. He should have said, 'Half of this is yours.' He meant to. He was going to do it when they were bigger. And then they were bigger. And he was ashamed that he had not. And each year it was harder to say. You know how that is, with a thing in a cupboard.
lena: And then that Sunday, the girl puts a leaf on a pizza, and she says, just for fun, 'It is my oven too, Uncle.' She did not know! It was a joke! And he went as white as that wall, and he took off his apron, and he shouted for an hour. About a LEAF.
? lena.tell | Would you tell them that?
lena: I? I am an old woman with a candle.
lena: No. HE has to tell them. If I tell it, then he will have been caught. If he tells it, then he has given them something.
? lena.why | Why did you never say?
lena: Nobody asked me. They asked me if I was warm enough. For nine years they have been asking if I was warm enough.
> follow stone corner.fifth from=church.door | There is a man in a very good coat on the church steps. See where he goes
you: He rang twice. To each of them he said the same thing: 'Your niece has signed.' 'Your uncle has signed.' He has a pen that he clicks in between.
> talk stone corner.fifth paper=sign | He has turned round, and is smiling
stone: You are fond of pizza, I hear.
you: You told each of them that the other had signed.
stone: Did I? It will be true in a moment. That is how one does it. It is called momentum.
stone: I have eleven shops. They have got a stone in the name. Do you know what I have not got? That. I have had it tasted, I have had it in a laboratory. 'Notes of family,' it says. What is that? Where does one buy it? I shall buy both of them, and shut them, and put the jar in a glass case by the till.
? stone.jar | You do not even know what the jar is for.
stone: It is a pot of old dough. One could make another.
you: It takes a hundred and one years.
stone: Then one buys it. That is what money is, my friend. It is other people's hundred and one years.
? stone.eat | Have you ever eaten one? Hot? Standing up?
stone: I have a stomach. I have it done by a man in a white coat, he writes me a report.
stone: Is it good?
you: One of them cried.
stone: Did they? How odd. I should have liked to... no. I will be at Sal and Nina's tomorrow at six, with the paper. It is only business. Good day.
)T",
R"T(
@mission six | Six O'Clock | rocco market.cheese | 0-24 | 80 |
= Garland comes at six with his paper. Aunt Lena has said that Peppe must be there, and that he must have walked there by himself.
+ He crossed the town on foot for the first time in nine years, with an oven peel over his shoulder, in case.
+[six.fire] I told Nina and Peppe that the other one's oven was on fire. It was a wicked lie, and they both ran.
> talk rocco market.cheese | Rocco has got a jar under his coat
rocco: I have her with me. I have fed her! At five! On two different mornings! I have never SEEN five!
rocco: It is at six. He is coming with the paper. She will sign it. I know her. She thinks that Uncle Peppe has done it, and she is so hurt that she would sign anything, just to have something to throw afterwards.
rocco: You have to get HIM over there. He will not come for me. He says that I ride like a letter.
> talk peppe pizza.peppe | Peppe has his back to the door
peppe: We are closed.
peppe: She has signed. Has she not? He was here, the one with the coat. He said, 'Your niece was very reasonable.' REASONABLE! Nina! She has never been reasonable in her life! What have they done to her?
you: She has not signed. She thinks that you have.
peppe: I? To HIM? He has never been BURNT! Look at his hands!
? six.oven | It is her oven too, Peppe. Half of it. You could go and tell her that.
peppe: Who told you?
peppe: Lena. With her eyebrows.
peppe: You do not know what it is like. I had it on my tongue, every Sunday. I would look at them, on those crates, and I would think, now. And then the bell went. It is only four words. I have thrown a hundred thousand pizzas, and I could not get four words off the peel.
? six.fire | You ought to come quickly. Her oven is on fire.
peppe: WHAT?
peppe: Of course it is on fire! It is an OVEN! What do you mean, it is... where is my coat? Where are my SHOES? Get out of the way! Has she got a bucket? She never has a BUCKET!
> reach pizza.sal slack=1.8 | Get to Sal & Nina's before six
~peppe: I am coming! I am behind you! Do not wait for me! What are you waiting for? RUN!
~sal: He is here. The coat. He has got a pen with him. She has asked him where she has to sign. She is quite calm. Hurry, she is quite CALM!
> calm nina pizza.sal with=peppe | He is standing in the door, with an oven peel, and cannot get his breath
! nina: YOU! What are you doing here? Have you come to watch? You SIGNED!
* He has not signed anything, Nina. Neither of you has. Ask the man with the pen.
stone: It is a manner of... one says these things. It is momentum.
nina: He never signed? You never SIGNED?
. Your uncle has walked all the way.
nina: He WALKED? With his knee? Who let him walk?
x Do not shout at an old man.
peppe: Who is an OLD MAN?
! peppe: I came because... it is not on fire! You said that it was... why is there nobody... who puts the flour THERE? By the door? In the DAMP?
* You had something that you wanted to tell her. It is four words.
peppe: It is... Nina... it is half... it is a very nice shop.
sal: That is five words.
. It is a very good place for flour.
peppe: It is a TERRIBLE place for flour!
x She can put her flour where she likes.
nina: THANK you! For nine years I have been putting it there, so that somebody would come in and tell me not to!
! nina: Nine YEARS! For a LEAF! You took your coat, and you never even took your HAT! I have still got your HAT!
* It was not the leaf, Nina. You made a joke that day. Do you remember what you said?
nina: I said... I do not know. I said, it is fresher. I said, it is my oven too, Uncle.
nina: It was a JOKE.
peppe: It was not a joke.
. Then he can have it back now.
peppe: You kept my hat?
nina: It is on the nail! It has been on the NAIL!
x It is ridiculous to be angry for so long.
nina: It is not RIDICULOUS! It is a FAMILY!
! peppe: Your father had the half of it. It was written down. I never told you. You were eight, and then you were twenty-five. And you stood there with that leaf, and you KNEW. It is half yours. It was always half yours.
* (Give Sal a push.)
sal: I have got nine cards here. They are for your birthday. I never sent them. I suppose that we all had something in a drawer.
peppe: Nine?
. That is a matter for a lawyer.
nina: If you bring a lawyer in here I shall put HIM in the oven.
x You have robbed them, then.
peppe: Yes.
nina: He has NOT! He put me on a CRATE! He taught me EVERYTHING! Who asked YOU?
stone: Does this mean that nobody is signing?
)T",
R"T(
@mission supper | Before or After | nina pizza.sal | 0-24 | 120 | six
= On Sunday everybody comes to supper. There are two ovens, one jar, and a question that somebody has to answer.
+ They had a line of forty people that night, and did not take a cent. Sal ate a slice sitting down. There is a photograph of it.
> talk nina pizza.sal paper=photo page=lena | Nina has two aprons in her hand
nina: Look what was in his pocket. That is us. That is me, on the left, with the ear. You cannot see it, it is out of the picture. It went up so HIGH.
nina: He is coming at seven. With his own flour. He does not trust mine. I have told Rocco that I know about the hats. I have known since the first week! Who did he think was putting two slices in the box?
nina: And now everybody wants to know what will happen. Sal wants to know, he has bought a new till roll. I do not know! I was so good at being angry! I had it all arranged!
nina: Help me first. There are going to be forty people. She has come up beautifully. Smell that. A hundred and one!
> hand pizza.sal nina hand=echo times=3 | Throw the dough with them. Up, turn, catch: do as they do
~peppe: HIGHER!
~nina: I AM throwing it higher!
~peppe: Not you! THEM! Look at that! They throw like a person putting on a hat!
nina: Do you hear that? He is SHOUTING at people. In my shop. I could kiss him.
> hand pizza.sal peppe hand=steady size=18 | Keep the fire where he wants it
~peppe: A fire is like a child. If you look at it all the time it does nothing, and if you turn your back it eats the curtains.
~lena: I am quite warm enough, thank you.
> carry fire.door slack=2.6 thing=six_pizzas_for_Engine_41 shape=pizza | Six of them for the fire house. Aunt Lena has promised it to somebody up there
~rocco: Lean into the corners! Not you! The PIZZAS!
> go pizza.sal | Go back for your own
you: There is a queue out of the door. It has got people in it from both sides of town, and they are arguing about which side.
> talk peppe pizza.sal | Peppe is standing between the two of them with a leaf in his hand
peppe: Before or after. I have been standing here for ten minutes. She says that I may choose. SHE says that I may choose! It is a trap!
nina: It is not a trap! It is a LEAF!
sal: That is not what she means. She means the shops. I have done the sums. We could do it in one place, with both ovens. We would save the half of the rent, and I would go deaf.
nina: Or I do it by myself. I have never made one that he did not teach me. I do not know what it would be like.
peppe: And if we just leave it as it is? With a visit? On Mondays? I like my shop. It is very quiet.
peppe: It is much TOO quiet. You say. You have eaten at both of them. What do you say?
? ovens.one | One roof, two ovens, and a line on the floor. Nobody over the line.
nina: He will be over it by Tuesday.
peppe: I shall be over it by TONIGHT! That flour is in the DAMP!
? ovens.truce | Two shops, and a table that is kept free on Mondays.
sal: A table. By the window. He could see how it is done.
peppe: How it is DONE? I shall bring my own chair!
? ovens.nina | A place of Nina's own. With her own oven, and her own mistakes.
nina: Mine?
peppe: She would be on her own. At five in the morning. In the dark. With nobody to tell her that it is wrong.
peppe: Good. That is good. That is what I had. It nearly killed me. It was wonderful.
> go pizza.sal paper=note | Read what has been pinned up beside the oven
you: It is the ransom note. 'Both of you, and ask nicely.' Somebody has had it framed. There is a thumb print on it, in flour, and another one next to it, and a third one, that is much too small to be from today.
> talk nina pizza.sal | Take what she is holding out to you
nina: That one is yours. I made it, and he burnt it. Just there.
you: Where the taste is.
nina: And the leaf. Well? Before, or after?
? leaf.before | Before.
peppe: HA!
nina: Get out of my shop. No. Sit down. Eat. Before! There is no accounting for people.
? leaf.after | After.
nina: HA!
peppe: They are young. They will learn. It is... give me that. Give me one with a leaf.
peppe: Hm.
peppe: It is FRESHER. All right? It is a little fresher. It was fresher nine years ago. Now can we EAT?
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
