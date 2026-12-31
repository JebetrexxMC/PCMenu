/* 1.3.6: SkyGFX Extended (ZyZz, libSkyGfxExtended.so, 64-bit only) adds "SkyGFX Settings" to Options -> Display and opens its own
   CharSelectScreen with four item classes of its own. The stock PC page skipped every unknown class, so the row was missing.
   The classes (no RTTI) are recognised by their vtables relative to the library that holds them (dladdr), and checked by the
   shared GetTitle (slot 5) of all four, so another build of the mod simply stays unsupported (logged) instead of misread.

     button  (vtable +0x7a798): +0x10 void (*open)()                      opens a sub screen (pushes it itself)
     option  (vtable +0x7a6e8): +0x10 void (*text)(char*, int)  +0x18 void (*change)(int dir)  +0x20 bool save
                               after change: apply (its own bl at +0x54fe8) and, with save, write skygfx.ini (bl at +0x54ff4)
     slider  (vtable +0x7a740): +0x10 int (*get)()  +0x18 void (*set)(int)  +0x20 int min  +0x24 int max  +0x35 bool dirty (saved when the screen closes)
     label   (vtable +0x7a690): text only (credits line)                                                                          */
#if UINTPTR_MAX > 0xffffffffu
#define PCM_SKG 1
#else
#define PCM_SKG 0
#endif

enum { PK_SKG_BUTTON = 5, PK_SKG_OPTION = 6, PK_SKG_SLIDER = 7, PK_SKG_LABEL = 8 };
static const uintptr_t SKG_VT_LABEL = 0x7a690, SKG_VT_OPTION = 0x7a6e8, SKG_VT_SLIDER = 0x7a740, SKG_VT_BUTTON = 0x7a798, SKG_GETTITLE = 0x54a88;
static const uintptr_t SKG_BL_APPLY = 0x54fe8, SKG_BL_SAVE = 0x54ff4;
static uintptr_t g_skgBase = 0;            // load address of libSkyGfxExtended.so once its classes were verified
static uintptr_t g_skgBadBase = 0;         // a library that looked like it but did not match (logged once)
static void (*g_skgApply)() = NULL, (*g_skgSave)() = NULL;
static std::string g_skgPendTitle;         // title for the next screen SkyGFX pushes (the row's own text)
static std::vector<std::pair<void*, std::string> > g_skgTitles;   // screen -> its page title (SkyGFX screens and the page that opened them)

