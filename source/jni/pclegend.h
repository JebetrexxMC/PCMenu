/* 1.3.7: the PC "Map Legend" on the PC map screen.
   The PC game shows (key L) a dark panel over the map: "Map Legend" in the title font and, in two columns, the icon and the name of
   every kind of blip the map shows. Here a DOUBLE TAP inside the map frame shows it, another double tap hides it (MapLegend=0: off).
   The mobile game (Menu_MapRender) fills CRadar::MapLegendList while CRadar::DrawBlips draws the blips, then prints that list as a
   strip at the bottom left of the map (the names with CFont, the icons with CRadar::DrawLegend). 1.3.7a: CRadar::DrawBlips is hooked
   (PLT): after it the game's list is taken over and its counter set to 0, so the stock strip is not drawn at all and the SAME entries
   show in the PC panel (1.3.7 hooked DrawLegend, which only draws the icons: the names of the stock strip stayed).
   To that list the panel adds every other blip in use on the whole map (CRadar::ms_RadarTrace), like the PC map zoomed out.
   Names: the game's LG_xx texts (the same ones the PC legend uses), so they are in the game's language. */

static bool g_cfgMapLegend = true;          // MapLegend=1: double tap on the PC map shows / hides the PC legend (0: no legend, the stock strip stays)
static bool g_legendOn = false;             // the panel is up
static int64_t g_legTapUpMs = -100000;      // the last quick tap inside the map frame (its release)
static float g_legTapX = 0, g_legTapY = 0;
static int64_t g_legDownMs = 0;
static bool g_legDownInside = false, g_legSecond = false;   // the current finger: went down inside the frame / is the second tap of a double tap
static const int64_t LEG_DOUBLE_MS = 400, LEG_TAP_MS = 350;

static int16_t*  g_pLegList   = NULL;       // CRadar::MapLegendList (sprite ids; -1..-5 = the arrow / square blips)
static uint16_t* g_pLegCount  = NULL;       // CRadar::MapLegendCounter
static void**    g_pBlipSpr   = NULL;       // CRadar::RadarBlipSprites (CSprite2d = one RwTexture*)
static uint8_t*  g_pArrowCol  = NULL;       // CRadar::ArrowBlipColour (CRGBA[6], index = -id)
static uint8_t*  g_pTraces    = NULL;       // CRadar::ms_RadarTrace
static uint32_t (*fnTraceColour)(uint32_t, uint8_t, uint8_t) = NULL;   // CRadar::GetRadarTraceColour (0xRRGGBBAA)
static bool      g_legHook    = false;
static int       g_legTraceN  = 250;        // ms_RadarTrace entries (symbol size / entry size)
static Col       g_legArrow[6];             // the colours of the -1..-5 entries

static const int LEG_MAX = 96;
static int g_legRec[LEG_MAX], g_legRecN = 0;      // the game's legend list of the frame being drawn (taken after CRadar::DrawBlips)
static int g_legShow[LEG_MAX], g_legShowN = 0;    // ... of the last frame that had one
static int g_legQuiet = 0;                         // frames without a list

