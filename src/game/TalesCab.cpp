// TalesCab.cpp - Last Week on the Meter: seven days with a cab driver who has eight
// hundred thousand miles behind him and one week to go. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleCab(int& n) {
    static const char* const text[] = {
R"T(
@tale cab | Last Week on the Meter | cab | At the cab rank on Madison Avenue a driver sits in the back of his own cab, and asks people if they can drive.
@cast sol | Sol Winkler | cab driver, until Sunday | 78 | 0.98 0.84 0.40 | lean | Seventy-one. Forty-six years, eight hundred thousand miles, and not one of them further out than the airport. Has an opinion for each block. Cannot read the street signs any more, and thinks that nobody knows.
@cast dinah | Dinah | dispatcher, the garage on First Avenue | 67 | 0.80 0.74 0.95 | call | Has been a voice in the dark for thirty-three years. Has met Sol eleven times, and talked to him every night.
@cast manny | Manny Winkler | his nephew | 80 | 0.70 0.86 0.78 | phone | Thirty, two jobs, a tie for each. Wants his uncle to be safe and does not know how to say it, so he says 'be reasonable'.
@cast step | Leonard Stepnik | sells hammers | 82 | 0.86 0.76 0.64 | shelf | Fifty-odd, quiet, honest to the cent. Has gone round by another street for thirty years whenever he sees a yellow cab.
@cast faye | Faye Stepnik | expecting | 69 | 0.96 0.72 0.76 | sit | Has a list, a bag that is packed, and a husband who is on an oil rig. Has been told that there is no hurry.
@cast ozzie | Ozzie | drives nights | 84 | 0.66 0.80 0.60 | cup | Learnt to drive from Sol. Can sleep for the length of a red light, and wake up on green.
@later sol cab.radio | Sits next to Dinah at the garage now, with a second microphone. They have been told to keep the channel clear for work.
@later sol cab.school | Teaches new drivers on Tuesdays, from the back seat. None of them has been let out of first gear yet.
@later sol cab.road | Has sent eleven postcards. On every one of them there is written what the taxis are like.
@page sol | Eight hundred thousand miles | That is to the moon and back, and out again as far as one can see it from here. He did all of it between two rivers. He has never been to see where the bridges go.
@page eyes | The signs | He knows every street by its bumps, and the avenues by their lights. It is only the letters that have gone. He asks each passenger, 'What does that say?' and pretends that it is conversation.
@page box | The shoe box | Forty-six years of things that people have left on the back seat, and never asked for. There is a list. He would like it to be empty by Sunday.
@page fare | Two thirty-five | One man got out at a red light, thirty years ago this spring, and ran. He owed two dollars and thirty-five cents. Sol is not angry. He would only like to know what it was.
@page badge | The number 4471 | A cab's badge is worth more than the cab, the garage and the man. Sol's father bought it for ten dollars. Whoever has it can work until he drops, and most of them have.
@paper list ledger cab | LEFT IN THE CAB, NOT ASKED FOR | A key. 1981. Tall man, no luggage. / One ballet shoe, child's. 1996. / A jar of buttons. She said that it was her mother. / A letter with no stamp on it. 2003. / $2.35 (owing). | And one tooth, but that is mine
@paper letter letter cab | Dear Edwin | I am sorry about the piano. / I should have said so at the time, but there were people there. / If you still go to the same place on Fridays then so do I. / R. | It has been in the cab for nineteen years
@paper card photo cab | Postcard | A lake, with a mountain in it. On the back: 'To the driver who did not ask me why I was crying. You went the long way round, and did not charge me for it. It is better here. I have a dog.' | It has been stuck under the lid since 1999
@msg dinah monday | He says that you brake like a gentleman. He has never said that about anybody. He said that Ozzie brakes like a fridge. D.
@msg sol things | The button lady rang the garage!! She has sewn one on. She says that her coat is closed for the first time since 1998. Sol
@msg faye thursday | Six pounds eleven. She has got Papa's frown. We were going to call her Leonora but he says no, so it is Marigold. Because of the cab. F.
@msg manny friday | I drove him home. He corrected me eleven times. It was the nicest evening that I have had in years. Manny W.
@msg sol cab.road | This place has got a street that goes round in a circle and comes back. Who is that FOR? S.
@msg dinah cab.radio | They have asked us to stop laughing on the channel. We are going to be very good about it. D.
@msg ozzie cab.school | He had me back in for a refresher. I have been driving for nineteen years. I failed. Oz
@trace monday | poster | c.rank | 0-24 | Pinned up at the rank: LAST WEEK. S. WINKLER, 4471. IF YOU HAVE EVER LEFT ANYTHING, ASK NOW.
@trace cab.radio | sol | c.garage | 9-23 | Car nine, you want to go left at the bakery. No, not that bakery. The one that smells of cloves. | They have a map now, on a little screen. It does not know about the fish market on a Friday. I know about the fish market on a Friday.
@trace cab.school | sol | c.rank | 9-17 | Get in, get in. Not there. That is where I sit. | First lesson. Somebody gets in and says nothing. What do you do? Wrong. You say nothing too, only you do it kindly.
@trace cab.road | board | c.rank | 0-24 | Eleven postcards on a board, under the roof of the rank. The newest one says: SAW THE SEA FROM THE OTHER SIDE. IT IS THE SAME ONE.
@trace sunday | step | shop.hardware | 9-18 | Two dollars and thirty-five cents. I have put a jar by the till. It says 'for running away'. You would be surprised who pays in. | He comes in for a screw every now and then. One. He never needs it. We talk.
@end cab.radio | Two Voices | From midnight until six there are two of them now on the channel of the First Avenue garage. One says where to go, and one says what it used to be. Drivers have been known to take the long way round, so as to hear the end.
@end cab.school | Kindly Say Nothing | They have given him the yard behind the garage and six young people with licences. By the end of the first month one of them was allowed to touch the horn. She only had to do it once. It was the right moment.
@end cab.road | The Other Side of the Bridge | On Monday morning he paid somebody else to drive him over the Kings Bridge, and he did not look back until the middle. Then he did. 'Well,' he said to the driver, 'look at that. It is an island.'
)T",
R"T(
@mission monday | Monday: What Does That Say? | sol c.rank | 0-24 | 60 |
= Sol Winkler has a cab, a week, and nobody to drive it for him.
+ Sol cannot read the street signs any more. He has driven by smell and bumps since the spring.
+[sol.eyes] I read all of the signs out to him as if I were only making conversation. He knew quite well why.
> talk sol c.rank | Talk to the driver in the back of his own cab
sol: You! Have you got a licence?
you: Yes.
sol: Have you got manners?
you: I think so.
sol: One out of two would have done. Get in. Not there! That is my place. In front. Behind the wheel. That is the round one.
you: This is your cab.
sol: Forty-six years. Four-four-seven-one. And in all of that time I have never once sat in the back, and I said to myself, Sol, it is your last week. You ought to know what they see.
sol: It is the back of a neck! That is all that there is! Forty-six years, people have been looking at my neck!
sol: So. You drive, I sit. I do not want a bandit. I had Ozzie. He brakes like a refrigerator that somebody has pushed downstairs. Show me.
> cab sol from=c.rank c.fifth.31 | Take a cab or a car, pick Sol up at the rank, and drive him up to 31st Street like something made of glass
~sol: Left at the lights. Not yet. You feel that bump? That is 22nd Street. Now it is 23rd, that is two bumps, there was a water main.
~sol: See that window? I had a man propose, up there. I mean he was down here, and she was up there. He did it with the horn. I showed him how. Two short, one long.
~sol: What does that sign say? The blue one. I am only asking, to make conversation.
~sol: Do not chase it. The light. A light is like a cat. If you run after it, it goes red.
~sol: My father had this cab. Not this one, the number. He said, 'Solly, it is a hard life, but you are always sitting down.'
sol: Stop here. That was... do you know that I had my eyes shut? From 27th Street. I have not had my eyes shut in this town since 1978.
> talk sol c.fifth.31 page=sol | Sol gets out to look at the front of his cab
sol: Eight hundred thousand miles. I have worked it out. That is there and back again. To the moon! And do you know the furthest that I ever got? The airport.
sol: You would think that one would see something. But one sees the car in front. I saw a great many cars in front.
sol: What does it say, up there? Over the door? I am only asking for the conversation.
? sol.eyes | It says 'Fifth Avenue'. And that one says 'No Standing'. And there is a hat in that window for nine dollars.
sol: Nine dollars! For that!
sol: You did that very nicely. You read it all out as if you were just a person who reads things out.
sol: It is only the letters. I see the street, I see the lights, I would see a child from three blocks. It is only that everything that is written has gone soft, like soap.
? sol.ask | Can you not read it, Sol?
sol: What do you mean, can I not... it is a dirty sign!
sol: It is not a dirty sign.
sol: It is only the letters. Since the spring. You need not tell the garage. I have got the whole town in the seat of my trousers. I only drive where I know the bumps.
sol: And so it is Sunday. I said to them, on Sunday I hand it in. Before I have to have a reason.
~dinah: Four-four-seven-one, come in. Sol? Have you found some poor soul?
> call dinah page=eyes | Somebody is on the cab's telephone
dinah: Is that the driver? This is Dinah, at the garage. I am the voice. How is he?
you: He had his eyes shut from 27th Street.
dinah: Oh.
dinah: Then you are good. I want you to do something for me. He is going to say that it is only a week, and that it is only a job. Do not believe a word. You just keep turning up. I would do it myself. But I have got forty cars, and I am stuck to a wall by a wire.
)T",
R"T(
@mission things | Tuesday: The Shoe Box | sol c.rank | 0-24 | 60 |
= In the boot of the cab there is a shoe box, with everything in it that people have ever left on the back seat, and never come back for.
+ The key, the shoe, the buttons and the letter have all gone home. It had been nineteen years for the letter.
+[letter.read] We read the letter, so as to know where it belonged. Sol said that it was like looking into somebody's window, and that one ought at least to wave.
> talk sol c.rank paper=list page=box | See what Sol has got on his knees
sol: You know what this is? This is my conscience. It is a size nine.
sol: A decent man hands it in. At the terminal, to that Roz. And I do. Umbrellas, hats, a cello. But some things, I thought, they will come back for that. They will stand at the rank one day and say, 'Did you by any chance...' And I wanted to be able to say, 'I did.'
sol: They never came. And I have written it all down, but I cannot read my writing. It has gone soft.
you: 'One ballet shoe, child's, 1996.'
sol: She was so high! She had been so good, she told me, that they had let her keep the other pair on. She fell asleep. And I carried her in, up to the door, and there was the shoe, in the crack of the seat, when I got home.
sol: You have legs, and you have eyes. I know roughly where they went. I never forget where. It is only who.
~sol: And do not just push it at them! Say good evening!
> round blind page=box paper=letter | Take the things in the shoe box home
& hotel.desk | ask about a key | A key, from 1981. He was tall, no luggage, and he got out where they carry the luggage for you
you: Room 412, Hotel Grayling. 'We have been wondering about that one,' said the clerk. He opened a book. 'Mr Smith. Not his name. He came back every year and asked for the room, and we had to say that we had lost the key.'
& stage.dressing | ask about a ballet shoe | One small shoe. She was going to the back door of a theatre
you: There is a woman in here, sewing. She looked at it, and then she put her own foot beside it. It was four sizes too small. 'That was my first night,' she said. 'I was a mushroom.'
& wash.sun | ask about a jar of buttons | A jar of buttons, that was somebody's mother. She smelt of soap, and wanted 30th Street
you: 'I had her in my lap,' says the woman between the machines, 'and I put her down for just one second, to pay.' There is one off every coat that she ever mended. She has poured them out on a drier, and is telling me who they all were.
> choose wash.sun | There is still the letter with no stamp
you: 'E. Lowe, Esq.' No street. It has been stuck down for nineteen years, and it is coming open by itself.
? letter.read | (Read it, to see where he lives.)
you: 'If you still go to the same place on Fridays, then so do I.' That is all. What place? There is a brown ring on the envelope, off a glass. It says 'The Brass Lantern' round the edge.
? letter.shut | (Do not read it. Look at the outside.)
you: It is stuck down, and it can stay so. But somebody put a glass down on it, once, while they were thinking. There is a brown ring on it, and round the ring it says 'The Brass Lantern'.
> go bar.brass | Ask at the Brass Lantern for a man called Edwin Lowe
you: 'Ed Lowe? Every Friday,' says the bar. 'He sits there. And at the other end, there, every Friday, there sits a man called Ray. They have never said a word. Nineteen years. I thought that it was a bet.'
you: I have put it down on the bar, exactly in the middle. They both looked at it.
> talk sol c.rank paper=card | Bring Sol the empty box
sol: Empty?
you: There are two men at the Brass Lantern who are talking about a piano.
sol: Ray! That was his name! He cried from 14th Street onwards, he said that it was hay fever. In January!
sol: You see, I could have done this at any time. It is not far. None of it was far. I drove by all of those doors every day for thirty years, and I thought, one of these days. That is what Sunday is for, is it not? So that there are some days.
sol: There is just the one left. Down at the bottom. No, that is my tooth. Under the tooth. That bit of paper. Two dollars, thirty-five. I will tell you about that tomorrow.
)T",
R"T(
@mission fare | Wednesday: Two Thirty-Five | sol c.rank | 0-24 | 70 |
= Thirty years ago a man jumped out of the cab at a red light and ran away without paying. Sol would like to ask him why.
+ He is called Leonard Stepnik, and he ran because his wife was having a baby, and he had just worked out that he could do it faster on foot.
+[fare.paid] Sol took the money. He said that one ought never to take away a man's chance to pay.
+[fare.free] Sol tore up the slip. He kept both of the halves.
> talk sol c.rank page=fare | Hear about the one who ran
sol: It was in the spring. Raining. He gets in at Harlan Terminal, a young fellow, brown suit, and he says, 'Harbor Hill Hospital. Quickly.' So I go quickly. And at the corner of First there is a truck across the road, and it is red. I turn round to say something nice. And the door is open. And he is gone. Running! In those shoes!
sol: Two thirty-five. I am not saying that it is the money. I bought a sandwich with less. But I went on up there. To the hospital. I thought, he will have fallen, or something. I waited for an hour with the flag down. I have thought of that man for thirty years. What was it? Did he get there? I never found out how it ENDS.
you: Is there anything else that you remember?
sol: I remember all of it! He had sawdust in his turn-ups. He had a tie with little anchors on it, that was new. And he left this on the seat. It is a ticket, for shoes. I never could read it. Even then it was a terrible hand.
~dinah: Is he telling you about the runner? He tells me every spring. I looked in the papers, in case it was a robbery. It was only a wet Thursday.
> round blind | Find the man who ran
& ward.desk | ask about a Thursday thirty years ago | He had been going to the hospital, in a new tie
you: They have kept all the books. That Thursday: two broken legs, a swallowed spoon, and one birth, a girl, at ten past four. The mother's name was Stepnik. 'The father came in soaked,' somebody has written, 'and fell over the cat.'
& church.notices | ask for the name of Stepnik | A new baby. Somebody will have written it down, with a pen, over a stone basin
you: 'Faye Stepnik.' And her father: 'Leonard, assistant in a hardware shop.' And there is a dollar bill pinned to the page, with 'for the driver' on it. 'We never knew what it was for,' said the verger.
> talk step shop.hardware | Find Leonard Stepnik, among the hammers
step: Three-quarter or five-eighths?
you: Leonard Stepnik? It is about a cab.
step: Oh, no.
step: I always knew. Whenever that bell goes, over the door, I think, that is him. Would you mind if I sat down? On the nails?
step: I had it in my hand. The money! I had it in my hand, and I ran, and when I got there it was still in my hand, and it was all wet. And I went back. That same night, I went back to the corner. And I thought, he will be there. Is that not silly? As if he would have waited.
you: He did. For an hour. At the front door.
step: He waited?
step: I went in by the kitchens.
> cab step c.rank from=c.madison.13 | Leonard would like to go and see him. By cab, he says. It has to be by cab
~step: I have not been in one since. I thought, they will all know. They talk to each other on the wireless.
~step: She is having one of her own now. Faye. Any day. I have been told not to hover. I am not hovering. I am only always there.
~step: I have still got the tie.
~step: Go slower. No, go faster. What does one SAY?
> talk sol c.rank | Leonard is standing in front of the cab with his hand held out
step: Two dollars. And thirty-five cents. I think that you had your flag down for longer than that.
sol: What was it?
step: I beg your pardon?
sol: What WAS it? Boy or girl?
step: It was a girl.
sol: A girl! Thirty years! I had it down as a boy! Dinah! DINAH! It was a GIRL!
~dinah: I heard! They all heard! They are cheering, on the channel!
? fare.paid | You ought to take his money, Sol. He has been carrying it for thirty years.
sol: He is right. Give it here. Two... thirty-five. No tip?
step: It was a very jerky ride.
sol: It was a very jerky ride! Ha! He is right! It was the clutch!
? fare.free | I think that the meter stopped a long time ago.
sol: Paid. Paid in full. Put your money away, you will want it for the next one. Do you know what they cost, these days? They want shoes from the very first day.
step: Then I would like to buy you a coffee. I would like to sit down with you somewhere, and be... I would like to not be running.
sol: That slip was the last thing in the box.
sol: It is only Wednesday.
)T",
R"T(
@mission thursday | Thursday: No Hurry | dinah c.garage | 0-24 | 90 |
= It is raining, the radio is jammed, and somebody at Stepnik's has a bag that is packed.
+ She was born at ten past four, on a wet Thursday, at Harbor Hill Hospital. It runs in the family.
> talk dinah c.garage | Dinah has come out to the kerb, with the wire still on
dinah: So you are what you look like. I had thought of you with a hat.
dinah: I have come out. I never come out. Look, that is as far as it goes, the wire. There is something, and I did not want to say it on the channel, because he would hear it, and he would try to drive.
dinah: Leonard's girl has rung. Faye. She is at home, on Tenth Avenue, at 17th Street, and it has started. She says that there is no hurry. I have been doing this for thirty-three years, and nobody has ever said 'there is no hurry' in that voice when there was no hurry.
dinah: Every car that I have is stuck on the bridge. There is nobody on the west side. There is only you, and you are not even mine.
dinah: And there is an old man at the rank who has heard me put my shoes on. Go! Before he finds his keys!
> cab faye from=c.west.17 corner.first slack=1.9 | Take Faye from Tenth Avenue to the hospital, at First Avenue and 24th Street. Quickly, but it has to be smooth
~faye: There is no hurry. They said, first ones take their time. OH. That one did not take its time.
~sol: Car? Who has the car? Is that my driver? Take 19th! 19th is empty! They dug up 21st on Monday! You will feel it by the smell of tar!
~faye: Talk to me about something. Not that. Something with no babies in it.
~sol: Miss? This is Sol, I am the voice of experience. You look at the roofs! They are never in a hurry, roofs! There is one on Madison that has got a horse on it!
~faye: There IS a horse! There is a HORSE on it!
~sol: And you there in the front. Do not chase the light. It will come. You are doing it very nicely.
faye: Where is my bag? Oh, never mind the bag! Where is Papa?
> reach ward.desk slack=2.2 | Run in and tell them that she is outside
you: 'Name?' Stepnik. The nurse looked up. She is as old as the building. 'Not again,' she said. 'Is he going to fall over the cat?'
> watch ward.desk step with=manny | Wait with Leonard. Somebody is always coming through one door or another
~step: Is that the doctor? No. That is a man with a plant.
~step: That one had a smile on. Did you see? No. He is a visitor.
~step: There is a young man over there, in a tie. He is looking at US. He has walked past three times.
~step: Is it this door that they come out of? What if it is the other one?
> talk manny ward.desk | The young man in the tie would like a word
manny: You are the one who is driving him around. I am Manny. Emanuel. He will have told you that I am a vulture.
you: He has not said anything about you.
manny: No. He would not have.
manny: I am his nephew. I have got two jobs, and I cannot be everywhere. I have found somebody who wants the badge. Four-four-seven-one. It is a great deal of money. He could have a room with a view, and somebody to look in. I have the paper here. He only needs to sign it, and he will not talk to me, because I said 'be reasonable'.
? manny.eyes | You know about his eyes.
manny: I have known since my birthday. He gave me a card. It said 'With Sympathy'. He was so pleased with it, he had chosen it for the flowers.
manny: I did not say anything. How do you say that? I keep on starting with the money, because I know how the money goes.
? manny.why | Why do you not just ask him what he wants?
manny: Because he will say that he wants to drive. And I shall have to be the one who says no.
manny: He taught me. I sat on his knee, and I held the wheel, on Sundays, on the pier. I could not see over it. He told me what was coming.
> talk step ward.desk | Leonard is coming through the wrong door, backwards
step: She has got... she has... there are FINGERS on her!
step: Ten past four! Ten past FOUR! I looked at the clock, and I looked at the nurse, and she said, 'Do not even start.'
step: I was here. I was on the right side of the door. I was not wet, I was not late, I did not fall over anything. I only held her hand. That is all that there is to it. I missed that, the last time.
~sol: WELL? What WAS it?
you: It is a girl, Sol.
~sol: A GIRL! Dinah! Tell the bridge!
)T",
R"T(
@mission friday | Friday: Be Reasonable | sol c.rank | 0-24 | 80 |
= There is a man with a tow truck, and a paper with Sol's name on it, that Sol has not signed.
+ A man in a hurry had bought the badge from somebody who did not own it. There was a chase in it, and then some coffee.
+ Manny took off his tie. He has not put it on again since, not either of them.
> talk sol c.rank page=badge | Sol is sitting in front, with both hands on the wheel
sol: I had a call. Not from him. From the man who is buying it. 'We are looking forward to taking possession.' Of what? I never signed!
sol: That boy. I held him on my knee. I taught him what an amber light is. And he goes and he sells my father's number to a man who says 'possession'.
sol: They are coming for the cab. Today! It is mine until Sunday! I have got a lady at six who I have been taking to the cemetery every Friday since 1990. She does not even talk. She just likes the way that I go.
sol: Take it. Get in and take it somewhere. Round and round. They cannot take what is moving!
> escape manny drive c.rank | They have found you. Get away from them, in a car
~sol: That is a tow truck! I know that engine! That is a '94 with a bad belt!
~dinah: Left, my dear, and then left again, and then you will never guess. Left.
~sol: They cannot corner! They have got all the weight behind! Like my brother-in-law!
~dinah: He has stopped to ask the way. That is the end of him, then. Nobody ever comes back from that.
you: They have given it up. There is somebody standing at the corner in a tie, waving with both arms.
> calm sol c.rank with=manny | Manny has come to the rank, on foot, and out of breath
! sol: You sold my father's number! To a TOW TRUCK!
* Did you sign anything, Manny?
manny: No! I ASKED a man what it was worth! That is all! I asked him, and he sent a truck!
sol: He never signed?
. It is only a number, Sol.
sol: It is only a NUMBER? So is your birthday!
x He did it behind your back.
manny: I did it in FRONT of his back! He would not turn ROUND!
! manny: Be reasonable, Uncle Sol! You cannot go on driving! You KNOW that you cannot go on driving!
* You have already stopped him once today, Manny. Tell him what you told me at the hospital.
manny: You gave me a card. For my birthday. It said 'With Sympathy'.
sol: It had flowers on it.
manny: It had lilies on it, Uncle Sol.
. He knows that. It is his last week.
manny: He has been having his last week since MARCH!
x It is not safe, and everybody knows it.
sol: Who is everybody? Who? Is it on the RADIO?
! sol: So what? You want to put me in a room? With a view? I have HAD a view! I have had it for forty-six years, and it MOVED!
* What did you want to give him, Manny? Not the room.
manny: I wanted somebody to be there. When you come home. I ring up at night, and it rings and rings, and I count.
sol: I do not pick it up because it says something on the little window. And I cannot read who it is.
. The room might be quite nice.
sol: It has got a carpet. I went by. I do not trust a floor that you cannot hear.
x He is only thinking of the money.
manny: I am thinking of the money because somebody HAS to!
! manny: I held that wheel. On your knee. On the pier. You told me what was coming, because I could not see over it. I thought that perhaps I could... that I could be the one who...
* (Say nothing, kindly.)
sol: Get in.
manny: What?
sol: In front. The round thing. I shall sit here. You tell me what the signs say. And take off that tie, it makes you brake.
. You could take turns.
sol: Turns! He drives like a letter being posted!
x He is not a child any more, Sol.
manny: No. That is what I am trying to SAY.
> talk dinah c.garage | Dinah would like to know how it ended
dinah: He had his thumb on the button. All of it. The whole channel heard it, from the lilies onwards. There were eleven cabs that had pulled over.
dinah: Ozzie cried. He says that it was the wipers.
dinah: I will tell you something, off the air. I have had that man in my ear for thirty-three years. I know when he has a cold before he does. And on Monday it is going to be a click. Just a click. And then somebody called Kevin.
? dinah.tell | Have you told him that?
dinah: On the channel? With forty people? I have told him to turn left. I thought that he might work it out.
? dinah.meet | How often have you met?
dinah: Eleven times. Once was at a funeral. He had shaved. I did not know who he was until he said 'excuse me'.
)T",
R"T(
@mission saturday | Saturday: The Slip | ozzie bar.brass | 0-24 | 80 |
= The night drivers want to give Sol a party. He is not to know. He knows about everything that moves between the two rivers.
+ Nobody has ever beaten Sol at darts in the Slip Tavern. That night we found out how he did it. He cannot see the board at all.
> talk ozzie bar.brass purse=25 | Talk to a man with a coffee who may be asleep
ozzie: I am not asleep. I am on a red.
ozzie: Green. Right. We are doing something for Sol, tonight, in the Slip, on Pier 19. All of them. The day shift, the night shift, two buses. We have got a cake that is a cab. It is only, he cannot know.
ozzie: And he knows! He knows if somebody changes a tyre! So you will have to keep him moving. Take him around. He likes the places where something happened. And you want to be at the pier at nine.
ozzie: Here is twenty-five from the hat. Get him flowers. No, not flowers. What do you get for a man who has everything in a shoe box?
> buy shop=17 item=6 thing=a_pair_of_reading_glasses drugs.grand | Buy a pair of glasses, as strong as they have them
~dinah: Glasses! I have been thinking that for a YEAR. I thought that he would throw them at me.
> cab sol from=c.rank deck slack=0 | Drive Sol round to the Vandermeer Building. He has never been up
~sol: You are taking me somewhere. You have got a taking-me-somewhere neck.
~sol: On the left, that is where the lady had the parrot. On the right, that was the Orpheum. I took a man there every night for a month. He was in love with the usherette. He never saw the film once.
~sol: This is where I ran out of gas in '88, with a judge. He pushed. He said that it was the most use he had been all week.
> go deck | Take him up to the observatory
sol: So this is what it looks like. From here.
sol: It is all little yellow ones. Look at them. They look as if they know where they are going.
you: I have something for you. They are not very pretty.
sol: What is this? I am not wearing... where did... oh.
sol: 'Telescope. Ten cents.'
sol: It SAYS that! It says that, there, on the thing! And that says 'Mind your head'! And down there, that is a K! Is that the K, on the Kilbride? That is a K!
sol: There are edges on things. I had forgotten that there were edges.
sol: I still could not drive. No, do not say it. It is only for near. I know the difference. But I could read a menu. I could read who is RINGING.
> cab sol from=c.rank corner.first | Back to the car, and down to the river side of 24th Street. It is nearly nine
~sol: Fifth Avenue! It says so! Twenty-third! It says so TWICE!
~sol: Hat Sale. Watch Repairs. Fresh Eels. Who reads all this? You people have to look at this all the TIME?
~sol: Where are all the cabs? It is a Saturday. There is not one cab in the whole... What have you done?
> play pier.darts sol game=darts | They have hidden the cake. Play darts on Pier 19 until everybody is there
~ozzie: He is here! Everybody get down! That is Sol, I know that cough!
~sol: You think that I do not see forty people behind a bar? I have GLASSES!
> talk sol pier.bar | Sol has got icing on his chin
sol: They made a cab. Out of cake. It has got a DENT in it! It is in the right PLACE!
sol: Do you know how I do it, the darts? I have never told a soul. I cannot see the board. I have not seen it since I was sixty. I listen. There is a beam, up there, and it creaks when the tide turns, and I throw it just under the creak.
sol: All of them have made a speech. Ozzie said, 'He taught me how to stop.' And he sat down again. That is the best thing that anybody has ever said.
sol: She did not come. Dinah. She sent her love over the air. She said, somebody has got to be on.
sol: It is ten to midnight. In ten minutes it is Sunday.
)T",
R"T(
@mission sunday | Sunday: Off Duty | sol c.rank | 0-24 | 140 | saturday
= There is one more fare in the week. It is the driver.
+ At midnight he turned the light on the roof off by himself. He had wondered for forty-six years what it would sound like. It goes 'tock'.
> talk sol c.rank | Sol has washed the cab
sol: I have done the ashtrays. There has not been an ashtray in use since the war with the smokers. I did them all the same.
sol: Manny is coming at noon with a paper. A different one. It only says what I say. He has left a hole in the middle, so that I can put it in. He is a good boy, he has got my sister's ears.
sol: I have got one more ride on this thing. I have worked it out. The meter is going to go round. All the nines. It has done it seven times. I would like to be sitting in it when it does.
sol: You drive. I will tell you when to stop. I do not know where yet. I have never NOT known where, it is very interesting.
> cab sol from=c.rank ferry | Drive Sol down to the river, gently, for the last time
~sol: Here is where my father let me take the wheel. It was a cobble then. You could feel every one in your teeth.
~sol: Here is where I met my wife. She got in, and she said, 'Follow that cab,' and there was not one. She had just always wanted to say it.
~sol: Here is where I let her out. Harbor Hill. Eleven years ago. I put the flag down, and I took her there, and I put the flag down again and I went to work. What else would I do? They were all standing there with their arms up.
~sol: Nine, nine, nine, nine... look at it. LOOK at it! Nought, nought, nought, nought, nought.
~sol: Well. That is that. It starts again. Is that not decent of it?
sol: Stop here. This is it. I did not know that, but this is it.
> talk sol ferry | He is looking over at the other side
sol: You see that? Over there? I have looked at that for forty-six years. I have taken people to the bridge, and they get out, and they walk, or they get the bus. Out-of-town, it is double, nobody wants to pay for it. I have never been.
sol: They all ask me what I am going to do. Dinah says that there is a second chair. Ozzie says, 'Teach them to stop.' And there is a bus that goes over that bridge at noon, and it does not say where it is going, it only says 'And Points Beyond'. I read that. With my own eyes!
sol: You have been looking at the road, and I have been looking at your neck. It is a good neck, it does not pretend. Where to?
? cab.radio | To the garage. There is a voice there that will be a click on Monday.
sol: Dinah?
sol: She said that? She said, a click?
sol: Thirty-three years, she has told me to turn left. I am an idiot. I thought that it was directions.
? cab.school | To the rank. There are people there who need to learn how to stop.
sol: How to stop, and how to wait. And how to say nothing, kindly. They do not know it! They think that it is about driving!
sol: I shall sit in the back. I know what they look at now. I will teach them about their necks.
? cab.road | Over the bridge. And points beyond.
sol: Just like that? With what I have got on?
sol: I had always thought that somebody would have to TAKE me. But I can read now. If you can read, you can go anywhere, it is written on the front.
> cab sol from=corner.first c.garage | To the garage, first of all. The badge has got to be handed in
~sol: Do you know how many people I have had in that seat? I worked it out. It is the whole town, once round, and then most of them again.
~sol: And not one of them ever knew that it was the best seat in the house. In front. With the whole street coming at you like that, and somebody behind you who has to get somewhere.
> talk dinah c.garage | Dinah is standing at the kerb. She has taken the wire off
dinah: So you have a neck.
sol: So have you.
dinah: Twelve times, then.
sol[cab.radio]: I hear that there is a chair.
dinah[cab.radio]: It wobbles.
sol[cab.radio]: Turn left, Dinah.
dinah[cab.radio]: What?
sol[cab.radio]: I am standing on your left.
sol[cab.school]: I am going to need the yard. On Tuesdays. And six cones. And a bell. They have to learn to know a bell when it is a bicycle.
dinah[cab.school]: I shall have to hear all of it, through the window. All day.
sol[cab.school]: That was the idea.
sol[cab.road]: I shall write. I have got glasses.
dinah[cab.road]: You had better RING. I do not know what you look like in writing.
manny: Here is the paper. There is the hole. You write in what you want done with it, Uncle Sol. The number.
sol: 'Four-four-seven-one. To whoever drives nicely.' And then the name. How do you spell that? Your name, I mean. No, not yours, Manny. Theirs.
you: Mine?
sol: Only the number, not the cab. The cab is going to sleep. But somebody has to have it. In case you should ever be somewhere, and see a person with their arm up.
> wait c.garage sol hours=0-3 | Stay with Sol until midnight. He wants to turn off the light himself
~sol: There it goes, somebody else's. And there. They look nice, from the pavement.
~dinah: All cars. This is a message for all cars. Four-four-seven-one is off duty.
~ozzie: Two short, one long. EVERYBODY. NOW!
you: It came from all over the town. From Tenth Avenue, and the bridge, and right up by the park. Two short, one long. A window went up, and somebody shouted, 'Who is getting MARRIED?'
sol: Tock.
sol: So that is what it sounds like.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
