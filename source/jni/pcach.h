/* PCMenu 1.4.0: achievements.
 *   Android port of the PC "Achievements.SA" ASI (Steam version, 34 Definitive Edition style achievements):
 *   the same table, the same unlock rules (read from main.scm globals, CStats, CWanted, the clock, the script list),
 *   the same icons (achievements.txd -> pc/achievements/icons.png, 8 x 5 cells of 128 px).
 *   - ACHIEVEMENTS entry in the PC title / pause menu (after BRIEF), a scrolling list (icon, name, description, locked dimmed)
 *   - "Achievement Unlocked" popup drawn over the HUD (CHud::Draw hook) for a few seconds
 *   - unlocks are global (all saves) and kept in PCMenu/achievements.txt
 * Included by main.cpp after pcextra.h. */
#ifndef PCACH_H
#define PCACH_H
#include <time.h>
#include <strings.h>

struct AchDef { const char* id; int icon; const char* name; const char* desc; };
enum {
    A_GETTING_STARTED = 0, A_PAYNSPRAY, A_GREEN_SABRE, A_AMERICAN_DREAM, A_SCHOOLS_OUT, A_SMOOTH_MOVES, A_LAS_VENTURAS, A_GOOD_DAY,
    A_SANTA_MARIA, A_OG, A_LIBERTY_CITY, A_EXTRA_DIP, A_END_OF_LINE, A_SAVIOUR, A_KITTEN, A_ODDS, A_TWO_NUMBER_9S, A_PUBLIC_ENEMY,
    A_DOUBLE_OR_NOTHIN, A_SWISS_ARMY, A_CITY_NEEDS, A_BIKE_OR_BIKER, A_ENGLISH, A_DIRECTIONS, A_ASSASSIN, A_CHICK_MAGNET,
    A_CANT_STOP_US, A_G_THING, A_LUCKY_SPINNER, A_HOOPIN, A_LEGIT_BUSINESS, A_NOT_A_PLAYER, A_REMASTERED, A_NO_BUSTER, A_COUNT
};
static const AchDef kAch[A_COUNT] = {
    { "ACH01",  1, "Getting Started",                 "Complete \"Big Smoke\"." },
    { "ACH08",  8, "Pay 'n' Spray",                   "Use a Pay 'n' Spray with a wanted level." },
    { "ACH23", 23, "All Dressed Up for San Fierro",   "Complete \"The Green Sabre\"." },
    { "ACH07",  7, "The American Dream",              "Purchase any house." },
    { "ACH13", 13, "School's Out",                    "Fully complete a vehicle school." },
    { "ACH16", 16, "Smooth Moves",                    "Perform a perfect dance routine." },
    { "ACH22", 22, "What Happens in Las Venturas...", "Complete \"Yay Ka-Boom-Boom\"." },
    { "ACH29", 29, "Today Was a Good Day",            "Go 24 hours (in game) without breaking the law, being wanted, killing or harming anyone." },
    { "ACH14", 14, "Horror of the Santa Maria",       "Drown." },
    { "ACH28", 28, "Original Gangster",               "Reach maximum respect." },
    { "ACH11", 11, "Liberty City State of Mind",      "Complete the \"Saint Mark's Bistro\" mission." },
    { "ACH02",  2, "With Extra Dip",                  "Buy 8 meals from Cluckin' Bell throughout the game." },
    { "ACH03",  3, "The End of the Line",             "Complete \"End of the Line\"." },
    { "ACH18", 18, "Saviour",                         "Complete 12 levels of Paramedic." },
    { "ACH19", 19, "Rescue a Kitten Too?",            "Complete 12 levels of Firefighter." },
    { "ACH25", 25, "What Are the Odds",               "Win a race in Inside Track Betting." },
    { "ACH06",  6, "I'll Have Two Number 9s",         "Reach maximum weight." },
    { "ACH30", 30, "Public Enemy No. 1",              "Reach 6 wanted stars." },
    { "ACH26", 26, "Double or Nothin'",               "Put all your money or the maximum bet on red or black and win." },
    { "ACH12", 12, "Swiss Army Strife",               "Max all weapon skills." },
    { "ACH17", 17, "What the City Needs",             "Complete 12 levels of Vigilante." },
    { "ACH09",  9, "Bike or Biker",                   "Complete the BMX or NRG challenge." },
    { "ACH20", 20, "Yes I Speak English",             "Reach 50 fares in Taxi Mode." },
    { "ACH10", 10, "Who Needs Directions?",           "Find Mike Toreno without any of the referenced locations during \"Mike Toreno\"." },
    { "ACH27", 27, "Assassin",                        "Stealth kill all enemies in the mission \"Madd Dogg's Rhymes\"." },
    { "ACH31", 31, "Chick Magnet",                    "Achieve maximum sex appeal." },
    { "ACH15", 15, "They Can't Stop All of Us",       "Sneak into the underground base without setting off the alarm above ground during \"Black Project\"." },
    { "ACH32", 32, "Ain't Nothing But a G Thing",     "Own all gang warfare turfs, properties and have $1,000,000." },
    { "ACH21", 21, "Lucky Spinner",                   "Win at least $1,000 in a single spin of the Wheel of Fortune." },
    { "ACH04",  4, "Hoopin' It Up",                   "Score at least 30 points in the basketball mini-game." },
    { "ACH05",  5, "A Legitimate Business",           "Export all three car lists." },
    { "ACH24", 24, "Not a Player",                    "Go on at least one date with every potential girlfriend." },
    { "ACH33", 33, "Remastered",                      "Earn 100% completion." },
    { "ACH35", 35, "I Ain't No Buster",               "Unlock all achievements." },
};


