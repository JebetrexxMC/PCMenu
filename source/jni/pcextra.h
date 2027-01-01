/* PCMenu 1.2.0 additions, included by main.cpp after the menu model / drawing helpers:
 *   - PLT slot finder (any exported libGTASA function called through its own .got.plt)
 *   - Transparent variant (PCMENU_TRANSPARENT, libPCMenuT32/64.so): the blurred game frame behind the pause menu,
 *     the Android port of III.VC.SA.TransparentMenu (capture the frame buffer from CHud::Draw while no menu is up)
 *   - Controller support: CHID menu mappings drive the PC menu (up / down / left / right / accept / back)
 *   - Loading screen: mobilesc0..mobilesc27 splash cycle and a PC style progress bar (thin grey bar under the logo, as on PC)
 */
#pragma once
#include <link.h>
#include <elf.h>
#include <pthread.h>

/* ------------------------------------------------------------------------------------------ */
/*  Config (read by LoadConfig through ExtraConfig)                                             */
/* ------------------------------------------------------------------------------------------ */
static bool  g_cfgController   = true;    // Controller=1: gamepad / keyboard drives the PC menu
static bool  g_cfgInlineHook   = false;   // InlineHookFallback=1: hook the function body when no PLT slot is found
static bool  g_cfgTransparent  = true;    // Transparent=1 (only in the T build): the paused game shows through the menu
static bool  g_cfgTrBlur       = true;    // TransparentBlur=1
static int   g_cfgTrDim        = 150;     // MenuTransparency / TransparentDim=0..255: darkening over the game frame (Transparent Menu V5 names)
static int   g_cfgTrInterval   = 8;       // CaptureInterval=N: capture every N-th game frame (1.3.6: 8, was 2)
static float g_cfgTrBlurAmt    = 4.0f;    // MenuBlur=0..10 (1.3.6): blur strength, 0 = sharp
static int   g_cfgTrDiv        = 4;       // CaptureDivider=1..8 (1.3.6): the game frame is kept at 1/N size (cheap, and blurred by itself)
static bool  g_cfgTrFlip       = false;   // TransparentFlipY=1 if the frame appears upside down on a device
static bool  g_cfgFileGuard    = true;    // FileGuard=1 (1.3.3): a data file gta.dat lists but that is missing is read as empty instead of crashing
static bool  g_cfgMapFit       = true;    // MapFitFrame=1 (1.4.1): the stock map scrolls up to the PC frame
static bool  g_cfgLoadScreen   = true;    // LoadingScreen=1: PC style loading screen
static int   g_cfgSplashFirst  = 0;       // SplashFirst / SplashLast: mobilesc<N>.png range
static int   g_cfgSplashLast   = 27;
static float g_cfgSplashSec    = 5.0f;    // SplashSeconds
static bool  g_cfgSplashRandom = false;   // Order=Random | Sequential
static bool  g_cfgProgressBar  = true;    // ProgressBar=1
static float g_cfgLogoHeight   = 0.34f;   // LogoHeight (1.3.4): the PC logo (pc/lds/pclogo.png) height as a part of the screen height, 0 = no separate logo
static bool  g_cfgLoadMusic    = false;   // LoadingMusic=1: ldsc.mp3 while loading
static int   g_cfgSplashPreload = 3;      // SplashPreload=1..8: pictures prepared (main thread) per loading screen
static int   g_cfgSplashFit    = 0;       // SplashFit=Fill | Fit | PC (1.2.3 default Fill: the picture covers the screen, like the reference)
static bool  g_cfgLoadText     = false;   // 1.3.2: the tip / percent texts are removed (LoadingText is ignored)

static void ExtraConfig(const std::string& k, const std::string& v)
{
    int i = atoi(v.c_str());
    if(k == "Controller")              g_cfgController = i != 0;
    else if(k == "InlineHookFallback") g_cfgInlineHook = i != 0;
    else if(k == "Transparent")        g_cfgTransparent = i != 0;
    else if(k == "TransparentBlur")    g_cfgTrBlur = i != 0;
    else if(k == "TransparentDim" || k == "MenuTransparency" || k == "SetMenuTransparency") g_cfgTrDim = std::min(255, std::max(0, i));
    else if(k == "CaptureInterval")    g_cfgTrInterval = std::min(60, std::max(1, i));
    else if(k == "MenuBlur" || k == "SetMenuBlur") { float f = (float)atof(v.c_str()); g_cfgTrBlurAmt = std::min(10.0f, std::max(0.0f, f)); g_cfgTrBlur = g_cfgTrBlurAmt > 0.0f; }
    else if(k == "CaptureDivider")     g_cfgTrDiv = std::min(8, std::max(1, i));
    else if(k == "MapTransparency" || k == "SetMapTransparency") g_cfgMapDim = std::min(255, std::max(0, i));
    else if(k == "NoMenuBorderOnMap")  g_cfgMapNoBorder = i != 0;
    else if(k == "MapFitFrame")        g_cfgMapFit = i != 0;
    else if(k == "MapLegend")          g_cfgMapLegend = i != 0;
    else if(k == "GangTerritories")    g_cfgGangMap = i;
    else if(k == "FullBackground")     g_cfgFullBg = i != 0;
    else if(k == "FullBackgroundDim")  g_cfgFullBgDim = std::min(255, std::max(0, i));
    else if(k == "FontColorMultiplier")
    {
        float m[3] = { 1, 1, 1 }; int n = sscanf(v.c_str(), " %f , %f , %f", &m[0], &m[1], &m[2]);
        if(n == 1) m[1] = m[2] = m[0];
        if(n == 1 || n == 3) for(int c = 0; c < 3; ++c) g_fontMul[c] = std::min(4.0f, std::max(0.0f, m[c]));
    }
    else if(k == "FontBorder")         g_fontBorder = std::min(5.0f, std::max(0.0f, (float)atof(v.c_str())));
    else if(k == "FontBorderColor")
    {
        int c[4] = { 0, 0, 0, 255 }; int n = sscanf(v.c_str(), " %d , %d , %d , %d", &c[0], &c[1], &c[2], &c[3]);
        if(n >= 3) g_fontBorderCol = Col{ (uint8_t)std::min(255, std::max(0, c[0])), (uint8_t)std::min(255, std::max(0, c[1])), (uint8_t)std::min(255, std::max(0, c[2])), (uint8_t)std::min(255, std::max(0, c[3])) };
    }
    else if(k == "TransparentFlipY")   g_cfgTrFlip = i != 0;
    else if(k == "FileGuard")          g_cfgFileGuard = i != 0;
    else if(k == "LoadingScreen")      g_cfgLoadScreen = i != 0;
    else if(k == "SplashFirst")        g_cfgSplashFirst = std::min(99, std::max(0, i));
    else if(k == "SplashLast")         g_cfgSplashLast = std::min(99, std::max(0, i));
    else if(k == "SplashSeconds")      { float f = (float)atof(v.c_str()); g_cfgSplashSec = (f >= 0.5f && f <= 120.0f) ? f : 5.0f; }
    else if(k == "Order")              { std::string u = Upper(v); g_cfgSplashRandom = (u == "RANDOM" || u == "1"); }
    else if(k == "ProgressBar")        g_cfgProgressBar = i != 0;
    else if(k == "LogoHeight")         g_cfgLogoHeight = std::min(0.8f, std::max(0.0f, (float)atof(v.c_str())));
    else if(k == "LoadingMusic")       g_cfgLoadMusic = i != 0;
    else if(k == "SplashPreload")      g_cfgSplashPreload = std::min(8, std::max(1, i));
    else if(k == "LoadingText")        g_cfgLoadText = i != 0;
    else if(k == "SplashFit")          { std::string u = Upper(v); g_cfgSplashFit = (u == "FILL" || u == "0") ? 0 : (u == "FIT" || u == "1") ? 1 : 2; }
}

/* ------------------------------------------------------------------------------------------ */
/*  PLT slot finder                                                                             */
/* ------------------------------------------------------------------------------------------ */
struct PltInfo { uintptr_t base; const ElfW(Sym)* symtab; const char* strtab; uintptr_t jmprel; size_t pltsz; bool rela; bool ok; };
static PltInfo g_plt = { 0, NULL, NULL, 0, 0, false, false };
static int PltPhdrCb(struct dl_phdr_info* info, size_t, void* data)
{
    PltInfo* p = (PltInfo*)data;
    if(!info->dlpi_name || !strstr(info->dlpi_name, "libGTASA.so")) return 0;
    if(g_libBase && info->dlpi_addr != g_libBase) return 0;
    uintptr_t base = info->dlpi_addr;
    for(int i = 0; i < info->dlpi_phnum; ++i)
    {
        if(info->dlpi_phdr[i].p_type != PT_DYNAMIC) continue;
        const ElfW(Dyn)* d = (const ElfW(Dyn)*)(base + info->dlpi_phdr[i].p_vaddr);
        int pltrel = 0;
        for(; d->d_tag != DT_NULL; ++d)
        {
            uintptr_t v = (uintptr_t)d->d_un.d_ptr;
            uintptr_t a = v < base ? v + base : v;          // bionic leaves d_ptr unrelocated, glibc relocates it
            switch(d->d_tag)
            {
                case DT_SYMTAB:   p->symtab = (const ElfW(Sym)*)a; break;
                case DT_STRTAB:   p->strtab = (const char*)a; break;
                case DT_JMPREL:   p->jmprel = a; break;
                case DT_PLTRELSZ: p->pltsz  = (size_t)d->d_un.d_val; break;
                case DT_PLTREL:   pltrel = (int)d->d_un.d_val; break;
                default: break;
            }
        }
        p->rela = (pltrel == DT_RELA);
        p->base = base;
        p->ok = p->symtab && p->strtab && p->jmprel && p->pltsz;
        return 1;
    }
    return 0;
}
static uintptr_t FindPltSlot(const char* name)
{
    if(!g_plt.ok) { static bool tried = false; if(tried) return 0; tried = true; dl_iterate_phdr(PltPhdrCb, &g_plt); if(!g_plt.ok) { LOGE("PLT table of libGTASA.so not found"); return 0; } }
    size_t ent = g_plt.rela ? sizeof(ElfW(Rela)) : sizeof(ElfW(Rel));
    for(size_t off = 0; off + ent <= g_plt.pltsz; off += ent)
    {
        uintptr_t r_offset; size_t symi;
        if(g_plt.rela) { const ElfW(Rela)* r = (const ElfW(Rela)*)(g_plt.jmprel + off); r_offset = r->r_offset; symi = (size_t)BYBIT(ELF32_R_SYM(r->r_info), ELF64_R_SYM(r->r_info)); }
        else           { const ElfW(Rel)*  r = (const ElfW(Rel)*) (g_plt.jmprel + off); r_offset = r->r_offset; symi = (size_t)BYBIT(ELF32_R_SYM(r->r_info), ELF64_R_SYM(r->r_info)); }
        if(!symi) continue;
        const char* n = g_plt.strtab + g_plt.symtab[symi].st_name;
        if(!strcmp(n, name)) return g_plt.base + r_offset;
    }
    return 0;
}
/* hook an exported libGTASA function through its PLT slot (inline only when allowed in the ini) */
static bool HookAny(const char* what, const char* sym, void* hook, void** orig)
{
    uintptr_t slot = FindPltSlot(sym), cur = 0;
    if(slot && SafeCopy((void*)slot, &cur, sizeof(cur)) && cur)
    {
        bool ok = aml->HookPLT((void*)slot, hook, orig);
        LOGI("hook %s -> %s (PLT slot %p, previous %p%s)", what, ok ? "installed" : "FAILED", (void*)slot, (void*)cur, OwnerOf(cur) != "libGTASA.so" ? (", owner " + OwnerOf(cur)).c_str() : "");
        return ok;
    }
    uintptr_t fn = aml->GetSym(g_hGame, sym);
    if(g_cfgInlineHook && fn)
    {
        bool ok = aml->Hook((void*)fn, hook, orig);
        LOGI("hook %s -> %s (inline at %p: InlineHookFallback=1)", what, ok ? "installed" : "FAILED", (void*)fn);
        return ok;
    }
    LOGI("hook %s skipped: no PLT slot%s", what, fn ? " (InlineHookFallback=1 would hook the function itself)" : " and no symbol");
    return false;
}

