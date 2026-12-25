// NySignsTrade.cpp - the trades of the town and the names over their doors.
#include "NySignsTrade.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {

const std::vector<Trade>& trades() {
    using M = Make; using L = Look; using T = Tube; using D = Dress; using G = Goods; namespace h = hue;
    constexpr unsigned F = Fine, P = Plain, O = Poor, W = Works, S = Theatre, A = Everywhere;
    static const std::vector<Trade> all = {
        // ---- bread, meat and greens ----
        { "bakery", M::Painted, L::Slab, h::cream, h::wine, T::None, D::Bread, G::Board, F | P | O, .1f, "BAKERY",
            "FRESH AT SIX|NO SEEDS SUNDAY|RYE  PLAIN  SEEDED",
            u8"Harbor Crust|Early Riser|Miller & Daughter|i:Forno Bellini|i:Panificio Sorrentino|s:La Espiga Dorada|s:Pan de Abuela|d:Zuckerbrot|r:\u0425\u041B\u0415\u0411 Orlov|p:Piekarnia Zielinski|f:Boulangerie Marchand|k:\uBE75\uC9D1 Haneul|c:\u65E9\u5B89 Bakery" },
        { "pastry shop", M::Gilt, L::Script, h::pink, h::gold, T::None, D::Cakes, G::Tables, F | P | S, .3f, "PASTRY",
            "WEDDING CAKES|COFFEE  CANNOLI|BY THE BOX",
            u8"Sweet Hesper|The Third Slice|i:Pasticceria Lauro|i:Dolce Marinella|f:Aux Deux Cerises|f:Chez Odile|g:Melissa Pastry|a:Pistachio House|d:Konditorei Lindner|s:Dulce Mar\u00EDa" },
        { "butcher", M::Enamel, L::Heavy, h::white, h::red, T::Pig, D::Hams, G::None, P | O | W, .05f, "MEATS", "PRIME CUTS|SAUSAGE MADE HERE|WE KNOW THE FARMER", u8"Hollis Prime Meats|Block & Cleaver|Dunmore's|i:Macelleria Tosi|p:Kowalczyk Kie\u0142basa|d:Metzger Brandt|s:Carnicer\u00EDa El Toro|a:Salim Halal Meats|r:\u041C\u042F\u0421\u041E Gurov|c:\u725B\u8089 Wing Tai" },
        { "fish market", M::Painted, L::Wide, h::navy, h::white, T::Fish, D::Fish, G::Fish, P | O | W, .05f, "FISH",
            "CAUGHT LAST NIGHT|OYSTERS|CLAMS BY THE DOZEN",
            u8"Fathom & Sons|The Honest Cod|Low Tide Fish|i:Pescheria Gallo|g:Aegean Catch|s:Mariscos Veracruz|c:Lucky Carp|v:C\u00E1 V\u00E0ng|f:La Mar\u00E9e Haute|e:Pier Eleven Seafood" },
        { "greengrocer", M::Painted, L::Brush, h::green, h::yellow, T::None, D::Fruit, G::Fruit, A, .3f, "FRUIT & VEGETABLES",
            "RIPE TODAY|2 FOR 1 PEARS|HERBS  NUTS  FIGS",
            u8"Green Corner|Four Seasons Produce|Orchard to Avenue|i:Frutta Bonanno|k:Haneul Farm|s:Frutas Mendoza|a:Bekaa Garden|c:\u7530 Green Field|e:Peach & Pear|g:Kypos Produce|n:Mango Junction" },
        { "corner grocery", M::Box, L::Heavy, h::yellow, h::red, T::None, D::Shelves, G::Fruit, P | O | W | S, 1.0f, "DELI GROCERY",
            "OPEN 24 HOURS|COLD BEER|HOT COFFEE|ATM INSIDE|SANDWICHES",
            u8"Sunny Side Deli|Two Brothers Deli|Night Owl Grocery|Avenue Gourmet|Star Corner Deli|s:Bodega La Uni\u00F3n|s:Mi Barrio Grocery|s:El Gato Negro|a:Yemen Star Deli|a:Blue Crescent Deli|k:Morning Dew Market|e:24 Karrot Market" },
        { "delicatessen", M::Neon, L::Narrow, h::black, h::cream, T::None, D::Hams, G::Board, P | O | S, .7f, "DELICATESSEN", "PICKLES|HOT PASTRAMI|SOUP TODAY|HALF SOUR  FULL SOUR", u8"Blumfeld's|Grossman & Lowe|Mustard Street Deli|Rye Society|d:Appel & Nadel|d:Feinschmecker|r:Odessa Delicatessen|p:Delikatesy Wanda|e:The Tall Sandwich|e:Zweig Brothers" },
        { "cheese shop", M::Gilt, L::Roman, h::navy, h::gold, T::None, D::Shelves, G::Board, F | P, .05f, "CHEESE",
            "TASTE FIRST|CUT TO ORDER|GOAT  SHEEP  COW",
            u8"The Rind|Wheel & Wedge|Cave No. 9|f:Fromagerie Aubert|i:Latteria Romana|e:Culver Dairy|d:K\u00E4sehaus Emmer|e:Blue Vein" },
        { "candy store", M::Channel, L::Script, h::pink, h::white, T::Lips, D::Jars, G::Gum, F | P | S, .3f, "CANDY",
            "FUDGE|TAFFY  BRITTLE|ONE FOR THE ROAD",
            u8"Sugar Lantern|The Humbug Jar|Penny Whistle Sweets|Miss Tansy's|Rock & Toffee|i:Confetteria Rosa|e:Sweet Nothing|s:Dulcer\u00EDa Lupita|e:Gumdrop Alley" },
        { "ice cream parlour", M::Neon, L::Script, h::teal, h::pink, T::Cone, D::Curtain, G::Tables, F | P | S, .6f, "ICE CREAM",
            "22 FLAVORS|EGG CREAMS|DOUBLE SCOOP",
            u8"Polar Parlor|Scoop Dreams|The Melting Point|i:Gelateria Neve|i:Gelato Amalfi|s:Helados Paloma|e:Cold Comfort|e:Drip|a:Dondurma Palace" },
        { "chocolate shop", M::Gilt, L::Didone, h::timber, h::gold, T::None, D::Cakes, G::None, F, .1f, "CHOCOLATE",
            "MADE UPSTAIRS|TRUFFLES|BITTER  SWEET",
            u8"Maison Cacao|Delphine Chocolates|f:Noir et Fils|d:Schokoladen Engel|e:Cocoa & Co.|e:The Dark Bean|e:Truffle Hunter|f:L'Amande" },
        { "coffee house", M::Painted, L::Grotesk, h::iron, h::white, T::Cup, D::Curtain, G::Tables, A, .4f, "COFFEE",
            "ROASTED HERE|ESPRESSO|NO HURRY|FLAT WHITE  LONG BLACK",
            u8"Second Cup of the Day|Grounds for Hope|Steam & Saucer|Slow Pour|Idle Hours|i:Caff\u00E8 Meridiana|i:Bar Torino|e:The Daily Grind & Bean|a:Beirut Beans|e:Black Kettle|e:Loft Coffee|n:Monsoon Roasters" },
        { "tea house", M::Painted, L::Deco, h::green, h::cream, T::Cup, D::Jars, G::None, F | P, .2f, "TEA",
            "LEAF NOT DUST|JASMINE  OOLONG|BY THE OUNCE",
            u8"\u91D1\u5C71\u8336 Gold Mountain Tea|\u7389\u6797 Jade Forest|Willow Pattern|Steep Hill Tea|j:Sencha Room|e:Two Lumps|n:Assam & Sons|c:Cloud Leaf Tea" },
        // ---- sitting down to eat ----
        { "pizzeria", M::Neon, L::Heavy, h::red, h::white, T::Pizza, D::Curtain, G::Board, A, .9f, "PIZZA",
            "BY THE SLICE|BRICK OVEN|WHOLE PIES|GARLIC KNOTS",
            u8"i:Pizzeria Vesuvia|i:Nonna Carmela's|i:Fratelli Bruno|i:Da Peppe|e:Fold It Pizza|e:Slice of Seventh|i:Mezzaluna|e:Big Wheel Pizza|i:Napoli Notte|e:Original Tony's Cousin" },
        { "Italian restaurant", M::Gilt, L::Script, h::bottle, h::gold, T::None, D::Curtain, G::Tables, F | P | S, .6f, "RISTORANTE",
            "PASTA FATTA IN CASA|VINO|FAMILY STYLE",
            u8"i:Trattoria Gemma|i:Osteria del Ponte|i:Villa Serena|i:La Lanterna Rossa|i:Il Cortile|i:Zia Filomena|i:Ristorante Aldo|i:Due Leoni|i:Taverna Lucana" },
        { "Chinese restaurant", M::Channel, L::Heavy, h::red, h::yellow, T::Dragon, D::Curtain, G::None, P | O | S, .8f, "NOODLES & RICE",
            "DIM SUM|LUNCH SPECIAL|TAKE OUT|ROAST DUCK",
            u8"c:\u91D1\u9580 Golden Gate House|c:\u5927\u6771 Great East|c:\u660E\u6708 Bright Moon|c:\u5929\u5929 Every Day Noodle|c:\u5E73\u5B89 Peace Garden|c:Double Lantern|c:Jade Pavilion|c:Nine Dumplings|c:\u5C0F\u7C73 Little Rice|c:Silver Carp Palace" },
        { "Korean restaurant", M::Channel, L::Wide, h::black, h::orange, T::Noodles, D::Curtain, G::None, P | O | S, .8f, "KOREAN KITCHEN",
            "BARBECUE|HOT STONE RICE|OPEN LATE",
            u8"k:\uC11C\uC6B8 \uC2DD\uB2F9 Seoul Kitchen|k:\uC2DD\uB2F9 Han River|k:Bibim House|k:\uB5A1 Rice Cake Row|k:Charcoal Garden|k:Jeju Table|k:Mapo Grill|k:Three Sisters Kitchen" },
        { "Japanese restaurant", M::Painted, L::Light, h::iron, h::white, T::Fish, D::Curtain, G::None, F | P | S, .6f, "SUSHI & SAKE",
            "OMAKASE|TEN SEATS|SAKE", u8"j:Kitsune|j:Kimura|j:Tsuki Sushi|j:Umi no Ie|j:\u65E5\u672C\u9152 Sake Room|j:Little Kyoto|j:Kawa Ramen|j:Hachi" },
        { "taqueria", M::Painted, L::Brush, h::orange, h::white, T::Palm, D::Curtain, G::Board, A, .8f, "TACOS",
            "AL PASTOR|TAMALES  ELOTE|SALSA THAT BITES",
            u8"s:Taquer\u00EDa Oaxaca Sol|s:La Perla Negra|s:Tres Hermanos|s:El Farolito Azul|s:Cocina Do\u00F1a Inez|s:Puebla Chiquita|s:Tacos El Rayo|s:La Chinampa|e:Lime & Smoke" },
        { "Caribbean kitchen", M::Painted, L::Heavy, h::yellow, h::green, T::Palm, D::Curtain, G::None, P | O | W, .6f, "JERK & ROTI", "OXTAIL FRIDAY|PATTIES|GINGER BEER", u8"Island Breeze Kitchen|Miss Pearl's Pot|Kingston Corner|Coconut Grove Roti|s:Lech\u00F3n del Rey|s:Sabor de San Juan|f:Ti Kay Lakay|e:Trade Wind" },
        { "Greek diner", M::Neon, L::Narrow, h::steel, h::red, T::Cup, D::Curtain, G::None, A, 1.0f, "DINER", "BREAKFAST ALL DAY|BOTTOMLESS CUP|COUNTER SERVICE", u8"g:\u0391\u0398\u0397\u039D\u0391 Diner|g:Mykonos Star Diner|e:The Silver Spoon|e:Chrome Horse Diner|e:Moonbeam Diner|g:Olympus Coffee Shop|e:Eggs & Elbows|e:Route Nine Diner|e:Neon Fork" },
        { "Indian restaurant", M::Channel, L::Script, h::violet, h::gold, T::Star, D::Curtain, G::Board, P | O | S, .6f, "TANDOOR", "CURRY LUNCH|DOSA|SWEETS", u8"n:Saffron Gate|n:Tamarind Tree|n:Bombay Lantern|n:Madras Masala|n:Lotus & Lentil|n:Punjab Junction|n:Cardamom Hill|n:Dosa Darbar" },
        { "Vietnamese kitchen", M::Box, L::Grotesk, h::green, h::white, T::Noodles, D::Curtain, G::Chairs, P | O, .5f, "PHO",
            "BANH MI|ICED COFFEE|BIG BOWL", u8"v:S\u00F4ng Xanh|v:Saigon Alley|v:Hanoi Corner|v:B\u00E1nh M\u00EC Mai|v:Basil & Bone|v:Lotus Pond" },
        { "Polish kitchen", M::Painted, L::Slab, h::white, h::red, T::Rooster, D::Curtain, G::Board, P | O, .2f, "PIEROGI",
            "SOUP OF THE DAY|BORSCHT|POTATO  CHEESE  PLUM",
            u8"p:Pierogarnia Basia|p:U Babci Heleny|p:Stara Chata|p:Krak\u00F3w Kitchen|r:\u041F\u0415\u041B\u042C\u041C\u0415\u041D\u0418 Mischa|r:Samovar Tea Room|e:Dumpling Hour" },
        { "Levantine grill", M::Painted, L::Deco, h::teal, h::cream, T::Moon, D::Curtain, G::Tables, A, .7f, "GRILL",
            "FALAFEL|LAMB ON THE SPIT|MINT TEA",
            u8"a:Cedar & Coal|a:Damascus Gate Grill|a:Zaytun|a:Anatolia Grill|a:The Olive Press|a:Aleppo Kitchen|a:Bosphorus|a:Sesame Corner Grill|e:Fig & Flame" },
        { "steak house", M::Gilt, L::Slab, h::wine, h::gold, T::Horse, D::Curtain, G::None, F | S, .7f, "STEAKS & CHOPS",
            "DRY AGED|SINCE THE OLD PIER|JACKETS WELCOME",
            u8"The Brass Rail Chophouse|Garrick's|Old Ledger|Hudson Beef Club|The Porter|Marlowe & Finch|Sixteen Ounce|Oak & Ember" },
        { "burger counter", M::Channel, L::Heavy, h::red, h::yellow, T::None, D::Curtain, G::Board, A, 1.0f, "HAMBURGERS",
            "FRIES|SHAKES|DOUBLE  TRIPLE  MERCY",
            u8"Smash Hour|Patty Melt Pete|Stack & Sons|Big Dill|Bun Appetit|Griddle King|The Short Order|Flat Top" },
        { "chicken shop", M::Box, L::Heavy, h::red, h::white, T::Rooster, D::Curtain, G::None, P | O | W, 1.0f, "FRIED CHICKEN", "WINGS|8 PIECES|HOT OR HOTTER", u8"Golden Drumstick|Cluck Avenue|Henny's|Crispy Crown|s:Pollo Rico Rico|k:Crunch Seoul|e:The Other Wing" },
        // ---- a drink ----
        { "bar", M::Neon, L::Narrow, h::bottle, h::gold, T::Mug, D::Bottles, G::None, A, 1.0f, "BAR", "HAPPY HOUR 4 TO 7|BEER ON TAP|POOL TABLE", u8"The Crooked Nail|Dooley & Quinn|Last Round|The Lamplighter|Harp & Hound|McGarrity's|The Blind Pilot|Barnacle Bill's Sister|The Wrong Door|The Snug|Corner Pocket|Fourth Rail" },
        { "cocktail lounge", M::Neon, L::Deco, h::black, h::pink, T::Cocktail, D::Curtain, G::None, F | S | P, 1.0f, "COCKTAILS",
            "LADIES INVITED|PIANO NIGHTLY|RING THE BELL",
            u8"The Velvet Hour|Blue Parrot Room|Club Mirage|The Gilded Olive|Stardust Lounge|Copper Room|Midnight Oil|s:Tropicala|f:Le Perroquet|e:The Understudy" },
        { "jazz club", M::Neon, L::Script, h::navy, h::pink, T::Sax, D::Curtain, G::Board, P | O | S, 1.0f, "JAZZ",
            "THREE SETS NIGHTLY|TWO DRINK MINIMUM|DOWN THE STAIRS",
            u8"The Low Note|Basement Blue|Half Past Midnight|Smoke & Brass|The Spotlight Cellar|Club Cadenza|Minor Seventh|Ruby Carter's" },
        { "wine and liquor", M::Neon, L::Heavy, h::wine, h::white, T::Crown, D::Bottles, G::Barrels, A, .7f, "WINES & LIQUORS",
            "CHILLED|CASE DISCOUNT|MUST BE 21",
            u8"Avenue Wines & Spirits|Cork & Barrel|Red Door Liquors|The Tipsy Grape|Bottle Imp|f:Cave Laurent|i:Enoteca Falco|s:Licorer\u00EDa Real|c:\u9152\u5E97 Lucky Spirits|e:Harvest Moon Wines" },
        // ---- to wear ----
        { "tailor", M::Gilt, L::Roman, h::navy, h::gold, T::Scissors, D::Dolls, G::None, F | P | O, .05f, "TAILOR", "ALTERATIONS|SUITS TO MEASURE|READY WEDNESDAY", u8"A. Pinkhasov Tailor|Measure Twice|Levin & Lazar|i:Sartoria Conti|i:Ago e Filo|c:Wing Fat Tailor|e:Needle & Thimble|e:Bespoke on Third|g:Raftis the Tailor|e:Mr. Hem" },
        { "dress shop", M::Channel, L::Didone, h::white, h::black, T::None, D::Dolls, G::Rack, F | P | S, .1f, "DRESSES",
            "NEW THIS WEEK|EVENING WEAR|SALE",
            u8"Odette|Violet Hour|Clara Winslow|Hem & Hawthorne|f:Mademoiselle Lys|f:Petite Avenue|i:Moda Vittoria|s:Vestidos Alma|e:Second Act|e:The Blue Hanger|e:Juniper Lane" },
        { "bridal shop", M::Gilt, L::Script, h::cream, h::wine, T::None, D::Dolls, G::None, F | P | O, .05f, "BRIDAL",
            "BY APPOINTMENT|VEILS|TUXEDO HIRE",
            u8"Forever Yours Bridal|Lace & Promise|The White Aisle|s:Novias Esperanza|i:Sposa Bella|e:Orange Blossom|p:Suknie Marzenie|e:Something Borrowed" },
        { "hat shop", M::Painted, L::Slab, h::iron, h::cream, T::Hat, D::Hats, G::None, F | P, .05f, "HATTERS", "BLOCKED & CLEANED|FELT  STRAW  FUR", u8"Dolloway Hats|Brim & Crown|The Mad Milliner|Tilt|Feather & Felt|Bowler Brothers|f:Chapeau Colette|s:Sombreros Rivera" },
        { "shoe shop", M::Channel, L::Wide, h::red, h::white, T::Shoe, D::Shoes, G::None, A, .1f, "SHOES", "NARROW & WIDE|BOTH FEET ONE PRICE|BOOTS",
            u8"Treadwell Shoes|Heel & Sole|Happy Feet|Cobbler's Daughter|i:Calzature Morelli|s:Zapater\u00EDa Luna|e:Left & Right|e:Walk This Way Up|f:Pas de Deux|e:Barefoot No More" },
        { "shoe repair", M::Painted, L::Heavy, h::yellow, h::black, T::Boot, D::Shoes, G::None, P | O | W, .05f, "SHOE REPAIR", "HEELS WHILE U WAIT|KEYS CUT|SHINE", u8"Drago Shoe Repair|Quick Heel|Last Resort Cobblers|r:\u0420\u0415\u041C\u041E\u041D\u0422 \u041E\u0411\u0423\u0412\u0418 Misha|i:Risuola Pronto|e:New Soles for Old|e:Awl & Hammer|g:Stavros Shoe Hospital" },
        { "thrift shop", M::Painted, L::Brush, h::violet, h::yellow, T::None, D::Dolls, G::Rack, P | O | W, .1f, "SECOND HAND",
            "EVERYTHING FIVE DOLLARS|DONATIONS WELCOME|FURS",
            u8"Again & Again|The Moth Dodger|Yesterday's News|Rags to Stitches|Lost Weekend Vintage|Second Avenue Seconds|Grandpa's Closet|Hand Me Up" },
        { "leather goods", M::Gilt, L::High, h::timber, h::gold, T::Horse, D::Shelves, G::Luggage, F | P, .05f, "LUGGAGE",
            "BAGS MENDED|INITIALS FREE|BELTS",
            u8"Saddlers Row|Voyager Trunks|The Good Handle|i:Pelletteria Senese|e:Hide & Buckle|e:Steamer & Son|e:Carryall|s:Cueros Pampa" },
        { "jeweller", M::Gilt, L::Didone, h::black, h::gold, T::Crown, D::Jewels, G::None, F | P | S, .1f, "JEWELERS",
            "WE BUY GOLD|RINGS SIZED|DIAMONDS",
            u8"Halloran & Vane|Lazarus Gem Co.|The Setting Sun|d:Goldfarb & Neffe|c:\u91D1\u7389 Gold & Jade|a:Ararat Jewelers|e:Carat & Stick|e:Pearl Fisher|n:Navaratna|e:Solitaire" },
        { "watchmaker", M::Painted, L::Roman, h::navy, h::white, T::Watch, D::Jewels, G::None, F | P, .05f, "WATCHES & CLOCKS",
            "REPAIRED ON THE PREMISES|BATTERIES|RIGHT TIME FREE",
            u8"Tick & Sons|Mainspring|The Second Hand|Ostrada Watches|d:Uhrmacher Vogt|e:Father Time's|e:Pendulum|e:Half Past" },
        // ---- body and soul ----
        { "barber", M::Painted, L::Slab, h::white, h::red, T::Scissors, D::Heads, G::Pole, A, .1f, "BARBER SHOP",
            "HOT SHAVE|NO APPOINTMENT|CASH ONLY",
            u8"Astor & Sal|Clip Joint|Figaro's|The Close Shave|Short Back & Sides|i:Barbiere Nino|s:Barber\u00EDa Caribe|r:Boris the Barber|a:Istanbul Barbers|e:Hair Apparent|e:Lucky Seven Cuts" },
        { "beauty salon", M::Channel, L::Script, h::pink, h::white, T::Lips, D::Heads, G::None, P | O | F, .1f, "HAIR & BEAUTY",
            "WASH  CUT  BLOW DRY|COLOR|WALK IN",
            u8"Curl Up & Dye For|Shear Delight|Miss Yvonne|k:\uBBF8\uC6A9\uC2E4 Mirae|s:Sal\u00F3n Milagros|f:Coiffure Simone|e:The Permanent Wave|s:Peluquer\u00EDa Dayana|e:Halo Hair|a:Shirin Beauty" },
        { "nail salon", M::Box, L::Script, h::violet, h::white, T::Flower, D::Heads, G::None, A, .1f, "NAILS & SPA",
            "MANICURE|PEDICURE|SIT DOWN YOU DESERVE IT",
            u8"Ten Perfect|Polish Corner|Glossy|k:Rose Quartz Nails|c:\u7F8E\u82B1 Pretty Petal|e:Tip Top Nails|e:Scarlet Lacquer|v:Lan's Nails" },
        { "pharmacy", M::Box, L::Grotesk, h::blue, h::white, T::None, D::Jars, G::None, A, .9f, "PHARMACY",
            "PRESCRIPTIONS|VACCINES HERE|FREE DELIVERY",
            u8"Corner Apothecary|Mortar & Pestle|Wellbeck Drugs|Harbor Pharmacy|r:\u0410\u041F\u0422\u0415\u041A\u0410 Zdravie|k:\uC57D\uAD6D Cho|s:Farmacia Santa Luc\u00EDa|i:Farmacia Galeno|e:Night Bell Drugs|e:Remedy" },
        { "optician", M::Channel, L::Wide, h::white, h::teal, T::Glasses, D::Frames, G::None, F | P | S, .1f, "OPTICIAN",
            "EYES TESTED|READY IN AN HOUR|SPECTACLES",
            u8"Halcyon Eyewear|Second Look|Focus on Fifth|20-20 Vision Co.|k:\uC548\uACBD Clear View|e:The Better Eye|e:Lens & Sons|e:See Here" },
        { "dentist", M::Box, L::Light, h::white, h::blue, T::Tooth, D::Blinds, G::None, P | O | F, .0f, "DENTIST",
            u8"GENTLE|SE HABLA ESPA\u00D1OL|EMERGENCIES",
            u8"Dr. Lustig, Dentist|Bright Side Dental|Dr. Molina Dental|k:\uCE58\uACFC Dr. Yoon|e:The Tooth Fairy Inc.|r:Dr. Gurevich, Dentist|e:Open Wide Dental" },
        { "fortune teller", M::Neon, L::Script, h::violet, h::pink, T::Eye, D::Curtain, G::Board, P | O | S, .9f, "PSYCHIC",
            "PALMS  CARDS  TEA|SHE KNOWS|FIRST ANSWER FREE",
            u8"Madame Zelda|Sister Rosalba|The Third Eye|Crystal Vision|Lady Fortuna|Miss Cassandra|The Seventh Daughter" },
        { "tattoo parlour", M::Neon, L::Slab, h::black, h::red, T::Heart, D::Frames, G::None, P | O | S, .9f, "TATTOO",
            "STERILE NEEDLES|NO REGRETS|WALK INS",
            u8"Anchor & Rose Tattoo|Black Swallow|Needle Park Ink|Forever Ink|Iron Butterfly|Sailor Jo's|Ink Harbor|The Painted Arm" },
        { "gymnasium", M::Channel, L::Heavy, h::black, h::yellow, T::None, D::Blinds, G::None, P | W | O, .5f, "GYM",
            "BOXING|FIRST WEEK FREE|SWEAT IS FREE",
            u8"Iron Works Gym|Kovar's Boxing|Heavy Bag Athletic Club|Uptown Barbell|Round Twelve|Sweat Equity|The Dumbbell" },
        { "laundry", M::Box, L::Grotesk, h::sky, h::white, T::None, D::Rolls, G::None, A, .8f, "LAUNDROMAT", "WASH & FOLD|DROP OFF|LAST WASH 9 PM",
            u8"Bubble & Spin|Clean Slate Laundry|The Lost Sock|k:\uC138\uD0C1\uC18C Han's|c:\u6C34\u6708 Water Moon Laundry|s:Lavander\u00EDa Azul|e:Suds Up|e:Whites & Colors|e:Rinse Cycle" },
        { "dry cleaner", M::Channel, L::Slab, h::green, h::white, T::Hat, D::Rolls, G::None, A, .1f, "CLEANERS", "SAME DAY|SHIRTS|LEATHER & SUEDE",
            u8"Crown Cleaners|Spotless on Ninth|Press & Pleat|French Hand Cleaners|k:Sunrise Cleaners|e:The Sharp Crease|e:Bright's|e:Penguin Cleaners" },
        // ---- house and home ----
        { "florist", M::Painted, L::Script, h::bottle, h::pink, T::Flower, D::Flowers, G::Flowers, A, .2f, "FLOWERS",
            "ROSES|WREATHS|SAY SORRY PROPERLY",
            u8"Petal & Stem|The Apology|Wild Rose|k:\uAF43\uC9D1 Dalia|r:\u0426\u0412\u0415\u0422\u042B Nadia|f:Fleurs du Coin|s:Flores Marisol|c:\u82B1\u6708 Flower Moon|e:Daisy Chain|e:Bloomfield's Corner|i:Fiori di Lina" },
        { "plant shop", M::Painted, L::Light, h::white, h::green, T::Palm, D::Flowers, G::Plants, F | P | W, .1f, "PLANTS",
            "HARD TO KILL|POTS & SOIL|FERNS", u8"Fern Hill|The Green Thumb|Rooted|Jungle on Third|Leaf It to Us|Pot & Kettle Plants|Moss & Stone" },
        { "hardware store", M::Painted, L::Heavy, h::orange, h::black, T::Key, D::Tools, G::Hardware, A, .05f, "HARDWARE",
            "KEYS MADE|PAINT  ROPE  NAILS|IF WE DON'T HAVE IT",
            u8"Garber Hardware|Nuts & Bolts|Hinge & Sons|Three Penny Nail|Ace of Spades Hardware|Turnbuckle's|s:Ferreter\u00EDa Col\u00F3n|c:\u5927\u660E Bright Tools|e:Plumb & Level|e:Monkey Wrench" },
        { "locksmith", M::Painted, L::Heavy, h::yellow, h::red, T::Key, D::Tools, G::None, A, .6f, "LOCKSMITH",
            "24 HOURS|SAFES OPENED|DOORS  CARS  HEARTS",
            u8"Key Largo Street|Lockwood's|Tumbler & Pin|Open Sesame Locks|The Skeleton Key|Bolt & Bar|Jiffy Keys" },
        { "furniture shop", M::Channel, L::Didone, h::white, h::black, T::None, D::Lamps, G::Chairs, F | P | W, .05f, "FURNITURE",
            "WE DELIVER|SOFAS|EASY TERMS",
            u8"Harrow & Plum|Four Legs Good|The Comfortable Chair|Oak & Elbow|d:M\u00F6belhaus Krug|e:Room Service|e:Dovetail|e:Rest Assured|s:Muebles Rivera" },
        { "lamp shop", M::Neon, L::Deco, h::black, h::yellow, T::Star, D::Lamps, G::None, F | P | O, .4f, "LIGHTING", "SHADES|REWIRED|CHANDELIERS",
            u8"Bright Ideas Lighting|Bowery Lamp Works|Lumen & Shade|Let There Be|The Chandelier|Filament|a:Aladdin Lighting" },
        { "carpet shop", M::Gilt, L::Deco, h::wine, h::gold, T::None, D::Rolls, G::Rugs, F | P, .05f, "RUGS & CARPETS",
            "HAND KNOTTED|CLEANED & MENDED|CLOSING DOWN SINCE JUNE",
            u8"a:Tabriz House|a:Isfahan & Sons|a:Kilim Bazaar|a:Shiraz Carpets|e:The Magic Pile|e:Warp & Weft|a:Caravan Rugs" },
        { "kitchen supply", M::Painted, L::Narrow, h::steel, h::black, T::Noodles, D::Pots, G::Barrels, P | O | W, .05f, "RESTAURANT SUPPLY",
            "POTS  PANS  KNIVES|TO THE TRADE|KNIVES GROUND",
            u8"Bowery Pot Company|Ladle & Pan|Chef's Quarry|Copper Bottom|c:\u7389 Jade Kitchenware|e:Steel & Skillet|e:The Whisk" },
        { "antiques", M::Gilt, L::Roman, h::bottle, h::gold, T::None, D::Shelves, G::Chairs, F | P, .05f, "ANTIQUES",
            "BOUGHT & SOLD|RING FOR ENTRY|ESTATES",
            u8"Time & Tarnish|The Attic Door|Old Harbor Curios|f:Brocante Voltaire|e:Pemberton's|e:Dust & Glory|e:The Inkwell|e:Relic Row" },
        { "fabric shop", M::Painted, L::Wide, h::pink, h::navy, T::Scissors, D::Rolls, G::Barrels, P | O | W, .05f, "FABRICS",
            "BY THE YARD|BUTTONS|REMNANTS",
            u8"Bolt of Blue|Silk & Sundry|Button Button|Yard by Yard|n:Benares Silks|d:Stern Textiles|e:The Loose Thread|s:Telas Morena" },
        // ---- the mind and idle hours ----
        { "bookshop", M::Painted, L::Roman, h::bottle, h::cream, T::Book, D::Books, G::Books, A, .3f, "BOOKS",
            "BOUGHT  SOLD  BORROWED|COME IN FROM THE RAIN|FIRST EDITIONS",
            u8"The Dog-Eared Page|Pilcrow & Daughter|Foxed Books|Chapter Eleven|Rare Birds Books|r:\u041A\u041D\u0418\u0413\u0418 Slovo|f:Librairie du Quai|s:Librer\u00EDa Cervera|e:Marginalia|e:The Lost Index|e:Overdue|c:\u5929\u660E Dawn Books" },
        { "record shop", M::Painted, L::Heavy, h::black, h::orange, T::Note, D::Records, G::Records, P | O | S | W, .3f, "RECORDS",
            "BUY  SELL  TRADE|45s|LISTEN FIRST",
            u8"Groove Yard|Needle Drop|Flip Side Records|Static & Gold|Side B|Spindle|Wax Museum Records|The Long Play|s:Ritmo y Son" },
        { "music shop", M::Neon, L::Slab, h::navy, h::yellow, T::Guitar, D::Music, G::None, P | S | F, .2f, "GUITARS",
            "LESSONS UPSTAIRS|STRINGS|PIANOS TUNED",
            u8"Six String Alley|Fret & Bow|Tuning Fork Music|Marcato|Amp & Echo|Middle C|The Broken Reed|s:Guitarras Sevilla" },
        { "toy shop", M::Channel, L::Heavy, h::yellow, h::blue, T::Horse, D::Toys, G::Toys, F | P | S, .1f, "TOYS", "TRAINS|KITES|PLEASE TOUCH",
            u8"The Tin Soldier|Jack & Box|Wind-Up|Marbles & Moons|The Paper Kite|d:Spielzeug Nussbaum|e:Rocking Horse|e:Button Bear" },
        { "newsstand shop", M::Box, L::Heavy, h::red, h::white, T::None, D::Books, G::Papers, A, .8f, "NEWS & TOBACCO",
            "LOTTO|CIGARS|PAPERS FROM HOME",
            u8"Late Edition|Smoke Signals|Extra Extra|Avenue News|n:Patel News|e:The Front Page|s:Quiosco Habana|e:Puff & Print|e:Penny Dreadful News" },
        { "camera shop", M::Neon, L::Grotesk, h::black, h::yellow, T::Camera, D::Frames, G::None, F | P | S, .3f, "CAMERAS",
            "FILM DEVELOPED|PASSPORT PHOTOS|LENSES",
            u8"Aperture & Son|Snapshot|Dark Room Supply|Silver Nitrate|f:Photo Lumi\u00E8re|e:One Hour Portrait|e:The Shutterbug's Nest" },
        { "phone shop", M::Box, L::Wide, h::blue, h::white, T::None, D::Phones, G::Board, A, .4f, "PHONES", "SCREENS FIXED|UNLOCKED|CALL HOME CHEAP",
            u8"Hello Again Wireless|Cell Mates|Signal Corner|The Cracked Screen|Ring Ring|s:Celulares Express|n:Kolkata Mobile|e:Full Bars|a:Planet Wireless" },
        { "electronics", M::Neon, L::Heavy, h::navy, h::yellow, T::Star, D::Phones, G::None, P | S | O, .5f, "TV & RADIO",
            "SALE ENDS NEVER|TV REPAIR|STEREO",
            u8"Weltrin Radio & TV|Crazy Voltage|Short Circuit|Ohm Sweet Ohm|Solid State|Knob & Dial|Forty Second Sound" },
        { "art gallery", M::Channel, L::Light, h::white, h::black, T::None, D::Frames, G::None, F | W, .1f, "GALLERY",
            "OPENING THURSDAY|PLEASE DO NOT LEAN",
            u8"The Cube Root|Galerie Oster|Blank Wall|Pigment|Untitled No. 6|The Vernissage|Loft Eleven|f:Atelier Roux" },
        { "frame shop", M::Painted, L::Roman, h::cream, h::black, T::None, D::Frames, G::Board, F | P | W, .05f, "FRAMING",
            "MOUNTED WHILE YOU WAIT|MIRRORS CUT", u8"Four Corners Framing|The Straight Edge|Mitre & Mat|Gilt Trip|Hang in There|Picture This Frame" },
        { "pet shop", M::Painted, L::Heavy, h::teal, h::white, T::Fish, D::Toys, G::None, P | O | F, .1f, "PETS",
            "GROOMING|LIVE BAIT NO|TROPICAL FISH",
            u8"Paws a While|The Wet Nose|Fin & Feather|Good Boy|Whiskers & Tails|s:Mascotas Coqui|e:Noah's Annex" },
        { "travel agent", M::Box, L::Brush, h::sky, h::white, T::Palm, D::Blinds, G::Luggage, P | O | S, .1f, "TRAVEL",
            "FLY HOME FOR EASTER|CRUISES|VISAS",
            u8"Far Horizons Travel|Anywhere But Here|s:Viajes Quetzal|p:Podr\u00F3\u017Ce Polonia|n:Himalaya Travel|e:Window Seat|e:Bon Voyage Bureau|c:Lucky Star Tours" },
        { "tax office", M::Box, L::Grotesk, h::green, h::white, T::None, D::Blinds, G::Board, P | O | W, .0f, "TAX & NOTARY",
            "REFUNDS|INCOME TAX|COPIES FAX",
            u8"Pincus Tax & Notary|Figures Don't Lie|Double Entry|s:Impuestos R\u00E1pidos|r:Kogan Accounting|e:The Honest Return|c:Eight Fortune Tax" },
        { "pawn shop", M::Neon, L::Heavy, h::black, h::yellow, T::Star, D::Jewels, G::None, P | O | S, .6f, "PAWNBROKER", "CASH LOANS|WE BUY GOLD|NO QUESTIONS HARDLY", u8"Three Balls Loan|Second Chance Pawn|Uncle Morris|Lucky Ticket|Hock Shop|The Fair Shake|Easy Street Loans" },
        { "costume shop", M::Neon, L::High, h::violet, h::yellow, T::Star, D::Dolls, G::Rack, S | O | P, .5f, "COSTUMES", "WIGS|MASKS|FOR HIRE",
            u8"The Quick Change|Greasepaint & Glitter|Masquerade|Exit Pursued|Harlequin's|Backstage Costumes|The False Nose" },
        { "ticket office", M::Neon, L::Narrow, h::red, h::white, T::Star, D::Frames, G::Board, S, .9f, "TICKETS", "TONIGHT|HALF PRICE|SEATS TOGETHER", u8"Orchestra Tickets|Front Row Center|Curtain Up|The Stub|Standing Room|Marquee Tickets" },
        { "cycle shop", M::Painted, L::Wide, h::lime, h::black, T::Bicycle, D::Tools, G::Cycles, A, .1f, "BICYCLES",
            "FLATS FIXED|HIRE BY THE HOUR|LOCKS",
            u8"Spoke & Word|Chain Reaction|Two Wheels Good|Freewheel|Saddle Up Cycles|e:Gear Heads|d:Fahrrad Otto" },
    };
    return all;
}