static bool    g_achGot[A_COUNT] = { false };
static int64_t g_achWhen[A_COUNT] = { 0 };      // unix time of the unlock (0 = locked)
static int     g_achMeals = 0;                  // Cluckin' Bell meals (With Extra Dip), kept in the file
static bool    g_achLoaded = false;
static void*   g_texAch = NULL; static bool g_texAchTried = false;
static std::vector<int> g_achQueue;             // popups waiting to be shown
static int64_t g_achPopMs = 0;                  // when the current popup started (0 = none)

/* game data */
typedef float (*AchFloatFn)();
static uint8_t* g_pScriptSpace = NULL;
static void**   g_ppActiveScripts = NULL;
static int32_t* g_pMissionLocals = NULL;
static int32_t* (*fnScriptLocal)(void*, uint32_t) = NULL;
static AchFloatFn fnPercentProgress = NULL;
static void*    (*fnPlayerWanted)(int) = NULL;
static void*    (*fnPlayerPed)(int) = NULL;
static uint8_t* g_pClockHours = NULL;
static int32_t* g_pCurrArea = NULL;
static float*   g_pTurfPercent = NULL;
static uint8_t* g_pWorldPlayers = NULL;
static const size_t kScriptSpaceMin = 0x9400;   // highest global read: 0x937c

static std::string AchFile() { return g_dirPC + "achievements.txt"; }
static void AchSave()
{
    FILE* f = fopen(AchFile().c_str(), "w"); if(!f) { LOGE("Achievements: cannot write %s", AchFile().c_str()); return; }
    fprintf(f, "# PCMenu achievements (unlock time, unix seconds). Delete this file to lock them all again.\n");
    for(int i = 0; i < A_COUNT; ++i) if(g_achGot[i]) fprintf(f, "%s=%lld\n", kAch[i].id, (long long)g_achWhen[i]);
    fprintf(f, "MEALS=%d\n", g_achMeals);
    fclose(f);
}
static void AchLoad()
{
    g_achLoaded = true;
    FILE* f = fopen(AchFile().c_str(), "r"); if(!f) return;
    char line[128]; int n = 0;
    while(fgets(line, sizeof(line), f))
    {
        char* eq = strchr(line, '='); if(!eq || line[0] == '#') continue;
        *eq = 0; long long v = atoll(eq + 1);
        if(!strcmp(line, "MEALS")) { g_achMeals = (int)v; continue; }
        for(int i = 0; i < A_COUNT; ++i) if(!strcmp(line, kAch[i].id)) { g_achGot[i] = true; g_achWhen[i] = v ? v : 1; ++n; }
    }
    fclose(f);
    LOGI("Achievements: %d of %d unlocked, %d Cluckin' Bell meals (%s)", n, A_COUNT, g_achMeals, AchFile().c_str());
}
static int AchUnlockedCount() { int n = 0; for(int i = 0; i < A_COUNT; ++i) if(g_achGot[i]) ++n; return n; }

static void AchUnlock(int i)
{
    if(i < 0 || i >= A_COUNT || g_achGot[i]) return;
    g_achGot[i] = true; g_achWhen[i] = (int64_t)time(NULL);
    g_achQueue.push_back(i);
    LOGI("Achievement unlocked: %s \"%s\"", kAch[i].id, kAch[i].name);
    if(i != A_NO_BUSTER)
    {
        bool all = true; for(int k = 0; k < A_COUNT; ++k) if(k != A_NO_BUSTER && !g_achGot[k]) { all = false; break; }
        if(all) { g_achGot[A_NO_BUSTER] = true; g_achWhen[A_NO_BUSTER] = g_achWhen[i]; g_achQueue.push_back(A_NO_BUSTER); LOGI("Achievement unlocked: ACH35 \"I Ain't No Buster\""); }
    }
    AchSave();
}

/* ------------------------------------------------------------------------------------------ */
/*  Reading the game                                                                            */
/* ------------------------------------------------------------------------------------------ */
static int32_t G(int idx)     { int32_t v = 0; if(g_pScriptSpace) memcpy(&v, g_pScriptSpace + idx * 4, 4); return v; }   // main.scm global by index
static int32_t GB(int off)    { int32_t v = 0; if(g_pScriptSpace) memcpy(&v, g_pScriptSpace + off, 4); return v; }       // ... by byte offset
static float   St(int id)     { return fnStatValue ? fnStatValue((uint16_t)id) : 0.0f; }
static int     Area()         { return g_pCurrArea ? *g_pCurrArea : 0; }
static uint32_t WantedChaos() { void* w = fnPlayerWanted ? fnPlayerWanted(-1) : NULL; uint32_t v = 0; if(w) SafeCopy(w, &v, 4); return v; }
static uint32_t WantedLevel() { void* w = fnPlayerWanted ? fnPlayerWanted(-1) : NULL; uint32_t v = 0; if(w) SafeCopy((uint8_t*)w + 0x2c, &v, 4); return v; }
static int32_t Money()
{
    int32_t v = 0; if(g_pWorldPlayers) SafeCopy(g_pWorldPlayers + BYBIT(0xb8, 0xf0), &v, 4); return v;
}
static int CurWeapon()
{
    uint8_t* ped = fnPlayerPed ? (uint8_t*)fnPlayerPed(-1) : NULL; if(!ped) return -1;
    int8_t slot = 0; if(!SafeCopy(ped + BYBIT(0x71c, 0x8dc), &slot, 1) || slot < 0 || slot > 12) return -1;
    int32_t t = -1; SafeCopy(ped + BYBIT(0x5a4 + 28 * slot, 0x730 + 32 * slot), &t, 4); return t;
}
static void* FindScript(const char* name)      // a running script by its 8 character name
{
    if(!g_ppActiveScripts) return NULL;
    void* s = *g_ppActiveScripts;
    for(int guard = 0; s && guard < 512; ++guard)
    {
        char n[9] = { 0 };
        if(!SafeCopy((uint8_t*)s + 2 * PTR_SZ, n, 8)) return NULL;
        if(!strncasecmp(n, name, 8)) return s;
        void* next = NULL; if(!SafeCopy(s, &next, sizeof(next))) return NULL; s = next;
    }
    return NULL;
}

