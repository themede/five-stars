// TalesHorn.cpp - The Quiet Horn: a trumpeter who has lost their nerve, and a girl who
// has not found out yet that one can. How the script reads: TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleHorn(int& n) {
    static const char* const text[] = {
R"T(
@tale horn | The Quiet Horn | horn | Somebody at the Low Note knows every tune the band plays, and washes glasses in time to them.
@cast del | Delroy Quince | glass washer, once a trumpeter | 30 | 0.93 0.74 0.42 | wipe | Everybody calls him Del. Fifty-eight, long hands, a voice like a door that has been oiled. Made one record that people still put on, and says that it was somebody else.
@cast ines | Ines Falk | pianist, the Low Note | 31 | 0.70 0.82 0.95 | arms folded | Plays every night but Monday, and on Monday she plays at home. Says what she means the first time, so as to have the second time for something else.
@cast mo | Mo Barbour | keeps the bar at the Low Note | 32 | 0.80 0.62 0.50 | counter | Owns the bar, the piano and an opinion on ice. Pretends that the club loses money, and that he minds.
@cast kit | Kit | busks on the stairs of the subway | 33 | 0.62 0.92 0.66 | bags | Seventeen, a borrowed trumpet, one good coat. Plays everything too fast, in case somebody stops her.
@cast orla | Orla Dace | tape library, Channel Seventeen | 35 | 0.88 0.70 0.88 | phone | Has filed forty years of television, and has watched it as well, which nobody asked her to.
@cast lomax | Mr Lomax | assistant producer, Channel Seventeen | 34 | 0.75 0.75 0.70 | call | In charge of something, and on his way to something else. Carries a telephone in each hand and has never put either down to think.
@cast serge | Sergeant Tully | lost property, 47th Precinct | 120 | 0.66 0.76 0.90 | paper | Has given back four thousand umbrellas, and has opened every one of them first. Believes that most things are not lost, only early.
@later del horn.stage | Has the Thursday again. Still washes his own glass.
@later del horn.school | Teaches the brass at the school on Wednesdays, and is afraid of nobody there but the triangle.
@later del horn.river | Plays by the river when the tide is right. He says that ships are the best audience: they never ask for anything twice.
@later kit thursday | Plays more slowly now. She says that the notes were in there all the time, they only needed letting in.
@page tune | A tune with a hole in it | On the record, just before the end of Slow Train Uptown, the trumpet stops for two whole bars. Everybody thinks it is the best thing on it. Del says that he had forgotten what came next.
@page pawned | What he got for it | Forty dollars, seven years ago. He has walked past the shop every week since, on the far side of the street, to see if it was still in the window.
@page night | Seven years, one night | He did not lose his lip, or his ear. One night on television he stood up, the red light went on, and nothing came. Nobody laughed. He says that he could have done something with laughing.
@page kit | Kit | She learnt the solo from the record. She had never heard that anybody else thought the silence was a mistake. She plays the silence too.
@page tape | Reel 40 | Forty seconds of a man who does not play. Then the pianist, who was not supposed to, comes in under him and holds the tune open like a door. He never saw that part. He had already gone.
@paper label score horn | SLOW TRAIN UPTOWN | D. Quince, trumpet. I. Falk, piano. / Take 1. / There was no take 2. | Pressed in this city
@paper ticket ledger horn | THREE GLOBE PAWN | One trumpet, silver plate, a dent in the bell. / Lent on it: forty dollars. / Owner says he will be back Friday. / Owner says he will be back Friday. / Owner no longer says anything. | Not for the window. It upsets people. - B.
@paper note letter horn | To whoever finds this case open | If you are reading this then I have left it somewhere again. / It is not worth anything. The horn is, a little. / Please do not play the second valve hard. It is shy. | D. Quince, care of the Low Note
@paper exhibit ledger horn | PROPERTY, 47TH PRECINCT | Exhibit A: one hat, soft. / Exhibit B: forty cents, a button. / Exhibit C: one trumpet, dented. / Nuisance: no. / Remarks: yes. | Given back to: the stairs at Hamilton Green
@paper bill poster horn | THE LOW NOTE / THURSDAY | Ines Falk at the piano / and somebody / you may remember | One set. No television.
@msg ines pawned | He came in and polished the brass rail for an hour without being asked. What did you do to him? Whatever it was, do it again. I.
@msg kit night | the old man by the river told me to play it slower. i played it slower. a woman CRIED. is that good? kit
@msg mo tape | If anyone asks, I am not putting a poster up. If anyone asks about the poster, it was cheap. Mo
@msg del horn.school | They have given me eleven children and nine instruments. Two of them hum. It is the best band I was ever in. Del
@msg del horn.stage | Thursday was full. I was sick twice before and not once after. I thought you should have the figures. Del
@msg del horn.river | High water at five tomorrow morning. No tickets, no chairs, bring a coat. Del
@trace pawned | poster | low.door | 0-24 | A small card in the window of the Low Note: Lost his nerve, about seven years ago, in or near this street. If found, please be polite to it.
@trace horn.stage | del | low.band | 19-24 | Evening. Water with nothing in it, that is my secret. | I still look for the red light. Then I look for Ines. Then I count four. | Do sit down. You make a draught, standing there.
@trace horn.school | poster | school.hall | 0-24 | On the notice board: BRASS, Wednesdays, Mr Quince. Bring your own breath. Wrong notes are welcome, and will be introduced to the others.
@trace horn.school | del | school.music | 8-17 | Shh. That is the third trombone. He has nearly found the way out. | I tell them: everybody stops, some day. You just count the bars, and you come in again. Nobody ever told me that part.
@trace horn.river | del | walk.mid | 4-9 | You hear how it comes back off the water? Half a second late. I have played with worse. | No, no money. The river gets terribly offended.
@trace kit.slow | kit | hall.orchard | 8-20 | I do the two bars. The quiet ones. People take their headphones off to find out what is wrong. | He says I have a good silence. Nobody ever said that to me at home.
@trace kit.fast | kit | hall.orchard | 8-20 | Fastest horn on two lines! He says that one day I will run out of road. I say, then I will turn round. | He does come and listen, you know. He stands behind the map, and thinks that I cannot see his feet.
@end horn.stage | Back on Thursday | He played the whole of it, and the two empty bars, and in the middle of the empty bars somebody at the back breathed in. He says that was the first time in seven years he was not alone in there.
@end horn.school | Mr Quince, Brass | He never went back on the stand. He has eleven of his own now, who go wrong every Wednesday, and carry on, because nobody has told them that it is the end of the world.
@end horn.river | The River Set | No stage, no light and no poster. At high water there is a horn by the river. Boats have been seen to go past more slowly than they had to.
)T",
R"T(
@mission glasses | Glasses in Time | mo low.bar | 0-24 | 40 |
= Mo at the Low Note thinks that somebody in his kitchen used to be somebody.
+ The man who washes the glasses at the Low Note is Delroy Quince, and he is on the record in the machine.
+[ask.straight] I asked him straight out. He broke a glass, and paid for it before it had stopped rolling.
+[ask.tune] I hummed it wrong, on purpose. He could not stand it. He sang me the right note.
> talk mo low.bar | Talk to the man behind the bar
mo: We are closed. We are open, but as far as the tax is concerned we are closed. What will you have?
you: Whatever is quiet.
mo: Then you have come at the right time of day. Listen. No, not to me. To the kitchen.
you: Somebody is washing glasses.
mo: Somebody is washing glasses in five-four. With a brush. Seven years he has worked for me, and I have never once heard him drop the beat. Glasses, yes. The beat, no.
you: Who is he?
mo: Del. That is what it says on the wages. I asked him what he did before, and he said: less.
mo: Now, I am not a curious man. But last night somebody put the old record on, Slow Train Uptown, and he walked out of the back door with a tray of forty glasses and stood in the alley until it was over.
mo: In the rain. With the tray. When he came in, I had forty glasses of rain.
you: And you would like to know.
mo: I would like forty clean glasses. But I would sleep better if I knew. Ines is at the piano, she has known him longer than anybody, and she will not tell me. Go and be a stranger at her. She likes strangers, they have not had time to annoy her.
> talk ines low.band page=tune | Talk to the pianist on the stand
ines: If it is a request, no. If it is Slow Train Uptown, no, and there is the door.
you: It is about the man who washes the glasses.
ines: Then it is Slow Train Uptown, and you are cleverer than you look. Sit there. Not on the stool. That is for my left foot.
ines: Do you know it?
you: Everybody knows it. It is in every machine in every bar.
ines: Then you know the place near the end where the horn stops. Two bars with nothing in them. People have written about those two bars. A man in Boston has a degree in them.
you: What about them?
ines: Nothing. That is what about them. Go and find the record, and read what it says on the label. All of it. People never read the bottom line, that is where they put the truth and the address.
~ines: B-Side has one. If the boy there tells you that it is worth more than twenty, laugh. He expects it.
> go rec.bside paper=label | Find the old record at B-Side Records
you: Here it is, between a polka and a man who whistles. 'D. Quince, trumpet.'
you: 'Take 1. There was no take 2.' Who boasts of that? Somebody who could not have borne to do it again.
> talk del low.room | Find Del in the band room of the Low Note
del: Mind the floor. It is wet from there to there, and dry from there to there, and after that it is nobody's business.
you: You are Del?
del: Since breakfast. Did Mo send you? If it is about the tray, I dried them.
? ask.straight | You are Delroy Quince. You made Slow Train Uptown.
del: Ah.
you: Oh dear. Was that one of the good ones?
del: They are all good ones until then. No, leave it. I will do it. It is what I do.
del: That was a young man with my name. He had a very nice hat. I do not know what became of him, but I have still got the feet.
? ask.tune | I have a tune in my head. It goes: da, da, dee, DUM...
del: No.
you: No?
del: Not dum. It goes up. It goes up, there, or how is the train going to get over the hill? Dee, DAA. Like that.
del: Oh, you are good. You are terrible at it, and you are very good. You got it wrong on purpose.
> talk del low.room | Hear him out
del: All right. You have ears, and you came in by the back, which I respect. I used to play. Then I stopped. It is not a story. It has got no middle.
you: Ines says that there are two bars on that record with nothing in them.
del: Ines says. Ines has been saying for seven years. You know what those two bars are? I forgot. That is all. I stood there, thirty years old, with my mouth full of nothing, and I thought: what comes next?
del: And then I remembered, and I came in, and everybody said: what courage! To leave it empty!
you: That could be courage.
del: The first time, it was luck. The second time there was a camera. I do not want to talk about the second time.
you: Do you still have the horn?
del: I have a brush and a bucket. They do not ask me for anything, and I can put them down.
del: But if you should ever be in Third Avenue, and I say if... there are three shops there with things in the window that people were going to come back for. I walk past. On the other side of the road.
you: Which one?
del: I do not go near enough to read the name. That is what the other side of the road is for.
)T",
R"T(
@mission pawned | Back on Friday | ines low.band | 0-24 | 60 |
= Seven years ago Del's trumpet went over a counter. Ines wants it back, and has saved up.
+ The trumpet was at Three Globe Pawn, under the counter, because it upset people in the window.
+[pay.all] I paid what was asked for it. The man looked ashamed, and put in the case.
+[pay.less] I read him his own ticket, with the Fridays on it. He took forty, and would not look at me.
> talk ines low.band purse=140 | Talk to Ines
ines: He said if. If you should ever be in Third Avenue.
you: How do you know that? I was alone with him.
ines: This is a jazz club, dear. The walls are made of ears and cigar boxes. Seven years I have waited for that man to say if.
ines: Here. A hundred and forty dollars. I have been putting it in the piano. If you have ever wondered why the low E buzzes, that was the twenties.
you: What if it has been sold?
ines: Then there is somebody in this city who has a horn with a dent in the bell the shape of my elbow, and you will find them. It was a very narrow stage.
ines: There are three such shops that he could have walked to with a heavy heart. The one with the balls over the door, the one that calls itself your relation, and the one, right over on the west side, which promises to be fair. When they have to promise, count your fingers.
> round blind paper=ticket page=pawned | Try the pawnshops for a trumpet with a dent
& pawn.max mo | ask after a trumpet | The one that calls itself your relation
mo: You will not remember me, I was only holding the door. Mo sent me after you, he says you forgot your gloves. You have no gloves? Then I shall tell him that you did.
you: What are you doing here, Mo?
mo: I am not here. I am getting a price for an ice bucket. No trumpets, I asked. He has a tuba, but the tuba has a family living in it.
& pawn.shake | ask after a trumpet | The one that has to promise to be fair
you: 'Trumpet, no. We had one. Did not sell, so we taught the dog to be afraid of it.' It is a cornet in any case. No dent.
you: He says, try the Globe. He says the Globe never throws anything away. He says it as one would say it of a neighbour's garden.
& pawn.globe | ask after a trumpet | Look for the balls over the door
you: One trumpet, with a dent. The man has gone quiet, and is looking under the counter.
you: It has a cloth over it, like a parrot. He says that it was in the window for a month, and three people came in crying, and one of them was the postman.
> go pawn.globe | Agree on a price for it
you: Forty was lent on it. He is asking a hundred and forty, and he is asking the floor.
? pay.all | Here is a hundred and forty.
you: He counted it twice, and then he brought the case out from the back, and a cloth, and a bottle of oil with an inch left in it. 'He always bought the good oil,' he said.
? pay.less | It says forty here. And 'Friday'. Eleven times.
you: He read his own writing for a while. Then he took two twenties, and gave me the case, and said that if anybody asked, he had been robbed.
> carry low.room slack=0 thing=a_trumpet_in_its_case shape=case | Bring the horn to the Low Note, and do not drop it
~you: It is lighter than I thought. All the weight is in the handle.
> talk del low.room | Give it to him
del: What have you got there?
you: You know what it is.
del: I know what it is. I am asking you what you have got there, so that you will talk for a bit, and I can look at the wall.
you: It is a case. Black. One of the catches is held with string.
del: That is a bow string. A cellist gave me that. Hot night in Baltimore, the catch went, and she took it off her own bow. You do not find string like that.
you: The man at the Globe said that you were always coming back on Friday.
del: I was. It was the day that kept moving.
you[pay.less]: It was forty dollars in the end. There is a hundred over, and I think that it belongs in a piano.
del[pay.less]: In the low E? So that is what it was. Seven years I thought she was playing it like that at me.
you[pay.all]: He put the oil in for nothing. The good one.
del[pay.all]: He remembered the oil? Well. There you are. You think that a man is a window with a price in it, and all the time he is remembering the oil.
del: Put it there. On the shelf. Between the soap and the other soap. I am not going to open it. I am only going to know where it is.
you: That is a start.
del: It is a shelf. Do not you go making a start out of a shelf.
> talk ines low.band paper=note | Tell Ines where the horn is
ines: Well? Did he shout?
you: He put it on the shelf. Between the soap and the other soap.
ines: Between the soap. Good. He washes his hands forty times a night.
)T",
R"T(
@mission valves | The Second Valve Is Shy | del low.room | 0-24 | 60 |
= Del has opened the case, only to look. Seven years are a long time for a valve.
+ The second valve of the horn is shy. It wants oil, patience, and nobody watching.
+ There is a girl under Hamilton Green who plays the solo from the record, with the hole in it.
> talk del low.room | See what Del wants
del: I want it understood that I opened it to look for moths.
you: Were there any?
del: No. There was an old bus ticket and a very stale mint, and there was a horn. And I thought, I shall just see if the valves go. For the metal. It is cruel to the metal otherwise.
you: And do they?
del: First one, like a duchess. Third one, grumbles, but goes. The second one has not spoken to me. I do not blame it.
del: It wants the grey soap, not the blue, and a soft cloth, and then somebody with small patience in big hands, or the other way round. Mine are shaking. You need not mention that to the piano.
> buy shop=7 item=4 thing=a_box_of_plain_soap low.room | Buy a box of soap powder at a laundry
~del: Not the kind with the flowers! She'll smell of lavender in every ballad.
> hand low.room del hand=valves | Free the valves of the trumpet
~del: Down, and let it come up by itself. You do not pull a shy person out of a chair.
del: There. You hear that? That little sigh. That is seven years coming out.
del: Now put it back.
you: You are not going to try it?
del: I have tried it. It works. I am delighted for it.
> talk del low.room | Ask him what is wrong
del: Nothing is wrong. Do you want to know what is wrong? I will tell you what is wrong. There is somebody playing my solo.
you: On the record?
del: On the stairs. In the subway, at Hamilton Green. I came through there on Sunday with the bar towels, and there it was, coming up the stairs at me like a dog that knows you.
del: Too fast. Oh, far too fast, like somebody running for a bus with the shopping. But every note. And then she got to the place.
you: The two bars.
del: And she stopped. She stood there with her eyes shut and played nothing, two bars of it, strict as a church. And I was on the bottom step with a sack of towels and I could not get my breath.
del: I went home the other way. I have gone home the other way since Sunday. It is forty minutes longer.
you: Shall I go and see who it is?
del: I cannot stop you. You could give her this, if you were passing. It is only the stale mint. No. It is an address. No, give it me back. Tell her... tell her that it is a train and not a fire.
> talk kit hall.green | Find whoever plays the solo at Hamilton Green
kit: Any song! Any song you like, a dollar, two for a dollar fifty, if you do not know the name just wave your arms about and I will get it!
you: Slow Train Uptown.
kit: Everybody wants that. I do it in one minute fifty. The man on the record takes four, but he had a chair.
you: I have a message for you. It is a train, and not a fire.
kit: Who says?
you: Somebody who came past on Sunday, with towels.
kit: The towel man? He cried on the stairs! I thought that somebody had died. I played a jig after it, to cheer him up, and he walked into the map.
kit: Is he a critic?
you: No. He is the record.
kit: He is the what?
> listen kit hall.green with=mo page=kit | Stand aside a little: she has started to play
~kit: Slower. Right. So, say the train is here... and that is the hill...
~mo: Excuse me, miss, do not stop. I only came down for the change machine.
~kit: Do you know this one? There is a bit where he does not play. I used to think that my record was scratched.
~mo: And is it?
~kit: No! I bought another one, with my lunch, and he does it there too. He just leaves it open. Like when you hold the door, and you do not know yet who is coming.
~mo: Forty minutes home, he walks. Because of you. I am his employer. I notice his shoes.
~kit: Then he should come by and say so. I do not bite. I have not even got the wind for it, playing slow, it is murder, playing slow.
you: Mo has given her five dollars, and put his hat on back to front. He says that he had something in both his eyes.
> talk del low.room | Tell Del about her
del: Well?
you: Her name is Kit. She is seventeen. She bought the record twice, because she thought that the silence was a scratch.
del: Ha!
del: Seventeen. I had a coat like that at seventeen. It was somebody else's too.
? kit.slow | She wants to learn how to do it slowly.
del: Then she is the only one in this city. Slow! You cannot teach slow. You can only stand next to it until some comes off on you.
del: Tomorrow night, then. Not here. Not for anybody. By the river, where you cannot tell who is making the mistake.
? kit.fast | She plays it in one minute fifty, and means to get it down.
del: One minute fifty! At that speed I would not have noticed that I had stopped!
del: You know, that may be the cleverest thing that anybody has done with it. Go so fast that the fear has to run after you. Let me hear that once. By the river, at night. Where nobody can see me run.
)T",
R"T(
@mission night | High Water at Midnight | del walk.mid | 0-24 | 70 | valves
= Del will play, once, by the river at night, if somebody makes sure that nobody is listening.
+ He played by the river for as long as a tug takes to go past. Then a dog barked, and he put it away, but he put it away slowly.
+[watch.lie] I told him that nobody had heard. It was kind, and he knew that it was not so.
+[watch.truth] I told him who had stopped to listen. He asked twice what the nurse had been carrying.
> talk del walk.mid | Meet Del on the river walk
del: Do not say anything encouraging.
you: I was going to say that it is cold.
del: Good. That is just what I need, stay like that.
del: Now this is how it is. I am going to take it out. I may put it back again directly. And I want you here, looking the other way, and if there is anybody, a policeman, a courting couple, a man from Boston, you tell me, and I am a person with a case.
you: What if they like it?
del: Then you tell me sooner.
> wait walk.mid del hours=22-4 | Wait with him until it is late
~del: You know what I have missed? The spit. Nobody tells you that. You give up music, and what you miss at four in the morning is emptying the spit.
del: That is late enough. There is no such hour as this. Nobody is responsible for it.
> watch walk.mid del with=mo | Keep watch, and look round when something moves
~you: A man with a dog. The dog has sat down. He is pulling, and it will not move.
~you: That is a nurse, on her way home. She has put her bag on the wall and is looking for something in it. She has been looking for a good while.
~you: Somebody has got off a bicycle, and is holding it very still, so that it does not tick.
~you: It is Mo. He is behind the lamp post. He is wider than the lamp post.
> talk del walk.mid page=night | Tell him what you saw
del: Well? Was there anybody? I heard a dog.
? watch.lie | Not a soul. Only the dog.
del: Only the dog. Hm. A dog with bicycle clips on, and a dog in good shoes, that knocked over a bin and said 'pardon'.
del: You are a kind person. I would not play cards with you, though, it would be stealing.
? watch.truth | Four people. None of them left until you did.
del: Four.
del: And they stood there? In this wind? And nobody was making them?
you: One was a nurse. She pretended to look for her keys for the whole of it.
del: Was she carrying much? After nights they are always carrying something. A nurse. Good Lord.
> talk del walk.mid | Ask him about the second time
del: You want to know about the camera. All right. It is dark, and I have got my gloves on.
del: Seven years ago Channel Seventeen has a programme. Half an hour, live, all the old names. I have a new suit. It has still got a pin in it. And they say: do the famous one, Mr Quince. Do the famous silence.
del: Do you see? They wanted me to forget. At eight forty-one and twenty seconds. They had it written down.
you: What happened?
del: The little red light came on. And I stood up, and I thought: I must be careful to stop in the right place. And I thought of it so hard that I never started.
del: I do not know how long. I have worked it out as a year. The man made a circle with his finger. Go on, go on. And I put the horn down on the piano, quite gently, and I went out past a man with a sandwich, and I did not stop until there was a shop with three balls over it.
you: And Ines?
del: What about Ines?
you: She was at the piano. What did she do?
del: I never asked her. I could not very well ask her that, could I? Whether I had left her there.
del: They will have it on a tape somewhere. They keep everything, those people. I dream that somebody plays it at a wedding.
> escape mo walk.mid | Somebody has been behind the lamp post all along. Lead him away before Del sees him
~mo: Wait! It is only me! I only wanted to say...
~mo: I am not built for this!
~mo: Tell him, no, do not tell him! Tell him that the bar towels are clean!
you: He has given up, and is sitting on a hydrant with his hat in his hands, humming it. All of it. In tune.
)T",
R"T(
@mission tape | Reel Forty | ines low.band | 0-24 | 80 | night
= The night that Del ran away is on a tape at Channel Seventeen. Ines knows something about it that he does not.
+ On the tape, after he has gone, Ines plays the tune alone, and leaves the two bars open for him, four times over.
+[tape.took] I took the reel for him to see. Miss Dace wrote 'lent' in the book, and a date a hundred years off.
+[tape.told] I left the tape where it was, and told him what was on it.
> talk ines low.band | Ask Ines about the night on television
ines: So he has told you. In the dark, I suppose, with his gloves on.
you: He says that he never asked you what happened next.
ines: No. For seven years he has not asked me, very loudly, every evening at six.
you: What did happen?
ines: I am not going to tell you. If I tell you, then it is Ines being nice. He has had seven years of people being nice, it has nearly finished him. He has got to see it.
ines: There is a woman called Orla in the tape library at Channel Seventeen. She has it, I know she has it, she sends me a card every year on the date. But there is a young man over her with two telephones who sells the old pictures by the yard. For a programme called 'Whoops'.
you: 'Whoops'?
ines: People falling into cakes. He has found reel forty. It goes out on Friday, between a bishop and a trampoline.
> go tv.desk | Go to Channel Seventeen
you: The young man at the desk has told me to take a seat. Two people are shouting on the other side of that door. One of them is shouting very quietly.
> calm orla tv.control with=lomax | Step in between Miss Dace and Mr Lomax
! lomax: It is forty seconds of a man doing nothing! It is hilarious! We put a tuba under it!
* You must be very busy, Mr Lomax. May I ask you only one thing?
lomax: One. I have a call on each side.
. It is only a television programme.
orla: Only! I have given my knees to that archive!
x You ought to be ashamed of yourself.
lomax: I have a department for that. It is on the second floor.
! orla: Forty years I have looked after what these people did. And he wants to cut them up for cake!
* Tell him who the man on the tape is, Miss Dace.
orla: He is Delroy Quince. He is alive, he is fifty-eight, and he is washing glasses in 24th Street, because of these forty seconds.
lomax: He is alive? They are not usually alive. Nobody said that he was alive.
. Perhaps there is another tape with a better cake.
lomax: I have got plenty of cake. I need a pause before the trampoline.
x He is young. He does not know any better.
lomax: I am twenty-nine! I have an assistant! Somewhere!
! lomax: Look, I do not make the rules. It has got to be funny, it has got to be short, and it has got to be Friday.
* Have you ever stood up in front of people and forgotten what came next?
lomax: No. Yes. At school. I was a tree.
lomax: I had one word. The word was 'wind'. My mother still does it at dinner. I do not go home a great deal.
. Friday is a long way off.
lomax: Friday is lunch!
x Then you will hear from our lawyers.
lomax: Everybody hears from lawyers! I hear from them on this one!
orla: Oh, let us see it, then. All of it. You have never let it run to the end, young man. You cut at forty seconds. Nobody has ever watched reel forty to the end but me.
lomax: There is more?
> choose tv.control page=tape | Watch the rest of the tape
orla: There. He goes out of the picture. Now look at the left hand of the piano.
you: She is playing his part.
orla: She is playing round it. She takes the tune right up to the place, and she stops, and she leaves him his two bars. Do you see her look at the door? And then she goes round and does it again. Four times. The programme ran over by three minutes, and the bishop had to be cut.
lomax: That is not funny at all.
lomax: That is... no. I am all right. I have something in my telephone.
orla: He was gone by then. He never knew. I wrote to him, care of the club, but you know how a man gets when there is a window in the envelope.
? tape.took | May I take it to him?
orla: It never leaves the building. It is the first rule. I made it.
orla: Lent, one reel. Due back in a hundred years. Sign there. And carry it flat, it does not like hills.
? tape.told | Keep it safe. I will tell him what is on it.
orla: That is better, perhaps. A thing on a tape is only a thing on a tape. If somebody comes up the stairs to tell you, you can ask them to say it again.
lomax: It is not going out on Friday. I shall put in the swan. Nobody was ever hurt by the swan. The swan was fine.
> talk del low.room | Go to Del
del: You have the look of somebody who has been watching television.
del: It is going to be in a cake programme. Mo told me. Mo tells me everything, he cannot carry it by himself. It is all right. I have been thinking that I might go to Ohio.
you[tape.took]: It is not going out. But I have got it here, and there is a machine in the office. It goes on after you leave, Del. For three more minutes.
del[tape.took]: What goes on? There was nobody there.
you[tape.told]: It is not going out. But it does not end where you think. It goes on for three minutes after you had gone.
del[tape.told]: There was nobody there to go on.
you: Ines was there. She played up to the place, and she left you your two bars, and she looked at the door. Then she played round, and did it again. Four times.
del: Four times.
del: In front of all those people.
you: They had to cut a bishop.
del: Seven years I have been washing glasses thirty feet from that woman, and thinking that I left her in a hole. And she was holding it open.
del: Would you go and see if they need anything out in front? Anything. For about ten minutes.
)T",
R"T(
@mission evidence | Exhibit C | kit park.carousel | 0-24 | 90 | tape
= Kit is sitting by the carousel, where one is allowed to play, and has got nothing to play on.
+ The police had taken Kit's trumpet away. To get it back, somebody had to show that it was a musical instrument, and not a nuisance.
+[proof.count] I counted the two empty bars for Del, with one finger. He came in again as if he had only gone to hang up his coat.
+[proof.quiet] I looked at the wall and left Del alone with the two empty bars. The sergeant did not breathe in either of them.
> talk kit park.carousel | Kit is sitting on the edge, with an empty bag
kit: They have got it. A policeman. A new one, he still had the creases in him. He said, 'Is that a trumpet?' and I said, 'What do you think that it is, a bicycle?' That was a mistake.
kit: He wrote it down. 'One nuisance, brass.'
you: Can you not go and ask for it?
kit: You have to say whose it is. It is my cousin's. If they ring him up, then he is going to look under his bed.
kit: This is the only place in the whole town where they LET you play. It is horrible. Nobody stops. If you are allowed to, then it is only a noise.
kit: I sang a bit. A man gave me a dollar to go home.
> talk serge cops.lost | Ask at the window for lost property, at the 47th Precinct
serge: Umbrella. Umbrella. Glove. Leg. What have YOU lost?
you: A trumpet. It was taken from a girl at Hamilton Green.
serge: Ah. Exhibit C. I have got it here, between the cake stand and the parrot cage. A and B were the hat and the forty cents. She can have those. There is a button, too.
serge: Now. Under the by-law of 1922, an instrument may be given back, and a nuisance may not. So I have to establish which of them it is.
you: It is a trumpet.
serge: So you say. Constable Webb has put that it made 'a sound like a door being told off'. And I have a box here for the truth, and I do not like to leave it empty.
serge: Bring me three persons who have heard it, and who would not say nuisance. And then somebody has to play it, here, at the window, so that I can hear for myself. Not the girl. The girl is a party to it.
? serge.parrot | What became of the parrot?
serge: He was claimed, by a lady. He made a full statement on the way out.
? serge.like | Do you like music, Sergeant?
serge: I have been at this window for twenty-two years. What I like is when nobody comes. But I shall listen. I have never yet given back an umbrella without opening it first.
> round | Find three people who have heard Kit play, and would sign for it
& hall.orchard | ask at the ticket window
you: The man at the window says that people miss their trains on purpose when she is there. He enters it as 'delays, pleasant'. He signed twice.
& hall.green | ask the woman with the pushchair
you: 'He will only go to sleep on these stairs,' she said. 'I have tried him on other stairs.' She signed, and so did he, in jam.
& green.rosen | ask at the flower shop
you: The florist swears that the roses open. 'On her day off I have to talk to them myself,' she said, 'and I have not got the breath for it.' She signed on a card with a heart on it. She had no other kind.
> call del | Somebody has to play it, and you only know one man who can
del: Low Note. We are closed. We are always closed when it is me who picks it up.
you: Kit's horn has been arrested.
del: Good. It is about time that somebody took her seriously.
you: They will let it go if somebody plays it. At a window, to a sergeant.
del: How many sergeants?
you: One.
del: Has he got a light on? A red one?
you: He has got a lamp. It is green.
del: Green. Hm.
del: I am not going to play it. You can tell him that. I know something about valves, that is all. There is a man coming to see about a valve.
> talk del cops.lost | He has come, in his apron
del: I took the bus. I got off it twice.
serge: Is this the expert?
del: I wash glasses.
serge: Then I dare say that your hands are clean. That is police property.
del: Look at that. Would you look at the state of that second valve! What does she oil it with? SOUP?
serge: Would you call it a nuisance, sir, speaking as an expert?
del: Any trumpet is a nuisance. It is a nuisance until somebody... Give me that cloth. No, the other cloth.
> hand cops.lost del hand=echo times=3 | He will only try the valves, he says. He plays a bit, and wants to hear it back from you
~serge: Take your time. I have not written anything.
~del: That was not playing. That was plumbing.
~serge: The constable has come down from upstairs. So has upstairs.
> choose cops.lost | He has got as far as the place with the hole in it, and has stopped, and is looking at you
? proof.count | (Count for him, with one finger, on the sill of the window.)
del: And there we are.
serge: You left a piece out. In the middle. I had my pen up. I thought, now he has broken it.
del: Yes. It goes like that.
serge: That was the best piece.
? proof.quiet | (Look at the wall, and leave him alone with it.)
serge: Is that the end?
del: No.
serge: No. I thought not. I was just going to say, somebody has left a door open. And then you came back in through it.
> talk serge cops.lost paper=exhibit | The sergeant is filling in a form
serge: 'Exhibit C. One trumpet. Heard by me, at the window, at ten past.' There is a line here for remarks. In twenty-two years I have always put 'none'.
serge: I have put 'yes'.
del: I have played in a police station. In an apron.
you: You have.
del: There were nineteen people on those stairs. I did not mean to count them. I counted them the way that I count glasses, to see if any of them was broken.
del: It does not mean anything. You are not to tell Ines. Or tell her in passing. If it should come up. If there should be a lull.
> carry hall.green slack=0 thing=Exhibit_C,_not_a_nuisance shape=horn | Take the trumpet back to Hamilton Green
~you: Three people have asked whether I can play it. One has asked me, very kindly, not to.
> talk kit hall.green | Kit is on the stairs already
kit: You GOT it! Did you have to say whose it was?
you: Nobody asked. They only wanted to know what it was.
kit: He has oiled it. The old man. I can smell it. I never knew that they went down so FAST.
kit: And it has got a label. 'Exhibit C.' I am leaving that on.
kit: He played it? THIS one? Did he do the hole?
you: Both bars.
kit: And did they clap?
you: Nobody clapped. The sergeant said 'hm'.
kit: From a policeman, that is an encore.
)T",
R"T(
@mission thursday | Two Bars | mo low.bar | 0-24 | 120 | evidence
= Mo has not put up a poster for Thursday. It is a very large poster that he has not put up.
+ It was a Thursday. There were two bars with nothing in them, and this time there was somebody in the room who knew what came next: everybody.
> talk mo low.bar paper=bill | Talk to Mo
mo: I have not put it up. I have only leant it against the outside of the building, on some nails.
you: 'And somebody you may remember.' Does he know?
mo: He carried the ladder! He thought that it was for the gutter!
mo: Listen, I am a businessman. I have sold sixty tickets to a thing that is not on. I have a pianist who says 'he will or he will not', and goes on filing her nails. I have a girl from the subway in my cloakroom who has eaten all the olives. And I have a man in the back who has washed the same glass since four o'clock.
mo: He asked for you. I said, for the glass? He said, for the horn. So go and do whatever it is you do. And if you should see Ohio on a train ticket anywhere, eat it.
> hand low.room del hand=echo times=3 | Warm up with him: he plays a phrase, you sing it back
~del: You do not have to be good. I only want to hear it come back from somewhere.
del: There. That is what it is, you see. That is all that it ever was. You say something, and somebody has heard it.
del: They will want the two bars. They will be sitting there with their mouths open like a nest.
you: What if you do forget?
del: That is just it. I have been asking the wrong way round. I kept thinking, what if I stop. I have stopped! I stopped for seven years! It was the longest rest in the history of the horn, and here I am, and nobody has gone home.
> talk ines low.band | See whether Ines is ready
ines: Is he sitting down or standing up?
you: Standing up.
ines: Then he will. Or he will go to Ohio. I have left the low E without any twenties in it, tell him. So that he can find it in the dark.
ines: Shall I tell you what I think? I do not mind. I would like him back up here, I am tired of the bass player. But I have watched people love that man into a corner before now. Whatever he does tonight, he had better be doing it because he wants to.
ines: You found the horn. You ask him. You ask him properly, and then you believe what he says. That is the hard part, people never do that part.
> talk del low.room | Ask Del what he wants
del: Is it full?
you: Sixty, and a nurse. She is sitting at the front, with her bag.
del: Is she? The nurse came?
del: Kit is in the cloakroom. I heard her through the wall, running it over. And do you know what I thought? I did not think, that is my solo. I thought: breathe, child, there is a hill coming.
you: Del. What do you want to do? Not Mo. Not the sixty.
? horn.stage | Go out there, if you want to. I will stand where the red light was.
del: Where the red light was. Right by the pillar. You would do that?
del: And if I stop?
you: Then it will be two bars. Or four. I have nowhere to be.
del: Give me my hat. No, not that. The other one. The one from the record, it is in the bucket cupboard, behind the mop. I always knew where it was.
? horn.school | Let Kit have the stand tonight. She needs somebody at the side who knows the hill.
del: At the side.
del: You know, there is a room at that school in 26th Street with eleven instruments in it, and nobody to say which end you blow. The caretaker drinks here. He asked me. I said, I am a man who washes glasses.
del: I would sooner stand at the side. That is not hiding, is it? If you can see all of them from there?
you: No. I think that it is called something else.
? horn.river | Take your coat. It is high water in an hour, and nobody has bought a ticket to it.
del: Oh, that is a wicked thing to say to a man with sixty people waiting.
del: No, but do you know, I was happy. On the river. I was so frightened that I could have bitten the case, and I was happy. I had thought that those were two different things.
del: Kit can have the sixty. She will do it in one minute fifty, and they can all go home early.
> reach need=!horn.stage low.band slack=2 | Quick: somebody has to tell Ines before the lights go down
ines[horn.school]: The girl? With him at the side? Well, now. Come up here, child, and spit out that olive.
kit[horn.school]: He says it is a train and not a fire. He says that if I get lost I should look at his hands. He is just THERE, look! By the mop!
ines[horn.river]: To the river. Tonight. With sixty people sitting here.
ines[horn.river]: Good. Then I know that he means it. Kit! Do you want to earn some money? No, you may not bring the bowl.
> listen low.door need=horn.stage ines with=del | Stand by the door, where the red light was
~ines: Good evening. This is a tune that you know. The gentleman has been away.
~del: I went out for a bit of air. It took me seven years to find some.
~ines: Four bars in, then. I will leave the door open.
~del: Leave it open. I am coming through it.
you: He got to the place. He stopped. One could hear the ice settle in the glasses. And he looked at me, and at the pillar, where there was no light at all, and smiled, and came in.
> listen low.door need=horn.school kit with=ines | Stand by the door and listen to Kit
~kit: Hello. This is a train. It is not a fire. I have been told.
~ines: Whenever you like, child. It has waited thirty years.
~kit: Is he there? I cannot see if he is there.
~ines: He is just where he should be. Look at the hands.
you: She got to the place, and shut her eyes. At the side, by the mop, a man in an apron held up two fingers, then one, and then he opened his hand. And in she came, right over the hill.
> go walk.mid need=horn.river | Go down to the river walk
you: He is there already. No hat, no light. A tug has cut its engine and is drifting, against all the rules of the harbour.
you: He plays it once, all through. The two bars have the whole river in them. When he has finished somebody on the tug says, quite quietly, 'Well, I'll be blowed,' and the engine starts again.
> talk mo low.bar | Find Mo when it is over
mo: I have taken four hundred dollars! On a Thursday! I shall have to tell the tax that I am open.
mo[horn.stage]: Did you see him? Did you see him not play? Finest thing I ever heard. I am going to have it put on the wall. A frame, with nothing in it.
mo[horn.school]: And he has given me notice! To go and teach! At a school! I said, Del, there is no money in it. He said, Mo, there is no money in this either, you have told me so every day.
mo[horn.river]: He never even came in. Sixty people sat here and listened to a girl eat olives and play like a runaway tram, and then somebody opened the window, and it came up off the water, just the end of it. And nobody said a word. I did not even ring the till.
mo: He has left his brush here. Washed, dried, wrapped up in a towel. I am not going to use it. I shall put it somewhere. Between the soap and the other soap.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