static const char* LegendKey(int t)                // CRadar::GetBlipName (PC): sprite id -> LG_xx
{
    static const char* k[64] = {
        NULL, NULL, NULL, "LG_01", NULL, "LG_02", "LG_03", "LG_04", "LG_05", "LG_06", "LG_07", "LG_66", "LG_09", "LG_10", "LG_11", "LG_12",
        "LG_13", "LG_67", "LG_15", "LG_16", "LG_17", "LG_18", "LG_19", "LG_20", "LG_21", "LG_22", "LG_23", "LG_24", "LG_25", "LG_26", "LG_27", "LG_28",
        "LG_29", "LG_30", "LG_31", "LG_32", "LG_33", "LG_63", "LG_35", "LG_36", "LG_37", "LG_64", "LG_39", "LG_40", "LG_41", "LG_42", "LG_43", "LG_44",
        "LG_45", "LG_46", "LG_47", "LG_48", "LG_51", "LG_52", "LG_53", "LG_57", NULL, "LG_65", "LG_58", "LG_59", "LG_60", "LG_61", "LG_62", "LG_34" };
    switch(t) { case -1: return "LG_49"; case -2: return "LG_50"; case -3: return "LG_54"; case -4: return "LG_55"; case -5: return "LG_56"; }
    return (t >= 0 && t < 64) ? k[t] : NULL;
}
static const char* LegendEnglish(int t)            // when the game has no such text
{
    static const char* e[64] = {
        NULL, NULL, NULL, "PLAYER POSITION", NULL, "AIRSTRIP", "AMMU-NATION", "BARBERS", "BIG SMOKE", "BOAT YARD", "BURGER SHOT", "DEMOLITION", "CATALINA", "CESAR", "CLUCKIN' BELL", "CARL JOHNSON",
        "CRASH", "DINER", "EMMET", "ENEMY ATTACK", "FIRE", "GIRLFRIEND", "HOSPITAL", "LOCO SYNDICATE", "MADD DOGG", "CALIGULA'S", "OG LOC", "MOD GARAGE", "OG LOC", "WELL STACKED PIZZA CO", "POLICE", "PROPERTY FOR SALE",
        "PROPERTY NOT FOR SALE", "RACE", "RYDER", "SAFE HOUSE", "SCHOOL", "MYSTERY", "SWEET", "TATTOO", "THE TRUTH", "PLAYER TARGET", "TORENO", "TRIADS", "FOUR DRAGONS CASINO", "CLOTHES SHOP", "WOOZIE", "ZERO",
        "DATE (DANCE)", "DATE (DRINK)", "DATE (FOOD)", "TRUCKING", "ASSET", "FLAG", "GYM", "CAR IMPOUND", NULL, "AIRPORT", "BALLAS", "VAGOS", "AZTECAS", "RIFAS", "GROVE STREET", "PAY 'N' SPRAY" };
    switch(t) { case -1: return "DESTINATION"; case -2: return "OBJECT"; case -3: return "FRIEND"; case -4: return "THREAT"; case -5: return "PLAYER INTEREST"; }
    return (t >= 0 && t < 64) ? e[t] : NULL;
}
static bool LegendShows(int t) { return t >= -5 && t < 64 && LegendKey(t) != NULL; }
static std::string LegendName(int t)
{
    const char* k = LegendKey(t); if(!k) return "";
    std::string s = Resolve(k);
    if(s.empty() || s == k) { const char* e = LegendEnglish(t); s = e ? Tr(e) : std::string(k); }
    return Upper(s);
}

static void LegendAdd(int* a, int& n, int t) { if(!LegendShows(t) || n >= LEG_MAX) return; for(int i = 0; i < n; ++i) if(a[i] == t) return; a[n++] = t; }

/* the game's legend list: taken over right after the map blips are drawn, the stock strip then has nothing to print */
static void LegendTakeList()
{
    if(!g_pLegList || !g_pLegCount) return;
    uint16_t c = 0; if(!SafeCopy(g_pLegCount, &c, sizeof c) || c == 0) return;
    int16_t l[250]; if(c > 250) c = 250;
    if(!SafeCopy(g_pLegList, l, sizeof(int16_t) * c)) return;
    g_legRecN = 0; for(int i = 0; i < c; ++i) LegendAdd(g_legRec, g_legRecN, l[i]);
    if(g_pArrowCol) for(int k = 1; k <= 5; ++k) { uint8_t q[4]; if(SafeCopy(g_pArrowCol + 4 * k, q, 4) && q[3]) g_legArrow[k] = Col{ q[0], q[1], q[2], 255 }; }
    *g_pLegCount = 0;                              // Menu_MapRender: if(MapLegendCounter != 0) { ...the strip... }
}
DECL_HOOKv(Radar_DrawBlips, float size)
{
    Radar_DrawBlips(size);
    if(g_cfgMapLegend && g_inRender && PcMapOn()) LegendTakeList();
}
/* 1.3.9: the place name under the finger. Menu_MapRender prints it (CPlaceName::GetForMap -> CFont::PrintString, right
   aligned) at the bottom right of the whole screen: x = width - 0.040 H, top y = height - 0.201 H, i.e. outside the PC map
   frame, under / over the black border. Under the PC map it is moved into the bottom right corner of the frame, like the PC. */