/* ------------------------------------------------------------------------------------------ */
/*  Rules (the PC ASI's, checked 10 times a second while the HUD is drawn)                      */
/* ------------------------------------------------------------------------------------------ */
struct AchTrack
{
    bool   valid;                                // false: the first check after a load / long pause only takes the reference values
    float  resprays, kills, food, gamble, prev37wheel;
    int    hour; uint32_t chaos; int goodHours;
    int64_t wantedSeenMs;                        // last time a wanted level was seen (Pay 'n' Spray)
    int    betting;                              // Inside Track: 1 inside, 2 just left
    bool   rouletteOn, rouletteArmed;
    int    toreno;
    bool   mansion; int stealth; bool loud, seen; int32_t rhymes;
    bool   maf4, alarm; int32_t blackProg;
};
static AchTrack g_at; static int64_t g_achLastMs = 0, g_achHudMs = 0; static bool g_achDumped = false;

static void AchResetTrack()
{
    int keepHours = g_at.goodHours, keepHour = g_at.hour;
    memset(&g_at, 0, sizeof(g_at));
    g_at.goodHours = keepHours; g_at.hour = keepHour;
}

static void AchDumpOnce()                        // the globals the rules read, once per run, so a wrong mobile index shows in the log
{
    if(g_achDumped) return; g_achDumped = true;
    LOGI("Achievements: globals BigSmoke=%d GreenSabre=%d KaBoom=%d Bistro=%d EndOfLine=%d Para=%d Fire=%d Vigi=%d Taxi=%d school=%d/%d/%d toreno=%d rhymes=%d black=%d roulette=%d",
         G(0x1c0), G(0x1ca), G(0x221), G(0x255), G(0x275), G(0x5cf), G(0x5d1), G(0x5d0), G(0x5d3), GB(0x73e4), GB(0x2264), GB(0x1ec4), GB(0x7264), GB(0x71c), GB(0x944), GB(0x36c4));
    LOGI("Achievements: progress %.1f%% respect %.0f weight %.0f money %d area %d wanted %u", fnPercentProgress ? fnPercentProgress() : -1.0f, St(64), St(21), Money(), Area(), WantedLevel());
}

