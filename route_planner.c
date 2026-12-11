/* =====================================================================
   Bangladesh Route Planner - console version (C language)
   ---------------------------------------------------------------------
   The same planner as the website, in a simple text program:
     - 66 places (64 districts + Teknaf + Kuakata) as graph nodes
     - 250 connections (bus / train / launch / flight) as graph edges
     - Dijkstra's algorithm finds the cheapest / fastest way
     - DFS (depth-first search) lists all routes up to N legs
     - BFS (breadth-first search) finds the fewest-changes route
     - Prim's and Kruskal's algorithms build a Minimum Spanning
       Tree (MST): the cheapest network joining all 66 places
     - Merge Sort orders the All-routes results; Quick Sort orders
       fare lists; Binary Search looks up place names
     - A Greedy nearest-cheapest tour spends a budget step by step
   Choose From, Destination, Travel by and Passengers, press Search,
   and the program shows the way - exactly like the site.
   Extra menu features: cheapest places from Dhaka within a budget,
   fastest way, compare two vehicles, direct Dhaka bus fare list,
   search by operator name, and trip history for this session.
   Menu item 13 (About) explains every algorithm topic (CSE 213),
   where it is used, and its time complexity - viva-ready.

   Compile:  gcc -std=c11 -Wall route_planner.c -o route_planner
   Run:      ./route_planner        (Windows: route_planner.exe)
   ===================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define N_PLACES 66
#define N_EDGES 250
#define MAX_LEGS 8          /* longest route we ever store */
#define MAX_FOUND 8192      /* most routes DFS will collect */
#define INF 1e18

/* Travel modes. The number is also the bit position in a mode mask,
   so "Bus + Train" can be written as (1<<BUS) | (1<<TRAIN). */
enum { BUS = 0, TRAIN = 1, LAUNCH = 2, FLIGHT = 3 };
static const char *MODE_NAME[4] = {"Bus", "Train", "Launch", "Flight"};

/* ------------------------- the data ------------------------- */

typedef struct {
    const char *name;
    const char *division;
    const char *attractions;   /* famous places, shown in Place explorer */
} Place;

typedef struct {
    int a, b;                  /* the two places (indexes into PLACES) */
    int mode;                  /* BUS / TRAIN / LAUNCH / FLIGHT */
    double dist;               /* distance in km */
    int cost;                  /* headline fare for 1 passenger, in Taka */
    double time;               /* journey time in hours */
    const char *service;       /* operators and class fares */
    const char *schedule;      /* departure note, may be "" */
    int real;                  /* fare source code, 0 = estimated/counter */
} Edge;

static const Place PLACES[N_PLACES] = {
    {"Dhaka", "Dhaka", "Ahsan Manzil, Lalbagh Fort, National Parliament House"},  /* 1 */
    {"Narayanganj", "Dhaka", "Sonargaon (Panam City), Jamdani weaving villages"},  /* 2 */
    {"Gazipur", "Dhaka", "Bangabandhu Sheikh Mujib Safari Park, Bhawal National Park"},  /* 3 */
    {"Tangail", "Dhaka", "Madhupur National Park, Jamuna Bridge viewpoint, Tangail sarees"},  /* 4 */
    {"Manikganj", "Dhaka", "Baliati Palace, Teota Zamindar Bari"},  /* 5 */
    {"Munshiganj", "Dhaka", "Idrakpur Fort, Padma riverbank at Mawa"},  /* 6 */
    {"Narsingdi", "Dhaka", "Wari-Bateshwar ruins, Belabo bazar"},  /* 7 */
    {"Kishoreganj", "Dhaka", "Sholakia Eidgah, Pagla Mosque, haor gateway"},  /* 8 */
    {"Faridpur", "Dhaka", "Palli Kabi Jasimuddin's home, Kumar River"},  /* 9 */
    {"Rajbari", "Dhaka", "Goalanda Ghat, Padma River confluence"},  /* 10 */
    {"Madaripur", "Dhaka", "Shakuni Lake, Arial Khan River"},  /* 11 */
    {"Shariatpur", "Dhaka", "Padma Bridge (Jajira end), Arial Khan River"},  /* 12 */
    {"Gopalganj", "Dhaka", "Tungipara - Mausoleum of Bangabandhu Sheikh Mujibur Rahman"},  /* 13 */
    {"Mymensingh", "Mymensingh", "Brahmaputra riverbank, Bangladesh Agricultural University"},  /* 14 */
    {"Jamalpur", "Mymensingh", "Jamuna riverbank, Hazrat Shah Jamal shrine"},  /* 15 */
    {"Sherpur", "Mymensingh", "Gajni recreation forest (Jhenaigati), Modhutila eco park"},  /* 16 */
    {"Netrokona", "Mymensingh", "Haor wetlands, Birishiri white-clay hills nearby"},  /* 17 */
    {"Cumilla", "Chattogram", "Shalban Vihara (Mainamati), War Cemetery"},  /* 18 */
    {"Brahmanbaria", "Chattogram", "Titas River, Akhaura land port"},  /* 19 */
    {"Chandpur", "Chattogram", "Padma-Meghna-Dakatia confluence (Boro Station), hilsa market"},  /* 20 */
    {"Feni", "Chattogram", "Feni River, Muhuri irrigation project"},  /* 21 */
    {"Chattogram", "Chattogram", "Patenga Beach, Karnaphuli River, Ethnological Museum"},  /* 22 */
    {"Cox's Bazar", "Chattogram", "World's longest sea beach, Marine Drive, Himchari"},  /* 23 */
    {"Teknaf", "Chattogram", "Naf River, gateway to Saint Martin's Island"},  /* 24 */
    {"Rangamati", "Chattogram", "Kaptai Lake, Hanging Bridge, Shuvolong Falls"},  /* 25 */
    {"Khagrachhari", "Chattogram", "Alutila Cave, Risang Waterfall"},  /* 26 */
    {"Bandarban", "Chattogram", "Nilgiri, Boga Lake, Buddha Dhatu Jadi (Golden Temple)"},  /* 27 */
    {"Lakshmipur", "Chattogram", "Meghna riverbank, Dalal Bazar Zamindar Bari"},  /* 28 */
    {"Noakhali", "Chattogram", "Nijhum Dwip gateway, Gandhi Ashram at Joyag"},  /* 29 */
    {"Jashore", "Khulna", "Michael Madhusudan Dutt's home (Sagardari), Gadkhali flower markets"},  /* 30 */
    {"Kushtia", "Khulna", "Lalon Shah's shrine at Cheuriya, Tagore's Kuthibari at Shilaidaha, Gorai River"},  /* 31 */
    {"Chuadanga", "Khulna", "Carew & Co sugar mill at Darshana, date-palm jaggery"},  /* 32 */
    {"Jhenaidah", "Khulna", "Naldanga Zamindar Bari, Miyar Dalan"},  /* 33 */
    {"Magura", "Khulna", "Nabaganga River, Raja Sitaram's fort remains at Mohammadpur"},  /* 34 */
    {"Narail", "Khulna", "S.M. Sultan's home and art gallery, Chitra River"},  /* 35 */
    {"Meherpur", "Khulna", "Mujibnagar memorial - oath site of the 1971 provisional government"},  /* 36 */
    {"Khulna", "Khulna", "Gateway to the Sundarbans, Rupsha Bridge"},  /* 37 */
    {"Bagerhat", "Khulna", "Sixty Dome Mosque (UNESCO), Khan Jahan Ali's shrine"},  /* 38 */
    {"Satkhira", "Khulna", "Sundarbans gateway at Shyamnagar, Tetulia Jam-e Mosque"},  /* 39 */
    {"Bogura", "Rajshahi", "Mahasthangarh, Behular Bashor Ghar"},  /* 40 */
    {"Joypurhat", "Rajshahi", "Baro Shibaloy Temple, Paharpur nearby"},  /* 41 */
    {"Naogaon", "Rajshahi", "Paharpur Buddhist Vihara (UNESCO Somapura Mahavihara)"},  /* 42 */
    {"Sirajganj", "Rajshahi", "Jamuna Bridge west end, handloom sarees, Jamuna riverbank"},  /* 43 */
    {"Pabna", "Rajshahi", "Hardinge Bridge at Paksey, Padma riverbank, Tarash Bhaban"},  /* 44 */
    {"Natore", "Rajshahi", "Uttara Ganabhaban (Dighapatia Palace), Chalan Beel"},  /* 45 */
    {"Rajshahi", "Rajshahi", "Padma Garden, Barendra Museum, mango orchards"},  /* 46 */
    {"Chapai Nawabganj", "Rajshahi", "Choto Sona Mosque, mango capital of Bangladesh"},  /* 47 */
    {"Rangpur", "Rangpur", "Tajhat Palace, Carmichael College"},  /* 48 */
    {"Gaibandha", "Rangpur", "Jamuna chars, Balashi Ghat"},  /* 49 */
    {"Kurigram", "Rangpur", "Brahmaputra chars, Chilmari river port"},  /* 50 */
    {"Lalmonirhat", "Rangpur", "Teesta Barrage nearby, Burimari land port at Patgram"},  /* 51 */
    {"Nilphamari", "Rangpur", "Saidpur airport and railway workshop, Nilsagar lake"},  /* 52 */
    {"Dinajpur", "Rangpur", "Kantajew Temple, Ramsagar Lake"},  /* 53 */
    {"Thakurgaon", "Rangpur", "Tangon River, old Rajbari remains"},  /* 54 */
    {"Panchagarh", "Rangpur", "Tetulia - Kanchenjunga viewpoint on clear days, flatland tea gardens"},  /* 55 */
    {"Barishal", "Barishal", "Floating guava markets, Oxford Mission Church, Kirtankhola River"},  /* 56 */
    {"Jhalokati", "Barishal", "Floating guava market at Bhimruli, Kirtipasha Zamindar Bari"},  /* 57 */
    {"Pirojpur", "Barishal", "Rayerkathi Zamindar Bari, Baleshwar River"},  /* 58 */
    {"Bhola", "Barishal", "Jacob Tower at Char Fasson, Meghna estuary, Monpura island"},  /* 59 */
    {"Patuakhali", "Barishal", "River port town on the way to Kuakata"},  /* 60 */
    {"Barguna", "Barishal", "Bishkhali River, Haringhata mangrove forest"},  /* 61 */
    {"Kuakata", "Barishal", "Sea beach with both sunrise and sunset views"},  /* 62 */
    {"Sylhet", "Sylhet", "Ratargul Swamp Forest, Jaflong, tea gardens"},  /* 63 */
    {"Habiganj", "Sylhet", "Tea gardens of Chunarughat, Satchari National Park"},  /* 64 */
    {"Moulvibazar", "Sylhet", "Sreemangal - tea capital, Lawachara National Park, Madhabpur Lake"},  /* 65 */
    {"Sunamganj", "Sylhet", "Tanguar Haor, Shimul Bagan, Tekerghat"},  /* 66 */
};