/* 1.2.8: the loading screen functions are hooked inline first. CLoadingScreen::Init has no PLT slot at all (32 + 64 bit)
   and the 64 bit DisplayPCScreen calls RenderSplash / RenderLoadingBar directly (bl), so with InlineHookFallback=0 the
   1.2.0 - 1.2.7 PC loading screen was never switched on (the stock / another mod's screen stayed). */
static bool HookLoading(const char* what, const char* sym, void* hook, void** orig)
{
    uintptr_t fn = aml->GetSym(g_hGame, sym);
    if(fn)
    {
        bool ok = aml->Hook((void*)fn, hook, orig);
        LOGI("hook %s -> %s (inline at %p)", what, ok ? "installed" : "FAILED", (void*)fn);
        if(ok) return true;
    }
    return HookAny(what, sym, hook, orig);
}

/* ------------------------------------------------------------------------------------------ */
/*  RenderWare helpers used below                                                               */
/* ------------------------------------------------------------------------------------------ */
static void* (*fnRasterPush)(void*) = NULL;
static void* (*fnRasterPop)() = NULL;
static void* (*fnRasterRenderFast)(void*, int, int) = NULL;
struct RwRectI { int x, y, w, h; };
static void* (*fnRasterRenderScaled)(void*, RwRectI*) = NULL;   // 1.3.6: the game frame straight into a small texture
static void* (*fnCurCamera)() = NULL;
static int   (*fnTexDestroy)(void*) = NULL;
static void** g_pScene = NULL;                  // GlobalScene { RpWorld* world; RwCamera* camera; }
#define RWCAM_FRAMEBUFFER BYBIT(0x60, 0x80)
#define RWRAS_WIDTH       BYBIT(0x0C, 0x18)
static bool RasterSize(void* ras, int& w, int& h)
{
    int wh[2] = { 0, 0 };
    if(!ras || !SafeCopy((uint8_t*)ras + RWRAS_WIDTH, wh, sizeof(wh))) return false;
    w = wh[0]; h = wh[1];
    return w > 16 && h > 16 && w <= 16384 && h <= 16384;
}
static void* TexRaster(void* tex) { void* r = NULL; if(tex) SafeCopy(tex, &r, sizeof(r)); return r; }   // RwTexture::raster is the first field

/* ------------------------------------------------------------------------------------------ */
/*  Transparent menu (T build)                                                                  */
/* ------------------------------------------------------------------------------------------ */
#ifdef PCMENU_TRANSPARENT
static const bool kTransparentBuild = true;
#else
static const bool kTransparentBuild = false;
#endif
static void*   g_capRaster = NULL;
static void*   g_capTex = NULL;
static int     g_capW = 0, g_capH = 0, g_capFrame = 0;
static bool    g_capValid = false, g_capFailed = false, g_capHook = false;
static int64_t g_capMs = -100000;
/* 1.4.1: a loading screen drops the copy (the world it shows is gone) and holds new copies for a while; the copy texture is
   made again on the game thread at the next good frame (never destroyed from a loading screen) */
static std::atomic<int64_t> g_capHoldUntil{0};
static std::atomic<bool>    g_capReset{false};
static int                  g_capGood = 0;          // HUD frames in a row with a real current camera, in game
static void CapHold(int ms) { g_capValid = false; g_capReset = true; g_capGood = 0; int64_t t = NowMs() + ms; if(t > g_capHoldUntil.load()) g_capHoldUntil.store(t); }

static void* CurrentFrameBuffer()
{
    void* cam = fnCurCamera ? fnCurCamera() : NULL;
    if(!cam && g_pScene) SafeCopy(&g_pScene[1], &cam, sizeof(cam));
    void* fb = NULL;
    if(cam) SafeCopy((uint8_t*)cam + RWCAM_FRAMEBUFFER, &fb, sizeof(fb));
    return fb;
}
static bool g_capNoScale = false;           // RwRasterRenderScaled refused: full size copies (as before 1.3.6)
static void CapTexLinear(void* tex)          // RwTexture::filterAddressing: linear filtering, clamped, so the small frame is drawn smooth
{
    uint8_t* fa = (uint8_t*)tex + 4 * sizeof(void*) + 64; uint32_t v = 0;
    if(!SafeCopy(fa, &v, sizeof(v)) || (v & 0xff) > 6) return;
    v = (v & ~0xFFFFu) | 0x02u | (3u << 8) | (3u << 12); *(volatile uint32_t*)fa = v;
}
static void CaptureFrame()
{
    if(!kTransparentBuild || !g_cfgTransparent || g_capFailed || !fnRasterPush || !fnRasterPop || !fnRasterRenderFast) return;
    int64_t now = NowMs();
    if(now - g_liveMs < 300) return;                       // a menu is (or was just) on screen: keep the last clean game frame
    if(now < g_capHoldUntil.load() || !InGame()) { g_capGood = 0; if(!InGame()) g_capValid = false; return; }   // 1.4.1: loading / no game
    static int64_t lastCall = 0;
    if(now - lastCall > 1000) g_capGood = 0;               // 1.4.1: the world was not drawn for a while (paused, loading)
    lastCall = now;
    void* cam = fnCurCamera ? fnCurCamera() : NULL;        // 1.4.1: only inside a real camera update (no Scene.camera guess)
    if(!cam) { g_capGood = 0; return; }
    if(++g_capGood < 30) return;                           // 1.4.1: half a second of normal frames after a load / start first
    if(g_capReset.exchange(false))                         // 1.4.1: a new copy texture after a loading screen
    {
        if(g_capTex && fnTexDestroy) fnTexDestroy(g_capTex);
        g_capTex = NULL; g_capRaster = NULL; g_capValid = false; g_capW = g_capH = 0;
        return;                                            // made on the next frame
    }
    if(++g_capFrame % g_cfgTrInterval && g_capValid) return;   // (the very first frame is taken at once)
    void* fb = NULL; SafeCopy((uint8_t*)cam + RWCAM_FRAMEBUFFER, &fb, sizeof(fb)); int w, h;
    if(!RasterSize(fb, w, h)) return;
    if(g_pRsGlobal)                                        // sanity: the frame buffer is the screen, not some render target
    {
        int sw = 0, sh = 0; SafeCopy((uint8_t*)g_pRsGlobal + OFF_RS_WIDTH, &sw, 4); SafeCopy((uint8_t*)g_pRsGlobal + OFF_RS_HEIGHT, &sh, 4);
        if(sw > 0 && sh > 0 && (w < sw / 4 || h < sh / 4)) return;
    }
    bool scaled = fnRasterRenderScaled && g_cfgTrDiv > 1 && !g_capNoScale;
    int cw = scaled ? std::max(32, w / g_cfgTrDiv) : w, ch = scaled ? std::max(32, h / g_cfgTrDiv) : h;
    if(!g_capRaster || cw != g_capW || ch != g_capH)
    {
        if(g_capTex && fnTexDestroy) fnTexDestroy(g_capTex);
        g_capTex = NULL; g_capRaster = NULL; g_capValid = false;
        g_capRaster = fnRasterCreate(cw, ch, 0, 0x05 /*rwRASTERTYPECAMERATEXTURE*/);
        g_capTex = g_capRaster ? fnTexCreate(g_capRaster) : NULL;
        if(!g_capTex) { g_capFailed = true; LOGE("Transparent menu: cannot create a %dx%d capture texture: the menu stays opaque", cw, ch); return; }
        CapTexLinear(g_capTex);
        g_capW = cw; g_capH = ch;
        LOGI("Transparent menu: capture texture %dx%d created (screen %dx%d, every %d frames)", cw, ch, w, h, g_cfgTrInterval);
    }
    if(!fnRasterPush(g_capRaster)) return;
    void* ok;
    if(scaled) { RwRectI r = { 0, 0, cw, ch }; ok = fnRasterRenderScaled(fb, &r); }
    else ok = fnRasterRenderFast(fb, 0, 0);
    fnRasterPop();
    if(!ok && scaled) { g_capNoScale = true; LOGI("Transparent menu: scaled copy not supported here: full size copies"); return; }
    if(!ok) return;
    g_capValid = true; g_capMs = now;
}

DECL_HOOKv(CHud_Draw, void)
{
    CaptureFrame();                                        // the 3D world is finished, the HUD is not drawn yet
    CHud_Draw();
    AchHudFrame();                                         // 1.4.0: achievement checks + "Achievement Unlocked" popup over the HUD
}

/* Draws the paused game (blurred and darkened) as the backdrop. false = nothing drawn: the caller paints its opaque black. */
static bool TransparentBackdrop()
{
    if(!kTransparentBuild || !g_cfgTransparent || !g_capValid || !g_capTex || !InGame() || NowMs() < g_capHoldUntil.load()) return false;
    float v0 = g_cfgTrFlip ? 1.0f : 0.0f, v1 = g_cfgTrFlip ? 0.0f : 1.0f;
    FillRect(0, 0, L.W, L.H, COL_BLACK);
    DrawTex(g_capTex, 0, 0, L.W, L.H, 0, v0, 1, v1, COL_WHITE);
    if(g_cfgTrBlur && g_cfgTrBlurAmt > 0.0f)
    {   // 1.3.6: 4 shifted copies of the (already small, so already soft) frame with running-average weights, instead of 12 full ones
        static const float ox[4] = { 0.7071f, -0.7071f, 0.7071f, -0.7071f }, oy[4] = { 0.7071f, 0.7071f, -0.7071f, -0.7071f };
        float r = 0.0012f * L.H * g_cfgTrBlurAmt;
        for(int i = 0; i < 4; ++i)
        {
            uint8_t a = (uint8_t)(255.0f / (float)(i + 2));
            float dx = ox[i] * r, dy = oy[i] * r;
            DrawTex(g_capTex, dx, dy, L.W + dx, L.H + dy, 0, v0, 1, v1, Col{ 255, 255, 255, a });
        }
    }
    FillRect(0, 0, L.W, L.H, Col{ 0, 0, 0, (uint8_t)g_cfgTrDim });
    return true;
}
static bool TexSize(void* tex, int& w, int& h) { return tex && RasterSize(TexRaster(tex), w, h); }
static bool MapGameBehind(float x0, float y0, float x1, float y1)   // 1.3.6: MapTransparency < 255: the paused game around the map frame
{
    if(g_cfgMapDim >= 255 || !kTransparentBuild || !g_cfgTransparent || !g_capValid || !g_capTex || !InGame() || NowMs() < g_capHoldUntil.load()) return false;
    float v0 = g_cfgTrFlip ? 1.0f : 0.0f, dv = g_cfgTrFlip ? -1.0f : 1.0f;
    struct R { float a, b, c, d; } rs[4] = { { 0, 0, L.W, y0 }, { 0, y1, L.W, L.H }, { 0, y0, x0, y1 }, { x1, y0, L.W, y1 } };
    for(int i = 0; i < 4; ++i)
    {
        const R& r = rs[i]; if(r.c <= r.a || r.d <= r.b) continue;
        DrawTex(g_capTex, r.a, r.b, r.c, r.d, r.a / L.W, v0 + dv * r.b / L.H, r.c / L.W, v0 + dv * r.d / L.H, COL_WHITE);
        FillRect(r.a, r.b, r.c, r.d, Col{ 0, 0, 0, (uint8_t)g_cfgMapDim });
    }
    return true;
}
static bool TransparentPicture() { return !(kTransparentBuild && g_cfgTransparent && g_capValid && InGame()); }   // the page pictures stay off over the game frame