static uint16_t* g_placeText = NULL;               // what GetForMap returned this frame (only that string is moved)
static bool g_placeHook = false;
DECL_HOOK(uint16_t*, PlaceName_GetForMap, void* self, float x, float y)
{
    uint16_t* r = PlaceName_GetForMap(self, x, y);
    if(g_inRender && PcMapOn()) g_placeText = r;
    return r;
}
static void PlaceNamePos(float& x, float& y)       // right edge / top of the text, inside the frame
{
    float x0, y0, x1, y1; MapFrame(x0, y0, x1, y1);
    float b = 0.0095f * L.H;
    x = x1 - b - 0.022f * L.H;
    y = y1 - b - 0.020f * L.H - 0.034f * L.H;      // (font style 3 at scale 0.00179 H: about 0.034 H high)
}
DECL_HOOKv(Font_PrintString, float x, float y, uint16_t* text)
{
    if(text && text == g_placeText && g_inRender && PcMapOn()) { PlaceNamePos(x, y); g_placeText = NULL; }
    Font_PrintString(x, y, text);
}
static void LegendFrameBegin()                     // MobileMenu::Render: what the last frame's stock legend held
{
    if(g_legRecN > 0) { memcpy(g_legShow, g_legRec, sizeof(int) * (size_t)g_legRecN); g_legShowN = g_legRecN; g_legQuiet = 0; }
    else if(++g_legQuiet > 30) g_legShowN = 0;     // (one quiet frame does not empty the panel)
    g_legRecN = 0;
}
static int LegendEntries(int* out)
{
    int n = 0;
    if(g_legRecN > 0) for(int i = 0; i < g_legRecN; ++i) LegendAdd(out, n, g_legRec[i]);       // the game's own list, this frame
    else for(int i = 0; i < g_legShowN; ++i) LegendAdd(out, n, g_legShow[i]);
    if(g_pLegList && g_pLegCount)                  // (no hook: the list as the game left it)
    {
        uint16_t c = 0; if(SafeCopy(g_pLegCount, &c, sizeof c)) { if(c > 250) c = 250; int16_t l[250]; if(c && SafeCopy(g_pLegList, l, sizeof(int16_t) * c)) for(int i = 0; i < c; ++i) LegendAdd(out, n, l[i]); }
    }
    if(g_pTraces)                                  // + every blip in use on the whole map (the game lists only the ones it drew)
    {
        const size_t stride = BYBIT(0x28, 0x30), off = BYBIT(36, 40);
        for(int i = 0; i < g_legTraceN; ++i)
        {
            const uint8_t* t = g_pTraces + stride * (size_t)i;
            uint8_t b[3]; if(!SafeCopy(t + off, b, 3)) break;
            if(!(b[1] & 2) || (b[2] & 3) < 2) continue;                    // not in use / marker only
            int code = b[0];
            if(code == 0)                                                  // no sprite: CRadar::AddBlipToLegendList(true, ...)
            {
                int type = (b[2] >> 2) & 15; bool friendly = (b[1] & 8) != 0;
                code = (type == 1 || type == 2) ? (friendly ? -3 : -4) : type == 3 ? -2 : type == 4 ? -1 : -5;
                if(!g_legArrow[-code].a && fnTraceColour)
                {
                    uint32_t col = 0; SafeCopy(t, &col, 4);
                    uint32_t rgba = fnTraceColour(col, b[1] & 1, friendly ? 1 : 0);
                    g_legArrow[-code] = Col{ (uint8_t)(rgba >> 24), (uint8_t)(rgba >> 16), (uint8_t)(rgba >> 8), 255 };
                }
            }
            if(code == 1 || code == 2 || code == 4) continue;              // white dot / centre / north: never in the legend
            LegendAdd(out, n, code);
        }
    }
    if(n > 0) LegendAdd(out, n, 3);                // the player is always on the map
    return n;
}