static void AchEvaluate()
{
    int64_t now = NowMs();
    if(now - g_achLastMs < 100) return;
    bool gap = (now - g_achLastMs) > 1500;      // menu, loading screen or a new save since the last check
    g_achLastMs = now;
    if(gap) { AchResetTrack(); }
    AchDumpOnce();

    float resprays = St(138), kills = St(121), food = St(200), gamble = St(37);
    uint32_t chaos = WantedChaos(), wanted = WantedLevel();
    int hour = g_pClockHours ? *g_pClockHours : 0, area = Area();
    int32_t money = Money();
    if(wanted > 0) g_at.wantedSeenMs = now;

    if(!g_at.valid)
    {
        g_at.valid = true;
        g_at.resprays = resprays; g_at.kills = kills; g_at.food = food; g_at.gamble = gamble; g_at.prev37wheel = gamble;
        g_at.chaos = chaos; if(g_at.hour != hour && ((g_at.hour + 1) % 24) != hour) g_at.goodHours = 0; g_at.hour = hour;
        g_at.toreno = GB(0x7264); g_at.rhymes = GB(0x71c); g_at.blackProg = GB(0x944); g_at.rouletteOn = GB(0x36c4) == 1;
        g_at.mansion = false; g_at.maf4 = false;
        return;
    }

    // mission globals
    if(G(0x1c0) >= 1)  AchUnlock(A_GETTING_STARTED);
    if(G(0x1ca) >= 2)  AchUnlock(A_GREEN_SABRE);
    if(G(0x221) >= 10) AchUnlock(A_LAS_VENTURAS);
    if(G(0x255) >= 9)  AchUnlock(A_LIBERTY_CITY);
    if(G(0x275) >= 5)  AchUnlock(A_END_OF_LINE);
    if(G(0x5cf) >= 1)  AchUnlock(A_SAVIOUR);
    if(G(0x5d1) >= 1)  AchUnlock(A_KITTEN);
    if(G(0x5d0) >= 1)  AchUnlock(A_CITY_NEEDS);
    if(G(0x5d3) >= 1)  AchUnlock(A_ENGLISH);
    if(GB(0x73e4) >= 1 || GB(0x2264) >= 1 || GB(0x1ec4) >= 1) AchUnlock(A_SCHOOLS_OUT);

    // stats
    if(St(15)  >= 1)    AchUnlock(A_AMERICAN_DREAM);
    if(St(170) >= 1)    AchUnlock(A_SANTA_MARIA);
    if(St(64)  >= 1000) AchUnlock(A_OG);
    if(St(21)  >= 1000) AchUnlock(A_TWO_NUMBER_9S);
    if(St(25)  >= 1000) AchUnlock(A_CHICK_MAGNET);
    if(St(49)  >= 1 || St(222) >= 1) AchUnlock(A_BIKE_OR_BIKER);
    if(St(215) >= 30)   AchUnlock(A_HOOPIN);
    if(St(213) >= 30)   AchUnlock(A_LEGIT_BUSINESS);
    { bool all = true; for(int s = 69; s <= 78; ++s) if(St(s) < 1000) { all = false; break; } if(all) AchUnlock(A_SWISS_ARMY); }
    { bool all = true; for(int s = 252; s <= 257; ++s) if(St(s) < 1) { all = false; break; } if(all) AchUnlock(A_NOT_A_PLAYER); }
    if(fnPercentProgress && fnPercentProgress() >= 100.0f) AchUnlock(A_REMASTERED);
    if(wanted >= 6) AchUnlock(A_PUBLIC_ENEMY);

    // Pay 'n' Spray: a respray while wanted (the respray clears the level, so "wanted in the last 2 seconds")
    if(resprays > g_at.resprays && now - g_at.wantedSeenMs < 2000) AchUnlock(A_PAYNSPRAY);

    // With Extra Dip: meals bought inside Cluckin' Bell (interior 9)
    if(food > g_at.food && area == 9) { g_achMeals += (int)(food - g_at.food + 0.5f); if(g_achMeals > 99) g_achMeals = 99; AchSave(); }
    if(g_achMeals >= 8) AchUnlock(A_EXTRA_DIP);

    // Today Was a Good Day: 24 game hours with no chaos and no kills
    if(chaos > g_at.chaos || kills > g_at.kills) g_at.goodHours = 0;
    if(hour != g_at.hour) { g_at.goodHours = chaos ? 0 : g_at.goodHours + 1; g_at.hour = hour; }
    if(chaos == 0 && g_at.goodHours >= 24) AchUnlock(A_GOOD_DAY);

    // Smooth Moves: the dance script reports a perfect routine in its local 29
    if(fnScriptLocal) if(void* s = FindScript("DANCE")) { int32_t* p = fnScriptLocal(s, 29); int32_t v = 0; if(p && SafeCopy(p, &v, 4) && v >= 2) AchUnlock(A_SMOOTH_MOVES); }

    // What Are the Odds: winnings while in (or just out of) the Inside Track betting shop (interior 3)
    if(gamble > g_at.gamble && g_at.betting > 0) AchUnlock(A_ODDS);
    if(area == 3) g_at.betting = 1; else if(g_at.betting == 1) g_at.betting = 2; else g_at.betting = 0;

    // Double or Nothin': all the money (or the table maximum) on red or black, then a win
    {
        bool on = GB(0x36c4) == 1;
        int32_t red = GB(0x8560), black = GB(0x8564), total = GB(0x859c);
        if(on && total > 0)
        {
            bool one = (red == total && black == 0) || (black == total && red == 0);
            bool big = money == 0 || total == 100 || total == 1000 || total == 10000 || total == 100000 || total == 1000000;
            g_at.rouletteArmed = one && big;
        }
        if(gamble > g_at.gamble && g_at.rouletteArmed) AchUnlock(A_DOUBLE_OR_NOTHIN);
        if(g_at.rouletteOn && !on) g_at.rouletteArmed = false;
        g_at.rouletteOn = on;
    }

    // Lucky Spinner: $1,000 or more from one Wheel of Fortune spin
    if(GB(0x9378) > 0 && GB(0x937c) == 0 && gamble - g_at.prev37wheel >= 1000.0f) AchUnlock(A_LUCKY_SPINNER);
    g_at.prev37wheel = gamble;

    // Who Needs Directions?: the Toreno progress jumps from before the first location straight past the last one
    {
        int v = GB(0x7264);
        if(v == 0) g_at.toreno = 0;
        else { if(g_at.toreno >= 0 && g_at.toreno < 8 && v >= 24) AchUnlock(A_DIRECTIONS); g_at.toreno = v; }
    }

    // Assassin (approximation of the PC rule): in Madd Dogg's mansion (interior 5) only knife / silenced pistol kills, at least 10, never wanted
    {
        bool in = (area == 5);
        if(in && !g_at.mansion) { g_at.mansion = true; g_at.stealth = 0; g_at.loud = false; g_at.seen = false; }
        if(in)
        {
            if(kills > g_at.kills) { int w = CurWeapon(); if(w == 4 || w == 23) g_at.stealth += (int)(kills - g_at.kills + 0.5f); else g_at.loud = true; }
            if(wanted > 0) g_at.seen = true;
        }
        int32_t r = GB(0x71c);
        if(r > g_at.rhymes) { if(g_at.mansion && !g_at.loud && !g_at.seen && g_at.stealth >= 10) AchUnlock(A_ASSASSIN); g_at.mansion = false; }
        g_at.rhymes = r;
    }

    // They Can't Stop All of Us: "Black Project" (MAF4) passed its base stage without the alarm (mission local 198)
    {
        bool run = FindScript("MAF4") != NULL;
        if(run)
        {
            int32_t al = g_pMissionLocals ? g_pMissionLocals[198] : 0;
            g_at.alarm = g_at.maf4 ? (g_at.alarm || al != 0) : (al != 0);
        }
        g_at.maf4 = run;
        int32_t p = GB(0x944);
        if(g_at.blackProg == 7 && p > 7 && !g_at.alarm) AchUnlock(A_CANT_STOP_US);
        g_at.blackProg = p;
    }

    // Ain't Nothing But a G Thing: every turf, every property, $1,000,000
    if(g_pTurfPercent && *g_pTurfPercent >= 1.0f && money >= 1000000)
    {
        bool all = true; for(int i = 3; i <= 31; ++i) if(GB(0x1954 + 4 * i) == 0) { all = false; break; }
        if(all) AchUnlock(A_G_THING);
    }

    g_at.resprays = resprays; g_at.kills = kills; g_at.food = food; g_at.gamble = gamble; g_at.chaos = chaos;
}