std::vector<std::string> wordsOf(const char* s) {
    std::vector<std::string> w(1);
    for (; *s; ++s) { if (*s == '|') w.emplace_back(); else w.back() += *s; }
    return w;
}

std::vector<ShopName> namesOf(const Trade& t) {
    std::vector<ShopName> out;
    for (std::string& s : wordsOf(t.names)) {
        char tongue = 'e';
        if (s.size() > 2 && s[1] == ':') { tongue = s[0]; s.erase(0, 2); }
        out.push_back({ s, tongue });
    }
    return out;
}

int nameCount() { int n = 0; for (const Trade& t : trades()) n += (int)namesOf(t).size(); return n; }

const char* tonguesAt(float x, float z) {
    // Squares of two avenues by five streets keep together; the oldest come in at the south.
    struct Home { float x, z, r; const char* t; };
    static const Home homes[] = {
        { 300, -780, 130, "ci" }, { 480, -820, 120, "ce" }, { 120, -760, 110, "ie" }, { 520, -520, 130, "pr" }, { 330, -480, 110, "de" },
            { 560, -240, 130, "gr" }, { 330, -160, 110, "ka" },
        { -200, -120, 90, "ke" }, { -480, -640, 130, "si" }, { -480, 240, 140, "se" }, { 520, 200, 120, "ae" }, { 330, 420, 110, "de" },
            { 540, 640, 150, "se" }, { 120, 760, 120, "fe" }, { -460, 800, 150, "es" }, { 330, 860, 120, "ne" }, { -200, -620, 100, "fi" } };
    for (const Home& h : homes) if (sq(x - h.x) + sq(z - h.z) < h.r * h.r) return h.t;
    return "e";
}