static void LegendTri(float cx, float cy, float h, bool up, Col c)   // a triangle as a quad with two equal corners
{
    float ay = up ? cy - h : cy + h, by = up ? cy + h : cy - h;
    V2 v[4] = { { cx, ay }, { cx, ay }, { cx - h, by }, { cx + h, by } };
    Col cc[4] = { c, c, c, c };
    fnDrawQuad(v, cc);
}
static void LegendIcon(int t, float x, float cy, float sz)
{
    if(t >= 0)
    {
        void* tex = NULL;
        if(g_pBlipSpr) SafeCopy(&g_pBlipSpr[t], &tex, sizeof tex);
        if(tex) DrawTex(tex, x, cy - sz * 0.5f, x + sz, cy + sz * 0.5f, 0, 0, 1, 1, COL_WHITE);
        return;
    }
    Col c = g_legArrow[-t].a ? g_legArrow[-t] : Col{ 255, 255, 255, 255 };   // the PC arrow blips: the colour of the kind, low / high / level in turn
    float cx = x + sz * 0.5f, o = sz * 0.44f, in = sz * 0.31f;
    int phase = (int)((NowMs() / 600) % 3);
    if(phase == 2) { FillRect(cx - o, cy - o, cx + o, cy + o, COL_BLACK); FillRect(cx - in, cy - in, cx + in, cy + in, c); }
    else { bool up = (phase == 0); LegendTri(cx, cy, o, up, COL_BLACK); LegendTri(cx, cy + (up ? o - in : in - o) * 0.5f, in, up, c); }
}

/* measured on the PC map screen: panel x 14.5 - 82.4 %, top 21.7 %, first row 29.2 %, rows 3.94 % apart, icons 3.3 % high,
   columns 27.8 % apart (icon at 24.4 %, name at 27.0 %), "Map Legend" at x 15.9 %, baseline 23.3 % */