/* ------------------------------------------------------------------------------------------ */
/*  Drawing                                                                                     */
/* ------------------------------------------------------------------------------------------ */
/* Icons: the mod's own achievements.txd (copied by the user from the PC download; PCMenu does not ship it),
   or a ready made pc/achievements/icons.png atlas (8 x 5 cells, ACH01 first). The TXD (D3D9, 35 raw 8888 256 px textures)
   is read here and packed into one 1024 x 1024 texture (128 px cells, 5 rows used). */
static void* AchAtlasFromTxd(const std::string& path)
{
    static void* (*fnImgCreate)(int, int, int) = NULL; static void* (*fnImgAlloc)(void*) = NULL;
    if(!fnImgCreate) SET_TO(fnImgCreate, aml->GetSym(g_hGame, "_Z13RwImageCreateiii"));
    if(!fnImgAlloc)  SET_TO(fnImgAlloc,  aml->GetSym(g_hGame, "_Z21RwImageAllocatePixelsP7RwImage"));
    if(!fnImgCreate || !fnImgAlloc) return NULL;
    FILE* f = fopen(path.c_str(), "rb"); if(!f) return NULL;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if(sz < 64 || sz > 64 * 1024 * 1024) { fclose(f); return NULL; }
    std::vector<uint8_t> d((size_t)sz); bool rd = fread(d.data(), 1, d.size(), f) == d.size(); fclose(f);
    if(!rd) return NULL;
    auto U32 = [&](size_t o) -> uint32_t { uint32_t v = 0; if(o + 4 <= d.size()) memcpy(&v, &d[o], 4); return v; };
    auto U16 = [&](size_t o) -> uint16_t { uint16_t v = 0; if(o + 2 <= d.size()) memcpy(&v, &d[o], 2); return v; };
    if(U32(0) != 0x16 || U32(12) != 1) { LOGE("Achievement icons: %s is not a texture dictionary", path.c_str()); return NULL; }
    const int CW = 128, AW = CW * 8, AH = CW * 8;   // 1.4.1: power of two (1024 x 640 was rounded up to 1024 x 1024 by the GL raster: read past the image = crash)
    void* img = fnImgCreate(AW, AH, 32); if(!img) return NULL;
    fnImgAlloc(img);
    int stride = 0; uint8_t* px = NULL;
    memcpy(&stride, (uint8_t*)img + 0x10, 4); memcpy(&px, (uint8_t*)img + BYBIT(0x14, 0x18), sizeof(px));
    if(!px || stride < AW * 4) { fnImgDestroy(img); return NULL; }
    memset(px, 0, (size_t)stride * AH);
    int count = U16(24), done = 0; size_t o = 12 + 12 + U32(16);
    for(int k = 0; k < count && o + 12 <= d.size(); ++k)
    {
        uint32_t csz = U32(o + 4); size_t b = o + 24;                         // texture native > struct > data
        if(U32(o) != 0x15 || b + 92 > d.size()) break;
        char name[33] = { 0 }; memcpy(name, &d[b + 8], 32);
        uint32_t fourcc = U32(b + 76); int w = U16(b + 80), h = U16(b + 82); uint32_t dsz = U32(b + 88);
        int n = (!strncasecmp(name, "ACH", 3)) ? atoi(name + 3) : 0;
        if(n >= 1 && n <= 40 && fourcc == 0x15 && w == h && w >= CW && (w % CW) == 0 && b + 92 + dsz <= d.size() && dsz >= (uint32_t)(w * h * 4))
        {
            const uint8_t* src = &d[b + 92]; int step = w / CW, c = n - 1;
            for(int y = 0; y < CW; ++y) for(int x = 0; x < CW; ++x)
            {
                unsigned acc[4] = { 0, 0, 0, 0 };
                for(int yy = 0; yy < step; ++yy) for(int xx = 0; xx < step; ++xx)
                { const uint8_t* q = src + ((size_t)(y * step + yy) * w + (x * step + xx)) * 4; acc[0] += q[2]; acc[1] += q[1]; acc[2] += q[0]; acc[3] += q[3]; }   // BGRA -> RGBA
                uint8_t* t = px + (size_t)((c / 8) * CW + y) * stride + ((c % 8) * CW + x) * 4;
                for(int ch = 0; ch < 4; ++ch) t[ch] = (uint8_t)(acc[ch] / (step * step));
            }
            ++done;
        }
        o += 12 + csz;
    }
    void* tex = NULL;
    if(done > 0)
    {
        int w, h, dd, flags; fnFindRasterFmt(img, 4, &w, &h, &dd, &flags);
        if(void* r = fnRasterCreate(w, h, dd, flags)) { fnRasterFromImg(r, img); tex = fnTexCreate(r); }
    }
    fnImgDestroy(img);
    LOGI("Achievement icons: %d textures read from %s", done, path.c_str());
    return tex;
}
static void AchIconsLoad()
{
    if(g_texAchTried) return; g_texAchTried = true;
    std::string png = g_dirPC + "pc/achievements/icons.png", txd = g_dirPC + "pc/achievements/achievements.txd";
    if(FileExists(png)) g_texAch = LoadPNG("pc/achievements/icons.png");
    if(!g_texAch && FileExists(txd)) g_texAch = AchAtlasFromTxd(txd);
    if(!g_texAch) LOGI("Achievement icons: none (copy achievements.txd from the PC mod into %spc/achievements/): plain tiles are drawn", g_dirPC.c_str());
}
static void DrawAchIcon(int i, float x0, float y0, float sz, Col tint)
{
    AchIconsLoad();
    if(!g_texAch)
    {
        FillRect(x0, y0, x0 + sz, y0 + sz, Col{ (uint8_t)(tint.r / 4), (uint8_t)(tint.g / 4 + 8), (uint8_t)(tint.b / 4 + 16), tint.a });
        char n[8]; snprintf(n, sizeof(n), "%d", kAch[i].icon);
        float s = (sz * 0.34f) / (float)g_bank.capH, w = g_bank.Width(n, s, 0);
        DrawText(g_bank, n, x0 + (sz - w) * 0.5f, y0 + sz * 0.5f + g_bank.capH * s * 0.5f, s, 0, Col{ tint.r, tint.g, tint.b, tint.a });
        return;
    }
    int c = kAch[i].icon - 1; float u = (float)(c % 8) / 8.0f, v = (float)(c / 8) / 8.0f;   // 1.4.1: 1024 x 1024 atlas, 8 x 5 cells used
    DrawTex(g_texAch, x0, y0, x0 + sz, y0 + sz, u, v, u + 1.0f / 8.0f, v + 1.0f / 8.0f, tint);
}

