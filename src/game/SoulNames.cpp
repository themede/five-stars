#include "SoulNames.h"
#include "FolkBody.h"
#include <string>
#include <vector>

namespace pm {
using folk::mix;
using folk::unit;
namespace {

struct Folk_ { SoulFolkInfo info; const char *men, *women, *last; };
const Folk_ kFolk[kSoulFolks] = {
    { { "old city", 1.1f },
      "Walter Howard Chester Elliott Preston Warren Russell Everett Lowell Clifton Hugh Alden Spencer Nathaniel Graham Whitney",
      "Eleanor Constance Marjorie Harriet Winifred Beatrice Adelaide Prudence Millicent Hope Lydia Augusta Cordelia Phoebe Rosemary Edith",
      "Whitcomb Alden Prescott Hartley Thorne Ellsworth Mayhew Pruitt Winslow Hathaway Colby Treadwell Bristow Lathrop Fairbank Sedgwick Holcomb Merriam Wendell Crane Bancroft Pell Tillman Ames" },
    { { "Irish", 1.2f },
      "Patrick Brendan Declan Seamus Kevin Liam Eamon Terence Dermot Owen Colm Malachy Finbar Rory Cormac Aidan",
      "Maureen Bridget Siobhan Deirdre Nora Kathleen Fiona Maeve Colleen Sheila Aisling Una Grainne Oona Roisin Peg",
      "Donnelly Keough Mulvaney Rafferty Tierney Gallagher Brannigan Costigan Dooley Fallon Hennessy Kilbride Lafferty Mahoney Noonan Quigley Shaughnessy Tully Walsh Corrigan Feeney Garrity Heaney Moynihan" },
    { { "Italian", 1.3f },
      "Salvatore Vincent Carmine Rocco Angelo Dominic Enzo Gaetano Luigi Nunzio Pasquale Silvio Ugo Aldo Biagio Renzo",
      "Carmela Concetta Filomena Giovanna Lucia Rosaria Assunta Bianca Donatella Graziella Immacolata Loredana Mirella Ornella Teresa Vincenza",
      "Bellini Caruso DiSalvo Esposito Fontana Gambino Iacono Lombardi Marchetti Napolitano Orlando Palermo Ricci Santoro Tedesco Vitale Zito Barone Colucci Ferrante Grasso Mancuso Pugliese Scalise" },
    { { "Jewish", 1.1f },
      "Morris Abe Saul Irving Seymour Nathan Mordechai Hyman Leon Jacob Isidore Benjamin Eli Reuben Milton Asher",
      "Esther Golda Miriam Rivka Sadie Bella Pearl Shoshana Naomi Freda Rochel Tova Leah Minnie Dvora Hannah",
      "Abramowitz Bernstein Cohn Dorfman Epstein Feldman Glickman Horowitz Kaplan Lefkowitz Mandelbaum Nussbaum Perlman Rabinowitz Sandler Teitelbaum Weissman Zuckerman Birnbaum Gelfand Kirschner Lipschitz Rosenthal Shapiro" },
    { { "Black American", 1.7f },
      "Clarence Otis Marcus Reginald Cedric Terrence Isaiah Darnell Jerome Lamar Percy Roosevelt Andre Curtis Malcolm Tyrone",
      "Bernice Ernestine Gladys Latoya Loretta Odessa Yolanda Ebony Imani Keisha Monique Patrice Renee Tamika Vernell Wilhelmina",
      "Bolden Chatman Dupree Easley Fields Gaines Hightower Ivory Jefferson Kendrick Ledbetter Mosley Nesbitt Ousley Pettway Ruffin Stovall Tolliver Upshaw Vance Whitlow Yancey Battle Cobb" },
    { { "Puerto Rican", 1.4f },
      "Angel Hector Ramon Luis Efrain Orlando Wilfredo Ismael Nelson Edwin Rafael Junior Felix Papo Benito Cheo",
      "Carmen Iris Milagros Luz Awilda Evelyn Nilda Zoraida Wanda Migdalia Socorro Lourdes Ivelisse Aida Gladys Damaris",
      "Acevedo Burgos Collazo Delgado Escobar Figueroa Guzman Hernandez Irizarry Laboy Maldonado Nieves Ortiz Pagan Quinones Rivera Santiago Torres Vega Zayas Cintron Feliciano Medina Rosado" },
    { { "Dominican", 1.2f },
      "Rafael Juan Ramon Santo Leonel Fausto Radhames Danilo Starlin Manny Yeury Anibal Porfirio Bienvenido Nicanor Yunior",
      "Altagracia Mercedes Yajaira Altagracia Dulce Ramona Yokasta Arelis Francia Belkis Ysabel Minerva Rosanna Katiuska Libia Noemi",
      "Almonte Brito Cabrera Duran Encarnacion Fermin Guerrero Holguin Jimenez Lantigua Marte Nunez Ovalles Peralta Quezada Reynoso Suero Tavarez Urena Valdez Abreu Bautista Mejia Polanco" },
    { { "Chinese", 1.3f },
      "Wei Jian Ming Hao Kenneth Raymond Tony Guoliang Zhen Bo Winston Chun Henry Kai Alvin Dewei",
      "Mei Li Xiu Ying Grace Lan Fang Suki Hui Jing Winnie Qing Annie Shu Vivian Yan",
      "Chan Deng Fong Guo Huang Kwok Lau Leung Mak Ng Ong Pang Shen Tam Wong Xu Yee Zhao Chiu Eng Hom Lui Moy Szeto" },
    { { "Korean", 0.5f },
      "Joon Minho Sung Daniel Hyun Jae David Kyung Taek Eugene Sangwoo Peter Dong Brian Seung Paul",
      "Soyeon Jiwoo Hana Minji Eunice Sora Grace Yuna Hyejin Esther Kyungmi Jean Sunhee Mina Helen Boram",
      "Kim Park Choi Jung Kang Cho Yoon Jang Lim Han Seo Shin Kwon Hwang Ahn Song Yoo Hong Ryu Noh Bae Chun Moon Oh" },
    { { "Indian", 1.0f },
      "Arjun Rajesh Vikram Sanjay Anil Deepak Harish Kiran Mohan Naveen Prakash Ravi Suresh Tarun Varun Dinesh",
      "Anjali Deepa Gita Kavita Lakshmi Meena Nisha Pooja Radha Shanti Usha Vidya Asha Indira Leela Rekha",
      "Agarwal Bhatt Chopra Desai Ghosh Iyer Joshi Kulkarni Mehta Nair Patel Rao Sharma Trivedi Varma Banerjee Dutta Kapoor Malhotra Menon Pillai Reddy Sinha Thakur" },
    { { "Pakistani and Bengali", 0.8f },
      "Imran Tariq Asif Bilal Farid Hamid Jamal Khalid Nadeem Omar Rashid Salman Usman Zahid Kamal Shafiq",
      "Aisha Farah Hina Jamila Nasreen Parveen Rubina Saima Tahira Yasmin Zainab Bushra Fatima Shirin Amina Rukhsana",
      "Ahmed Begum Chowdhury Farooqi Haque Hussain Islam Khan Mahmood Mirza Qureshi Rahman Siddiqui Uddin Zaman Akhtar Bhuiyan Karim Majumder Sarkar Talukdar Ansari Butt Malik" },
    { { "Russian and Ukrainian", 0.9f },
      "Boris Dmitri Gennady Igor Kirill Leonid Maxim Oleg Pavel Sergei Taras Vadim Yuri Arkady Fyodor Bohdan",
      "Alla Bella Galina Inna Katya Larisa Marina Nadia Oksana Polina Raisa Svetlana Tamara Vera Zoya Ludmila",
      "Antonov Bondarenko Chernov Dubrovsky Fedorenko Golubev Ivanchuk Kovalenko Lysenko Morozov Nikitin Orlov Petrenko Rudenko Sokolov Tkachenko Vasiliev Yurchenko Zaitsev Belov Gurevich Karpov Levchenko Shapoval" },
    { { "Polish", 0.8f },
      "Tadeusz Stanislaw Zbigniew Bogdan Henryk Jerzy Kazimierz Leszek Marek Piotr Ryszard Wojtek Andrzej Jacek Mirek Pawel",
      "Agnieszka Barbara Danuta Ewa Grazyna Halina Irena Jadwiga Krystyna Malgorzata Renata Stefania Urszula Wieslawa Zofia Beata",
      "Adamski Brzozowski Cieslak Dabrowski Filipek Gorecki Jablonski Kaminski Lewandowski Majewski Nowicki Olszewski Pawlak Rutkowski Sikora Tomczak Urban Wisniewski Zawadzki Bielski Czarnecki Kowalczyk Mazur Wrobel" },
    { { "Greek", 0.6f },
      "Stavros Nikos Costas Dimitri Yanni Spiros Panos Thanos Vasilis Christos Elias Kyriakos Lefteris Manolis Petros Takis",
      "Athena Calliope Despina Eleni Fotini Georgia Ioanna Katerina Magda Niki Olympia Penelope Sophia Toula Vasiliki Zoe",
      "Alexopoulos Baltas Christakis Demas Economou Fotopoulos Galanis Ioannou Karras Lambros Manos Nikolaidis Pappas Rallis Samaras Theodorou Vlahos Xenakis Zervas Kokkinos Mavros Petrakis Stamos Tsakiris" },
    { { "Caribbean", 1.3f },
      "Winston Desmond Leroy Clive Errol Fitzroy Garfield Horace Neville Rohan Trevor Vivian Basil Courtney Delroy Everton",
      "Beverley Claudette Doreen Hyacinth Joyce Marva Norma Olive Paulette Sonia Verna Yvonne Arlene Cynthia Merle Shanique",
      "Archibald Baptiste Charles Drayton Francis Gittens Holder Joseph Lashley Morgan Noel Phillips Ramsay Skeete Thorpe Weekes Alleyne Browne Clarke Forde Grant Maynard Pierre Toussaint" },
    { { "West African", 0.6f },
      "Kwame Kofi Babatunde Chidi Emeka Ibrahim Mamadou Ousmane Sekou Tunde Yaw Femi Amadou Cheikh Obinna Kojo",
      "Abena Adaeze Akosua Amara Aminata Efua Fatou Folake Ngozi Oluchi Ama Bintou Chioma Mariama Yetunde Zainabu",
      "Adeyemi Agyeman Bah Boateng Camara Diallo Eze Fofana Igwe Jalloh Kamara Mensah Ndiaye Obi Okafor Owusu Quaye Sarr Toure Ude Asante Conteh Danso Nwosu" },
    { { "Mexican and Central American", 1.1f },
      "Alejandro Beto Carlos Diego Ernesto Gustavo Javier Jesus Leonardo Mauricio Oscar Pedro Ricardo Sergio Tomas Victor",
      "Alma Blanca Consuelo Dolores Esperanza Guadalupe Isabel Juana Leticia Marisol Norma Paola Rocio Silvia Veronica Ximena",
      "Aguilar Benitez Castillo Dominguez Espinoza Flores Garza Hidalgo Juarez Lozano Mendoza Navarro Orozco Pineda Ramirez Salinas Trujillo Vargas Zamora Ayala Cordero Fuentes Melendez Portillo" },
    { { "everybody else", 1.0f },
      "Emil Klaus Anders Bruno Janos Laszlo Hamza Karim Tenzin Thanh Bayani Arturo Zoran Levon Hagop Viktor",
      "Ingrid Greta Ilona Marta Layla Samira Pema Linh Imelda Corazon Mirjana Anoush Siranush Dagmar Solveig Zsofia",
      "Lindqvist Hoffmann Kovacs Nagy Haddad Nassar Dorje Nguyen Reyes Santos Petrovic Sarkisian Haroutunian Bauer Sorensen Horvath Mansour Khoury Tran Villanueva Jovanovic Vogel Dahl Keller" },
};
// Of those born here in the last forty years, whatever their grandparents spoke.
const char* const kMen = "Michael Chris Jason Matt Alex Justin Brandon Tyler Jordan Eric Sam Nick Josh Adam Ryan Sean Kyle Danny Theo Miles Max Leo Jonah Ethan Noah Caleb Devin Ian Derek Trey Omar Julian";
const char* const kWomen = "Jessica Ashley Amanda Nicole Melissa Stephanie Jenny Rachel Emily Samantha Lauren Kayla Alyssa Danielle Chloe Zoe Maya Ava Sofia Olivia Ella Nina Tara Simone Jade Brooke Erica Tasha Mia Paige Allie Dana";

using List = std::vector<std::string>;
List cut(const char* s) {
    List l;
    for (std::string w; *s || !w.empty(); ++s) {
        if (*s && *s != ' ') { w += *s; continue; }
        if (!w.empty()) l.push_back(w);
        w.clear();
        if (!*s) break;
    }
    return l;
}
struct Cut { List men[kSoulFolks + 1], women[kSoulFolks + 1], last[kSoulFolks]; };
const Cut& all() {
    static const Cut c = [] {
        Cut k;
        for (int i = 0; i < kSoulFolks; ++i) { k.men[i] = cut(kFolk[i].men); k.women[i] = cut(kFolk[i].women); k.last[i] = cut(kFolk[i].last); }
        k.men[kSoulFolks] = cut(kMen); k.women[kSoulFolks] = cut(kWomen);
        return k;
    }();
    return c;
}
} // namespace

const SoulFolkInfo& soulFolk(int folk) { return kFolk[folk].info; }

int soulFolkOf(uint32_t n) {
    float all_ = 0.0f;
    for (const Folk_& f : kFolk) all_ += f.info.often;
    float u = unit(n, 3) * all_;
    for (int i = 0; i < kSoulFolks; ++i) { u -= kFolk[i].info.often; if (u <= 0.0f) return i; }
    return kSoulFolks - 1;
}

const char* soulLast(int folk, uint32_t n) { const List& l = all().last[folk]; return l[mix(n, 5) % l.size()].c_str(); }

const char* soulFirst(int folk, bool woman, int age, uint32_t n) {
    const float plain = age > 60 ? 0.05f : age > 35 ? 0.30f : 0.55f;
    const int k = unit(n, 7) < plain ? kSoulFolks : folk;
    const List& l = woman ? all().women[k] : all().men[k];
    return l[mix(n, 9) % l.size()].c_str();
}

int soulNameCount() {
    size_t n = 0;
    for (const List& l : all().men) n += l.size();
    for (const List& l : all().women) n += l.size();
    for (const List& l : all().last) n += l.size();
    return (int)n;
}

} // namespace pm