static void DrawMapLegend()
{
    if(!g_cfgMapLegend || !g_legendOn) return;
    int e[LEG_MAX]; int n = LegendEntries(e);
    float fx0, fy0, fx1, fy1; MapFrame(fx0, fy0, fx1, fy1);
    int cols = n > 26 ? 3 : 2, rows = std::max(1, (n + cols - 1) / cols);
    float step = 0.0394f * L.H, row0 = 0.292f * L.H, maxBottom = fy1 - 0.03f * L.H;
    if(row0 + step * (float)(rows - 1) + 0.041f * L.H > maxBottom) step = (maxBottom - 0.041f * L.H - row0) / (float)std::max(1, rows - 1);
    float px0 = 0.145f * L.W, px1 = 0.824f * L.W, py0 = 0.217f * L.H, py1 = row0 + step * (float)(rows - 1) + 0.041f * L.H;
    if(n == 0) py1 = row0 + 0.041f * L.H;
    FillRect(px0, py0, px1, py1, Col{ 0, 0, 0, 150 });

    {   // "Map Legend": the PC title font, wide (the PC draws it stretched: 24.9 % of the width at 3.8 % cap height), black outline
        std::string title = TitleCase(Tr("MAP LEGEND"));
        float ts = (0.038f * L.H) / (float)g_beck.capH, xs0 = g_beck.xs;
        float ref = g_beck.Width("Map Legend", ts, 0), k = ref > 0 ? std::min(3.0f, std::max(1.0f, 0.249f * L.W / ref)) : 1.0f;
        g_beck.xs = xs0 * k;
        float tw = g_beck.Width(title, ts, 0);
        if(tw > 0.40f * L.W) { g_beck.xs *= 0.40f * L.W / tw; tw = 0.40f * L.W; }
        float tx = IsRTL() ? L.W - 0.165f * L.W - tw : 0.165f * L.W, by = 0.243f * L.H;
        float o = std::max(1.0f, 0.07f * g_beck.capH * ts);
        static const float d[8][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { -0.7071f, -0.7071f }, { 0.7071f, -0.7071f }, { -0.7071f, 0.7071f }, { 0.7071f, 0.7071f } };
        for(int q = 0; q < 8; ++q) DrawTextPass(g_beck, title, tx + d[q][0] * o, by + d[q][1] * o, ts, 0, COL_BLACK, true);
        DrawText(g_beck, title, tx, by, ts, 0, Col{ 232, 232, 232, 255 });
        g_beck.xs = xs0;
    }

    float hs = (0.0167f * L.H) / (float)g_bank.capH, tr = L.track * 0.3f;
    { float w = g_bank.Width("SAFE HOUSE", hs, tr); if(w > 0.110f * L.W) hs *= 0.110f * L.W / w; }   // the PC width of a name (SAFE HOUSE: 11 % of the screen)
    float sz = std::min(0.033f * L.H, step * 0.85f);
    float pitch = cols == 2 ? 0.278f * L.W : 0.195f * L.W, icon0 = cols == 2 ? 0.244f * L.W : 0.165f * L.W, gap = 0.026f * L.W;
    const Col ncol = { 172, 203, 241, 255 };
    if(n == 0) { DrawText(g_bank, Tr("NOTHING TO SHOW HERE"), icon0, row0 + 0.5f * g_bank.capH * hs, hs, tr, ncol); return; }
    for(int i = 0; i < n; ++i)
    {
        int c = i / rows, r = i % rows;
        float ix = icon0 + pitch * (float)c, cy = row0 + step * (float)r;
        std::string name = Fit(g_bank, LegendName(e[i]), hs, tr, pitch - gap - 0.01f * L.W);
        if(IsRTL())                                                      // mirrored: icon at the right, name left of it
        {
            float mx = L.W - ix - sz;
            LegendIcon(e[i], mx, cy, sz);
            float w = g_bank.Width(name, hs, tr);
            DrawText(g_bank, name, mx + sz - gap - w, cy + 0.5f * g_bank.capH * hs, hs, tr, ncol);
        }
        else
        {
            LegendIcon(e[i], ix, cy, sz);
            DrawText(g_bank, name, ix + gap, cy + 0.5f * g_bank.capH * hs, hs, tr, ncol);
        }
    }
}

/* double tap: the second tap never reaches the stock map (so it sets no target); a drag / pinch is never a tap */
static void LegendFingerDown(float x, float y)     // Update hook, the frame a finger goes down on the PC map
{
    int64_t now = NowMs();
    g_legDownMs = now; g_legDownInside = InMapFrame(x, y); g_legSecond = false;
    if(!g_cfgMapLegend || !g_legDownInside) return;
    float near = 0.09f * L.H;
    if(now - g_legTapUpMs <= LEG_DOUBLE_MS && fabsf(x - g_legTapX) <= near && fabsf(y - g_legTapY) <= near) { g_legSecond = true; g_mapPass = false; }
}
static void LegendFingerUp(float x, float y, bool moved)   // HandleRootTouch, the frame it goes up
{
    int64_t now = NowMs();
    if(!g_cfgMapLegend || !g_legDownInside) { g_legSecond = false; return; }
    if(g_legSecond)
    {
        if(!moved) { g_legendOn = !g_legendOn; SndPlay(g_legendOn ? g_sndSelect : g_sndBack); LOGI("Map legend %s (double tap)", g_legendOn ? "shown" : "hidden"); }
        g_legTapUpMs = -100000; g_legSecond = false; return;
    }
    if(!moved && now - g_legDownMs <= LEG_TAP_MS) { g_legTapUpMs = now; g_legTapX = x; g_legTapY = y; }
    else g_legTapUpMs = -100000;
}
static void LegendReset() { g_legendOn = false; g_legTapUpMs = -100000; g_legSecond = false; g_legDownInside = false; }