/* ------------------------------------------------------------------------------------------ */
/*  Controller                                                                                  */
/* ------------------------------------------------------------------------------------------ */
enum { HM_ACCEPT = 0x38, HM_CANCEL = 0x39, HM_DOWN = 0x3C, HM_UP = 0x3D, HM_LEFT = 0x3E, HM_RIGHT = 0x3F, HM_MACCEPT = 0x40, HM_MBACK = 0x41, HM_MMAP = 0x42 };
static bool (*CHID_IsJustPressed)(int) = NULL;
static bool (*CHID_IsPressed)(int, float*) = NULL;
static bool (*CHID_IsReleased)(int) = NULL;
static bool (*CHID_IsPressedPos)(int) = NULL;
static bool (*CHID_IsPressedNeg)(int) = NULL;
static bool (*CHID_IsReleasedPos)(int) = NULL;
static bool (*CHID_IsReleasedNeg)(int) = NULL;
static bool (*CHID_IsDoubleTapped)(int) = NULL;
static bool g_padHooked = false, g_padUsed = false;

static bool PadOwnsMenu() { return g_cfgController && g_kind != SK_NONE && !(g_kind == SK_ROOT && g_view == VIEW_MAP) && NowMs() - g_liveMs < 500; }
static bool IsMenuMapping(int m)
{
    switch(m)
    {
        case HM_ACCEPT: case HM_CANCEL: case HM_DOWN: case HM_UP: case HM_LEFT: case HM_RIGHT: case HM_MACCEPT: case HM_MMAP: return true;
        case HM_MBACK: return !(g_kind == SK_ROOT && g_view == VIEW_MAIN);   // on the root the stock BACK (= resume) still works
        default: return false;
    }
}
static bool Blind(int m) { return g_inStockUpdate && PadOwnsMenu() && IsMenuMapping(m); }   // the stock menu must not act on the pad while ours does
DECL_HOOKb(HID_JustPressed, int m)       { return Blind(m) ? false : HID_JustPressed(m); }
DECL_HOOKb(HID_Pressed, int m, float* v) { if(Blind(m)) { if(v) *v = 0; return false; } return HID_Pressed(m, v); }
DECL_HOOKb(HID_Released, int m)          { return Blind(m) ? false : HID_Released(m); }
DECL_HOOKb(HID_PressedPos, int m)        { return Blind(m) ? false : HID_PressedPos(m); }
DECL_HOOKb(HID_PressedNeg, int m)        { return Blind(m) ? false : HID_PressedNeg(m); }
DECL_HOOKb(HID_ReleasedPos, int m)       { return Blind(m) ? false : HID_ReleasedPos(m); }
DECL_HOOKb(HID_ReleasedNeg, int m)       { return Blind(m) ? false : HID_ReleasedNeg(m); }
DECL_HOOKb(HID_DoubleTapped, int m)      { return Blind(m) ? false : HID_DoubleTapped(m); }

static bool PadJust(int m) { bool (*f)(int) = HID_JustPressed ? HID_JustPressed : CHID_IsJustPressed; return f && f(m); }
static bool PadHeld(int m) { bool (*f)(int, float*) = HID_Pressed ? HID_Pressed : CHID_IsPressed; float v = 0; return f && f(m, &v); }

struct Repeat { bool held; int64_t next; };
static Repeat g_rep[4] = { { false, 0 }, { false, 0 }, { false, 0 }, { false, 0 } };
static bool PadRepeat(int idx, int m)                      // just pressed, then auto-repeat while held (350 ms, then every 90 ms)
{
    int64_t now = NowMs();
    bool held = PadHeld(m), just = PadJust(m);
    Repeat& r = g_rep[idx];
    if(just || (held && !r.held)) { r.held = true; r.next = now + 350; return true; }
    if(!held) { r.held = false; return false; }
    if(now >= r.next) { r.next = now + 90; return true; }
    return false;
}

static void ActivateModRow(int r)
{
    if(r == (int)g_modRows.size()) { SndPlay(g_sndBack); OpenView(VIEW_MAIN); return; }
    if(r < 0 || r > (int)g_modRows.size()) return;
    ModRow& mr = g_modRows[r];
    if(mr.kind == MR_TAB && mr.cb) { SndPlay(g_sndSelect); if(mr.idx >= 0 && mr.idx < g_stockCount) SetPageTitle(2, g_stockKeys[mr.idx]); VoidFn cb = mr.cb; LOGI("Mods action '%s' (tile %d) -> %p", mr.label.c_str(), mr.idx, (void*)cb); CallTile(g_activeTop, mr.idx, cb); }
    else if(mr.kind == MR_SETTINGS) { SndPlay(g_sndSelect); StartNav(""); }
    else if(mr.kind == MR_FILE && g_pcOptions && fnOnSettings) { SndPlay(g_sndSelect); StartNav(mr.label); }
}
static void KeepModRowVisible()
{
    if(g_sel < 0 || g_sel >= (int)g_modRows.size()) return;
    float top = (float)g_sel * L.rowStep, bot = top + L.rowStep, win = L.listBottom - L.listTop;
    if(top < g_scroll) g_scroll = top;
    if(bot > g_scroll + win) g_scroll = bot - win;
    g_scroll = std::min(std::max(g_scroll, 0.0f), MaxScroll());
}
static void KeepPageRowVisible()
{
    if(g_sel < 0 || g_sel >= PageCount()) return;
    float top = PageStep() * (float)g_sel, bot = top + PageStep(), win = PageWinBottom() - PageWinTop();
    if(top < g_scroll) g_scroll = top;
    if(bot > g_scroll + win) g_scroll = bot - win;
    g_scroll = std::min(std::max(g_scroll, 0.0f), PageMaxScroll());
}
static void PageAdjust(int dir)                            // left / right on a settings row
{
    if(g_kind != SK_PAGE || g_sel < 0 || g_sel >= (int)g_pageRows.size()) return;
    PRow& r = g_pageRows[g_sel];
    if(IsRTL() && (r.kind == PK_SKG_OPTION || r.kind == PK_SKG_SLIDER)) dir = -dir;
    if(r.kind == PK_SKG_OPTION) { if(SkgOptionChange(r.item, dir)) SndPlay(g_sndSelect); return; }      // 1.3.6: SkyGFX Extended rows
    if(r.kind == PK_SKG_SLIDER) { SkgSlider s; if(SkgSliderRead(r.item, s) && SkgSliderWrite(r.item, s.value + dir * std::max(1, (s.vmax - s.vmin) / 20))) SndPlay(g_sndSelect); return; }
    SView v; if((r.kind != 1 && r.kind != 2) || !ReadSetting(r.setId, v)) return;
    if(IsRTL()) dir = -dir;
    int nv;
    if(r.kind == 1) { nv = v.value + dir; if(nv > v.vmax) nv = v.vmin; if(nv < v.vmin) nv = v.vmax; }
    else            { int step = std::max(1, (v.vmax - v.vmin) / 20); nv = std::min(v.vmax, std::max(v.vmin, v.value + dir * step)); }
    if(WriteSetting(r.setId, nv)) SndPlay(g_sndSelect);
}

/* called from the MobileMenu::Update hook, after the stock update, while the PC menu owns the screen */
static void ControllerNav()
{
    if(!g_cfgController || !g_padHooked) return;
    if(g_nav != NAV_NONE || (g_returnToMods && g_kind == SK_OPTIONS)) return;
    if(g_kind == SK_ROOT && g_view == VIEW_MAP) return;    // the stock map reads the pad itself (its Back leaves the map mode; the Update hook notices)
    bool up = PadRepeat(0, HM_UP), down = PadRepeat(1, HM_DOWN), left = PadRepeat(2, HM_LEFT), right = PadRepeat(3, HM_RIGHT);
    bool accept = PadJust(HM_MACCEPT) || PadJust(HM_ACCEPT);
    bool back = PadJust(HM_MBACK) || PadJust(HM_CANCEL);
    if(!(up || down || left || right || accept || back)) return;
    if(!g_padUsed) { g_padUsed = true; LOGI("Controller input reached the PC menu"); }
    ComputeLayout();

    if(g_kind == SK_ROOT && g_view == VIEW_MAIN)
    {
        int n = (int)g_entries.size(); if(n <= 0) return;
        if(g_sel < 0 || g_sel >= n) g_sel = 0;
        if(up)   { g_sel = (g_sel + n - 1) % n; SndPlay(g_sndSelect); }
        if(down) { g_sel = (g_sel + 1) % n; SndPlay(g_sndSelect); }
        if(accept) ActivateMain(g_sel);
        return;                                            // (Back on the root = the stock resume / nothing: left to the game)
    }
    if(g_kind == SK_ROOT && g_view == VIEW_ACH) { AchNav(up, down, accept, back); return; }   // 1.4.0
    if(g_kind == SK_ROOT && g_view == VIEW_MODS)
    {
        int n = (int)g_modRows.size() + 1;                 // + BACK
        if(g_sel < 0 || g_sel >= n) g_sel = 0;
        if(up)   { g_sel = (g_sel + n - 1) % n; SndPlay(g_sndSelect); KeepModRowVisible(); }
        if(down) { g_sel = (g_sel + 1) % n; SndPlay(g_sndSelect); KeepModRowVisible(); }
        if(accept) ActivateModRow(g_sel);
        if(back) { SndPlay(g_sndBack); OpenView(VIEW_MAIN); }
        return;
    }
    // 1.3.2: Brief = scroll the text; Stats = rows are the categories, left / right scroll the stat list
    if(g_kind == SK_PAGE && (g_style == PS_BRIEF || g_style == PS_STATS))
    {
        float pageStep = 0.30f * L.H;
        if(g_style == PS_BRIEF)
        {
            if(up)   g_infoScroll = std::max(0.0f, g_infoScroll - 0.043f * L.H * 2);
            if(down) g_infoScroll = std::min(g_infoMax, g_infoScroll + 0.043f * L.H * 2);
            if(accept || back) g_backRequested = true;
            return;
        }
        if(left)  g_infoScroll = std::max(0.0f, g_infoScroll - pageStep);
        if(right) g_infoScroll = std::min(g_infoMax, g_infoScroll + pageStep);
        left = right = false;
        if(!(up || down || accept || back)) return;
    }
    // pages / tiles: rows 0..n-1, then BACK (-2) except in dialogs
    int n = PageCount();
    bool hasBack = (g_style != PS_DIALOG);
    if(up || down)
    {
        std::vector<int> order; for(int i = 0; i < n; ++i) order.push_back(i); if(hasBack) order.push_back(-2);
        if(order.empty()) return;
        int pos = 0; for(size_t i = 0; i < order.size(); ++i) if(order[i] == g_sel) pos = (int)i;
        int m = (int)order.size();
        pos = up ? (pos + m - 1) % m : (pos + 1) % m;
        g_sel = order[pos]; SndPlay(g_sndSelect);
        KeepPageRowVisible();
    }
    if(left || right) PageAdjust(right ? 1 : -1);
    if(accept) { if(g_sel == -2) DoBack(true); else ActivatePageRow(g_sel); }
    if(back) g_backRequested = true;                       // handled right after (same path as the Android back key)
}

/* ------------------------------------------------------------------------------------------ */
/*  1.3.2: PC style STATS and BRIEF pages                                                        */
/* ------------------------------------------------------------------------------------------ */
/* Reverse engineered from StatsScreen::Render / BriefScreen::Render (2.10 arm64, cross-checked in the armv7 build):
   - Stats: StatsScreen is a SelectScreen whose rows are the categories (ActionSelection -> StatsScreen::StatsCat(screen, cat),
     which stores the category at +0x4C / +0x38). The lines come from CStats::ConstructStatLine(line, cat) (99999 = number of
     lines), the name in gGxtString, the value in gGxtString2, or a bar chart when CStats::m_ThisStatIsABarChart holds a stat id
     (CStats::GetStatValue(id) / 1000). The criminal rating line is CStats::FindCriminalRatingNumber / FindCriminalRatingString.
   - Brief: CMessages::PreviousBriefs, 20 entries (newest first) of { char key[8]; GxtChar* text; int num[6]; GxtChar* str; }
     = 48 bytes (64 bit) / 40 bytes (32 bit), text finished by CMessages::InsertNumberInString + InsertStringInString.
   Every function is looked up by name; a missing one keeps the stock screen. */
