// TalesStage.cpp - The Lighthouse at Noon: a week before the curtain goes up on a play
// that has never once got as far as its ending. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleStage(int& n) {
    static const char* const text[] = {
R"T(
@tale stage | The Lighthouse at Noon | stage | At the stage door of the Meridian Theatre somebody is looking for a person who can carry things and does not want to act.
@cast cosima | Cosima Bray | director | 89 | 0.94 0.70 0.80 | arms folded | Fifty-eight, scarves. Has opened thirty-one plays, and closed twenty-nine of them within the week. Says 'darling' when she cannot think of a name, and a name when it is serious.
@cast rex | Rex Hollander | the lighthouse keeper | 116 | 0.86 0.76 0.56 | gaze | Sixty. Was a face on every tram once. Knows the whole of the part, all of the others' parts, and where every door is.
@cast dot | Dot Pickering | stage manager | 91 | 0.70 0.90 0.94 | paper | Forty-four. Runs the building with a pencil and a whisper. Has stood in the dark one metre from the light for twenty years, and has never put her foot in it.
@cast finch | Finch | understudies everybody | 93 | 0.80 0.94 0.66 | stretch | Nineteen, and has learnt eleven parts, including the seagull. Prays for everybody's health, out loud, so as not to be misunderstood.
@cast lazlo | Mr Lazlo | producer | 118 | 0.78 0.72 0.62 | phone | Has put money into this play that belongs to his wife's mother. Has not told his wife. Has not told her mother.
@cast sharp | Imogen Sharp | critic | 95 | 0.84 0.84 0.90 | sit | Has closed more theatres than fire. Sits in seat G11, writes on her cuff, and has not stood up for anybody since a certain Thursday.
@later cosima stage.open | Has slept, and it does not suit her. Has begun a new play. It has no ending yet, either.
@later rex rex.brave | Has not looked for the door since the first night. Says that it must have been moved.
@later dot stage.dot | Is on every evening at eight, in the light. Prompts herself, in a whisper.
@later finch stage.finch | Has gone on at last, and still prays for everybody, but not so loud.
@page play | The Lighthouse at Noon | Two people on a rock wait for a ship. It has three acts. The writer sent two of them, and then he sent a postcard: 'The end is obvious. Good luck.' It has been put on four times, and no night has ever got that far.
@page curse | Four first nights | In the first the lamp fell down. In the second it was the keeper. In the third there was a flood, and in the fourth there was nobody there. No one in this house will say the name of it. They say 'the Bulb'.
@page rex | The Thursday | Eleven years ago he came on in this theatre, and opened his mouth, and there was nothing there. He stood for four minutes. Then he bowed, and went home. He has not been on a stage since then.
@page dot | One metre | It is written down in her book, at the back, in pencil: the whole of the third act. She wrote it herself, over the years, in the dark, because it had bothered her that nobody ever got to go home.
@page sharp | G11 | She was in the house that Thursday. She wrote: 'Mr Hollander gave us silence, and it was the best thing in the play.' She had meant it. Nobody has ever believed her.
@paper bill poster stage | MERIDIAN THEATRE | THE LIGHTHOUSE AT NOON. / For the fifth time. / With Rex Hollander. (Really.) / A play in three acts, two of which exist. | Friday at eight. No refunds. No seagulls
@paper card letter stage | Postcard to C. Bray | The end is obvious. / Good luck. | The writer. It has a palm tree on it
@paper act3 score stage | ACT THREE, in pencil | He: Is that a ship? / She: It is noon. You cannot see a light at noon. / He: Then why do you light it? / She: So that it is lit. | D.P. Not to be shown to anybody
@paper review news stage | AT LAST, NOON | It has taken five first nights to find out how it ends. It ends well. I stood up. I should like that to be noted, as I have a bad knee. | Imogen Sharp
@msg dot props | You carried the seagull past Mr Lazlo in a hat box. I have written it down under 'Miracles'. D.P.
@msg finch nerves | I have lit a candle for his throat and one for his knee and one so that he does not think I want his part!! Finch
@msg cosima coat | Darling. Whoever you are. You have saved the second act. Now somebody has to save me the third. C.B.
@msg rex rex.brave | It is a quarter past eight, and I am sitting here on the bed, and I know where the door is, and I do not need it. R.H.
@msg dot stage.dot | I put my foot in it. The light. It is warm. Nobody ever said that it was WARM. Dot
@msg lazlo stage.open | We have made nine dollars!!! After everything!!! I have told my wife. I have told her mother. She wants to come TWICE. Lazlo
@trace props | poster | stage.foyer | 0-24 | A bill with a strip pasted over the corner: WE HAVE GOT THE SEAGULL.
@trace stage.open | poster | c.stage.door | 0-24 | THE LIGHTHOUSE AT NOON. SECOND WEEK. Someone has written under it: IT GETS TO THE END. I HAVE SEEN IT.
@trace stage.rex | rex | c.stage.door | 17-23 | They wait here for one, with a little book. I had forgotten that. They want one to write one's own name. | I forgot a line last night. In the second act. I stood there. And I thought, how quiet it is. How nice. And then it came.
@trace stage.dot | board | c.stage.door | 0-24 | On the call board: MISS PICKERING, FIVE MINUTES. Below that in the same handwriting: Thank you, Miss Pickering.
@trace stage.finch | finch | c.stage.door | 17-23 | I had a cold! And they had to find somebody to understudy ME! | I still do the seagull on Sundays. For myself.
@end stage.rex | So That It Is Lit | He got to the third act. Nobody in the house had ever been there. He asked if that was a ship, and he waited, for as long as it took, and nobody coughed. He lives in that silence now, eight times a week. It has turned out to be quite roomy.
@end stage.dot | One Metre | For twenty years she had stood one metre from the light with the book in her hand. On the first night she put the book down and went on. It is said that at the moment when she lit the lamp the whole of the house breathed in, and that one could feel the draught at the back.
@end stage.finch | The Seagull Sings | Finch knew eleven parts by heart, and on the night there was a twelfth that nobody had learnt, because it had only just been written. They were nineteen, and frightened to death, and they looked up at the lamp as if nobody had ever lit one before.
)T",
R"T(
@mission props | We Do Not Say the Name | dot c.stage.door | 0-24 | 50 |
= There are five days to go before the first night. The Meridian Theatre has no lamp, no seagull, and nobody to go and get them.
+ In the theatre they call it the Bulb. It has had four first nights, and none of them got as far as the third act.
> talk dot c.stage.door paper=bill | Talk to the woman with the pencil
dot: Shh. Are you delivering, collecting, or related to somebody?
you: I was only going past.
dot: Then you are the first person this week who is not in a state. Can you lift? Can you act?
you: I can lift.
dot: Oh, thank heaven. Hold this. It is a list. I am Dot, I am the stage manager. That means that I am in charge of everything which is not anybody's fault.
dot: We open on Friday. It is called... I do not say it in here. We call it the Bulb. It has been put on four times. The lamp fell down. The leading man fell down. There was a flood. And one night there was just nobody. We are the fifth.
~finch: I am NOT hoping that anyone is ill!
> talk cosima stage page=curse | She has sent you in to the director
cosima: Darling! Who are you? No, do not tell me, I shall only use it. Stand there. No, there. You are a rock.
you: A rock?
cosima: Hm. You are a very good rock. You do not DO anything. You would not believe what it costs me to get that out of actors.
cosima: It is quite simple, darling. There are two people in a lighthouse. They wait for a ship. It is about all of us. And I have not got a lighthouse! I have a stepladder! And there has to be a gull, it says so, 'a gull looks at them', and I have a CUSHION!
? props.why | Why do you put it on at all, if it always goes wrong?
cosima: Because nobody knows how it ends. Would that not drive you wild? Four times those people have sat there upon that rock, and four times somebody has turned the lights on and sent everyone home.
? props.how | How does it end?
cosima: We do not talk about that, darling. We do not talk about that before Friday.
> round slack=0 | Go round with Dot's list
& radio.spark | ask for a lamp as big as a barrel
you: They have got one in the back, off a real light. 'It has not been on since the war,' he said. 'It will blow your fuses. It will blow everybody's fuses.' He looked very happy.
& museum.hall | ask to borrow a seagull
you: 'He is called Admiral,' said the attendant, 'and he is to be back by the first. He is a hundred and four. Do not let the actors talk to him, they get attached.'
& market.fish | ask for a fishing net that has been used
you: 'How used?' he asked. It is very used. I shall have to walk on the other side of the street from people.
> carry stage.prompt thing=a_stuffed_gull_called_Admiral,_and_a_lamp shape=case | Carry the lot to the prompt corner
~dot: By the side door! Mr Lazlo is in front, and he believes that the gull is in the budget!
> talk dot stage.prompt | Tick them off with Dot
dot: Lamp. Net. Gull. I say. He does look at one.
dot: You have been the only thing today that has come in at the right time. I have written you down. Here, you see? 'One person, useful.' You are on the list now. One does not get off it.
)T",
R"T(
@mission nerves | A Face on Every Tram | dot stage.prompt | 0-24 | 60 |
= Rex Hollander has not come to rehearsal. His hat has. It is on the chair, and Cosima has been directing it.
+ Rex Hollander looks for the door first, wherever he is. He has done it for eleven years.
+[rex.kind] I told Rex that nobody would mind if he forgot. He did not believe it, but he thanked me.
> talk dot stage.prompt | Dot is whispering, but faster than usual
dot: He came in, he said good morning to everybody by name, he hung his hat up. And then he went to look for the gentlemen's. That was at ten.
dot: Cosima has not noticed yet. She is explaining to the hat about loneliness. The hat is taking it rather well.
dot: He has not been on a stage for eleven years, you see. It happened here. In this house. I was where I am now. I had the book. I whispered it to him. I whispered it four times, and he looked at me, and he was so polite about it, and he could not hear me.
dot: He will be somewhere where there are a great many doors. Or somewhere where it is dark, and other people do it for you.
> round blind | Find an actor who does not want to be found
& cinema | look in the dark | It is dark in there, and other people do the talking, and they never forget a word
you: 'He was here,' says the girl with the tickets. 'He sat right at the back, by the exit. He said every line along with them, very quietly. It was a cartoon.'
& terminal.board | look where there are eleven doors | A place from which one can go anywhere, with eleven doors. He left his ticket on the seat: he had written 'Platform?' on it
you: He asked the man at the board for a train, they say. 'Which one?' 'One that is late,' he said. He stood here for an hour, and looked up. And then he asked if there was anywhere where one could just sit, and nobody would clap.
> talk rex church.sea page=rex | He is sitting in St Aldric's, in the last row, next to the door
rex: You need not say it. You are from Dot. You have got that look that people have when they have been put on a list.
rex: Four doors. In here. One is locked. I always look first. It is a very useful thing to know about a room.
you: They are waiting for you.
rex: They are. That is precisely the trouble, they WAIT. You come on, and there are six hundred faces, and they have all paid, and they put their heads a little to one side. Like dogs. Kind dogs. And you open your mouth.
rex: It was a Thursday. It was not even an important line. It was 'Good evening'. I had said it every night for a year. And I stood there, and I could see it. It was hanging in front of me, like a coat in a shop window. And I could not get in.
? rex.kind | Nobody would mind it, if it happened again.
rex: That is very kind. That is just what one says. I would mind.
? rex.long | How long did you stand there?
rex: Four minutes. I have been told so. It is written in the book.
you: And no one left?
rex: I beg your pardon?
you: Six hundred people. In four minutes. Did anybody leave?
rex: ...No. No, how curious. I have never thought of that. Nobody even coughed.
> calm rex stage.dressing with=lazlo | He has come back as far as the dressing room. Mr Lazlo has been waiting in it
! lazlo: Mr Hollander! I have got your name on four hundred posters! In RED! Do you know what red costs?
* He came back, Mr Lazlo. By himself. Through the front.
lazlo: He did? Through the front? Past the POSTER?
rex: I noticed it. It says 'Really', after my name. In brackets.
. They are very good posters.
lazlo: They are EXCELLENT posters! There has to be somebody under them!
x He might run off again at any moment.
rex: That is true, I am afraid.
lazlo: Lock the door! Somebody lock the DOOR!
! rex: You ought to get somebody else. That child knows it. That child knows it better than I do. I would only be keeping the coat warm.
* What was it that you liked about it? Before that Thursday?
rex: The moment before. When it goes dark, and they all stop rustling. As if somebody had put a hand on the top of a big animal.
. You are only out of practice.
rex: One can be out of practice with a bicycle.
x Perhaps you should. It would be safer.
rex: Yes. You see? Everybody can see that.
! lazlo: It is my mother-in-law's money! There! Now I have said it! She thinks that it is in BONDS!
* Does she like the theatre?
lazlo: She... she saw him. In that thing with the ladder. Twenty times. She has got his picture on her... oh my goodness. She has got his picture on the PIANO.
rex: With the ladder? The whole run?
. How much of it is there left?
lazlo: Do not ask me that. There is a seagull on the bill.
x Then you had better tell her.
lazlo: You do not know her! She was a NURSE!
> talk rex stage.dressing | Rex is looking at himself in the glass, among the bulbs
rex: I shall try it as far as the second act. There is no third act, in any case. That is what made me say yes. I thought, they will never get that far.
rex: Might one have the door left open? Only by so much. I do not want to use it. I like to see that it is one.
)T",
R"T(
@mission coat | The Keeper's Coat | finch stage.wardrobe | 0-24 | 60 |
= The coat has gone. It weighs eleven pounds, has forty years of real salt in it, and Rex will not go on in any other.
+ The coat had been sold for four dollars, by mistake, to a man who was cold.
+[coat.kept] We let the man on the bench have a coat. Not that one, but a warm one, from the third act of something.
> talk finch stage.wardrobe | Talk to Finch, who is being very sorry
finch: It was not me! Everybody thinks that it was me, because if he does not have the coat then he will not go on, and if he does not go on then it would be me, but I do NOT WANT IT! I mean that I do want it! But not like THIS!
you: Where was it?
finch: On the rail! There, between the Russians and the bears! And there was a sale. Mr Lazlo had a sale, of old costumes, at the side door, he said that it was to 'make room'. And he sold the ROOM!
finch: It is a real one. It was a real keeper's. He put it on the first day, Rex, and he stopped looking for the door. He put his hands in the pockets, and there was a bit of string in there, and he said, 'Ah.' He said 'Ah', and Cosima cried!
finch: Somebody tall bought it. He walked off to the east. There was a boy who said that he was going to sell it on, at the corner of Madison. You can run! I have seen you! I can only leap!
> chase lazlo c.madison.31 from=c.madison.13 | There goes somebody up Madison Avenue with a very big coat over his arm. Catch up with him
~finch: I am leaping as FAST as I CAN!
~you: It is Mr Lazlo. It is Mr Lazlo in person, and he is running as if his mother-in-law were behind him.
> talk lazlo c.madison.31 | Mr Lazlo has got to sit down on a hydrant
lazlo: I was buying it BACK! I went after him! I have just given that boy forty dollars for a thing that I sold for four!
lazlo: And this is not it! Look at it! It is a BEAR!
lazlo: The boy says that the real one went to a man on a bench. At Hamilton Green, by the pond. He was cold. He gave the boy his last four dollars for it. I cannot go and take a coat from a man on a bench. I am a producer, I am not a... I cannot do it.
> go park.pond | Go and find the man on the bench
you: He has got it on. It comes down to his shoes. He is feeding a duck, and he looks as if he had been keeping a light for the whole of his life.
> choose park.pond | He puts his hand on the pocket, and looks at you
you: 'It is a good one,' he says. 'There is a bit of string in it. I did use to be at sea.'
? coat.kept | (Go and fetch him another first. A warm one.)
you: There is one in the wardrobe, from a play about the Pole. It has got fur on the inside. He tried it on, and he turned round twice. 'I shall want the string, though,' he said. So we have cut the string in half.
? coat.ask | (Tell him what it is for.)
you: He listened to all of it. 'And they never get to the end?' he said. 'Four times?' He took it off, there and then, in the wind. 'He had better have it,' he said. 'You cannot keep a light in a cushion.' I gave him mine.
> carry stage.dressing thing=the_keeper's_coat shape=bundle slack=2.4 | Get the coat to the theatre before the rehearsal
~finch: He is asking for it! He has looked at two doors ALREADY!
> talk rex stage.dressing | Help him into it
rex: Ah.
rex: Somebody has been in here. It is warm. It has never been warm before.
rex: And there is only half of the string. That is quite right, you know. He would have given the half of it to her.
finch: He is going to be so GOOD. It is awful. I am so happy.
)T",
R"T(
@mission bulb | One Hundred Thousand Candles | dot stage.prompt | 0-24 | 70 |
= The lamp has been put up. Nobody has dared to turn it on. The last one came down, and it took the first act with it.
+ With the lamp lit, the whole of 25th Street goes a little darker. Dot has written it down under 'Weather'.
> talk dot stage.prompt | Dot is standing below the lamp, and does not look up
dot: It is quite safe. I tied it on myself. With eleven knots. I was there the last time, I was standing on the spot where you are now. No, a little to the left. Yes.
dot: The electrician has gone home. He said that he had a feeling. They have all of them got a feeling. I have not got time for one.
dot: There are the old switches down there, for the footlights, and they have to go in the right order. If you put on the lamp before the house is off, then it is dark up to 30th Street. And then we shall have to turn it round by hand, slowly, like the real ones. And then I would like you to help me with one more thing. If you do not mind. I will tell you later.
> hand stage.prompt dot hand=valves | Turn off the house and wake up the old lamp, switch by switch
~dot: That is the bar. That is the ladies'. That one is nobody knows, we do not touch that one.
you: It hums first. Then there is a thread, quite red. And then it was noon.
> hand stage dot hand=steady size=20 | Turn the lamp, slowly and evenly, round the whole house
~dot: There goes the balcony. There goes G11. There go the angels, they need dusting.
~cosima: WHO is doing that? Do not stop! Whoever you are, darling, do not STOP!
~dot: It goes over one as if one was being counted.
> hide stage.bar lazlo size=30 | Mr Lazlo is counting the bulbs in the bar: he has seen the meter. Keep out of his sight
~lazlo: Who has had that ON? Do you know what that COSTS? The meter went round so fast that it has taken OFF!
~lazlo: Is there somebody? Is that a bear? I sold you!
> talk dot stage page=dot paper=act3 | He has gone. Dot is holding a note book
dot: That is the thing. I did not know who else. You are on the list.
dot: You know that there is a postcard. 'The end is obvious.' Cosima has been waiting for him to write it for six years. She tells them all that it is on its way. It is not on its way. I do his letters. He has gone to grow lemons.
dot: I have been on the book for all four of them. I have sat there, and I have turned over page ninety, and there was nothing behind it. Every time. And they were still sitting there. On the rock. In my head. Those two. One cannot just leave people on a rock.
dot: So I got them home. It is only in pencil.
you: 'Then why do you light it?' 'So that it is lit.'
dot: Do not read it out! Not out loud! Not in HERE!
? dot.show | Cosima has to see this.
dot: No! She is an artist! I am only the one who knows where the scissors are!
? dot.wait | It is very good, Dot.
dot: Is it? It is not. Is it?
dot: You must not tell anybody. I shall put it in the drawer with the spare fuses. If something should happen to me, then it is under F.
)T",
R"T(
@mission third | Under F | cosima stage.bar | 0-24 | 70 | bulb
= Cosima Bray has been drinking soda water with great violence. It is Wednesday, and there is still no third act.
+ Dot has written the ending. It had been in the drawer with the spare fuses, under F.
> talk cosima stage.bar paper=card | Cosima has laid a postcard down on the bar, and is looking at it
cosima: 'The end is obvious.' I have read it with a mirror. I have read it by candle light. I have boiled it, darling. I thought that there might be lemon juice on it.
cosima: I told them that it was coming. I tell them every time. The first time I believed it myself. And I thought, if I only make the first two good enough, then perhaps something will always fall down, before anybody finds out.
you: You were glad about the flood?
cosima: I sent it FLOWERS.
cosima: There is nobody who can write that. It wants somebody who has been sitting on that rock for years. Somebody who knows what it is to wait in the dark, and see the others all lit up.
~finch: I could do something with the seagull?
> find stage.prompt shape=notebook thing=a_note_book,_in_pencil size=4 | You know where it is. Under F
you: Fuses, spare. Fuses, blown. String. And a note book with a black cover, quite soft at the corners.
> calm dot stage with=cosima | Cosima has read it. All of it. Standing up. And now Dot has come in
! dot: That is MINE! That was in the DRAWER! You were on my LIST!
* I ought to have asked you. I am sorry. They have been on that rock for so long, Dot.
dot: ...You could have asked.
dot: I would have said no.
. It was in a very sensible place.
dot: It was under F! It was SAFE!
x It is too late now. She has read it.
dot: I am going home. I have never gone home in the middle of anything in my life!
! cosima: You have sat there for SIX YEARS and heard me LIE to them, and you had that in with the FUSES?
* She has been bringing you your tea for six years as well. Did you ever ask her what she was writing?
cosima: I thought that it was the laundry.
cosima: Oh, darling. Dorothy. I thought that it was the laundry.
. You are both tired.
cosima: I have been tired since 1980, it is a STYLE!
x You should not have lied to them.
cosima: Of course I should not have LIED to them! Do you think that I do not KNOW that?
! dot: It is not any good. He asks her if that is a ship, and she does not even answer him. I did not know what she would say. So I just let her light it. That is not an ending. That is what one does every day.
* (Go and stand on the mark. Say his line.)
you: 'Then why do you light it?'
dot: ...'So that it is lit.'
cosima: Nobody move.
. People will understand it.
dot: They will look at their watches.
x Perhaps somebody could tidy it up.
cosima: Whoever touches one COMMA of that is going to be put in the bear!
> choose stage | They are both quiet for quite a time
cosima: It is by you. It has to be on the poster. 'Third act by'.
dot: No. Oh, no. I would have to go away. I could not be in the building with my name.
? third.name | Put her name on it.
dot: Very small, then. Underneath the bit about the refunds.
cosima: In RED, darling.
? third.quiet | Let it say 'by somebody who was there'.
dot: That is just what it is. Yes. I could stand next to that.
> buy shop=11 item=3 thing=a_record_with_an_accordion rec.flip | There has to be music at the end, it says so: 'far off, somebody else is having a party'. Buy a polka
~cosima: A polka! For the loneliest moment in the whole of the theatre! That is so wrong, darling, that I had to sit down!
> go stage.prompt | Bring Dot the record
you: She has already put it down on the list. 'One polka.' And she has ticked it. She ticked it before I went.
)T",
R"T(
@mission critic | Seat G11 | lazlo stage.foyer | 0-24 | 80 |
= Imogen Sharp has sent back her ticket. Mr Lazlo does not know whether to weep or to dance.
+ She has not reviewed anything at the Meridian for eleven years. She thinks that she was the one who ended him.
> talk lazlo stage.foyer | Mr Lazlo has a small white envelope in his hand
lazlo: She is not coming! Sharp! She has sent it back! If she comes, then she kills us. And if she does not come, then nobody will know that we are dead!
lazlo: 'Miss Sharp regrets.' Regrets WHAT? She has never regretted a thing! She once closed a CIRCUS!
~dot: G11. It has been kept free for her every night. She has not sat in it since that Thursday.
> follow sharp corner.fifth from=c.fifth.31 | She walks down Fifth Avenue at this time every day. See where she goes
you: She walks as if every shop was a play. She stopped at one window, and shook her head, and the man inside took out the hat.
> listen sharp corner.fifth with=rex | There is somebody else there. Stand near enough to hear them
~sharp: You.
~rex: Good afternoon, Miss Sharp. I hope that you are well.
~sharp: You are smaller than I remember.
~rex: I was standing on something.
~sharp: I hear that you are going to do it again. In the same house. Why would you do that?
~rex: I found a coat. I really cannot explain it any better than that.
~rex: I have always wanted to thank you. For what you wrote. It was cruel, but it was very well put.
~sharp: It was not...
~sharp: Good afternoon, Mr Hollander.
> talk sharp corner.fifth page=sharp | Imogen Sharp has seen you
sharp: You are standing on a grating, you are breathing through your mouth, and you have been behind me since 31st Street. You are not from the opposition. They are better dressed.
you: Why have you sent back the ticket?
sharp: 'It was cruel, but it was well put.' He THANKED me.
sharp: I meant it! I sat there, that night, and that man stood up there with nothing in his hands. I have seen eleven hundred evenings in the theatre, and there were four minutes that were not pretended. And I went home, and I wrote that it was the best thing in the play. And in the morning he had gone, and everybody shook my hand.
sharp: I have been told that I am witty. I have been so careful ever since then to be nothing else.
? sharp.tell | Have you ever told him that?
sharp: One does not explain a review. It is like explaining a slap.
? sharp.come | Come and see what he does with the next four minutes.
sharp: And if he stands there again?
you: Then you will be the only one in the house who knows what it is.
> cab sharp from=corner.fifth c.44 | She will think about it. She thinks best in a car, she says, if nobody brakes
~sharp: You corner like a second act. No, that was a compliment. It was one of the good ones.
~sharp: What are they doing about the ending? They have not got one. Everybody knows that they have not got one.
~sharp: You did not answer. You drove a little bit faster. How very interesting.
~sharp: They will have kept me G11. She does that, the little one with the pencil. I used to look over there, in the dull places. She said every word along with them. She was generally better.
> talk sharp c.44 | She has got out, and is looking for something in her bag
sharp: Here. You can give that back to that poor man with the telephone. Tell him that I take the seat. Tell him that I shall not be kind.
sharp: And tell the other one... no. Tell him nothing. He has got enough to remember.
)T",
R"T(
@mission opening | Noon | dot c.stage.door | 0-24 | 140 | third,critic
= It is Friday. The Meridian Theatre is full. Something has got to go wrong, and everybody is waiting for it.
+ It got to the end. There was nobody in the house, or behind it, who had ever been there before.
> talk dot c.stage.door | Dot is counting people
dot: Thirty-one, thirty-two. That is everybody. That is everybody but one. No. Do not say it. I know which one.
dot: He came at five. He said good evening to everyone by name. He put on the coat. And then I went to check the net, and when I came back, the door was open. By a little more than so much.
dot: It is seven o'clock. There are six hundred people. She is in G11, she has got a pencil with her. Finch is being sick in the bucket for the seagull. And I have a list, and it says '7.05: beginners', and I do not know who.
> find stage.wardrobe shape=lamp thing=a_light_behind_the_bears size=4 | He cannot have gone far in that coat. Somebody has left a lamp on, in the wardrobe
~finch: I am quite well! I am only saying goodbye to my supper! He is going to be FINE!
> talk rex stage.wardrobe | He is sitting behind the bears, with the piece of string in his hands
rex: I have not run away. I should like that to be noted. I only wanted to sit somewhere where nobody is expected.
rex: I read it. The third act. She lights it, and he says, 'But it is noon.' And nobody comes. And they are not sad about it. I have been in the theatre for forty years, and I never knew that one was allowed to do that.
rex: I am not afraid that I shall forget it. That is what is so odd. I am afraid that I shall get to the end. What does one do then?
? rex.brave | You bow. And then you come back tomorrow.
rex: Tomorrow. Good Lord. There is a tomorrow, on this one. I had quite forgotten about those.
? rex.miss | There is someone in G11 who has been waiting for those four minutes for eleven years.
rex: She came?
rex: She sat there, that night. I could see her cuff. It was the only thing that I could see. She had stopped writing.
> choose stage.wardrobe | Ten past seven. Dot has come in, without her list
dot: They have to know now who goes on. I have got to say a name, into that thing, and then it is so.
rex: You had better say it. You brought me my coat. You found the thing under F. You have known all of us for only a week, so you are the only one here who does not have a feeling. There are three of us who know the last act. There is the child, who knows everything. And there is the lady who wrote it.
dot: Me? I hold the BOOK!
? stage.rex | You, Rex. In your coat. With the door open.
rex: How much of it?
dot: By so much.
rex: Then I had better see what is on the other side of the other one.
? stage.dot | Dot. She has been on that rock for longer than any of you.
dot: I cannot. I do not go in there. I go up to the edge. There is a line. I painted it myself.
rex: I will hold the book for you. I know where to stand. One metre, is it not? I shall whisper. I shall be so polite about it.
? stage.finch | Finch. That ending is brand new, and so is Finch.
finch: I am not... is he ILL? You are not ill! I PRAYED!
rex: I am in excellent health. I am going to sit out front. I have never once seen it from there. Take the coat. There is half a piece of string in it.
> hand stage.prompt dot need=!stage.dot hand=needle times=7 | Stand by with Dot, and give the cues, each on the beat
~dot: House lights. Go. Stand by, gull. Go. Oh, he is looking at them. He is looking at them BEAUTIFULLY.
> hand stage.prompt rex need=stage.dot hand=needle times=7 | Stand by with Rex, who has got the book, and give the cues on the beat
~rex: House lights, I believe. Go. Is that right? How dark it is here! She has stood in this for twenty YEARS?
> watch stage.prompt cosima with=lazlo size=70 | Watch the wings. Whatever is going to fall down, see it first
~lazlo: That rope is moving! Is that rope supposed to be moving?
~cosima: Page eighty-eight. Eighty-nine. I have never been so frightened in my life. That is the flood page.
~lazlo: What is that, up there? No. That is only an angel. It wants dusting.
~cosima: Ninety. That was ninety. Darling. There is something BEHIND it.
> hand stage.prompt hand=steady size=20 page=play | The third act. Turn the lamp for them, slowly, and do not stop
~rex[stage.rex]: 'Is that a ship?'
~finch[stage.finch]: 'Is that a ship?'
~dot[stage.dot]: 'You cannot see a light at noon.'
~you: It is so quiet. It has been quiet for quite a long time. Is that the line? Has somebody forgotten a line? No. Nobody has coughed.
~you: 'Then why do you light it?'
~you: 'So that it is lit.' And from a long way off, very softly, a polka.
> talk sharp stage.foyer paper=review | It is over. People are standing about on the stairs, and do not want to go home
sharp: I stood up. I have a very bad knee. There was a whole row of people behind me who could not see, and not one of them said anything.
sharp: Who wrote that? The last act? It is not him, he never in his life let anybody light anything.
sharp[third.name]: I see. It says so. Under the bit about the refunds. In red.
sharp[third.quiet]: 'By somebody who was there.' Yes. I thought so. I looked over to where she stands.
sharp: I have written it already. On the cuff. It is quite short. I am afraid that it is not witty at all.
rex: Miss Sharp.
sharp: Mr Hollander. It was not cruel. That time. I had meant it to be... I meant it.
rex: Four minutes?
sharp: I have counted them. Every Thursday.
> choose stage | The stage is empty, but for the gull. They have left the lamp on for you
cosima: It has got a second night. I do not know how one does those. What does one DO?
dot: One sweeps, and one sets it all back to the beginning. I will show you.
? stage.open | (Leave the lamp on.)
dot: It is against the rules. There ought to be one on, though. They always leave one. So that it is lit.
? stage.open | (Turn it off yourself, and find the door in the dark.)
rex: Four doors. The one on the left sticks. You will be all right. It gets quite friendly, once one stops counting.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
