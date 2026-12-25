// TalesSleep.cpp - Two-Forty in the Morning: a detective who has been awake for eleven
// years over a case in which nothing was stolen. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleSleep(int& n) {
    static const char* const text[] = {
R"T(
@tale sleep | Two-Forty in the Morning | night | At the 47th Precinct there is one case that has never been taken down from the wall. There is a chair in front of it, and the chair is always warm.
@cast voight | Detective Ramona Voight | 47th Precinct | 77 | 0.76 0.80 0.94 | arms folded | Fifty-one. Has slept for about nine hours since a certain November, and can tell you which ones. Speaks quietly, like somebody who does not want to wake the furniture.
@cast desk | Sergeant Dolan | the night desk | 92 | 0.84 0.74 0.58 | paper | Has a crossword, a kettle, and the ear of the whole precinct. Has never finished the crossword. Always finishes the kettle.
@cast margaret | Margaret Pym | wife of the night watchman | 79 | 0.94 0.76 0.72 | bags | Seventy. Still lays out his gloves in November. Has a drawer with eleven postcards in it, and a theory that she has told to nobody.
@cast prout | Hallam Prout | once the manager of Seaward Savings | 94 | 0.78 0.76 0.66 | on hips | Retired early, to a house with a view of a wall. Smiles before he speaks, and never after.
@cast arthur | Arthur Pym | night watchman | 96 | 0.80 0.88 0.82 | stand | Did his round every hour for twenty-two years and was never once a minute out. One night he was.
@cast courier | Man with an envelope | Post Office, private business | 98 | 0.70 0.70 0.72 | wait | Has carried the same envelope on the same day of each month for eleven years, and has never been told what is in it. He thinks that it is seeds.
@later voight sleep.told | Slept until noon on the first of the month. Her neighbours thought that something had happened to her. Something had.
@later margaret sleep.told | Has moved the gloves to the hall table, where one can reach them.
@later arthur sleep.kept | Has a lamp in the window on the other side of the river. If you know where to look, you can see it from the walk.
@page case | The case on the wall | Arthur Pym, night watchman at Seaward Savings. He punched the clock at the vault at two in the morning, and never punched it at three. His coat, his hat and his lunch were there. The doors were locked, from the inside. Nothing had been stolen.
@page round | Four minutes | The round takes eleven minutes. By the paper strip he was at the round door at 2:36. He ought to have been at the front desk at 2:40. It is a walk of forty steps, past one room.
@page strip | The other key | At 2:38 somebody else's key went into the clock. It was a manager's key. The strip had been folded over just there, and has been in the evidence room for eleven years, with a paper clip on it.
@page gold | It was gone for one winter | There was no gold on the table in the vault that November. It was painted lead. Prout had borrowed the real bars, and by the spring he had put them back. Nobody lost a cent. That is why nobody ever looked.
@page cards | Eleven doors | Every November she gets a postcard with no name on it, and no message. It is always a picture of a door. She says that Arthur never could write a letter. He used to say that he was no good at the beginning.
@paper file ledger night | CASE 1188. PYM, A. | 2:00 punched, vault. / 2:36 punched, round door. / 3:00 not punched. / Coat, hat, one egg sandwich, eaten to the half. / Exits: locked. / Stolen: nothing. Counted twice. | R. Voight. Her first. She has written 'why' on it eleven times.
@paper cards photo night | Eleven postcards | All of them are of doors. A church door, a barn door, a door in a wall with nothing behind it. There is not a word on the backs. The postmark is always Kings. | Somebody has held each of them by the same corner
@paper receipt letter night | Received, with thanks | For Mrs M. Pym, monthly: one envelope. / The sender does not wish to be named. / The sender does not wish to be thanked. / The sender asks if she has had the chimney seen to. | It is the same handwriting as on the watchman's log
@paper letter letter night | Dear Margaret | I am no good at the beginning, so this is the middle. / I heard a noise, and I opened a door, and I have not known since then how to shut it. / I have got a chair here. It is not a very good chair. / Is the chimney all right? | A.
@msg voight round | I walked it again after you had gone. It is four minutes. It has been four minutes for eleven years. Go to bed. One of us ought to. R.V.
@msg desk mirror | She sat down in the canteen and shut her eyes for a second and we all took our shoes off. Dolan
@msg voight sleep.told | It is ten past two and I have only woken up to tell you that I was asleep. R.V.
@msg margaret sleep.write | It is nine pages. He never could find the beginning, and now nobody can find him the end. M. Pym
@msg voight sleep.kept | I took it down from the wall. I put up a calendar. It has a picture of a door on it. R.V.
@trace case | voight | cops.wall | 22-6 | You are up late. Good. It is less lonely when somebody is up late with you. | I count them. The things that he left. Coat, hat, half a sandwich. If you were going away, would you not finish the sandwich?
@trace sleep.told | plaque | cops.wall | 0-24 | A lighter square on the wall, where something used to hang. In the middle of it a small card: CLOSED. HE HAD ONLY GONE OUT. R.V.
@trace sleep.write | letter | post.boxes | 0-24 | Box 119. It used to be empty. It has got so many letters in it now that it will not shut, and the postman has written 'Good for you' on the door.
@trace sleep.kept | lamp | walk.light | 0-24 | Someone has scratched into the rail, very neatly: 2:40. LOOK ACROSS.
@trace sleep.told | arthur | walk.mid | 14-18 | We walk as far as the third bench. She says that it is my round. | I was only ever good at one thing: to be where I had said that I would be. I am trying to get back into it.
@end sleep.told | He Had Only Gone Out | She opened the door before he had knocked. She said, 'You are eleven years late, Arthur,' and he looked at his watch. The detective went home, and lay down in her coat, and heard nothing whatever until noon.
@end sleep.write | The Middle of a Letter | They write to each other. He begins in the middle, and she answers from the end. They have not met yet. She says that they are getting to it. The postman takes the first ferry on purpose.
@end sleep.kept | Two-Forty | Nobody has told her. But at two-forty every morning a lamp is lit on the other side of the river, and it is a strange thing: since then she sleeps through, with the curtain open, as if somebody was doing the round.
)T",
R"T(
@mission case | Nothing Was Stolen | desk cops.desk | 0-24 | 50 |
= Sergeant Dolan at the 47th Precinct would pay good money for somebody to talk to Detective Voight until she falls asleep.
+ Arthur Pym punched the clock at two, and never at three. His sandwich was half eaten. Detective Voight has not slept properly since.
> talk desk cops.desk | Talk to the sergeant on the desk
desk: Seven letters. 'He watches, and is not seen.'
you: Is that for me?
desk: It is for thirteen across. What can I do for you? If it is a bicycle, there is a form. If it is a neighbour, there is a longer form.
you: There is somebody sitting in the dark at the back there.
desk: That is Detective Voight. She is not on duty. She is never on duty at this hour, and she is always here. She has not slept since the November that I started. I put a cushion on that chair in the first year. She thanked me, and she put the file on it.
desk: Do me a kindness. Go and talk to her. She has told it to all of us, so often that we answer for her. She needs somebody who will say something wrong. That is how it goes with thinking, you see. You want a wall that has not been hit yet.
> talk voight cops.wall paper=file page=case | Sit down beside the detective
voight: Do not touch the string.
you: I had not seen the string.
voight: Nobody does. It goes from the vault, to the round door, to here. And then there is a pin. And the string just hangs down. I have been looking at the end of that string for eleven years.
voight: Did Dolan send you? Is it the cushion? All right. I will tell it to you, and then you will say what they all say, and then you will go.
voight: Seaward Savings. Night watchman, Arthur Pym. Twenty-two years on the round, once every hour, with a key round his neck, and at every station he puts it into a clock and it punches a paper strip. He was so punctual that the baker over the road used to put his rolls in by him.
voight: Two o'clock, vault. Punched. 2:36, the round door. Punched. And then never again. In the morning they come in, and there is a coat, and a hat, and half an egg sandwich. All of the doors were locked from the inside. And they counted everything, twice, and there was not a cent missing.
voight: It was my first one. They gave it to me because it was nothing. 'He has got a lady,' they said. 'Close it by lunch.'
? case.wrong | Perhaps he had got a lady.
voight: There. That is what they all say.
voight: He had laid out his gloves for the walk home. Right on top of left. I have been in this work for a long time, and I have known a good many men who had a lady. Not one of them ever folded his gloves for his wife.
? case.sand | Why did he not finish the sandwich?
voight: ...
voight: Say that again.
voight: They all ask about the doors. The gloves. In eleven years nobody has asked me that. He was interrupted. You do not put down half of an egg sandwich because you are leaving. You put it down because you are coming BACK.
> go bank.window | Go and look at Seaward Savings
you: It is a very quiet building. The marble is so polished that one feels one ought to whisper to one's own feet.
> go bank.round | Go down to the round door
you: The round door, and here is a small brass box on the wall, with a keyhole in it. It is one of the watchman's clocks. Nobody has taken it down. From here to the front desk one goes by a single other door. It says 'Coupon Room'.
> talk voight cops.wall | Tell her what you saw
voight: The coupon room. I have been in there. There is a table and a lamp. People take their boxes in there, and shut the door, and look at what they have got.
voight: You looked at it as if you had to clean it. I like that. The others look at it as if they had to solve it.
voight: Come back tomorrow night. We will do the round. I shall be here. I am always here. It is two-forty. Do you hear it? No. It is only that this is when I always do.
)T",
R"T(
@mission round | Forty Steps | voight cops.wall | 0-24 | 60 |
= The bank lets a detective walk through at night, if she signs for it. She would like to do it at his pace.
+ From the round door to the front desk are forty steps. There are four minutes in them that nobody can explain.
> talk voight cops.wall | Meet Detective Voight at the wall
voight: I have got his shoes on. No, not his. The same make. I wanted to hear what he heard.
voight: I have done this on my own a hundred times. And I always get it wrong, because I know where I am going to stop. I want you to do it. I shall sit upstairs with the watch, and you will go round, and you are not to run, and not to think about it. You are to be a man who has done this forty-nine thousand times and has got an egg sandwich waiting.
~voight: Vault. Coupon room. Round door. The teller's window. He never took it in another order, he told his wife that it would be like putting on your trousers over your shoes.
> round slack=1.7 page=round | Walk the round of the night watchman
& bank.vault | punch the clock at the vault
you: Tock. It still goes. It has bitten a small hole into a strip of paper that nobody has changed for eleven years.
& bank.coupons | look into the coupon room
you: A table, a lamp with a green shade, two chairs. And there is a second door, behind the curtain. It has not got a handle on this side.
& bank.round | punch the clock at the round door
you: 2:36. There is a draught. It comes from the left. There is nothing on the left but a curtain.
& bank.window | walk to the front, forty steps
you: Thirty-eight, thirty-nine, forty. It took me half of a minute, without hurrying. So he had time to go back.
> talk voight cops.wall | Compare it with her watch
voight: Half a minute. And I give him another half, for his knee. So there he is, at the desk, at 2:37, with his hand on the sandwich. He has taken two bites. I had it measured. And then he hears something. And he puts it down.
you: There is a second door in the coupon room. Behind the curtain. There is no handle on it.
voight: That is a cupboard.
voight: They told me that it was a cupboard.
voight: I wrote that down. 'Cupboard.' I was twenty-nine... no. I was forty, I only felt like it. The manager stood next to me, and he smiled, and he said, 'That is only a cupboard, Miss Voight.' And I was so busy with the 'Miss' that I wrote down the cupboard.
? round.door | Who has the handle?
voight: Hallam Prout. He was the manager. He took his pension that spring, he was fifty-four. Nobody retires at fifty-four from a bank in which nothing has happened.
? round.miss | Everybody has been called something at the wrong moment.
voight: Eleven years. Because of four letters.
voight: You are kind. I would rather that you were annoying, though, it keeps me going. Ask me who had the handle.
voight: I need the strip. The paper out of the clock. It is in the evidence room, where it has been all of this time, and I have looked at it so often that I do not see it any more. It will have to be your eyes.
)T",
R"T(
@mission strip | Bagged, Tagged | voight cops.desk | 0-24 | 60 |
= The paper strip out of the watchman's clock lies in a tin box in the evidence room. Nobody remembers the number of the lock.
+ At 2:38 there was another key in the clock. It belonged to a manager.
+[strip.now] I woke her up to tell her. She had been asleep for six minutes, and has forgiven me.
> talk voight cops.desk | Voight is standing at the desk in a borrowed coat
voight: They have moved it. They have tidied up! There are forty years of other people's bad nights in there, and somebody has put them in order of SIZE!
desk: It was a very quiet Sunday.
voight: It is a grey tin with a handle. It has a lock on it with three wheels. I put that on it myself, so that nobody should lose the clip. And I was so pleased with the number that I did not write it down, because I would never forget it.
desk: You said that it was something that he had left.
voight: Dolan, I have told you, I do not remember what I said, I was awake.
> find cops.evidence shape=box size=4 thing=a_grey_tin_box | Find the tin box in the evidence room
you: Between a stuffed pike and a trombone. 'P, for Pym. P, for please leave it alone.'
> round blind | Find out what number a tired detective would have been so pleased with
& cops.wall | read the list of what he left | On the wall, among what he had left. How many things did she count?
you: 'Coat. Hat. Half a sandwich.' She has put a number beside it, in red. Three. That is how many things he left.
& bank.round | read the number on the watchman's clock | Every clock on his round had a number on it. The last one that he ever punched was the one by the draught
you: There is a small brass plate under the keyhole: STATION 6. So that was the last one.
& drugs.grand | ask what she buys there | And one that has nothing to do with him, but all with her. The girl at the chemist's on Third Avenue would know
you: 'For sleeping? She has tried all of them. She came in and said, give me number nine again, that one at least tastes of something.' So the last one is nine.
> hand cops.evidence hand=lock code=369 page=strip | Open the tin box
~you: What he left. The last station. And the one that at least tastes of something.
you: There is the strip. It is as long as my arm. A hole at 2:00, a hole at 2:12, a hole at 2:36. And here it has been folded over, very neatly, and there is a paper clip on the fold.
you: Under the fold there is another hole. 2:38. It is a different shape. It is not round. It is a little star.
> talk voight cops.mirror | She is sitting behind the mirror, with her head against the wall
you: She is asleep. I have never seen her asleep. She looks like somebody who has put down a very heavy bag, but has kept hold of the handle.
? strip.now | (Wake her.)
voight: I was not asleep. What time is it?
you: Ten to three. There is a hole in the strip, under the fold. At 2:38. It is a star.
voight: A star is a manager's key.
voight: A STAR is a MANAGER'S key! And who put the clip on? I put the clip on! He handed it to me with the clip on, and I said, 'Thank you, Mr Prout.'
? strip.wait | (Let her sleep for a little.)
you: I sat there. A tap was dripping. Somebody went by in the corridor in his socks. After eleven minutes she said, very clearly, 'It was a star,' and opened her eyes.
voight: I dreamt that there was something under the clip.
you: There was. 2:38. It is a manager's key.
voight: You let me sleep. You had that in your hand, and you let me sleep. I do not know whether to kiss you or to arrest you.
desk: Prout lives on 31st Street. I can have him here by tomorrow noon. I shall say that it is about his parking.
)T",
R"T(
@mission mirror | About His Parking | desk cops.desk | 0-24 | 70 |
= Hallam Prout has come in about his parking. He has brought a lawyer's card, a clean handkerchief, and that smile.
+ That winter there was no gold in the vault of Seaward Savings. There were bars of painted lead, and a watchman who had picked one up.
> talk desk cops.desk | See whether he has come
desk: He is in there. He has said 'delighted' four times. He asked whether the chair had been wiped.
desk: She wants you behind the glass. She says that she knows what he looks like when he is lying, he looks polite. What she does not know is what he does when she is not looking. So watch his hands.
> watch cops.mirror prout with=voight | Stand behind the mirror. Look round whenever something moves
~prout: A cupboard. Yes. I seem to recall a cupboard. One had brooms.
~voight: And the star, Mr Prout? At 2:38?
~prout: I may have looked in. I was devoted to that bank. One could not sleep.
~voight: No. One could not.
> talk voight cops.mirror | She has come out for a glass of water
voight: Well? What did he do?
you: He smiled. And whenever you said 'the vault', he wiped his right hand. On his trousers. Only the right one.
voight: The right one.
voight: Gold does not come off on you. What does one wipe off? Paint. You wipe off PAINT.
? mirror.lead | Ask him how heavy a bar of gold is.
voight: Oh, that is good. A man who has worked with them for thirty years. He would have to say it without thinking.
? mirror.kind | Tell him that you have not slept either.
voight: Him? You want me to be nice to him?
voight: That is not stupid. He came here to be shouted at. He has got a face ready for it.
> calm voight cops.mirror with=prout | Go in with her. It must not turn into shouting: he would like nothing better
! prout: This is an outrage! I came here about my PARKING! I gave that bank thirty years!
* And at the end of them you could not sleep.
prout: No. I... that is to say. One had a good deal on one's mind.
. Your car is in a very good place.
prout: It is? Then I really do not see...
x Thieves always say that.
prout: THIEF! I should like that written down! I should like the time noted!
! voight: He folded that strip! He stood there and he handed it to me, with a clip on it, and he called me MISS!
* What would you have asked him then, if he had said 'Detective'?
voight: I would have asked... I would have asked him what was behind the curtain.
prout: The stair. It goes up to my office. I had it put in. For the winter. One would not have wanted to be seen with a... with a trolley.
. It was a long time ago.
voight: It was a WEEK ago! It has been a week ago for eleven YEARS!
x He is an old man. Let it be.
prout: I am SIXTY-FIVE!
! prout: Nothing was missing! It was counted! Twice! You can look at it, it is all there! It was always all there! By the SPRING it was all there!
* By the spring. And in November?
prout: ...
prout: It was a loan. It was only a loan. There was a horse farm. I would have it back by March, and I did have it back by March, to the ounce. Who was hurt? I ask you. Who was HURT?
. You kept very good books.
prout: Excellent books! They were the best that I ever did!
x What have you done with the body?
prout: What BODY? Good Lord! I am a BANKER!
! voight: He was. Arthur Pym was hurt. He had half a sandwich left. What happened at 2:38, Mr Prout?
* He heard the trolley. He came to see if you needed help.
prout: He held the door. He held the DOOR for me. 'Working late, Mr Prout?' he said. And one of them slipped off, and he picked it up. He was a very obliging man. And he stood there with it in one hand.
prout: One cannot hold it in one hand, you see. Not if it is gold.
. We have all night.
prout: I would rather that you did not. I have a dog.
x You will go to prison for the rest of your life.
prout: Then I do not see what I should gain by going on.
> choose cops.mirror page=gold | Let him finish
prout: He did not say a word. He put it down again on the trolley, very carefully, straight. And I told him that he had signed the book. Every night, 'Vault in order, A. Pym.' I told him that they would say that he had been in it from the start, and that they would come for his wife as well. It was not true. I believe that I even knew that it was not.
prout: I said, 'If you were not here, there would be nobody to ask.' And he looked at his hands, and he took off his key, and he hung it up. And then he went back to turn off the lamp.
? mirror.where | Where did he go?
prout: Out. By my stair. I have never asked. I should very much like to know. I have looked for him, in the street, every day, I think, he will be standing there, and he will hold the door for me.
voight: He is alive. He walked out of there. He is ALIVE. I have had him under the river for eleven years. I had him in a WALL.
)T",
R"T(
@mission cards | Eleven Doors | voight c.second.31 | 0-24 | 60 |
= Somebody has to go and see Margaret Pym. Voight has been standing outside of her house for an hour.
+ Margaret Pym gets a postcard every November, with a door on it, and an envelope every month. She has never asked the bank why it writes by hand.
+[marg.said] I told Margaret that he was alive. She said, 'I know that, dear. I only do not know where to send his gloves.'
+[marg.not] I did not tell Margaret what we knew. She gave me the gloves to take with me all the same.
> talk voight c.second.31 | Voight is on the corner, looking at a window
voight: Third floor. She has a geranium.
voight: I have been here every November. I bring a cake. We sit there, and I say, 'I am still looking,' and she says, 'I know you are, dear. Have you been eating?' And I have never known what to do with my face.
voight: I cannot go up there. If I go up there, she will look at me, and she will know. And I do not know yet what it is that I know. He is alive. And he left her. Is that good news? I have been to a great many doors with bad news. I know how one stands. How does one stand for this?
voight: She has come down. She is at the corner of 29th, by the florist, with her bag. Go and carry it for her. People will tell you anything if you have got their potatoes.
> talk margaret c.third.29 | Offer to carry Mrs Pym's shopping
margaret: How kind. It is only the potatoes. They get heavier, have you noticed? I think that it is the damp.
margaret: You have come from Ramona. She has been standing on my corner. She thinks that I cannot see her because she is behind a lamp.
margaret: She is such a nice girl. She does not sleep, you know. I tell her that Arthur was just the same when he first went on nights. You have to draw the curtain and think about a staircase.
> carry c.second.31 thing=six_pounds_of_potatoes shape=basket | Carry the bag home for her
~margaret: He always walked on the outside. By the kerb. I still leave him room. People must think that I am very fat.
~margaret: It is the pension, you see, that I can afford the good ones. The bank is so thoughtful. It comes every month, in an envelope, by hand.
> talk margaret c.second.31 paper=cards page=cards | She would like to show you something, on the doorstep
margaret: I have not shown these to Ramona. I thought that she would only put a pin in them.
you: Eleven postcards. They are all of doors.
margaret: One every year. There is nothing on the back. You see that corner? Where it is a bit soft? He holds them there. He always holds a thing by the same corner, he has worn out three hymn books.
margaret: He could never write a letter. When we were courting, he sent me an envelope with nothing in it. I said, 'Arthur, there is nothing in it,' and he said, 'I could not think how to start.'
margaret: So I think that he is somewhere where he cannot start. That is my theory. I have never told anybody. They would be so sorry for me.
? marg.said | He is alive, Mrs Pym. We think that he left so that you would be safe.
margaret: I know that he is alive, dear. Who else would ask about the chimney?
margaret: Safe? From what? I would have hit them with the pan.
margaret: Oh, the silly man. The silly, silly man. He has been standing outside of a door for eleven years, and nobody has told him that it is open.
? marg.not | Would you want to know where he is?
margaret: That is a funny question. You ask it very carefully.
margaret: I think that I would like to be asked. By him. Not by you, dear, you have got a very kind face, but it is not his.
margaret: Will you take these? They are his gloves. If you should ever be anywhere. It is right on top of left, or he gets into a muddle.
> talk voight church.sea paper=receipt | Voight is waiting in St Aldric's, by the candles. It is warm there, she says
voight: The pension.
you: By hand. In an envelope, every month.
voight: Seaward Savings has never paid a pension by hand in its life. I rang them. They do not pay her one. They stopped it, he was never dead, he was only absent. There is no pension.
voight: So who is it that asks about the chimney?
voight: It is the first of the month tomorrow. I have waited eleven years. Do you know what is odd? I yawned. Just now, when that candle went out. I have not yawned since the election.
)T",
R"T(
@mission courier | The First of the Month | voight post.window | 0-24 | 80 |
= Somebody hands in an envelope at the Post Office on the first of each month, and somebody else takes it to Mrs Pym. Voight would like to know where the money sleeps.
+ The trail of the envelope goes down to the river, and over it.
> talk voight post.window | Meet Voight in the Post Office, behind a rack of forms
voight: Do not look at me. I am filling in a customs declaration. I have declared a goat.
voight: That is him, over there, with the cap. He fetches it here from Box 119, he takes it to her door, he rings, and he goes. Then he takes the box key back to whoever gave it to him. That is where we are going.
voight: He knows me. I gave him a ticket for his lamp. He has got his van round the corner on First Avenue. You will need a car. Not too near. And do not lose him, or I shall have to start sleeping out of sheer despair.
> follow courier drive from=corner.first tour.pier | Follow the van from First Avenue
~voight: He is slowing down for a cat. I like him better already.
~voight: Do you know what I did last night? I drew the curtain, and I thought of a staircase. I got as far as the third floor.
> talk courier tour.pier | He has got out, and is feeding the gulls
courier: I know that car. You have been behind me since the bakery. I thought, there is somebody who drives nicely.
courier: Is it about the seeds?
you: What seeds?
courier: In the envelope. I shake it, and it rustles. I have always thought, it is a gentleman who has a garden, and he sends her seeds. It makes it a nice job.
? courier.seeds | Yes. It is something like that.
courier: I knew it. My wife said that it was money. I said, Jean, you have no poetry.
? courier.not | It is money. He sends her all that he can spare.
courier: Is it? Every month?
courier: That is the same thing, then. When you think about it. Something small in a paper, that goes on for years.
courier: He is on the other side. In Kings. He has a hut by the landing, he looks after the lamp there. He has never been over here once. I said to him, it is ten minutes, come across, I will buy you a pie. And he looked at the water, and he said, 'I would not know how to start.'
> sail voight from=ferry kings.house | Take the ferry to Kings with Detective Voight
~voight: I have been on the case for eleven years, and he was ten minutes away. By boat. With a snack bar.
~voight: I used to think of what I would say to him. In the first year it was, 'You are under arrest.' In the fifth, I think, it was only 'Why?'
~voight: Now I would just like to see him finish the sandwich.
~voight: It rocks. Is it supposed to rock like that? It is rather... no. I am all right. I am only resting my eyes.
> talk voight kings.house | She has gone to sleep on a bollard
you: She is sitting on a bollard with her chin on her chest. A gull is standing on her hat. I do not know which of them looks the more surprised.
voight: What? Are we there? I had such a... I was going down a staircase.
voight: You go. You go first. He would see a policeman. I have been told that I stand like one.
voight: There. That light. It is two-forty in the afternoon, and he has got it on. Who is that for?
)T",
R"T(
@mission door | Right on Top of Left | voight kings.house | 0-24 | 140 | courier
= There is a hut on the quay in Kings, with a lamp in the window. There is a man inside who does his round once every hour.
+ He had never been a minute late in twenty-two years. He was afraid that she would mention it.
> talk voight kings.house | Voight has got the gloves in her hand
voight: You take them. If I give them to him, it is evidence.
voight: I shall be on that bollard. If he runs, let him run. I only want to know which way.
> talk arthur kings.view | Talk to the man with the lamp
arthur: Mind the step. It is four and a half. Everybody thinks that it is five.
you: You keep a good light.
arthur: Every hour. I go down there to the end, and I look at the ropes, and I come back. Nobody has asked me to. It is only that I would not know what to do with my feet.
arthur: You have been sent. Is it Mr Prout? I have not said anything. You can tell him that I have not said a word.
you: Mr Prout has said it all himself. It is eleven years ago, Mr Pym. Nobody is looking for you, except for somebody who cannot sleep.
arthur: It is over?
arthur: He said that they would come for Margaret. I had signed the book, do you see. 'Vault in order.' I had always signed it. I never lifted one. I ought to have lifted one, that is what I was there for.
> choose kings.view | Hand him the gloves
you: Right on top of left.
arthur: Oh.
arthur: She has darned the thumb.
arthur: That is new. That is new wool. She has darned it THIS year.
? door.sorry | She leaves you room on the pavement. On the outside.
arthur: She still does that?
arthur: I leave her the window. In the hut. There is a chair, and I sit on the other one, so that she can have the window. I say, 'There goes the 3:10, Margaret.' It is a very silly thing for a grown man.
? door.hit | She says that she would have hit them with the pan.
arthur: She would, too. She has got a very good arm. I never thought of that.
arthur: I lay there, and I thought about lawyers, and about prison, and what it would cost. And I never once thought about the PAN.
> calm voight kings.view with=arthur | Voight has got up from her bollard
! voight: Eleven YEARS! You were ten minutes away! There is a SNACK BAR!
* This is the detective who looked for you, Mr Pym. She is the one who never stopped.
arthur: You are the one with the cakes. I saw you. I came as far as the ferry house, the first November. You were ringing at her door, with a box. I thought, that is good, then, somebody is coming.
. It is a very nice view from here.
voight: I do not want a VIEW! I have had a view! It was a piece of STRING!
x You could at least have finished the sandwich.
arthur: I have thought about that sandwich a good deal.
! arthur: I did not want to make any trouble. I thought that it would all just close up. Like water. Who misses a night watchman?
* Forty people. A baker had to buy a clock.
arthur: The baker did? Over the road? Old Lenz?
voight: He was late with the rolls for a month. He told me that he had not known what it was that had stopped.
. People forget, after a time.
arthur: That is what I had been counting on. It was only that I did not manage it.
x She did. Your wife did. How could you do that to her?
arthur: I do not know. I have been trying to write it down for eleven years. I have got as far as 'Dear'.
! voight: I wrote down 'cupboard'! I stood in front of the door that you had gone out by, and I wrote down CUPBOARD! I have been awake for four thousand nights, because I could not forgive myself for whatever it was that I had not seen!
* She found the star, Arthur. In the end it was she who found it.
arthur: The key? You found that? Under the fold? I thought that somebody would. I put the lamp off, so that they would go and look at the lamp.
voight: You LEFT me a clue?
arthur: I turned off the lamp. I never turned off that lamp. In twenty-two years.
voight: It says so in the file. 'Lamp: off.' I read it four hundred times. I thought that it was tidy of you.
. It is all over now.
voight: Is it? How does one tell?
x You were very young.
voight: I was FORTY!
arthur: You look tired, Miss... no. Detective. I beg your pardon.
voight: What did you say?
arthur: Detective. Would you like to sit down? It is not a very good chair. It is by the window.
> choose kings.view paper=letter | Arthur has fetched a sheet of paper. There is one word on it
arthur: You know her. You have carried her potatoes. What do I do now? I have got a boat every half hour, and I have let every one of them go for eleven years. I am quite good at it.
? sleep.told | Get on the next one. Do not think of the beginning. She will do that.
arthur: Now? In this coat?
voight: I shall come with you. I will stand behind the lamp post. She likes to pretend that she cannot see me.
? sleep.write | Begin in the middle. She will write back to you from there.
arthur: In the middle. 'I heard a noise, and I opened a door.' Is that how one does it? Then you do not need the beginning at all!
voight: Box 119. I shall take the first one across myself. I have never delivered anything that I looked forward to.
? sleep.kept | Leave the lamp on, at two-forty. She keeps her curtain open. Perhaps that is enough for now.
arthur: She would see it, from the third floor. If I were to put it on the end of the quay. Would she know?
you: She knew about the chimney.
arthur: Not yet, then. I am not brave. But I could be punctual.
> sail voight from=kings.house ferry | Take the ferry home
~voight: I thought that I would feel something. A door closing, or a trumpet. It is only... quiet. Is it always so quiet? In here?
~voight: You said something wrong. On the first night. You said, why did he not finish the sandwich? I had needed a wall, and you were a window.
~voight: Dolan has got the crossword. Thirteen across. 'He watches, and is not seen.' It is seven letters. It is 'husband'.
> talk margaret c.second.31 | There is still somebody who has to be spoken to
margaret[sleep.told]: Do not say anything. I saw you come round the corner, and I counted. One of you is walking on the outside.
margaret[sleep.told]: I have put the kettle on. And the egg. There was always the half of a sandwich owing.
margaret[sleep.write]: What is this? 'So this is the middle.' That is his 'm'. He makes it like a gate.
margaret[sleep.write]: Would you sit down with me, while I read it? No, not close. Only so that there is somebody in the room. It is a very long time since there was so much of him.
margaret[sleep.kept]: You have not got the gloves with you any more.
margaret[sleep.kept]: I will not ask. But there was a light, last night, over there, at the end of the water. It came on at two-forty, and it went out at three. And I said, 'There he goes.' And then I went to sleep.
> wait cops.wall voight hours=2-5 | Sit with Voight in front of the empty wall until two-forty
~desk: I have taken the bell off the telephone. I have told the drunks to sing quietly.
~voight: What is it now? Twenty to three. That is when I always... that is when I...
you: She is asleep. She has got the end of the string in her hand. Dolan has come in on his toes, in his socks, with a cushion. Nobody has said a word. The whole of the 47th Precinct is walking about in its socks.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