typedef int  (*StatLineFn)(int, unsigned char);
typedef float(*StatValueFn)(unsigned short);
typedef void (*InsNumFn)(unsigned short*, int, int, int, int, int, int, unsigned short*);
typedef void (*InsStrFn)(unsigned short*, unsigned short*);
static StatLineFn  fnStatLine = NULL;
static StatValueFn fnStatValue = NULL;
static int (*fnCrimNum)() = NULL;
static unsigned short* (*fnCrimStr)() = NULL;
static InsNumFn fnInsNum = NULL;
static InsStrFn fnInsStr = NULL;
static unsigned short *g_pGxt1 = NULL, *g_pGxt2 = NULL;
static uint16_t* g_pStatBar = NULL;
static uint8_t*  g_pBriefs = NULL; static size_t g_briefStride = 0; static int g_briefCount = 0;
static int g_statCatOff = STATS_CAT;

static void ResolveInfoPages()
{
    SET_TO(fnStatLine,  aml->GetSym(g_hGame, "_ZN6CStats17ConstructStatLineEih"));
    SET_TO(fnStatValue, aml->GetSym(g_hGame, "_ZN6CStats12GetStatValueEt"));
    SET_TO(fnCrimNum,   aml->GetSym(g_hGame, "_ZN6CStats24FindCriminalRatingNumberEv"));
    SET_TO(fnCrimStr,   aml->GetSym(g_hGame, "_ZN6CStats24FindCriminalRatingStringEv"));
    SET_TO(fnInsNum,    aml->GetSym(g_hGame, "_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_"));
    SET_TO(fnInsStr,    aml->GetSym(g_hGame, "_ZN9CMessages20InsertStringInStringEPtS0_"));
    g_pGxt1    = (unsigned short*)aml->GetSym(g_hGame, "gGxtString");
    g_pGxt2    = (unsigned short*)aml->GetSym(g_hGame, "gGxtString2");
    g_pStatBar = (uint16_t*)aml->GetSym(g_hGame, "_ZN6CStats21m_ThisStatIsABarChartE");
    g_pBriefs  = (uint8_t*)aml->GetSym(g_hGame, "_ZN9CMessages14PreviousBriefsE");
    g_briefStride = 8 + PTR_SZ + 6 * 4 + PTR_SZ; g_briefCount = 20;            // 48 / 40 bytes, 20 entries (PC: MAX_PREVIOUS_BRIEFS)
    // the category offset, checked against the first instruction of StatsScreen::StatsCat (arm64 LDR W imm12 / Thumb LDR imm5)
    uintptr_t sc = aml->GetSym(g_hGame, "_ZN11StatsScreen8StatsCatEP12SelectScreeni");
    if(sc)
    {
#if defined(__aarch64__)
        uint32_t ins = 0;
        if(SafeCopy((void*)sc, &ins, 4) && (ins & 0xFFC003E0u) == 0xB9400000u) g_statCatOff = (int)(((ins >> 10) & 0xFFF) * 4);
#else
        uint16_t ins = 0;
        if(SafeCopy((void*)(sc & ~(uintptr_t)1), &ins, 2) && (ins & 0xF838) == 0x6800) g_statCatOff = (int)(((ins >> 6) & 0x1F) * 4);
#endif
    }
    LOGI("Stats / Brief pages: stat lines %p, briefs %p, category at +0x%X%s", (void*)fnStatLine, (void*)g_pBriefs, g_statCatOff, g_statCatOff != STATS_CAT ? " (differs from the known build)" : "");
}
static bool InfoPageReady(int style)
{
    if(!InGame()) return false;
    if(style == PS_STATS) return fnStatLine && g_pGxt1 && g_pGxt2;
    return g_pBriefs && fnInsNum && g_pGxt1;
}
static float InfoPanelL() { return 0.36f * L.W; }

struct StatLine { std::string name, value; float bar; };
static std::vector<StatLine> g_statLines; static std::string g_crimLine;
static int g_statCat = -1, g_statTick = 0; static void* g_statTop = NULL;
static void BuildStatLines(void* top)
{
    int cat = -1;
    if(!SafeCopy((char*)top + g_statCatOff, &cat, sizeof(cat)) || cat < 0 || cat > 15) { g_statLines.clear(); g_crimLine.clear(); return; }
    if(cat != g_statCat || top != g_statTop) { g_statCat = cat; g_statTop = top; g_infoScroll = 0; g_statTick = 0; }
    else if(g_statTick++ % 20) return;                                       // the values hardly change: rebuilt 3 times a second
    g_statLines.clear();
    int n = fnStatLine(99999, (unsigned char)cat); if(n < 0) n = 0; if(n > 300) n = 300;
    for(int i = 0; i < n; ++i)
    {
        g_pGxt1[0] = 0; g_pGxt2[0] = 0; if(g_pStatBar) *g_pStatBar = 0;
        fnStatLine(i, (unsigned char)cat);
        StatLine l; l.name = Upper(LocalizeText(SafeGxt(g_pGxt1, 200))); l.bar = -1.0f;
        if(l.name.empty()) continue;
        uint16_t bar = g_pStatBar ? *g_pStatBar : 0;
        if(bar && fnStatValue) { float v = fnStatValue(bar) / 1000.0f; l.bar = v < 0 ? 0 : (v > 1 ? 1 : v); }
        else l.value = Upper(LocalizeText(SafeGxt(g_pGxt2, 200)));
        g_statLines.push_back(l);
    }
    g_crimLine.clear();
    if(fnCrimNum && fnCrimStr)
    {
        char nb[32]; snprintf(nb, sizeof(nb), "%d", fnCrimNum());
        std::string r = Upper(LocalizeText(SafeGxt(fnCrimStr(), 120)));
        g_crimLine = Upper(Tr("CRIMINAL RATING")) + ": " + nb + (r.empty() ? "" : "  " + r);
    }
}

static void DrawStatsPage(void* top)
{
    const Theme& th = TH_BLUE;
    DrawBackdrop(TitleOf("STATS").c_str(), th, g_texBg[4] ? g_texBg[4] : g_texBack, BD_SMALL);
    BuildStatLines(top);
    const bool rtl = IsRTL();
    float sc = L.pItemScale, cap = g_bank.capH * sc;
    // categories (left column)
    float top0 = PageWinTop(), bottom = PageWinBottom();
    for(size_t i = 0; i < g_pageRows.size(); ++i)
    {
        float cy = PageRowCY((int)i);
        if(cy < top0 || cy > bottom) continue;
        bool sel = ((int)i == g_sel), cur = (g_pageRows[i].kind == 0 && g_pageRows[i].data == g_statCat);
        std::string lt = Fit(g_bank, g_pageRows[i].label, sc, L.track, InfoPanelL() - L.sLabelX - 0.03f * L.W);
        float lw = g_bank.Width(lt, sc, L.track), lx = rtl ? L.W - L.sLabelX - lw : L.sLabelX;
        DrawText(g_bank, lt, lx, cy + cap * 0.5f, sc, L.track, (sel || cur) ? th.sel : th.dim);
        if(sel) DrawCursor(lx, lw, cy);
    }
    // stat lines (right panel): name left, value right, PC style
    float ls = sc * 0.86f, lcap = g_bank.capH * ls, step = 0.047f * L.H * g_cfgScale;
    float pl = InfoPanelL(), pr = 0.94f * L.W, ptop = L.pListTop, pbot = 0.80f * L.H;
    float nameMax = (pr - pl) * 0.62f, valMax = (pr - pl) * 0.34f;
    FillRect(rtl ? L.W - pr - 0.015f * L.W : pl - 0.015f * L.W, ptop - 0.015f * L.H, rtl ? L.W - pl + 0.015f * L.W : pr + 0.015f * L.W, pbot + 0.015f * L.H, Col{ 0, 0, 0, 120 });
    g_infoMax = std::max(0.0f, step * (float)g_statLines.size() - (pbot - ptop));
    g_infoScroll = std::min(std::max(g_infoScroll, 0.0f), g_infoMax);
    if(g_statLines.empty())
        DrawText(g_bank, Tr("NOTHING TO SHOW HERE"), rtl ? L.W - pr : pl, ptop + step * 0.5f + lcap * 0.5f, ls, L.track, th.dim);
    for(size_t i = 0; i < g_statLines.size(); ++i)
    {
        float cy = ptop + step * ((float)i + 0.5f) - g_infoScroll;
        if(cy - step * 0.5f < ptop - 1 || cy + step * 0.5f > pbot + 1) continue;
        const StatLine& l = g_statLines[i];
        std::string nt = Fit(g_bank, l.name, ls, L.track, nameMax);
        float nw = g_bank.Width(nt, ls, L.track);
        DrawText(g_bank, nt, rtl ? L.W - pl - nw : pl, cy + lcap * 0.5f, ls, L.track, th.dim);
        if(l.bar >= 0)
        {
            float bw = std::min(L.pBarW, valMax), bh = 0.018f * L.H, bx = rtl ? L.W - pr : pr - bw;
            FillRect(bx, cy - bh * 0.5f, bx + bw, cy + bh * 0.5f, Col{ 44, 50, 58, 255 });
            float fw = bw * l.bar;
            if(rtl) FillRect(bx + bw - fw, cy - bh * 0.5f, bx + bw, cy + bh * 0.5f, th.sel);
            else    FillRect(bx, cy - bh * 0.5f, bx + fw, cy + bh * 0.5f, th.sel);
        }
        else if(!l.value.empty())
        {
            std::string vt = Fit(g_bank, l.value, ls, L.track, valMax);
            float vw = g_bank.Width(vt, ls, L.track);
            DrawText(g_bank, vt, rtl ? L.W - pr : pr - vw, cy + lcap * 0.5f, ls, L.track, th.sel);
        }
    }
    { float keep = g_scroll; g_scroll = g_infoScroll; DrawScrollBar(ptop, pbot, g_infoMax, th.sel, Col{ 30, 34, 40, 255 }); g_scroll = keep; }
    if(!g_crimLine.empty())
    {
        std::string ct = Fit(g_bank, g_crimLine, ls, L.track, pr - pl);
        float cw = g_bank.Width(ct, ls, L.track);
        DrawText(g_bank, ct, rtl ? L.W - pl - cw : pl, 0.85f * L.H + lcap * 0.5f, ls, L.track, th.title);
    }
    DrawBackButton(th);
    DrawToast(th);
}