static const Edge EDGES[N_EDGES] = {
    {0, 1, 0, 17.00, 60, 0.45, "Local & commuter buses (Sayedabad/Gulistan counters)", "Every few minutes", 0},
    {0, 1, 1, 17.00, 37, 0.50, "Narayanganj Commuter", "Roughly hourly from early morning", 0},
    {0, 2, 0, 37.00, 99, 0.97, "Gazipur Paribahan, Anonno, Provati Bonosree", "Every few minutes", 0},
    {0, 2, 1, 37.00, 81, 0.80, "Turag Commuter + intercity trains stopping at Joydebpur", "Frequent, all day", 0},
    {0, 4, 0, 65.00, 208, 1.71, "Shubhojatra, Manikganj Line", "Every 20-30 min", 0},
    {0, 5, 0, 27.00, 86, 0.71, "Munshiganj Line, N. Mohammad", "Every 15-20 min", 0},
    {0, 5, 2, 30.00, 120, 1.20, "Small launches & speedboats from Sadarghat", "Frequent departures", 0},
    {0, 6, 0, 52.00, 150, 1.37, "Meghalay / Monohardi / Nilachol Tk 150 Non-AC; BRTC Tk 180 AC", "Every 15-20 min", 0},
    {0, 6, 1, 53.00, 117, 1.00, "Egarosindhur, Karnaphuli Express, commuter trains", "Several daily", 0},
    {0, 3, 0, 98.00, 250, 2.58, "Nirala Super Tk 250 Non-AC; Sokal Sondhya Tk 420 Eco AC; Sonya Tk 420 Eco AC", "Every 15-30 min", 0},
    {0, 3, 1, 99.00, 218, 2.00, "Tangail Commuter; Ekota/Drutojan stop at Tangail", "Morning & evening", 0},
    {0, 13, 0, 120.00, 350, 3.16, "United Transport Tk 350 Non-AC | Tk 550 AC; Shoukhin / Shamim Enterprise", "Every 15 min, 06:00-22:00", 0},
    {0, 13, 1, 120.00, 125, 4.00, "Tista Express (707), Agnibina Express (735), Brahmaputra Express -- Shovan Chair Tk 125 | Snigdha Tk 248", "Morning, afternoon & night departures", 5},
    {0, 7, 0, 110.00, 380, 2.89, "Ananya Super / Jatayat / Tisha Coach -- Non-AC Tk 380", "Every 30 min", 0},
    {0, 7, 1, 115.00, 160, 3.50, "Egarosindhur Provati (737), Egarosindhur Godhuli (749), Kishoreganj Express (781) -- Shovan Chair Tk 160 | Snigdha Tk 315", "Morning & afternoon departures", 5},
    {0, 17, 0, 97.00, 500, 2.55, "Tanvir -- Non-AC Tk 500 | Eco AC Tk 700 | Business Tk 1,000 | Sleeper Tk 1,200-1,600", "Every 10-15 min", 0},
    {0, 17, 1, 157.00, 185, 3.00, "Upakul Express (711), Mahanagar Express, Chattala Express -- Shovan Chair Tk 185 | Snigdha Tk 355", "Morning, evening & night departures", 5},
    {0, 8, 0, 135.00, 450, 3.55, "Golden Line Tk 450 Non-AC / Tk 500 AC, every 30-60 min ~05:20-22:00 from Shibbari, Gulistan, Saydabad, Gabtoli (goldenlinebd.com)", "", 2},
    {0, 8, 1, 145.00, 319, 3.00, "Madhumati Express (756) via Bhanga, Nakshikantha Express", "Daily departures", 0},
    {0, 10, 0, 105.00, 400, 2.76, "Chandra / Sarbik / Golden Line Tk 400", "Every 30 min", 0},
    {0, 21, 0, 248.00, 700, 6.53, "Tanvir -- Non-AC Tk 700 | Eco AC Tk 900 | Business Tk 1,200 | Sleeper Tk 1,400-1,800", "Every 15-30 min, 06:00-24:00; AC & Non-AC", 0},
    {0, 21, 1, 264.00, 450, 5.50, "Subarna Express (701), Sonar Bangla Express (787), Turna Express (741), Mahanagar Godhuli (721) -- Shovan Chair Tk 450 | Snigdha Tk 857 | AC Seat Tk 1,030 | AC Berth Tk 1,591", "Morning, afternoon & night departures", 4},
    {0, 21, 3, 248.00, 4500, 1.00, "Biman Bangladesh, US-Bangla, Novoair", "Several flights daily", 0},
    {0, 62, 0, 239.00, 750, 6.29, "Hanif Tk 750 Non-AC; Shyamoli NR Tk 790 Non-AC; AC coaches higher (bdtickets.com)", "Every 30 min, 06:00-23:00", 1},
    {0, 62, 1, 319.00, 410, 7.00, "Parabat Express (709), Jayantika Express (717), Upaban Express (739), Kalni Express (773) -- Shovan Chair Tk 410 | Snigdha Tk 788 | AC Seat Tk 943 | AC Berth Tk 1,465", "Morning, afternoon & night departures", 4},
    {0, 62, 3, 239.00, 4200, 0.90, "Biman Bangladesh, US-Bangla, Novoair", "Several flights daily", 0},
    {0, 39, 0, 197.00, 600, 5.18, "Non-AC Tk 600 | AC Tk 800", "Every 30 min", 0},
    {0, 45, 0, 256.00, 900, 6.74, "Desh Travels / Grameen Travels / Hanif Enterprise -- Non-AC Tk 900 | AC Tk 1,100 | Business AC Tk 1,300 | Sleeper Tk 1,500", "Hourly, 06:00-23:00 + overnight", 0},
    {0, 45, 1, 343.00, 450, 6.00, "Silk City Express (753), Padma Express (759), Dhumketu Express (769), Banalata Express (791) -- Shovan Chair Tk 450-495 | Snigdha Tk 863-949 | AC Seat Tk 1,035-1,139", "Morning, afternoon & night departures", 4},
    {0, 45, 3, 256.00, 4000, 0.90, "US-Bangla, Novoair, Biman Bangladesh", "1-2 flights daily", 0},
    {0, 29, 0, 165.00, 700, 4.34, "Golden Line Tk 700 Non-AC / Tk 750 AC, stops at Purapara, Jessore; SP Golden Line Tk 750 (goldenlinebd.com + bdtickets)", "Every 30-60 min", 3},
    {0, 29, 3, 165.00, 3800, 0.80, "US-Bangla, Novoair, Biman Bangladesh", "1-2 flights daily", 0},
    {0, 36, 0, 212.00, 800, 5.58, "Tungipara Express / Dola / Royal Tk 800", "Hourly, 06:00-23:00", 0},
    {0, 36, 1, 290.00, 440, 5.00, "Sundarban Express (725), Chitra Express (763) -- Shovon Tk 440 | Shovan Chair Tk 525 (Chitra) - Tk 625 (Sundarban/Jahanabad via Padma Bridge) | Snigdha Tk 1,005-1,196 | AC Seat Tk 1,205-1,432 | AC Berth Tk 1,805-2,201", "Morning & night departures", 4},
    {0, 55, 0, 170.00, 650, 4.47, "Hanif / Sakura / Ena Tk 650-700 | Green Line Tk 1,200", "Every 30 min", 0},
    {0, 55, 2, 240.00, 650, 9.00, "Sadarghat launch (Shubharaj-9 / Sundarban-16 / Parabat-18 / Awlad-10 / Em Khan / Manami / Parabat-11/12 / Adventure, rotating daily) -- Seat Tk 650 | Single cabin Tk 1,300-1,400 | Double Tk 2,400-2,500 | VIP Tk 3,000-4,000 | Family cabin Tk 5,000 (attached washroom +Tk 200)", "Departs 9:00 PM daily from Sadarghat and Barishal", 0},
    {0, 55, 3, 170.00, 3500, 0.80, "US-Bangla, Novoair", "Daily flights", 0},
    {0, 30, 0, 190.00, 700, 5.00, "Shyamoli NR / Royal Tk 700 Non-AC; Hanif Tk 750; Golden Line Tk 800 Non-AC / Tk 850 AC, ~05:30-22:00 from Gulistan, Shibbari, Abdullahpur, Gabtoli, Saydabad (bdtickets + goldenlinebd.com)", "Every 30-60 min", 3},
    {0, 22, 3, 392.00, 5200, 1.20, "Biman Bangladesh, US-Bangla, Novoair", "Several flights daily", 0},
    {0, 51, 3, 340.00, 4500, 1.10, "Biman Bangladesh, US-Bangla, Novoair (Saidpur airport)", "Several flights daily", 0},
    {0, 19, 2, 85.00, 350, 3.50, "MV Sonar Tori, MV Bogdadia, MV Eagle (day & night launches)", "Every 30-60 min from Sadarghat", 0},
    {0, 58, 2, 195.00, 800, 9.00, "Large cabin launches (Karnaphuli, Tasrif class)", "Nightly departures ~20:00 from Sadarghat", 0},
    {0, 59, 2, 280.00, 1000, 11.00, "MV Sundarban, MV Jamal Sharif (large cabin launches)", "Evening departures from Sadarghat", 0},
    {3, 42, 0, 105.00, 336, 2.76, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {3, 42, 1, 105.00, 231, 2.00, "Ekota Express, Drutojan Express, Panchagarh Express (Jamuna Bridge crossing)", "Several daily", 0},
    {42, 39, 0, 72.00, 230, 1.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {42, 39, 1, 72.00, 158, 1.50, "Lalmoni Express, Rangpur Express, Kurigram Express, Burimari Express", "Several daily", 0},
    {39, 47, 0, 115.00, 368, 3.03, "Hanif, Shyamoli, SR Travels", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 45, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 52, 0, 135.00, 432, 3.55, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 40, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 41, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 48, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {39, 48, 1, 55.00, 121, 1.20, "Lalmoni Express, Burimari Express", "Daily departures", 0},
    {48, 47, 0, 80.00, 256, 2.11, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {48, 47, 1, 80.00, 176, 1.80, "Lalmoni Express, Burimari Express (via Kaunia)", "Daily departures", 0},
    {48, 49, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {47, 50, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {47, 50, 1, 45.00, 99, 1.00, "Lalmoni Express, Burimari Express", "Daily departures", 0},
    {50, 49, 0, 50.00, 160, 1.32, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {47, 49, 0, 60.00, 192, 1.58, "Hanif, Nabil, Kurigram Express (bus)", "Frequent departures, roughly 06:00-22:00", 0},
    {47, 52, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {47, 52, 1, 95.00, 209, 2.00, "Ekota Express, Drutojan Express, Panchagarh Express (via Parbatipur)", "Several daily", 0},
    {47, 51, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {52, 51, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {52, 54, 0, 90.00, 288, 2.37, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {52, 54, 1, 90.00, 198, 2.00, "Ekota Express (705), Drutojan Express (757), Panchagarh Express (793)", "Morning & night departures", 0},
    {52, 53, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {52, 53, 1, 55.00, 121, 1.20, "Ekota Express, Drutojan Express", "Several daily", 0},
    {54, 53, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {51, 54, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {40, 52, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {40, 41, 0, 40.00, 128, 1.05, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {41, 45, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {41, 46, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {45, 46, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {45, 46, 1, 55.00, 121, 1.20, "Rajshahi-Rohanpur commuter trains", "Several daily", 0},
    {45, 44, 0, 50.00, 160, 1.32, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {45, 44, 1, 50.00, 110, 1.00, "Silk City, Padma, Dhumketu, Barendra Express", "Several daily", 0},
    {44, 39, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {44, 42, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {44, 43, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {42, 43, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {42, 43, 1, 78.00, 172, 1.50, "Silk City, Padma, Dhumketu (Jamuna Bridge-Ishwardi)", "Several daily", 0},
    {43, 45, 0, 110.00, 352, 2.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {43, 45, 1, 110.00, 242, 2.20, "Silk City, Padma, Dhumketu, Madhumati (Ishwardi-Rajshahi)", "Several daily", 0},
    {43, 30, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 14, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 14, 1, 84.00, 185, 2.00, "Tista Express, Brahmaputra Express (towards Dewanganj)", "Daily departures", 0},
    {13, 16, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 16, 1, 40.00, 88, 1.20, "Haor Express, Mohua Commuter (towards Mohanganj)", "Daily departures", 0},
    {13, 15, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 7, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 7, 1, 75.00, 165, 2.00, "Bijoy Express", "Daily departure", 0},
    {13, 3, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 62, 0, 180.00, 576, 4.74, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {13, 39, 0, 175.00, 560, 4.61, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {14, 15, 0, 25.00, 80, 0.66, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {14, 3, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {14, 48, 0, 100.00, 320, 2.63, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {16, 65, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {16, 7, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {2, 3, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {2, 13, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {2, 6, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {6, 18, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {6, 18, 1, 60.00, 132, 1.20, "Parabat, Upakul, Mahanagar & most eastern intercity trains (via Bhairab)", "Several daily", 0},
    {6, 7, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {18, 7, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {18, 17, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {18, 17, 1, 85.00, 187, 1.80, "Mahanagar Provati/Godhuli, Chattala, Upakul (via Akhaura-Laksam)", "Several daily", 0},
    {18, 63, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {17, 20, 0, 90.00, 288, 2.37, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {17, 20, 1, 85.00, 187, 1.50, "Mahanagar Godhuli, Chattala, Cox's Bazar Express", "Several daily", 0},
    {17, 19, 0, 70.00, 224, 1.84, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {17, 19, 1, 85.00, 187, 2.00, "Meghna Express (729) via Laksam", "Daily departures", 0},
    {17, 28, 0, 110.00, 352, 2.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {17, 28, 1, 110.00, 242, 2.50, "Upakul Express (711) via Laksam", "Daily departures", 0},
    {17, 62, 0, 195.00, 624, 5.13, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {20, 21, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {20, 21, 1, 95.00, 209, 1.80, "Sonar Bangla, Mahanagar, Chattala, Turna", "Several daily", 0},
    {20, 28, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {20, 25, 0, 110.00, 352, 2.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {19, 27, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {19, 11, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {27, 28, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {27, 58, 2, 30.00, 150, 1.50, "Moju Chowdhury-Ilsha ferry & passenger launches", "Several daily", 0},
    {21, 22, 0, 148.00, 400, 3.89, "Soudia Tk 400 Non-AC; Hanif Express Tk 400 Non-AC; Purabi Tk 400 Non-AC / Tk 550 AC; Marsa Tk 450 Non-AC", "Every 30 min + overnight sleeper coaches", 0},
    {21, 22, 1, 150.00, 230, 3.00, "Cox's Bazar Express (813), Parjatak Express (815) -- Shovan Chair Tk 230 | Snigdha Tk 390", "Morning & night departures", 5},
    {22, 23, 0, 78.00, 250, 2.05, "Saint Martin Paribahan, local buses & microbus", "Every 30-60 min", 0},
    {21, 24, 0, 77.00, 220, 2.03, "S. Alam Tk 220 Non-AC; Paharika, local hill buses", "Every 30 min", 6},
    {21, 25, 0, 112.00, 358, 2.95, "Shanti Paribahan, local hill buses", "Frequent departures, roughly 06:00-22:00", 0},
    {21, 26, 0, 92.00, 250, 2.42, "S. Alam Tk 250 Non-AC; Purbani Express Tk 250 Non-AC; local hill buses & Chander Gari (jeep)", "Every 30-60 min", 6},
    {24, 25, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {24, 26, 0, 110.00, 352, 2.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {26, 22, 0, 145.00, 464, 3.82, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {21, 62, 0, 360.00, 1100, 9.47, "Hanif Tk 1,100 Non-AC; Soudia Tk 1,150 Non-AC, Tk 1,500 AC; sleeper coaches Tk 1,600 (bdtickets.com)", "Frequent departures, roughly 06:00-22:00", 1},
    {63, 62, 0, 105.00, 336, 2.76, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {63, 64, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {63, 64, 1, 55.00, 121, 1.20, "Parabat, Jayantika, Upaban, Kalni (Shaistaganj-Sreemangal)", "Several daily", 0},
    {64, 62, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {64, 62, 1, 60.00, 132, 1.30, "Parabat, Jayantika, Upaban, Kalni (Sreemangal-Sylhet)", "Several daily", 0},
    {62, 65, 0, 68.00, 218, 1.79, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {8, 9, 0, 38.00, 122, 1.00, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {8, 9, 1, 38.00, 84, 0.80, "Madhumati Express + local trains", "Several daily", 0},
    {8, 33, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {8, 10, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {8, 12, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {9, 30, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {9, 30, 1, 75.00, 165, 1.50, "Madhumati Express, Nakshikantha Express", "Daily departures", 0},
    {9, 4, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {4, 3, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {10, 11, 0, 35.00, 112, 0.92, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {10, 12, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {10, 55, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {11, 55, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {11, 5, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {5, 1, 0, 25.00, 80, 0.66, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {12, 36, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {12, 55, 0, 95.00, 304, 2.50, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {30, 29, 0, 85.00, 272, 2.24, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {30, 45, 0, 110.00, 352, 2.89, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {30, 36, 0, 135.00, 432, 3.55, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {30, 31, 0, 50.00, 160, 1.32, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {30, 31, 1, 45.00, 99, 1.00, "Sundarban Express, Chitra Express, Nakshikantha Express", "Several daily", 0},
    {30, 32, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {31, 35, 0, 35.00, 112, 0.92, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {35, 30, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {31, 29, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {31, 29, 1, 75.00, 165, 1.50, "Sundarban Express, Chitra Express, Benapole Express", "Several daily", 0},
    {32, 29, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {32, 33, 0, 40.00, 128, 1.05, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {32, 31, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {33, 34, 0, 35.00, 112, 0.92, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {34, 29, 0, 40.00, 128, 1.05, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {29, 36, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {29, 36, 1, 65.00, 70, 1.30, "Sundarban Express, Chitra Express, Nakshikantha Express -- Shovan Chair Tk 70 | Snigdha Tk 133", "Several daily", 5},
    {29, 38, 0, 75.00, 240, 1.97, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {36, 38, 0, 70.00, 224, 1.84, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {36, 37, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {37, 57, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {36, 55, 0, 135.00, 432, 3.55, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {55, 56, 0, 20.00, 64, 0.53, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {55, 57, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {55, 57, 2, 45.00, 200, 1.50, "Local passenger launches", "Several daily", 0},
    {55, 59, 0, 65.00, 208, 1.71, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {55, 58, 2, 60.00, 250, 2.50, "Ferries & launches via Laharhat", "Several daily", 0},
    {56, 57, 0, 25.00, 80, 0.66, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {57, 60, 0, 60.00, 192, 1.58, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {59, 60, 0, 45.00, 144, 1.18, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {59, 61, 0, 68.00, 218, 1.79, "Local buses & BRTC", "Every 30-60 min", 0},
    {60, 61, 0, 55.00, 176, 1.45, "Intercity & local buses (multiple private operators)", "Frequent departures, roughly 06:00-22:00", 0},
    {19, 55, 2, 130.00, 500, 5.00, "Passenger launches (day & night services)", "Daily departures", 0},
    {0, 22, 0, 392.00, 1100, 10.00, "Tanvir -- Non-AC Tk 1,100 | Eco AC Tk 1,300 | Business Tk 1,600 | Sleeper Tk 1,800-2,200; S. Alam Tk 1,150 Non-AC", "Frequent departures, day & night", 0},
    {0, 47, 0, 305.00, 900, 7.50, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 900 | Eco AC Tk 1,100 | Business AC Tk 1,400 | Sleeper Tk 1,500", "Frequent departures, day & night", 0},
    {0, 52, 0, 345.00, 1100, 8.50, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 1,100 | AC Tk 1,300 | Business AC Tk 1,500 | Sleeper Tk 1,600", "Frequent departures + overnight", 0},
    {0, 59, 0, 285.00, 750, 6.50, "Sakura Tk 750 Non-AC; Green Line Tk 1,200 AC Economy / Tk 1,500 AC Business (bdtickets.com)", "Frequent departures", 1},
    {0, 23, 0, 475.00, 1300, 12.00, "Shyamoli NR Tk 1,300 Non-AC; Relax King Tk 1,350 Non-AC; Euro Coach Tk 1,400 AC; AC sleepers Tk 1,955-2,300 (bdtickets.com)", "A few departures daily + overnight", 1},
    {0, 12, 0, 165.00, 500, 4.00, "Golden Line Tk 500-550 Non-AC via Padma Bridge; Hanif Tk 550 (goldenlinebd.com + bdtickets)", "Frequent departures", 3},
    {0, 61, 0, 365.00, 800, 8.00, "HR Express / Singapore Tk 800 Non-AC direct to Kuakata (bdtickets.com)", "Daily departures", 1},
    {0, 35, 0, 235.00, 800, 6.50, "Golden Line Tk 800 Non-AC / Tk 850 AC, ~06:00-22:25 (goldenlinebd.com)", "", 2},
    {0, 31, 0, 205.00, 800, 5.50, "Golden Line Tk 800 Non-AC on coaches to Meherpur/Gangni/Mujibnagar/Alamdanga, ~06:00-22:25 (goldenlinebd.com)", "", 2},
    {0, 33, 0, 170.00, 700, 4.50, "Golden Line Tk 700 Non-AC / Tk 800 AC on coaches via Magura, ~05:30-22:45 (goldenlinebd.com)", "", 2},
    {0, 32, 0, 185.00, 800, 5.00, "Golden Line Tk 800 Non-AC / Tk 850 AC, ~05:30-22:25 (goldenlinebd.com)", "", 2},
    {0, 9, 0, 115.00, 600, 3.00, "Golden Line Tk 600-650 Non-AC / Tk 700 AC from ~05:30 (goldenlinebd.com)", "", 2},
    {0, 57, 0, 185.00, 750, 7.00, "Golden Line Tk 750 Non-AC, Gabtoli 06:30 and 16:00 via Nazirpur (ferry) (goldenlinebd.com)", "", 2},
    {21, 23, 0, 290.00, 700, 6.00, "Soudia Coach Service Tk 700 Non-AC, Cinema Palace/Dampara → Naitangpara, ~6h (bdtickets.com)", "", 1},
    {36, 21, 0, 335.00, 1300, 10.25, "Soudia Coach Service Tk 1,300 Non-AC, Royal bus stand → Dampara, ~10h15 (bdtickets.com)", "", 1},
    {0, 22, 1, 414.00, 685, 8.50, "Cox's Bazar Express (813), Parjatak Express (815) -- Shovan Chair Tk 685 | Snigdha Tk 1,449 | AC Seat Tk 1,740", "Night & morning departures", 4},
    {0, 47, 1, 411.00, 680, 9.50, "Rangpur Express (771), Kurigram Express, Burimari Express -- Shovan Chair Tk 680 | Snigdha Tk 1,300 | AC Seat Tk 1,559", "Morning & night departures", 4},
    {0, 52, 1, 420.00, 470, 9.50, "Ekota Express (705), Drutojan Express (757), Panchagarh Express (793) -- Shovan Chair Tk 470 | Snigdha Tk 905 | AC Seat Tk 1,085 | AC Berth Tk 1,625", "Morning & night departures", 4},
    {0, 54, 1, 510.00, 595, 10.50, "Panchagarh Express (793), Ekota Express (705), Drutojan Express (757) -- Shovan Chair Tk 595 | Snigdha Tk 1,140 | AC Seat Tk 1,370 | AC Berth Tk 2,055", "Morning, afternoon & night departures", 4},
    {36, 45, 1, 295.00, 290, 6.50, "Kapotaksha Express, Sagardari Express -- Shovon Tk 290 | Shovan Chair Tk 350 | Snigdha Tk 670", "Daily departures", 4},
    {0, 50, 1, 427.00, 660, 9.50, "Lalmoni Express (751), Burimari Express (809) | Shovan Chair Tk 660 | Snigdha Tk 1,160", "", 5},
    {0, 16, 1, 185.00, 215, 4.50, "Haor Express (777), Mohanganj Express (789), Mohua Commuter | Shovan Chair Tk 215 | Snigdha Tk 410", "", 5},
    {0, 28, 1, 210.00, 295, 6.00, "Upakul Express (711), Noakhali Mail | Shovan Chair Tk 295 | Snigdha Tk 565", "", 5},
    {0, 14, 1, 173.00, 180, 4.50, "Tista Express (707), Agnibina (735), Brahmaputra (743), Jamuna (745), Jamalpur Express (799) | Shovan Chair Tk 180 | Snigdha Tk 350", "", 5},
    {0, 18, 1, 105.00, 140, 2.00, "Parabat (709), Jayantika (717), Upaban (739), Kalni (773), Mohanagar, Turna, Chattala | Shovan Chair Tk 140 | Snigdha Tk 265", "", 5},
    {0, 54, 0, 435.00, 1100, 11.45, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 1,100 | AC Tk 1,300 | Business AC Tk 1,500 | Sleeper Tk 1,600", "Frequent departures, day & night", 0},
    {0, 53, 0, 430.00, 1100, 11.32, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 1,100 | AC Tk 1,300 | Business AC Tk 1,500 | Sleeper Tk 1,600", "Frequent departures, day & night", 0},
    {0, 51, 0, 383.00, 1000, 10.08, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 1,000 | Eco AC Tk 1,200 | Business AC Tk 1,500 | Sleeper Tk 1,600", "Frequent departures, day & night", 0},
    {0, 50, 0, 358.00, 1000, 9.42, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 1,000 | Eco AC Tk 1,200 | Business AC Tk 1,500 | Sleeper Tk 1,600", "Frequent departures, day & night", 0},
    {0, 48, 0, 283.00, 800, 7.45, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 800 | Eco AC Tk 1,000 | Business AC Tk 1,300 | Sleeper Tk 1,400", "Frequent departures, day & night", 0},
    {0, 42, 0, 136.00, 450, 3.58, "SI Travels / Zenin Express -- Non-AC Tk 450", "Frequent departures", 0},
    {0, 43, 0, 212.00, 700, 5.58, "Pabna Express / C Line -- Non-AC Tk 700 | Eco AC Tk 900 | Business AC Tk 1,000", "Frequent departures", 0},
    {0, 40, 0, 281.00, 900, 7.39, "Orin / SR Travels / Hanif Enterprise -- Non-AC Tk 900 | Eco AC Tk 1,100 | Business AC Tk 1,400 | Sleeper Tk 1,500", "Frequent departures, day & night", 0},
    {0, 46, 0, 323.00, 1000, 8.50, "Desh Travels / Grameen Travels / Hanif Enterprise -- Non-AC Tk 1,000 | AC Tk 1,200 | Business AC Tk 1,400 | Sleeper Tk 1,600", "Frequent departures, day & night", 0},
    {0, 41, 0, 265.00, 600, 6.97, "Non-AC Tk 600 | AC Tk 800", "Frequent departures", 0},
    {0, 44, 0, 211.00, 800, 5.55, "Desh Travels / Grameen Travels / Hanif Enterprise -- Non-AC Tk 800 | AC Tk 1,000 | Business AC Tk 1,200 | Sleeper Tk 1,400", "Frequent departures", 0},
    {0, 26, 0, 313.00, 850, 8.24, "Tanvir -- Non-AC Tk 850 | Eco AC Tk 1,050 | Business Tk 1,350 | Sleeper Tk 1,550-1,950", "Frequent departures, day & night", 0},
    {0, 20, 0, 148.00, 600, 3.89, "Tanvir -- Non-AC Tk 600 | Eco AC Tk 800 | Business Tk 1,100 | Sleeper Tk 1,300-1,700", "Frequent departures", 0},
    {0, 25, 0, 254.00, 800, 6.68, "Tanvir -- Non-AC Tk 800 | Eco AC Tk 1,000 | Business Tk 1,300 | Sleeper Tk 1,500-1,900", "Frequent departures, day & night", 0},
    {0, 28, 0, 165.00, 600, 4.34, "Lal Sabuj / Nilachol / Sara Express -- Non-AC Tk 600 | AC Tk 650", "Frequent departures", 0},
    {0, 24, 0, 293.00, 900, 7.71, "Tanvir -- Non-AC Tk 900 | Eco AC Tk 1,100 | Business Tk 1,400 | Sleeper Tk 1,600-2,000", "Frequent departures, day & night", 0},
    {0, 11, 0, 71.00, 250, 1.87, "Shariatpur Super Service / Happy / Kirtinasha / BRTC -- Non-AC Tk 250", "", 0},
    {0, 15, 0, 190.00, 550, 5.00, "Shotota Express Tk 550 Non-AC; Sun Line / AC Deluxe Tk 600 AC; Prime Comforter Tk 700 Business AC", "", 0},
    {0, 27, 0, 128.00, 450, 3.37, "Jonaki Tk 450 Non-AC; Econo Tk 550 Non-AC; Royal Coach Tk 600 AC", "", 0},
    {0, 34, 0, 133.00, 500, 3.50, "Narail Express Tk 500 Non-AC; Hanif Tk 600 Non-AC; Green Line Tk 950 Economy AC", "", 0},
    {0, 37, 0, 177.00, 730, 4.66, "Dola Tk 730 Non-AC; Falguni / Ema / Comfort Line", "", 0},
    {0, 38, 0, 228.00, 800, 6.00, "SP Golden Line / Hanif / Sundarban / Tungipara -- Non-AC Tk 650-800 | AC Tk 800-1,150", "", 0},
    {0, 49, 0, 373.00, 800, 9.82, "Alangker Classic Tk 800 Non-AC | Tk 1,000 Econ AC | Tk 1,200 Business AC; Hanif / Nabil / Haque Tk 950 Non-AC", "", 0},
    {0, 56, 0, 185.00, 700, 4.87, "Sakura Tk 700 Non-AC; Hanif Tk 700 Non-AC; Labiba Tk 750 Non-AC", "", 0},
    {0, 60, 0, 248.00, 750, 6.53, "Ena Tk 750-800 Non-AC; Hanif / Sakura Tk 800 Non-AC; Labiba Tk 850 Non-AC", "", 0},
    {0, 63, 0, 155.00, 520, 4.08, "Ena -- Non-AC Tk 520 | AC Tk 700", "", 0},
    {0, 64, 0, 203.00, 620, 5.34, "Shyamoli Tk 620 Non-AC; Ena / Hanif / Bilash Tk 650 Non-AC; Bilash Premium Tk 750 AC; Ena Tk 850 AC; Hanif Tk 1,200 AC", "", 0},
    {0, 65, 0, 300.00, 900, 7.89, "Hanif Tk 900-950 Non-AC; Ena / Bilash Tk 910 Non-AC; Shyamoli Tk 950 Non-AC; Ena Tk 1,200 AC", "", 0},
    {0, 14, 0, 179.00, 386, 4.71, "Rajib / Ena / Diganta -- Non-AC Tk 386-492 (official BRTA fare)", "", 0},
    {0, 16, 0, 159.00, 400, 4.18, "Raf Raf Enterprise -- Non-AC Tk 400", "", 0},
    {0, 18, 0, 84.00, 310, 2.21, "Shohagh Tk 310 Non-AC; Labiba / Kazi / Tisha Tk 330-350 Non-AC", "", 0},
    {0, 19, 0, 88.00, 400, 2.32, "Padma Exclusive / Al-Arafah -- Non-AC Tk 400", "", 0},
};

/* Where a "real" (checked) fare came from. Code 5 is the rail guide. */
static const char *real_source(int code)
{
    switch (code) {
    case 1: return "Real fare - bdtickets";
    case 2: return "Real fare - goldenlinebd.com";
    case 3: return "Real fare - bdtickets + Golden Line";
    case 4: return "Real fare - Rail.bd";
    case 5: return "Train fare - rail guide";
    case 6: return "Real fare - S. Alam";
    default: return "";
    }
}

/* ------------------------- small helpers ------------------------- */

/* Print a fare with commas: 2400 -> "2,400" */
static void fmt_money(int taka, char *buf, size_t size)
{
    char digits[24];
    snprintf(digits, sizeof digits, "%d", taka);
    int len = (int)strlen(digits), out = 0;
    for (int i = 0; i < len && out < (int)size - 2; i++) {
        if (i > 0 && (len - i) % 3 == 0) buf[out++] = ',';
        buf[out++] = digits[i];
    }
    buf[out] = '\0';
}

/* Print hours as "5h 35m" (or "45m" under one hour) */
static void fmt_time(double hours, char *buf, size_t size)
{
    int mins = (int)(hours * 60 + 0.5);
    if (mins >= 60)
        snprintf(buf, size, "%dh %02dm", mins / 60, mins % 60);
    else
        snprintf(buf, size, "%dm", mins);
}

/* Read one line of input, trimmed. Returns 0 on end-of-input. */
static int read_line(char *buf, size_t size)
{
    if (!fgets(buf, (int)size, stdin)) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

/* Ask for a whole number between lo and hi. Returns -1 on end-of-input. */
static int read_number(const char *prompt, int lo, int hi)
{
    char line[128];
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(line, sizeof line)) return -1;
        char *end;
        long v = strtol(line, &end, 10);
        if (end != line && v >= lo && v <= hi) return (int)v;
        printf("  Please type a number from %d to %d.\n", lo, hi);
    }
}

/* Case-insensitive "contains", ignoring spaces and punctuation,
   so typing "coxs" still finds Cox's Bazar. */
static int contains_ci(const char *text, const char *part)
{
    char a[96], b[96];
    int na = 0, nb = 0;
    for (const char *p = text; *p && na < 95; p++)
        if (isalnum((unsigned char)*p)) a[na++] = tolower((unsigned char)*p);
    for (const char *p = part; *p && nb < 95; p++)
        if (isalnum((unsigned char)*p)) b[nb++] = tolower((unsigned char)*p);
    a[na] = b[nb] = '\0';
    return nb > 0 && strstr(a, b) != NULL;
}

/* ---- Binary Search (CSE 213): place lookup by name ----
   Binary search needs sorted data, so once at start-up we sort the
   place indexes by name with Quick Sort (below), then each lookup
   halves the search space: O(log n) comparisons for 66 places.
   Names are normalised (lowercase, letters/digits only) so
   "cox", "Cox's" and "COXS BAZAR" all match Cox's Bazar. */

static void normalize_name(const char *in, char *out, size_t size)
{
    size_t n = 0;
    for (const char *p = in; *p && n < size - 1; p++)
        if (isalnum((unsigned char)*p))
            out[n++] = (char)tolower((unsigned char)*p);
    out[n] = '\0';
}

/* Compare two places by normalised name (for sorting/searching). */
static int cmp_place_names(int a, int b)
{
    char na[96], nb[96];
    normalize_name(PLACES[a].name, na, sizeof na);
    normalize_name(PLACES[b].name, nb, sizeof nb);
    return strcmp(na, nb);
}

/* Quick Sort (CSE 213) on place indexes, by name.
   Average O(n log n); used once to prepare for Binary Search. */
static void quick_sort_place_idx(int *a, int lo, int hi)
{
    if (lo >= hi) return;
    int pivot = a[(lo + hi) / 2];
    int i = lo, j = hi;
    while (i <= j) {
        while (cmp_place_names(a[i], pivot) < 0) i++;
        while (cmp_place_names(a[j], pivot) > 0) j--;
        if (i <= j) {
            int t = a[i]; a[i] = a[j]; a[j] = t;
            i++; j--;
        }
    }
    quick_sort_place_idx(a, lo, j);
    quick_sort_place_idx(a, i, hi);
}

static int sorted_places[N_PLACES];  /* place indexes, sorted by name */
static int sorted_places_ready;

static void build_sorted_places(void)
{
    if (sorted_places_ready) return;
    for (int i = 0; i < N_PLACES; i++) sorted_places[i] = i;
    quick_sort_place_idx(sorted_places, 0, N_PLACES - 1);
    sorted_places_ready = 1;
}

/* Binary Search for an exact place name. Returns index or -1. */
static int binary_search_place(const char *name)
{
    build_sorted_places();
    char key[96];
    normalize_name(name, key, sizeof key);
    int lo = 0, hi = N_PLACES - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;            /* halve the search space */
        char mid_name[96];
        normalize_name(PLACES[sorted_places[mid]].name,
                       mid_name, sizeof mid_name);
        int c = strcmp(key, mid_name);
        if (c == 0) return sorted_places[mid];
        if (c < 0) hi = mid - 1;
        else       lo = mid + 1;
    }
    return -1;
}

/* Binary Search for a name prefix: find the first name that could
   start with the prefix (lower bound), then collect the matches
   that follow it in sorted order. Returns how many matched. */
static int binary_search_prefix(const char *prefix, int *matches)
{
    build_sorted_places();
    char key[96];
    normalize_name(prefix, key, sizeof key);
    size_t klen = strlen(key);
    if (klen == 0) return 0;

    int lo = 0, hi = N_PLACES;              /* lower-bound binary search */
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        char mid_name[96];
        normalize_name(PLACES[sorted_places[mid]].name,
                       mid_name, sizeof mid_name);
        if (strcmp(mid_name, key) < 0) lo = mid + 1;
        else                           hi = mid;
    }
    int count = 0;
    for (int i = lo; i < N_PLACES; i++) {
        char name[96];
        normalize_name(PLACES[sorted_places[i]].name, name, sizeof name);
        if (strncmp(name, key, klen) != 0) break;
        matches[count++] = sorted_places[i];
    }
    return count;
}

/* Show all 66 places, grouped by division, with their numbers. */
static void print_place_list(void)
{
    const char *div = "";
    for (int i = 0; i < N_PLACES; i++) {
        if (strcmp(PLACES[i].division, div) != 0) {
            div = PLACES[i].division;
            printf("\n  %s Division:\n", div);
        }
        printf("    %2d. %s\n", i + 1, PLACES[i].name);
    }
    printf("\n");
}

/* Let the user pick a place by number or by typing part of its name.
   Type "list" to see all places. Returns place index, or -1 on EOF. */
static int choose_place(const char *prompt)
{
    char line[128];
    for (;;) {
        printf("%s (number or name, 'list' = all places): ", prompt);
        fflush(stdout);
        if (!read_line(line, sizeof line)) return -1;
        if (line[0] == '\0') continue;
        if (contains_ci("list", line) && strlen(line) <= 4) {
            print_place_list();
            continue;
        }
        /* a number? */
        char *end;
        long v = strtol(line, &end, 10);
        if (end != line && *end == '\0') {
            if (v >= 1 && v <= N_PLACES) return (int)v - 1;
            printf("  Place numbers go from 1 to %d.\n", N_PLACES);
            continue;
        }
        /* a name: Binary Search exact match first, then Binary
           Search prefix matches, then partial-match fallback */
        int exact = binary_search_place(line);
        if (exact >= 0) return exact;
        int matches[N_PLACES];
        int count = binary_search_prefix(line, matches);
        if (count == 0) {
            /* fallback: typed text inside the name, e.g. "bazar" */
            for (int i = 0; i < N_PLACES; i++)
                if (contains_ci(PLACES[i].name, line))
                    matches[count++] = i;
        }
        if (count == 1) return matches[0];
        if (count == 0) {
            printf("  No place matches \"%s\". Try again or type 'list'.\n", line);
            continue;
        }
        printf("  Which one?\n");
        for (int i = 0; i < count; i++)
            printf("    %2d. %s (%s)\n", matches[i] + 1,
                   PLACES[matches[i]].name, PLACES[matches[i]].division);
    }
}

/* ------------------------- routes ------------------------- */

/* One complete way from A to B: a list of edges (legs). */
typedef struct {
    int edge[MAX_LEGS];        /* indexes into EDGES */
    int legs;
    int cost;                  /* total fare, 1 passenger */
    double dist;               /* total km */
    double time;               /* total hours */
} Route;

/* The other end of an edge, seen from place p. */
static int other_end(const Edge *e, int p)
{
    return e->a == p ? e->b : e->a;
}

/* Fill in a route's totals from its legs. */
static void route_totals(Route *r)
{
    r->cost = 0; r->dist = 0; r->time = 0;
    for (int i = 0; i < r->legs; i++) {
        r->cost += EDGES[r->edge[i]].cost;
        r->dist += EDGES[r->edge[i]].dist;
        r->time += EDGES[r->edge[i]].time;
    }
}

/* Places a route passes through, in order: start, stops..., end. */
static int route_places(const Route *r, int from, int *places)
{
    places[0] = from;
    for (int i = 0; i < r->legs; i++)
        places[i + 1] = other_end(&EDGES[r->edge[i]], places[i]);
    return r->legs + 1;
}

/* ---- Sorting algorithms (CSE 213) ----
   Merge Sort orders the All-routes (DFS) results.
   Quick Sort orders fare lists (direct bus list, cheapest places,
   place explorer, MST edges). Both are written by hand here -
   no library qsort - so every step can be explained in viva. */

static int sort_by_time;   /* 0 = cheapest first, 1 = fastest first */
static int cmp_routes(const Route *a, const Route *b)
{
    if (sort_by_time) {
        if (a->time != b->time) return a->time < b->time ? -1 : 1;
        return a->cost - b->cost;
    }
    if (a->cost != b->cost) return a->cost - b->cost;
    return a->time < b->time ? -1 : a->time > b->time;
}

/* Merge Sort: divide the array in half, sort each half, then merge
   the two sorted halves. Always O(n log n), stable, O(n) extra
   memory for the temporary array. */
static void merge_sort_routes_rec(Route *a, Route *tmp, int lo, int hi)
{
    if (hi - lo <= 1) return;               /* 0 or 1 item: sorted */
    int mid = (lo + hi) / 2;
    merge_sort_routes_rec(a, tmp, lo, mid); /* sort left half  */
    merge_sort_routes_rec(a, tmp, mid, hi); /* sort right half */
    int i = lo, j = mid, k = lo;           /* merge the halves */
    while (i < mid && j < hi)
        tmp[k++] = cmp_routes(&a[i], &a[j]) <= 0 ? a[i++] : a[j++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    for (i = lo; i < hi; i++) a[i] = tmp[i];
}

static void merge_sort_routes(Route *a, int n)
{
    if (n <= 1) return;
    Route *tmp = malloc((size_t)n * sizeof(Route));
    if (!tmp) return;                       /* out of memory: leave as-is */
    merge_sort_routes_rec(a, tmp, 0, n);
    free(tmp);
}

/* Quick Sort on edge indexes, by fare (cheapest first).
   Pick a pivot, partition smaller fares left / bigger right,
   then sort each side. Average O(n log n), worst O(n^2). */
static void quick_sort_edge_idx(int *a, int lo, int hi)
{
    if (lo >= hi) return;
    int pivot = a[(lo + hi) / 2];
    int i = lo, j = hi;
    while (i <= j) {
        while (EDGES[a[i]].cost < EDGES[pivot].cost ||
               (EDGES[a[i]].cost == EDGES[pivot].cost && a[i] < pivot)) i++;
        while (EDGES[a[j]].cost > EDGES[pivot].cost ||
               (EDGES[a[j]].cost == EDGES[pivot].cost && a[j] > pivot)) j--;
        if (i <= j) {
            int t = a[i]; a[i] = a[j]; a[j] = t;
            i++; j--;
        }
    }
    quick_sort_edge_idx(a, lo, j);
    quick_sort_edge_idx(a, i, hi);
}

/* One reachable place with its cheapest route (budget list). */
typedef struct { int place; Route route; } Reachable;

/* Quick Sort on reachable places, by cheapest fare
   (fare ties broken by shorter time, so order is deterministic). */
static int cmp_reachable(const Reachable *a, const Reachable *b)
{
    if (a->route.cost != b->route.cost)
        return a->route.cost - b->route.cost;
    if (a->route.time != b->route.time)
        return a->route.time < b->route.time ? -1 : 1;
    return a->place - b->place;
}

static void quick_sort_reachable(Reachable *a, int lo, int hi)
{
    if (lo >= hi) return;
    Reachable pivot = a[(lo + hi) / 2];
    int i = lo, j = hi;
    while (i <= j) {
        while (cmp_reachable(&a[i], &pivot) < 0) i++;
        while (cmp_reachable(&a[j], &pivot) > 0) j--;
        if (i <= j) {
            Reachable t = a[i]; a[i] = a[j]; a[j] = t;
            i++; j--;
        }
    }
    quick_sort_reachable(a, lo, j);
    quick_sort_reachable(a, i, hi);
}

/* ---- Dijkstra: best route using only the modes in mask ----
   Classic O(V^2) version, no heap needed for 66 places.
   by_time = 0 optimises fare (cheapest), by_time = 1 optimises
   journey time (fastest). Returns 1 and fills *out if a route
   exists, else 0. */
static int dijkstra_route(int from, int to, int mask, int by_time,
                          Route *out)
{
    double best[N_PLACES];     /* best known fare/time to each place */
    int prev_edge[N_PLACES];   /* edge we arrived by */
    int done[N_PLACES];
    for (int i = 0; i < N_PLACES; i++) {
        best[i] = INF; prev_edge[i] = -1; done[i] = 0;
    }
    best[from] = 0;

    for (;;) {
        /* pick the not-yet-finished place with the smallest fare */
        int u = -1;
        for (int i = 0; i < N_PLACES; i++)
            if (!done[i] && best[i] < INF && (u < 0 || best[i] < best[u]))
                u = i;
        if (u < 0 || u == to) break;
        done[u] = 1;
        /* relax every connection leaving u */
        for (int i = 0; i < N_EDGES; i++) {
            const Edge *e = &EDGES[i];
            if (!(mask & (1 << e->mode))) continue;
            if (e->a != u && e->b != u) continue;
            int v = other_end(e, u);
            double w = by_time ? e->time : e->cost;
            if (best[u] + w < best[v]) {
                best[v] = best[u] + w;
                prev_edge[v] = i;
            }
        }
    }
    if (best[to] >= INF) return 0;          /* no way with these modes */

    /* walk backwards from "to" to rebuild the route */
    int rev[MAX_LEGS], n = 0, at = to;
    while (at != from) {
        int ei = prev_edge[at];
        if (ei < 0 || n >= MAX_LEGS) return 0;
        rev[n++] = ei;
        at = other_end(&EDGES[ei], at);
    }
    out->legs = n;
    for (int i = 0; i < n; i++) out->edge[i] = rev[n - 1 - i];
    route_totals(out);
    return 1;
}

/* Cheapest route (Dijkstra on fare) and fastest route (on time). */
static int cheapest_route(int from, int to, int mask, Route *out)
{
    return dijkstra_route(from, to, mask, 0, out);
}
static int fastest_route(int from, int to, int mask, Route *out)
{
    return dijkstra_route(from, to, mask, 1, out);
}

/* The direct (single-leg, no change) service of one mode, if any.
   If several exist, the cheapest one wins. Returns 1 if found. */
static int direct_route(int from, int to, int mode, Route *out)
{
    int found = -1;
    for (int i = 0; i < N_EDGES; i++) {
        const Edge *e = &EDGES[i];
        if (e->mode != mode) continue;
        if (!((e->a == from && e->b == to) || (e->a == to && e->b == from)))
            continue;
        if (found < 0 || e->cost < EDGES[found].cost) found = i;
    }
    if (found < 0) return 0;
    out->legs = 1;
    out->edge[0] = found;
    route_totals(out);
    return 1;
}

/* ---- BFS: route with the fewest legs / changes (CSE 213) ----
   Breadth-first search explores places level by level using a
   queue: first every place 1 leg away, then 2 legs, and so on.
   The first time it reaches the destination, that route uses the
   minimum possible number of legs - so the fewest changes.
   (Dijkstra minimises fare/time; BFS minimises legs.)
   Runs in O(V + E). Returns 1 if a route exists. */
static int bfs_route(int from, int to, int mask, Route *out)
{
    int visited[N_PLACES];
    int prev_edge[N_PLACES];   /* edge we first arrived by */
    int queue[N_PLACES];       /* the BFS queue */
    int head = 0, tail = 0;
    for (int i = 0; i < N_PLACES; i++) {
        visited[i] = 0;
        prev_edge[i] = -1;
    }
    visited[from] = 1;
    queue[tail++] = from;

    while (head < tail) {
        int u = queue[head++];              /* take from queue front */
        if (u == to) break;
        for (int i = 0; i < N_EDGES; i++) {
            const Edge *e = &EDGES[i];
            if (!(mask & (1 << e->mode))) continue;
            if (e->a != u && e->b != u) continue;
            int v = other_end(e, u);
            if (visited[v]) continue;       /* seen at a smaller level */
            visited[v] = 1;
            prev_edge[v] = i;
            queue[tail++] = v;              /* add to queue back */
        }
    }
    if (!visited[to]) return 0;

    /* walk backwards from "to" to rebuild the route */
    int rev[MAX_LEGS], n = 0, at = to;
    while (at != from) {
        int ei = prev_edge[at];
        if (ei < 0 || n >= MAX_LEGS) return 0;
        rev[n++] = ei;
        at = other_end(&EDGES[ei], at);
    }
    out->legs = n;
    for (int i = 0; i < n; i++) out->edge[i] = rev[n - 1 - i];
    route_totals(out);
    return 1;
}

/* Print one result block, like the site's Best route cards. */
static void print_block(const char *label, int from, const Route *r,
                        int passengers)
{
    char money[32], per[32], tbuf[32];
    fmt_money(r->cost * passengers, money, sizeof money);
    fmt_money(r->cost, per, sizeof per);
    fmt_time(r->time, tbuf, sizeof tbuf);

    int places[MAX_LEGS + 1];
    int n = route_places(r, from, places);

    printf("\n  [%s]\n", label);
    printf("  ");
    for (int i = 0; i < n; i++)
        printf("%s%s", i ? " -> " : "", PLACES[places[i]].name);
    printf("\n  %.0f km | %s | %d leg%s | Total fare Tk %s",
           r->dist, tbuf, r->legs, r->legs == 1 ? "" : "s", money);
    if (passengers > 1)
        printf("  (Tk %s x %d passengers)", per, passengers);
    printf("\n");

    for (int i = 0; i < r->legs; i++) {
        const Edge *e = &EDGES[r->edge[i]];
        char leg_money[32], leg_time[32];
        fmt_money(e->cost, leg_money, sizeof leg_money);
        fmt_time(e->time, leg_time, sizeof leg_time);
        printf("    %d. %s -> %s by %s | %.0f km | %s | Tk %s\n",
               i + 1, PLACES[places[i]].name, PLACES[places[i + 1]].name,
               MODE_NAME[e->mode], e->dist, leg_time, leg_money);
        printf("       %s\n", e->service);
        if (e->schedule[0]) printf("       Schedule: %s\n", e->schedule);
        if (e->real) printf("       %s\n", real_source(e->real));
    }
}

/* ---- Minimum Spanning Tree: Prim + Kruskal (CSE 213) ----
   Question: what is the cheapest network of connections that joins
   all 66 places together? Edge weight = headline fare, all modes.
   A spanning tree of 66 places has exactly 65 edges and no cycles.
   Both classic algorithms are implemented; they must agree on the
   total cost. If the graph were disconnected, each returns a
   minimum spanning FOREST and reports the component count. */

/* Prim's algorithm: grow ONE tree. Start at Dhaka; repeatedly add
   the cheapest connection from the tree to a place outside it.
   This O(V^2) version keeps, for each outside place, its cheapest
   connecting edge - same shape as Dijkstra, easy to explain. */
static int prim_mst(int *mst_edges, int *total_out, int *components_out)
{
    int in_tree[N_PLACES];
    int best_edge[N_PLACES];   /* cheapest edge joining place to tree */
    int count = 0, total = 0, components = 0;
    for (int i = 0; i < N_PLACES; i++) {
        in_tree[i] = 0;
        best_edge[i] = -1;
    }
    for (int start = 0; start < N_PLACES; start++) {
        if (in_tree[start]) continue;
        components++;                       /* a new tree begins */
        in_tree[start] = 1;
        for (int i = 0; i < N_PLACES; i++)
            if (!in_tree[i]) best_edge[i] = -1;  /* forget old tree */
        for (;;) {
            /* refresh cheapest connection for every outside place */
            for (int i = 0; i < N_EDGES; i++) {
                const Edge *e = &EDGES[i];
                int outside = -1;
                if (in_tree[e->a] && !in_tree[e->b]) outside = e->b;
                if (in_tree[e->b] && !in_tree[e->a]) outside = e->a;
                if (outside < 0) continue;
                if (best_edge[outside] < 0 ||
                    e->cost < EDGES[best_edge[outside]].cost)
                    best_edge[outside] = i;
            }
            /* add the outside place with the cheapest connection */
            int pick = -1;
            for (int p = 0; p < N_PLACES; p++) {
                if (in_tree[p] || best_edge[p] < 0) continue;
                if (pick < 0 ||
                    EDGES[best_edge[p]].cost < EDGES[best_edge[pick]].cost)
                    pick = p;
            }
            if (pick < 0) break;            /* this tree cannot grow */
            in_tree[pick] = 1;
            mst_edges[count++] = best_edge[pick];
            total += EDGES[best_edge[pick]].cost;
            best_edge[pick] = -1;
        }
    }
    *total_out = total;
    *components_out = components;
    return count;
}

/* Union-Find (disjoint set) with path compression + union by rank:
   Kruskal's cycle test. find(x) = representative of x's group. */
static int uf_parent[N_PLACES];
static int uf_rank[N_PLACES];

static int uf_find(int x)
{
    if (uf_parent[x] != x)
        uf_parent[x] = uf_find(uf_parent[x]);   /* path compression */
    return uf_parent[x];
}

static void uf_union(int a, int b)
{
    a = uf_find(a);
    b = uf_find(b);
    if (a == b) return;
    if (uf_rank[a] < uf_rank[b]) { int t = a; a = b; b = t; }
    uf_parent[b] = a;                           /* union by rank */
    if (uf_rank[a] == uf_rank[b]) uf_rank[a]++;
}

/* Kruskal's algorithm: sort ALL connections by fare (Quick Sort),
   then take each one if it joins two different groups - skip it
   if it would form a cycle. Greedy choice, proven optimal. */
static int kruskal_mst(int *mst_edges, int *total_out, int *components_out)
{
    int order[N_EDGES];
    for (int i = 0; i < N_EDGES; i++) order[i] = i;
    quick_sort_edge_idx(order, 0, N_EDGES - 1); /* cheapest first */

    for (int i = 0; i < N_PLACES; i++) {
        uf_parent[i] = i;                   /* each place its own group */
        uf_rank[i] = 0;
    }
    int count = 0, total = 0;
    for (int i = 0; i < N_EDGES && count < N_PLACES - 1; i++) {
        const Edge *e = &EDGES[order[i]];
        if (uf_find(e->a) == uf_find(e->b)) continue;  /* cycle: skip */
        uf_union(e->a, e->b);
        mst_edges[count++] = order[i];
        total += e->cost;
    }
    int components = 0;
    for (int i = 0; i < N_PLACES; i++)
        if (uf_find(i) == i) components++;
    *total_out = total;
    *components_out = components;
    return count;
}

/* ------------------------- trip history -------------------------
   Every Plan / Fastest search this session is remembered, so the
   Trip history menu can list it and show its result again. */

#define MAX_HISTORY 50
typedef struct {
    int kind;                  /* 0=Plan 1=Fastest 2=Fewest changes (BFS) */
    int from, to;
    int vehicle;               /* -1 = All vehicles */
    int passengers;
} HistoryItem;

static HistoryItem history[MAX_HISTORY];
static int history_count;

static void add_history(int kind, int from, int to, int vehicle,
                        int passengers)
{
    if (history_count >= MAX_HISTORY) return;
    history[history_count].kind = kind;
    history[history_count].from = from;
    history[history_count].to = to;
    history[history_count].vehicle = vehicle;
    history[history_count].passengers = passengers;
    history_count++;
}

/* Show a Plan-a-trip result (also used to replay from history). */
static void show_plan_result(int from, int to, int vehicle, int passengers)
{
    printf("\n=== Best route: %s -> %s ===\n",
           PLACES[from].name, PLACES[to].name);

    if (vehicle >= 0) {
        /* Single vehicle: only that vehicle's way.
           Direct service first, then cheapest by that mode. */
        Route direct, cheapest;
        int has_direct = direct_route(from, to, vehicle, &direct);
        cheapest_route(from, to, 1 << vehicle, &cheapest);
        char label[64];
        if (has_direct && cheapest.legs == 1 &&
            cheapest.edge[0] == direct.edge[0]) {
            snprintf(label, sizeof label, "Direct %s - Cheapest",
                     MODE_NAME[vehicle]);
            print_block(label, from, &direct, passengers);
        } else {
            if (has_direct) {
                snprintf(label, sizeof label, "Direct %s", MODE_NAME[vehicle]);
                print_block(label, from, &direct, passengers);
            }
            print_block("Cheapest", from, &cheapest, passengers);
        }
        return;
    }

    /* All vehicles: Direct Bus first, then Direct Train if it exists,
       then Cheapest (merged into a direct block if it is the same). */
    Route bus, train, cheapest;
    int has_bus = direct_route(from, to, BUS, &bus);
    int has_train = direct_route(from, to, TRAIN, &train);
    cheapest_route(from, to, 0xF, &cheapest);

    int cheapest_is_bus = has_bus && cheapest.legs == 1 &&
                          cheapest.edge[0] == bus.edge[0];
    int cheapest_is_train = has_train && cheapest.legs == 1 &&
                            cheapest.edge[0] == train.edge[0];

    if (has_bus)
        print_block(cheapest_is_bus ? "Direct Bus - Cheapest" : "Direct Bus",
                    from, &bus, passengers);
    if (has_train)
        print_block(cheapest_is_train ? "Direct Train - Cheapest"
                                      : "Direct Train",
                    from, &train, passengers);
    if (!cheapest_is_bus && !cheapest_is_train)
        print_block("Cheapest", from, &cheapest, passengers);
}

/* Show a Fastest-way result (also used to replay from history). */
static void show_fastest_result(int from, int to, int vehicle,
                                int passengers)
{
    int mask = vehicle < 0 ? 0xF : (1 << vehicle);
    Route r;
    printf("\n=== Fastest way: %s -> %s ===\n",
           PLACES[from].name, PLACES[to].name);
    if (fastest_route(from, to, mask, &r))
        print_block("Fastest", from, &r, passengers);
    else
        printf("  No way with this vehicle.\n");
}

/* Show a Fewest-changes (BFS) result (also replayed from history). */
static void show_bfs_result(int from, int to, int vehicle, int passengers)
{
    int mask = vehicle < 0 ? 0xF : (1 << vehicle);
    Route r;
    printf("\n=== Fewest changes (BFS): %s -> %s ===\n",
           PLACES[from].name, PLACES[to].name);
    if (bfs_route(from, to, mask, &r)) {
        print_block("Fewest changes (BFS)", from, &r, passengers);
        printf("  %d leg%s = %d change%s. BFS guarantees no route "
               "uses fewer legs.\n",
               r.legs, r.legs == 1 ? "" : "s",
               r.legs - 1, r.legs - 1 == 1 ? "" : "s");
    } else {
        printf("  No way with this vehicle.\n");
    }
}

/* Ask From / Destination / Travel by / Passengers, like the site.
   fastest = 1 checks the vehicle with the fastest-route search.
   Returns 1 when all four choices are made. */
static int ask_trip(int fastest, int *from, int *to, int *vehicle,
                    int *passengers)
{
    *from = choose_place("From");
    if (*from < 0) return 0;
    *to = choose_place("Destination");
    if (*to < 0) return 0;
    if (*from == *to) {
        printf("  From and Destination are the same place.\n");
        return 0;
    }
    for (;;) {
        printf("Travel by: 0=All vehicles  1=Bus  2=Train  3=Launch  4=Flight\n");
        int v = read_number("Choose vehicle: ", 0, 4);
        if (v < 0) return 0;
        *vehicle = v - 1;
        int mask = *vehicle < 0 ? 0xF : (1 << *vehicle);
        Route test;
        int ok = fastest ? fastest_route(*from, *to, mask, &test)
                         : cheapest_route(*from, *to, mask, &test);
        if (ok) break;
        printf("  No %s way from %s to %s. Choose another vehicle.\n",
               MODE_NAME[*vehicle], PLACES[*from].name, PLACES[*to].name);
    }
    *passengers = read_number("Passengers (1-10): ", 1, 10);
    return *passengers >= 0;
}

/* The Search step: results only after Search, like the site. */
static int press_search(int from, int to, int vehicle, int passengers)
{
    char line[128];
    printf("\n%s -> %s | %s | %d passenger%s\n",
           PLACES[from].name, PLACES[to].name,
           vehicle < 0 ? "All vehicles" : MODE_NAME[vehicle],
           passengers, passengers == 1 ? "" : "s");
    printf("Press Enter to Search Routes (or type B to go back): ");
    fflush(stdout);
    if (!read_line(line, sizeof line)) return 0;
    return !(line[0] == 'B' || line[0] == 'b');
}

/* ------------------------- 1. Plan a trip ------------------------- */

static void plan_trip(void)
{
    printf("\n--- Plan a trip ---\n");
    int from, to, vehicle, passengers;
    if (!ask_trip(0, &from, &to, &vehicle, &passengers)) return;
    if (!press_search(from, to, vehicle, passengers)) return;
    add_history(0, from, to, vehicle, passengers);
    show_plan_result(from, to, vehicle, passengers);
}

/* ------------------------- 2. All routes (DFS) ------------------------- */

static Route found_routes[MAX_FOUND];
static int found_count;
static int dfs_target, dfs_mask, dfs_max_legs;
static int dfs_visited[N_PLACES];
static int dfs_path[MAX_LEGS];

/* Depth-first search: try every connection, never revisit a place,
   stop at the maximum number of legs. Collects every complete route. */
static void dfs(int at, int legs)
{
    if (at == dfs_target) {
        if (legs > 0 && found_count < MAX_FOUND) {
            Route *r = &found_routes[found_count++];
            r->legs = legs;
            for (int i = 0; i < legs; i++) r->edge[i] = dfs_path[i];
            route_totals(r);
        }
        return;
    }
    if (legs == dfs_max_legs) return;
    for (int i = 0; i < N_EDGES; i++) {
        const Edge *e = &EDGES[i];
        if (!(dfs_mask & (1 << e->mode))) continue;
        if (e->a != at && e->b != at) continue;
        int next = other_end(e, at);
        if (dfs_visited[next]) continue;
        dfs_visited[next] = 1;
        dfs_path[legs] = i;
        dfs(next, legs + 1);
        dfs_visited[next] = 0;
    }
}

static void all_routes(void)
{
    printf("\n--- All routes explorer ---\n");
    int from = choose_place("From");
    if (from < 0) return;
    int to = choose_place("Destination");
    if (to < 0 || from == to) return;

    printf("Travel by: 0=All vehicles  1=Bus  2=Train  3=Launch  4=Flight\n");
    int v = read_number("Choose vehicle: ", 0, 4);
    if (v < 0) return;
    int max_legs = read_number("Maximum way (legs 1-4): ", 1, 4);
    if (max_legs < 0) return;
    int sort = read_number("Sort: 1=Cheapest first  2=Fastest first: ", 1, 2);
    if (sort < 0) return;

    found_count = 0;
    dfs_target = to;
    dfs_mask = v == 0 ? 0xF : (1 << (v - 1));
    dfs_max_legs = max_legs;
    memset(dfs_visited, 0, sizeof dfs_visited);
    dfs_visited[from] = 1;
    dfs(from, 0);

    if (found_count == 0) {
        printf("\n  No route found with these choices.\n");
        return;
    }
    sort_by_time = (sort == 2);
    merge_sort_routes(found_routes, found_count);  /* Merge Sort */

    int show = found_count < 30 ? found_count : 30;
    printf("\n=== %d route%s %s -> %s (showing %d, %s first) ===\n",
           found_count, found_count == 1 ? "" : "s",
           PLACES[from].name, PLACES[to].name, show,
           sort_by_time ? "fastest" : "cheapest");
    for (int i = 0; i < show; i++) {
        const Route *r = &found_routes[i];
        int places[MAX_LEGS + 1];
        int n = route_places(r, from, places);
        char money[32], tbuf[32];
        fmt_money(r->cost, money, sizeof money);
        fmt_time(r->time, tbuf, sizeof tbuf);
        printf("\n%2d. Tk %s | %s | %.0f km | %d leg%s\n    ",
               i + 1, money, tbuf, r->dist, r->legs, r->legs == 1 ? "" : "s");
        for (int j = 0; j < n; j++)
            printf("%s%s", j ? " -> " : "", PLACES[places[j]].name);
        printf("\n    ");
        for (int j = 0; j < r->legs; j++)
            printf("%s%s", j ? " + " : "", MODE_NAME[EDGES[r->edge[j]].mode]);
        printf("\n");
    }
}

/* ------------------------- 3. Place explorer ------------------------- */

static void place_explorer(void)
{
    printf("\n--- Place explorer ---");
    print_place_list();
    int p = choose_place("Pick a place");
    if (p < 0) return;

    printf("\n=== %s (%s Division) ===\n", PLACES[p].name, PLACES[p].division);
    printf("Famous for: %s\n", PLACES[p].attractions);

    /* every direct connection, grouped by mode, cheapest first */
    printf("\nDirect connections:\n");
    for (int mode = 0; mode < 4; mode++) {
        int idx[N_EDGES], count = 0;
        for (int i = 0; i < N_EDGES; i++) {
            const Edge *e = &EDGES[i];
            if (e->mode == mode && (e->a == p || e->b == p))
                idx[count++] = i;
        }
        if (count == 0) continue;
        quick_sort_edge_idx(idx, 0, count - 1);   /* Quick Sort by fare */
        printf("  By %s:\n", MODE_NAME[mode]);
        for (int i = 0; i < count; i++) {
            const Edge *e = &EDGES[idx[i]];
            char money[32], tbuf[32];
            fmt_money(e->cost, money, sizeof money);
            fmt_time(e->time, tbuf, sizeof tbuf);
            printf("    %-18s Tk %-8s %s | %.0f km\n",
                   PLACES[other_end(e, p)].name, money, tbuf, e->dist);
        }
    }

    /* cheapest way here from Dhaka, or from a place the user picks */
    char line[128];
    printf("\nCheapest way to %s from which place? "
           "(Enter = Dhaka, or type a name/number): ", PLACES[p].name);
    fflush(stdout);
    if (!read_line(line, sizeof line)) return;
    int from = 0;                       /* Dhaka is place index 0 */
    if (line[0] != '\0') {
        /* reuse the picker logic through a tiny inline search */
        long v = strtol(line, NULL, 10);
        if (v >= 1 && v <= N_PLACES) {
            from = (int)v - 1;
        } else {
            for (int i = 0; i < N_PLACES; i++)
                if (contains_ci(PLACES[i].name, line)) { from = i; break; }
        }
    }
    if (from == p) return;
    Route r;
    if (cheapest_route(from, p, 0xF, &r))
        print_block("Cheapest way here", from, &r, 1);
}

/* ----------------- 4. Cheapest places from Dhaka ----------------- */

/* Mode chain of a route as text, e.g. "Train + Bus". */
static void mode_chain(const Route *r, char *buf, size_t size)
{
    buf[0] = '\0';
    for (int i = 0; i < r->legs; i++) {
        if (i) strncat(buf, " + ", size - strlen(buf) - 1);
        strncat(buf, MODE_NAME[EDGES[r->edge[i]].mode],
                size - strlen(buf) - 1);
    }
}

static void cheapest_from_dhaka(void)
{
    printf("\n--- Cheapest places from Dhaka ---\n");
    printf("Budget in Tk (Enter or 0 = all places): ");
    fflush(stdout);
    char line[128];
    if (!read_line(line, sizeof line)) return;
    long budget = strtol(line, NULL, 10);   /* empty line gives 0 */

    /* Cheapest route from Dhaka (place 0) to every other place. */
    Reachable list[N_PLACES];
    int count = 0;
    for (int p = 1; p < N_PLACES; p++) {
        Route r;
        if (!cheapest_route(0, p, 0xF, &r)) continue;
        if (budget > 0 && r.cost > budget) continue;
        list[count].place = p;
        list[count].route = r;
        count++;
    }
    quick_sort_reachable(list, 0, count - 1);  /* Quick Sort by fare */

    if (budget > 0)
        printf("\n=== %d place%s reachable from Dhaka within Tk %ld ===\n",
               count, count == 1 ? "" : "s", budget);
    else
        printf("\n=== All %d places from Dhaka, cheapest first ===\n", count);
    printf("%-4s %-18s %-10s %-9s %s\n", "No.", "Place", "Fare", "Time", "Way");
    for (int i = 0; i < count; i++) {
        char money[32], tbuf[32], chain[96];
        fmt_money(list[i].route.cost, money, sizeof money);
        fmt_time(list[i].route.time, tbuf, sizeof tbuf);
        mode_chain(&list[i].route, chain, sizeof chain);
        printf("%-4d %-18s Tk %-7s %-9s %s\n", i + 1,
               PLACES[list[i].place].name, money, tbuf, chain);
    }
}

/* ------------------------- 5. Fastest way ------------------------- */

static void fastest_way(void)
{
    printf("\n--- Fastest way ---\n");
    int from, to, vehicle, passengers;
    if (!ask_trip(1, &from, &to, &vehicle, &passengers)) return;
    if (!press_search(from, to, vehicle, passengers)) return;
    add_history(1, from, to, vehicle, passengers);
    show_fastest_result(from, to, vehicle, passengers);
}

/* --------------------- 6. Compare two vehicles --------------------- */

static void compare_vehicles(void)
{
    printf("\n--- Compare two vehicles ---\n");
    int from = choose_place("From");
    if (from < 0) return;
    int to = choose_place("Destination");
    if (to < 0 || from == to) return;

    printf("Vehicles: 1=Bus  2=Train  3=Launch  4=Flight\n");
    int v1 = read_number("First vehicle: ", 1, 4);
    if (v1 < 0) return;
    int v2 = read_number("Second vehicle: ", 1, 4);
    if (v2 < 0) return;
    int mode[2] = {v1 - 1, v2 - 1};

    Route direct[2], cheapest[2], fastest[2];
    int has_direct[2], has_way[2];
    for (int k = 0; k < 2; k++) {
        has_direct[k] = direct_route(from, to, mode[k], &direct[k]);
        has_way[k] = cheapest_route(from, to, 1 << mode[k], &cheapest[k]);
        if (has_way[k])
            fastest_route(from, to, 1 << mode[k], &fastest[k]);
    }

    printf("\n=== %s -> %s: %s vs %s ===\n", PLACES[from].name,
           PLACES[to].name, MODE_NAME[mode[0]], MODE_NAME[mode[1]]);
    printf("%-16s %-22s %-22s\n", "", MODE_NAME[mode[0]], MODE_NAME[mode[1]]);
    for (int row = 0; row < 4; row++) {
        const char *label = row == 0 ? "Direct fare"
                          : row == 1 ? "Cheapest fare"
                          : row == 2 ? "Fastest time" : "Legs (cheapest)";
        printf("%-16s", label);
        for (int k = 0; k < 2; k++) {
            char cell[64], money[32], tbuf[32];
            if (!has_way[k]) {
                snprintf(cell, sizeof cell, "No %s way", MODE_NAME[mode[k]]);
            } else if (row == 0) {
                if (has_direct[k]) {
                    fmt_money(direct[k].cost, money, sizeof money);
                    snprintf(cell, sizeof cell, "Tk %s", money);
                } else {
                    snprintf(cell, sizeof cell, "No direct service");
                }
            } else if (row == 1) {
                fmt_money(cheapest[k].cost, money, sizeof money);
                snprintf(cell, sizeof cell, "Tk %s", money);
            } else if (row == 2) {
                fmt_time(fastest[k].time, tbuf, sizeof tbuf);
                snprintf(cell, sizeof cell, "%s", tbuf);
            } else {
                snprintf(cell, sizeof cell, "%d", cheapest[k].legs);
            }
            printf(" %-22s", cell);
        }
        printf("\n");
    }

    for (int k = 0; k < 2; k++) {
        if (!has_way[k]) {
            printf("\n  No %s way from %s to %s.\n", MODE_NAME[mode[k]],
                   PLACES[from].name, PLACES[to].name);
            continue;
        }
        char label[64];
        snprintf(label, sizeof label, "%s - cheapest way", MODE_NAME[mode[k]]);
        print_block(label, from, &cheapest[k], 1);
    }
}

/* ------------------- 7. Direct bus fare list ------------------- */

/* Short operator text: service line up to the first fare or note. */
static void short_operators(const char *service, char *buf, size_t size)
{
    size_t n = 0;
    for (const char *p = service; *p && n < size - 1; p++) {
        if (strncmp(p, " -- ", 4) == 0 || strncmp(p, " Tk ", 4) == 0 ||
            *p == ';' || *p == '(')
            break;
        buf[n++] = *p;
    }
    while (n > 0 && buf[n - 1] == ' ') n--;
    buf[n] = '\0';
}

static void direct_bus_list(void)
{
    /* every direct bus connection out of Dhaka (place 0) */
    int idx[N_EDGES], count = 0;
    for (int i = 0; i < N_EDGES; i++) {
        const Edge *e = &EDGES[i];
        if (e->mode == BUS && (e->a == 0 || e->b == 0))
            idx[count++] = i;
    }
    quick_sort_edge_idx(idx, 0, count - 1);   /* Quick Sort by fare */

    printf("\n=== Direct bus fares from Dhaka (%d places) ===\n", count);
    printf("%-4s %-18s %-10s %-9s %s\n", "No.", "Place", "Fare", "Time",
           "Operators");
    for (int i = 0; i < count; i++) {
        const Edge *e = &EDGES[idx[i]];
        char money[32], tbuf[32], ops[64];
        fmt_money(e->cost, money, sizeof money);
        fmt_time(e->time, tbuf, sizeof tbuf);
        short_operators(e->service, ops, sizeof ops);
        printf("%-4d %-18s Tk %-7s %-9s %s\n", i + 1,
               PLACES[other_end(e, 0)].name, money, tbuf, ops);
    }
    printf("\n  %d of 65 places have a direct bus from Dhaka.\n", count);
}

/* ----------------------- 8. Search operator ----------------------- */

static void search_operator(void)
{
    printf("\n--- Search operator ---\n");
    printf("Operator name (part of the name is enough): ");
    fflush(stdout);
    char query[128];
    if (!read_line(query, sizeof query)) return;
    if (query[0] == '\0') return;

    int count = 0;
    for (int i = 0; i < N_EDGES; i++) {
        const Edge *e = &EDGES[i];
        if (!contains_ci(e->service, query)) continue;
        char money[32];
        fmt_money(e->cost, money, sizeof money);
        printf("\n%d. %s -> %s by %s | Tk %s\n   %s\n", ++count,
               PLACES[e->a].name, PLACES[e->b].name, MODE_NAME[e->mode],
               money, e->service);
    }
    if (count == 0)
        printf("\n  No operator matches \"%s\".\n", query);
    else
        printf("\n  %d connection%s found for \"%s\".\n", count,
               count == 1 ? "" : "s", query);
}

/* ----------------- 9. Fewest changes route (BFS) ----------------- */

static void fewest_changes(void)
{
    printf("\n--- Fewest changes route (BFS) ---\n");
    printf("Breadth-first search finds the route with the minimum\n"
           "number of legs, so you change vehicle as rarely as possible.\n");
    int from, to, vehicle, passengers;
    if (!ask_trip(0, &from, &to, &vehicle, &passengers)) return;
    if (!press_search(from, to, vehicle, passengers)) return;
    add_history(2, from, to, vehicle, passengers);
    show_bfs_result(from, to, vehicle, passengers);
}

/* ------------- 10. Minimum network / MST (Prim + Kruskal) ------------- */

static void print_mst_edges(int *edges, int count)
{
    int sorted[N_PLACES];
    for (int i = 0; i < count; i++) sorted[i] = edges[i];
    quick_sort_edge_idx(sorted, 0, count - 1);  /* cheapest first */
    for (int i = 0; i < count; i++) {
        const Edge *e = &EDGES[sorted[i]];
        char money[32];
        fmt_money(e->cost, money, sizeof money);
        printf("  %2d. %-18s -- %-18s %-7s Tk %s\n", i + 1,
               PLACES[e->a].name, PLACES[e->b].name,
               MODE_NAME[e->mode], money);
    }
}

static void mst_network(void)
{
    printf("\n--- Minimum network (MST) ---\n");
    printf("Cheapest network of connections joining all %d places.\n"
           "Edge weight = fare, all vehicles allowed.\n", N_PLACES);
    int choice = read_number("Algorithm: 1=Prim  2=Kruskal  3=Both: ", 1, 3);
    if (choice < 0) return;

    int prim_edges[N_PLACES], kruskal_edges[N_PLACES];
    int prim_total = 0, kruskal_total = 0;
    int prim_comp = 0, kruskal_comp = 0;
    int prim_count = 0, kruskal_count = 0;
    if (choice == 1 || choice == 3)
        prim_count = prim_mst(prim_edges, &prim_total, &prim_comp);
    if (choice == 2 || choice == 3)
        kruskal_count = kruskal_mst(kruskal_edges, &kruskal_total,
                                    &kruskal_comp);

    char money[32];
    if (choice == 1 || choice == 3) {
        fmt_money(prim_total, money, sizeof money);
        printf("\nPrim's algorithm:    %d edges, total Tk %s, "
               "%d component%s\n", prim_count, money, prim_comp,
               prim_comp == 1 ? "" : "s");
    }
    if (choice == 2 || choice == 3) {
        fmt_money(kruskal_total, money, sizeof money);
        printf("Kruskal's algorithm: %d edges, total Tk %s, "
               "%d component%s\n", kruskal_count, money, kruskal_comp,
               kruskal_comp == 1 ? "" : "s");
    }
    if (choice == 3)
        printf(prim_total == kruskal_total
               ? "Both algorithms agree on the minimum total. "
                 "(The edge sets may differ when fares tie.)\n"
               : "WARNING: totals differ - this should never happen.\n");
    int components = choice == 2 ? kruskal_comp : prim_comp;
    if (components > 1)
        printf("The graph is disconnected, so this is a minimum "
               "spanning forest (%d trees).\n", components);
    else
        printf("A spanning tree of %d places has exactly %d edges "
               "and no cycles.\n", N_PLACES, N_PLACES - 1);

    int show = read_number("Show the full edge list? 1=Yes 0=No: ", 0, 1);
    if (show == 1) {
        if (choice == 2) {
            printf("\nKruskal MST edges, cheapest first:\n");
            print_mst_edges(kruskal_edges, kruskal_count);
        } else {
            printf("\nPrim MST edges, cheapest first:\n");
            print_mst_edges(prim_edges, prim_count);
            if (choice == 3) {
                printf("\nKruskal MST edges, cheapest first:\n");
                print_mst_edges(kruskal_edges, kruskal_count);
            }
        }
    }
}

/* ---------------- 11. Greedy trip under budget ----------------
   Greedy algorithm (CSE 213): at every step make the locally
   cheapest choice - from where you are, take the cheapest direct
   connection to a place you have not visited, if the budget
   allows. Simple and fast, but NOT guaranteed optimal: a cheap
   first hop can lead to a dead end. That is the greedy lesson. */

static void greedy_trip(void)
{
    printf("\n--- Greedy trip under budget ---\n");
    printf("Start at Dhaka. Each step, greedily take the cheapest\n"
           "direct connection to an unvisited place within budget.\n");
    int budget = read_number("Budget in Tk (1-50000): ", 1, 50000);
    if (budget < 0) return;

    int visited[N_PLACES] = {0};
    int at = 0;                         /* Dhaka */
    int spent = 0, stops = 0;
    double hours = 0;
    visited[at] = 1;
    printf("\n=== Greedy tour from Dhaka, budget Tk %d ===\n", budget);
    printf("  Start: Dhaka\n");
    for (;;) {
        /* greedy choice: cheapest direct edge to an unvisited place */
        int best = -1;
        for (int i = 0; i < N_EDGES; i++) {
            const Edge *e = &EDGES[i];
            if (e->a != at && e->b != at) continue;
            int next = other_end(e, at);
            if (visited[next]) continue;
            if (spent + e->cost > budget) continue;
            if (best < 0 || e->cost < EDGES[best].cost) best = i;
        }
        if (best < 0) break;            /* nothing affordable left */
        const Edge *e = &EDGES[best];
        int next = other_end(e, at);
        spent += e->cost;
        hours += e->time;
        stops++;
        char money[32], total[32], tbuf[32];
        fmt_money(e->cost, money, sizeof money);
        fmt_money(spent, total, sizeof total);
        fmt_time(hours, tbuf, sizeof tbuf);
        printf("  %2d. %s -> %s by %s | Tk %s | spent Tk %s of %d\n",
               stops, PLACES[at].name, PLACES[next].name,
               MODE_NAME[e->mode], money, total, budget);
        visited[next] = 1;
        at = next;
    }
    char total[32], tbuf[32];
    fmt_money(spent, total, sizeof total);
    fmt_time(hours, tbuf, sizeof tbuf);
    printf("\n  Visited %d new place%s, spent Tk %s, %d left, "
           "journey time %s.\n",
           stops, stops == 1 ? "" : "s", total, budget - spent, tbuf);
    printf("  Greedy is fast but not always best - a cheap hop can\n"
           "  strand you where every onward fare is high.\n");
}

/* ------------------------ 12. Trip history ------------------------ */

static void trip_history(void)
{
    printf("\n--- Trip history (this session) ---\n");
    if (history_count == 0) {
        printf("  No searches yet. Plan a trip or use Fastest way first.\n");
        return;
    }
    for (int i = 0; i < history_count; i++) {
        const HistoryItem *h = &history[i];
        printf("  %2d. [%s] %s -> %s | %s | %d passenger%s\n", i + 1,
               h->kind == 1 ? "Fastest" : h->kind == 2 ? "BFS" : "Plan",
               PLACES[h->from].name, PLACES[h->to].name,
               h->vehicle < 0 ? "All vehicles" : MODE_NAME[h->vehicle],
               h->passengers, h->passengers == 1 ? "" : "s");
    }
    int pick = read_number("Show which one again? (0 = back): ",
                           0, history_count);
    if (pick <= 0) return;
    const HistoryItem *h = &history[pick - 1];
    if (h->kind == 1)
        show_fastest_result(h->from, h->to, h->vehicle, h->passengers);
    else if (h->kind == 2)
        show_bfs_result(h->from, h->to, h->vehicle, h->passengers);
    else
        show_plan_result(h->from, h->to, h->vehicle, h->passengers);
}

/* ------------- 13. About: algorithms (CSE 213) + fares ------------- */

static void about_algorithms(void)
{
    printf("\n=== About: algorithm topics applied (CSE 213) ===\n"
           "Places are graph nodes (V = 66); connections are weighted\n"
           "edges (E = 250), weight = fare or time.\n\n"
           "1. Dijkstra's algorithm - menu 1 (cheapest), 5 (fastest),\n"
           "   3, 4, 6. Repeatedly finalise the closest unfinished\n"
           "   place and relax its edges. This O(V^2) version needs\n"
           "   no heap; with a binary heap it is O(E log V).\n"
           "2. DFS (depth-first search) - menu 2. Explores one route\n"
           "   fully before backtracking, listing every route up to\n"
           "   the maximum legs. O(V + E) to traverse; listing all\n"
           "   routes can grow exponentially with the leg limit.\n"
           "3. BFS (breadth-first search) - menu 9. Explores level\n"
           "   by level with a queue, so the first route found uses\n"
           "   the fewest legs/changes. O(V + E).\n"
           "4. Prim's algorithm (MST) - menu 10. Grows one tree by\n"
           "   always adding the cheapest edge leaving it. O(V^2)\n"
           "   here; O(E log V) with a heap.\n"
           "5. Kruskal's algorithm (MST) - menu 10. Sorts all edges\n"
           "   by fare and takes each edge that joins two different\n"
           "   groups (union-find cycle test). O(E log E), dominated\n"
           "   by sorting; union-find is almost O(1) per operation.\n"
           "6. Merge Sort - menu 2 orders DFS results. Divide,\n"
           "   conquer, merge. Always O(n log n), stable, O(n) extra\n"
           "   memory.\n"
           "7. Quick Sort - menus 3, 4, 7, 10 order fare lists (and\n"
           "   prepares place names for binary search). Partition\n"
           "   around a pivot. Average O(n log n), worst O(n^2).\n"
           "8. Binary Search - place chooser in every menu. Names\n"
           "   are sorted once, then each lookup halves the search\n"
           "   space: O(log n). Exact and prefix matches; partial\n"
           "   text falls back to a contains scan.\n"
           "9. Greedy algorithm - menu 11. Always take the cheapest\n"
           "   next hop within budget (nearest-cheapest tour).\n"
           "   O(V x E) here. Fast, but not guaranteed optimal -\n"
           "   unlike Dijkstra and the MST algorithms, whose greedy\n"
           "   choices are proven optimal.\n\n"
           "--- About the fares ---\n"
           "Real fares were checked on bdtickets, Golden Line\n"
           "(goldenlinebd.com), Rail.bd, S. Alam and Soudia\n"
           "(Nov-Dec 2026), and many bus fares are counter fares\n"
           "collected directly. Fares with a source tag are checked;\n"
           "the rest are estimates based on distance. Always confirm\n"
           "the price at the counter before you travel.\n");
}

/* ------------------------- main menu ------------------------- */

int main(void)
{
    printf("==============================================\n");
    printf("        Bangladesh Route Planner (C)\n");
    printf("  66 places - 250 connections - bus/train/\n");
    printf("  launch/flight - CSE 213 algorithms in C\n");
    printf("==============================================\n");

    for (;;) {
        printf("\nMain menu:\n"
               "  1. Plan a trip\n"
               "  2. All routes explorer\n"
               "  3. Place explorer\n"
               "  4. Cheapest places from Dhaka (budget)\n"
               "  5. Fastest way\n"
               "  6. Compare two vehicles\n"
               "  7. Direct bus fare list from Dhaka\n"
               "  8. Search operator\n"
               "  9. Fewest changes route (BFS)\n"
               " 10. Minimum network (MST: Prim + Kruskal)\n"
               " 11. Greedy trip under budget\n"
               " 12. Trip history\n"
               " 13. About: algorithms & fare sources\n"
               "  0. Exit\n");
        int choice = read_number("Choose: ", 0, 13);
        if (choice < 0 || choice == 0) break;
        switch (choice) {
        case 1: plan_trip(); break;
        case 2: all_routes(); break;
        case 3: place_explorer(); break;
        case 4: cheapest_from_dhaka(); break;
        case 5: fastest_way(); break;
        case 6: compare_vehicles(); break;
        case 7: direct_bus_list(); break;
        case 8: search_operator(); break;
        case 9: fewest_changes(); break;
        case 10: mst_network(); break;
        case 11: greedy_trip(); break;
        case 12: trip_history(); break;
        case 13: about_algorithms(); break;
        }
    }
    printf("\nThank you. Safe journey!\n");
    return 0;
}
