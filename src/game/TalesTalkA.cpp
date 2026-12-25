// TalesTalkA.cpp - what people have to say between the errands, when one only comes by:
// the Low Note, the Crier, Harrow Row and the chess tables. `@on` says whose they are;
// TalesScript.cpp says how the rest reads. Nothing here asks for anything.
#include "Tales.h"

namespace pm {
const char* const* taleTalkA(int& n) {
    static const char* const text[] = {
R"T(
@on horn
@talk glasses,!thursday | mo | low.door | 11-17
mo: We are closed. We are open at seven. I only stand here so that people should see somebody standing here.
you: How is he?
mo: He has polished the brass on the FIRE hose. I did not know that there was brass on it. I thought that it was brown.
mo: You know what I pay him? I pay him for eight hours, and he stays eleven. I said, go home, Del. He said, 'I am only listening to the ice.'
mo: Listening to the ice! Fifteen years I have had that machine, and now I lie there at night, and I think, he is right. It is in G.
@talk pawned,!thursday | ines | low.band | 13-16
ines: You are early. That is good. There is nothing like a club at two in the afternoon. It is like seeing somebody asleep.
you: Do you practise every day?
ines: I play the same eight bars. I have been playing them since I was twenty. Some days they are finished, and then in the morning they are not.
ines: He sits there on the end, when he thinks that I do not see. By the coats. He taps with one finger, on his knee. On the three.
ines: Nobody else taps on the three. I could pick that knee out of a thousand.
@talk valves,!tape | kit | hall.orchard | 20-23
kit: Forty cents and a button. That is in one hour. It is a nice button.
you: Is that your own trumpet?
kit: It is my cousin's. He thinks that it is under his bed. It is all right, he plays the drums now.
kit: I do not live anywhere bad, if that is what you want to know. Everybody always wants to know. I have got a mum, and a bed. I only come down here because it does not stop. Upstairs you play a note, and it is gone. Down here it hangs about, as if it had missed its train.
kit: That old man was here. The one with the hands. He stood behind the map for eleven trains.
@talk night,!thursday | del | low.door | 17-19
del: I do not smoke. I only come out here to stand where people smoke. It is the one place where nobody asks you why you are standing.
you: Nice evening.
del: It is B flat. There is a truck on 24th, and there is that sign, and somewhere a woman has got a sewing machine. If you take away the truck, it goes to pieces.
del: I used to think that I should never hear anything again. After that night. And it was the other way round. It got so loud. There was nothing in front of it any more.
del: You get on. I am only letting it finish.
@talk tape,!thursday | orla | tv.desk | 10-18
orla: I should not be out here. I am like one of those fish. I come up, and I swell.
you: How is the library?
orla: They have asked me to throw away the seventies. I have put them behind the eighties. Nobody ever looks behind the eighties.
orla: Do you know what they never kept? The bits before. There are people who come on, and smile, and there is a second before that, when they do not know yet that they are on. I have kept all of those. I have a whole shelf of them.
orla: It is the best television that we have ever made.
@talk horn.stage | ines | low.band | 13-17
ines: He came in with a tune yesterday. A new one. He had it on the back of the ice bill.
ines: I said, there is a hole in it. In the last line. He said, 'I know. I left it for you.'
ines: Seven years I kept two bars open for that man. And now he hands me one back.
@talk horn.school | ines | school.music | 14-17
ines: I am not here. I came to tune the piano. It has not been tuned since there were wolves.
ines: Listen to that. That is meant to be a march. He has told them that if they get lost, they are to stop, and listen, and come in when it is their turn to be sorry.
ines: I have worked with grown men who could not do that.
@talk horn.river | mo | walk.south | 5-8
mo: I am walking the dog.
you: You have not got a dog.
mo: I am thinking of getting one. I am seeing how it would be.
mo: He is good this morning. There was a tug that went backwards. If you tell him that I was here then I shall have to put your drinks up.
)T",
R"T(
@on crier
@talk round,!type | nessa | c.third.22 | 12-19
nessa: Quick, say something. Anything. I have got four lines to fill, and it is either you or the tides.
you: It is a nice day?
nessa: 'It is a nice day, says passer-by.' That is seven words. Can you be angry about it?
nessa: I did the obituaries this morning. I like those. You ring up, and you say that you are sorry, and they say, 'He was a plumber.' And you wait. And then it comes. He had kept bees in the bath. Every one of them kept bees in the bath, if you wait.
nessa: Bertram taught me that. He says that the first thing that people tell you is what they think will fit.
@talk ads,!last | sloane | wash.sun | 9-12
sloane: You find me with the competition. They have got a better tumbler. Do not tell the Round & Round.
you: No news today?
sloane: There is always news. Somebody has painted a door. It was green, and now it is another green. I stood in front of it for ten minutes. One would like to know what was said, in that house.
sloane: I was offered a post on a proper paper once. With a lift. I went to look at it. There were forty people in one room, and all of them were typing, and not one of them was looking out of the window.
sloane: I have never regretted it. I have regretted the lift.
@talk ads,!colin | abel | park.pond | 10-13
abel: Good afternoon. You will excuse me if I do not get up. There is a duck on my foot.
you: Is it a nice place to sit?
abel: This was her end of the bench. I sit at mine. People ask if that is taken, and I say, 'Only a little.'
abel: She read out loud, you know. The small ads. She did all the voices. She did a wardrobe once, 'one owner, must be collected', that had me crying with laughter. I have never been able to look at a wardrobe since.
abel: You want to put in an advertisement one day. You need not have anything to sell. It is only so that somebody should know that you are there.
@talk whale,!colin | hattie | c.third.29 | 10-18
hattie: You are from that paper. I wrote to them on Tuesday. I said that there had been a mistake in the tides.
you: Was there?
hattie: No. But there might have been! It keeps them awake!
hattie: That is what it is for, a paper. My mother used to say, a street that has got nobody to complain to is only a lot of doors. I have complained to that man for twenty-six years, and he has never once not answered.
hattie: If he stops, then who will I tell about the pigeons?
@talk type,!last | wendell | c.garage | 9-17
wendell: WHAT?
you: I did not say anything.
wendell: YOU WANT TO SPEAK UP! I HAVE BEEN STANDING NEXT TO HER SINCE I WAS FIFTEEN!
wendell: She is warm today. When she is warm she lays it down like butter. You could read it with your thumb. My father was blind, at the end, and he read the whole of the front page with his thumb. He said that there was a comma missing.
wendell: THERE WAS, TOO!
@talk colin,!last | thrale | hotel.coats | 11-16
thrale: I am waiting for my coat. I am told that it is being fetched. I have been told that things are being fetched for the whole of my life.
you: How is the Crier?
thrale: Looking up. It has been looking up since 1994. If it looks up any further it will fall over backwards.
thrale: I do know, you know. About the money. I am not a fool. My husband left me a parrot, and a newspaper, and one of the two could say 'Good morning, Adelaide.' I kept the other one because it knew more words.
@talk crier.shops | nessa | c.third.22 | 12-19
nessa: We had a vote. Eleven owners. It was about whether to print the vote.
nessa: It was six to five. We printed it. And now the five have started a letters page of their own, and we have had to give them half of page three.
nessa: Bertram says that it is just like a real newspaper.
@talk crier.school | nessa | school.hall | 9-15
nessa: I am the grown-up! Can you believe it? They put up their hands at me!
nessa: One of them asked me, 'What if it is so, and nobody likes it?' She is seven. I said, go and ask Mr Sloane. She came back, and she said, 'He gave me a biscuit, and he said, welcome.'
@talk crier.close | nessa | c.third.22 | 12-19
nessa: I have had an offer. From a place with a lift. I went in, and they said, what have you done? I said, I have done the tides.
nessa: I start on Monday. I have asked for a desk that is next to a window.
)T",
R"T(
@on house
@talk sign,!court | yola | c.44 | 16-19
yola: Sit. There, on the step. You are looking thin. What did you have for lunch? No, do not tell me, it will upset me.
you: It is only just gone four.
yola: That is just when it begins, being hungry. I had four hundred of them every day. You could see it come over them, like weather. At two minutes to twelve you could have heard a sandwich drop.
yola: I never asked who had paid. There was a machine for that. It was broken. It was broken for forty years, and nobody ever came, and I never reported it.
yola: People say, Yolanda, how can you fight with a company? I have fought with four hundred children and one pudding. Do not tell me about a company.
@talk boiler,!court | teo | hall.uptown | 11-18
teo: Listen.
you: I do not hear anything.
teo: No. That is it. There is usually a hum, under this stair. It is a low D. Today they have put it off.
teo: You will hear people walk more quickly here now. They do not know why. They think that it is a draught.
teo: I have done two thousand pianos. Nobody ever rings me up when it is right. They ring, and they say, 'There is something the matter with me, I cannot settle.' And I go, and I do the A. And they make me a cup of tea, and they look so much better.
@talk deed,!court | bo | c.west.17 | 9-17
bo: Would you just hold that? It is only a lamp. I have got the wardrobe.
you: Is that not heavy?
bo: It is heavy if you argue with it. You have to let it think that it is walking.
bo: They always tell you, it is only furniture. And then you go to lift the armchair, and they say, 'Not that one.' There is always one. You put it in last, and you put it out first, and then they sit in it, in the empty room, and you have to go and look at the van for a bit.
bo: There was a moth in the wardrobe. I have let it out. I did it with my eyes shut.
@talk door,!court | pell | post.window | 9-17
pell: I am in a queue. I find it restful. Everybody is just behind somebody else.
you: Mr Pell. How are the forms?
pell: I have been having some difficulty with one of them. It is the one that says 'Reason'. There is a box. It is quite a small box. I have always written 'Comfort' in it.
pell: I went by there last evening. At Number 44. I was not on duty. There was a light in every window, and somebody was singing. I stood on the other side. I looked in my case, and I had nothing for it.
@talk hotel,!court | vane | plaza.pool | 14-17
vane: Do sit. I have been put out in the sun, like a rug. That large boy has carried me down. He said, 'Is it all right, Miss Vane?' and he had his eyes shut. I had to tell him where the stairs were.
you: How do you find it?
vane: Flat. It has all got very flat. In my day people went by as if they were being looked at. Now they look at their hand.
vane: There was a young man who asked me if I was all right. I said, 'I was painted by Moreau, dear, I was never merely all right.' And he sat down, and I told him about the archduke. He missed two buses.
@talk house.stay | teo | c.44 | 17-20
teo: It is in tune.
you: What is?
teo: The house. The boiler has an F. The lift has a C. Yolanda has an A, when she is calling somebody. If they are all at home at six in the evening, it is a chord.
teo: The door is upside down. It has made no difference to the sound.
@talk house.ours | crewe | c.44 | 15-17
crewe: I was only passing. I have a car somewhere.
you: Would you like to go up?
crewe: They have asked me. There is a chair, I am told. I have been as far as the second landing. There is a mark on the wall, there, where I hit it with a sledge.
crewe: I owned that wall for nineteen years. I never knew that it was still there.
@talk house.gone | yola | c.west.17 | 16-19
yola: It has got everything. It has got a thing in the wall that tells you how warm it is. I say to it, I know how warm I am.
yola: On Sunday there are seven of them. By bus! With pots! Miss Vane has made a friend on the bus.
yola: I look out of the window in the morning, and I think, now who is that? I do not know a soul. So I have started to say good morning to them. There is one who has said it back.
)T",
R"T(
@on chess
@talk board,!open | eddie | park.court | 11-18
eddie: Do not hurry me. I am thinking.
you: You are not at the board.
eddie: I carry it about with me. It is a game from March. I had the bishop in my hand, and I put him back. I have been wondering about it ever since.
eddie: You know why I play slowly? Everybody thinks that I am stupid. My wife was very ill, for two years. And I used to sit there with her, and we played, and I found out that if you take long enough about a move, then nothing else can happen.
eddie: It is not true, of course. But it is very nearly true.
@talk sixgames,!white | iggy | park.gate | 13-18
iggy: I am waiting for a bus. I am not going anywhere on it. I like to see how he comes in.
iggy: Too wide. You see? He will have to shuffle. I would have had him against that kerb like a letter in an envelope.
you: Thirty-four years?
iggy: The M4. Up, and down. People say, was it not dull? I had eighty people behind me, every hour, and I never once dropped one. I used to look at them in the mirror, and I would think, you are all mine, as far as 30th Street.
iggy: And now I have got the one. And I cannot see her in the mirror at all.
@talk sixgames,!open | bell | school.class | 14-16
bell: Do come in. Mind the volcano. It is not finished. It has been not finished since Tuesday.
you: How is Pia at school?
bell: She is very polite. She waits for the rest of us. She finished the arithmetic book in October, and she did not like to say so, so she had been drawing little hats on the fives.
bell: I asked her what she would like instead. She thought about it. She said, 'Could I be milk monitor?'
bell: There are people who write to me and tell me what she is. I have got her down for the milk.
@talk notebook,!open | lucia | ward.night | 0-6
lucia: Shh. That is Mr Abbott. He has only just gone off. He was a tram driver, and in his sleep he rings the bell.
you: Do you like nights?
lucia: People tell you the truth at four in the morning. In the daytime they say, 'I am fine, nurse.' At four they say, 'I had a dog.'
lucia: I am good at it. I sit there, and I look at all of the beds, and I know which one is going to be next. It is only that. You look at all of it at the same time.
lucia: Do not say it. I know what that is. I knew it when I took the job.
@talk professor,!white | voss | plaza.model | 10-16
voss: This model. It is wrong. The third tower. It should be. One square to the left.
you: It is a building, Professor.
voss: Everything. Is a position. I look at people. In the street. I see. Who is defended. That man. Is quite alone. He does not know it.
voss: I had a brother. He played. The flute. Badly. He laughed. When it went wrong. I have not thought of him. For some time. Why. Do I tell you this.
@talk open,!white | pia | baths.pool | 14-18
pia: I am not swimming. I am looking at the lines. On the bottom. They are straight, and then you put a foot in, and they go all like THAT.
you: Are you all right?
pia: Everybody asks me that. They all put their head on one side. I am all right. I only wanted to see what happens if you get up.
pia: Nothing happens. The chair is empty, and there is a clock. That is all it is. I thought that there would be a noise.
@talk chess.park | voss | park.court | 11-17
voss: I am. Seventh. In the queue.
you: And do you win?
voss: I have won. Twice. She gave me. The dollar back. She said. I was nice about it.
voss: I have it. Here. I have been given. Eleven cups. I do not know. Where they are.
@talk chess.academy | iggy | park.gate | 13-18
iggy: She rings up on Sundays. I put it on the loud, and I put it down next to the board, and she plays Eddie. He takes an hour. She does her homework in between.
iggy: I went up there. By bus. Four hundred miles. The driver let me sit in front. I said, you are very wide on the left. We got on like a house on fire.
@talk chess.rest | eddie | park.chess | 11-18
eddie: I keep it free for her. The fourth. People ask. I say, it is reserved. For when?
eddie: She came by, with wet hair. She looked at my game, she looked for about as long as a sneeze. And she did like that, with her eyebrows. And she went to get an ice.
eddie: So now I know that there is something. I have been looking for it since Thursday. I am so happy.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
