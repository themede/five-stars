// TowerReading.cpp - what is written on the things one can pick up, turn over or look into in
// the towers. Found by the words of the prompt: the storeys number their papers each in its
// own way, and two houses may well use the same number for a leaflet and for a score.
//
// Several texts under one prompt are several copies of the thing: which of them lies there
// depends on the place, so it is the same the next time.
#include "TowerDoings.h"

namespace pm {
namespace {
struct Leaf { const char* prompt; const char* text[4]; };
const Leaf kLeaves[] = {
    // ---- the bank
    { "Read whose silver this was", { "SOUP TUREEN, silver, given by a grateful railway.\n\nThe railway failed in the spring. The tureen did not." } },
    { "Wind through a reel of old accounts", { "Grey pages go by like stations. In the margin of one, a clerk long dead has written: this does not add up. It was never looked at again until now." } },
    { "See whether everything is still running", { "Forty green lamps and an amber one. Under the amber one, on tape: ALWAYS LIKE THAT." } },
    { "Read the label of the oldest bottle", { "Laid down for the hundredth year of the house. Under it, in pencil: topped up with water, twice. Sorry. - the third vice president" } },
    { "Leaf through what they have on everybody", {
        "HE OWES: a great deal.\nHE SAYS: soon.\nHE WAS SEEN: at the races, in our umbrella.",
        "Pays early. Pays exactly. Never complains.\n\nIn red: WATCH THIS ONE.",
        "Three addresses, one of them a boat, one of them ours.",
        "The folder is empty but for a note: He works here." } },
    { "Follow the red string", { "It runs from a photograph of a ship to a map, from the map to a receipt, from the receipt to a man eating a pear, and from the pear back to the ship. Somebody ran out of string and used wool." } },
    { "Read the minutes nobody signed", { "Item 4. It was asked whether anybody had read the report.\nItem 5. It was agreed that it was an excellent report.\nItem 6. The windows." } },
    { "Read how the bank began", { "It began with two brothers, a barrel and a door laid across it. The door is in the board room. The barrel was drunk. The brothers did not speak after the first year." } },
    { "Read what the house thinks today", {
        "COPPER: up, unless it is down.\nWHEAT: ask again after the rain.\nRAILWAYS: we were wrong, and so was everybody, which is different.",
        "Our view is unchanged. Our view was that things would change.",
        "BUY what you would eat. SELL what you would not. That is all we know, and it costs two hundred a year." } },
    { "See how the market stands", { "A wall of figures, half of them green. As you look, four turn red, and across the room a man puts down a telephone very gently." } },
    { "Read tomorrow's report before anybody", {
        "It says that all will be well. The word 'well' has been typed over something longer.",
        "DRAFT. Not to be seen by: the client, the press, or Mr. Hallam, who cries.",
        "Page one is about confidence. Page two is missing." } },
    { "Take down an old report", {
        "They were certain. There is a graph. It goes up and off the paper.",
        "Everything in it came true, a year late, when nobody was reading it any more.",
        "Between two pages, a pressed four-leaved clover and a stop order." } },
    { "Read the lesson on the board", {
        "RISK = what you know x what you do not.\n\nUnder it: 'so what is it if I know nothing?' And under that: 'A career.'",
        "1. Cut your losses.\n2. Let your winners run.\n3. Which is which will be covered next week." } },
    { "Read what the sculpture is supposed to be", { "GROWTH, bent steel, by a friend of the architect.\n\nIt was delivered upside down. The sculptor came, looked at it for an hour, and asked for more money." } },

    // ---- the law firm
    { "Read who else is waiting", { "9:00  A widow\n9:15  Another widow, same husband\n9:30  The husband" } },
    { "Read what the lecture is about", { "'WITHOUT PREJUDICE': two words that have cost more than most wars.\n\nSandwiches. Bring your own prejudice." } },
    { "Look a case up in the drawers", { "The City against a Horse. The horse was found to have acted reasonably. It is still cited." } },
    { "Turn a page with the white glove", { "Vellum, brown ink, a seal like a squashed plum. It gives a man all the land from the river as far as he can walk in a day. In the margin somebody has worked out that he ran." } },
    { "Follow the twenty-two minutes", { "9:14  The light goes out on the landing.\n9:21  The lift comes down with nobody in it.\n9:27  The neighbour hears a chair.\n9:36  The light goes on.\n\nA green pin at 9:27. Beside it: WHOSE CHAIR?" } },
    { "Look for the comma that costs a million", { "You go down the page with a finger. There: '... to my nephews, who work and my sister'. With it, three people are rich. Without it, one." } },
    { "Read who is president this week", { "PRESIDENT: the older partner, until Friday.\nFrom Friday: the other older partner.\n\nThey have not agreed on anything since the carpet." } },
    { "Read the brass plate on the founder's clock", { "TIME IS ALL WE SELL.\n\nIt runs eleven minutes fast. The firm has billed those eleven minutes for ninety years." } },
    { "Read the wall of names", { "Four hundred names in gold, by year. One has been scraped off so carefully that everybody looks there first." } },
    { "Read what Justice stands on", { "She has a sword, a pair of scales and no blindfold. On the foot: 'She may as well see it.'" } },

    // ---- the grand hotel
    { "Read the vows on the card", { "To have and to hold, for richer - here the ink has run - and never again to bring up the business with the canoe." } },
    { "Look at the faces on the board", { "NOT TO BE LET IN\n\nA duke, a dentist, two gentlemen with the same moustache, and a very small dog with its own photograph." } },
    { "Read the unclaimed labels", { "One trunk, since the winter before last: HANDLE WITH CARE. WILL SEND WORD.\n\nThere is a faint smell of oranges, and nobody has sent word." } },
    { "Read who owes whom", { "Cook owes the night porter six. The night porter owes the laundry six. The laundry owes the cook six. Nobody will go first." } },
    { "Take down a book", {
        "A guide to the birds of a country that no longer has that name.",
        "'He closed the door behind him.' It is the last line, and it is also the first.",
        "The pages have never been cut. Someone has written a dedication: 'You will love this.'",
        "A book of chess problems. In number 40 somebody has solved it for black." } },
    { "Read the blotting paper", { "Backwards, and one letter on top of another: ... cannot go on ... the money ... yours as ever ... P.S. the fish was excellent." } },
    { "Find where you are on the map", { "The arrow says YOU ARE HERE. So many fingers have agreed with it that the paper is gone there, and you are standing in a hole." } },
    { "Go through the pockets", { "A ticket for a play that closed. Half a biscuit. A key with a number of a room that this house does not have." } },
    { "Look at yourself in the glass", { "The lamps round it are kind. You look like somebody with luggage." } },
    { "Read the rules for staff", { "1. We are never tired.\n2. We have seen nothing.\n3. We do not run; we arrive.\n4. The guest is right until he has left." } },
    { "Look through what was lost", { "Forty-one gloves, all left. A glass eye, blue. A violin. A set of teeth with a note: NOT MINE EITHER." } },
    { "Read the letter on the carpet", {
        "Darling, by the time you read this I shall be in the bar.",
        "Pushed under the door, unopened. On the outside: 'I know that you are in there. I can hear you not breathing.'",
        "The account to this morning, with our compliments. It is longer than the letter.",
        "'It was not me on the stairs. If it was me I had a reason. Room as before?'" } },
    { "Read the list of rooms", {
        "Out: six. In: nine. Do not disturb: two, since Tuesday.\n\nBeside one number, underlined: KNOCK, THEN SING.",
        "Four beds, eleven towels, one swan. Under it: 'The swan is folded out of towels. I asked.'" } },
    { "Read a page of the great work", {
        "'Chapter One. It was raining.' The rest of the page is a drawing of a cat.",
        "'She turned. He turned. They had both turned, and could no longer see each other.'",
        "A hundred and ninety sheets, and on all of them, very neatly, the title." } },
    { "Leaf through the order book", {
        "Room nine: six eggs, one spoon.\nRoom nine: a second spoon.\nRoom nine: never mind.",
        "Every night at three, from the top storey, a glass of milk and the evening paper of a different town." } },
    { "Read the foreman's list", { "Wallpaper: wrong.\nTaps: right, but swapped.\nGhost: tell plumber.", "Pull out all of it. Put half of it back. Do not say which half." } },
    { "Look under the sheet", { "A gilt chair with three legs and a label: FOURTH LEG IN DRAWER. There is no drawer.", "A desk with somebody's elbow marks worn into it, and in the top of it a name cut small.", "Another sheet. Under that one, a mirror, and you jump." } },

    // ---- the cheap hotel
    { "Read what is scratched in the wall", {
        "GOING HOME SATURDAY\n\nThe word Saturday has been cut four times, one under another.",
        "Forty strokes, crossed in fives. Then a small drawing of a door.",
        "THE TAP KNOWS MY NAME",
        "If you find a brown shoe it is mine. - R., bed by the window" } },
    { "Pull out a paper from before the war", { "Hats are down to two. A lion has been seen in the park and turned out to be a rug. The weather will be fair." } },
    { "Read the notice about lice", { "WE HAVE NONE. If you have some they are yours. Boil everything." } },
    { "Read letters nobody came for", { "'Dear Tom, we have kept your room. Your father does not say so but he painted it. Write if only a card.' The stamp is eleven years old. Somebody has opened it, read it, and closed it again with care." } },
    { "Look in the book of who owes", { "Third floor back: nine weeks. Beside it: 'fixes the boiler'.\nFourth front: two weeks. Beside it: 'sings'. The nine weeks are forgiven. The two are not." } },
    { "Go through a dead man's suitcase", { "A clean shirt. A medal. A photograph of a girl on a pier, and the same girl, old, on the same pier. Forty dollars pinned inside a sock with a note: FOR THE TROUBLE. You close it again." } },
    { "Read the inspector's paper", { "Exits: one, of two.\nBuckets of sand: full of cigar ends.\nRemarks: the lady offered me soup. PASSED." } },
    { "Look at the rings of lost birds", { "Eleven little rings on a nail. The birds flew in from other roofs and stayed. He has written to all the owners. Two answered. Both said: keep him." } },
    { "Read the rules of the roof", { "No washing on Sundays.\nNo sleeping by the edge.\nThe pigeons were here first." } },
    { "Look at what is drying", { "Six shirts with no collars and a collar with no shirt." } },
    { "Read the notices", { "Hot water 6 to 7. No cooking in rooms. We can smell it. What is it? It smells good." } },
    { "Borrow a book with no end", { "The last forty pages went to light the stove. Everyone in the house has written how they think it ends, on slips, and put them in. You like the one with the horse." } },

    // ---- the newspaper
    { "Read what comes over the wire", {
        "BULLETIN - BULLETIN - CORRECTION - NO BULLETIN",
        "... FERRY LATE STOP PASSENGERS SINGING STOP SEND PHOTOGRAPHER WHO CAN SWIM ...",
        "... SHARES FELL STOP THEN GOT UP STOP LOOKED ROUND STOP ...",
        "... THE MINISTER DENIES IT STOP HE WAS NOT ASKED YET STOP ..." } },
    { "Read tomorrow's front page", { "MAYOR TO OPEN BRIDGE\n\nUnder it, held in place by a coffee cup, another one: BRIDGE OPENS, MAYOR IN IT." } },
    { "See where the paper has somebody", { "Pins from here to the ice. One of them has been stuck back so often that there is a hole where the town was. The label says: Pym - ALIVE?" } },
    { "Look over a year of Sundays", { "Fifty-two covers. Forty have a cat somewhere. The other twelve sold badly." } },
    { "Try on a hat", { "It says PRESS in the band. You feel that somebody ought to answer you." } },
    { "Ask what the stars say", { "TODAY: Somebody tall will tell you something short.\n\nThe column is written by a man from the shipping desk, who does all twelve before lunch." } },
    { "Look up the results", { "Harriers 3, Mechanics 3. After extra time: harsh words 2, teeth 1." } },
    { "Study the runners at Aldermoor", { "Two-thirty: PAPER MOON, SECOND WIFE, OLD REGRET, and MIGHT. Beside MIGHT, in pencil: won't." } },
    { "Read the lost and found", { "LOST, a parrot, green, swears in two languages.\nFOUND, a parrot. Please, please come." } },
    { "See how many were sold", { "A red line, up and up, then off a cliff. At the top of the cliff: 'we printed the truth about the milk'." } },
    { "Read the best letters of the year", { "'Sir, I have read your paper for fifty years and I have never once agreed with it. Kindly renew.'" } },
    { "Look at the covers", { "A man, a woman, a fast car, a slow fuse. The same man is the murderer on six of them. He sits in the art department." } },
    { "Look at those who died owing", { "Forty obituaries, framed, each with a small bill clipped to the corner. The biggest is for lunch." } },
    { "Read the paper that failed", { "THE GOOD NEWS. It ran for nine days. On the tenth nothing good had happened.", "THE AFTERNOON MORNING. Nobody could say when to buy it.", "THE TRUTH, four pages. On the last one: 'To be continued.'" } },
    { "Read the great front pages", { "WAR. PEACE. WAR. PEACE, PROBABLY. And one, bigger than all of them: SNOW." } },
    { "Look at the first press", { "Iron, a lever, a bed the size of a tea tray. It did two hundred an hour if both sons came. One lost a finger and became the editor." } },
    { "Read the first number", { "Price: one cent, or an egg. In it, a fire, a wedding and an apology for the last number, although there was none." } },
    { "Guess which one is the copy", { "You point at the left one. The old man shakes his head. You point at the right one. He shakes his head. 'We sold it,' he says." } },
    { "Turn the world", { "It squeaks at the equator. Somebody has marked an island in ink that is not on any other globe, and written: LEAVE ME HERE." } },
    { "Read the pages on the wall", { "Tomorrow, column by column. There is a white hole on page one with a cross in it, and round the cross, in four hands: WHAT GOES HERE?" } },
    { "Read a page as it goes by", { "You get three words before it is gone. 'Widow', 'accordion', and 'again'." } },
    { "Read a plate backwards", { ".GNINROM SIHT DEID EH\n\nIt is warmer than you expected." } },
    { "Look through the ground glass", { "The room hangs in there upside down and in better colours. A small man walks across the ceiling. It is you, or the porter." } },
    { "Sign for a camera", { "One camera, two lenses, a strap. RETURNED: a line of signatures, and then a line that says only 'river'." } },
    { "Look at the pictures of the week", { "A fire, a bride, a horse on a tram. In all three, at the edge, the same man with a paper bag." } },
    { "Look at the man in the hat", { "You have seen him before. He is in the picture of the fire, too, and that was in another town." } },
    { "Look for the street with no name", { "A photograph of a corner. No sign, no number, a lamp. On the back: 'forty people have written to say it is theirs'." } },
    { "Open an envelope of clippings", {
        "He was born, he sold umbrellas, he was in a boat, he was in court about the boat. Then nothing for thirty years. Then a rose.",
        "Every mention of the word 'soup' in nineteen years. Nobody remembers who asked.",
        "A bridge, from the first drawing to the last bolt, and between them eleven funerals, small print.",
        "The envelope says CONFIDENTIAL. In it is another envelope. It says I TOLD YOU." } },
    { "Ask for an old story", { "She does not look it up. She shuts her eyes and says: 'June, a Tuesday, page nine, under the corsets.' It is there." } },
    { "Look under your own name", { "There is an envelope. There is nothing in it. It is not new." } },
    { "Look for that song", { "You hum it. He listens with his head on one side, walks forty metres of shelf and pulls out one. It is the other side of it that you meant." } },
    { "Ask for an old programme", { "A folded sheet, gone soft. Two names in it became famous. The one with the cross beside it was better than both." } },
    { "Read the part nobody wants", { "MAN AT DOOR: 'Telegram.'\n\nIn the margin, from many hands: more sorrow. Less. With an accent. Without the door." } },

    // ---- the studio
    { "Point at the rain", { "Behind you there is only a green wall. On the small screen you stand in front of a storm the size of a country and point at somebody's wedding." } },
    { "Look what one could win", { "A car, a mink, a week by the sea. The car has no engine; it would be heavier to push about." } },
    { "Read tonight's running order", { "8:00  Good evening\n8:02  The dog\n8:09  Apology for the dog\n8:12  Song" } },
    { "Look for the join in the bricks", { "There, by the drainpipe. The wall is canvas, and on the back of it is another wall, from another street, where it is summer." } },
    { "Shake the bear by the paw", { "It is warm, and it says 'Mind the zip, love' in a woman's voice." } },
    { "Read the labels sewn in the collars", { "'Queen, 2nd act.' Crossed out. 'Nun.' Crossed out. 'Queen, stouter.'", "Eleven names, one under another. The coat has worked more than any of them." } },
    { "Try being a redhead", { "It itches. But somebody in the mirror has begun to have opinions." } },
    { "See what a minute costs", { "At noon: a bicycle. At six: a car. At eight: a house. At three in the morning: a sandwich, and they will read it out themselves." } },
    { "Read the note on the chair", { "'Clap when he looks at you. Do not clap when he looks past you. If he falls it was meant.'", "'Reserved for the mother.' It does not say whose." } },
    { "Read who came second", { "A wall of silver plates. Under each: 'It was very close.' Under one: 'It was not.'" } },
    { "Look what is on this season", { "A doctor. A lawyer. A doctor who is a lawyer. A horse." } },

    // ---- the hospital
    { "Read how to use crutches", { "YOU AND YOUR KNEE\n\nIt bends one way. If yours bends two, go to the desk.\n\nCrutches first, then the bad leg, then the good one. Going down, the other way about. On ice: do not." } },
    { "Read what to do about a cough", { "Is it dry? Is it wet? Has it a name?\n\nHoney for three days. After that, us." } },
    { "Hold a film up to the light", { "A hand, a hip, somebody's lunch. On the last one a ring where a ring should not be." } },
    { "Read the pressure", { "The needle stands in the green, trembling. A card beside it: IF IN THE RED, NOT YOUR FAULT. RUN." } },
    { "Look down the microscope", { "Small round things, minding their business. Then one of them stops, and you could swear that it looks up." } },
    { "Read the label on the dish", { "SAMPLE 16: tea.\n\nUnder it, in another hand: who brought tea?" } },
    { "Read whose blood it is", { "Eight shelves of small red bags, by letter. A note on the door: O IS LOW. ASK THE TALL PORTER, HE ALWAYS SAYS YES." } },
    { "Read the names on the drawers", { "Numbers, mostly. On one a name, and beside it, in chalk, a flower. Somebody down here does that for those whom nobody asked about." } },
    { "Light a candle for somebody upstairs", { "You light one. There are eleven already, and one of them is nearly down. You move it nearer to yours." } },
    { "Look up what you think you have", { "You have it. You also have the one above it, and the one on the next page, which only cows get." } },
    { "Look under the cloth", { "A jaw on a stand, with a full set of teeth and a hat that the students have given it. It is for practice." } },
    { "Read what the founder died of", { "'He tasted everything himself, so as to be sure. In the end he was sure.'" } },
    { "Read the label on the jar", { "A swallowed thing: one button, brass. The boy lived to be a general and asked for it back.", "ITEM 9: a saw. ITEM 10: the same saw, after. The patient lived to be ninety and never spoke of it." } },
    { "Count the fish", { "Seven. No, eight. The large one comes over, looks at you, and you have to begin again.\n\nFEED ONCE A DAY. THEY WILL TELL YOU OTHERWISE." } },
    { "Borrow something to read", { "'The Lighthouse Mystery'. The last page is missing, and somebody has written in pencil: it was the keeper.", "A seed catalogue, well thumbed. The carrots have been given marks out of ten.", "Half a romance. The other half is in the next ward, and they do not lend it." } },
    { "Read a leaflet on what comes next", { "BEFORE YOU GO HOME\n\nTake them with water. Take the blue ones first. If you see blue ones that we did not give you, take none.", "You will be tired. You will be cross. Then one morning you will be hungry, and that is it: you are well." } },
    { "Read the board of beds", { "A line for each, a name, a day. Four of them have been wiped and written so often that the board is grey there. At the foot: HOME TODAY, and three names, underlined twice." } },
    { "Read a story out loud", { "'... and the crane bent down, and asked the small tower what it wanted to be. A house, said the tower. You have to stand still for that, said the crane.'\n\nThree children have moved nearer. One is asleep." } },
    { "Read the label on the smallest leg", { "'For Annie. Next one in the spring: she grows.' Somebody has put a sock on it with a boat." } },

    // ---- where people live
    { "Look through the letters", { "Two bills, a card from a lake, and a letter for somebody who lived here before and was, it seems, very much loved.", "A seed catalogue, a summons, a drawing of a dog. The dog is signed.", "One envelope, with no stamp: 'We can hear you dance. It is lovely. Could it be earlier?'" } },
    { "Read what lies on the desk", { "A list: milk, thread, tell him.\n\nThe first two are crossed out.", "A page of sums that come out short, and then the same sums again with a cheaper rent.", "'To whom it may concern' - and then nothing, eleven times.", "A map of a small island, a timetable of boats, and a calendar with one day ringed." } },
    { "Read the lease on the floor", { "Clause 9: no birds. Clause 10: no instruments. Clause 11: no instruments that sound like birds. Somebody lived here with a flute." } },
    { "Look at what the police have marked", { "A chalk line round where a chair stood. A number beside a cup. The number is 4. You look for 1, 2 and 3 and wish you had not." } },
    { "Read the names on the boxes", { "WINTER. KITCHEN. HIS. KITCHEN AGAIN. DO NOT OPEN BEFORE THE CHILDREN ARE ASLEEP." } },
    { "Look at the children's drawings", { "The house, with everybody at a window. They have counted: every window is right, and on the roof stands the super, as big as the tank." } },
    { "Take a book from the shelf", { "A cookbook that falls open at one page. The page is mostly butter.", "'To Ida, from the whole stair.' It is an atlas. She never went further than the river.", "A novel with a bus ticket at page 40. It has been at page 40 for a long time." } },
    { "Look over the board of keys", { "Every flat has its hook. On 6C there are two keys and a bit of red wool, on 9A none at all, and a card: SHE NEVER LOCKS." } },
    { "Read the list of repairs", { "4B drips.\n7A drips on 6A.\n6A says it is 7A.\n7A says it is God.\n\nBoiler: spoken to." } },
    { "Read the tenants' notices", { "MEETING on the heat. Bring a coat.\n\nFOUND one boot.\n\nWHOEVER TAKES THE EGGS: we know, and we should like you to come to breakfast." } },
    { "See what is on tonight", { "Cards in the library. A film in the small room, the one with the ship. The ship does what it did last week." } },
    { "Read yesterday's paper", { "Somebody has done the crossword in ink and got it wrong with great confidence.", "It has been ironed. There is still a warm smell to it. The news is cold." } },
    { "Look at the game of chess", { "White has a queen, two rooks and the better chair. Black has all the time in the world.", "Nobody has moved for a quarter of an hour. One of them may be asleep. It is his move." } },
    { "Read the rules of the house", { "Residents do not run, shout, or speak of money in the lift. Trade by the side door. Dogs may be taller than the desk but not than the doorman." } },
    { "Read the notes in the margin of the score", { "'Slower.' 'Slower.' 'No.' And at the hard place, in a child's hand: 'you can do it mama'." } },
    { "Turn over the papers on the table", { "A guest list with two names struck out, and one of them written in again by somebody else." } },
    { "Read the little cards in the cases", { "'Bird, stone, very old.'\n'Bird, stone, very old, bought as such.'\n'Bird. My grandson made it.'" } },
    { "Look at the picture on the easel", { "It is the view from this window, but the tower in the middle is missing. When you look up, you see why: it is prettier so." } },
    { "Follow the red line across the map", { "Down a river, over a pass, out along a coast, and home. At the far end a date, and 'it rained, and we did not mind'." } },
    { "Go through half a year's letters", { "Invitations, all of them declined. At the bottom one accepted, with a flower drawn on it, for a day that is long past." } },
    { "Unroll the architect's drawings", { "The storey you stand on, with a room that is not here. You count the windows from inside and from the drawing. There is one too many." } },

    // ---- the lofts and the garment floors
    { "Look at the dress nobody has seen yet", { "Green, cut on the slant, and pinned to it: 'If I see this in a window before March I shall know who.'" } },
    { "Read who is looking for hands", { "BUTTONHOLES, two girls, good light.\nPRESSER, must not faint.\nCUTTER, own shears, sober until six." } },
    { "Look for the right red", { "Forty reds on a ring. Brick, plum, blood, fox. The slip says: 'like the last one but happier'." } },
    { "Read who is late with what", { "Sleeves: Monday.\nCollars: Monday.\nWhich Monday: see me." } },
    { "See yourself in sable", { "You look like money that somebody is looking for. It is heavier than it seems, and it smells of cold." } },
    { "Look over next winter's drawings", { "Long, thin ladies without feet. On the last sheet one has been given feet, boots and a sandwich. It is by far the best." } },
    { "Read the strike resolution", { "'Resolved: that a window is not a luxury.' Two hundred names, a third of them crosses. The windows date from the month after." } },
    { "Read the notice to let", { "WHOLE FLOOR. Light on three sides. Power. Last tenant: hats. Reason for leaving: hair." } },

    // ---- the building site
    { "Read the list of what is wrong", { "Door 9 opens on door 10.\nTap marked H is C.\nTap marked C is nothing.\nDraught: find it." } },
    { "Read which colour goes where", { "'Dove' in the halls. 'Oyster' in the rooms. They are the same tin." } },
    { "Read what the plasterer wrote on the wall", { "'If you read this the wall is off again. What was wrong with it? J.'" } },
    { "Find the bathroom on the drawing", { "There are two on the drawing. You are standing in one of them. It is a stair." } },
    { "Read the chalk on the core", { "UP 4'6. Then: NO. Then: 4'9. Then, very large: ASK SOMEBODY." } },
    { "Find your window in the model", { "The trees are of sponge. You find the storey, you find the window, and behind it somebody has glued a very small person looking for theirs." } },
    { "Feel the marble", { "Cold, smooth, and a little too light. You knock. It is a very good piece of paper." } },
    { "Choose a colour you will regret", { "Ember, Rust, Old Fox, Barn, Embarrassed. You choose Barn." } },
    { "Read the drawing of the storey you stand on", { "Sheet 114 of 380. A stair is drawn, crossed out, and drawn again an inch to the left. Beside it: SORRY." } },
    { "Read what the beam will carry", { "NINE TONS. Under it, in chalk: AND FRANK." } },
    { "Read the rules of the site", { "1. Hat.\n2. Hook on.\n3. Nothing falls that you are not holding.\n4. If it falls, shout.\n5. If you fall, shout sooner." } },
    { "Read when it was to be finished", { "Spring. Crossed out: autumn. Crossed out: spring. Under it somebody has drawn a snowman." } },
    { "Read the drawing under the brick", { "The wind has had one corner of it. What is left shows a door, and an arrow, and the words 'or else'." } },
    { "Read the chalk marks on the steel", { "B-19 NORTH, THIS END UP. On the other end: THIS END UP." } },
    { "Read how long it must set", { "Poured Tuesday. DO NOT WALK. In the middle, going away from you, the prints of a cat." } },
    { "Read how high it is going to be", { "Forty more than this. A man with a pencil has added: 'and then the flag'. Up here nobody laughs at it." } },
};
}

const char* towerLeaf(const std::string& prompt, uint32_t seed) {
    for (const Leaf& l : kLeaves) {
        if (prompt != l.prompt) continue;
        int n = 0;
        while (n < 4 && l.text[n]) ++n;
        return l.text[(seed ^ seed >> 13) % (uint32_t)n];
    }
    return nullptr;
}

} // namespace pm