static uintptr_t SkgBlTarget(uintptr_t at)
{
    uint32_t ins = 0; if(!SafeCopy((void*)at, &ins, sizeof(ins)) || (ins & 0xFC000000u) != 0x94000000u) return 0;
    int32_t imm = (int32_t)(ins << 6) >> 6; return at + (intptr_t)imm * 4;
}
static bool SkgVerify(uintptr_t base)
{
    static const uintptr_t vts[4] = { SKG_VT_LABEL, SKG_VT_OPTION, SKG_VT_SLIDER, SKG_VT_BUTTON };
    for(int i = 0; i < 4; ++i)
    {
        uintptr_t f = 0; if(!SafeCopy((void*)(base + vts[i] + 5 * sizeof(void*)), &f, sizeof(f)) || f != base + SKG_GETTITLE) return false;
    }
    return true;
}
static bool SkgIdentify(uintptr_t vt)       // vt = the item's vtable pointer
{
#if PCM_SKG
    if(g_skgBase) return true;
    uintptr_t base = 0;
    Dl_info di; memset(&di, 0, sizeof(di));
    if(dladdr((void*)vt, &di) && di.dli_fbase) base = (uintptr_t)di.dli_fbase;
    if(!base || base == g_skgBadBase) return false;
    if(vt != base + SKG_VT_LABEL && vt != base + SKG_VT_OPTION && vt != base + SKG_VT_SLIDER && vt != base + SKG_VT_BUTTON) return false;
    if(!SkgVerify(base))
    {
        g_skgBadBase = base;
        LOGI("Item class %p in %s is not a SkyGFX Extended class this version knows: skipped", (void*)vt, di.dli_fname ? di.dli_fname : "?");
        return false;
    }
    g_skgBase = base;
    if(!g_skgApply) g_skgApply = (void (*)())SkgBlTarget(base + SKG_BL_APPLY);
    if(!g_skgSave)  g_skgSave  = (void (*)())SkgBlTarget(base + SKG_BL_SAVE);
    LOGI("SkyGFX Extended menu found (%s at %p): its settings open as PC pages (apply %p, save %p)", di.dli_fname ? di.dli_fname : "?", (void*)base, (void*)g_skgApply, (void*)g_skgSave);
    return true;
#else
    (void)vt; return false;
#endif
}
static int SkgKind(uintptr_t vt)            // PK_SKG_* or -1
{
    if(!vt || !SkgIdentify(vt)) return -1;
    if(vt == g_skgBase + SKG_VT_BUTTON) return PK_SKG_BUTTON;
    if(vt == g_skgBase + SKG_VT_OPTION) return PK_SKG_OPTION;
    if(vt == g_skgBase + SKG_VT_SLIDER) return PK_SKG_SLIDER;
    if(vt == g_skgBase + SKG_VT_LABEL)  return PK_SKG_LABEL;
    return -1;
}
static bool SkgItemOK(void* item, int kind)  // the row still is what it was when the list was built
{
    uintptr_t vt = 0; return item && SafeCopy(item, &vt, sizeof(vt)) && SkgKind(vt) == kind;
}
static std::string SkgOptionText(void* item)
{
    void (*fn)(char*, int) = NULL; char buf[72]; memset(buf, 0, sizeof(buf));
    if(!SkgItemOK(item, PK_SKG_OPTION) || !SafeCopy((char*)item + 0x10, &fn, sizeof(fn)) || !fn) return "";
    fn(buf, 64); buf[64] = 0;
    std::string s; for(const char* p = buf; *p; ++p) { unsigned char c = (unsigned char)*p; if(c >= 32 && c < 127) s += (char)c; }
    return s;
}
static bool SkgOptionChange(void* item, int dir)
{
    void (*fn)(int) = NULL; uint8_t save = 0;
    if(!SkgItemOK(item, PK_SKG_OPTION) || !SafeCopy((char*)item + 0x18, &fn, sizeof(fn)) || !fn) return false;
    SafeCopy((char*)item + 0x20, &save, 1);
    std::string before = SkgOptionText(item);
    fn(dir);
    if(SkgOptionText(item) == before)                      // the end of the list (the mod clamps): wrap round like the PC toggles
        for(int i = 0; i < 64; ++i) { std::string t = SkgOptionText(item); fn(-dir); if(SkgOptionText(item) == t) break; }
    if(g_skgApply) g_skgApply();
    if(save && g_skgSave) g_skgSave();
    return SkgOptionText(item) != before;
}
struct SkgSlider { int value, vmin, vmax; };
static bool SkgSliderRead(void* item, SkgSlider& s)
{
    int (*get)() = NULL; int mm[2] = { 0, 0 };
    if(!SkgItemOK(item, PK_SKG_SLIDER) || !SafeCopy((char*)item + 0x10, &get, sizeof(get)) || !get || !SafeCopy((char*)item + 0x20, mm, sizeof(mm))) return false;
    if(mm[1] <= mm[0]) return false;
    s.vmin = mm[0]; s.vmax = mm[1]; s.value = get(); return true;
}
static bool SkgSliderWrite(void* item, int v)
{
    void (*set)(int) = NULL; SkgSlider s;
    if(!SkgSliderRead(item, s) || !SafeCopy((char*)item + 0x18, &set, sizeof(set)) || !set) return false;
    v = std::min(s.vmax, std::max(s.vmin, v));
    if(v == s.value) return false;
    set(v);
    *((volatile uint8_t*)item + 0x35) = 1;                 // like its own slider: written to skygfx.ini when the screen closes
    return true;
}
static void SkgOpen(void* item)
{
    void (*fn)() = NULL;
    if(!SkgItemOK(item, PK_SKG_BUTTON) || !SafeCopy((char*)item + 0x10, &fn, sizeof(fn)) || !fn) return;
    fn();
}
static void SkgRememberTitle(void* screen, const std::string& t)
{
    for(size_t i = 0; i < g_skgTitles.size(); ++i) if(g_skgTitles[i].first == screen) { g_skgTitles[i].second = t; return; }
    if(g_skgTitles.size() > 16) g_skgTitles.erase(g_skgTitles.begin());
    g_skgTitles.push_back(std::make_pair(screen, t));
}
static bool SkgTitleFor(void* screen, std::string& t)
{
    for(size_t i = 0; i < g_skgTitles.size(); ++i) if(g_skgTitles[i].first == screen) { t = g_skgTitles[i].second; return true; }
    return false;
}