static bool HookAny(const char* what, const char* sym, void* hook, void** orig);   // pcextra.h
static void PlaceNameInstall()
{
    if(!g_cfgPcMap) return;
    bool a = HookAny("CPlaceName::GetForMap (PC map: the place name)", "_ZN10CPlaceName9GetForMapEff", (void*)&HookOf_PlaceName_GetForMap, (void**)&PlaceName_GetForMap);
    bool b = a && HookAny("CFont::PrintString (PC map: the place name inside the frame)", "_ZN5CFont11PrintStringEffPt", (void*)&HookOf_Font_PrintString, (void**)&Font_PrintString);
    g_placeHook = a && b;
    LOGI("PC map place name: %s", g_placeHook ? "moved into the map frame" : "stock position (hook missing)");
}
/* 1.4.2: gang territories on the map. The game (CRadar::DrawRadarGangOverlay, 2.10 = PC) draws a zone only while
   CGangWars::bGangWarsActive is set and with the colour / RadarMode CTheZones::FillZonesWithGangColours stored when the game
   was loaded, so a save whose gangs were set by a CLEO script / save editor (or from before "Doberman") shows no boxes at all.
   In the menu map the boxes are now drawn from the live gang strengths (Ballas, Grove, Vagos, the game's own weighted colour
   and alpha clamp(sum * 3, 55, 120)); a zone under attack (RadarMode 2) still flashes. GangTerritories=0: stock. */