static int AchWrapN(const std::string& s, float scale, float maxW, std::vector<std::string>& out, int maxLines)   // word wrap, the last line is cut with "..."
{
    out.clear(); std::string rest = s;
    while(!rest.empty() && (int)out.size() < maxLines)
    {
        if(g_bank.Width(rest, scale, L.track) <= maxW || (int)out.size() == maxLines - 1) { out.push_back(Fit(g_bank, rest, scale, L.track, maxW)); break; }
        size_t best = std::string::npos;
        for(size_t p = rest.find(' '); p != std::string::npos; p = rest.find(' ', p + 1))
        { if(g_bank.Width(rest.substr(0, p), scale, L.track) <= maxW) best = p; else break; }
        if(best == std::string::npos) { out.push_back(Fit(g_bank, rest, scale, L.track, maxW)); break; }
        out.push_back(rest.substr(0, best)); rest = rest.substr(best + 1);
    }
    return (int)out.size();
}

/* the popup (PC 1.2.0 look): "Achievement Unlocked" in the title font, under it a dark box with the icon, the name (blue) and the description */
static void AchDrawPopup()
{
    if(!g_achPopMs) { if(g_achQueue.empty()) return; g_achPopMs = NowMs(); if(g_cfgSounds && g_sndSelect.ok) SndPlay(g_sndSelect); }
    int i = g_achQueue.front();
    float t = (float)(NowMs() - g_achPopMs) / 1000.0f;
    const float kIn = 0.25f, kHold = 5.0f, kOut = 0.5f;
    if(t > kIn + kHold + kOut) { g_achQueue.erase(g_achQueue.begin()); g_achPopMs = 0; return; }
    float alpha = t < kIn ? t / kIn : t > kIn + kHold ? 1.0f - (t - kIn - kHold) / kOut : 1.0f;
    uint8_t a = (uint8_t)(255.0f * std::max(0.0f, std::min(1.0f, alpha)));

    float ts = (0.030f * L.H) / (float)g_beck.capH, ns = (0.019f * L.H) / (float)g_bank.capH, ds = (0.0155f * L.H) / (float)g_bank.capH;
    float w = std::min(0.50f * L.W, 1.00f * L.H), x0 = L.cx - w * 0.5f, x1 = x0 + w;
    float pad = 0.012f * L.H, icon = 0.068f * L.H, tx = x0 + pad + icon + 0.018f * L.H, maxW = x1 - pad - tx;
    std::vector<std::string> lines; int n = AchWrapN(kAch[i].desc, ds, maxW, lines, 4);
    float nameH = g_bank.capH * ns, lineH = g_bank.capH * ds * 1.75f;
    float y0 = 0.072f * L.H, h = std::max(icon + 2 * pad, pad * 2.2f + nameH * 1.9f + lineH * n);
    std::string head = Tr("ACHIEVEMENT UNLOCKED"); head = SmallWords(TitleCase(head));
    float hw = g_beck.Width(head, ts, 0);
    DrawText(g_beck, head, L.cx - hw * 0.5f, y0 - 0.012f * L.H, ts, 0, Col{ 255, 255, 255, a });
    FillRect(x0, y0, x1, y0 + h, Col{ 0, 0, 0, (uint8_t)(a * 0.72f) });
    DrawAchIcon(i, x0 + pad, y0 + pad, icon, Col{ 255, 255, 255, a });
    float by = y0 + pad * 0.8f + nameH * 1.2f;
    DrawText(g_bank, Fit(g_bank, Upper(kAch[i].name), ns, L.track, maxW), tx, by, ns, L.track, Col{ TH_BLUE.sel.r, TH_BLUE.sel.g, TH_BLUE.sel.b, a });
    by += nameH * 0.7f + lineH;
    for(int k = 0; k < n; ++k, by += lineH) DrawText(g_bank, lines[k], tx, by, ds, L.track, Col{ 235, 235, 235, a });
}