/* Brief: the last 20 mission / help messages, oldest at the top, newest at the bottom (opens at the newest) */
static std::vector<std::vector<std::string> > g_briefMsgs; static int g_briefTick = 0; static float g_briefW = 0;
static void BuildBriefs(float scale, float maxW)
{
    if(g_infoInit && g_briefTick++ % 30 && fabsf(maxW - g_briefW) < 1.0f) return;
    g_briefW = maxW;
    g_briefMsgs.clear();
    static unsigned short buf[1200];
    for(int i = g_briefCount - 1; i >= 0; --i)                               // oldest first
    {
        uint8_t* e = g_pBriefs + (size_t)i * g_briefStride;
        unsigned short* text = NULL; int num[6] = { -1, -1, -1, -1, -1, -1 }; unsigned short* str = NULL;
        if(!SafeCopy(e + 8, &text, sizeof(text)) || !text) continue;
        SafeCopy(e + 8 + PTR_SZ, num, sizeof(num));
        SafeCopy(e + 8 + PTR_SZ + 24, &str, sizeof(str));
        unsigned short probe = 0; if(!SafeCopy(text, &probe, sizeof(probe))) continue;
        buf[0] = 0;
        fnInsNum(text, num[0], num[1], num[2], num[3], num[4], num[5], buf);
        if(str && fnInsStr) fnInsStr(buf, str);
        buf[sizeof(buf) / sizeof(buf[0]) - 1] = 0;
        std::string t = Upper(LocalizeText(SafeGxt(buf, 1000)));
        if(t.empty()) continue;
        g_briefMsgs.push_back(WrapText(t, scale, maxW));
    }
}
static void DrawBriefPage()
{
    const Theme& th = TH_BLUE;
    DrawBackdrop(TitleOf("BRIEF").c_str(), th, g_texBg[2] ? g_texBg[2] : g_texBack, BD_SMALL);
    const bool rtl = IsRTL();
    float sc = L.pItemScale * 0.86f, cap = g_bank.capH * sc, lh = 0.043f * L.H * g_cfgScale, gap = 0.030f * L.H;
    float pl = 0.075f * L.W, pr = 0.92f * L.W, ptop = L.pListTop, pbot = 0.84f * L.H;
    BuildBriefs(sc, pr - pl);
    float total = 0; for(size_t i = 0; i < g_briefMsgs.size(); ++i) total += lh * (float)g_briefMsgs[i].size() + gap;
    g_infoMax = std::max(0.0f, total - (pbot - ptop));
    if(!g_infoInit) { g_infoInit = true; g_infoScroll = g_infoMax; }         // open at the newest message (bottom), like the PC Brief
    g_infoScroll = std::min(std::max(g_infoScroll, 0.0f), g_infoMax);
    if(g_briefMsgs.empty())
        DrawText(g_bank, Tr("NOTHING TO SHOW HERE"), pl, ptop + lh * 0.5f + cap * 0.5f, sc, L.track, th.dim);
    float y = ptop - g_infoScroll;
    for(size_t i = 0; i < g_briefMsgs.size(); ++i)
    {
        bool newest = (i + 1 == g_briefMsgs.size());
        for(size_t k = 0; k < g_briefMsgs[i].size(); ++k)
        {
            float cy = y + lh * 0.5f; y += lh;
            if(cy - lh * 0.5f < ptop - 1 || cy + lh * 0.5f > pbot + 1) continue;
            const std::string& ln = g_briefMsgs[i][k];
            float w = g_bank.Width(ln, sc, L.track);
            DrawText(g_bank, ln, rtl ? L.W - pl - w : pl, cy + cap * 0.5f, sc, L.track, newest ? th.sel : th.dim);
        }
        y += gap;
    }
    { float keep = g_scroll; g_scroll = g_infoScroll; DrawScrollBar(ptop, pbot, g_infoMax, th.sel, Col{ 30, 34, 40, 255 }); g_scroll = keep; }
    DrawBackButton(th);
    DrawToast(th);
}

/* ------------------------------------------------------------------------------------------ */
/*  Loading screen                                                                              */
/* ------------------------------------------------------------------------------------------ */
/* Threads (1.3.1: checked in the 2.10 arm64 game: every loading screen frame is drawn on the game thread, see LsBegin; the
   notes below are from 1.2.1 and still hold for creating RenderWare objects inside the game's camera update): RenderWare objects must therefore never be created or destroyed from the
   RenderSplash hook: that raced the main thread's texture loading and froze the game at the end of a short loading screen
   (New Game / Load). All pictures are loaded on the MAIN thread in the Init hook, before the loading thread starts, and the
   render hook only draws what is ready. */
static float*   g_pLsPercent = NULL;
static uint8_t* g_pLsLegal = NULL;
static bool     g_lsHook = false, g_lsBarHook = false, g_lsInitHook = false, g_lsLogged = false;
static std::atomic<int64_t> g_lsLastMs(-100000);
static int64_t  g_lsStartMs = 0, g_lsSwitchMs = 0;
static std::vector<int> g_lsAvail;                         // mobilesc numbers whose file exists
static bool     g_lsScanned = false;
static int      g_lsSeq = 0;                               // position in g_lsAvail of the next picture to load (sequential order across loading screens)
static const int LS_MAXSET = 8;
static void*    g_lsSet[LS_MAXSET];                        // pictures of the current loading screen (main thread fills them, loading thread draws them)
static std::atomic<int> g_lsSetN(0);
static int      g_lsShown = 0;                             // index into g_lsSet (loading thread only)

static void ScanSplashes()
{
    g_lsScanned = true; g_lsAvail.clear();
    int a = std::min(g_cfgSplashFirst, g_cfgSplashLast), b = std::max(g_cfgSplashFirst, g_cfgSplashLast);
    for(int i = a; i <= b; ++i) { char p[64]; snprintf(p, sizeof(p), "pc/lds/mobilesc%d.png", i); if(FileExists(g_dirPC + p)) g_lsAvail.push_back(i); }
    LOGI("Loading screen: %d splash pictures found in %spc/lds/ (mobilesc%d..mobilesc%d)", (int)g_lsAvail.size(), g_dirPC.c_str(), a, b);
}
static void* LoadSplash(int n) { char p[64]; snprintf(p, sizeof(p), "pc/lds/mobilesc%d.png", n); return LoadPNG(p); }
static int PickNext(int cur)
{
    int n = (int)g_lsAvail.size(); if(n == 0) return -1; if(n == 1) return 0;
    if(g_cfgSplashRandom) { int r; do { r = rand() % n; } while(r == cur); return r; }
    return (cur + 1) % n;
}
static void FreeSplashSet()                                 // main thread, loading thread not running
{
    int n = g_lsSetN.exchange(0);
    for(int i = 0; i < n; ++i) { if(g_lsSet[i] && fnTexDestroy) fnTexDestroy(g_lsSet[i]); g_lsSet[i] = NULL; }
}
static void PrepareSplashSet()                              // main thread, before the loading thread starts
{
    FreeSplashSet();
    if(!g_lsScanned) ScanSplashes();
    int want = std::min(std::min(g_cfgSplashPreload, LS_MAXSET), (int)g_lsAvail.size()), n = 0, guard = 0;
    if(g_cfgSplashRandom && !g_lsAvail.empty()) g_lsSeq = rand() % (int)g_lsAvail.size();
    while(n < want && guard++ < 64 && !g_lsAvail.empty())
    {
        g_lsSeq %= (int)g_lsAvail.size();
        int num = g_lsAvail[g_lsSeq];
        void* t = LoadSplash(num);
        if(!t) { g_lsAvail.erase(g_lsAvail.begin() + g_lsSeq); continue; }   // unreadable file: never tried again
        g_lsSet[n++] = t;
        g_lsSeq = g_cfgSplashRandom ? PickNext(g_lsSeq) : g_lsSeq + 1;
    }
    g_lsShown = 0;
    g_lsSetN.store(n);
}

/* where the picture goes on screen; the bar is placed in picture coordinates, so it always sits under the logo */
struct PicRect { float x0, y0, x1, y1, u0, v0, u1, v1; };
static PicRect SplashRect(void* tex)
{
    int tw = 1024, th = 512; RasterSize(TexRaster(tex), tw, th);
    float sa = (float)tw / (float)th, da = L.W / L.H;
    PicRect r = { 0, 0, L.W, L.H, 0, 0, 1, 1 };
    if(g_cfgSplashFit == 0)                                 // Fill: cover the screen, crop the rest
    {
        if(da > sa) { float h = L.W / sa; r.y0 = (L.H - h) * 0.5f; r.y1 = r.y0 + h; }
        else        { float w = L.H * sa; r.x0 = (L.W - w) * 0.5f; r.x1 = r.x0 + w; }
    }
    else
    {
        float k = (g_cfgSplashFit == 2) ? 0.889f : 1.0f;    // PC: the picture framed in black, as the PC game shows it
        float h = L.H * k, w = h * sa;
        if(w > L.W * k) { w = L.W * k; h = w / sa; }
        r.x0 = (L.W - w) * 0.5f; r.y0 = (L.H - h) * 0.5f; r.x1 = r.x0 + w; r.y1 = r.y0 + h;
    }
    return r;
}
static void DrawSplash(void* tex, const PicRect& r, uint8_t a)
{
    // (Fill) the parts outside the screen are cut by the UV range, so nothing is drawn off screen
    float u0 = 0, v0 = 0, u1 = 1, v1 = 1, x0 = r.x0, y0 = r.y0, x1 = r.x1, y1 = r.y1;
    if(x0 < 0) { u0 = -x0 / (r.x1 - r.x0); u1 = 1 - u0; x0 = 0; x1 = L.W; }
    if(y0 < 0) { v0 = -y0 / (r.y1 - r.y0); v1 = 1 - v0; y0 = 0; y1 = L.H; }
    DrawTex(tex, x0, y0, x1, y1, u0, v0, u1, v1, Col{ 255, 255, 255, a });
}
/* 1.3.4: the PC logo. The mobilesc pictures had the logo baked in at 57% of the picture height, so on a phone it came out
   at ~63% of the screen and the bar ran over "San Andreas". The pictures now come without it and the logo is a separate
   layer (pc/lds/pclogo.png, 512x512, the logo at 24..341 x 24..315 with its soft shadow around it), drawn as on the PC
   (ymzwv4wpd8p81.jpg): the logo bottom left at ~34% of the screen height and the bar right under it, as wide as the logo. */
static void* g_lsLogo = NULL; static bool g_lsLogoTried = false;
struct LogoBox { float gx0, gy0, gx1, gy1; bool ok; };     // the logo letters on screen (without the shadow)
static const float LOGO_TEX = 512.0f, LOGO_GX0 = 24, LOGO_GY0 = 24, LOGO_GX1 = 341, LOGO_GY1 = 315;
static LogoBox LogoPlace()
{
    LogoBox b = { 0, 0, 0, 0, false };
    if(!g_lsLogo || g_cfgLogoHeight <= 0.01f) return b;
    float gh = L.H * g_cfgLogoHeight, k = gh / (LOGO_GY1 - LOGO_GY0), gw = (LOGO_GX1 - LOGO_GX0) * k;
    b.gx0 = std::max(L.W * 0.075f, L.H * 0.12f);                         // PC: 8.7% of a 4:3 frame from the left
    b.gy1 = L.H * 0.886f;                                                 // PC: the logo ends at 88.6% of the height
    b.gy0 = b.gy1 - gh; b.gx1 = b.gx0 + gw; b.ok = true;
    return b;
}
static void DrawLogo(const LogoBox& b, uint8_t a)
{
    if(!b.ok) return;
    float k = (b.gy1 - b.gy0) / (LOGO_GY1 - LOGO_GY0);
    float x0 = b.gx0 - LOGO_GX0 * k, y0 = b.gy0 - LOGO_GY0 * k, x1 = x0 + LOGO_TEX * k, y1 = y0 + LOGO_TEX * k;
    DrawTex(g_lsLogo, x0, y0, x1, y1, 0, 0, 1, 1, Col{ 255, 255, 255, a });
}
static float LoadPercent()
{
    float p = 0; if(g_pLsPercent) SafeCopy(g_pLsPercent, &p, sizeof(p));
    return p != p ? 0.0f : std::min(100.0f, std::max(0.0f, p));
}
/* 1.2.3: the loading bar of the reference picture (maxresdefault (4).jpg) in the look of the ARM ProgressTex bar
   (ARM/LoadingBar/ProgressTex.png): a white bar with a black outline right under the big "San Andreas" title at the
   left, grey where it is not filled yet. Measured on the reference (1280x720): x 7.8%..36%, y 91.3%..93.2%. */