Shop Directory::next(Quarter q, float x, float z, float wide) {
    const std::vector<Trade>& all = trades();
    if (m_count.empty()) { m_count.assign(all.size(), 0); m_named.resize(all.size());
        for (size_t i = 0; i < all.size(); ++i) m_named[i].assign(namesOf(all[i]).size(), 0); }
    m_seed = m_seed * 1664525u + 1013904223u;
    Dice g(m_seed >> 3);
    const char* tongue = tonguesAt(x, z);
    int best = 0;
    float most = -1e9f;
    for (int i = 0; i < (int)all.size(); ++i) {
        const Trade& t = all[(size_t)i];
        if (!(t.where & q)) continue;
        // Few of a kind, none like the last eight along this street, a tongue that lives here.
        float want = g.f() * 3.0f - .10f * (float)m_count[(size_t)i];
        if (t.where == Everywhere) want += .5f;
        if (wide > 7 && (t.dress == Dress::Curtain || t.dress == Dress::Dolls || t.dress == Dress::Lamps)) want += .4f;
        for (size_t k = 0; k < m_last.size(); ++k) if (m_last[k] == i) want -= 6.0f;
            else if (all[(size_t)m_last[k]].dress == t.dress && k + 3 > m_last.size()) want -= 1.2f;
        bool here = false;
        for (const char* c = tongue; *c; ++c) here = here || (*c != 'e' && std::string(t.names).find(std::string(1, *c) + ":") != std::string::npos);
        if (here) want += .9f;
        if (want > most) { most = want; best = i; }
    }
    m_last.push_back(best);
    if (m_last.size() > 8) m_last.erase(m_last.begin());
    ++m_count[(size_t)best];
    const std::vector<ShopName> names = namesOf(all[(size_t)best]);
    std::vector<int>& used = m_named[(size_t)best];
    int pick = 0;
    most = -1e9f;
    for (int i = 0; i < (int)names.size(); ++i) {
        float want = g.f() - 2.0f * (float)used[(size_t)i];
        for (const char* c = tongue; *c; ++c) if (*c == names[(size_t)i].tongue) want += *c == 'e' ? .3f : 2.6f;
        if (want > most) { most = want; pick = i; }
    }
    ++used[(size_t)pick];
    return { best, names[(size_t)pick].name, m_seed };
}

size_t Directory::different() const { size_t n = 0; for (const std::vector<int>& v : m_named) for (int k : v) n += k > 0; return n; }

} // namespace nysign
} // namespace pm
