// TalesChess.cpp - A Dollar a Game: a girl of eleven who beats everybody in the park,
// and four grown people who each know what is best for her. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleChess(int& n) {
    static const char* const text[] = {
R"T(
@tale chess | A Dollar a Game | chess | At the chess tables in Hamilton Green a crowd stands round one board, and nobody can see who is playing, because she is too short.
@cast pia | Pia Moreno | plays chess, is eleven | 49 | 0.98 0.80 0.46 | sit | Swings her legs while she thinks. Has never lost to anybody who was looking at her instead of at the board. Collects bus tickets with nice numbers.
@cast iggy | Ignacio Moreno | her grandfather | 56 | 0.80 0.70 0.56 | stand | Drove a bus for thirty-four years. Carries the chess set, the sandwiches and the worry. Lets her win at cards.
@cast eddie | Slow Eddie Marsh | plays for a dollar, any time | 58 | 0.62 0.84 0.66 | sit | Has had the third table since before there was a third table. Takes so long over a move that people have married in the meantime.
@cast voss | Professor Anselm Voss | of the Voss Academy | 60 | 0.72 0.76 0.92 | arms folded | Speaks as if there were a full stop after every word. Has made eleven masters. Nine of them do not write to him, and he has begun to count.
@cast lucia | Lucia Moreno | night nurse, Pia's mother | 51 | 0.94 0.70 0.72 | paper | Works every night and sleeps every day. Has not been to the park since Pia began to play there. Always asks who won, and then goes out of the room.
@cast bell | Miss Bell | teaches Classroom 1 | 53 | 0.76 0.88 0.90 | talk | Has thirty-one children, and knows what each of them is not saying.
@cast clerk | Secretary | of the Voss Academy | 55 | 0.84 0.78 0.72 | bags | Has worked for the Professor for twenty years. Keeps the birthdays of all eleven masters in a drawer, and sends the cards in his name.
@later pia chess.academy | Rings from the academy on Sundays. Her roommate snores in triplets. She has beaten two of the masters, and lost to a boy of nine, and she cannot stop laughing about it.
@later pia chess.park | Has the fourth table now. There is a queue, and it brings its own chairs.
@later pia chess.rest | Has not played since the autumn. Is learning to swim, badly, and thinks that it is wonderful to be bad at something.
@later lucia notebook | Comes to the park now, and sits where she can see the board.
@page board | The girl at the fourth table | She plays everybody for a dollar, and gives them the dollar back if they were nice about it. She has four hundred and eleven dollars. She says that people are mostly nice.
@page moves | Six games at once | Pia played six shopkeepers in the time that it takes to eat a sandwich, without a board. She had a cheese one, in which she was sorry for the bishop.
@page lucia | L. Moreno, aged 13 | Junior champion of the city, and then of a good deal more. In the last game she was winning. She got up, put on her coat, and never sat down to a board again. She put it all in a locker, and she still has the key on her ring.
@page voss | Eleven masters | The Professor knows how to make somebody very good. He was asked once what they were like. He said: 'Accurate.'
@page why | What Pia sees | She does not see squares. She says that it is like when everybody is talking at once at supper, and one can hear who is going to cry.
@paper poster poster chess | THE GRAYLING OPEN / CHESS | Hotel Grayling, the ballroom / All ages. Silence. / First prize: a place at the Voss Academy | No refreshments near the boards
@paper book ledger chess | L. MORENO, HER GAMES | Game 88. Won. I was not afraid. / Game 89. Won. Papa bought ice cream. / Game 90. Won. I did not sleep. / Game 91. Won. Nobody said well done, they said of course. / Game 92. | The rest of it is empty
@paper pianote letter chess | Dear Everybody | I am not lost. / I have gone to look at the trains. / I was winning so do not say that I was not. / I just wanted to see what it is like when nobody is waiting. | Pia. (I have got my coat.)
@msg iggy board | She asks me when you are coming back. I said, people have things to do. She said, he plays the knights like a bus. I think it is a compliment. Ignacio
@msg pia sixgames | the fish man has asked for a rematch. he says he was distracted by a cod. pia
@msg lucia notebook | I read it on my break. All of it. Then I drew a little ice cream in the empty place under Game 92. Thank you. Lucia M.
@msg pia chess.academy | they have a LAKE here. the professor smiled at breakfast, somebody took a photo. i miss the third table. pia
@msg eddie chess.park | She had me in nineteen moves. I had been thinking about it since Tuesday. Never been so happy. E. Marsh
@msg pia chess.rest | i can do four strokes and then i drown. GRANDPA CAN DO SIX. pia
@trace chess.park | pia | park.chess | 10-19 | You can have the dollar back. You were nice about it. | Do not move that one. It is not that it is wrong. It is just that it is sad there.
@trace chess.academy | board | park.chess | 0-24 | A chessboard is set up on the fourth table, with a game half played. A note under the king: MY MOVE IS IN THE POST. DO NOT TIDY. P.
@trace chess.rest | pia | baths.pool | 14-18 | Watch! Watch this! No, wait. No. Watch NOW. | I went under. Did you see? I went right under, and nobody minded.
@trace notebook | lucia | park.bandstand | 15-18 | I sit over here. I can see her feet from here. They swing when it is going well. | I used to think that I could not stand the clocks. It was only the faces.
@trace sixgames | plaque | deli.olmo | 0-24 | Over the ham, in a frame, a napkin with six moves on it: HERE P. MORENO BEAT ME WITHOUT COMING IN.
@end chess.academy | A Place by the Lake | She went, with her own coat, her own bus tickets, and it in writing that she may come home on any day of the week, without giving a reason. She has not used it. She says that it is the best thing in the drawer.
@end chess.park | The Fourth Table | She stayed. The Professor comes on Saturdays, on the train, and sits in the queue with his dollar like everybody else. He has been told that his bishops are lonely. He is looking into it.
@end chess.rest | Game 93, Later | The set went on the top shelf, with nobody angry at it. It is still there. Sometimes, at supper, she looks at the salt, and then at the pepper, and grins, and passes them on.
)T",
R"T(
@mission board | The Fourth Table | iggy park.chess | 0-24 | 40 |
= An old man in Hamilton Green would like somebody to play his granddaughter who will not let her win.
+ Pia Moreno is eleven, and beats everybody. Her grandfather is proud of it, and it keeps him awake.
+[lost.well] I told her that it had been a pleasure to lose. I got my dollar back.
+[lost.again] I asked for another game at once. She said that people who do that are either very brave or have not been listening.
> talk iggy park.chess | Talk to the man with two sandwiches
iggy: Do you play?
you: A little.
iggy: Good. Everybody here plays a lot. They sit down, they see a child, they do one of two things. They let her win, or they try to kill her. I would like for once somebody who just plays a game of chess.
iggy: That is Pia. My daughter's girl. She is eleven. I taught her the horse, and by the time I had got to the bishop she was asking me why I always leave the door open behind my king.
you: How good is she?
iggy: I do not know! That is what I am saying! I drove a bus! I know that when a thing goes by itself downhill, one ought to find out about the brakes.
iggy: You see the slow one, in the green hat? That is Eddie. He has sat here for thirty years. On Friday she beat him, and he shook her hand, and then he had to walk round the lake.
> play park.chess game=chess | Play a game of chess at the tables
~eddie: Do not hurry on my account. I have been looking at this one since the clocks went back.
~iggy: She is watching you. She does that. She plays yours as well, in her head.
~pia: You could have moved the horse. I am not saying anything. I am only saying that it wanted to.
iggy: You see? You were sitting there, thinking about your own business, and she had finished it for you.
> talk pia park.chess page=board | Pia would like a word about that game
pia: You play the knights like a bus.
you: Is that bad?
pia: No. They stop everywhere, and everybody gets on. It is only slow.
pia: I had you after the seventh one. Do you want to know when? You looked at your shoe.
you: You were not even playing me.
pia: I know. I was only standing there. It is a dollar, really, if you lose, but as I was not in it, you can owe me.
? lost.well | It was a pleasure. I did not see it coming at all.
pia: That is nice. Mostly they say that the sun was in their eyes. There was a man who said it at night.
pia: You can have your dollar back. You did not give me one, so I will give you a bus ticket. It is 4774. It is the same from both sides.
? lost.again | Again. With you, this time.
pia: Really? All right. I go first. I go there. You go there. I go there, and you do not like it, and you go THERE. And then you are sad.
pia: See? That was a whole one. It was quite good. You held out until the sandwich.
iggy: Pia. Eat the sandwich.
> talk eddie park.chess | Slow Eddie has made up his mind to say something
eddie: Thirty-one years.
you: I beg your pardon?
eddie: That is how long I have been here. I thought about how to put it.
eddie: I saw one like that before. A girl. Same table. Same feet, off the ground. She beat my brother. She beat everybody. Then one day she did not come.
you: What became of her?
eddie: Well now.
eddie: That is a good question. I will let you know.
iggy: He will, too. It may take until Thursday.
)T",
R"T(
@mission sixgames | Six Shops and a Sandwich | iggy park.chess | 0-24 | 60 |
= Pia has forgotten her lunch. That is only the beginning of it.
+ Pia beat six shopkeepers in one lunch hour from a bench in the school yard. I was the telephone.
+[bell.told] Miss Bell knows about it now. She only asked that it should not be during fractions.
+[bell.kept] I did not tell Miss Bell. She said that it was a pity, and that the baker had already rung her.
> talk iggy park.chess | Ask Ignacio what is in the paper bag
iggy: Her lunch! She has gone without her lunch! She had her head in a book about the French, all the way to the gate. It is not even about France, it is about pawns.
iggy: I would run, but I have a knee. I gave it to the bus company. Would you? It is cheese, and one half of a peach. She will say that she is not hungry. She is hungry. It is only that nobody has told her stomach where she is.
> carry school.beans thing=a_cheese_sandwich_and_half_a_peach shape=box | Take the lunch to Public School 117, and do not run with the peach
~iggy: Tell her that the crust is not poison!
> talk pia school.beans | Give Pia her lunch
pia: Is that the peach? He gave me the half with the stone. He always gives me the half with the stone, because I like to have it afterwards.
pia: You have got long legs. Are you busy?
you: That depends.
pia: I have six games. In the shops. I started them on the way to school, I just said a move at each door, and now it is lunch, and I am not allowed to go out of the yard. They are all waiting! The man in the deli has already gone too far with his queen!
you: You are playing six people? Where are the boards?
pia: I have not got any boards. They have got boards. I have got it in here, next to the times tables.
pia: You go to each of them, and you say my move, and then you come back and tell me. It is forty minutes. If I am not finished by the bell, they win, because Miss Bell does not stop for chess.
~pia: Say 'if you please' to the baker. He does better when he is happy, it is more fun.
> round slack=1.8 page=moves | Take Pia's moves to the six shops before the bell
& bake.flour | rook takes the bishop, if you please
you: 'If I please!' says the baker. There was flour on his king. He looked at the board, and then out of the window, and then he took off his apron and folded it.
& hair.aldo | pawn, one step
you: 'One step?' Three men got up out of the chairs to look at it. One of them was half shaved. 'Oh,' he said. 'Oh, that is nasty. ONE step.'
& diner.spoon | knight, back where he came from
you: The cook laughed. Then he stopped, and turned off the gas, and called his wife.
& deli.olmo | queen to the corner, and sorry
you: 'What does she mean, sorry?' he said. And then: 'Oh.' He is going to have it framed, he says. He is looking for a napkin.
& deli.three | check, and mind the cat
you: The one brother said that he had told him so. The other one said that the cat had been sitting on that square since breakfast, and he had thought that it was protected.
& shop.pastry | nothing yet, just look at him
you: I looked at him. He held out for eleven seconds, and then he tipped over his own king, and gave me a bun. 'I could feel her,' he said.
> talk bell school.class | Miss Bell is waiting at the classroom door
bell: You are the person who has been running in and out of my yard with what I am told is a sandwich.
bell: I have had a telephone call from a baker. He was crying. He said that they were good tears. I should like to know what goes on in my lunch hour.
? bell.told | She is playing chess with half the avenue. She has just won six times.
bell: Six? In forty minutes?
bell: She told me that she was tired because of the neighbours' dog. They have not got neighbours. I had them down for a visit.
bell: I do not mind the chess. But look at her. She has laid her head on the desk. That is not a child who has won six times. That is a child who has been six people.
? bell.kept | It really was a sandwich.
bell: I see. And I suppose that the rook which I was asked to give to her, with the baker's love, belongs to the sandwich.
bell: You are fond of her. So is everybody. That is what I would be afraid of, if I were she. Good afternoon.
> talk pia school.beans | Tell Pia how it ended
pia: He put his own king down? By himself?
pia: Oh. I was going to let him have two more. He is a nice man, he had such a nice plan with the horses.
you: You won all six.
pia: Yes.
pia: Do you know what is funny? When it starts, it is like everybody is my friend. And then there is always a bit where they stop talking to me, and look at me. As if I was a dog that had said something.
pia: Do you want the peach stone? You can have it. I have got eleven.
)T",
R"T(
@mission notebook | Game Ninety-Two | eddie park.chess | 0-24 | 70 |
= Slow Eddie has thought of an answer to a question that was put to him some time ago.
+ The girl who sat there before was Lucia, Pia's mother. She was champion at thirteen, and got up from a game that she was winning.
+[book.lucia] I took the notebook to Lucia first. She said that she had been waiting for nineteen years for somebody to find it, and dreading it.
+[book.pia] I gave the notebook to Pia. She read it as other children read about pirates, and then she went very quiet.
> talk eddie park.chess | Hear what Eddie has to say
eddie: Moreno.
you: Yes? What about them?
eddie: That was what she was called. The girl. You asked me what became of her. Moreno. I said to myself, Eddie, that is a coincidence. And then this morning, while I was shaving, I thought: no, it is not.
you: Pia's mother?
eddie: Lucia. The feet are the same.
eddie: She used to write them down. All her games, in a red book. When she stopped she gave me something to keep. She said, 'If I ask you for it, do not give it to me.' She never asked, so I did not know what to do.
eddie: It is a baggage ticket. Harlan Terminal. It has been under my third table for nineteen years. That is why it does not wobble.
> go terminal.bags | Take the ticket to the baggage office in Harlan Terminal
you: The man looked at the ticket, and then at me, and went to fetch his supervisor, who fetched a lamp. There is a tin box. It has a lock with three wheels.
you: On the lid somebody has scratched, with a hairpin: 'King, queen, rook. Where they stood when I got up.'
> round blind | Find out where they stood, in Lucia Moreno's last game
& library.papers | look for the junior championship, nineteen years ago | A champion of thirteen: the newspapers will have had it
you: 'MORENO WALKS OUT. Was winning.' There is a drawing of the board, but half of it has been cut out for a coupon on the back. One can see the king. He stands on the fourth rank. Four.
& books.harrow | ask for a book of old championship games | Somebody who likes chess, and old books, on Tenth Avenue
you: 'Moreno, Game 92. Unfinished.' There was coffee on it. The queen is on the seventh. Seven. In the margin someone has written: 'Why?'
& park.chess eddie | ask Eddie where the rook stood | Somebody was there, and never forgets a position. He only takes his time
eddie: The rook.
eddie: ...
eddie: On the first. He had never moved. She used to say that he was her grandfather, and he was waiting to be fetched.
> hand terminal.bags hand=lock code=471 paper=book | Open the box: king, queen, rook
~you: King on the fourth, queen on the seventh. And the rook had never moved from the first.
you: A red notebook, a medal, a stub of pencil with teeth in it, and an ice cream spoon.
you: Ninety-two games, in a neat round hand that gets smaller and smaller.
> choose terminal.bags page=lucia | Who ought to have this?
you: 'They said of course.' She was thirteen. One of them is asleep now, after a night on the ward, and one of them is at school, and has not been told.
? book.lucia | It belongs to Lucia. She should be the one to say.
? book.pia | Pia ought to know that somebody sat there before her.
> talk lucia ward.night need=book.lucia | Bring it to Lucia, before her shift
lucia: Visiting is until eight. If it is about a bed, there is not one.
you: It is about Game Ninety-Two.
lucia: Where did you get that?
lucia: Eddie. Oh, Eddie. He put it under the table, did he not? I looked for it there once. I thought that I had only dreamt giving it to him.
lucia: I was not unhappy, you know. People always think that. I loved it. And then it was the only thing that anybody ever asked me about. At my own birthday they asked me about it. So I got up. And it was so quiet outside. It had snowed.
lucia: She does not know. I never go to the park. I tell her that I am tired. She thinks that I do not like chess. I was afraid that if I sat down there I would see it coming, and say something, and be one of the faces.
lucia: Leave it with me. No. Do not leave it with me. Yes. Do.
> talk pia park.pond need=book.pia | Bring it to Pia, by the pond
pia: Who is L. Moreno?
pia: That is not Grandpa's writing. That is Mama's 'M'. She does it like that on my lunch.
pia: 'I was not afraid.' 'Papa bought ice cream.' Look, she played the French. SHE played the French? She said that she did not know how the horse goes!
pia: 'Nobody said well done, they said of course.'
pia: They do. They do say that.
pia: I am going to put it under her pillow. When she comes home in the morning, she lies on it for a bit with her shoes on. I shall not say anything. I shall leave it open at the ice cream.
)T",
R"T(
@mission professor | Eleven Masters | iggy park.chess | 0-24 | 70 |
= A gentleman has been standing behind the fourth table for three days. He has not said a word, and he writes everything down.
+ Professor Voss offers Pia a place at his academy, by a lake, four hundred miles away. There is a tournament first.
+[voss.eleven] I asked the Professor about the nine who do not write. He gave me an honest answer. It took him some time.
> talk iggy park.chess | Ask Ignacio who that is
iggy: Do not turn round. He is behind the tree. Three days! He has a little book. Yesterday I gave him a sandwich, to see if he was real. He said, 'I have no need of it.' Who has no need of a sandwich?
iggy: I asked him if he was from the school. He said, 'In a sense.' In what sense? I have been a bus driver, I have had all sorts of people behind me, but they always wanted to go somewhere.
iggy: He goes off at four, to the hotel, the Grayling. He walks. Would you see what he does? If he is a bad man I want to know it before he is a polite one.
> follow voss corner.madison.n from=c.fifth.31 | Follow the gentleman when he goes
you: He walked all the way without looking at one shop window. At the corner he stopped, and moved his hand in the air, and shook his head, and put something back. He was playing it over.
> listen voss corner.madison.n with=clerk | Hear what he says on the corner
~voss: I. Have. Seen. Her.
~clerk: You always say so, Professor. You said so of the boy from Duluth.
~voss: The boy. Was. Correct. This is not correct. This is. I do not have the word.
~clerk: You are smiling. Ought I to call someone?
~voss: She was sorry. For. The bishop. She sacrificed it. And. She patted it.
~clerk: Shall I get the room by the lake ready?
~voss: The one with. The window. Yes.
> talk voss hotel.desk paper=poster page=voss | Speak to him at the Hotel Grayling
voss: You. Have. Been behind me. Since Fifth Avenue. You walk. Like a knight.
you: I am a friend of the Morenos.
voss: Good. She will need. Some. I am Voss. I have an academy. It is by a lake. I have made. Eleven masters.
voss: The girl. In six years. Could be. The best. I do not say it often. I have said it. Never. There is a tournament here on Saturday. If she wins. She has a place. Everything is paid.
? voss.eleven | What became of the eleven?
voss: They. Won.
voss: Two write to me. At New Year. Nine. Do not. I used to think. That they were busy.
voss: I taught them. Everything I know. I have been wondering. If that was. What they came for.
? voss.why | Why does it have to be a lake?
voss: It is. Quiet.
voss: Also. I like it. There are ducks. I have never. Told anyone. About the ducks.
> calm iggy park.chess with=voss | He has come to the fourth table with his hat in his hand. Ignacio is not pleased
! iggy: Four hundred miles! To a LAKE! She cannot swim!
* Nobody is taking her anywhere, Ignacio. He has come to ask.
voss: That is. So. I have come. To ask. I do not do it. Well.
. It is a very good school, by all accounts.
iggy: It is a very good bus that goes past your house and does not stop!
x She is wasted here, and you know it.
iggy: Wasted! She had a peach today! She laughed! Is that what you call it?
! voss: She. Is losing. Time. At her age. My pupils. Work nine hours.
* What does she do in the tenth hour?
voss: She. I. They. Sleep. I believe.
voss: I should. Find out.
. She does six shops in a lunch break.
voss: Without. A board? Six? I will. Sit down.
x Nine hours? That is cruelty.
voss: It is. Tuition.
! iggy: I drove for thirty-four years. You know what I learnt? One does not start off while somebody is still standing up!
* So let everybody sit down first. Even the Professor.
iggy: He may have Eddie's chair. Eddie, move up. It is all right, he will have moved by Friday.
. She will have to decide something, one day.
iggy: One day! She is ELEVEN! One day is a long way off!
x You are only afraid of being left alone.
iggy: Of course I am afraid of being left alone! What has that got to do with it?
voss: Saturday. Then. Only. The tournament. And then. We all. Ask her.
iggy: And her mother.
voss: She has. A mother? That plays?
iggy: No. Yes. I do not know. She says no. She has never said it to my face.
)T",
R"T(
@mission bad | Something She Cannot Do | pia school.gym | 0-24 | 70 |
= Pia has a question that nobody at home will answer. It is about losing.
+ Pia has found two things that she is truly bad at. She has never been so pleased.
+[bad.try] I told her that one has to practise losing, like anything else. She wrote it down in her book, under Openings.
+[bad.roomy] I told her that I had been bad at most things for the whole of my life, and that there was a good deal of room there.
> talk pia school.gym | Pia is sitting on the lowest bar in the gymnasium
pia: Shh. They are doing ropes. I said that I had a stomach.
pia: On Saturday it is the Open. And the Professor said, 'She has never. Lost.' As if it was a prize. And Grandpa went all small.
pia: What is it LIKE?
you: What is what like?
pia: Losing. I know how it looks. They look at the king, and then they look at their watch. But I do not know what it is like from inside. If it happens on Saturday, then I shall not know what to do with my face.
pia: You lose all the time. You could show me.
? bad.try | One has to practise it, like anything else.
pia: With homework? Oh, good. I like it when there is homework.
? bad.roomy | It is not so bad. There is a good deal of room there, and some very nice people.
pia: Is Eddie there?
you: Eddie has got his own chair there.
pia: I asked the others what I should be bad at. They all said the same thing. They said it straight away. They said, 'A ball.'
> talk pia park.court | Meet her at the ball court, after school
pia: That is very high up. Who decided that?
pia: Is it like a fork? If I throw it up there, then does it have to come down there?
> play park.court pia game=hoops times=3 | Show her how it is done. Put three of them through the hoop
~pia: I told it where to go! It does not LISTEN!
~pia: That one hit a man. He said sorry to ME!
~pia: Thirty-one! That is thirty-one in a row that did not go in!
> talk pia park.court | Pia has got grass in her hair
pia: I am TERRIBLE!
pia: Did you see the one that went backwards? I do not even know how I did it! I could not do it again!
pia: When it is chess, I know what is going to happen. And I know it before he does. And then it is a bit sad, all the way there. But this, it could go ANYWHERE! Is it like that for you all of the time?
you: Most of it.
pia: You are so lucky.
pia: What else is there?
> hand church.choir pia hand=echo times=3 | They are practising in the choir at St Aldric's, and somebody is off sick. Hold the tune, because Pia will not
~pia: Is this it? Is this the note? Which of them is it?
~pia: The man with the stick is looking at me as if I was a bishop that had gone straight.
~pia: I had it! I had it, and it got away!
you: The choirmaster asked what her name was. He said that for thirty years they had all been nearly right, and that it had been wearing him out.
> talk iggy park.gate | Ignacio has been looking for her since three o'clock
iggy: Where is she? It is Thursday! On Thursdays we do endings!
you: She has been losing.
iggy: To WHOM?
you: To a ball. And after that to a hymn.
iggy: And did she cry? Tell me. I can bear it.
you: She laughed so much that she had to sit down.
iggy: I drove a bus for thirty-four years. And every single day I was afraid that I would run over something. And with her it has been just the same. All this time, I have been afraid that she would lose. And I never got out to look what it was that was lying there.
iggy: I am rather good at cards, you know. I have been letting her win. I thought that it was a kindness.
> talk pia park.chess | Pia is setting up the board for Eddie
pia: I have worked it out. It is like when you have missed the bus. It is gone, and you stand there, and you feel stupid. And then you look round, and there is a whole street.
pia[bad.try]: I have done a page on it. 'One. It is over quite quickly. Two. The ball does not mind.' I have not got a three.
pia[bad.roomy]: I said to Eddie that I had been to see where he lives. He said, 'It is nice there, is it not? Quiet.'
iggy: Tonight we are going to play cards. And I am going to play PROPERLY.
pia: He will win. He is ever so good. He thinks that I do not know.
)T",
R"T(
@mission open | The Grayling Open | iggy hotel.coats | 0-24 | 90 |
= It is Saturday, in the ballroom of the Hotel Grayling. Sixty boards, no talking, and one pair of feet that do not reach the floor.
+ She was winning. She put on her coat, wrote a note, and went to look at the trains.
+[back.sit] I sat down next to her and said nothing. It was the right move. She told me so.
+[back.snow] I told her that somebody else had got up, once, from a game that she was winning, and that it had been snowing.
> talk iggy hotel.coats | Find Ignacio, he has been put out as far as the cloakroom
iggy: Shh! One has to whisper. A man coughed, and they gave him a card.
iggy: She has won four. Four! The last one was a dentist with a beard. He shook her hand, and he could not let go of it.
iggy: But she has not eaten. She has not swung her feet once. You can see them from here, through the door. I have been looking at those feet for eleven years, I know when they are not talking to me.
iggy: They will not let me near. 'Family distract.' You have no family face. There is a glass of milk on that tray. Could you?
> carry hotel.ball thing=a_glass_of_milk shape=tin | Walk to her table with the milk, and do not make a sound
~voss: She is. Winning. It is. The final. Look at. Nobody breathe.
you: There is the board. There is the clock. There is a man in a bow tie, sweating. There is nobody in the other chair.
> go hotel.coats paper=pianote | Her coat has gone from the cloakroom
you: The woman with the coats says, 'A very small lady. She said thank you, and she asked me which was the nearest place where nobody wins anything.'
iggy: To look at the trains. That is my fault. I used to take her on the line when she could not sleep. We never went anywhere. We only sat in front.
iggy: The elevated. She will be at 17th Street, at the south end of the platform. You can see right into the kitchens from there. Go by the train, will you? She will look up when a train comes in. If you come up the stairs she will think that you are somebody who has been sent.
> go el.17 ride=train from=el.23 | Take the elevated line from 23rd Street to 17th Street
~voss: Her clock. Is running. It has. Forty minutes. I have told them. That she is. Thinking. It is. Not a lie. I think.
~lucia: This is Lucia Moreno. My father rang the ward. Is she there? Do not tell her that I rang. No. Tell her. Tell her that I have asked somebody to take my beds.
> talk pia el.17 page=why | Pia is sitting on the last bench
pia: Did you see the man in the third window? He is cooking for two people, and there is only one of him. He does it every time.
? back.sit | (Sit down, and look at the kitchens.)
pia: That was good. Most people would have said something.
pia: I am not upset. I was winning, you know. I could see it all, right down to the end, it was like looking down a slide. And he was so frightened, the man with the tie. And I thought, if I go down it, then I am the person who went down it. And they will all say 'of course'.
? back.snow | Somebody got up from a game like that before you. It had snowed, she said.
pia: Mama. Game Ninety-Two.
pia: She never sat down again, though. That is a very long time to be standing up. I only wanted to see if one can get up and it is still there. The chess. If it waits for you or if it goes away in a huff.
pia: I think it waits.
pia: How long is there on my clock?
you: Perhaps twenty minutes. You need not go back.
pia: I know. That is why I can.
pia: Will you run? I do not mean now. I mean, when we get off. I have only got short ones.
> reach hotel.ball slack=2.2 | Back to the ballroom before her clock runs out
~pia: If we miss it, it does not matter! But let us not miss it!
~iggy: She has eleven minutes! The man with the tie has gone to be sick!
~pia: I have thought of something nicer! It is slower! But he gets to keep his queen!
> talk voss hotel.ball | It is over
voss: She. Offered him. A draw.
voss: She was. Winning. In four moves. She looked at him. And said. 'Shall we stop here? It is nice here.' And he. Wept. And they had. The milk.
voss: I have. Taught chess. For forty years. I did not know. That one could. Do that.
voss: The prize. Is shared. The gentleman. With the tie. Does not want. A place. He wants. To go home. And hug. His dog.
> talk lucia hotel.coats | Somebody in a nurse's coat is standing at the cloakroom
lucia: I saw the end. Through the door, between two bellboys. I had my shoes on the wrong feet.
lucia: Did you see her face? She looked UP. She was right in the middle of it, and she looked up. I did not know that one was allowed.
lucia: Tomorrow, at the tables. Tell my father to bring four sandwiches. I am coming to the park.
)T",
R"T(
@mission white | White to Move | lucia park.glass | 0-24 | 120 | open
= Everybody who knows what is best for Pia is in the park, and has brought a chair. Lucia would like somebody to go round first who does not know.
+ We asked her. It had not occurred to anybody before.
+[play.lucia] Lucia sat down to a board for the first time in nineteen years. She lost, and asked for ice cream.
> talk lucia park.glass | Meet Lucia at the glasshouse
lucia: I can see her feet from here. I have been standing here for half an hour. I have delivered babies in a lift, and I cannot walk across that grass.
lucia: They are all over there. My father, with a list. The Professor, with a contract. Miss Bell, with a book about growing up. They all love her. It is like a siege.
lucia: Would you ask each of them for me? Not what she should do. Ask them what they are afraid of. I ask it on the ward. It saves such a lot of time.
> round | Ask each of them what they are afraid of
& park.chess iggy | ask Ignacio
iggy: Afraid? Me? That she goes. And that she stays because of me. Both. In the night it is first the one and then the other, like the lights at a crossing.
& park.glass voss | ask the Professor
voss: That she comes. And I make her. Correct. I would. Do it. I would not. Even notice.
voss: That. Is what. I am afraid of. Also. Geese.
& park.boathouse bell | ask Miss Bell
bell: That everybody will be so careful of her that nobody will ever play tag with her again. I am bringing it up at the staff meeting. The tag.
& park.pond eddie | ask Eddie
eddie: Afraid.
eddie: That I will take too long to say goodbye. And she will be back already.
> play park.chess game=chess pia | Play a game at the tables while Lucia makes up her mind
~pia: Is she coming? Do not look. Is she looking? Do not LOOK!
~eddie: Your move. No. I tell a lie. It is mine.
~iggy: She is on the grass. She is on the grass! Everybody be normal!
pia: Mama?
> talk lucia park.chess | Lucia is standing behind the empty chair
lucia: Is this one free?
pia: It is a dollar.
lucia: I have only got a baggage ticket.
pia: That is all right. If you are nice about it.
? play.lucia | (Pull the chair out for her.)
lucia: Oh, it is still cold. The iron. I had forgotten. Do you still get the marks on your legs?
lucia: I go there.
pia: That is the French! You said that you did not know how the horse goes!
lucia: I said that he was none of my business. It is not the same thing.
? play.stand | (Leave her standing for a moment longer.)
lucia: I will only watch. I will only... why have you got your rook there? He will be lonely.
pia: He is waiting for somebody to fetch him.
lucia: Is he? Is that what he is doing? Move up. Move UP, Pia, I cannot see from here.
> talk pia park.chess | Pia wants to say something, and everybody has gone quiet
pia: They have all got a face on. You have not got a face on. What do YOU think?
you: I think that nobody has asked you.
pia: No. They ask each other.
pia: I like all of it. That is what is so difficult. I like the lake, and I like Eddie. And I like it when I am in the bath and there is no chess in the bath at all.
? chess.academy | Then go and see. And have it in writing that you can come home on any day, without a reason.
pia: Any day? Even a Tuesday?
voss: I will. Write it. Myself. 'Any day. Without. A reason.' I shall. Hang one up. In every room.
iggy: Four hundred miles. How many buses is that? It is three buses. That is nothing. I could do that with my eyes shut. I will not, though. Tell her that I will not.
? chess.park | Then stay where you like all of it. He can take the train on Saturdays.
voss: I? Should come. Here? And. Sit?
eddie: There is a queue.
voss: How much. Is it?
pia: A dollar. But you get it back.
? chess.rest | Then put it on the top shelf for a while. It waits. You found that out yourself.
pia: And nobody would be cross?
lucia: I would be cross with anybody who was cross.
pia: Can I learn to do something that I cannot do? I would really like to be terrible at something. I have never had a go.
> buy shop=5 item=4 thing=a_cannoli_for_everybody corner.madison.n purse=30 | Somebody has to fetch something sweet for all of them
~lucia: There is no ice cream at this time of year. Get what they have. Papa used to say that anything counts, if there are enough spoons.
> talk iggy park.chess | Bring it back to the table
iggy: Look at that. Four generations of chair.
iggy: You remember that I asked you if you played? I asked eleven people before you. They said yes. You said, a little.
iggy[chess.academy]: She is packing her bus tickets. She has left me the one with 4774. She says that it is the same from both sides, so it works for coming back too.
iggy[chess.park]: The Professor has lost. To Eddie! It took three hours! He asked him how he had seen it, and Eddie said, 'Seen what?'
iggy[chess.rest]: The set goes on the top shelf tonight. She asked me to lift her up, so that she could do it herself. And then she said, 'Bye. Be good.' To the box.
iggy: Sit. Have the half with the stone.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
