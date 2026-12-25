// TalesHouse.cpp - Number 44: eight flats, one boiler, one front door, and somebody
// who would like all of them to go away. See TalesScript.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleHouse(int& n) {
    static const char* const text[] = {
R"T(
@tale house | Number Forty-Four | house | On Harrow Row, in 19th Street, a woman stands on the steps of a house in her coat and hat. She has been wearing them indoors since Tuesday.
@cast yola | Yolanda Brandt | Flat 2, chair of the tenants | 43 | 0.95 0.72 0.55 | arms folded | Sixty-four. Forty years behind the counter of a school lunch room. Can stop a riot with a ladle, and has. Knows what every person in the house had for supper, and whether it was enough.
@cast teo | Teodor Lisko | Flat 1, tunes pianos | 46 | 0.70 0.80 0.90 | pockets | Listens to things. Pianos, pipes, people on the stairs. Says very little, and always in the right key.
@cast vane | Ottoline Vane | Flat 8, at the top | 45 | 0.88 0.78 0.94 | window | Ninety-one. Danced, once, in a place with a chandelier. Has not come down for eleven years, because she has everything up there except visitors.
@cast bo | Bo Tarrant | Flat 5, moves furniture | 48 | 0.76 0.88 0.62 | stretch | As wide as the stairs. Is afraid of moths, and of being any trouble.
@cast pell | Mr Pell | agent for Harrow Row Improvements | 50 | 0.74 0.74 0.72 | paper | Has a form for it. Has a form for asking for the form. Once lost a button, and reported it to himself.
@cast crewe | Bettina Crewe | of Harrow Row Improvements | 47 | 0.86 0.80 0.80 | on hips | Owns nine houses and lives in an hotel. Has never been seen to sit down in a room that belongs to her.
@cast slate | Man with a door | does not say | 52 | 0.70 0.66 0.62 | wait | There is no law against having a door. He says so himself, and quite often.
@cast buyer | The buyer | builds upwards | 54 | 0.70 0.76 0.88 | cup | Has a model of everything he owns, and dusts it himself.
@later yola house.stay | Still has her hat by the door, in case. The heating has been on since October. She says that it is almost rude.
@later yola house.ours | Is secretary, treasurer, and the person who says no. She has had cards printed.
@later yola house.gone | Has two rooms on Tenth Avenue with a boiler that nobody ever thinks about. On Sundays seven people come to supper, by bus.
@later crewe crewe.known | Has kept the key of Flat 3 all her life. It does not open anything now.
@page cold | Improvements | In March the heat went off, in April the lift, and on Tuesday somebody improved the front door: he took it away. Each time there was a letter to say that the works are for the tenants' own comfort.
@page boiler | The Duchess | The boiler of Number 44 is from 1911. It is not broken. Somebody has shut two valves and hung a card on them that says 'Awaiting part'. The part is a hand.
@page deed | Harrow Row Improvements | A company that belongs to a company, that belongs to a box at the Post Office. The box belongs to Bettina Crewe, who has also got a birth certificate, and it says: 44 Harrow Row, Flat 3.
@page plan | Forty-four storeys | There is a buyer for the ground. He wants the house empty by the end of the month. Nobody has asked him what he means to do about Miss Vane, because nobody has told him that there is one.
@page flat | Flat 3 | It was the winter of 1953. The landlord had shut off the heat, to get them out. Her father went down to the cellar every night to see if he could mend it. He caught his death there. She was nine.
@paper notice letter house | TO ALL OCCUPIERS OF NO. 44 | We are pleased to announce Improvements. / The heat, the lift and the front door are being improved, and will be absent for the time being. / Should you find this inconvenient, a payment can be made to help you to live somewhere else. | Harrow Row Improvements. Do not reply.
@paper sign ledger house | WE, THE UNDERSIGNED | 1. Y. Brandt. Cold. / 2. T. Lisko. Cold, in B flat. / 3. (nobody has lived in 3) / 4. The Amadi family, all six. / 5. Bo Tarrant. Sorry to be a bother. / 6. J. Kemp, nights. / 7. Two students and a snake. / 8. O. Vane. My dear, it is GLACIAL. | Eight flats, one house.
@paper birth ledger house | REGISTER OF BIRTHS | Crewe, Bettina Rose. / Born at 44 Harrow Row, third flat. / Father: Thomas Crewe, stoker. / Mother: Rose Crewe, at home. | Signed with a cross, and a very neat one
@paper order letter house | IN THE MATTER OF NO. 44 | The heat to be put on by nightfall. / The lift to go up, and also down. / The front door to be returned, with an apology, and hung. / The parties are to have a cup of tea. This is not a suggestion. | From the bench, Part I
@msg yola boiler | IT IS WARM. Miss Vane has taken off one of her furs. Bo cried on the pipe. Come to supper on Sunday, there is too much. There is always too much. Yolanda
@msg pell door | Dear Occupier. With reference to the door. I was told that it had gone to be painted. I did not know. I should like that to be written down somewhere. H. Pell
@msg vane hotel | My dear. Yolanda has given me a telephone. I am told that you hid in a cloakroom. I did that once, for an archduke. Do come up. O. Vane
@msg yola house.stay | The door is back. He hung it upside down. We are keeping it like that. Yolanda
@msg yola house.ours | Eight owners and one roof, and it leaks. OUR leak!! Bo has named it. Yolanda
@msg yola house.gone | Forty-four steps down, and forty-one years. I counted them. I have brought the bell. Yolanda
@trace house.stay | plaque | c.44 | 0-24 | Screwed to the wall, by hand, and slightly crooked: HEATED BY ORDER OF THE COURT. | Under it somebody has written: and about time.
@trace house.ours | planter | c.44 | 0-24 | A tub with a small tree in it, and a label: This is ours. So is the drain. | The tree has been given a scarf.
@trace house.gone | board | c.44 | 0-24 | A builder's board. FORTY-FOUR STOREYS OF NEW HOMES. Under it, in chalk: There were eight here already. They were good ones.
@trace boiler | yola | c.44 | 8-11 | Up already? Have you eaten? That was not a question, dear, I can see it from here. | If you should pass a man with a clipboard, tell him that I have a clipboard too.
@trace house.gone | bo | c.west.17 | 9-18 | We have a lift here. I still take the stairs. It is quicker to be sorry to people on the stairs. | Miss Vane has a window with a tree in it. She told it that it was very young, but it had promise.
@end house.stay | By Order | Number 44 has heat, a lift that goes up and also down, and a front door which is upside down. Everybody still lives there. On the first cold day of October there was a noise in the pipes, and eight flats stood still and listened to it, like a concert.
@end house.ours | Eight Keys | They bought it, for more than they had and less than it was worth, from a woman who signed standing up. She kept one key. They told her that Flat 3 has a chair in it, if she should ever care to sit down.
@end house.gone | Moving Day | They took the money, all of them together or not at all, and it was three times what had been offered. Bo carried everything, and Miss Vane last. She waved to the street. It was only a house, says Yolanda. She says it a good deal.
)T",
R"T(
@mission sign | Eight Names by Six | yola c.44 | 0-24 | 50 |
= The agent says that nobody at Number 44 has complained. He will believe it when he sees eight names, and he goes home at six.
+ Number 44 has had no heat since March and no front door since Tuesday. It has eight flats, and one of them has nobody in it.
+[pell.form] I asked Mr Pell for the right form. He turned pale. Nobody had ever asked for it before.
+[pell.cold] I asked Mr Pell to feel the wall. He took his glove off to do it, and put it back on without a word.
> talk yola c.44 paper=notice page=cold | Ask her why she is standing in the street in her hat
yola: You are looking at my front door.
you: There is no front door.
yola: There! You noticed it in one second! I have been on the telephone since Tuesday with a man who says that he cannot see it from his desk!
yola: They have improved it. That is the word. In March they improved the heat, and since then we have had none. In April they improved the lift, and Miss Vane is ninety-one and lives at the top. And on Tuesday two men came and improved the door. They took it off, they said good morning, and they put it on a truck.
you: Can they do that?
yola: They can do it to people who say nothing. Read that. 'Should you find this inconvenient.' Inconvenient! There was a pigeon in my bath!
yola: The agent is a Mr Pell. He says that there have been no complaints. I said, I am complaining now. He said, that is one. I said, how many do you want? He said, well, Mrs Brandt, how many flats are there?
yola: So I need every one of them on that paper by six o'clock, and it is a working day, and I cannot leave the steps, because at the moment the front door is me.
~yola: And ask them if they have eaten!
> round slack=1.8 paper=sign | Get the names of the others, wherever they are working
& stage.bar teo | get Mr Lisko to sign
teo: Shh. One moment. Listen to that. That A is flat. It has been unhappy since the spring.
you: Mrs Brandt sent me, about the house. Will you sign this?
teo: The house is also flat. Everything in it has gone down by about a third since they took off the heat. The banister used to hum in G.
teo: There. 'Cold, in B flat.' She will know what I mean.
& corner.17th bo | get Bo Tarrant to sign
bo: Oh! Sorry. Am I in your way? I am in most people's way. It is the wardrobe.
you: It is about Number 44. Mrs Brandt wants everybody's name.
bo: On a complaint? I do not like to complain. They might think that I was complaining. Does she want it a lot? She does. Hold the wardrobe.
bo: There. Is it all right if I put 'sorry'?
& school.lunch | ask for Mrs Amadi, who has Mrs Brandt's old counter
you: 'All six of us,' says Mrs Amadi, and writes with one hand, and serves soup with the other. 'The little one sleeps in his hat. Tell her that I am still using her ladle.'
& ward.night | ask for Mr Kemp, who works nights
you: Mr Kemp was asleep, standing up, next to a trolley. He signed. I do not think that he woke. It is a beautiful signature.
& library.desk | ask for the two students from Flat 7
you: They are whispering. They have both signed, and they would like it to be known that the snake feels the cold more than anybody. The snake is called Professor.
> talk vane c.44 | Miss Vane has sent word. She is at her window, at the top: call up to her
vane: Is that a visitor? Down there? Stand back, so that I may see your shoes. Oh, those are honest ones.
you: Miss Vane? Will you sign a paper, about the heat?
vane: My dear, I will sign anything, I once signed a horse. Put it in the basket. Mind the string, it has been up and down for eleven years, and it is the only thing in this house that still is.
vane: 'Cold.' They have all put 'cold'. How very dull. I shall put 'glacial'.
vane: Does Yolanda still wear that hat? Tell her that she looks like a general. I have known generals. She would have had them for breakfast.
> talk pell plaza.model | Find Mr Pell before he goes home
pell: Do you have an appointment?
you: I have eight names.
pell: There are eight flats. Seven are... ah. One, two... four is a family... seven. 'And a snake.' Is the snake on the lease?
you: That is every flat in which somebody lives.
pell: So it is. So there HAVE been complaints. Dear me. That will have to go in the folder. There is a folder. It has always been empty, I use it to keep my sandwich flat.
? pell.form | I should like the form for getting a door back.
pell: The... for getting it BACK?
pell: There is a form. There must be. I have a form for asking. Nobody has ever... they usually just go, you see. They go very quietly. One never has to do anything.
? pell.cold | Have you ever been inside Number 44? Come and put your hand on the wall.
pell: I have a photograph of it. It is a very fair-sized house.
pell: Give me that brick. Is that from... you brought it with you? In your pocket? It is like ice. It has been in your pocket, and it is still like ice.
pell: I only pass it on, you know. The letters. They come typed, from an office, I put on the stamp. I have never met her. I do not think that I was supposed to say 'her'.
> talk yola c.44 | Tell Yolanda that he has the names
yola: Her? He said 'her'?
yola: Well now. All this time I have been shouting at a box number. If there is a her, then there is somebody who has a mother.
yola: Have you eaten?
)T",
R"T(
@mission boiler | The Duchess | teo c.44 | 0-24 | 60 |
= Mr Lisko has been listening to the boiler. He says that it is not broken. He says that it is holding its breath.
+ The boiler was never broken. Two valves had been shut and a card had been hung on them.
+[card.keep] I kept the card that hung on the valves. It has the name of a firm on the back.
+[card.pell] I sent the card that hung on the valves to Mr Pell. He sent back a receipt, and then, an hour later, another one that said only 'I see'.
> talk teo c.44 | Talk to Mr Lisko at the cellar steps
teo: Put your ear here. On the railing. What do you hear?
you: Nothing.
teo: That is wrong. A dead boiler makes a noise. It ticks, it drips, it settles. This is somebody not saying anything. I tuned for a soprano once who did that, when she was angry with the conductor.
teo: They have locked the cellar and put up a card. 'Awaiting part.' I asked Mr Pell, which part? He said that he would find out. That was in April.
teo: I have hands for wire. Not for iron. But there is a woman at the pump under Hamilton Green, or there used to be a man, who could open any of these with a wrench so long. And Mertz has a wrench so long.
> buy shop=15 item=1 thing=an_adjustable_wrench shop.hardware | Buy an adjustable wrench
~bo: Hello? Yolanda gave me your number. Sorry. I could carry the wrench, if it is heavy. I am between wardrobes.
> talk bo c.44 | Bo is at the cellar door
bo: It is locked. I leant on it. I only leant.
bo: It is not locked now.
you: Is that the lock, in your hand?
bo: It came with me. Do you think that they will want it back? I could write a note.
bo: You go first. There are moths. They do not do anything, I know that they do not do anything, it is just how they do it.
> hand c.44 teo hand=valves | Open the valves of the old boiler in the right order
~teo: Slowly. She has been insulted.
~bo: There is one on my sleeve. Is there one on my sleeve? Do not tell me.
~teo: There! That was a third. That was a major third! Go on!
teo: She is only shut. You see? This one, and this one. And here is the card, tied to it with a very neat bow. There is no part. There never was a part. The part was somebody to come down the stairs.
> hand c.44 teo hand=steady size=16 | Light her, and keep the flame where it should be
~yola: Something is knocking in my bedroom! Is that you? It is in the WALL!
~teo: Do not give her too much. She has had nothing since March. One does not give a starving woman a goose.
~vane: My dears! My radiator has just said something! I do not know what it was, but it was in French!
teo: Listen. That is the first floor. That is the second. There goes the third, where nobody lives. All the way up to B flat, and she is holding it.
> talk yola c.44 page=boiler | Go up and find Yolanda
yola: Give me your hand. Put it there. On the radiator.
you: It is warm.
yola: It is WARM! Six children are asleep upstairs on one pipe! The snake has come out! I did not even know that it was that long!
yola: Forty years I made lunch for four hundred. You know what I learnt? If they are warm and they have eaten, they are not bad children. Nobody is. It is all just that, and shoes.
teo: This was on the valve. It is not Mr Pell's writing.
? card.keep | Give it to me. Somebody printed that card, and there is a name on the back.
teo: 'Slate and Sons. Removals of all kinds.' Of all kinds. That is a very wide sort of business.
? card.pell | Send it to Mr Pell. He should see what he has been putting stamps on.
yola: To Pell? He will put it in the folder with the sandwich.
teo: No. I think that he will read it. He had a voice, on the telephone, like a string that somebody has tuned too high. It cannot stay like that. It either comes down or it breaks.
yola: Now you will sit down, and you will eat something, and then we shall find out who She is.
)T",
R"T(
@mission deed | Who Is She? | yola c.44 | 0-24 | 60 |
= The house belongs to a company, and the company to another one. Somewhere at the bottom of it there is a woman.
+ Harrow Row Improvements is Bettina Crewe. She was born at Number 44, in the flat that has always stood empty.
+[vane.knew] Miss Vane remembered the child. She used to sit on the stairs with her coat on, outside her own door.
> talk yola c.44 | Talk to Yolanda, who has found a pencil
yola: I have thought about it, and I will tell you how one finds out about people. One follows the lunch money.
yola: Who takes the rent? The company. Who has the company? Somebody signed for it, once, in some office, with a pen. And then they had a sandwich and forgot about it. They always forget the first paper.
yola: My cousin cleans at the Court House. She says: the clerk has the deeds, but the clerk only answers what one asks. So ask one thing, and take the answer to the next one, and ask that.
yola: I would go, but Bo has been given the door to be, and he keeps letting people in and apologising to them.
> round blind paper=birth page=deed | Go from one paper to the next until there is a name
& court.clerk | ask who owns Number 44 | Deeds are with the clerk of the court
you: 'Harrow Row Improvements,' says the clerk. And who is that? 'That is a different question,' he says, very pleased. 'That is a company. For a company, you want the address it gave.' It gave a box number.
& post.boxes | look for box 311 | A box number: there are four hundred letter boxes
you: Box 311. There is a card in the slot, in pencil: 'B. Crewe. If away, send on to the Hotel Grayling.' She has underlined 'away'.
& library.papers | look up the name of Crewe | An old name, and an old address: somewhere it will have been in a newspaper
you: One line, January 1953. 'Thomas Crewe, stoker, of 44 Harrow Row, of the lungs. He had been mending the boiler. A wife and one child.'
you: Forty-four, Harrow Row.
& church.notices | ask to see the register | Where one goes when somebody is born, and when somebody dies
you: 'Crewe, Bettina Rose. Born at 44 Harrow Row, third flat.' And two lines further down, in another ink, her father.
> talk vane c.44 | Call up to Miss Vane. She was here in 1953
vane: Crewe? The stoker? My dear, he had the most beautiful shoulders. He used to sing in the cellar. One heard it in the bath.
you: He had a daughter.
vane: Tina. A small, straight child with her coat on. That was the bad winter. That was Mr Hobday, he had the house then, he wanted us all out, so he had the heat put off. It has been done before, you see. There is nothing new in it but the word.
vane: And poor Thomas went down there every night to light it, and every morning the man came and put it out. And then he coughed, and then he did not.
vane: They were gone within the week. I gave her a pair of dancing shoes. They were much too big. She said 'I shall grow'. She did not say thank you. I liked that.
vane: Nobody has ever lived in Number 3 since. One pays the rent on it, somebody does. I always thought that it was a sentimental gentleman.
? vane.knew | It is her. She owns the house now. It is she who has put off the heat.
vane: Tina has?
vane: Oh. Oh, no. Oh, the poor silly child. She has bought the thing that bit her.
? vane.spared | It is only something that we are looking into.
vane: You have a kind voice, and you are holding something back with it. I was on the stage. Never mind. I shall sit here and work it out, I have the time.
> talk yola c.44 | Tell Yolanda what the papers say
yola: Tina Crewe. From Number 3.
you: Her father died of that boiler.
yola: Do not tell me that. I had just got to the point where I could not stand her.
yola: I have been carrying a speech about with me since March. It is a very good one. It has the word 'shame' in it four times. What am I to do with it now?
yola[vane.knew]: And you told Miss Vane? What did she say? 'The thing that bit her.' Ninety-one, and she still has better lines than I have.
yola[vane.spared]: And you did not tell Miss Vane. She knows, dear. She has just sent down the basket, with a pair of dancing shoes in it. Child's size. No. Not child's size. 'She will have grown,' it says.
yola: Leave me the shoes. I shall have to think. I think best with onions. Go and see what Bo has let in.
)T",
R"T(
@mission door | The Man with the Door | bo c.44 | 0-24 | 80 |
= Somebody has been in the house at night. This time the stairs are missing some of their banister.
+ A man called Slate takes a little of the house away every night. He is paid by the piece.
+[slate.go] I let Slate go, for the promise to bring back what he had taken. He brought back two knobs more than there had been.
+[slate.word] Slate told a judge's clerk what he had been paid for, and by whom, and asked whether he could keep the overalls.
> talk bo c.44 | Ask Bo what has happened
bo: I was the door until two o'clock. I only shut my eyes for a second. I have very heavy ones.
bo: And when I opened them, there was no banister on the second floor. I went up in the dark, and put out my hand, and there was just... evening.
you: Did you hear anything?
bo: Somebody said 'excuse me'. I said, 'Oh, sorry.' I think that I may have held it for him.
bo: Do not tell Yolanda that I held it for him.
bo: He will come again. There are still the doorknobs. I would watch by myself, only, there is a lamp out here, and you know what comes to a lamp.
> wait c.44 bo hours=21-4 | Keep Bo company until it is dark
~bo: That one is only a leaf. That one is not a leaf.
bo: Now. If you look at that side, I will look at you.
> watch c.44 bo with=slate | Watch the street. Look round when anything moves
~bo: Is that a man or a moth? It is very big for a moth.
~you: There. Overalls, a cap, soft shoes. He is counting the windows.
~bo: He has got a bag. It clinks. Those are our knobs! I polished those!
~you: He has seen Bo. He has taken his cap off to him. And now he is running.
> chase slate c.eighth.16 from=c.44 | After him!
~slate: There is no law! Against having! A doorknob!
~bo: Stop! Please! Sorry!
> talk slate c.eighth.16 | He has sat down on the kerb
slate: All right. All right. I am fifty-three. I ought not to be running. It is not in the price.
you: Whose doorknobs are those?
slate: Mine. In a manner of speaking. For the moment. I am in removals. Of all kinds.
slate: There is an agreement. I take a bit away each night, they get a bit colder. Two dollars a knob, five for a banister, twenty for the door. No breaking, no shouting. I always say good evening. I am a craftsman.
you: There are six children in that house.
slate: Are there? It never said that. It said 'fittings'.
slate: It is a letter, that is all, with money in it, from a post box. And at the bottom it always says, 'Not the third floor. You are not to touch the third floor.' I thought that there must be a dog.
? slate.word | Come and say that to the clerk of the court.
slate: In front of people? In these? Would they need the overalls?
slate: I will tell you why I will. I have a mother, she is in one of those houses on Tenth Avenue, and it was cold there last winter too. And I went round with a blanket, and she said, 'Ronnie, what sort of person does that?'
? slate.go | Bring it all back by Sunday, and we never met.
slate: All of it? The door is in my kitchen. We eat off it. It is a very good door.
slate: Sunday. You have my word. You have also got my bag, I see. Good night. Good night, sir. Thank you for holding the other end of that banister.
> talk yola c.44 page=plan | Tell Yolanda about the third floor
yola: 'You are not to touch the third floor.' So she has not forgotten which door it was.
yola: Mr Pell has been. By himself, in the evening, in his own shoes. He stood just there, and he said: 'Mrs Brandt, there is a buyer. Forty-four storeys. He wants it to be empty by the thirtieth.' And then he asked me if I had a button that would match.
yola: She is signing it tomorrow night at the Hotel Grayling. In the ballroom. There will be music.
yola: I gave him the button. And some soup.
)T",
R"T(
@mission lune | Miss Vane Goes Out | bo c.44 | 0-24 | 70 |
= Miss Vane has not been down in the street for eleven years. This morning she let down her basket, and there was one white glove in it.
+ The chandelier that Miss Vane used to dance under hangs in the foyer of the Meridian Theatre. There are eight drops missing from it. She has got one of them.
+[lune.dance] I asked Miss Vane to dance. It was mostly standing about. She led.
+[lune.sit] We looked up at it together, and she told me who had been under each of the lamps.
> talk bo c.44 | Bo is holding a white glove as if it might fly away
bo: It came down in the basket. There is always a list. Milk, and then, 'The newspaper, if there is nothing in it.' And today there was only this.
bo: I called up. I said, 'Miss Vane, you have dropped a glove.' And she said, 'I have not dropped it, young man. I have sent it on ahead.'
bo: She wants to go OUT.
you: When was she out last?
bo: Eleven years ago, for a stamp. And after that it was the stairs, and then it was the lift. And she says that she can see it all from up there in any case, so why should she go and stand next to it.
bo: I could carry her. I have carried pianos. But they do not look at you.
> talk vane c.44 | Call up to the top window
vane: Is that the one with the honest shoes? Good. I want to be taken to a chandelier.
you: Which one?
vane: There IS only one. It hung in the Palais Lune, on 24th Street. It had four hundred lamps, and under it there was a floor with springs. I was there every night for nine years. I was the third from the left.
vane: They pulled it down in '62. It is a place where one leaves a motor car. But somebody must have bought the chandelier. One cannot throw such a thing away. Think of the noise!
vane: I lie up here, and I think: somebody is standing under it, now, this minute, and is looking at their watch. I should like to see that they are doing it properly.
vane: You find out where, and Mr Tarrant shall carry me. I weigh nothing. I have been very careful.
> round blind | Go after the chandelier, from one owner to the next
& pawn.shake | ask the pawnbroker | When a thing is too large for a house one takes it to somebody who shakes hands on it, and does not ask. He is a long way west
you: 'My father had one. He had to sleep in the shop, because he could not get to the stairs. He sold it to the museum, by weight.'
& museum.hall | ask the attendant | They had it for one winter, up a great many steps, among people with no arms
you: 'It rang,' the attendant said. 'If anybody sneezed, it rang. The statues did not mind, but the Director had hay fever. We lent it to a theatre. It was for a play about Vienna.'
& c.stage.door | ask at the stage door | A theatre has a back door, on 25th Street, and somebody who sits at it, and knows what has gone in
you: 'Nobody ever took it down. The play ran for nine nights. The chandelier has been running for forty years. Go in at the front, and look up.'
> talk vane c.44 | Call up and tell her
vane: In a THEATRE! But of course. Where else should it go? It could never have managed in an office.
vane: Give me a quarter of an hour. I have had my coat on since nine this morning, but one ought to be waited for.
> talk bo c.44 | Bo has got a kitchen chair
bo: I have put a cushion on it. And I have been down all of the stairs with it, eleven times, with a sack of potatoes, to practise. I told the potatoes whenever there was a step.
bo: You take the front. Walk as if it was a cake.
> carry stage.foyer slack=0 thing=Miss_Vane,_on_a_kitchen_chair shape=chairs | Carry Miss Vane up to the Meridian Theatre with Bo, and do not bump her
~vane: Slowly! I have not met that lamp post. That is a new one.
~bo: There is a step now. That was a step. I am so sorry. There is another one.
~vane: But where are all the HATS? What has everybody done with their hats?
~vane: Good afternoon! He nodded, did you see? So they do still nod.
~bo: Are you warm, Miss Vane? I could go on the windy side. I am quite a good wall.
> talk vane stage.foyer | Put her down underneath it
vane: Here. No, a little more to the left. I was always a little to the left.
vane: There you are, my dear.
vane: She has lost some of her drops. Well, so have I. There used to be seven gone, on the side where the band was. And now there are eight, and I have got the other one. It was on the floor on the last night. I have been wearing it.
bo: Is that a real one, Miss Vane? A diamond?
vane: It is glass, Mr Tarrant. It is much better than that. People have danced under it.
> choose stage.foyer | Somebody is practising the piano behind a door. Miss Vane has put on her other glove
? lune.dance | (Hold out your hand.)
vane: That is quite right. One does not ask. Any fool can ask.
vane: Now you must not count. I can hear you count. It is only standing about with somebody, in time.
vane: There. So that was eleven years. It was not so very long.
? lune.sit | Who else used to be here, under it?
vane: By that pillar, that was Dodie. She married a dentist. Over there was a man who came by himself, every night, and never asked anybody, and tipped the band.
vane: And along that wall there were the ones who did not get asked, and they all knew each other. I have sometimes thought that they had the best of it.
vane: That is a great many people for one lamp. No wonder that she is tired.
> talk bo c.44 | Bo has brought her home
bo: She is asleep. She went off at 21st Street, sitting up. I went round the block twice, so as not to stop.
bo: And there was a MOTH. On the stairs. And I had got my hands full, and I could not do anything, so I said, 'Excuse me.' And it went!
vane: I am NOT asleep! I have hung it in the window! One can see it from the street when the sun is on it! If anybody should ask, you may say that it is mine!
)T",
R"T(
@mission hotel | Coats, Two Hundred | yola c.44 | 0-24 | 90 |
= Tomorrow's forty-four storeys are to be signed tonight, in the ballroom of the Hotel Grayling. The tenants of Number 44 have not been invited.
+ The buyer had been told that the house was empty. Nobody had mentioned Miss Vane to him.
+[crewe.known] I gave Bettina Crewe the dancing shoes. They fitted.
+[crewe.told] I told Bettina Crewe to her face what it was like on the stairs. She said that she knew what it was like on the stairs.
> talk yola c.44 purse=10 | Talk to Yolanda
yola: I am not going. I have thought about it. If I go, I shall say my speech, and they will put me out, and I shall have said it to a waiter.
yola: But somebody ought to be there who can listen. You have a coat that looks like any coat. Ten dollars, that is for the cloakroom. One must always tip the cloakroom, they see everything.
yola: And take these. The shoes. I do not know why. Miss Vane said that you would know when.
> carry hotel.coats thing=a_pair_of_dancing_shoes shape=box | Take the shoes to the Hotel Grayling
~vane: Is it a good band? Hold the telephone up, my dear. Oh. No. It is a very bad band. I can see it all as if I were there.
> hide hotel.coats pell size=34 | Mr Pell is going round with the guest list. You are not on it
~pell: Excuse me, sir. Name? Thank you. Excuse me, madam.
~pell: Two hundred coats. There are two hundred and one coats here. That one has got... boots.
~pell: I did not see any boots. I shall write down: no boots.
you: He stopped in front of the last row and said to the coats, very quietly: 'They are by the window, at the back. She has the green folder.' And then he went to look for his button.
> listen crewe hotel.ball with=buyer | Get near enough to the window to hear them
~buyer: A lovely corner, Miss Crewe. Nothing on it, I am told. Nothing one would mind.
~crewe: Nothing on it at all.
~buyer: And empty. My architects are very sensitive to tenants.
~crewe: It will be empty by the thirtieth. They always go. One takes away the heat, and they go.
~buyer: How very neat. You have done it before, then?
~crewe: It was done to me. It works very well.
~buyer: I beg your pardon?
~crewe: Nothing. Where does one sign?
you: She had the pen in her hand. She looked at the paper for a long time. Then she said that the ink was cold, and that she would sign in the morning.
> talk crewe hotel.fourth | Go up after her, to the fourth floor
crewe: This floor is private.
you: I have come from Number 44.
crewe: Then you have come a long way. Say what you have to say. They usually say 'shame'. There was a man who said it eleven times. I counted, one might as well.
you: There was a stoker there, who sang.
crewe: Who told you that?
crewe: Who TOLD you that? Nobody knows that. There is nobody left who could know that.
? crewe.known | Miss Vane, on the eighth floor. She has sent you something. She says that you will have grown.
crewe: She is still THERE?
crewe: She was as old as the hills when I was nine. She wore feathers on the stairs. She gave me... oh, no. Not these. I left them behind. We had one suitcase, and my mother said, no, not those.
crewe: They fit. Is that not ridiculous? They fit.
? crewe.told | There are six children in your house who sleep on a pipe. You know what that is like.
crewe: I know exactly what it is like.
crewe: One does not sleep. One listens for the pipe. One thinks, if I am quite still it will start. And in the morning there is ice on the inside of the glass, and one draws on it. I drew a boat.
crewe: I have wanted that house to be gone for as long as I can remember. I bought it so that it should be gone. I walk past it, I have to go round by Eighth Avenue so as not to walk past it. You think that it is for the money? I do not even like money. It is only that it is not cold.
crewe: There is a hearing tomorrow. They have brought me to court, your Mrs Brandt has. I shall be there. I am always there. Good night.
> talk pell hotel.desk | Mr Pell is waiting by the desk with his hat on
pell: I have resigned. I have filled in the form for it. I had to make one.
pell: I have worked for that box number for six years. And tonight I thought: Horace, there are boots under that coat, and you are glad of it.
pell: I shall come to the court tomorrow. I have the folder. It is quite full now. There is hardly any room for a sandwich.
)T",
R"T(
@mission court | Part One, After Lunch | yola court.gallery | 0-24 | 140 | hotel
= Eight flats, one owner, and a bench with a card on it that says 'back after lunch'. There is half an hour to come to terms.
+ It was settled on a bench in the rotunda, before anybody had put on a robe.
> talk yola court.gallery | Meet Yolanda in the public gallery
yola: How do I look? I have washed the hat.
you: Like a general.
yola: They are all here. The Amadis have brought a picnic. Teo says that the dome is a quarter-tone sharp. And look. LOOK, over there, in the wheelchair, in the fur. Bo carried her. Eight floors. She has not been out in eleven years, and she has already been asked for her telephone number.
vane: Two bailiffs and a gentleman who was here about his drains. My dear, the ceiling! Nobody told me that they had kept the ceiling!
yola: The judge is at lunch. Mr Pell says that when it is on the bench it is the law, and then it takes as long as it takes. But until then it is just some people in a hall. And She is sitting over there. By herself. With a box on her knees.
> calm crewe court.rotunda with=yola | Sit them down together
! yola: You took my DOOR! What sort of a woman takes a DOOR?
* Mrs Brandt, this is Tina. From Number 3.
yola: I know who she is. I have a speech.
yola: I have... oh, for heaven's sake. Have you eaten?
. It was a very old door.
yola: It was an old door that SHUT!
x She has got nine of them. She can spare one.
crewe: Eight. I have eight doors. I did not know that anyone was counting.
! crewe: I offered every one of them money. Good money. In 1953 nobody offered us so much as a cab.
* So you know what would have helped, in 1953.
crewe: Somebody to go down and light it. That is all. Not him. Anybody else. Just once.
bo: I would have gone down. Sorry. I would have, though.
. It was not a lot of money.
yola: It was four hundred dollars! For forty-one years!
x That is no excuse at all.
crewe: I did not offer it as an excuse. I do not make them. I have people for that. I had.
! crewe: What do you want me to say? I cannot go back and put it on! I was NINE!
* You cannot put it on then. You could put it on now.
crewe: It would have to be... one goes to the left. The second valve. He always said, to the left, Tina, and count to four.
teo: To the left. Yes. And then she sings.
. The judge will be back soon.
crewe: They always are.
x There is no need to raise your voice. This is a court.
yola: She may raise it if she likes! I have been raising mine since March!
! yola: I have eight flats of people here who do not know where they will be sleeping in November. I cannot be sorry for you AND do that. I have only two hands.
* Then do not be sorry for her. Tell her what they need.
yola: They need to KNOW. That is all. They can live with nearly anything, if they only know it.
crewe: Yes. That was the worst. Nobody ever said.
. Perhaps they could stay with friends.
yola: They ARE the friends!
x You are both as bad as each other.
yola: We are not!
crewe: We certainly are not!
> choose court.rotunda page=flat | Everybody is looking at you. What should become of Number 44?
crewe: You found the shoes, and the register, and that dreadful man with the door. You had better say it. I am too tired to know what I want.
pell: I have made a form for each. They are in triplicate.
? house.stay | Put the heat on, hang the door, and let the judge write it down. Then nobody has to trust anybody.
crewe: No. That is quite fair. I would not trust me.
yola: I shall come and read you the thermometer. On the first of every month. Over the telephone. And you will listen to it.
? house.ours | Sell it. Not to him. To them, for what you gave for it.
crewe: They have no money. I have seen their... Horace, have they any money?
pell: Seven hundred and eleven dollars, and a piano. But Seaward Savings gives a loan to a house if everybody signs. I looked it up. I had the evening free.
crewe: I shall lose a fortune. How extraordinary. I thought that it would feel different from this.
? house.gone | Let it go. But three times the money, all of them at once, somewhere warm, and nobody left on the stairs.
yola: Go? After all this?
vane: My dear, I have been up there for eleven years because I could not get down. Do you suppose that I want to be a landmark?
yola: It is only a house. It is ONLY a house. Give me a minute.
> carry c.44 thing=the_front_door_of_Number_44 shape=board | Carry the door home along Harrow Row, whatever is to become of it
~bo: I have got the heavy end. Which is the heavy end? I have got both of them.
~yola: To you. To YOU! Mind the lamp!
> talk crewe c.44 paper=order | Somebody is standing on the other side of the street
crewe: I have not been this near to it in fifty years. It is smaller.
crewe[house.stay]: He is hanging it upside down. Is nobody going to tell him?
you[house.stay]: I think that they like it.
crewe[house.stay]: May I hear it? The boiler? Would she mind, do you think? I would not come in. I would only stand on the step.
crewe[house.ours]: I have kept the one key. I ought to give it back.
you[house.ours]: Mrs Brandt says that Number 3 is empty. There is a chair in it now.
crewe[house.ours]: A chair. I never sit down, you know. It is a rule. I do not remember who made it.
crewe[house.gone]: They are singing. They are leaving, and they are singing. We went at night, so that nobody should see us go.
crewe[house.gone]: Miss Vane has asked me to carry the bird cage. There is no bird. She says that it would be rude to ask.
yola: You! You in the street, in the good coat! Yes, you, Tina! There is soup, and it will not keep! Are you coming in, or are you letting the heat out?
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
