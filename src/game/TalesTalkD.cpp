// TalesTalkD.cpp - a second round of small talk for all twelve tales: other places, other hours,
// and what has happened since. See TalesTalkA.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleTalkD(int& n) {
    static const char* const text[] = {
R"T(
@on horn
@talk glasses,!evidence | orla | cafe.drip | 8-9
orla: I am on the early shift. I have to be there before the film wakes up.
you: Does film sleep?
orla: It curls. If you leave it by itself, then it curls up. You have to unroll it now and then, and let it see something.
orla: I had a boy from upstairs yesterday. He said, 'It is all going to be on a chip, Miss Dace, about so big.' And I said, where will you write on it?
orla: You see, they write on the tins. The old cutters. There is one that says, 'Here is where Betty laughed.' It is a programme about drains.
@talk pawned,!tape | mo | market.coffee | 7-9
mo: Two sugars. If anybody asks, one.
you: You are up early, for a man with a bar.
mo: I am up LATE. This is still yesterday. I go home when the coffee man starts to look like a person.
mo: I will tell you what I did. I moved the glasses. Del keeps them in rows, by how they sound. I did not know. I put the tall ones in front, because it looks nice.
mo: He did not say a word. He came in, and he stood there, and he put his hand on his heart. Like somebody who has found his mother with a haircut.
mo: I have put them back. I had to do it by EAR. It took me until five.
@talk tape,!thursday | kit | mouth.terminal | 20-22
kit: Do not stand there, you are in my echo.
you: Is it any good, this one?
kit: It is a wet one. It makes you sound as if you were sorry. If I want to sound cheerful I have to go up to 33rd Street.
kit: You know what people do? They get their money out, and then they look to see if anyone is watching. Then they put it in. If no one is watching, they put it away again.
kit: But there was one woman who just stood there. With a bag of oranges. Right to the end. She had not got any money. She gave me an orange, and she said, 'Do not rush, love. It is not going anywhere.'
kit: I have been thinking about that. I played it a bit slower today. It was horrible. I could hear all of it.
@talk evidence,!thursday | serge | cops.lost | 9-17
serge: Good day. Umbrella? No. You are the trumpet.
you: How is business?
serge: Slow. I had a man here who had lost his temper. In a shop. He wanted to know if anybody had handed it in.
serge: I have been thinking about that music. I went home, and I said to my wife, 'I have heard a piece with a hole in it.' And she said, 'Which part of you did it remind you of?'
serge: Thirty years we have been married. She has never once let one go by.
serge: I have bought the record. We have not got anything to play it on. We have put it on the shelf, and we look at it.
@talk evidence,!thursday | ines | church.choir | 10-12
ines: I am not singing. I am listening to the room. It is the best one in the city. You drop a pencil, and it says 'Amen'.
you: Did somebody tell you about the police station?
ines: The sergeant told the constable. The constable told his mother. His mother does my hair.
ines: He played my bars as well. Did you notice that? In the middle. It is where the piano answers him. He left room for it. In a police station, for a piano that was not there.
ines: Seven years. I should like to hit him with something. Something soft. A sofa.
ines: Do not tell him that I know. He will want to tell me himself, and it is going to take him about a week.
@talk horn.stage | del | market.fish | 7-9
del: Whitefish. For my landlady. She has started to leave the door open when I practise.
del: I used to think that you had to be brave, you know. That there were people who got up there and were not afraid. I asked Ines. She is sick in a bucket every night. Has been since 1980. I have WASHED that bucket.
you: And you?
del: I share it now.
@talk horn.river | del | terminal.oyster | 12-14
del: Sit down. Have a cracker. It is the only thing here that I can afford, and they are free.
del: A tug went by this morning. And he gave me two on the horn, and he waited. I think that he had been working up to it. It was a D, more or less.
del: So I gave him the third. And he went off under the bridge, and I could hear that he was pleased.
del: That is the biggest band that I have ever played in. It weighs three hundred tons.
)T",
R"T(
@on crier
@talk round,!colin | hattie | market.brine | 8-10
hattie: Do you call that a pickle? I shall be writing about this.
you: You write in every week, Mrs Bloom.
hattie: SOMEBODY has to! If nobody complains, they get slack! My mother complained about the Crier, and her mother complained about it before her. We have got one of hers in a frame. 'Sirs, your weather was wrong.'
hattie: I had the flu in February. I missed a week. And Mr Sloane came round to the shop, in both of his cardigans, and he stood there, and he said, 'Was it all RIGHT, then?' He looked quite ill.
hattie: So I found him a comma.
@talk whale,!last | nessa | library.maps | 9-11
nessa: Shh. I am asleep. No, I am not. What day is it?
you: What are you looking for?
nessa: The hydrant. There is a plan. I want to know who put it there, in 1911, and what he was called, and if he had a dog. Mr Sloane says that everything on this avenue was somebody's Tuesday.
nessa: I had an offer, you know. From a proper paper. They have got a canteen. I went to look at it. There was a man there who writes about 'the housing sector'. I asked him which house.
nessa: He thought that I was joking. He laughed, and he showed me the lift.
nessa: I have not told Bertram. He would be so nice about it that I should have to go.
@talk type,!last | law | court.rotunda | 10-12
law: I can give you four minutes. After that you are a quarter of an hour.
you: Do you like your work?
law: That is a very expensive question. I have never been asked it. I shall have to look it up.
law: I read the small print. That is what I do. All day long I read what people hope that nobody is going to read. And at home I take my glasses off, and my wife says, 'Good evening, dear,' and I look for the exception.
law: That small newspaper has got none. Small print. I went through it twice. What it says on the front is what it says on the back. It gave me quite a turn.
@talk error,!last | ferris | cinema | 17-20
ferris: Are you going in? It is the one with the horse. I shall not tell you. But he comes back.
you: How was Friday?
ferris: Nineteen! There were nineteen of them, on the stairs! I had one cup! They passed it along! There was a man there whom I owe money, and he had come to say that I need not!
ferris: They had all said such nice things about me, you see. At the time. In 1991. And now they had got to look me in the face. Nobody knew where to put his hands.
ferris: And there were some slippers. In a parcel. There was no letter in it. Only they had been worn in a little, so that they should not pinch.
@talk error,!colin | sloane | church.notices | 12-14
sloane: I read these every day. It is the opposition.
sloane: 'The jumble sale will be on Saturday. The jumble will be what is left from last year.' Look at that! Not a word too many! Whoever wrote that could have been a great newspaperman.
you: How is Mr Toomey?
sloane: He has written in to complain. About the crossword. My first letter from beyond the grave, and he says that nine down was unfair.
sloane: It WAS unfair. I have told him so.
@talk crier.shops | wendell | bar.brass | 17-19
wendell: SIT DOWN! I AM ONLY WHISPERING!
wendell: SEVENTEEN SHOPS! THEY COME IN AND THEY WANT TO SEE HER! THE BUTCHER BROUGHT HER A FLOWER! I SAID, SHE IS A PRESS! HE SAID, 'I KNOW, BUT STILL!'
wendell: She has not jammed once. Not once. She likes a bit of company. I had thought that it was the oil.
@talk crier.school | colin | school.beans | 15-17
colin: I have come to sharpen the pencils. It is only Wednesdays. I am not staying.
colin: One of them asked me what I do. I said that I own eleven newspapers. And she said, 'What is in them?' And I told her. And she said, 'No, but what is IN them?'
colin: She is nine. I have offered her a job. She says that she has already got one.
)T",
R"T(
@on house
@talk sign,!hotel | teo | church.choir | 9-11
teo: The organ. Third pipe from the end. He has a cold.
you: Do you do organs as well?
teo: I do anything that can be out of tune. I did a door once. For a couple. It went 'eee' whenever he came home. She said that she could not stand the note.
teo: I got it down to a G. And they were happy for a year or two, and then it was not the door.
teo: At Number 44 there is a stair, the eleventh. It says 'mi'. Everybody knows it. If somebody comes home late and wants to be quiet, then he steps over it. So one hears a gap. And one thinks, ah, there is Bo.
@talk boiler,!hotel | bo | market.meat | 7-9
bo: I am not buying. It is only that I carried her fridge once, and she likes to know how it is.
you: How does one carry a fridge?
bo: You must not look at it. You put your arms round it, and you think about something else. I think about my gran. She was about the same size.
bo: People get cross when they are moving. They shout about the lamp. It is not about the lamp. I had a man sit down on the stairs, and he had a shoe in his hand, a little one, and he said, 'Where does this go?'
bo: I said, that goes in the front, with me. And I held it on my knee, the whole of the way.
@talk deed,!lune | vane | c.44.far | 12-14
vane: You down there! With the shoes! What are they selling, at the corner?
you: Chestnuts, Miss Vane!
vane: Then it is autumn. Nobody tells me! One sees the tree, but the tree is a liar, it was yellow all through July.
vane: I shall let the basket down. I want four. Not five. If there are five, then there is always one left over, and one thinks about it.
vane: What do they say about me, in the street? Do they say that I am mad?
you: They say that you have the best view.
vane: How very tactful. I was in love with a man who was tactful. It took me until 1951 to find out that he had left.
@talk door,!court | slate | c.west.28 | 17-20
slate: You gave me a turn. I have not got anything. Look. No door.
you: How is your mother?
slate: She has made me take my blanket back. She says that she wants to be cold the honest way.
slate: I did not start with doors. I had a van. I used to put them IN. I was good. You hang a door right, and it shuts with one finger, like an eyelid. And then this Pell says, there is more money in the other direction.
slate: It is quicker, too. That is what is so horrible. A day to hang one, and four minutes to have it off. I would not have thought that it would be so quick.
@talk lune,!court | vane | stage.foyer | 11-13
vane: Mr Tarrant has gone for the car. He has not got a car. He likes me to think that he has.
you: Again, Miss Vane?
vane: It is Wednesday. One came on Wednesdays. I sit here, and I look at the people who are looking at their watches. I say to them, 'He will come, my dear.' It is quite often true.
vane: There is a young man here who does the doors, and he has asked me what one did with one's hands. In a waltz. I said that one had to give them to somebody. He had never looked at it in that way.
vane: I had thought that it would all be gone. And it is only wearing different hats.
@talk hotel,!court | crewe | church.sea | 16-18
crewe: I am out of the rain. That is all.
you: It is not raining.
crewe: No.
crewe: He was a stoker. My father. On the boats, and after that in a school, and in between he was nothing. I remember his hands. They were never quite clean, and he used to hold a cup as if it was somebody else's.
crewe: I have nine boilers. I have never been to look at a single one of them. I sign for them. I thought that this was the point of having them.
crewe: If you tell anybody that you saw me here, I shall put up your rent.
@talk house.stay | pell | wash.sun | 10-12
pell: I am washing my own shirts. It was Mrs Brandt's idea. She says that a person ought to have seen it go round.
pell: I live in the third flat now. I filled in a form, and I was accepted. By myself. I have not been so nervous in years.
pell: On Friday somebody knocked, and there was a plate with a cloth on it. There was no covering letter.
@talk house.ours | bo | plaza.door | 9-11
bo: I am on the committee. For moths. No, for stairs. But I brought up moths.
bo: I have to say 'we'. It is terribly hard. 'We have decided on a bulb.' I said it to the man in the shop, and I went red all over. He thought that I was a king.
@talk house.gone | vane | museum.sea | 13-15
vane: Mr Tarrant is counting the stairs. They have a great many, and he wants to be sure.
vane: One sits, and one looks at the sea. It is all quite flat, and nobody is in it. At Number 44 I had an entire street. Here I have a tree, and a man with a dog.
vane: He looked up yesterday. The man. The dog had done it first. So that is a beginning.
)T",
R"T(
@on chess
@talk board,!professor | pia | terminal.board | 16-18
pia: It is my best place! Look! All of the letters fall over, and then it is Chicago!
you: Are you going somewhere?
pia: No! I am guessing! The 5:14 always goes from the same place as the 4:02, unless it is late, and if it is late then it takes the place of the one from Albany. So Albany has to move, and THAT makes the milk train cross. I can see it all go click click click.
pia: The man in the hat asked me how I knew. I told him. He wrote it down. He said that they pay somebody for that.
pia: Do not tell Grandpa. He thinks that I like the ice cream.
@talk notebook,!white | iggy | church.bells | 10-12
iggy: A hundred and eleven steps. I counted. My knees counted as well.
you: What do you do up here?
iggy: I look for my route. There. You see the roof with the washing? Left at that. I drove past that house for thirty-four years, and I never knew that they had a garden on it.
iggy: I brought Lucia up here when she was small. She looked down. And she said, 'Papa, they all go where they want, and it still comes out right.' She was six.
iggy: I ought to have written that down. I have got ninety-two of her games in a book, and I did not write down that.
@talk professor,!open | clerk | hotel.coats | 9-11
clerk: The Professor does not know that I am sitting down. If he comes, I was looking for a pin.
you: Have you been with him for long?
clerk: Twenty years. I have a drawer. There is a card in it for each of them. For their birthdays. He signs them, he thinks that they are invoices.
clerk: They write back to me. Not to him. One has got twins. One of them drives a crane, up on the docks. He says that it is the same thing, only the pieces are larger, and nobody shuts his mouth and looks at you.
clerk: I read those out at supper. To my cat. I did once leave one of them on his desk. He had corrected the date.
@talk open,!white | bell | park.boathouse | 15-17
bell: Thirty-one children, nine boats, and no wind. They have all been told to sit down. I can see eleven who are standing up.
you: Is Pia with them?
bell: She is in number four. She is at the oars. They have been going round in a circle for half an hour, and I have never heard so much noise come out of one boat.
bell: She put her hand up on Monday. She said, 'I do not understand it.' It was fractions. And I looked at her, and she was BEAMING.
bell: She understood it perfectly. She only wanted to try out what it was like. She said that it was very comfortable, and that everybody was so nice about it.
@talk bad,!open | eddie | church.sea | 9-11
eddie: One a week. For my wife. I take my time over it.
you: I heard that you met Pia's question.
eddie: 'Eddie, what do you do when you have lost?' I had to think. She waited. She is very good at that, for eleven. It was nearly dark.
eddie: I said, you set them up again. She said, 'Is that all?' And I said, well, you do not do it straight away. First you hold the king for a bit.
eddie: And she did not write it down. She just nodded. I think that was the best move that I have made all year.
@talk open,!white | clerk | post.window | 14-16
clerk: Eleven cards. It is nobody's birthday. He asked me for the addresses.
you: The Professor?
clerk: He came in, and stood in front of my drawer. He said, 'You have. Been doing this. For me.' I thought that it was my notice.
clerk: He has written them himself. They all say the same. 'I hope. That you are. Well.' It took him the whole of the weekend. I found four that he had thrown away, because they had got too long.
@talk chess.park | lucia | park.gate | 7-9
lucia: I am on my way home from work. It is not on my way.
lucia: I have a game going with Eddie. I do a move on my way in, and he does one while I am out. I said to him that it was only until the weather changes.
lucia: It is a quite ordinary position. There is nothing at all in it. I thought about it for the whole of the night, and I was not afraid once.
@talk chess.academy | bell | school.class | 14-16
bell: That is her peg. I have left it. They have been quite good about it. Somebody has hung a boat on it.
bell: She has written to the whole class. 'Dear everybody, there is a girl here who is better than me. It is wonderful. I shall catch her by Easter.'
)T",
R"T(
@on tunnel
@talk tin,!small | hob | mouth.uptown | 6-8
hob: Mind the bucket. It has got a fish in it. I am looking after it for somebody.
you: Somebody left a fish on the train?
hob: In a bag. With water in it. It was on the seat, by the window. It was looking out.
hob: You would be surprised what goes about by itself down there. There is a pigeon who gets on at Cathedral, and off at Hamilton Green. He never flies it. I asked Vera, and she says that there is nothing about it in the rules.
hob: I give it all back, if I can. There was only one thing that I kept. It was a note. It said, 'I am in the last carriage.' I thought, somebody ought to go and look, now and then.
@talk small,!inspector | gus | market.tuns | 14-16
gus: You feel that? Here, with the flat of the hand. That is the 2:20. She is nine metres under those barrels.
you: Do you know all of them?
gus: You hear if there is rock over it, or only clay. Clay is like a fat man. He says 'uff', and it is over. Rock tells everybody.
gus: I met my wife through a wall. Did Vera tell you? We were cutting under a laundry, and somebody banged on the floor with a broom. So I banged back. So she banged. That went on for a fortnight.
gus: And I went up the ladder, on the Friday, I had washed one hand. And there she was with that broom. She said, 'You are late.'
@talk tiles,!walter | roz | terminal.clock | 18-20
roz: I am waiting for no one. I like to do it here, because one is in such good company.
you: And what did you have me down for?
roz: I do not tell. You will leave something behind one day, and then I shall say, 'I knew it.'
roz: I can tell you what I got wrong. There was a gentleman, all in grey, and I had him down for an umbrella. Black. And he comes to my window and he says, very quietly, 'I believe that you have my kite.'
roz: It was a dragon. It had a tail four metres long. I had to look away, or I would have proposed to him.
@talk inspector,!walter | vera | drugs.grand | 17-19
vera: Hand cream. The largest one that they have got. It is for both of us, he uses mine, and then he says that he does not.
you: You have got his hands.
vera: Everybody says that. I used to sit on them, at school. I would push the ticket out with one finger, so that nobody should see.
vera: And then I went down to look at his little station. And he said, 'You do that lamp, I am too clumsy.' It is as big as a pea. And I did it. They knew how. My hands knew how, and nobody had told me!
vera: I have done nine of them now. I leave them out on the counter these days. My hands, I mean. A man said that they were strong. I gave him his change twice.
@talk walter,!flood | tate | sub.church | 11-13
tate: I am measuring a gap. It is just as it was. They mostly are.
you: You did not write anything about the lamps.
tate: I wrote that everything was sound. It was. I heard it. There was a small one, it went over the points, and it said 'tick-a-tick'.
tate: I have inspected eleven hundred rooms. One opens the door, one looks, there is a pipe. In all those years I have only been waiting for one of them to have something in it.
tate: I did go back. In my own time. I had put a cushion in my bag. Mr Moravec asked me if I would like to be the signal.
@talk flood | nell | market.flowers | 8-10
nell: I will have those. No. What are the small ones called, that look surprised?
you: You were very quick with those sandbags, Mrs Ames.
nell: I was not going to have him get his feet wet. He never had a decent pair of boots. The company said that they were on their way.
nell: That was the first time that I have ever been cross with that tunnel to its face. I stood there, up to here, and I shouted at it. And Gus shouted too. We both shouted, and it was such a relief.
nell: One is so polite with a grave.
)T",
R"T(
@on cook
@talk market,!card | hal | park.bandstand | 14-16
hal: They play here on Sundays. It is Thursday. I like to get a good seat.
you: What did you do in the company?
hal: I was the last one out. It was not a rank. It was only that somebody had to be. You stand in the door, and you count the backs. And when you have got them all, then you go too.
hal: That is why I stay in for the washing-up. I have only just worked that out.
@talk salt,!ladle | mags | wash.sun | 14-16
mags: Nine aprons, eleven cloths, and something of Ruben's that I am not going to ask about.
you: Do you ever sit down, Mags?
mags: I am sitting now! It is because of the drier. If I am not looking at it then it stops.
mags: I tried the salt again this morning. You put a bit on your tongue. I know that it is there. It is like when there is somebody in the next room, and they are being very quiet, so as not to disturb you.
mags: Do not look like that. I have got a nose like an old coat, but I can hear if an onion is done. There is not one person in that house who can hear an onion.
@talk docks,!tray | june | baths.pool | 6-8
june: Forty lengths! Before breakfast! And then breakfast! And then the other breakfast!
you: You carried those bowls well, at the docks.
june: I was frightened. Not of the fire. There was a man who sat down on the kerb, he was grey all over, and I gave him the soup, and he could not hold the spoon. It was the Captain.
june: And I did not know what one does. So I sat down, and I said, 'It has got barley in it.' I just told him what was in it. All of it. One thing after the other. And after a bit he said, 'And carrots.' And then he could.
@talk card,!ninth | ruben | wash.sun | 21-23
ruben: I am hiding. There is a form.
you: What sort of form?
ruben: 'State your reasons.' For keeping a cook. There is a box for it, it is so big. I have been carrying it about since Monday.
ruben: I have written, 'Because they come back for lunch.' And I crossed it out, it sounds like a joke. And it is not one. I have seen a man go down a stair that was not there any more, and he told me afterwards that he had thought, it is Tuesday, it is pie.
ruben: Where do I put that? There is no box for pie.
@talk ladle,!ninth | boy | park.court | 15-18
boy: I am not a spy. That was business.
you: Who are you for now?
boy: Mags. She gives you the pot to scrape. My uncle gives you the pot to WASH.
boy: He is not so bad. He cried, you know. When she won. He went behind the engine, and he said that it was the chili. But he had not got any chili.
boy: I know what she puts in it. In the stew. I was under the table for the whole of it. I am not going to tell you. It would cost you a dollar. And anyway, it was only that she stopped, and looked at who was there.
@talk tray,!ninth | griff | market.roots | 7-9
griff: I am buying a carrot. A person can buy a carrot.
you: It is a long way from Engine 12.
griff: They snap better here. All right. She TOLD me that they snap better here. We are on speaking terms. On carrots.
griff: They want to do it to all of us, you know. The trays. I put on my good jacket, and I went down to the City, and I put a bowl of mine on the counter. I said, 'You put a lid on THAT.'
griff: They had to open the windows. There is a man there who has not blinked since. I believe that they are looking into it.
@talk cook.stay | mags | museum.wax | 14-16
mags: June has sent me. It is my afternoon off. I did not know that I had one. I have twenty-six years of them somewhere.
mags: Look at that ham! He has got the light right, on the fat. You can tell that he was hungry, and had to finish it first.
mags: I could smell that. Just for a second. Do not say anything. It was paint, I dare say.
@talk cook.stall | june | fire.door | 9-11
june: It is my week for the kitchen! I made eggs. They were quite nice eggs. They were a bit like shoes.
june: Nobody said anything. The Captain ate all of his, and then he rang up Mags, and he just held the telephone over the pan.
)T",
R"T(
@on cab
@talk monday,!friday | sol | market.brine | 11-13
sol: Half sour. The other half I bring myself.
you: How many years have you been coming here?
sol: Forty-four. I used to stop out there, with the lamp off, and he would throw me one through the window. In a paper. One time there was a fare in the back, an ambassador of something, and it hit him here.
sol: He ate it! He said that it was the only thing in the whole country that anybody had given him without a speech.
sol: You want to know a town, look at who throws you things.
@talk things,!saturday | manny | bank.window | 9-11
manny: I am paying in. It is for him. He does not know. He thinks that the badge comes with a pension. It comes with a pin.
you: You could tell him.
manny: I DID tell him. I said, 'Uncle Sol, have you made provision?' And he said, 'I have got a sandwich.'
manny: When I was eight, my dad was not around, and he used to pick me up from school, in the cab. With the light off. He lost the whole of the four o'clock trade. He never said so. I worked it out last year. On a spreadsheet.
manny: It comes to thirty-one thousand dollars. I do not know who I am supposed to pay.
@talk fare,!saturday | dinah | wash.sun | 21-23
dinah: Go on. Say something. I am trying to guess what you look like. No, I know that I can see you. I am out of practice.
you: Is it your night off?
dinah: I have two a month. I do not know what to do with them. I sit in here, because it hums.
dinah: You get to know people by how they press the button. Ozzie presses it like a doorbell. There was one who used to press it and not say anything. I would say, 'Car nineteen, I hear you.' And he would say, 'That is all right, then.' That was his wife's year.
dinah: Sol presses it twice. It is to wake it up, he says. I am going to miss that. The click before the click.
@talk thursday,!sunday | step | ward.chapel | 19-21
step: I do not come to pray. It is quiet, and it is near to the lift.
you: Congratulations, Mr Stepnik.
step: She has got hold of my finger. She has a grip like a vice. I sell vices, I know what I am talking about.
step: I ran, when Faye came. And I ran away from paying for it. And this time I sat in the back, and I had the right money in my hand for the whole of the way, it was wet through. And he would not take it! He said, 'You have been paying it for thirty years.'
step: I have put it in an envelope for her. Two dollars and forty cents. When she is grown up, I am going to tell her what it cost.
@talk friday,!sunday | ozzie | diner.spoon | 1-4
ozzie: This is lunch. Do not say 'breakfast', you will confuse the egg.
you: Quiet night?
ozzie: It is the hour of the shoes. From one until three. They get in, and they have got them in their hands. It is ladies, mostly. There was one judge.
ozzie: Nobody lies with his shoes off. I have heard things that ought to be on a stone. A woman said to me, on Tenth, 'I was so busy being right.' And then she said, 'Just here is fine.'
@talk sunday | faye | park.pond | 14-16
faye: This is Marigold. She has met a duck. She did not think much of it.
you: How is your husband?
faye: He got in on Tuesday, in a helicopter, with a beard. She looked at him, and she looked at me, as if to say, 'Is that ours?'
faye: We came home from the ward in a yellow cab. And do you know, there was not one of them who would let us pay. There were four, one after the other. They have got her name up in the garage. It has got a frame. It says, 'Fare Number One.'
)T",
R"T(
@on roof
@talk soil,!bees | pip | cafe.crane | 6-8
pip: They give me the grounds! For nothing! I have got a whole sack of it, and it is still warm, it is like carrying a dog.
you: Do tomatoes like coffee?
pip: They like what is left over. That is the thing with earth, all of it is what was left over. Leaves, and eggshells, and a mouse now and then. It does not throw anything away. It just waits until it is something else.
pip: I washed windows on the bank yesterday, and there were forty people behind the glass, and one of them had a cactus. We looked at each other. Me and the cactus.
@talk bees,!lease | okoro | church.notices | 9-11
okoro: I am putting up a card. 'Peppers. Ask at the window.' I shall not write which window. Those who need it are going to know.
you: You are never wrong about the rain. How do you do it?
okoro: I ask my knee. My mother asked her elbow. It is a matter of who is the oldest in the house.
okoro: The man on the radio has got a satellite. He said 'fine and dry'. I closed my window, and I sat down behind it with a cup of tea, and I watched the entire street find out.
@talk seeds,!frost | tilda | plaza.model | 13-15
tilda: That one is leaning. By one half of a degree. It is only cardboard. But I do not like to leave it by itself.
you: Do you work here?
tilda: No. I worked out one of the beams. In the cellar. Nobody has ever seen it, they put a ceiling in front. It holds up nine floors, and a swimming bath.
tilda: I go down there on its birthday. I put my hand on it. It is a perfectly rational thing to do. One feels for vibration.
@talk rain,!ripe | crumb | shop.hardware | 14-17
crumb: I want a rose. For a can. Not the flower, the thing with the holes in.
you: Is that for the roof, Mr Crumb?
crumb: It is for the marble. It wants a finer spray.
crumb: It comes out of the ordinary one like a slap. They are only small. You would not like it either, first thing in the morning, on the head.
crumb: The brass one. No. The better one. I have not bought anything for eleven years, I may as well see what it feels like.
@talk rain,!ripe | pip | church.bells | 13-15
pip: I am doing the louvres. From the outside. You are allowed to be as high as this if you have got a bucket.
pip: I found his bell. Osgood's. The third one. It has got a name on it, they all have. It is called 'Patience'. It weighs as much as eleven baths.
you: Did you ring it?
pip: I gave it a bit of a push, with one finger. It did not say anything for ever so long. And then it went 'mm'.
@talk frost,!lease | bram | market.eggs | 8-10
bram: I have brought some honey. She gives me eggs for it. Neither of us has any use for a till.
you: Is that from the roof?
bram: It is a little early. It is about a spoonful. It has been told off by a peppermint. Hold it on your tongue. There. That is Eighth Avenue. That is Mrs Okoro's fire escape. And that, at the back of it, is a lime tree which nobody has ever noticed.
bram: They know every flower between the two rivers, and they have never seen a map. I showed them one. They sat down on the park.
@talk ripe | delphine | market.roots | 10-12
delphine: Those are not tomatoes. Those are red. It is not the same thing.
delphine: I have been spoilt. I had one on a Tuesday, with salt, standing up, in my good shoes, and it ran down as far as the elbow. And I thought, I have been selling people olives for nine years, and I have never asked one of them if they were hungry.
you: How are the Fridays?
delphine: I turned my chair round. Mine, by the rail. That is all that I have done. There is a river, did you know? Nobody had told me that one could see the river.
)T",
R"T(
@on sleep
@talk case,!cards | voight | market.fish | 6-8
voight: They start at four. I like to see somebody who is supposed to be awake.
you: Any better?
voight: I had eleven minutes. On the bus. I dreamt that I was on the bus.
voight: He lets me sit on that box, behind the ice. He does not ask. He says, 'That is a hake.' And I say, 'Is it?' And that is as good a conversation as I have all day. No one has ever lied to me about a hake.
@talk round,!mirror | margaret | wash.sun | 14-16
margaret: Two sheets, two pillow cases. One of them is quite clean. I do it along with the other one, so that they should wear out together.
you: How long were you married?
margaret: Forty-one years. Are. One loses count of the grammar.
margaret: He was home from seven in the morning, and I went off to the school at eight. So we had the one hour. I used to say, 'We have had one hour a day, Arthur.' And he would work it out, on the edge of the newspaper. He said that it came to a year and eight months. He said that it was the best year and eight months that he had ever heard of.
@talk strip,!courier | desk | gym.southpaw | 17-19
desk: I am only holding the bag. For my nephew. He hits it, and I think about seven across.
you: What is it?
desk: 'It is always open when it is dark.' Four letters. I had 'moon'. It does not fit with the giraffe.
desk: It came to me at three in the morning, there was a lad sitting there, he had run away from home with a rucksack and a rabbit. And he looked up at the lamp, over the door. I thought, 'desk'.
desk: I did not write it in. I have been at it since March, I did not want it to be over.
@talk mirror,!courier | prout | park.pond | 7-9
prout: I give them bread. They come at once. They have no idea who I am.
you: Did you sleep?
prout: Oh, I have always slept. That is what is so dreadful. I slept like a child. For eleven years. She told me that she had not, and I went home, and I lay down, and I thought, how can I, and I was gone.
prout: I put his wages up. After the first year. Without telling anyone. I believe that I thought, well, there we are, then. As if there was a sum of money that would be the right one.
prout: That small brown one does not come. The others all do. She just looks.
@talk courier,!door | voight | ferry.south | 18-20
voight: One can see it from here. The lamp. I had thought that it was a buoy.
you: Are you going to go over?
voight: Tomorrow. I have been saying so since yesterday. I am a policewoman, I have knocked at doors with somebody behind them who had an axe. And there is an old man in there with a kettle.
voight: You see, if he is there, then it is over. I have had it for so long. I have not got a dog, or a garden. I have got a man who did not punch a clock.
voight: What do people do? In the evening? When there is nothing that is the matter?
@talk door | desk | cops.desk | 10-16
desk: She was late. This morning. By four hours! She came in, and there was a mark on her cheek, from a button. And nobody in the whole of the room said a word. A man had just been brought in who was shouting, and HE stopped.
you: And the crossword?
desk: Finished. I put it up on the wall. Down in the corner there it says 'desk'.
desk: I have started on a new one. One across is 'peace'. No, it is 'peas'. It is about a soup.
)T",
R"T(
@on ovens
@talk jar,!peppe | lena | market.cheese | 14-16
lena: A small piece. No, smaller. That is a very large small piece. Well, now that you have cut it.
you: Is it for Nina?
lena: For him. He does not know where it comes from. It hangs on his door on a Monday. He thinks that it is an admirer.
lena: And hers hangs on her door on a Tuesday. She thinks that it is the landlord, who is sorry. I have been carrying cheese about for those two for nine years. I could have bought a house.
@talk taste,!lena | nina | wash.sun | 10-12
nina: Flour. You wash it, and you wash it, and it comes out as a small loaf.
you: Did Rocco tell you about the tasting?
nina: He said, 'Two and two.' And I said, 'So I WON.' And he said, 'Two and two!' And I said, 'Out of FOUR!'
nina: I went down there, once. To his place. Last winter, late, he had shut. I stood on the other side of the street. He was wiping the counter, and he did it as he always does, twice round, and then he knocks on it. And I had knocked. On a lamp post. I was standing there, in the snow, and I had knocked.
nina: I went home. It was cold. That is all that it was.
@talk peppe,!school | peppe | park.court | 12-14
peppe: I watch them throw. He puts no wrist into it. A ball is like a dough, you have to be sorry to let go.
you: Did you ever play?
peppe: I threw. I was champion of the street. Eleven metres, straight up. My brother Vito stood underneath, with a board. He never took one step. He trusted me, that idiot.
peppe: They said that he was the one with the head, and I was the one with the arm. And then I had to do it with only the arm.
@talk school,!six | rocco | school.beans | 14-16
rocco: I have been invited! I am in the lesson! It is called 'People Who Help Us'! There was a fireman, and then ME!
you: What did you tell them?
rocco: I said that you have to know which bell does not work. And they all wrote it down. And one of them asked, 'Are you allowed to eat the ones that fall on the floor?' And I said, that is the first really good question that I have ever been asked.
rocco: They wanted to see both of the hats. I had to say why there were two. I said that there were two people who do not talk. And a girl put up her hand, and she said, 'Then you should only bring one of them a pizza, and tell the other one where it is.'
rocco: She is SIX!
@talk school,!six | sal | bank.window | 12-14
sal: Forty pizzas. Paid for. In coins. There is a button in it, and a tooth.
you: A tooth?
sal: It has got a note with it. 'Please may I have it back when you have counted it.'
sal: I ate one of his. I did not tell her. There was one over, it had a face. I thought that I would only have the ear. And then I was sitting on the kerb, and I was seven, and Papa was coming home.
sal: I have still got the olive. I do not know what to do with it. Where does one put an olive like that?
@talk supper | nina | market.flowers | 7-9
nina: Basil. No, a big bunch. Bigger. I am going to put it on BEFORE. And a bit after.
you: How is he?
nina: Impossible! He comes at four, he has got his own key now, I hear him in the dark, he says good morning to her. To the jar! Not to me! And then he puts the coffee on, and he does not say anything, he just pushes it along the counter. It has got two sugars. I have not had two sugars since I was twelve.
nina: I drink it. Do not tell him that I do not take sugar.
)T",
R"T(
@on ferry
@talk loop,!facts | quill | cafe.tall | 7-9
quill: It says 'Tall'. I have measured it. It is of medium height.
you: Do you do that everywhere, Mr Quill?
quill: It is not a thing that one can put down. I was asked to my cousin's wedding. He said, 'I shall love you for ever.' I am afraid that I coughed.
quill: I know that people do not care for it. They see the pencil, and they stop talking. I had thought that this was respect.
@talk bell,!wren | teo | market.tuns | 17-19
teo: I am getting a barrel. For the rain water. The Captain wants to tell them that it is rum.
you: What was it like, before you knew that it was all made up?
teo: It was BRILLIANT! I was sixteen! I went over that river every day, and there was a galleon in it, and a piano, and a man in a diving suit who had got married down there!
teo: And then I read a book. And I was so angry. I went up to her, and I said, 'There is no diver!' And she looked at me, and she said, 'No. But you waved to him. For three years. Every day, so nicely.'
teo: I still do it. If nobody is looking.
@talk facts,!hearing | gil | pawn.shake | 10-13
gil: I am having him valued. Not because I want to sell! It is only so that he knows what he is worth.
you: Is that Bob?
gil: The four-language model. He never has an off day. He has not got a mother. I put him on in the evening, at home, when I am having my supper. 'On your left,' he says. I have got a wall on my left.
gil: The old lady shouted at him, from her boat. He did not get cross. He just went on. I thought, that is very professional. And then I thought, I would have liked it if he had got a bit cross.
@talk wren,!home | wren | market.fish | 16-18
wren: He says that it was caught off Stevens Dock. At that depth there are no... no. Thank you. I will take it.
you: You did not correct him.
wren: I am practising. I have managed it four times since breakfast. It hurts, here.
wren: I used to stand next to her, when I was nine, and say the right number, quite quietly. She would say, 'A thousand feet!' and I said, 'Nineteen metres.' I thought that I was helping. I thought that she had forgotten it.
wren: And it was all for me. She told me that. I had been seasick, the first time. And so she said, 'Look! A galleon!' And I looked. And I was not sick.
@talk hearing | amory | church.sea | 14-16
amory: I have come to put one out. Is that allowed? I lit it for her when I was very low, and I think that it has been a worry to her.
you: Did you go last week?
amory: I bought two tickets. And there was a lady who had got none, it was sold out, and she was standing there with a bag. And I heard myself say, 'I have one over.'
amory: She sat on the left. I held on to my hat. She asked me if I came here often. I laughed so much that Jem brought me some water.
amory: We did not hold hands. Good heavens. She told me about her drains.
)T",
R"T(
@on stage
@talk props,!coat | finch | park.zoo | 9-11
finch: Shh! I am studying! It is that one, on the left, the one with the bad temper. That is my SEAGULL!
you: What do you learn from it?
finch: It never looks at you! It looks at your sandwich, and you just happen to be there! I have been playing it as if it LIKED people!
finch: Dot says that nobody is ever going to see it, I am behind a cloth. But I am going to know.
@talk props,!third | cosima | green.hour | 14-16
cosima: Which of these would you say has given up? That one. Darling, I will take it. It is for the second act.
you: Is it a sad play?
cosima: It is about somebody who keeps a lamp lit, and nobody comes. So yes. And it is the funniest thing that I have ever read. The two are next door to each other, they share a bathroom.
cosima: I have closed twenty-nine. I know what they say. But I remember every one of them. There was one that had eleven people in the house. And at the end they did not get up. They sat there, all eleven. The man had to come and turn out the lights, and he sat down too.
@talk nerves,!third | dot | deli.star | 21-23
dot: Eleven coffees, and one with an apology in it. That one is mine.
you: Who is sorry?
dot: The lighting. He put a blue on her soup. One does not put blue on soup.
dot: I say 'go'. That is all that I do. Four hundred times a night. 'Stand by.' And then there is a bit of nothing, and I say 'go', and it gets dark in Norway. I used to say it to my mother, when she had to take her pills.
dot: I love that bit of nothing best. Everybody has got their hand on something, and nobody is breathing, and it is mine.
@talk coat,!critic | rex | wash.sun | 11-13
rex: I am washing it myself. It has got thirty years of other people's paint on it, and I did not wish to explain them.
you: You wore it as the lighthouse keeper?
rex: And as a duke. From a distance it is a very good duke.
rex: A child stared at me just now. I thought, ah, there it is, she will have seen me on the tram. One used to be on all of the trams. And she said, 'Mister, your sock is going round.' It was. We watched it together.
@talk bulb,!opening | sharp | drugs.grand | 9-11
sharp: Something for the stomach. I am seeing a comedy.
you: Do you ever like anything?
sharp: I was nine. It was a hall with a stove in it. A man came on, he had a bucket for a helmet, and he said that he was the King of France. And he WAS. I did not blink for two hours. They had to carry me home.
sharp: I have been looking for that bucket ever since. And every evening I sit down, and I think, perhaps. That is what none of them understand. They think that I come in angry. I go home angry.
@talk critic,!opening | lazlo | cinema | 14-16
lazlo: I am not going in! I am looking at the queue! There are forty people, and they are paying to see something that has been FINISHED! It cannot fall over! It cannot forget!
you: Have you told your wife yet?
lazlo: I told her. I said, 'Irma, your mother's money is in a lighthouse.' And she went on peeling. And then she said, 'Is it the one with the lamp? I read it. You left it in the bath.'
lazlo: She has told her mother herself! In MARCH! They have both got seats! I have been hiding in my own cupboard since Easter, and they have been buying HATS!
@talk opening | finch | park.gate | 11-13
finch: You were THERE! You were there! I saw you! No, I did not, it was all black! But I felt somebody sit very well!
finch: My gran is coming on Sunday! On the bus! It is nine hours! I told her that I am a seagull behind a cloth, and she said, 'Then I will listen for you.'
you: What will you do after this?
finch: AFTER? There is an after?
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