static void DrawProgressBar(const PicRect& r, uint8_t a)
{
    float frac = LoadPercent() / 100.0f;
    float x0 = L.W * 0.078f, x1 = L.W * 0.36f;
    float y0 = L.H * 0.913f, y1 = y0 + std::max(7.0f, L.H * 0.019f);
    (void)r;
    LogoBox lb = LogoPlace();
    if(lb.ok)                                                // 1.3.4: PC: under the logo, as wide as the logo, a thin bar
    {
        x0 = lb.gx0 + (lb.gx1 - lb.gx0) * 0.005f; x1 = lb.gx1 - (lb.gx1 - lb.gx0) * 0.005f;
        y0 = lb.gy1 + L.H * 0.030f; y1 = y0 + std::max(6.0f, L.H * 0.014f);
        if(y1 > L.H - 4) { y1 = L.H - 4; y0 = y1 - std::max(6.0f, L.H * 0.014f); }
    }
    float b = std::max(1.5f, (y1 - y0) / 6.0f);
    FillRect(x0 - b, y0 - b, x1 + b, y1 + b, Col{ 0, 0, 0, a });
    float fx = x0 + (x1 - x0) * frac;
    FillRect(x0, y0, x1, y1, Col{ 100, 100, 100, (uint8_t)(a * 0.85f) });
    if(fx > x0) FillRect(x0, y0, fx, y1, Col{ 255, 255, 255, a });
}
/* 1.2.3: the Rust (Facepunch) loading screen touches: the picture darker towards the edges and the bottom, a red (!)
   with a red caps heading and a small grey tip at the bottom left, the loading step in light grey caps bottom right */
static void FillGrad(float x0, float y0, float x1, float y1, uint8_t aStart, uint8_t aEnd, bool vertical)
{
    const int n = 24;
    for(int i = 0; i < n; ++i)
    {
        float t0 = (float)i / n, t1 = (float)(i + 1) / n; uint8_t al = (uint8_t)(aStart + (aEnd - aStart) * (t0 + t1) * 0.5f);
        if(vertical) FillRect(x0, y0 + (y1 - y0) * t0, x1, y0 + (y1 - y0) * t1, Col{ 0, 0, 0, al });
        else         FillRect(x0 + (x1 - x0) * t0, y0, x0 + (x1 - x0) * t1, y1, Col{ 0, 0, 0, al });
    }
}
static void DrawVignette(uint8_t a)
{
    const float k = a / 255.0f;
    FillGrad(0, 0, L.W * 0.16f, L.H, (uint8_t)(150 * k), 0, false);
    FillGrad(L.W * 0.84f, 0, L.W, L.H, 0, (uint8_t)(150 * k), false);
    FillGrad(0, 0, L.W, L.H * 0.14f, (uint8_t)(120 * k), 0, true);
    FillGrad(0, L.H * 0.70f, L.W, L.H, 0, (uint8_t)(190 * k), true);
}
static void FillDisc(float cx, float cy, float r, Col c)
{
    const int n = std::max(8, (int)(r * 1.2f));
    for(int i = 0; i < n; ++i)
    {
        float y0 = -r + 2 * r * i / n, y1 = -r + 2 * r * (i + 1) / n, ym = (y0 + y1) * 0.5f, hw = sqrtf(std::max(0.0f, r * r - ym * ym));
        FillRect(cx - hw, cy + y0, cx + hw, cy + y1, c);
    }
}
static const char* const kLsTips[] = {
    "SAVE OFTEN: THE SAFE HOUSES KEEP YOUR PROGRESS",
    "PAY 'N' SPRAY REPAIRS YOUR CAR AND LOSES THE COPS",
    "EAT AND WORK OUT TO KEEP CJ IN SHAPE",
    "GANG TERRITORIES CAN BE TAKEN BACK IN WARS",
    "MULTIPLAYER: INSTALL LIBMP IN MODS AND TAP MULTIPLAYER",
};
static void DrawLoadText(uint8_t a)
{
    if(!g_cfgLoadText || !g_resOK || !g_bank.tex) return;
    const float m = L.W * 0.034f, sc = L.H / 1080.0f, capH = g_bank.capH;
    const float hs = 30.0f * sc / capH, ts = 22.0f * sc / capH, ss = 28.0f * sc / capH;   // cap heights in px at 1080p
    const int nt = (int)(sizeof(kLsTips) / sizeof(kLsTips[0]));
    const char* tip = kLsTips[(NowMs() / 6000) % nt];
    const float baseT = L.H - m * 0.9f, baseH = baseT - 22.0f * sc - 18.0f * sc;
    const Col red = Col{ 205, 65, 43, a };
    const float r = 19.0f * sc, icx = m * 0.25f + L.W * 0.0f + m + r, icy = baseH - 15.0f * sc;
    float lx = icx - r;
    if(L.W * 0.36f < lx) lx = m;    // (never happens: the tip sits right of the bar's left edge)
    // above the bar on the left would cover the title: the tip goes to the bottom right column instead when the bar is on
    if(g_cfgProgressBar)
    {   // the bar is bottom left (reference), so the Rust tip block moves to the right, above the loading step
        const std::string head = "GAMEPLAY TIP";
        float wH = g_bank.Width(head, hs, 0), wT = g_bank.Width(tip, ts, 0);
        float right = L.W - m, by = L.H - m * 0.9f - 28.0f * sc - 26.0f * sc;
        DrawText(g_bank, tip, right - wT, by, ts, 0, Col{ 175, 175, 175, a });
        float hy = by - 22.0f * sc - 16.0f * sc, hx = right - wH;
        DrawText(g_bank, head, hx, hy, hs, 0, red);
        FillDisc(hx - r - 10.0f * sc, hy - 15.0f * sc, r, red);
        FillRect(hx - r - 10.0f * sc - 2.2f * sc, hy - 15.0f * sc - r * 0.6f, hx - r - 10.0f * sc + 2.2f * sc, hy - 15.0f * sc + r * 0.18f, Col{ 255, 255, 255, a });
        FillDisc(hx - r - 10.0f * sc, hy - 15.0f * sc + r * 0.45f, r * 0.16f, Col{ 255, 255, 255, a });
    }
    else
    {
        FillDisc(icx, icy, r, red);
        FillRect(icx - 2.2f * sc, icy - r * 0.6f, icx + 2.2f * sc, icy + r * 0.18f, Col{ 255, 255, 255, a });
        FillDisc(icx, icy + r * 0.45f, r * 0.16f, Col{ 255, 255, 255, a });
        DrawText(g_bank, "GAMEPLAY TIP", icx + r + 12.0f * sc, baseH, hs, 0, red);
        DrawText(g_bank, tip, lx, baseT, ts, 0, Col{ 175, 175, 175, a });
    }
    char st[48]; int pc = (int)(LoadPercent() + 0.5f);
    if(MpLoading()) snprintf(st, sizeof(st), "%s  %d%%", pc >= 100 ? "READY" : pc >= 60 ? "CONNECTING TO MULTIPLAYER" : "LOADING WORLD", pc);   // 1.2.6: MULTIPLAYER
    else snprintf(st, sizeof(st), "%s  %d%%", pc >= 100 ? "STARTING GAME" : pc >= 60 ? "LOADING WORLD" : pc >= 25 ? "LOADING MODELS" : "LOADING MANIFEST ASSETS", pc);
    float w = g_bank.Width(st, ss, 0);
    DrawText(g_bank, st, L.W - m - w, L.H - m * 0.9f, ss, 0, Col{ 215, 215, 215, a });
}

