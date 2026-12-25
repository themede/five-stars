// Who plays whom. The townsfolk (Townsfolk.h) have a hundred faces with clothes of their
// own; each person of an incident is one of them by name, so that the bride is always the
// same woman and the inspector looks like one. Whoever is not in the list gets somebody
// ordinary of the right sort.
#include "IncidentsStage.h"
#include <cstring>

namespace pm {
namespace {
// Name, townsman, stature over 1.79 m (as in TownsfolkCast.cpp: arms and feet are placed by it).
struct Part { const char* name; const char* member; float scale; IncidentSex sex; };
constexpr IncidentSex M = IncidentSex::Man, F = IncidentSex::Woman, B = IncidentSex::Boy, G = IncidentSex::Girl;
const Part kParts[] = {
    // thieves and their opposites
    { "Dolores", "the librarian", .93f, F }, { "Snatcher", "sixteen and tall", 1.04f, M }, { "Fiddler", "in a boubou", 1.0f, M }, { "Man in a hat", "in a broad hat", .98f, M }, { "Mrs Abelard", "going to church", .90f, F },
    { "Student", "the student", 1.0f, M }, { "Mr Pym", "the partner", .985f, M }, { "Man with a newspaper", "the night owl", .97f, M }, { "Jonah Reed", "in denim", 1.02f, M }, { "Shoeshine man", "from the islands", .99f, M },
    { "Lanky fellow", "tall and thin", 1.075f, M }, { "A friend of Jonah's", "the bass player", 1.02f, M },
    // at the shops
    { "Mr Oster", "behind the counter", .96f, M }, { "Mrs Halloran", "at the till", .90f, F }, { "Large man", "the big man", 1.03f, M }, { "Small man in a good coat", "in a dinner jacket", .97f, M }, { "Pete Kowal", "the regular", .96f, M },
    { "Ines", "off to a party", .95f, F }, { "Master Fusco", "selling fish", .95f, M }, { "Uncle of the bride", "in linen", 1.0f, M }, { "Mr Lindholm", "the gallerist", .99f, M }, { "Mrs Lindholm", "the director", .92f, F }, { "Waiter", "the waiter", .99f, M },
    // lost
    { "Boy", "a boy of seven", .674f, B }, { "Pia", "a girl of six", .641f, G }, { "Pia's mother", "a mother", .925f, F }, { "Mr Tamm", "the tourist", .98f, M }, { "Mrs Tamm", "the tourist's wife", .91f, F }, { "Mr Feld", "with a cane once", .93f, M },
    { "Mrs Amory", "a grandmother", .875f, F }, { "Mr Amory", "the banker", .995f, M },
    // found
    { "Nils Aker", "the bird watcher", .97f, M }, { "Lotte", "the potter", .93f, F }, { "Emil", "the programmer", .98f, M }, { "Agnes Loew", "the professor", .92f, F }, { "Woman with a doctor's bag", "the nurse", .92f, F }, { "The nurse", "the nurse", .92f, F },
    { "Smiling man", "in a cap", .99f, M },
    // on the road
    { "Rosa Pell", "with groceries", .87f, F }, { "Mr Brandt", "the broker", 1.03f, M }, { "Cab driver", "in a turban", 1.01f, M }, { "Mr Finch", "the junior", 1.01f, M }, { "Mrs Finch", "in printed cloth", .91f, F }, { "Miss Quill", "his grandmother", .88f, F },
    { "Anna", "expecting nobody", .93f, F }, { "Theo", "a father", .99f, M }, { "Porter", "the doorman", 1.01f, M }, { "Dezi", "the cyclist", 1.01f, M }, { "Osman", "in a kurta", .96f, M }, { "Man in a dinner jacket", "in a dinner jacket", 1.0f, M },
    { "Lyle Banner", "the bass player", 1.02f, M }, { "Aunt Cordelia", "in printed cloth", .91f, F }, { "The landlady", "with a mop", .88f, F },
    // tricks
    { "Three-Card Benno", "the punk", .96f, M }, { "Lucky gentleman", "in linen", 1.0f, M }, { "Lookout", "a schoolboy", .803f, B }, { "Brother Ambrose", "the deacon", .99f, M }, { "Lady with a purse", "with groceries", .87f, F },
    { "The Doctor", "a grandfather", .94f, M }, { "Girl with a braid", "a schoolgirl", .771f, G }, { "Mr Tick", "the night owl", .97f, M },
    // rescues and works
    { "Cook", "the cook", .97f, M }, { "Man with a cigar", "the partner", .985f, M }, { "Runner", "the runner", .93f, F }, { "Ices", "the barista", .98f, M }, { "Mrs Pavone", "the florist", .92f, F }, { "Mr Pavone", "the big man", 1.03f, M },
    { "Grocer's boy", "a schoolboy", .803f, B }, { "Shoe seller", "the barber", .98f, M }, { "Girl in rubber boots", "in dungarees", .609f, G }, { "Boy in a vest", "a stout boy", .738f, B }, { "Small brother", "a very small one", .60f, B },
    { "Reader", "the painter", 1.0f, M }, { "Foreman", "the builder", .99f, M }, { "Gus", "the lifter", 1.0f, M }, { "Other Gus", "the docker", 1.0f, M }, { "The caretaker", "with a broom", .94f, M }, { "Window washer", "the mechanic", 1.0f, M },
    // beasts
    { "Mr Vandermeer", "the dog walker", .98f, M }, { "Nora", "a girl of twelve", .836f, G }, { "Fishmonger", "selling fish", .95f, M }, { "Tobias", "with a scarf too long", .706f, B }, { "Grandfather", "a grandfather", .94f, M },
    { "Madame Orlov", "the director", .92f, F }, { "Neighbour", "the regular", .96f, M },
    // errands
    { "Kit", "just back from a jog", .96f, F }, { "Mr Ives", "the gallerist", .99f, M }, { "Best man", "in a dinner jacket", 1.0f, M }, { "Groom", "the banker", .995f, M }, { "Bride", "off to a party", .95f, F }, { "Aunt of the groom", "in pink from head to foot", .94f, F },
    { "Mrs Okafor", "in printed cloth", .91f, F }, { "Mr Grieg", "with a broom", .94f, M }, { "Baker's girl", "the pastry cook", .91f, F }, { "Great-grandmother", "a grandmother", .84f, F }, { "Great-grandson", "a boy of seven", .674f, B },
    // arts and shows
    { "Mr Lacey", "in a broad hat", .98f, M }, { "Director", "the designer", .92f, F }, { "Camera", "the gardener", .97f, M }, { "Leading man", "the broker", 1.03f, M }, { "Clapper girl", "the student of art", .90f, F }, { "Juno", "the sculptor", .94f, F },
    { "Watchman", "the guard", 1.02f, M }, { "Bobby Dash", "the junior", 1.01f, M }, { "Sound engineer", "with headphones", .91f, F }, { "The gentleman who said Tuesday", "the tourist", .98f, M },
    { "Bronze gentleman", "in linen", 1.0f, M }, { "Small critic", "in dungarees", .609f, G }, { "Youth in a hurry", "the punk", .96f, M }, { "First tenor", "the barber", .98f, M }, { "Second tenor", "the deacon", .99f, M }, { "Baritone", "the docker", 1.0f, M },
    { "Old Matteo", "with a cane once", .93f, M }, { "Front row", "with a scarf too long", .706f, B }, { "Girl with a lolly", "a girl of six", .641f, G }, { "Boy who knows it all", "a schoolboy", .803f, B }, { "The smallest", "a very small one", .60f, G },
    { "Slim Willoughby", "tall and thin", 1.075f, M }, { "Man with a paper", "the banker", .995f, M }, { "Lady with bags", "with groceries", .87f, F }, { "Errand girl", "a girl of twelve", .836f, G },
    // neighbours and hearts
    { "Inspector Dunn", "the guard", 1.02f, M }, { "Boy with a trombone case", "a skater of thirteen", .868f, B }, { "Mr Salter", "the partner", .985f, M }, { "Mr Pepper", "from the islands", .99f, M }, { "Mrs Lindqvist", "in a yellow mac", .90f, F },
    { "Mr Krull", "the regular", .96f, M }, { "Mrs Bellini, second floor", "the florist", .92f, F }, { "The student, attic", "the student", 1.0f, M }, { "The student", "the student", 1.0f, M }, { "Mr Otis, ground floor", "the builder", .99f, M },
    { "Walt", "twins, one", .99f, M }, { "Edie", "the waitress", .93f, F }, { "Milo", "the courier", .98f, M }, { "Celia", "in a headscarf", .92f, F }, { "Mr Bruno Haddock", "the big man", 1.03f, M }, { "His friend", "the other runner", 1.0f, M },
};
const Part kAnybody[] = {
    { "", "the regular", .96f, M }, { "", "in denim", 1.02f, M }, { "", "in a cap", .99f, M }, { "", "a father", .99f, M }, { "", "the programmer", .98f, M },
    { "", "the lawyer", .935f, F }, { "", "the potter", .93f, F }, { "", "just landed", .93f, F }, { "", "in a kameez", .90f, F }, { "", "a mother", .925f, F },
    { "", "a schoolboy", .803f, B }, { "", "a stout boy", .738f, B }, { "", "a schoolgirl", .771f, G }, { "", "a girl of twelve", .836f, G },
};
} // namespace

IncidentPart incidentPart(const char* name, IncidentSex sex, uint32_t seed) {
    for (const Part& p : kParts) if (!std::strcmp(p.name, name)) return { p.member, p.scale, p.sex, true };
    int n = 0;
    for (const Part& p : kAnybody) n += p.sex == sex;
    int k = (int)(folk::mix(seed, 71) % (uint32_t)n);
    for (const Part& p : kAnybody) if (p.sex == sex && k-- == 0) return { p.member, p.scale, p.sex, false };
    return {};
}

} // namespace pm