/* called from the CHud::Draw hook, after the stock HUD */
static void AchHudFrame()
{
    if(!g_achOn || !g_cfgEnabled) return;
    if(!g_resOK) return;                                   // 1.4.1: the menu loads the textures, never the HUD (mid frame)
    if(!InGame() || NowMs() < g_capHoldUntil.load()) return;   // 1.4.1: nothing while a game loads / restarts
    g_achHudMs = NowMs();
    AchEvaluate();
    if(g_achQueue.empty() && !g_achPopMs) return;
    ComputeLayout(); SetStates();
    AchDrawPopup();
    fnRenderState(RS_ZTEST, (void*)1);
    fnRenderState(RS_ZWRITE, (void*)1);
}

/* ------------------------------------------------------------------------------------------ */
/*  The ACHIEVEMENTS page                                                                       */
/* ------------------------------------------------------------------------------------------ */
static float AchRowH()      { return 0.118f * L.H; }
static float AchListTop()   { return 0.200f * L.H; }
static float AchListBot()   { return 0.792f * L.H; }
static float AchBackY()     { return 0.870f * L.H; }
static float AchMaxScroll() { return std::max(0.0f, AchRowH() * (float)A_COUNT - (AchListBot() - AchListTop())); }
static int   AchRowAt(float y)
{
    if(y >= AchBackY() - L.rowStep * 0.5f && y <= AchBackY() + L.rowStep * 0.5f) return A_COUNT;   // BACK
    if(y < AchListTop() || y > AchListBot()) return -1;
    int i = (int)floorf((y - AchListTop() + g_scroll) / AchRowH());
    return (i >= 0 && i < A_COUNT) ? i : -1;
}
static void AchKeepVisible()
{
    if(g_sel < 0 || g_sel >= A_COUNT) return;
    float top = AchRowH() * g_sel, bot = top + AchRowH(), win = AchListBot() - AchListTop();
    if(top < g_scroll) g_scroll = top;
    if(bot > g_scroll + win) g_scroll = bot - win;
    g_scroll = std::min(std::max(g_scroll, 0.0f), AchMaxScroll());
}
static void AchOpen()
{
    if(!g_achLoaded) AchLoad();
    g_view = VIEW_ACH; g_scroll = 0; g_sel = 0; g_dragging = false;
    LOGI("Achievements page opened: %d / %d", AchUnlockedCount(), A_COUNT);
}
static int AchEntryIdx() { for(int i = 0; i < (int)g_entries.size(); ++i) if(g_entries[i].kind == K_ACH) return i; return 0; }
static void AchLeave(bool sound) { if(sound) SndPlay(g_sndBack); g_view = VIEW_MAIN; g_scroll = 0; g_sel = AchEntryIdx(); g_dragging = false; }

/* the list page (PC 1.2.0 look): title top left, "N / 34" top right, icon + name + description rows, scroll bar, BACK */
static void DrawAchView()
{
    const Theme& th = TH_BLUE;
    if(!g_achLoaded) AchLoad();
    DrawBackdrop(TitleOf("ACHIEVEMENTS").c_str(), th, g_texBack, BD_WIDE);
    char cnt[32]; snprintf(cnt, sizeof(cnt), "%d / %d", AchUnlockedCount(), A_COUNT);
    float cs = (0.030f * L.H) / (float)g_bank.capH, cw = g_bank.Width(cnt, cs, L.track);
    DrawText(g_bank, cnt, 0.888f * L.W - cw, 0.122f * L.H, cs, L.track, COL_WHITE);

    float rh = AchRowH(), icon = 0.092f * L.H, ns = (0.0215f * L.H) / (float)g_bank.capH, ds = (0.0158f * L.H) / (float)g_bank.capH;
    float ix = 0.133f * L.W, tx = ix + icon + 0.018f * L.W, maxW = 0.862f * L.W - tx;
    float lt = AchListTop(), lb = AchListBot();
    for(int i = 0; i < A_COUNT; ++i)
    {
        float top = lt + rh * (float)i - g_scroll;
        if(top < lt - 1 || top + rh > lb + 1) continue;
        bool on = g_achGot[i], sel = (i == g_sel);
        float iy = top + 0.010f * L.H;
        DrawAchIcon(i, ix, iy, icon, on ? COL_WHITE : Col{ 85, 85, 85, 255 });
        Col nc = sel ? th.sel : (on ? Col{ 150, 172, 200, 255 } : Col{ 104, 112, 122, 255 });
        DrawText(g_bank, Fit(g_bank, Upper(kAch[i].name), ns, L.track, maxW), tx, iy + g_bank.capH * ns, ns, L.track, nc);
        std::vector<std::string> lines; int n = AchWrapN(kAch[i].desc, ds, maxW, lines, 2);
        Col dc = sel ? Col{ 205, 212, 220, 255 } : (on ? Col{ 170, 176, 184, 255 } : Col{ 118, 124, 132, 255 });
        float by = iy + g_bank.capH * ns + 0.032f * L.H;
        for(int k = 0; k < n; ++k, by += 0.027f * L.H) DrawText(g_bank, lines[k], tx, by, ds, L.track, dc);
        if(sel) DrawCursor(ix - 0.01f * L.W, 0, iy + icon * 0.5f);
    }
    g_scroll = std::min(std::max(g_scroll, 0.0f), AchMaxScroll());
    if(AchMaxScroll() > 0)                                  // the PC scroll bar: a thin light bar on the right
    {
        float trackH = lb - lt, thumbH = std::max(0.06f * L.H, trackH * trackH / (trackH + AchMaxScroll()));
        float ty = lt + (trackH - thumbH) * (g_scroll / AchMaxScroll()), bx = 0.884f * L.W;
        FillRect(bx, lt, bx + 0.005f * L.H, lb, Col{ 40, 46, 56, 255 });
        FillRect(bx, ty, bx + 0.005f * L.H, ty + thumbH, Col{ 120, 138, 160, 255 });
    }
    {
        float cap = g_bank.capH * L.itemScale;
        std::string t = Tr("BACK");
        float w = g_bank.Width(t, L.itemScale, L.track), left = L.cx - w * 0.5f;
        bool sel = (g_sel == A_COUNT);
        DrawText(g_bank, t, left, AchBackY() + cap * 0.5f, L.itemScale, L.track, sel ? th.sel : th.dim);
        if(sel) DrawCursor(left, w, AchBackY());
    }
    DrawToast(th);
}