/* ---- loading music (ldsc.mp3 through an OpenSL URI/FD player; stopped by a watcher when the loading screen is gone) ---- */
static SLObjectItf g_musObj = NULL; static SLPlayItf g_musPlay = NULL; static int g_musFd = -1;
static std::atomic<bool> g_musOn(false);
static void MusicStop()
{
    if(!g_musOn.exchange(false)) return;
    if(g_musPlay) (*g_musPlay)->SetPlayState(g_musPlay, SL_PLAYSTATE_STOPPED);
    if(g_musObj) (*g_musObj)->Destroy(g_musObj);
    g_musObj = NULL; g_musPlay = NULL;
    if(g_musFd >= 0) close(g_musFd);
    g_musFd = -1;
}
static void* MusicWatch(void*)
{
    while(g_musOn) { usleep(100000); if(NowMs() - g_lsLastMs.load() > 1500 && NowMs() - g_lsStartMs > 3000) { MusicStop(); LOGI("Loading music stopped"); } }
    return NULL;
}
static void MusicStart()
{
    if(!g_cfgLoadMusic || g_musOn || !SndInit()) return;
    std::string p = g_dirPC + "ldsc.mp3";
    int fd = open(p.c_str(), O_RDONLY); if(fd < 0) return;
    off_t len = lseek(fd, 0, SEEK_END); lseek(fd, 0, SEEK_SET);
    SLDataLocator_AndroidFD loc = { SL_DATALOCATOR_ANDROIDFD, fd, 0, (SLAint64)len };
    SLDataFormat_MIME mime = { SL_DATAFORMAT_MIME, NULL, SL_CONTAINERTYPE_UNSPECIFIED };
    SLDataSource src = { &loc, &mime };
    SLDataLocator_OutputMix locOut = { SL_DATALOCATOR_OUTPUTMIX, g_slMixObj };
    SLDataSink snk = { &locOut, NULL };
    if((*g_slEngine)->CreateAudioPlayer(g_slEngine, &g_musObj, &src, &snk, 0, NULL, NULL) != SL_RESULT_SUCCESS ||
       (*g_musObj)->Realize(g_musObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS ||
       (*g_musObj)->GetInterface(g_musObj, SL_IID_PLAY, &g_musPlay) != SL_RESULT_SUCCESS)
    { if(g_musObj) (*g_musObj)->Destroy(g_musObj); g_musObj = NULL; g_musPlay = NULL; close(fd); LOGE("Loading music: %s not playable", p.c_str()); return; }
    g_musFd = fd;
    (*g_musPlay)->SetPlayState(g_musPlay, SL_PLAYSTATE_PLAYING);
    g_musOn = true;
    pthread_t th; if(pthread_create(&th, NULL, MusicWatch, NULL) == 0) pthread_detach(th); else MusicStop();
    LOGI("Loading music started (%s)", p.c_str());
}

static bool LegalScreen() { uint8_t b = 0; if(g_pLsLegal) SafeCopy(g_pLsLegal, &b, 1); return b != 0; }

/* 1.3.1: CLoadingScreen::Init is never called by the 2.10 arm64 game (no PLT slot, no caller: inlined away), RenderSplash loads
   the stock splashes by itself, a loading screen starts in CLoadingScreen::DoPCScreenChange and every frame goes through
   CLoadingScreen::DisplayPCScreen on the game thread (binary-based, 2.10 arm64 libGTASA.so).
   1.3.2: pictures are never read while the game loads. 1.3.1 read them in DisplayPCScreen, in the middle of CFileLoader's
   level loading, through the game's own RenderWare file layer (RtPNGImageRead -> OS_File); a crash log (32 bit) shows the game's
   next CFileMgr::ReadLine of data\maps\custom.ipl on a NULL file right after. Now the next loading screen's pictures are loaded
   AHEAD, one per frame, while a menu is open (MobileMenu::Update: title / pause menu, game thread, no level loading), so RESUME /
   LOAD GAME / NEW GAME show the PC screen at once instead of black + a late fade. Only a loading screen that starts with nothing
   ready (game start) loads them in DoPCScreenChange / Init, i.e. before the game opens its files. */
static std::atomic<int64_t> g_lsPrepMs(-100000);
static std::atomic<int>     g_gameTid(0);
static bool g_lsReady = false;                               // the set is fresh (not shown by a loading screen yet)
static int  g_lsWant = 0;                                    // pictures this set should get
static bool g_lsBeginHook = false, g_lsDispHook = false, g_lsChangeHook = false;
static void NoteGameThread() { if(!g_gameTid.load()) { g_gameTid.store((int)gettid()); LOGI("game thread: tid %d", (int)gettid()); } }
static bool OnGameThread()   { int t = g_gameTid.load(); return t == 0 || t == (int)gettid(); }
static bool LsInUse()        { return NowMs() - g_lsLastMs.load() <= 1500; }   // a loading screen drew in the last 1.5 s

/* game thread, never inside a loading screen: one picture per call (all = finish the set now) */
static void LsFill(bool all)
{
    if(!g_cfgLoadScreen || !OnGameThread() || LsInUse()) return;
    if(!g_lsScanned) ScanSplashes();
    if(g_lsAvail.empty()) return;                            // no mobilesc*.png at all: the stock screen stays
    if(!g_lsLogoTried && g_cfgLogoHeight > 0.01f)            // 1.3.4: the separate PC logo, read once and kept
    {
        g_lsLogoTried = true;
        if(FileExists(g_dirPC + "pc/lds/pclogo.png")) g_lsLogo = LoadPNG("pc/lds/pclogo.png");
        LOGI("PC loading screen logo: %s", g_lsLogo ? "pc/lds/pclogo.png" : "none (the pictures keep their own logo)");
        if(!all) return;                                     // one picture per frame
    }
    if(!g_lsReady)                                           // the set was shown (or never made): start a new one
    {
        FreeSplashSet();
        g_lsReady = true; g_lsShown = 0;
        g_lsWant = std::min(std::min(g_cfgSplashPreload, LS_MAXSET), (int)g_lsAvail.size());
        if(g_cfgSplashRandom) g_lsSeq = rand() % (int)g_lsAvail.size();
    }
    int64_t t0 = NowMs(); int guard = 0;
    while(g_lsSetN.load() < g_lsWant && guard++ < 64 && !g_lsAvail.empty())
    {
        g_lsSeq %= (int)g_lsAvail.size();
        void* t = LoadSplash(g_lsAvail[g_lsSeq]);
        if(!t) { g_lsAvail.erase(g_lsAvail.begin() + g_lsSeq); g_lsWant = std::min(g_lsWant, (int)g_lsAvail.size()); continue; }   // unreadable: never tried again
        int n = g_lsSetN.load(); g_lsSet[n] = t; g_lsSetN.store(n + 1);
        g_lsSeq = g_cfgSplashRandom ? PickNext(g_lsSeq) : g_lsSeq + 1;
        if(!all) break;
    }
    if(all || g_lsSetN.load() >= g_lsWant)
        if(!g_lsLogged) { g_lsLogged = true; LOGI("PC loading screen: %d picture(s) ready ahead (%s order, %.1f s each, last step %d ms)", g_lsSetN.load(), g_cfgSplashRandom ? "random" : "sequential", g_cfgSplashSec, (int)(NowMs() - t0)); }
}
/* MobileMenu::Update hook (main.cpp): a menu is open, nothing is loading */
static void LsMenuIdle()
{
    if(!g_cfgLoadScreen || !g_lsHook || LsInUse()) return;
    if(g_lsReady && g_lsSetN.load() >= g_lsWant) return;
    LsFill(false);
}
/* a loading screen starts (before the game opens its files) */
static void LsBegin(const char* from)
{
    if(!g_cfgLoadScreen || !OnGameThread()) return;
    int64_t now = NowMs();
    if(now - g_lsPrepMs.load() < 1500 || LsInUse()) return;          // the same loading screen
    g_lsPrepMs.store(now);
    if(!g_lsReady || g_lsSetN.load() < g_lsWant || g_lsSetN.load() == 0) LsFill(true);   // nothing (or not all) ready ahead: finish now
    g_lsReady = false;                                                // this set is shown now; the menu prepares the next one
    g_lsStartMs = 0;
    MpApi();                                                          // 1.2.6: MP looked up before the loading screen draws
    LOGI("PC loading screen: started by %s, %d picture(s)", from, g_lsSetN.load());
    MusicStart();
}

/* main thread: the loading screen is about to start (builds that still call Init) */
DECL_HOOKv(LS_Init, bool legal, bool dontReload)
{
    NoteGameThread();
    CapHold(3000);
    LsBegin(legal ? "CLoadingScreen::Init (legal)" : "CLoadingScreen::Init");
    LS_Init(legal, dontReload);
}
DECL_HOOKv(LS_DoPCScreenChange, unsigned int a, unsigned int b)
{
    NoteGameThread();
    CapHold(3000);
    LsBegin("CLoadingScreen::DoPCScreenChange");
    LS_DoPCScreenChange(a, b);
}
DECL_HOOKv(LS_DisplayPCScreen, void)
{
    CapHold(3000);                                                    // 1.4.1: Transparent menu: no game copy over / after a load
    // 1.3.2: no file is read here (the game may be in the middle of loading the level): a set made ahead is only marked as shown
    if(g_lsReady && g_lsSetN.load() > 0 && !LsInUse()) { g_lsReady = false; g_lsStartMs = 0; }
    LS_DisplayPCScreen();
}

/* loading thread: draw only (no RenderWare object is created or destroyed here) */
static void DrawPcScreen(int n);
DECL_HOOKv(LS_RenderSplash, void)
{
    int n = g_lsSetN.load();
    if(!g_cfgLoadScreen || n <= 0) { LS_RenderSplash(); return; }   // nothing prepared: the stock picture (and the stock bar)
    if(LegalScreen()) { g_lsStartMs = 0; g_lsLastMs.store(NowMs()); LS_RenderSplash(); return; }  // the legal text first; ours fades in right after it
    DrawPcScreen(n);
}
static void DrawPcScreen(int n)
{
    int64_t now = NowMs();
    if(g_lsStartMs == 0 || now - g_lsLastMs.load() > 1500) { g_lsStartMs = now; g_lsSwitchMs = now; g_lsShown = 0; }
    g_lsLastMs.store(now);
    ComputeLayout(); SetStates();
    const float fadeMs = 600.0f, holdMs = g_cfgSplashSec * 1000.0f;
    float t = (float)(now - g_lsSwitchMs);
    if(n > 1 && t >= holdMs) { g_lsShown = (g_lsShown + 1) % n; g_lsSwitchMs = now; t = 0; }
    void* cur = g_lsSet[g_lsShown % n];
    void* nxt = n > 1 ? g_lsSet[(g_lsShown + 1) % n] : NULL;
    FillRect(0, 0, L.W, L.H, COL_BLACK);
    uint8_t ai = 255;                                       // 1.3.2: the picture is there at once (no fade in from black)
    PicRect r = SplashRect(cur);
    DrawSplash(cur, r, ai);
    if(nxt && t > holdMs - fadeMs)
    {
        float k = std::min(1.0f, (t - (holdMs - fadeMs)) / fadeMs);
        DrawSplash(nxt, SplashRect(nxt), (uint8_t)(255.0f * k));
    }
    // 1.3.4: no vignette (darker edges) any more: the picture is shown as it is
    DrawLogo(LogoPlace(), ai);
    if(g_cfgProgressBar) DrawProgressBar(r, ai);
    // 1.3.2: no tip / loading step / percent text (removed on request)
    fnRenderState(RS_ZTEST, (void*)1);
    fnRenderState(RS_ZWRITE, (void*)1);
}
/* 1.2.6: "PCMenuLoading" (AML interface) so the MP mod does not cover our loading screen with its own panel when
   MULTIPLAYER loads the game. struct { int version; int (*Active)(); }  Active = our pictures are prepared and drawn. */
struct PCMenuLoadingApi { int version; int (*Active)(); };
static int LsApiActive() { return (g_cfgLoadScreen && g_lsHook && g_lsSetN.load() > 0) ? 1 : 0; }
static PCMenuLoadingApi g_lsApi = { 1, LsApiActive };

DECL_HOOKv(LS_RenderLoadingBar, void)
{
    int n = g_lsSetN.load();
    if(g_cfgLoadScreen && g_cfgProgressBar && !LegalScreen() && n > 0)
    {   // 1.2.8: drawn once more here (the last draw before the frame ends), so a loading screen mod that draws its own
        // picture / text after our splash hook cannot cover the PC loading screen
        DrawPcScreen(n);
        return;                                             // our bar is drawn with the splash
    }
    LS_RenderLoadingBar();
}

/* ------------------------------------------------------------------------------------------ */
/*  Install (from OnModLoad, after the core hooks)                                              */
/* ------------------------------------------------------------------------------------------ */
/* ------------------------------------------------------------------------------------------ */
/*  1.3.3: missing data files. CFileLoader::LoadLevel opens every IDE / IPL that gta.dat lists and
    never checks CFileMgr::OpenFile: a line such as "IPL DATA\MAPS\custom.ipl" whose file is not
    there gives handle 0, and CFileMgr::ReadLine(0) -> OS_FileGetPosition(NULL) is a SIGSEGV at 0x4
    while the game loads (crash logs of 1.3.2 with a 71 mod pack). A failed open is now logged and
    read as an empty file: LoadLine(0) gives no line and CloseFile(0) does nothing.               */
#ifdef __aarch64__
typedef unsigned long long FH_T;
#else
typedef unsigned int FH_T;
#endif
static int g_missingFiles = 0;
DECL_HOOK(FH_T, FG_OpenFile, const char* name, const char* mode)
{
    FH_T h = FG_OpenFile(name, mode);
    if(!h && name && g_missingFiles < 64) { ++g_missingFiles; LOGI("data file missing: \"%s\" (mode %s) - read as an empty file instead of crashing", name, mode ? mode : "?"); }
    return h;
}
DECL_HOOK(char*, FG_LoadLine, FH_T h)
{
    if(!h) return NULL;
    return FG_LoadLine(h);
}
DECL_HOOK(int, FG_CloseFile, FH_T h)
{
    if(!h) return 0;
    return FG_CloseFile(h);
}
static void InstallFileGuards()
{
    if(!g_cfgFileGuard) { LOGI("FileGuard=0: missing gta.dat files are not guarded"); return; }
    bool a = HookLoading("CFileLoader::LoadLine (missing file guard)", BYBIT("_ZN11CFileLoader8LoadLineEj", "_ZN11CFileLoader8LoadLineEy"), (void*)&HookOf_FG_LoadLine, (void**)&FG_LoadLine);
    bool b = HookLoading("CFileMgr::CloseFile (missing file guard)",  BYBIT("_ZN8CFileMgr9CloseFileEj", "_ZN8CFileMgr9CloseFileEy"), (void*)&HookOf_FG_CloseFile, (void**)&FG_CloseFile);
    bool c = HookLoading("CFileMgr::OpenFile (missing file log)",     "_ZN8CFileMgr8OpenFileEPKcS1_", (void*)&HookOf_FG_OpenFile, (void**)&FG_OpenFile);
    LOGI("missing data file guard: LoadLine %s, CloseFile %s, OpenFile log %s", a ? "on" : "off", b ? "on" : "off", c ? "on" : "off");
}

/* 1.4.1: the stock map inside the PC frame. Menu_MapUpdate keeps the map's edges at fixed limits of a 448 high virtual
   screen (left/top 0, bottom 388, right 640: binary-based, 2.10 libGTASA.so), so the top and left of the map stayed under the
   frame. The update now runs in a "frame space": real = D + s * v (D = the frame's inner top left, s fits 388 into the frame),
   the map state (zoom, offset) and the finger (coordinates, drag) are converted in and out around the call. The map is still
   drawn by the game with the real state, so every edge can be scrolled up to the frame and taps still hit the right place. */
#if defined(__aarch64__)
    #define OFF_MM_MAPZOOM 0x78
#else
    #define OFF_MM_MAPZOOM 0x58
#endif
static bool  g_inMapUpd = false;
static float g_mfDx = 0, g_mfDy = 0, g_mfS = 1, g_mfK = 1;   // D (virtual units), s, k = 448 / screen height
static void* g_mfMenu = NULL;
static bool MapFitCompute()
{
    if(!g_pRsGlobal) return false;
    int w = 0, h = 0;
    if(!SafeCopy((char*)g_pRsGlobal + OFF_RS_WIDTH, &w, sizeof(w)) || !SafeCopy((char*)g_pRsGlobal + OFF_RS_HEIGHT, &h, sizeof(h)) || w < 64 || h < 64) return false;
    float W = (float)w, H = (float)h, k = 448.0f / H;
    float x0 = 0.0875f * W, x1 = 0.912f * W, y0 = 0.125f * H, y1 = 0.875f * H, b = 0.0095f * H;   // = MapFrame() / InMapFrame()
    float dx = (x0 + b) * k, dy = (y0 + b) * k, r = (x1 - b) * k, bt = (y1 - b) * k;
    float s = std::min((bt - dy) / 388.0f, (r - dx) / 640.0f);
    if(!(s > 0.3f && s <= 1.0f)) return false;
    g_mfDx = dx; g_mfDy = dy; g_mfS = s; g_mfK = k;
    return true;
}
DECL_HOOKv(Menu_MapUpdate, float dt)
{
    void* mm = g_mfMenu;
    if(!g_cfgMapFit || !mm || !PcMapOn() || !MapFitCompute()) { Menu_MapUpdate(dt); return; }
    float st[3];
    if(!SafeCopy((char*)mm + OFF_MM_MAPZOOM, st, sizeof(st)) || !(st[0] > 1.0f && st[0] < 100000.0f)) { Menu_MapUpdate(dt); return; }
    float* f = (float*)((char*)mm + OFF_MM_MAPZOOM);
    const float s = g_mfS, dx = g_mfDx, dy = g_mfDy;
    f[0] = st[0] / s; f[1] = (st[1] - dx) / s; f[2] = (st[2] - dy) / s;     // real -> frame space
    g_inMapUpd = true;
    Menu_MapUpdate(dt);
    g_inMapUpd = false;
    f[0] = f[0] * s; f[1] = dx + f[1] * s; f[2] = dy + f[2] * s;            // frame space -> real
    { static bool once = false; if(!once) { once = true; LOGI("PC map: the map fits the frame (offset %.1f, %.1f, scale %.3f)", dx, dy, s); } }
}
DECL_HOOK(int, MF_PointerCoords, int i, int* x, int* y, float* p)
{
    int r = MF_PointerCoords(i, x, y, p);
    if(g_inMapUpd && g_mfS > 0)
    {
        float ox = g_mfDx / g_mfK, oy = g_mfDy / g_mfK;                       // D in pixels
        if(x) *x = (int)lroundf(((float)*x - ox) / g_mfS);
        if(y) *y = (int)lroundf(((float)*y - oy) / g_mfS);
    }
    return r;
}
DECL_HOOKb(MF_IsTouched, int widget, float* v, int mode)
{
    bool r = MF_IsTouched(widget, v, mode);
    if(g_inMapUpd && r && v && mode == 2 && g_mfS > 0) { v[0] /= g_mfS; v[1] /= g_mfS; }   // a drag (pixels): the same finger move in frame space
    return r;
}
static void MapFitInstall()
{
    if(!g_cfgMapFit) { LOGI("PC map: MapFitFrame=0, the stock map limits stay"); return; }
    g_mfMenu = (void*)aml->GetSym(g_hGame, "gMobileMenu");
    if(!g_mfMenu) { LOGI("PC map fit: gMobileMenu not found"); return; }
    bool a = HookAny("Menu_MapUpdate (map fits the frame)", "_Z14Menu_MapUpdatef", (void*)&HookOf_Menu_MapUpdate, (void**)&Menu_MapUpdate);
    if(!a) return;
    bool b = HookAny("LIB_PointerGetCoordinates (map)", "_Z25LIB_PointerGetCoordinatesiPiS_Pf", (void*)&HookOf_MF_PointerCoords, (void**)&MF_PointerCoords);
    bool c = HookAny("CTouchInterface::IsTouched (map)", "_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di", (void*)&HookOf_MF_IsTouched, (void**)&MF_IsTouched);
    LOGI("PC map fit: update hook on, pointer %s, drag %s", b ? "on" : "off", c ? "on" : "off");
}

static void InstallExtras()
{
    InstallFileGuards();
    MapFitInstall();                                               // 1.4.1
    LegendInstall();                                               // 1.3.7: PC map legend
    PlaceNameInstall();                                            // 1.3.9: PC map place name inside the frame
    SET_TO(fnRasterPush,       aml->GetSym(g_hGame, "_Z19RwRasterPushContextP8RwRaster"));
    SET_TO(fnRasterPop,        aml->GetSym(g_hGame, "_Z18RwRasterPopContextv"));
    SET_TO(fnRasterRenderFast, aml->GetSym(g_hGame, "_Z18RwRasterRenderFastP8RwRasterii"));
    SET_TO(fnRasterRenderScaled, aml->GetSym(g_hGame, "_Z20RwRasterRenderScaledP8RwRasterP6RwRect"));
    SET_TO(fnCurCamera,        aml->GetSym(g_hGame, "_Z25RwCameraGetCurrentCamerav"));
    SET_TO(fnTexDestroy,       aml->GetSym(g_hGame, "_Z16RwTextureDestroyP9RwTexture"));
    g_pScene = (void**)aml->GetSym(g_hGame, "Scene");
    ResolveInfoPages();                                                    // 1.3.2: Stats / Brief pages
    {
        uintptr_t s = FindPltSlot("_ZN10MobileMenu6RenderEv");
        LOGI("PLT finder: MobileMenu::Render slot %p (known %p) %s", (void*)s, (void*)(g_libBase + GOT_RENDER), s == g_libBase + GOT_RENDER ? "OK" : "differs");
    }

    if(kTransparentBuild)
    {
        if(!g_cfgTransparent) LOGI("Transparent menu switched off (Transparent=0)");
        else if(!fnRasterPush || !fnRasterPop || !fnRasterRenderFast || (!fnCurCamera && !g_pScene)) LOGE("Transparent menu: RenderWare raster functions missing: the menu stays opaque");
        else g_capHook = HookAny("CHud::Draw (frame capture)", "_ZN4CHud4DrawEv", (void*)&HookOf_CHud_Draw, (void**)&CHud_Draw);
    }

    AchInstall();                                                          // 1.4.0
    if(g_achOn && !g_capHook) g_capHook = HookAny("CHud::Draw (achievements)", "_ZN4CHud4DrawEv", (void*)&HookOf_CHud_Draw, (void**)&CHud_Draw);
    if(g_achOn) LOGI("Achievements: CHud::Draw hook %s", g_capHook ? "on" : "FAILED (no popup, nothing unlocks)");

    if(g_cfgController)
    {
        SET_TO(CHID_IsJustPressed, aml->GetSym(g_hGame, "_ZN4CHID13IsJustPressedE10HIDMapping"));
        SET_TO(CHID_IsPressed,     aml->GetSym(g_hGame, "_ZN4CHID9IsPressedE10HIDMappingPf"));
        struct H { const char* sym; void* hook; void** orig; };
        H hs[] = {
            { "_ZN4CHID13IsJustPressedE10HIDMapping",      (void*)&HookOf_HID_JustPressed,  (void**)&HID_JustPressed },
            { "_ZN4CHID9IsPressedE10HIDMappingPf",          (void*)&HookOf_HID_Pressed,      (void**)&HID_Pressed },
            { "_ZN4CHID10IsReleasedE10HIDMapping",          (void*)&HookOf_HID_Released,     (void**)&HID_Released },
            { "_ZN4CHID17IsPressedPositiveE10HIDMapping",   (void*)&HookOf_HID_PressedPos,   (void**)&HID_PressedPos },
            { "_ZN4CHID17IsPressedNegativeE10HIDMapping",   (void*)&HookOf_HID_PressedNeg,   (void**)&HID_PressedNeg },
            { "_ZN4CHID18IsReleasedPositiveE10HIDMapping",  (void*)&HookOf_HID_ReleasedPos,  (void**)&HID_ReleasedPos },
            { "_ZN4CHID18IsReleasedNegativeE10HIDMapping",  (void*)&HookOf_HID_ReleasedNeg,  (void**)&HID_ReleasedNeg },
            { "_ZN4CHID14IsDoubleTappedE10HIDMapping",      (void*)&HookOf_HID_DoubleTapped, (void**)&HID_DoubleTapped },
        };
        int n = 0;
        for(size_t i = 0; i < sizeof(hs) / sizeof(hs[0]); ++i) if(HookAny(hs[i].sym, hs[i].sym, hs[i].hook, hs[i].orig)) ++n;
        g_padHooked = (HID_JustPressed || CHID_IsJustPressed) && (HID_Pressed || CHID_IsPressed);
        LOGI("Controller: %d of 8 CHID hooks installed, PC menu navigation %s", n, g_padHooked ? "ON" : "OFF (CHID functions not found)");
    }
    else LOGI("Controller support switched off (Controller=0)");

    if(g_cfgLoadScreen)
    {
        g_pLsPercent = (float*)aml->GetSym(g_hGame, "_ZN14CLoadingScreen15m_PercentLoadedE");
        g_pLsLegal   = (uint8_t*)aml->GetSym(g_hGame, "_ZN14CLoadingScreen14m_bLegalScreenE");
        if(!g_pLsPercent) { uintptr_t p = 0; if(SafeCopy((void*)(g_libBase + BYBIT(0x677FA8, 0x84DF70)), &p, sizeof(p)) && p) g_pLsPercent = (float*)p; }
        if(!g_pLsLegal)   { uintptr_t p = 0; if(SafeCopy((void*)(g_libBase + BYBIT(0x67611C, 0x84A298)), &p, sizeof(p)) && p) g_pLsLegal = (uint8_t*)p; }
        // 1.3.1: Init is kept for builds that call it; on 2.10 arm64 only DoPCScreenChange / DisplayPCScreen start a loading screen
        g_lsInitHook   = HookLoading("CLoadingScreen::Init", "_ZN14CLoadingScreen4InitEbb", (void*)&HookOf_LS_Init, (void**)&LS_Init);
        g_lsChangeHook = HookLoading("CLoadingScreen::DoPCScreenChange", "_ZN14CLoadingScreen16DoPCScreenChangeEjj", (void*)&HookOf_LS_DoPCScreenChange, (void**)&LS_DoPCScreenChange);
        g_lsDispHook   = HookLoading("CLoadingScreen::DisplayPCScreen", "_ZN14CLoadingScreen15DisplayPCScreenEv", (void*)&HookOf_LS_DisplayPCScreen, (void**)&LS_DisplayPCScreen);
        g_lsBeginHook  = g_lsInitHook || g_lsChangeHook || g_lsDispHook;
        if(g_lsBeginHook)                                   // without a game thread entry nothing can be prepared safely: the stock loading screen stays
        {
            g_lsHook = HookLoading("CLoadingScreen::RenderSplash", "_ZN14CLoadingScreen12RenderSplashEv", (void*)&HookOf_LS_RenderSplash, (void**)&LS_RenderSplash);
            if(g_lsHook && g_cfgProgressBar)
                g_lsBarHook = HookLoading("CLoadingScreen::RenderLoadingBar", "_ZN14CLoadingScreen16RenderLoadingBarEv", (void*)&HookOf_LS_RenderLoadingBar, (void**)&LS_RenderLoadingBar);
        }
        else LOGI("PC loading screen off: no loading screen start (Init / DoPCScreenChange / DisplayPCScreen) could be hooked");
        LOGI("Loading screen: percent %p legal %p, init %d, change %d, display %d, splash %d, bar %d", (void*)g_pLsPercent, (void*)g_pLsLegal, (int)g_lsInitHook, (int)g_lsChangeHook, (int)g_lsDispHook, (int)g_lsHook, (int)g_lsBarHook);
    }
    else LOGI("PC loading screen switched off (LoadingScreen=0)");
}
