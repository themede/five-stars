// TalesTalkC.cpp - what people have to say between the errands: the 47th Precinct, the
// two ovens, Pier 19 and the Meridian Theatre. See TalesTalkA.cpp.
#include "Tales.h"

namespace pm {
const char* const* taleTalkC(int& n) {
    static const char* const text[] = {
R"T(
@on sleep
@talk case,!strip | desk | cops.desk | 10-16
desk: 'A bird that does not sing.' Six letters.
you: Turkey?
desk: They do sing, turkeys. I had an aunt with turkeys. 'Lawyer.' That is six. It does not say that it is a real bird.
desk: You want to know something about the night desk? In the daytime they come in and they want something. At night they come in because there is a light on. I have had a man here who wanted to report that he was fifty.
desk: I took it down. I put it under 'Found'.
@talk round,!cards | voight | drugs.grand | 20-22
voight: I am only looking. I know what is in all of them. This one is mostly chalk.
you: Have you tried warm milk?
voight: I have tried warm milk, cold milk, counting, not counting, and a man called Gerald. He slept wonderfully.
voight: You know what it is like? You know when you have gone out, and you are half way down the street, and you think, did I turn it off? It is that. It has been that since November eleven years ago. I am always half way down the street.
@talk mirror,!door | prout | plaza.model | 9-12
prout: You will not make a scene, I hope. I am looking at the model.
you: Nobody has arrested you.
prout: No. Miss... the detective said that there was nothing on the books. There is not. They are perfect. I made them perfect. She said, 'You can go home, Mr Prout,' and I got as far as the door.
prout: I had always thought that one is afraid of being found out. It is not that at all. It was having been the only one who knew.
prout: I have put the smile away. I found that my face does not know what to do without it. It hangs.
@talk cards,!door | margaret | church.sea | 9-12
margaret: I come in here for the warm. I do not suppose that He minds.
margaret: Shall I tell you what I am cross about? It is not the eleven years. It is that he will have been eating out of tins. I lie there, and I think, he has got it on his knee, with a spoon.
you: Would you have gone with him?
margaret: To the end of the ferry? My dear, I would have gone in my slippers. That is what he was afraid of. He knew that perfectly well.
@talk courier,!door | courier | post.window | 9-12
courier: I looked up seeds. In the library. There are some that can lie there for a hundred years, and then you give them a drink of water, and off they go. As if somebody had only said 'as you were'.
courier: I carry it on the inside now. The envelope. It is no warmer for the money. It is only that it seemed rude to have it out in the rain.
@talk sleep.told | margaret | c.second.31 | 10-13
margaret: He is doing his round. He goes as far as the lamp, and he looks up, and I wave, and then he goes the other way.
margaret: I did hit him with the pan. It was only a small one. He said, 'That is quite right, Margaret.' And then he asked what was for supper.
@talk sleep.write | voight | post.window | 9-11
voight: I am the postman. Did you know? On my day off. I take his over, and I bring hers back. I stand there on the ferry with that in my coat, and I feel like a very important person.
voight: I slept for six hours. On Sunday. I woke up because I was hungry.
@talk sleep.kept | margaret | walk.light | 19-22
margaret: I like to come and see it go on. It is early, tonight. I think that he has got a new wick.
you: Whose light is it?
margaret: Some old man's, I should think. He will be standing there with his hand round it. He always did, he never trusted a draught.
margaret: I do not know anything at all. I am only taking the air.
)T",
R"T(
@on ovens
@talk jar,!six | sal | diner.spoon | 14-16
sal: I am having soup. Do not tell her. I have not had a meal without cheese on it since I was eleven.
you: How is business?
sal: We had a man who asked for one with nothing on it. Nina went out and looked at him. She said, 'Who has hurt you?' He stayed for two hours. He has a brother in the navy.
sal: She does that. She shouts at everybody, and then they tell her about their mother. I only do the change.
@talk peppe,!lena | peppe | market.eggs | 6-8
peppe: Twelve. And that one is cracked. And that is not an egg, that is an opinion.
you: Good morning.
peppe: Is it? I have been up since four. At four the whole street belongs to you. It is you, and the cat, and that fool with the milk. I used to have a small one on each hand, at four in the morning. They would not stay in bed. They wanted to see her come up.
peppe: You lift the cloth, and she has grown. Every single day. And they went 'Oooh', every single day. I do it now for the cat. It is not the same. The cat has seen it.
@talk jar,!taste | rocco | corner.madison.n | 17-22
rocco: Four flights, no lift, and he gave me a stamp! A STAMP! He said that it would be worth something one day!
you: And which hat is that?
rocco: Oh. I do not know. I have been putting them on in the dark.
rocco: I love it, at night. You go up, and the door opens, and for a second you see all of it. There is a man in a dress with a cello. There is a whole family which is not speaking. And it smells of tomato, and they all look up. Nobody has ever been sorry to see me. That is not a bad thing to have in a job.
@talk lena,!supper | lena | park.gate | 10-12
lena: Sit down, sit down. I am only getting my breath. It has gone round the corner, it will be back.
you: Did you light one today?
lena: Three. I put one in for that boy with the bicycle. He goes past the church with no hands. I shut my eyes, and I wait for the bump.
lena: People think that I pray. I do not know how to pray. I go in there, and I say, 'Good morning, it is Lena. The girl is too thin, and he is still a fool.' And I sit there for a bit, in case there is an answer. And then I do the shopping.
@talk six,!supper | stone | cafe.tall | 9-12
stone: I am trying the coffee. It is not one of mine. It has got a taste.
you: Still buying things?
stone: I went into one of my own shops. In a hat. I ate it, standing up. I have eleven of them, and I had to go outside, and sit on a wall.
stone: There was a boy, behind the counter, and I said to him, 'What is that supposed to be?' And he said, 'I do not know, sir, it comes in a bag.'
stone: Hot. Standing up. Somebody burnt it for me on purpose, that Sunday. I had no idea that people did that for each other.
@talk ovens.one | rocco | pizza.sal | 11-14
rocco: Can you hear that? That is them deciding about the salt. It is quite friendly. If it is friendly then there is a sort of thud on the beat.
rocco: I tell people who are waiting, it is included. There was a couple from out of town who asked me when the next show was.
@talk ovens.truce | sal | pizza.sal | 11-14
sal: It is Tuesday. So she is still cross about Monday. He told her that the oregano was 'brave'.
sal: He stayed until midnight. He washed up. He sent me out of my own kitchen, because I was drying in the wrong direction. I ate a slice, sitting down, in the dark, with my coat on. It was my best night this year.
@talk ovens.nina | sal | c.third.22 | 12-15
sal: I am in the line. I could go in at the back. I am her brother. But then I would not hear what they say.
sal: The man in front of me said, 'I hear that she is a bit of a dragon.' And the lady behind said, 'I hear that it is worth it.' I have written that down. I am going to put it in a card. And I am going to SEND it.
)T",
R"T(
@on ferry
@talk loop,!fog | teo | pier17 | 11-15
teo: I have got an hour. I come and look at somebody else's boat. It has got four masts, and it never goes anywhere. I think that I would go mad.
you: Do you want to be a captain?
teo: Me? I would have to do the talking! I did it once, when she had her tooth out. I said, 'That is a bridge.' And they looked at it. And I said, 'And we are going to go under it.' And we did. It was the longest hour of my life.
teo: And then this one old lady came up, and she gave me a dollar. She said, 'You left us such a lot of room, dear.'
@talk bell,!fog | oriel | park.boathouse | 7-9
oriel: Look at them. Little ones. You hire them by the hour. I like to see people go round in circles who are not being paid for it.
you: You are up early, Captain.
oriel: She tells me the depth of it. The river. When I am at the wheel, I can feel it in my feet. That is mud, that is gravel. And I say to them, 'And here, ladies and gentlemen, there lies a galleon.' And my feet say, no, Oriel, that is gravel.
oriel: They have never got on, my feet and my mouth.
@talk facts,!hearing | amory | sight.bridge | 11-16
amory: From up here one can see just where it is. Do you see that lamp? The third one. You have to take hold a little bit before that.
you: Under the bridge?
amory: She was in a yellow mackintosh. I did not know her at all. We had only been put next to each other because it was raining on the other side. And the captain said that, about the hands. And we both looked straight in front of us. And I thought, well, one does not want to spoil it for the captain.
amory: Thirty-nine years. All because one did not want to be rude.
@talk fog,!hearing | quill | museum.sea | 10-16
quill: I am not here on duty. I am visiting the hat.
quill: I came to look at the label. 'Beaver.' And I thought, is it? I had a glass with me, I could have looked. And I put it back in my pocket.
you: Why?
quill: I do not know! I walked about for the rest of the day with the feeling that something was going to happen. I believe that it is called a holiday.
@talk wren,!hearing | wren | library.maps | 10-15
wren: This one is from 1790. Look. He has drawn a sea serpent in it, just off the point.
you: Is that accurate?
wren: That is what I would have said. But I was out there with my string. And it is shoal, just there, it is a very bad place, there must have been a dozen boats lost on it. And he did not know how to draw that. So he drew something that would make you keep away.
wren: I have been looking at it all morning. It is the most accurate thing on the map.
@talk tour.true | teo | tour.pier | 18-20
teo: She said 'I do not know' eleven times today. I counted. And every time there was somebody on board who did! There was a man who knows about cranes! He talked all the way home!
teo: She stood there, and listened to him. With her mouth open. I have never seen it open with nothing coming out.
@talk tour.lies | quill | walk.mid | 17-19
quill: I beg your pardon. Do you see that window, the round one? In that house there lives a woman who has taught a goose to play cards.
quill: She cheats.
quill: The goose, I mean. Good evening.
@talk tour.two | oriel | tour.pier | 18-20
oriel: She corrected me! In front of sixty people! I said, 'It is a thousand feet deep,' and that voice said, 'Nineteen metres.' And they LAUGHED! They thought that we had rehearsed it!
oriel: We went over to Stevens Dock, on Sunday, only the two of us. We turned off the engine, and we knocked on the hull. Three long and one short.
oriel: I know that it was only the chain. SHE says that it was only the chain. But she had tears in her eyes.
)T",
R"T(
@on stage
@talk props,!bulb | dot | shop.hardware | 9-12
dot: String, tape, eleven hooks, and a thing that I do not know the name of. It is so big, and it goes 'clunk'.
you: Is that for the play?
dot: Everything is for the play. I have not bought anything for my own home since I was thirty. I have got one chair. It was in something by a Norwegian.
dot: I like it in here. It is all in drawers. Everything knows what it is for, and somebody has written it on the front.
@talk nerves,!coat | rex | park.gate | 7-9
rex: Good morning. I am saying it to the pigeons. They are a very good house, they never get up before the end.
you: How far have you got?
rex: The second act, as far as the soup. I come here every morning and I say it out loud, and people walk round me. There was one gentleman who gave me fifty cents. I was rather proud of that. It was the first money that I have earned in eleven years.
@talk coat,!critic | finch | gym.southpaw | 15-18
finch: I am doing it for the leap! It is in the second act, the gull! I have to be up here, and then I have to be THERE!
you: Did you always want to act?
finch: I come from a very small place. There were four of us in my class. We did a play, and I had to be the forest. I stood there with my arms out. And my gran came, and afterwards she said, 'I could hear the wind in you.'
finch: So I got on the bus. I have been a door, a crowd, and the voice of a lift. I am not in a hurry! I only want to be there when it is my turn!
@talk bulb,!opening | lazlo | bank.window | 10-13
lazlo: I am just visiting it. My money. It is not in there any more, but I like to see where it used to live.
you: Why do you do it, Mr Lazlo?
lazlo: I was in buttons! For twenty years! I had a warehouse, there were eleven million of them, and every one was the same as the next. And my wife took me to a thing with a ladder in it. I do not know what it was about! I came out, and I was walking a foot above the pavement!
lazlo: I have never got it back. Not once. I have put on nineteen plays. I sit there at the back every time, and I wait, and I have a hold of the seat, in case.
@talk third,!opening | cosima | cafe.drip | 9-12
cosima: Sit down, darling, but do not speak. I am listening to the people at the next table. They are breaking up. It is very badly paced.
cosima: He ought to have got up two minutes ago. There. NOW. No! He has sat down again! He has ordered a BUN! You could never do that on a stage, no one would believe it.
cosima: I had one of those. He got up, and I was so interested in how he had done it that he had got as far as Chicago before I cried.
@talk critic,!opening | sharp | books.harrow | 11-14
sharp: I am selling them. My reviews. All of the volumes. He has offered me four dollars, and he has asked me if I would like to take a bag.
you: Are you giving up?
sharp: I read them through last night. They are very good. There is not one person in them. It is a row of excellent slaps.
sharp: He turned to the one from that Thursday, the man with the shop. He read it, and he said, 'You must have liked that one.' I asked him how he could tell. He said, 'It is shorter.'
@talk stage.rex | dot | c.stage.door | 11-14
dot: He still asks me to leave the door. By so much. And I do. And then he goes past it, and he pushes it shut with his heel. He does not notice that he does that.
dot: I have not told him. I have written it down.
@talk stage.dot | rex | stage.prompt | 11-14
rex: One has to be so quick! She breathes in, and one thinks, is that it, has she lost it? And one's whole heart comes up into one's mouth, and she has only breathed!
rex: How did they stand it, with me? For all of those years? I am going to have to apologize to a great many people in the dark.
@talk stage.finch | cosima | c.stage.door | 11-14
cosima: They came off, on Tuesday, and said, 'I was the wind.' I said, no, darling, you were the keeper. 'Yes,' they said, 'but I did it with the wind.'
cosima: I have directed for thirty-six years, and I have no idea what that means. It was the best that anybody has ever done it.
)T" };
    n = (int)(sizeof text / sizeof *text);
    return text;
}
} // namespace pm