static void AchTouch(const Touch& t)
{
    bool down = t.down; float x = (float)t.x, y = (float)t.y;
    if(down && !g_prevDown) { g_pressX = x; g_pressY = y; g_lastY = y; g_dragging = false; g_pressRow = AchRowAt(y); }
    else if(down && g_prevDown)
    {
        if(g_pressRow != A_COUNT)
        {
            if(!g_dragging && (fabsf(y - g_pressY) > 0.02f * L.H || fabsf(x - g_pressX) > TAP_SLOP * L.H)) g_dragging = true;
            if(g_dragging) { g_scroll -= (y - g_lastY); g_scroll = std::min(std::max(g_scroll, 0.0f), AchMaxScroll()); }
        }
        else if(TapMovedAway(x, y)) g_pressRow = -3;
        g_lastY = y;
    }
    else if(!down && g_prevDown)
    {
        if(!g_dragging && g_pressRow >= 0 && AchRowAt(y) == g_pressRow)
        {
            if(g_pressRow == A_COUNT) AchLeave(true);
            else { g_sel = g_pressRow; SndPlay(g_sndSelect); }
        }
        g_pressRow = -1; g_dragging = false;
    }
    g_prevDown = down;
}

static void AchNav(bool up, bool down, bool accept, bool back)
{
    int n = A_COUNT + 1;
    if(g_sel < 0 || g_sel >= n) g_sel = (up ? A_COUNT : 0);
    else
    {
        if(up)   g_sel = (g_sel + n - 1) % n;
        if(down) g_sel = (g_sel + 1) % n;
    }
    if(up || down) { SndPlay(g_sndSelect); AchKeepVisible(); }
    if(back || (accept && g_sel == A_COUNT)) AchLeave(true);
}

static void AchInstall()
{
    if(!g_cfgAch) { LOGI("Achievements switched off (Achievements=0)"); return; }
    AchLoad();
    g_pScriptSpace     = (uint8_t*)aml->GetSym(g_hGame, "_ZN11CTheScripts11ScriptSpaceE");
    g_ppActiveScripts  = (void**)aml->GetSym(g_hGame, "_ZN11CTheScripts14pActiveScriptsE");
    g_pMissionLocals   = (int32_t*)aml->GetSym(g_hGame, "_ZN11CTheScripts31LocalVariablesForCurrentMissionE");
    SET_TO(fnScriptLocal,     aml->GetSym(g_hGame, "_ZN14CRunningScript25GetPointerToLocalVariableEj"));
    SET_TO(fnPercentProgress, aml->GetSym(g_hGame, "_ZN6CStats21GetPercentageProgressEv"));
    SET_TO(fnPlayerWanted,    aml->GetSym(g_hGame, "_Z16FindPlayerWantedi"));
    SET_TO(fnPlayerPed,       aml->GetSym(g_hGame, "_Z13FindPlayerPedi"));
    g_pClockHours   = (uint8_t*)aml->GetSym(g_hGame, "_ZN6CClock18ms_nGameClockHoursE");
    g_pCurrArea     = (int32_t*)aml->GetSym(g_hGame, "_ZN5CGame8currAreaE");
    g_pTurfPercent  = (float*)aml->GetSym(g_hGame, "_ZN9CGangWars31TerritoryUnderControlPercentageE");
    g_pWorldPlayers = (uint8_t*)aml->GetSym(g_hGame, "_ZN6CWorld7PlayersE");
    if(!g_pScriptSpace || !fnStatValue)
    {
        LOGE("Achievements: ScriptSpace / CStats::GetStatValue missing: the page still shows the unlocked ones, nothing new unlocks");
        return;
    }
    LOGI("Achievements: script list %s, locals %s, progress %s, wanted %s, ped %s, clock %s, area %s, turfs %s, players %s",
         g_ppActiveScripts ? "ok" : "-", fnScriptLocal ? "ok" : "-", fnPercentProgress ? "ok" : "-", fnPlayerWanted ? "ok" : "-", fnPlayerPed ? "ok" : "-",
         g_pClockHours ? "ok" : "-", g_pCurrArea ? "ok" : "-", g_pTurfPercent ? "ok" : "-", g_pWorldPlayers ? "ok" : "-");
    g_achOn = true;
}

#endif
