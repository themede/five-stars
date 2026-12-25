// TalesTunnel.cpp - Pump Nine: a man who worked under the city for forty years, and
// what he goes down there for now that nobody pays him. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleTunnel(int& n) {
    static const char* const text[] = {
R"T(
@tale tunnel | Pump Nine | tunnel | A woman at Hamilton Green asks people whether they have seen her father. He is not lost. He goes somewhere every day, with two lunches.
@cast gus | August Moravec | tunnel worker, retired | 62 | 0.88 0.76 0.52 | pockets | Seventy-two, hands like shovels that have been kind to people. Went under the city at twenty and came up at sixty-five, and has never quite got used to weather.
@cast vera | Vera Moravec | his daughter, sells tickets | 57 | 0.80 0.82 0.95 | arms folded | Sits in a glass box at the station all day, and has been worrying behind it for three years. Has her father's hands, and hides them.
@cast tate | Lowell Tate | inspector of works, underground | 64 | 0.72 0.76 0.74 | paper | Inspects things. Has a torch, a book, and a rule for what may be thirty centimetres from what. Wanted to be an engine driver.
@cast nell | Nell Ames | brings flowers to a grating | 59 | 0.92 0.70 0.78 | bags | Every first of the month she lays a bunch of something yellow on an iron grating in the pavement, and stands there until the train has gone by.
@cast hob | Hob | sweeps the platforms | 66 | 0.72 0.88 0.62 | sweep | Twenty-two, whistles with the trains, a third above. Finds everything that anybody drops, and gives most of it back.
@cast roz | Roz Kettle | keeps the cupboard of lost things | 61 | 0.95 0.82 0.60 | counter | Knows what a person is like by what they leave on a train. Will not say what she has got you down for.
@later gus tunnel.open | Is stationmaster for one night in the year, in a cap. For the other three hundred and sixty-four he polishes the cap.
@later gus tunnel.secret | Still carries two lunches. One of them is for whoever has come down.
@later gus tunnel.museum | Goes to look at it on Tuesdays, when it is free. Stands behind people, and coughs when they lean on the glass.
@later nell walter | Knows where to find Walter now. He is the third from the left, and he is laughing.
@page tin | Two lunches | One with mustard, and one without. Gus does not like it without. Vera has cut both of them every morning for three years, and has never asked.
@page hollis | Hollis Street | In 1968 they dug a station between Cathedral and Hamilton Green. Forty men, three years. Then the money went, and they were told to fill it in again. It took eleven days. It was never on any map.
@page small | One to twenty | Two platforms as long as a bed. Forty-one lamps out of pocket torches. Tiles cut from dropped saucers. On the platforms there are forty people, each as high as a thumb, and each of them is somebody.
@page walter | The fortieth man | Walter Ames did not come up on the last day of the filling in. Gus had changed shifts with him. There are thirty-nine figures in Hollis Street, and a space on the bench.
@page grating | Something yellow | The grating in the pavement is all that there is of Hollis Street above the ground. Nell found out where it was from a map that a man left on a bus.
@paper tin ledger tunnel | FOUND ON TRAINS, ONE WEEK | 1 lunch tin, dented, A.M. on the lid. / 14 gloves, all left. / 1 tooth. / 1 cello, with cellist asleep. / 1 letter beginning 'By the time you read this'. / 1 lunch tin, the same one, again. | R. Kettle, Lost Property
@paper plan ledger tunnel | HOLLIS STREET STATION, 1968 | Two platforms, forty-one lamps. / Tiles: sea blue, a cream border. / One bench at the north end, FOR THE USE OF PASSENGERS. / Struck out in red, across all of it: / NOT PROCEEDED WITH. | On the back, in pencil: Yes it was.
@paper crew photo tunnel | The Hollis Street gang, 1971 | Forty men with shovels. They have just been told, and not one of them is looking at the camera except for the third from the left, who is laughing. | Back row: Moravec. Front: W. Ames.
@paper report letter tunnel | REPORT ON PUMP ROOM NINE | Pump: sound. / Valves: sound, and recently oiled by somebody who loves them. / Dimensions: as drawn. / Other remarks: The undersigned was shown nothing, and it was the best thing that he has seen in nineteen years. | L. Tate, Inspector of Works
@msg vera follow | He came home and he was whistling. He has not whistled since Mama. What is down there? No, do not tell me. Is it warm? Vera
@msg roz tiles | Somebody handed in a sea blue saucer today. It is not broken. I have dropped it for you. Roz
@msg tate inspector | I do not wish to know anything. I should only like to mention that the regulation height of a platform is one metre and ten. If one happened to be building one. L.T.
@msg nell walter | I made him a scarf. It is as long as my finger. I hope that is about right. Nell A.
@msg gus tunnel.open | Two hundred and six people, one at a time, down that stair. Nobody pushed. A lady cried. A boy asked when the next train was. I said, soon. A.M.
@msg gus tunnel.secret | Mustard or without? A.M.
@msg vera tunnel.museum | They have put up a sign that says DO NOT TOUCH, and he goes and straightens the bench when the guard is not looking. The guard is always not looking. Vera
@trace tin | board | hall.green | 0-24 | A card in the ticket window: IF YOU HAVE LOST SOMETHING, IT IS NOT GONE. IT IS WITH ROZ.
@trace walter | flowers | c.fifth.31 | 0-24 | Yellow flowers on an iron grating. A train goes by underneath, and all of them nod.
@trace tunnel.secret | gus | pump | 8-20 | Shut the door. There is a draught, and the lamps do not like it. | Third from the left. You can say good morning to him. Everybody does.
@trace tunnel.open | poster | hall.green | 0-24 | HOLLIS STREET STATION. Open one night in the year, from the last train to the first. Mind the gap, it is two centimetres.
@trace tunnel.museum | gus | museum.hall | 10-18 | They wanted to put 'artist unknown'. I said, I am standing here. | You see the bench? That was a cigar box. He would have liked that. He could not stand cigars.
@trace inspector | tate | sub.green | 7-10 | I am only inspecting the edge. It is a very good edge. | One likes to be here when the first one comes in. For purposes of inspection.
@end tunnel.open | One Night a Year | On the last night of November, after the last train, a door is open at the end of the platform. They go down one at a time, and forty-one lamps are on. Nobody has told the city. Half of the city was there.
@end tunnel.secret | Yes It Was | Nobody knows about it but eight people, a pump, and the trains. It has got a timetable now. Everything on it is on time, because nothing has ever left.
@end tunnel.museum | Artist Known | It stands under glass in the great hall, between a bishop and a boat, and there is a card with forty names on it. The guard says that it is the only thing in the building at which people wave.
)T",
R"T(
@mission tin | Two Lunches | vera hall.green | 0-24 | 40 |
= Vera's father goes out every morning with two lunches, and comes back every evening with dust on his hat. He retired seven years ago.
+ Gus Moravec's lunch tin gets lost on the train every week. It has been to the end of the line more often than the conductor.
> talk vera hall.green | Talk to the woman in the ticket hall
vera: One or two? Rides. How many?
you: You were asking people about your father.
vera: Was I? I was asking people whether they wanted one or two. And then sometimes I ask the other thing. It slips out through the little hole.
vera: He is not lost. I want to say that first. He is seventy-two, he knows this railway better than the rats do. He was under it for forty-five years. He dug half of it with those hands.
vera: Only, he retired. There was a clock. They gave him a clock! And the next day he got up at five and put his boots on, and I said, Papa, where are you going? And he said: Out.
vera: Every day since then. Out. With two lunches! Who is the other lunch? I am fifty, I do not mind if there is a lady! I would like to know what she likes! He says, no mustard. That is all that I have got out of him in seven years. No mustard.
you: And you see him go through here?
vera: At ten past six. He says, 'Good morning, one please,' as if I was a stranger. And he winks. And then he does not get on the train.
vera: Today he came back up again after a minute, and all white, and he had not got the tin. He left it on the bench, and it has gone off to Uptown without him. He would not let me ring anybody. He just sat down there, on the stairs.
vera: Roz has the lost things. At the terminal, by the baggage office. I cannot leave my window. Would you? It is only a tin. But you did not see his face.
> talk roz terminal.bags paper=tin | Ask about a tin at the lost property counter in Harlan Terminal
roz: Name? Not yours. The thing's.
you: It is a lunch tin.
roz: Dented? 'A.M.' on the lid? That is not lost, my love. That is a commuter. It comes in every week. I have thought of getting it a season ticket.
roz: I had a look inside. I always look, it is how you find out where they live. Two cheese, one with, one without. And a little bag with something in it that I could not make out. So I had it on the counter, and I thought about it the whole of my break.
roz: Here. What would you say that is?
you: It is a tile. A blue one. It is as big as a fingernail.
roz: It has been CUT. With a file. All four sides. There are thirty of them in there, and not one is crooked. Now you tell me what sort of a lady that is for.
roz: I have a picture of everybody in my head, you know, from what they leave. Him I have got down as a jeweller. For mice.
~vera: Have you got it? Is it all right? He is still on the stairs. He says that he is only counting them.
> carry hall.green thing=a_lunch_tin,_rattling shape=tin | Take the tin back to Hamilton Green
~you: It rattles when I run. It sounds like very small teeth.
> talk gus hall.green | Give the tin back to the old man on the stairs
gus: Is it open? Has somebody opened it?
you: Only Roz.
gus: Roz does not count. Roz opens everything.
gus: Thirty. They are all here. I thought, well, that is it, they have gone in a bin at Uptown, that was the winter. It takes me an hour, one of those. The eyes are not what they were.
you: What are they for?
? tin.ask | Who has the lunch without mustard?
gus: Ha. She told you about that.
gus: A friend of mine. He could not stand it. He said that it was like being shouted at by a sandwich. He does not eat a great deal nowadays.
? tin.leave | You need not tell me.
gus: No. I need not.
gus: You are the first one who has said that. They all say, 'You can tell ME.' And then I think: can I? What have you done?
gus: You brought it back at a walk. I heard you on the stairs. Most people would have run, and I should have had sixty of them.
gus: Tell my girl that I am going out.
)T",
R"T(
@mission follow | Out | vera hall.green | 0-24 | 50 |
= Vera would like to know where Out is. She does not want to know what it is. Only whether it is warm.
+ He goes down to Hamilton Green, walks to the end of the platform, and is gone. There is a door there, painted the same colour as the wall.
+ Pump no. 9 has run for eleven thousand hours without a rest. Somebody has been oiling it.
> talk vera hall.green page=tin | Talk to Vera at her window
vera: He slept in his boots. I found him at the table this morning, with a magnifying glass in one eye.
vera: He says that he has got to get on. 'I have got to get on, Vera, there are only so many winters.' What does one say to that? I gave him an egg.
vera: He went by at ten past six. 'Good morning, one please.' You could go after him. I do not want to know what it is! If I know, then I have to have an opinion. I would only like to know whether it is dry.
vera: Hob sweeps down there. He sees everything. He is a good boy, but he will only say it if you help him with his whistling.
> talk hob sub.green | Go down to the platform and talk to Hob
hob: Listen! No, wait. Wait for it. Here she comes. That one is a G. If you whistle the B on top of it, just as the doors go...
hob: There! Did you hear that? The whole station did it with me!
you: Did you see an old man come down here? With a lunch tin?
hob: The Colonel? He is not a colonel. I call him that, because he walks on the yellow line as if he had drawn it.
? hob.whistle | (Whistle the B.)
hob: That was a C. But you meant it. Nobody ever joins in, you know. They look at the map.
hob: All right. He goes along there. Right to the end, where it says that one must not. And then there is a train, and when the train has gone he has gone too. And I have swept that end, and there is only the wall.
hob: Only, the wall is clean. Just there. In one place. As high as a hand.
? hob.ask | Where does he go?
hob: He has a right to go. I mean, I have never seen a man with more of a right to a platform.
hob: Down there, all right? Past the sign. I have never said anything. If they knew that there was a door in the wall they would only put a lock on it, and he would have to dig.
> find pump size=4 shape=key thing=a_hidden_handle | There is a door at the end of the platform. Go down, and look for a way in behind the pump
you: There is a second door behind the pump, and a handle that is warm from somebody's hand. It is locked from the inside. There is a light under it. It is a yellow light, and there is a very small shadow going to and fro in it.
gus: You had better come in out of the wet, now that you are here. No, do not. Stop there. Stay by the pump. I have not decided.
> talk gus pump | Talk to Gus at Pump Number Nine
gus: That is Nine. Say good morning to her. Eleven thousand hours without a rest. If she stops, it takes forty minutes, and then you can swim to Cathedral.
you: Do you look after her?
gus: Somebody has to. They have a man for it, he comes with a torch on the first of the month, he looks at the dial and writes 'sound'. He has never put his hand on her. How would you know how somebody is, if you never put your hand on them?
gus: It is not her that I come down here for. But she is on the way.
gus: You were with Vera. Did she cry?
? vera.dry | She only wanted to know if it was dry.
gus: Dry! She would. When she was six I took her down to the face, at Cathedral. Forty men there, with mud up to here. And she said, 'Papa, why has nobody given them a towel?'
gus: You can say that it is dry. Behind the door it is dry. Out here you want a hat.
? vera.lady | She thinks that there is a lady.
gus: A lady! Down here! What would I say to her? 'Mind the sump'?
gus: Her mother was the lady. She knew where I went. She never came down. She said, 'Gus, you have the whole of the underneath of the city, let me have the hall cupboard.'
gus: Come back on Thursday. She has got a valve that sticks, it wants two people. If you do it nicely, then I shall see about the door.
)T",
R"T(
@mission small | One to Twenty | gus pump | 0-24 | 60 |
= Pump Nine has a valve that sticks. It wants two people. After that he will see about the door.
+ Behind the pump there is a station. It is as long as a bed, and it has forty-one lamps, and it is called Hollis Street.
> talk gus pump | Go down to Pump Nine
gus: You came. I had it at evens.
gus: Now listen to her. Hear that? Tock, tock, TICK. There ought not to be a tick in it. It is the bypass. If I hold this one, and you take those three, and neither of us sneezes.
> hand pump gus hand=valves | Set the valves of Pump Nine
~gus: That way. The other that way. My way, that is it.
~gus: She is holding her breath. Go on, my girl. Go on.
gus: Tock, tock, tock. There. That is another eleven thousand.
gus: Give me your hands. Hm. There is oil on them. You did not wipe them on the wall, you wiped them on your trousers. All right.
gus: Shut your eyes. No, really shut them. There is a step. Mind your head. Now stand still, I have to put on the lamps.
> go pump paper=plan page=small | Open your eyes
you: There is a railway station. It is in here, on two doors laid over barrels, and it is as long as a bed.
you: Blue tiles, a cream border. Turnstiles, made of hairpins. There are forty-one lamps, and they come on one after the other, from the far end towards me, as if somebody was walking along and switching them on.
you: There is a clock. It is going. There are people on the platforms. They are no higher than my thumb, and not one of them has the same face.
gus: You can breathe. Only, not on the turnstiles.
> talk gus pump page=hollis | Ask him what it is
gus: Hollis Street. You will not have heard of it.
you: I know Cathedral, and Hamilton Green.
gus: In between. Nineteen sixty-eight. Half of us lived up there, on those streets, and it was twenty minutes' walk to a train with a child on your arm. And they said, you shall have a station. And you shall dig it yourselves.
gus: Three years. Do you know what it is like to dig your own station? My wife used to come and stand at the fence. She said, 'Which bit is ours?' I said, 'That is the stair, that you will come down.'
gus: It was finished. People think that we had only made a hole. The TILES were up. The lamps were in. We lit it, one night, only us, so as to see. We all stood on the platform with our hats off, like fools, and waited for a train.
gus: And on the Monday a man came with a paper. No money. Not proceeded with. Fill it in.
gus: It takes three years to dig a station. Do you know how long it takes to fill one in? Eleven days. They made us do it. It was on the same contract.
you: And so you built it again.
gus: Somebody ought to have a station.
? small.who | Who are the people?
gus: Us. That is all of us. That is Big Tom, with the lamp. That is Skelly, he had a wooden leg, he said that it was an advantage in the wet. That one is asleep, that is Moore, he was always asleep. That is me. I have made myself a bit taller.
gus: There is nobody missing. No. That is to say. One. I cannot get him right.
? small.how | How long did it take?
gus: Seven years. The first year was only the stairs. You think that it is the tiles? It is not. It is stairs. If the stairs are not right, then nobody will ever believe that anyone could come down them.
gus: She came down them. In here. You see her? The green coat. That is my wife. She has got the first ticket.
gus: Nobody has ever seen it but you. And Nine. I do not know why I have shown you. You wiped your hands.
> talk vera hall.green | Vera is at her window, not asking
vera: I am not asking.
you: It is dry.
vera: Is it? Good. That is all that I wanted. I am not going to ask anything else.
vera: You have got a very odd look on your face, though. It is how people look when they come out of the cinema in the daytime.
vera: Tell me one thing. Is it a good thing or a bad thing? No. Do not. Is it a BIG thing?
you: It is quite small.
)T",
R"T(
@mission tiles | Sea Blue | gus pump | 0-24 | 70 |
= The north wall of Hollis Street is short of a hundred and six tiles, a lamp, and something to make the rails sing. None of it is to be had in shops.
+ The tiles are made of saucers, the lamps of pocket torches, and the bench of a cigar box. All that the city drops, Gus picks up.
+[roz.knows] Roz knows what it is all for. She has not been told. She worked it out from the cigar box.
> talk gus pump | See what Hollis Street is short of
gus: Sit down. Not there, that is Uptown.
gus: I have to finish by the end of the month, and I am short of the north wall. And my knees have had enough. So I will tell you what I need, and I will tell you how I found the last ones. I do not know where they come from. I only know what they were like.
gus: First of all, blue. It has got to be sea blue, with a bit of green in it. I got the last of it from a saucer, in a place where a lady sings to the coffee. She breaks one a week. She does it at the high note.
gus: Then a bulb. As big as a pea. Off a toy, or a torch. There is a man on Tenth Avenue who has a shop full of things that hum. He throws them out because they are too small for his fingers.
gus: And then I want the wire. It has to sing. When a train is coming, the rail sings before you can hear it, and mine is dumb. I thought of a piano. Somebody must have broken a string.
gus: And a cigar box, if you see one. There are some gentlemen who come out of the steam with them, on 24th Street.
> round blind | Find four small things for a small station
& cafe.crane | ask for broken saucers | Sea blue: a saucer, where a lady sings to the coffee
you: She hit the high note as I came in. There were eleven pieces. She gave them to me in a napkin, and said that it was a nicer end than most of them have.
& radio.spark | ask for a very small bulb | A bulb like a pea: a shop full of things that hum
you: 'Nobody has ever asked for the small ones,' said the man. He has given me a jam jar of them. He wanted to know if it was for a doll's house. I said, in a manner of speaking.
& low.band | ask for a broken piano string | A wire that sings: somebody who breaks strings
you: Top D sharp. 'It broke in the middle of a ballad,' says the pianist. 'Give it something fast to do.'
& baths.desk | ask for an empty cigar box | Gentlemen with cigars, who come out of the steam
you: Two cigar boxes, and one of them still smells of a very good Christmas. The attendant has also given me a tile. It is the wrong blue, but she had seen me looking at the wall.
> talk roz terminal.bags | Roz has heard that somebody is collecting saucers
roz: Blue china. Bulbs. A wire. And now it is cigar boxes. I have been ticking them off.
roz: I said a jeweller for mice, and I take it back. I have been doing this for twenty-six years, and I have only once been wrong, and that was twins.
? roz.knows | What do you think that it is?
roz: He was on the digs. There is a badge in that tin, under the lid. Forty-five years. And then blue tile, and a cream one, and very small lamps, in a row.
roz: He is making a station. He is making one of ours. Is he not?
roz: You need not say anything. You have gone the colour of a yes. I shall not breathe a word. I only want to know, has it got a lost property?
? roz.guess | It is a hobby of his.
roz: That is what they said about the man with the submarine.
roz: All right, keep it to yourself. That is right. But you tell him from me that it ought to have a cupboard. With a hatch. A station that has nowhere to put what people have lost is only a corridor.
roz: Take this. It has been in the drawer since before my time. It is a doll's umbrella. Nobody will come for it now. She will be about sixty.
> carry pump thing=a_napkin_full_of_the_sea shape=tile | Take it all down to Pump Nine, and do not add to the pieces
~hob: Colonel's friend! Listen! If you walk at that speed you jingle in D!
> hand pump gus hand=needle times=5 | Set the tiles with him, one by one
~gus: Wait for it. The glue has to be just so. Now. There. That is one. A hundred and five.
~gus: You have done this before. No? You have got the thumb for it. It is a gift, a thumb.
gus: Listen. No, do not talk. I have got the wire under the rail. Now we wait. The real one is due in, over at the Green. Two minutes.
gus: You hear it? It is SINGING. Mine. Before the train is even in. They will be putting their papers away. Moore will be waking up.
gus: What is that? An umbrella? Who has thought of an umbrella? That is for her. She was always leaving it on things. Put it over her arm. Go on, you do it. My hands are too big today.
)T",
R"T(
@mission inspector | Sound | vera hall.green | 0-24 | 70 |
= Mr Tate has a torch, a book, and a list of rooms. This year Pump Room Nine is on it.
+ Inspector Tate came, saw a light under a door, and wrote that everything was sound.
+[tate.shown] I opened the door for him. He took his hat off, and asked if there was a train due.
> talk vera hall.green | Vera is waving at you through the glass
vera: They are doing the rooms! All of them! There is a man here, with a torch, he bought a ticket from me, he counted the change with his LIPS!
vera: He says that every room under Hamilton Green is to be 'inspected as to its contents'. As to its contents! What are its contents? Do not tell me!
vera: If there is something in there that ought not to be, then they will take it out. They come with sacks. They did it at Cathedral, there was a man there who had grown mushrooms for eleven years.
vera: Papa has gone to the dentist. For once in his life! Go down there. Do something. Whatever it is, stand in front of it!
> hide sub.green tate size=30 | Mr Tate is going over the platform with his torch. Keep behind him
~tate: Platform. One. Sound. Lamps. Eleven. One flickers. Nearly sound.
~tate: There is a sandwich on this bench. Without mustard. I shall put it down as 'other'.
~tate: Who is there? Is there somebody? I ought to say that I am only here to measure.
~tate: That is a light. At the end. Under a door. There is no door on the drawing.
> talk tate pump | He has sat down on an upturned bucket, in front of the second door
tate: You may as well come out. I can see your shoes. I look at the bottom of things, you know. It is my work.
you: How long have you known that I was there?
tate: Since the third lamp. I did not know what to do about it. There is no column for it.
tate: That door is not on the drawing. If it is not on the drawing, I must either have it bricked up, or draw it. I have been sitting here trying to think which.
? tate.shown | (Open the door for him.)
tate: Good heavens.
tate: Good HEAVENS.
tate: Is that Hollis Street? That is Hollis Street! I have the drawing! I had it over my bed! I was nine! I wrote to them, to ask when it was going to be opened, and they sent me a pencil!
tate: The platform is a hair too low. No, it is not. No. I am sorry. It is I who am kneeling.
? tate.word | What would you like there to be behind it?
tate: Nobody has ever asked me that.
tate: When I was nine, I had a railway. It went round the leg of the table. And my father said, 'Lowell, that is not to scale.' And I put it away, and I became... well. I check whether things are to scale.
tate: I should like there to be a railway. I am not going to look. I will just sit here for a little, and suppose that there is.
> talk tate pump paper=report | See what he is writing in his book
tate: 'Dimensions: as drawn.' There. That is quite true. I have now drawn them.
tate: I have to come again in the spring. It is the rule. I could come before that, if somebody had a question. About the height of anything.
tate: That sandwich. Is it... ought it to be moved? It seemed to have been put there FOR someone.
> talk gus hall.green | Gus has come back from the dentist, running
gus: Hath he been? Hath he THEEN it?
you: He has been. He has written 'sound'.
gus: Thound!
gus: Give me a minute. It ith the needle. I came ath thoon ath Vera rang. I have got one tooth thtill in hith hand.
gus[tate.shown]: He took hith hat off? To Hollith Thtreet?
gus[tate.word]: He that there, and he did not look? Then he ith a better man than I am. I would have looked.
gus: Nobody hath taken it away. Fifty yearth, and thith time nobody hath taken it away.
)T",
R"T(
@mission walter | Something Yellow | hob sub.green | 0-24 | 80 |
= There is a woman who stands on a grating every first of the month and listens to a train. Hob thinks that it is the same train that the Colonel listens to.
+ Walter Ames had changed shifts with Gus on the last day. Nell has never blamed anybody for it. Gus had never asked her.
+[nell.told] I told Nell that it had been Gus's shift before she met him. She said that she had always known it, and had been wondering how he was.
> talk hob sub.green | Hob has stopped whistling
hob: I found out something, and I do not know what to do with it. I found it with the broom.
hob: Flowers. Yellow ones. They come down through the grating, up there in the roof of the tunnel, just past the end. Every month. One petal, two petals. I thought that it was a wedding.
hob: So I went up and looked. It is Fifth Avenue, at 31st. There is a lady. She puts them on the iron, and she stands there, in all the traffic, until the 4:10 has gone through. And then she says something, and goes.
hob: And the Colonel is down here, at the 4:10, and he takes his hat off. Every time! At the same minute! I have been in between the two of them for a year with a broom, and I never put it together!
> go c.fifth.31 | Go up to the grating at Fifth Avenue and 31st Street
~you: There is a warm wind out of it, and then the ground hums, a long way down.
you: Here it is, an iron grating, with grass in one corner. It is not over anything. That is, there is nothing on the map that it could be over.
> talk nell c.fifth.31 page=grating | Talk to the woman with the yellow flowers
nell: Would you mind standing a little to the left? You are on the stair.
you: On the stair?
nell: It would have come up just there. I have a map. A man left it on the number 4 bus, and I have never been able to give it back to him, because I did not want to.
nell: It is for my husband. He worked down there. They filled it in, and he was the last one, he went back for something, and it came down faster than they had thought. They could not... well. It was easier for everybody to say that there had never been a station.
nell: So I have not got a stone. I have got this. It is quite a good grating.
nell: The 4:10 goes by. He used to say that you could set your heart by it.
? nell.told | There was a man who had changed shifts with him.
nell: Gus Moravec.
nell: He changed because his little girl had the measles. I told Walter to say yes. It was I who said it. I said, 'Go on, Wal, the child has a fever.' I have been wanting to ask for fifty years if she got better.
? nell.wait | There is somebody whom I think you ought to meet.
nell: At my age one has generally met them.
nell: You have got glue on your thumb. And a bit of blue. That is Hollis blue. There was only ever the one lot of it.
nell: Who has got Hollis blue?
> calm gus sub.green with=nell | Bring the two of them together on the platform
! gus: No. No, I cannot. Tell her that I am not here. Tell her that I went out!
* She has been standing on top of you for fifty years, Gus. She only wants to know how the measles went.
gus: The measles?
nell: The little girl. Vera. Did she get better?
. The next train is in four minutes.
gus: That is long enough. I could be at Cathedral.
x You have hidden from her for long enough.
gus: I have not been HIDING. I have been BUILDING!
! nell: You never came to the house. All the others came. They brought a ham. I had nine hams, and I kept thinking, where is Gus?
* What did you think, when he did not come?
nell: I thought that he was ill. And then I thought, no. He thinks that I am angry. And I did not know where to write to, to say that I was not.
. It must have been a terrible week.
nell: It was mostly ham.
x He should have come.
gus: I got as far as the gate! I got as far as the gate, four times!
! gus: It was my shift! It ought to have been me! I have eaten his lunch every day for seven years, because I cannot say it to anybody else!
* His lunch? Without mustard?
nell: He could not abide it. He said... he said that it was like...
gus: ...like being shouted at by a sandwich.
nell: Yes. Oh, Gus. Yes.
. Nobody could have known.
gus: That is what they said at the inquiry. It does not help. I have tried it.
x You cannot change that now.
gus: No. I can only change the wallpaper.
nell: Wallpaper? What wallpaper?
> go pump paper=crew page=walter | Go down to Pump Nine, all three of you
you: He put on the lamps. She did not say anything. She went along the platform with one finger, not touching, a hand's breadth above it, and she knew every one of them.
nell: Tom. Skelly. There is Moore, bless him, asleep. That is you, you have made yourself taller.
nell: There is a place here. On the bench.
gus: I cannot do him. I have made him eleven times. I get the ears right, and the jacket. And then I look at him, and he is not anybody.
nell: Give him to me. Where are my glasses? You have made him serious. He was never serious. He laughed at the worst possible times. He laughed at our WEDDING.
nell: There. Up at that corner. And his eyes nearly shut.
gus: There you are, Wal.
gus: There you are.
> talk vera hall.green | Go up and speak to Vera
vera: There was a lady here. She asked me how I was. I said, one or two? She said, 'The measles, dear.' And then she kissed the glass.
vera: I have not asked anything for seven years. I have been so good.
vera: What has he GOT down there?
you: Come and see.
vera: I cannot leave my window.
vera: Oh, let them all go through. Let the whole lot of them go through for nothing. Which way?
)T",
R"T(
@mission flood | The Forty-First Lamp | gus hall.green | 0-24 | 130 | walter
= A main has burst under Fifth Avenue, and Pump Nine has stopped for the first time in eleven thousand hours. It takes forty minutes.
+ The water got to the second step. There are now twenty-two steps in the stairs of Hollis Street, and one of them has a line on it, and a date.
> talk gus hall.green | Gus is pulling on his boots in the ticket hall
gus: Nine has stopped!
you: What do you mean, stopped?
gus: I was at home. In bed! I sat up. I live four streets away and I sat up in bed, because it was QUIET!
gus: There is a main gone, on Fifth, and she could not take it all, and the bypass has shut, and it is coming in by the north door. If that room goes, then it is not only mine. It is the Green, and then Cathedral. They have stopped the trains.
gus: I need the big wrench. Mertz has it, on Eighth Avenue, I lent it to his father. Take the train from Orchard Row, they are still running south of Cathedral. Go! I shall hold the door!
~tate: This is Tate! I have just heard! What is the level? Never mind, do not measure it! DO something!
> reach shop.hardware slack=1.9 | Get the big wrench from Mertz & Son
~vera: Nobody has gone home! They are all standing in the hall, with umbrellas! They want to know if they can carry something!
you: 'Moravec's wrench?' said Mertz. 'My father always said that somebody would come for it running.'
> carry pump slack=2.4 thing=a_wrench_as_long_as_an_arm shape=case | Get the wrench to Pump Nine
~hob: Mind the third step! I am sweeping it the other way! I am sweeping the WATER!
~nell: I have got the lamps off. All of them. I have put Walter in my pocket.
> hand pump gus hand=valves | Open the bypass, with the water round your boots
~gus: Left! Your left! Mine is under water!
~tate: The second one! One quarter! It is on the drawing! I have DRAWN it!
gus: Come on, my girl. Come on, my old darling. Eleven thousand hours. You can have a rest on Sunday.
> hand pump gus hand=steady size=14 | Hold the pressure while she catches
~vera: Papa? PAPA! It is up to the second step!
~gus: Do not let go. Whatever she does. She will kick. She kicked me in '84.
gus: Tock.
gus: Tock. Tock. Tock. Do you hear that? Do you HEAR that?
> talk tate pump | Everybody is sitting on the stairs, wet to the knee
tate: I shall have to write a report.
tate: They will want to know how a pump which has been abandoned since 1970 came to be oiled, and by whom, and why eleven members of the public were standing in it with buckets. They will come and look. They will come on Monday.
vera: They will see the door.
tate: I am afraid so. I can say what I like. But I can only say it once.
gus: I had thought that I would be the last one who knew. I thought that I should just switch it off, one day, and go home. And now look at it. There are eight of us. I have run out of buckets.
nell: What do you want to do with it, Gus?
gus: I do not know. Ask the thumb. The thumb always has an idea.
? tunnel.open | Open it. One night. That is all that a station ever wanted.
gus: Open it?
gus: With people? Coming down the STAIR?
tate: One night in the year would not be a station. It would be... let me see... 'an inspection by the public'. There is a form for that! Nobody has ever used it!
? tunnel.secret | Brick up the outer door, and draw it wrong. Keep it for those who find it.
tate: Draw it... wrong? On purpose?
tate: I should have to press very lightly. I have never. I should like to. I should like to very much.
nell: That is how it always was, Gus. Those who knew, knew.
? tunnel.museum | Let everybody see it, with the names on it. All forty of them.
nell: With his name? In a big room? With people going by?
gus: They filled it in and said that there had never been one. Let them say it now. Let them say it with a CARD next to it.
> wait sub.green vera hours=0-4 | Wait on the platform with Vera for the trains to start again
~vera: I used to be so afraid that it was sad. Whatever it was. That it was a sad thing that he did.
~vera: He made the turnstiles out of Mama's hairpins. I have been looking for those hairpins for three YEARS.
~vera: I have told him that I shall come down for lunch. I have told him that I like mustard.
> talk gus pump | One lamp is still out. He has asked for you
gus: That one, by the stair. Number forty-one. The water got into it. I have a new bulb here. It is off a bicycle, Hob found it.
gus[tunnel.open]: And I have bought a cap. No, you may not see it. It is for the night. You will come down that stair like everybody else, and I shall say, 'Good evening. One, please.'
gus[tunnel.secret]: He has drawn it so beautifully wrong. According to him there is nothing here at all but a cupboard with a mop in it. He has drawn the mop.
gus[tunnel.museum]: Four men are coming, with blankets. And a lady with white gloves. I told her that she would not need them. She said that they were not for her, they were for it.
gus: Go on. You do it. Not so tight. A bulb is like anybody. Only until it stops moving.
you: Forty-one. And from the far end towards us, one after the other, they all came on.
gus: Now we wait. Take your hat off. There is one due.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
