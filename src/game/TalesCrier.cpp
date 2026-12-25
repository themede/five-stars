// TalesCrier.cpp - The Third Avenue Crier: a weekly of four pages, made behind the
// driers of a laundry, in the weeks before its last number. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleCrier(int& n) {
    static const char* const text[] = {
R"T(
@tale crier | The Third Avenue Crier | press | A newspaper of four pages comes out every Thursday from the back of a laundry. This Thursday the boy who takes it round has not turned up.
@cast sloane | Bertram Sloane | editor, the Third Avenue Crier | 36 | 0.86 0.80 0.66 | paper | Sixty-nine, two cardigans at once, ink to the elbow. Has edited the Crier for thirty-one years and has never found out how many readers it has, in case it is a number.
@cast nessa | Nessa Pryor | all of the reporters of the Crier | 37 | 0.66 0.90 0.86 | phone | Twenty-four. Writes the news, the sport, the recipes, and the letters to the editor in a slow week. Can sleep standing up, and has been seen to.
@cast thrale | Adelaide Thrale | owner of the Crier | 39 | 0.90 0.72 0.80 | bags | Inherited a newspaper and a parrot from her husband. The parrot died. Comes in on the first of the month, sits on the good chair, and is told that things are looking up.
@cast colin | Colin Prewitt | publisher of coupons | 38 | 0.74 0.76 0.86 | call | Began on the Crier as a boy, sharpening pencils. Now owns eleven free papers with nothing in them, and says so, as if it were a virtue.
@cast abel | Abel Tranter | reader, 24th Street | 40 | 0.80 0.86 0.72 | stand | Has bought two lines on page four every week for nineteen years. Brings the money himself, in an envelope, in his good coat.
@cast wendell | Wendell Oakes | printer | 42 | 0.84 0.70 0.52 | on hips | The last man on First Avenue with a press that has to be fed by hand. Deaf in the ear that is nearer to it. Shouts at people and whispers to the machine.
@cast hattie | Hattie Bloom | shop, and half of the letters page | 41 | 0.92 0.68 0.60 | arms folded | Writes in every week to complain about last week. Would not miss it for anything.
@cast law | Prewitt's lawyer | of Brisk and Brisk | 44 | 0.72 0.72 0.76 | arms folded | Is paid by the quarter of an hour, and walks accordingly.
@cast ferris | Ferris Toomey | deceased, according to the Crier | 122 | 0.74 0.86 0.90 | gaze | Has been dead for a good many years, and has found it restful. Fishes. Has never caught anything that he could not apologise to.
@later sloane crier.close | Keeps the last number in a frame, and has found a mistake in it. He was so pleased that he rang everybody up.
@later sloane crier.shops | Has eleven owners now, and says that it is like being edited by a street.
@later sloane crier.school | Stands at the back of Classroom 1 on Thursdays and says nothing at all, and one can see what it costs him.
@later colin colin.asked | Reads page four first. He always did.
@page crier | Four pages, every Thursday | The Crier has been going since 1884. It left Third Avenue when the rent went up, and has been behind a laundry ever since, where the pages dry faster and smell better.
@page ads | The kettle is on | Every week for nineteen years, two lines on page four: 'The kettle is on. A.' It is not a code. It is a man telling his wife that he is home. She used to read the small ads first.
@page whale | Not a Whale | The Crier's rule is on the wall over the driers, on the back of a shirt box: IF IT IS NOT SO, IT IS NOT SO. It has cost them about a reader a week since 1884.
@page colin | The boy with the pencils | Colin Prewitt had his first piece printed in the Crier when he was eleven. It was about a cat. He still has it with him, folded into eight. He wants the name of the paper, to put on coupons.
@page types | A tray of small e's | The type is older than the electric light. When the letter e ran out in 1931 they wrote the news without it for a week, and nobody complained but the bank.
@paper first news press | THE THIRD AVENUE CRIER | HYDRANT LEAKS / Nobody Hurt, One Dog Pleased / The hydrant at 22nd Street leaked on Tuesday. It was looked at. It was seen to. It leaks. / WEATHER: Look up. | Four pages, 25 cents. Every Thursday, or Friday.
@paper ads ledger press | PAGE FOUR, SMALL ADS | LOST. A sense of proportion, nr 14th St. / FOUND. One glove. Will the hand please apply. / FOR SALE. Trombone. Or will exchange for neighbours. / The kettle is on. A. / WANTED. Quiet room. Has own drum. | Two lines, one dollar. No poetry.
@paper toomey ledger press | NO. 5,611, PAGE FOUR | LOST, umbrella, brown, with teeth marks. / TOOMEY, F., suddenly, at home. A keen fisherman. He will be missed. / TO COOK LEEKS, first wash them. Then wash them again. | In pencil, in the margin: 'By whom?'
@paper well letter press | We regret | Mr F. Toomey, of whom we wrote in 1991 that he had died, has not. / He was in the bath. / He will be eighty on Friday, and will be at home, second floor, ring twice. / The Crier is sorry, and very glad. | No. 7,302. B.S.
@paper cat news press | A CAT, By Our Junior Correspondent | A cat got up on the laundry. It would not come down. / Men came with a ladder. / It came down by itself when they had gone. / I think that it only wanted to see. | C. Prewitt, aged 11
@paper last news press | THE THIRD AVENUE CRIER | GOOD NIGHT / This is the last one. / We were four pages for one hundred and forty years. We got the hydrant wrong once, and the moon once, and we said so. / The hydrant still leaks. Somebody ought to write to the paper. | No. 7,304. Free to anyone who asks.
@paper anew news press | THE THIRD AVENUE CRIER | STILL HERE / The reports of our end were in an early edition, and were a mistake, and we are sorry. / Somebody has asked what a newspaper is for. Letters, please, to the usual shirt box. | No. 7,304. 25 cents, as ever.
@msg nessa round | You did the whole round and nobody rang up. NOBODY RANG UP. He has been staring at the telephone all day with tears in his eyes. N.
@msg abel ads.answer | The answer came on Thursday. I have cut it out. I know quite well that you put it there. Please thank whoever chose the words. A. Tranter
@msg nessa whale | We sold nineteen more than last week. For NOT a whale!! He has had to sit down. N.
@msg colin colin.asked | I have found the pencil sharpener. I do not know why I am telling you. C.P.
@msg sloane crier.close | I woke at four on Thursday, out of habit, and there was nothing in the world that I had to spell. It was awful. Then I had an egg. It was a very good egg. B.S.
@msg nessa crier.shops | We have a fishmonger on the board. He wants to know why there is so little about fish. N.
@msg nessa crier.school | The sports page has been written by someone who is eight. It is the best sports page we have ever had. N.
@trace round | bundle | c.third.22 | 0-24 | A stack of Criers on a milk crate, and a tin with a slot in it. On the tin: 25 cents. If you have not got 25 cents, read it here and put it back tidily.
@trace crier.close | plaque | wash.round | 0-24 | On the wall, between Driers 6 and 7: THE THIRD AVENUE CRIER WAS MADE HERE. It was mostly right.
@trace crier.shops | board | wash.round | 0-24 | THE CRIER, owned by eleven shops, two cabmen and a nun. Editor's hours: always. Complaints to be made in person, so that we can see your face.
@trace crier.school | sloane | school.class | 9-16 | I am not here. I am a visitor. I am only looking at the wall. | That child there has just crossed out 'suddenly'. Without being told! I had to go and stand in the corridor.
@trace crier.shops | sloane | wash.round | 8-20 | Mind the pages, they are on the warm side. | Eleven owners! I had one, for thirty years, and she only wanted to know if things were looking up. These want to know which way is up.
@trace ads.answer | abel | park.pond | 14-18 | I read it out here, where it is quiet. Then I tell her the rest of the page. | She never cared for the trombone man. She said that he would come to no good, and look, he is still selling it.
@end crier.close | Number 7,304 | The Crier closed on a Thursday, on time for once, with all its debts paid and every name spelt right. Forty people came for the last copy. There were thirty-nine. They passed one round.
@end crier.shops | Eleven Owners | The Crier belongs to the street now, which is not at all a quiet arrangement. It comes out on Thursdays, or Fridays. The hydrant has been mended, and they are looking for something else.
@end crier.school | The Morning Edition | The press stands in the hall of Public School 117, and the news is written by people who are not yet tall enough to reach it. IF IT IS NOT SO, IT IS NOT SO, says the shirt box. The parrot would have been proud.
)T",
R"T(
@mission round | Seven Papers Before Eight | nessa wash.round | 0-24 | 40 |
= The boy who delivers the Crier has a cold. The Crier has a deadline. You have legs.
+ The Third Avenue Crier is made behind the driers of the Round & Round Laundry. It has more readers than the editor dares to know.
> talk nessa wash.round | Ask the woman asleep against Drier Six
nessa: I am awake. I am awake. Who died?
you: Nobody. I came about some shirts.
nessa: Shirts are in front. This is the press. That is Drier Six, this is the news desk, and the sock is not ours.
nessa: Wait. Have you got two legs? I mean, are you using them for anything?
you: What is it?
nessa: It is Thursday. It is the Third Avenue Crier, it has come out every Thursday since 1884, and Stanley, who takes it round, has got a cold. He is eleven. He sent a note. He spelt 'pneumonia' right, so I know that he copied it.
you: You are on Eighth Avenue.
nessa: We used to be on Third Avenue. Then we used to be able to afford it.
nessa: Seven papers. I would go myself, but I have to write the letters to the editor. Look, they are regulars. If they do not get it, they ring up, and he answers the telephone himself, and it takes him a week to get over it.
nessa: It has to be before they have all gone out. Bring me back anything that they say. Even if it is rude. Particularly if it is rude, we are four lines short.
> round slack=1.7 paper=first | Take the Crier round while it is still news
& gym.southpaw | push it under the bag
you: 'Under the bag,' says the note. The old man there reads the obituaries first. He says it is for the footwork.
& hair.aldo | put it on the first chair
you: Three men in the row, and none of them wants a haircut. They have come to argue about the hydrant.
& c.third.22 hattie | hand it over
hattie: You are not Stanley. Stanley is late, and rude. You are only late.
hattie: Hm. Page two, a comma. Page three, a scandal. A leak! They call that news! I shall write in. I shall write in directly. Have you a pencil?
& books.harrow | leave it on the counter
you: The bookseller took it and shelved it. Under fiction, then under history. In the end he put it in his coat.
& deli.three | give it to a brother
you: There are only two brothers in the shop. They each took one half of it, and are not speaking until page four.
& c.madison.13 | fold it over the railing
you: Third railing from the left. It has been folded over so often that the paint has gone. Somebody up there has a very good arm and a basket on a string.
& bar.brass | throw it over the bar
you: Caught without looking. 'He got the score wrong again,' said a voice. 'Tell him never to change.'
> talk sloane wash.round | Go back to the laundry
sloane: Who are you, and why has nobody telephoned?
you: I took the papers round.
sloane: All of them? To the people? The right way up?
nessa: Bertram, nobody has rung. It is ten past nine, and nobody has rung.
sloane: Is it broken? Pick it up. Is there a noise in it? There is a noise in it! Nessa! They are CONTENT!
sloane: Sit down. No, that chair is for Mrs Thrale. That one is for type. Sit on the shirts. Did anybody say anything? In particular? With words?
you: A lady at the corner of 22nd Street said that there was a scandal on page three.
sloane: Hattie Bloom. Thirty years she has written in. I once put a mistake in for her, at Christmas. A whole one, on the front.
? sloane.score | The bar says that you got the score wrong. And never to change.
sloane: I did. I did get it wrong! I shall put it right on Thursday, and get another one wrong, and I shall do that until I am carried out.
? sloane.good | The rest of them just started reading.
sloane: They just started reading.
sloane: Do you know, one never sees that. One sits here and thinks of them, all with a pin, looking for the mistake. And they just open it. As if it were a window.
nessa: He is going to be like this all day now. Come back tomorrow. I will find you something with a chair in it.
)T",
R"T(
@mission ads | The Kettle Is On | sloane wash.round | 0-24 | 50 |
= The same two lines have been on page four every week for nineteen years. The man who pays for them did not come on Monday.
+ Abel Tranter puts two lines in the paper every week, so that his wife will know that he is home. She has been dead for nineteen years.
+[ads.answer] There was one more small ad that Thursday, underneath his. 'Coming. Pour me one. E.'
+[ads.alone] We ran his two lines, as always, and left a little more white round them.
> talk sloane wash.round paper=ads | See what is troubling Mr Sloane
sloane: Read me that. Fourth one down.
you: 'The kettle is on. A.'
sloane: Every Monday, for nineteen years, a gentleman in a good coat puts a dollar on that table, in an envelope, and says: the same again, please. I have never asked. A newspaper man, and I never asked! Nessa thinks that he is a spy.
nessa: I think that he USED to be a spy.
sloane: On Monday he did not come. I ran it all the same. I did not like to look at the hole.
sloane: But I do not know his address. I do not know his name. I know the coat. And that it is somewhere where one buys brown envelopes, and somewhere with a clock, for he is never late, and that there was sawdust on his shoe.
nessa: I have been through nineteen years of envelopes. He uses the backs of things. There are three with something on them. I have written it all down, it is almost like being a reporter.
> round blind | Find the man with the good coat
& drugs.grand | ask about the coat | One envelope was from a chemist, and Grand
you: 'Tranter,' says the girl. 'One bottle of cough mixture, since March. He puts his hat on the counter as if it were asleep.' So now he has a name.
& market.cheese | ask for Mr Tranter | One had a wheel on it, and smelt of cheese
you: The sawdust! 'Two ounces of the blue on a Friday,' they say. 'He does not like it. He told us so. He says that it was always got in.'
& baths.desk | ask for Mr Tranter | One was a ticket for the baths, on the street where they are
you: 'Mr Tranter? Mondays at nine, eight lengths. He has not been in. He has a locker, and there are two towels in it. He only ever uses the one.'
you: The attendant has the address. It is this street, over the way, with a blue door. She has written it on a towel ticket.
> talk abel ward.a | A neighbour says that he was taken to Harbor Hill Hospital
abel: Have you come about the chest or about the feet?
you: I have come about page four, Mr Tranter.
abel: Oh. Oh dear. I owe the gentleman a dollar. I did try to get up on Monday, but they have taken my trousers. They do that. It is how they keep you.
you: Mr Sloane put it in all the same.
abel: Did he? Without the dollar?
abel: Then she had it. That is all right, then. I have been lying here for three nights thinking: she will open it at the small ads, and there will be nothing there, and she will think that I am out.
you: She?
abel: Enid. She always read it from the back. The small ads first. She used to do the voices. And I came home later than she did, and one day, for a joke, I put it in. 'The kettle is on.' So she read it out, and did my voice, and then she looked up.
abel: It will be nineteen years in March. I know that she has died, you know. I am not wandering. I was there. It is only that nobody ever told me to stop, and I did not like to be the one.
> choose ward.a page=ads | Think of something to say
abel: You are from the paper. Is it a foolish thing? You may say so. You see a great many small ads.
? ads.alone | It is the only true thing on the page. We will keep the space.
abel: The same again, then. Please. And there is the dollar, it is in the shoe. They did not think of the shoe.
? ads.answer | What would she have written back?
abel: Enid? She was not one for... oh, I know just what she would have put. 'Coming. Pour me one.' She never could stand tea before it had been poured.
abel: Good heavens. I have not heard that voice in nineteen years, and I have just done it myself.
> talk sloane wash.round | Tell Mr Sloane
sloane: Well? Is he a spy?
you: He is a widower.
sloane: Ah.
nessa: Oh, no. Oh, I made such a good file.
you: He tells her that he is home.
sloane: Every week. In my newspaper. Between the trombone and the glove.
sloane: Do you know what they say about us, those people with the coupons? That nobody reads page four. Nineteen years, there has been a reader on page four who...
sloane: No. I have got something in my eye. It is type. It gets everywhere.
sloane[ads.answer]: What is this? 'Coming. Pour me one. E.' Two lines. Who has paid for it?
you[ads.answer]: I have. Here is the dollar.
sloane[ads.answer]: IF IT IS NOT SO, IT IS NOT SO. That is our rule, it is on the shirt box. Hm. Nessa. Is it so?
nessa[ads.answer]: She would have said it, Bertram. He heard her say it.
sloane[ads.answer]: Then it is a quotation. We are allowed quotations.
sloane[ads.alone]: Then he shall have his two lines, and I shall take out the man with the drum, and give them some air. White is the most expensive thing one can print, you know. It is made entirely of what one did not say.
)T",
R"T(
@mission whale | Not a Whale | nessa wash.round | 0-24 | 60 |
= Six people have rung up about a whale off Pier 19. It would sell every copy. There is only one thing the matter with it.
+ It was grey, forty feet long, and blew. It was the upturned hull of a coal lighter with a pipe in it. The Crier said so, on page one.
+[whale.dull] The headline was mine: NOT A WHALE. The editor said that it was the purest thing he had ever set.
+[whale.odd] The headline was mine: SOMETHING ELSE SEEN IN RIVER. They are still writing in.
> talk nessa wash.round | See why Nessa is standing on a chair
nessa: A whale! We have got a whale! Six people have rung, and only two of them were Hattie Bloom!
sloane: It is not a whale.
nessa: You have not seen it!
sloane: I have not seen it, and it is not a whale. In thirty-one years I have been offered four whales, a mermaid, and the end of the world, twice. It was always a barrel. The end of the world was a gas main.
nessa: Colin Prewitt's people are putting it on the front of all eleven of theirs tomorrow. 'Whale of a Sale.' There is a coupon on it for frozen fish.
sloane: Then that is what theirs is for. Ours is for finding out. Would you go, my dear? You have the look of somebody who would notice whether a thing had fins.
nessa: It only comes up early, they say. At first light, at Pier 19, about fifty yards out. If you get a picture, we could be up all night! We could sell a HUNDRED!
> talk hattie corner.first | Ask Hattie Bloom what she saw
hattie: I know what I saw. It was as big as a tram, and as grey as my brother, and it looked at me.
you: What did it do?
hattie: It blew. Up in the air, whoosh, like that. And then it went 'clank'.
you: Clank?
hattie: I have put it all in my letter. I said, in my day the whales did not clank. I blame the harbour board.
> wait tour.pier hours=5-8 | Be at Pier 19 at first light
~you: Two anglers, a man with a flask, and a woman with a net on a pole that would do for a trout. Everybody is being very casual.
~you: Somebody has brought a hymn book.
you: There it is, and it is coming up. It is grey. It has something growing on it. It blows... and it goes 'clank'.
> photo tour.pier size=90 hours=5-19 | Take a picture of whatever it is
you: Got it. There are rivets on it. I have never heard of a whale with rivets. On the side of it one can read, upside down, 'HARRIGAN COAL, 3'.
you: The tide goes in at the one end, and out of the galley pipe at the other. Whoosh.
> talk colin tour.pier | A man in a very good raincoat would like a word
colin: You have a camera. I have a chequebook. I feel that we ought to be friends.
you: And you are?
colin: Colin Prewitt. Prewitt Papers. The Saver, the Super Saver, the Uptown Saver. You will have had them through the door. You will have put the cat's dinner on them, I do not mind, it counts as a reader.
colin: I should like that photograph not to have rivets in it.
you: But it has.
colin: So it has. And tomorrow a quarter of a million people are going to believe in a whale, and buy some fish. They will be happy. And one old man behind a laundry will tell four hundred people that it was a boat. Whom has he made happy?
? colin.asked | Did you ever work for him?
colin: Who told you that?
colin: I sharpened pencils. I was eleven. I had a piece in once... It was a long time ago. That is a very old-fashioned camera. Good morning.
? colin.no | It is not for sale.
colin: Everything is for sale, my friend. It is only that some of it is not yet on a coupon. Good morning.
> talk sloane wash.round page=whale | Bring the picture to the laundry
sloane: Rivets! Look at them, Nessa! What did I say? A barrel!
nessa: It is not a barrel, it is a boat.
sloane: It is a barrel with ambitions. Oh, that is a beautiful photograph. One can read the name. HARRIGAN COAL. She sank in the ice in 1961! We had it! Page three! I wrote it!
nessa: So we have not got a whale.
sloane: My dear girl, everybody has got a whale. Tomorrow we shall be the only paper in this city that has not got one. Do you not see? It is exclusive!
sloane: You took the picture. You had better have the headline. It is a tradition, I have just begun it.
? whale.dull | NOT A WHALE
sloane: Not a whale. Three words. Nothing one could take out.
sloane: I have waited thirty-one years for somebody to say that to me.
? whale.odd | SOMETHING ELSE SEEN IN RIVER
nessa: Something else! Oh, that is terrible. That is TERRIBLE. I would read that right to the end.
sloane: It is so, though. Is it not? It cannot be denied. It was something else. Set it, Nessa, before I think about it.
)T",
R"T(
@mission type | The Weight of the Alphabet | sloane wash.round | 0-24 | 80 |
= The printer on First Avenue has a last number to print, and no type to print it with, until somebody brings it. Gently.
+ Wendell Oakes prints the Crier on First Avenue with a press that has to be fed by hand. The Crier owes him for two years. He has never mentioned it to anyone but the press.
+[owe.tell] I told Sloane what the printer had said about the money. He sold his other cardigan.
+[owe.keep] I kept what the printer had said to myself, as he had asked.
> talk sloane wash.round page=types | Ask what is in the trays
sloane: Do not breathe on that! That is the lower case!
sloane: This is the type. All of it. It has been under Drier Four since the flood, and it has got to go over to Wendell, on First Avenue. He says that his own has worn down until the g's look like eights.
you: Is it heavy?
sloane: It is nine hundred pounds of alphabet. And every piece is in its place. If you brake hard, my dear, you will turn the whole of English literature into Welsh.
nessa: He means, drive gently.
sloane: In 1931 a boy dropped the e's. They had to write a week without. 'Fir at docks. No on hurt.'
> carry drive c.garage thing=nine_hundred_pounds_of_type shape=crate | Drive the type over to First Avenue, and gently
~nessa: He is standing in the street, looking after you. He has got his hand up. I do not think that he knows it is up.
~nessa: That was a pothole. I can hear it down the telephone. That was all the commas.
~nessa: Listen, while he cannot hear. Mrs Thrale is coming on the first. She has had a letter from Colin Prewitt. It was a very thick envelope. I held it up to the drier.
> talk wendell c.garage | Hand the type over to the printer
wendell: WHAT?
you: I have not said anything yet!
wendell: OTHER SIDE! THAT ONE IS FOR THE PRESS!
you: I have brought Mr Sloane's type!
wendell: Ah. That is better. There is no need to shout. Put it down there. Gently, she is asleep.
wendell: This is Beatrice. 1908. She has printed two wars, a hundred and four funerals, and every one of Bertram's mistakes. I tell him about them. He says, is it too late? I say, Bertram, she has eaten it.
wendell: She will not run by herself, though. My lad has gone to work for the coupons, they have a machine that you talk to. So somebody will have to feed the sheets, and I shall have to listen to her. Have you a steady hand?
> hand c.garage wendell hand=needle times=6 | Feed the sheets, one at each turn of the press
~wendell: Now! Now! Not now! NOW! Good. She likes you. She took a man's cuff off, in 1950, and she did not like him at all.
wendell: Look at that! Black as a boot, and as straight as a psalm. Four hundred. You could shave in the headline.
> talk wendell c.garage | Talk to him while the ink dries
wendell: I will tell you something, and you will keep it under your hat. He has not paid me for two years.
you: Mr Sloane?
wendell: Twenty-three months. He does not know. He thinks that she pays, Mrs Thrale, and she thinks that he does, and they are both of them so polite that neither has said a word about it. Every month I write out the bill. And then I look at Beatrice, and I put it in the drawer.
you: Why?
wendell: What else would she print? Coupons? She was made to say things. You would not ask an opera singer to announce the trains.
? owe.tell | He would want to know.
wendell: He would. He would sell his bed. That is what I am afraid of. Well, you must do as you think right. Say it to his good side.
? owe.keep | It stays under my hat.
wendell: That is a good hat. Keep it on.
> carry drive wash.round thing=four_hundred_Criers shape=bundle | Drive the four hundred papers back, flat
~you: They are still warm, and they smell of rain and boots.
> talk sloane wash.round | Hand them over
sloane: Look at the g's, Nessa! They look like g's!
sloane[owe.tell]: You have a face on. Is it the commas?
you[owe.tell]: You have not paid Wendell for twenty-three months. You think that Mrs Thrale does.
sloane[owe.tell]: But she... I thought... every month he says to me, 'All right, Bertram?' And I say, 'All right, Wendell!'
sloane[owe.tell]: Oh, the wretched, splendid old man. Nessa. What is my cardigan worth? No. The outer one.
sloane[owe.keep]: Did he say anything? Wendell? He always says 'All right, Bertram?' and then he looks at me as if there were a second page.
you[owe.keep]: He says that Beatrice likes the work.
sloane[owe.keep]: Does she? Well! One must hold on to that. There are weeks when she is the only one.
)T",
R"T(
@mission error | We Regret | sloane cafe.crane | 0-24 | 70 |
= A man has come into the laundry to stop his paper. He died in 1991. It was in the Crier.
+ Ferris Toomey was reported dead in number 5,611. At the time he was in the bath. He has been meaning to mention it.
+[error.front] The correction went on page one: MAN WELL. He has bought eleven copies.
+[error.small] The correction went on page four, where the mistake had been, in the same small letters. He said that one ought to be raised where one was buried.
> talk sloane cafe.crane | Mr Sloane set out for the Aldersey Library, to look himself up. He has got as far as a cup of tea
sloane: Do not raise your voice. I have killed a man.
you: When?
sloane: In 1991. On a Thursday.
sloane: He came into the laundry this morning with his hat in his hand, and he said, 'I should like to stop the paper, please, we do not seem to agree.' I said, 'What name?' And he said, 'Toomey. You buried me.'
sloane: Thirty-one years I have had that on the wall! IF IT IS NOT SO! And there he stood, and he was so!
sloane: They keep us at the library, bound, in green. We look like somebody. It is number 5,611. I was going to turn it up myself. But my feet will not go any further than this.
> find library.papers shape=bundle thing=number_5,611 size=4 | Find number 5,611 among the bound newspapers
you: Page four, at the bottom, between a lost umbrella and a recipe for leeks. Somebody has written next to it, a long time ago, in pencil: 'By whom?'
> talk sloane cafe.crane paper=toomey | Read it to Mr Sloane
sloane: 'Suddenly.' I remember it now. A woman rang up. She was crying. She said, 'He is gone,' and I never asked where to.
sloane: I put in 'suddenly' myself. It seemed kinder.
sloane: You must go and see him. He fishes, off the river walk, by 14th Street. See whether he is really alive. I know that he is. But I was quite sure the last time.
> talk ferris walk.south | Look for a dead man with a fishing rod
ferris: They are not biting. I think that they have read about me.
you: Mr Toomey? I have come from the Crier.
ferris: To check? Very proper. There. That is a pulse. It is not much of a one, but I have had it since I was a boy.
ferris: I was in the bath, you see. And I came out of it, and there was a wreath on the door. From my own office! I had it in the hall for a week. It seemed rude to throw it away.
you: And you told nobody?
ferris: I meant to. And then, do you know, it was so QUIET. The telephone stopped. The gas company wrote, to say how sorry they were. My brother-in-law paid back forty dollars, to the estate. I WAS the estate!
ferris: So I thought, I will leave it until Monday.
? error.who | Who rang up the paper?
ferris: That was Marjorie. She had gone, that same morning. 'He is gone,' she said, and that was how she saw it, I suppose. She was always one for a good line. She would have had the suitcase in her other hand.
ferris: I do not blame her. I went fishing on the honeymoon. All of it.
? error.why | Why have you come now, after so long?
ferris: I shall be eighty on Friday. I thought that somebody might like to come. And I went through my address book, and there is not a soul in it who does not think that I am dead. One feels such a fool, ringing up.
> round blind | Mr Sloane wants more than one source this time. Find three people who have seen Mr Toomey breathing
& baths.desk | ask at the baths | He goes there on Tuesdays, when it is half price, and floats. Now and then a child asks him whether he is all right
you: 'The gentleman in lane one? He is the most alive person that we have. He sings. We have asked him not to.'
& cinema | ask at the cinema | It is dark there, and nobody wants to know your name. He has seen the same picture eleven times, because of the horse
you: 'He claps when the horse comes back,' she said. 'Dead people do not clap. We had one, in row F, so I know.'
& books.harrow | ask the bookseller | There is somebody in Harrow Street who sells him books. He reads the last page first, in case
you: 'Toomey? He owes me for an almanac. For NEXT year. One does not sell a man an almanac if one is in any doubt.'
> talk sloane wash.round | Take it back to the laundry
sloane: Three! For the other one we had one, and she was crying.
sloane: I have set it. It is four lines, and I have never taken so long over four lines. How does one put it? 'Mr Toomey is not dead.' It sounds like a threat.
sloane: Nessa wants him on page one, with his hat. I had thought of page four, because that was where it happened. You have sat next to him. Where ought a man to be alive?
? error.front | On page one. In the largest letters that you have got.
sloane: The LARGEST? We have not used those since the armistice!
sloane: 'MAN WELL.' Do you know, that is news. It happens every day, up and down the whole of the avenue, and we have never once printed it!
? error.small | Where the mistake was. In the same small letters.
sloane: Yes. One goes back to the same door, and one knocks on it. I shall put him next to the leeks again. I shall have to find some leeks.
> carry walk.south slack=2.2 thing=the_first_copy,_still_wet shape=bundle | Take Mr Toomey the first copy, before he packs up for the day
~sloane: If he finds a mistake in it, I do not want to know. No. Ring me. Ring me at once.
> talk ferris walk.south paper=well | He has got his glasses on already
ferris: Let me see it. Let me sit down first. Things ought to be read sitting down.
ferris[error.front]: MAN WELL! With the hat! My brother-in-law takes this paper. He will want his forty dollars back.
ferris[error.small]: 'At home, on Friday.' He has put me next to the leeks. That is a very delicate touch, that is.
ferris: He has put in the address. People might come.
you: That is the danger of it.
ferris: I have only got the one cup.
ferris: I was going to stop the paper, you know. One cannot go on for ever with a paper that has no faith in one. But I suppose that now I shall have to see what happens.
> talk sloane wash.round | Mr Sloane has his hand on the telephone
sloane: There was a call. It was a woman, a good long way away, one could hear a sea in it. She said, 'Is it true?' And I said, 'Madam, this time we have seen him.'
you: Did she say who she was?
sloane: No. She said, 'He will be wanting his other slippers.'
)T",
R"T(
@mission colin | The Boy with the Pencils | nessa wash.round | 0-24 | 80 |
= Prewitt wants to buy the Crier. Nessa would like to know what for, and he will not tell a reporter.
+ Prewitt offers forty thousand dollars for the name. The rest he would throw away: the type, the shirt box, page four.
+[colin.asked] He carries his first piece with him, folded into eight. It is about a cat.
> talk nessa wash.round | Talk to Nessa, quietly
nessa: Not so loud. He is setting the crossword, he thinks that everything is all right.
nessa: Mrs Thrale is coming in an hour. She has got an offer for the paper in her handbag, from Colin Prewitt, and I do not know what it is. I am a reporter, and I do not know what is in a handbag!
nessa: He is having lunch with his lawyer. Then they walk. He always walks after lunch, he thinks that it makes him look like somebody in a film. You have already met him, but he never looks at people behind him. He told me so in an interview.
nessa: So go behind him. Bring me one true sentence. Just the one. I will build a house on it.
> follow colin corner.madison.n from=c.madison.31 | Follow Colin Prewitt down Madison Avenue
you: He stopped at every newspaper stand, and he looked at each one of them. On the last one he moved a Crier so that it lay on top.
> listen colin corner.madison.n with=law | Stay near enough to hear him and his lawyer
~colin: Forty thousand. For the name. That is all I want.
~law: And the premises? The staff? The, ah, driers?
~colin: Shut it. Keep on nobody. I want 'The Third Avenue Crier' on the top, in the old letters, and underneath it, soap.
~law: People trust it, you mean.
~colin: One hundred and forty years! You cannot buy that. Well, you can. It is forty thousand.
~law: You used to work there, did you not? Is there anything that we ought to know?
~colin: Only that he will correct the contract.
you: There is my sentence. 'And underneath it, soap.' He laughed when he said it. Then he looked into a shop window for a while, and it was a shop that had been shut for a year.
> talk nessa wash.round paper=cat page=colin | Bring Nessa the sentence
nessa: Soap.
nessa: Soap! On my page two! Where the hydrant was!
nessa: I have looked him up. In our own files, look, under the ironing. 'A Cat, by our Junior Correspondent.' He was eleven. Bertram printed it. He did not change a word.
nessa: 'I think that it only wanted to see.' How do you go from that to soap?
> calm thrale wash.round with=sloane | Mrs Thrale has opened her handbag. Step in
! thrale: Forty thousand dollars, Bertram! And you tell me every month that things are looking up!
* Mr Sloane, what did you mean by 'looking up'?
sloane: I meant... I meant that we were still looking. And up is the direction, from here.
. The laundry is very warm today.
thrale: It is always warm. My husband used to say that it was the passion.
x You ought to have read the accounts, Mrs Thrale.
thrale: I DID read them! They were beautifully written!
! sloane: You want to sell it! A hundred and forty years, and you want to sell it to a boy who could not spell 'saucer'!
* Mrs Thrale has paid for this paper for years. She has the right to be tired.
thrale: Thank you. I have sold the piano. I did not mention it. I sold the piano so that there should be a crossword.
sloane: You sold the Bechler? Adelaide!
. Perhaps he can spell it now.
sloane: He has got people for it!
x She only wants the money.
thrale: What money? I have never SEEN any money! I have only ever seen the bills!
! thrale: I am seventy-six. I climb over other people's washing once a month to sit on a chair that has been kept for me. What is it all for, Bertram? Who reads it?
* A man in Harbor Hill Hospital. He was afraid that there would be a hole on page four.
thrale: What man?
sloane: The kettle, Adelaide. He is the one with the kettle.
thrale: Oh. I read that one. I always read that one. I thought that it was you.
. There are four hundred copies.
thrale: I know. I have two hundred of them in the hall. I could not bear it if they came back.
x Nobody, by the look of it.
sloane: Hattie Bloom does!
thrale: Hattie Bloom does not count!
thrale: I have told that young man that I will answer him on Thursday. I do not want to sell it to him. I want somebody to give me one good reason, and I want it by Thursday. And I would like some tea.
sloane: Nessa. The good chair. And a cup without a comma in it.
)T",
R"T(
@mission last | Number 7,304 | sloane wash.round | 0-24 | 120 | colin
= Thursday. Mrs Thrale wants one good reason by the time that the driers stop.
+ On the wall of the laundry, on the back of a shirt box: IF IT IS NOT SO, IT IS NOT SO.
+[last.read] He read the page aloud, on a box, to a street that had stopped to listen.
> talk sloane wash.round | Talk to Mr Sloane
sloane: I have written it three times. It keeps coming out as a weather report.
you: What does it have to say?
sloane: Why there should be a newspaper. I have been doing it for thirty-one years, and it has never come up.
sloane: I do not want to beg. I will not have it said that the Crier begged. Go and ask them. Not whether they like us. Ask them what they used it FOR. That is a fair question. One could ask it of a bucket.
nessa: I have a list! I have had it ready since six! And there is somebody who says that she will not speak to anybody but you, and she is at her corner now with four sheets of paper.
> round slack=1.8 page=crier | Ask the readers what the Crier is for
& c.third.22 hattie | ask Hattie Bloom
hattie: What for? To write in to! I have nobody else to be cross with! My husband is dead, and my sister agrees with me!
hattie: Every week I open it, and I think: they are wrong, the silly fools. And I get up, and I put my hat on. Put that in. Put in the hat.
& hair.aldo | ask at the barber's
you: 'You cannot have three men in a row all looking at a telephone,' says Aldo. 'They fall over. A paper, they pass on. They say: did you see? And then I have a shop.'
& gym.southpaw | ask the old man
you: 'It has got my name in it,' he said. '1962. I lost. They wrote that I got up twice. Nobody else wrote that I got up.'
& park.pond abel | ask Mr Tranter
abel: They let me have my trousers back! What is it for? Well. It is so that there is somewhere to put it. You know. When you have something to say, and only one person to say it to.
> talk colin tour.pier | Colin Prewitt has asked to see you, where the whale was
colin: You will have heard that I have made an offer.
you: 'And underneath it, soap.'
colin: Ah.
colin: It is a good offer. She needs it. He is sixty-nine, he sleeps on shirts. What is supposed to happen to him? Have any of you got a plan, or have you only got a motto?
colin[colin.asked]: I looked out the sharpener, after what you said. It has his initials on it. He lent it to me. I had thought that I had taken it.
you: He printed a piece of yours once. He did not change a word.
colin: He did. He changed one. I had put 'suddenly'. He took it out, and he sat down beside me, and he said: 'Was it sudden, Colin?' And I thought about it, and I said no. It had been up there for the whole morning.
colin: Nobody has asked me since then whether a thing was so.
colin: Tell her that the offer stands until tonight. And tell her... no. I shall not be there. Tell her that it would be with the old letters.
> talk thrale wash.round | The driers have stopped. Everybody looks at you
thrale: Well? You have been out in the street all day, and I have been told that you notice things. Is there one good reason?
sloane: You need not be kind. We have never gone in for it.
? crier.close | It is finished, and it was good. Let it end under its own name, with nothing owed.
thrale: Not the soap?
sloane: Not the soap. No. Do you know, that is what I was afraid of. Not of stopping. Of going on, with my hat on somebody else.
thrale: There is my piano money. What is left of it. It would pay Wendell, and a last number, with a border.
? crier.shops | It is not yours to sell, or his to keep. It is the street's. Let them buy it, a share to each shop.
nessa: Aldo said that he would. The brothers said that they would, each of them, separately. The cheese man wants to know if he may be Foreign Affairs!
thrale: Eleven shopkeepers? They will ruin it!
sloane: They will ruin it every week, Adelaide! At meetings! It will take them YEARS!
? crier.school | Give it to somebody who does not know yet that it cannot be done. There is a school in 26th Street with a hall.
sloane: Children?
you: One of them is called Stanley. He looked up how to spell pneumonia.
sloane: He copied it.
nessa: He copied it from US, Bertram. Page two. I looked. That is where he got it from.
> hand wash.round hand=needle times=7 | Fold the last sheets with them, all together
~sloane: Fold, and turn, and fold. There. One hundred and forty years, and it still will not lie flat.
~thrale: I have never done this before. In all this time. I was only ever shown the chair. Is it always so nice?
> choose wash.round need=crier.close paper=last | Read number 7,304
sloane: 'Good night.' Well. It is so.
nessa: There are people outside. There are people all down Eighth Avenue. Bertram! They have come for the last one, and there are not enough!
sloane: Not enough! We have SOLD OUT!
? last.read | Read it out to them.
sloane: From the steps? Aloud? Very well. Somebody find me a box. No, not that box. That one is the motto.
> choose wash.round need=!crier.close paper=anew | Read number 7,304
sloane[crier.shops]: 'Owned by the street.' And the fishmonger has already found a mistake.
sloane[crier.school]: 'A sheep has been in the park. It was asked to go. It went.' By Stanley. I have not changed a word. I wanted to. I went for a walk instead.
nessa: There is an envelope here. By hand. No name on it. It has got two dollars in it, and a pencil sharpener.
? last.read | What does it say?
sloane: 'One small ad. Two lines. SHARPENED: all pencils. Will call in on Thursdays, if wanted. C.'
sloane: Set it, Nessa. Next to the kettle.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