static int       g_cfgGangMap = 1;             // GangTerritories=1
static uint8_t*  g_pZoneInfo = NULL;           // CTheZones::ZoneInfoArray (17 byte CZoneInfo)
static uint8_t*  g_pNavZone  = NULL;           // CTheZones::NavigationZoneArray (32 byte CZone)
static uint16_t* g_pNavCount = NULL;
static uint8_t*  g_pGangR = NULL, *g_pGangG = NULL, *g_pGangB = NULL;
static uint32_t* g_pTimePause = NULL;
static bool (*fnCanGangWarHere)(void*) = NULL;
static void (*fnDrawAreaOnRadar)(const float*, const uint8_t*, bool) = NULL;
DECL_HOOKv(Radar_DrawGangOverlay, bool inMenu)
{
    if(!inMenu || g_cfgGangMap == 0 || !g_pZoneInfo || !g_pNavZone || !g_pNavCount || !fnDrawAreaOnRadar || !g_pGangR) { Radar_DrawGangOverlay(inMenu); return; }
    int n = *g_pNavCount; if(n > 380) n = 380;
    int drawn = 0;
    for(int k = 0; k < n; ++k)
    {
        const uint8_t* z = g_pNavZone + (size_t)k * 32;
        uint16_t zi = 0; memcpy(&zi, z + 0x1c, 2);
        if(zi == 0 || zi >= 380) continue;                                   // 0 = San Andreas (the whole map)
        uint8_t* info = g_pZoneInfo + (size_t)zi * 17;
        int sum = info[0] + info[1] + info[2];                              // GANG_BALLAS, GANG_GROVE, GANG_VAGOS
        if(sum <= 0) continue;
        if(fnCanGangWarHere && !fnCanGangWarHere(info)) continue;
        uint8_t col[4];
        for(int c = 0; c < 3; ++c)
        {
            const uint8_t* tab = c == 0 ? g_pGangR : c == 1 ? g_pGangG : g_pGangB;
            unsigned acc = tab[0] * info[0] + tab[1] * info[1] + tab[2] * info[2];
            col[c] = (uint8_t)(acc / (unsigned)sum);
        }
        col[3] = (uint8_t)std::min(120, std::max(55, sum * 3));
        if(((info[0xf] >> 5) & 3) == 2)                                     // a gang war here: flashing, like the game
        {
            uint32_t t = g_pTimePause ? *g_pTimePause : (uint32_t)NowMs();
            col[3] = (uint8_t)((sinf((float)(t & 0x3ff) * 0.0061359233f) * 0.5f + 0.5f) * (float)col[3]);
        }
        int16_t x1, y1, x2, y2; memcpy(&x1, z + 0x10, 2); memcpy(&y1, z + 0x12, 2); memcpy(&x2, z + 0x16, 2); memcpy(&y2, z + 0x18, 2);
        float r[4] = { (float)x1, (float)y2, (float)x2, (float)y1 };       // the game's order (CRect left, top, right, bottom)
        fnDrawAreaOnRadar(r, col, true);
        ++drawn;
    }
    static int logged = -1; if(logged != drawn) { logged = drawn; LOGI("PC map: %d gang territories drawn", drawn); }
}
static void GangMapInstall()
{
    if(g_cfgGangMap == 0) { LOGI("Gang territories on the map: stock (GangTerritories=0)"); return; }
    g_pZoneInfo = (uint8_t*)aml->GetSym(g_hGame, "_ZN9CTheZones13ZoneInfoArrayE");
    g_pNavZone  = (uint8_t*)aml->GetSym(g_hGame, "_ZN9CTheZones19NavigationZoneArrayE");
    g_pNavCount = (uint16_t*)aml->GetSym(g_hGame, "_ZN9CTheZones28TotalNumberOfNavigationZonesE");
    g_pGangR = (uint8_t*)aml->GetSym(g_hGame, "gaGangColoursR"); g_pGangG = (uint8_t*)aml->GetSym(g_hGame, "gaGangColoursG"); g_pGangB = (uint8_t*)aml->GetSym(g_hGame, "gaGangColoursB");
    g_pTimePause = (uint32_t*)aml->GetSym(g_hGame, "_ZN6CTimer31m_snTimeInMillisecondsPauseModeE");
    SET_TO(fnCanGangWarHere,  aml->GetSym(g_hGame, "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo"));
    SET_TO(fnDrawAreaOnRadar, aml->GetSym(g_hGame, "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb"));
    if(!g_pZoneInfo || !g_pNavZone || !g_pNavCount || !g_pGangR || !g_pGangG || !g_pGangB || !fnDrawAreaOnRadar) { LOGI("Gang territories on the map: game data not found, stock"); return; }
    bool ok = HookAny("CRadar::DrawRadarGangOverlay (map: gang territories from the live gang strengths)", "_ZN6CRadar20DrawRadarGangOverlayEb", (void*)&HookOf_Radar_DrawGangOverlay, (void**)&Radar_DrawGangOverlay);
    LOGI("Gang territories on the map: %s", ok ? "always drawn (GangTerritories=1)" : "hook missing, stock");
}
static void LegendInstall()
{
    GangMapInstall();                                                   // 1.4.2
    if(!g_cfgMapLegend) { LOGI("PC map legend is off (MapLegend=0)"); return; }
    g_pLegList  = (int16_t*)aml->GetSym(g_hGame, "_ZN6CRadar13MapLegendListE");
    g_pLegCount = (uint16_t*)aml->GetSym(g_hGame, "_ZN6CRadar16MapLegendCounterE");
    g_pBlipSpr  = (void**)aml->GetSym(g_hGame, "_ZN6CRadar16RadarBlipSpritesE");
    g_pArrowCol = (uint8_t*)aml->GetSym(g_hGame, "_ZN6CRadar15ArrowBlipColourE");
    g_pTraces   = (uint8_t*)aml->GetSym(g_hGame, "_ZN6CRadar13ms_RadarTraceE");
    SET_TO(fnTraceColour, aml->GetSym(g_hGame, "_ZN6CRadar19GetRadarTraceColourEjhh"));
    g_legHook = HookAny("CRadar::DrawBlips (PC map legend: the game's list moves into the panel)", "_ZN6CRadar9DrawBlipsEf", (void*)&HookOf_Radar_DrawBlips, (void**)&Radar_DrawBlips);
    LOGI("PC map legend: list %p, counter %p, blip icons %p, arrow colours %p, blips %p, stock legend hook %s",
         g_pLegList, g_pLegCount, g_pBlipSpr, g_pArrowCol, g_pTraces, g_legHook ? "on (the stock strip is hidden under the PC map)" : "off");
}
