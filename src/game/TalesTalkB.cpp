// TalesTalkB.cpp - what people have to say between the errands: Hollis Street, the fire
// house, the cab rank and the roof. See TalesTalkA.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleTalkB(int& n) {
    static const char* const text[] = {
R"T(
@on tunnel
@talk tin,!inspector | roz | terminal.bags | 9-18
roz: Do not tell me, let me look at you. Left glove. No? Then you have not lost anything yet. You will.
you: What has come in today?
roz: Two umbrellas, a set of teeth, half of a cello. How do you leave half of a cello? I will tell you how. There were two of them carrying it, and they had words.
roz: I had a man here last week, he said, 'I have lost my way.' I said, that is upstairs. And he laughed so much that he had to sit down, and then he told me all about it. I found him a hat. It was not his. It is now.
@talk follow,!walter | hob | sub.green | 10-16
hob: That one is late. You hear? He is coming in flat.
you: You can tell that from here?
hob: They have all got a note. The one with the bad door is an E. I do the G on top of it. Sometimes there is a lady who does the C, she has got shopping. We have never said anything to each other about it. We just do it, and then she gets on.
hob: They want to give me a machine, for the sweeping. It has got a seat. I would not hear a thing.
@talk small,!flood | vera | hall.orchard | 12-14
vera: It is my lunch hour. I go and sit in somebody else's station. It is like a holiday.
you: How is your father?
vera: He has cement in his ears. I washed his shirt, and there was a tiny little ladder in the pocket. About so big. It had eleven rungs. I put it back. I ironed round it.
vera: When I was small, he would come home and he never said what he had done. He would only say, 'We are under the bakery now.' And I lay in bed, and I thought of him under the bakery, with his lamp. I thought that he was holding it up.
@talk tiles,!flood | gus | walk.south | 6-9
gus: Too much sky. Look at that. There is nothing holding it. How do people stand it?
you: Do you never go out for pleasure?
gus: This is for pleasure. The doctor says, go out, look at the river. I look at it. I know what is under it. There are nine tubes, and four of those are mine.
gus: You see all those people going over that bridge, and they are thinking, what a wonderful bridge. And under them there are eleven thousand people who are thinking about their supper. That is a tunnel. If it is good then nobody ever thinks of you at all.
@talk inspector,!flood | tate | terminal.board | 17-19
tate: I am off duty. I come here to look at the 5:52.
you: Is it a special train?
tate: It goes past the end of our garden. It did when I was a boy. I used to stand on a bucket. The driver would lift one finger off the wheel. Like that. Just the one.
tate: I was going to be him. And then I turned out to be careful.
tate: There. That is her. She is thirty centimetres from the edge. Exactly. I do not even need the rule.
@talk walter,!flood | nell | park.pond | 11-15
nell: I have bought pink ones. For a change. I stood in the shop, and I thought, he has had yellow for all of these years, and he never even liked yellow. It was only that one can see it from below.
you: Do you still go to the grating?
nell: On the first. But I do not stand there any more as if it was a grave. I say, 'Mind the step, Walter.' I know what it looks like now, you see. There is a bench.
nell: He was terribly late for everything. I have been thinking, the only train that he was ever in time for is one which never leaves.
@talk tunnel.open | hob | hall.green | 20-24
hob: People come up to me now, and they whisper. 'Is it tonight?' I say, is what tonight? And I whistle it. The B.
hob: One man gave me a saucer. He just put it in my hand, and he got on his train.
@talk tunnel.secret | vera | hall.orchard | 12-14
vera: I cut three lunches now. He has got visitors. I have not asked who. One of them does not take butter.
vera: I went down there by myself, on my birthday. I sat on the floor, and I put my cheek on the platform, and I looked along it. You can see the end. It is the only one of all his tunnels where I have ever seen the end.
@talk tunnel.museum | nell | museum.hall | 10-17
nell: That is my scarf. The third from the left. I tell people. I should not, but I do. I say, 'I knitted that.'
nell: There was a small boy, who had his nose on the glass. And he waved. And I could have sworn. No. It will have been the light.
)T",
R"T(
@on cook
@talk market,!tray | june | terminal.oyster | 14-16
june: Do not tell Mags. I am having a second lunch. It is only a small one. It has got a crab in it.
you: Are they not feeding you?
june: They feed me wonderfully! I am just empty all the time! I ran up a ladder forty times today. Hal timed me. He says that I go up like somebody who has left the bath on.
june: The bell went yesterday, in the middle of the pudding. And I ran, and I looked back, and she was standing there with the spoon. She did not look sad. She was putting plates on top of the plates. She did it so gently. As if they were asleep.
@talk salt,!ninth | hal | fire.door | 9-12
hal: I retired. Nine years ago. They gave me a clock.
you: And you still come in?
hal: Somebody has to tell them that the clock is slow.
hal: I tell you what it is. You go home, and it is quiet. And you think, oh, how nice. And then on the third day you are sitting there, and a bell goes, somewhere, in a film. And you are standing in the hall with your boots on.
hal: Mags has never said a word. There was a plate. There has always been a plate. There are nine in the company, and I make ten, and she says that she cannot count.
@talk docks,!ninth | ruben | walk.mid | 18-21
ruben: I walk home along here. It takes longer. I like to have been out of it for a while before I am in it.
you: Hard day?
ruben: A cat. In a chimney. It was very rude. No, it was a good day. Everybody came back, and had an opinion about the cat.
ruben: They think that I count the hoses. When we get back. I walk down the line, and I look, and I go like that, with my finger. I have never counted a hose in my life.
@talk card,!ninth | mags | market.saffron | 9-11
mags: Hold that under your nose. What does it say?
you: It smells of hay. And a bit of metal.
mags: Of hay! Yes! It does, it does, I had forgotten the metal. Say it again. No, slower.
mags: I buy it because of the colour, these days. He weighs it out on a little scale, and I think, that is a crocus, and somebody has been on their knees for that. You have to be so careful with a thing that somebody has knelt for.
mags: Give me the next one. That one there. Now, do not be polite. Be a dog.
@talk ladle,!ninth | griff | c.eighth.21 | 12-18
griff: I am not limping. I walk like that.
you: How is the chili?
griff: I have had a letter from the Health. They wanted to know what I clean the pot with. I said, 'I do not. It cleans itself.' They have put it into a museum. The letter.
griff: You know what I cannot get over? I had hold of that Ladle for four years, and I never slept. I thought every night, somebody is making something better. And now somebody has. And I sleep like a baby.
@talk tray,!ninth | dunn | library.desk | 11-15
dunn: I am looking for a book. It is about onions. I do not know what one calls that. Is it Science?
you: Has the City sent you?
dunn: The City does not know that I am here. I have told them that I am at the dentist's.
dunn: I made a graph. How much is eaten, against how long it has been cooked by somebody who is cross. It goes straight up. I cannot put that into a report. I have it on the wall at home. My wife thinks that it is a mountain.
@talk cook.stay | june | market.roots | 9-11
june: She sends me by myself now! I have to snap them! I snapped a carrot at a man yesterday, and he APOLOGIZED!
june: And she asks me. Every time. 'What is it?' And I say, it is round. It is sort of round, and then there is a corner. And she shuts her eyes, and she says, 'Go on.'
@talk cook.stall | hal | market.gallery | 11-15
hal: That is my stool. It has not got my name on it, but there is a dent.
hal: It is the end that I cannot get used to. Of the meal. Nobody told me that there was an END. You sit there. It is quite pleasant. You could fold a napkin.
@talk cook.book | dunn | fire.door | 12-14
dunn: I have been asked to lunch. I have brought my own fork.
dunn: The City has asked me what became of the trays. I said that they are in use every day. They keep nails in them. It is what they had always been for, I think. They just had not met the nails.
)T",
R"T(
@on cab
@talk monday,!saturday | ozzie | terminal.clock | 5-9
ozzie: What? Where? Right! Where to?
you: You were asleep.
ozzie: I was resting the front half. I have done fourteen hours. There was a wedding, and then there was the same wedding again, only going the other way, and it was not speaking to itself.
ozzie: You know what Sol told me, on my first night? He said, 'They do not get in to go somewhere. They get in because they cannot stay where they are.' I thought, what is that supposed to mean? I was nineteen. I had to drive about for eleven years before I saw it.
@talk things,!friday | dinah | c.garage | 6-9
dinah: Five minutes. They have given me five minutes. I am looking at a tree.
you: Is it a nice one?
dinah: I have sent people to that tree for thirty-three years. 'On the corner, by the tree.' I had thought that it was bigger.
dinah: It is odd, when you have only ever said a town. I know that it is four minutes from here to the bridge. I know where it floods. I could send you to a door with a blue lamp. I do not know what blue it is.
dinah: He tells me. On the slow nights. 'There is a woman on 27th, Dinah, with a ladder and a cake.' And then he just lets me have it for a while.
@talk thursday,!sunday | faye | ward.a | 10-20
faye: Shh. She has only just gone off. She has had a very long day, she has been looking at a curtain.
you: Marigold?
faye: Marigold. Papa comes every morning with something from the shop. She has got a brass hook, and four washers. He says that she will be glad of them one day.
faye: He told me all about it. The rain, and the running. He had never told me that. All my life he has got up from the table when anybody said 'taxi'. I thought that he was car-sick.
@talk friday,!sunday | manny | c.rank | 18-21
manny: I am having lessons. From him. In the evening. I drive round and round the block, and he sits behind me, and breathes.
you: How is it going?
manny: He has not said anything for two whole streets. I looked round to see if he was dead. He said, 'Look in FRONT!' It was the nicest thing that he has ever said to me.
manny: I gave up one of the jobs. I sat there, and I had a tie on for each of them, and I could not remember which one I was wearing.
@talk fare,!sunday | step | shop.hardware | 9-18
step: Can I help you? Oh. It is you. You need not buy anything.
step: I took a cab on Friday. By myself. Four streets. I paid him before we had started. I paid him again in the middle.
step: I told the driver all of it, and he stopped the car, and he turned round, and he said, 'You are HIM!' They know about me. They have been telling it to each other for thirty years. In some of them I have got a wooden leg.
@talk cab.radio | ozzie | c.rank | 5-9
ozzie: I leave it on now, when I park. The radio. My wife came down in her slippers to see where I was. She got in. We sat there until it was light.
ozzie: He was telling Dinah about a man with a tuba. She said, 'And did it go in?' And he said, 'Dinah, it went in, but HE did not.'
@talk cab.school | manny | c.garage | 9-17
manny: I passed. On Tuesday. He gave me a certificate. He had typed it himself, with his glasses on. It says that I may be let out.
manny: It says, 'Brakes like a gentleman.' I have had it framed. I have got a degree in business. That is in a drawer.
@talk cab.road | dinah | c.garage | 6-9
dinah: He rang. From a place with one street. He said, 'Dinah, I told the driver to turn left, and he turned left.' He was so pleased.
dinah: I am taking a week. In June. I have never had a week. He says that he will be at the station. He says that I will know him, he will be the one who is telling the porter where to park.
)T",
R"T(
@on roof
@talk soil,!frost | crumb | halloran.door | 8-11
crumb: You again. Have you wiped them?
you: Yes, Mr Crumb.
crumb: Hm. You have. You have done the heels.
crumb: They all think that it is about the marble. I do not care about the marble. There were four hundred people who came through this door every morning, in the old days, and there was one of them who used to say, 'It looks nice, Mr Crumb.' One. And you never knew which day it would be. So you had to do all of them.
crumb: I went up to see about those buckets. There is a green thing in the third one. It was not there on Monday. I have not told anyone.
@talk seeds,!lease | okoro | c.eighth.21 | 17-20
okoro: Stand there. A bit to the left. You are keeping the sun off my curtains.
you: How are the curtains?
okoro: They are flowering. That young fireman has been back, he had a form, and I gave him a pepper. He went the colour of his engine. He said, 'Mrs Okoro, that is the best curtain that I have ever eaten.'
okoro: I had land. Did you know that? From the road to the river. You could walk for a morning. And now I have got eleven tins. And I will tell you something, I know each of those tins better than I ever knew that land.
@talk bees,!ripe | bram | roof.west | 10-16
bram: You may come nearer. You are not wearing perfume. That is considerate.
you: Are they settling in?
bram: They have had a meeting. They do it with their behinds. One of them has found the flower market on 15th. She came back and told all of the others, and they simply did not believe her. They made her do it twice.
bram: I used to work in an office. I was a person who sent things on. And my uncle died, and he left me a hat and a box, and I opened it, and there were nine thousand people who all knew what they were for.
bram: I handed in my notice with a sting on my nose. It was the best conversation that I ever had with that man.
@talk frost,!ripe | delphine | halloran.roof | 16-19
delphine: You want the table by the rail? It is taken. They are all taken. No. Sit there. That is mine. I never use it.
you: What a view.
delphine: What? Oh. Yes. Is it still there?
delphine: I will tell you what I see. I see forty glasses, and that one has got lipstick on it. I came to this city with one suitcase, and I went up the Vandermeer Building, and I looked at all that, and I cried. And I thought, I am going to have a piece of that. And I have got one. And I have had my back to it for nine years.
@talk lease,!ripe | tilda | cooper | 12-14
tilda: I am eating a sandwich. It weighs two hundred and ten grams. I beg your pardon. I cannot stop.
you: Do you always weigh things?
tilda: I have been doing it since I was small. I used to lie awake because the ceiling was up there. My father was an engineer as well. He did not say that it would not fall. He showed me why. He drew it for me on the sheet, with a pencil. All the little arrows.
tilda: That is what I do, really. I go about, and I tell people about the arrows.
@talk roof.school | crumb | school.hall | 8-10
crumb: I am here about the floor.
crumb: Thirty of them. With boots on. I stood there with my broom, and one of them came up to me, she was about so high, and she said, 'It is not dirt, you know. It is EARTH.' And she explained it to me. With her hands.
crumb: I said, is it? I said, tell me that again.
@talk roof.share | bram | halloran.roof | 17-20
bram: I have been given a drink. It has got mint in it. I know that mint.
bram: There is a lady over there who asked me if they sting. I said, only if they are fond of you. She has moved her chair nearer.
@talk roof.many | pip | c.fifth.31 | 8-10
pip: I cannot stop! I have got number four at nine, and number nine at eleven! Do I look taller? I feel taller. It is all the ladders!
pip: I have got a window now. In the new room. It looks out on a wall. I have put a bean in front of it. It is halfway up. When it gets to the top it is going to be able to tell me what is there.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
