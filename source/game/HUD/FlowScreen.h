#pragma once

#include "MenuScreen.h" // canonical MenuScreen, CRGBA, CVector2D,
                        // RwTexture, TextAlign

#include <cstdio>
#include <cstdlib>
#include <cstring>

// FlowScreen — original class defined inside
// FrontEnd/MobileMenu.cpp:4062 (DWARF; no separate header in
// the original), size 0x78, public MenuScreen. All 14 ledger
// FlowScreen symbols reimplemented in FlowScreen.cpp from the
// arm64 disassembly at 0x357E34..0x366B5C (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - MobileMenu.h cannot be included here: it still carries the
//   minimal MenuScreen that conflicts with MenuScreen.h. The
//   OSArray definition below duplicates MobileMenu.h's (same
//   layout, TERAMATI); including both headers is a
//   redefinition until MobileMenu.h switches to MenuScreen.h.
//   FlowScreen.cpp likewise reaches gMobileMenu through a raw
//   struct, like MenuScreen.cpp.
// - GetCharTex (4063) and AddItem (4098) are declared in DWARF
//   but have no symbol in the locked build (inlined at every
//   call site, TERAMATI), so they are inline here. Their
//   parameter names are INFERENSI; AddItem's body is read from
//   the inlined copies in MainMenuScreen::AddAllItems.
// - statsStart/briefsEnd/totalOffset/timeClicked/
//   lastMouseCoords are NOT initialised by the ctor
//   (TERAMATI); Render/Update write them before reading in
//   the paths that use them, except totalOffset/timeClicked
//   which Update's pointer-release path can read first if a
//   pointer press never went through state 2 (quirk kept).

// OSArray<T> (LIBArray.h:19, size 0x10); duplicate of
// MobileMenu.h, see note above.
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08
};
VALIDATE_SIZE(OSArray<void*>, 0x10);
VALIDATE_OFFSET(OSArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<void*>, dataPtr, 0x8);

// TextureDatabaseRuntime::GetTexture (0x286718), declared
// here for the inline GetCharTex/AddItem above the class;
// dedupe with the canonical declaration on integration.
extern "C" RwTexture* FlowScreenGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

class FlowScreen : public MenuScreen {
protected:
    // MenuItem (MobileMenu.cpp:4092, size 0x18).
    struct MenuItem {
        RwTexture* itemTex;    // 0x00
        const char* text;      // 0x08
        void (*selected)();    // 0x10
    };

    bool isPauseScreen;        // 0x15 (packs into base tail)
    RwTexture* presentsTex;    // 0x18
    bool hasBriefs;            // 0x20
    RwTexture* curCharTex;     // 0x28
    RwTexture* newCharTex;     // 0x30
    float charCountdown;       // 0x38
    int32 panelFlip;           // 0x3C
    float statsStart;          // 0x40
    float briefsEnd;           // 0x44
    int32 selectedItem;        // 0x48
    float curItemOffset;       // 0x4C
    bool selectOnScroll;       // 0x50
    OSArray<MenuItem> items;   // 0x58
    CVector2D lastMouseCoords; // 0x68
    float totalOffset;         // 0x70
    int32 timeClicked;         // 0x74

    // Inline in the original (no symbol, TERAMATI): picks
    // "menu_main<1..4>" at random; the returned texture's
    // refCount is incremented (GetTexture wrapper, 696-697).
    // Buffer size is BELUM TERBUKTI (32 is ample for the name).
    RwTexture* GetCharTex() {
        char buffer[32];
        std::sprintf(buffer, "menu_main%d", std::rand() % 4 + 1);
        RwTexture* ret = FlowScreenGetTexture(buffer);
        ret->refCount++;
        return ret;
    }

    // Inline in the original (no symbol, TERAMATI from
    // AddAllItems): texture fetched (refCount++) before the
    // OSArray pushBack growth (malloc/memcpy/free, growth
    // newCap = 4*(numEntries+1)/3 + 3).
    void AddItem(const char* iconTex, const char* text,
                 void (*selected)()) {
        MenuItem item;
        item.itemTex = FlowScreenGetTexture(iconTex);
        item.itemTex->refCount++;
        item.text = text;
        item.selected = selected;
        if (items.numAlloced < items.numEntries + 1) {
            uint32 newCap = 4 * (items.numEntries + 1) / 3 + 3;
            MenuItem* newData = static_cast<MenuItem*>(
                std::malloc(newCap * sizeof(MenuItem)));
            if (items.dataPtr) {
                std::memcpy(newData, items.dataPtr,
                            items.numEntries * sizeof(MenuItem));
                std::free(items.dataPtr);
            }
            items.numAlloced = newCap;
            items.dataPtr = newData;
        }
        items.dataPtr[items.numEntries++] = item;
    }

    FlowScreen(bool withBack, bool isPauseScreen_); // 0x357E34
    ~FlowScreen() override; // D2 0x359A10, D0 0x359AE8

    void OnBriefs(); // 0x35A2B0 (protected, DWARF)
    void OnStats();  // 0x35A244 (protected, DWARF)
    void SetPreviousScreen(MenuScreen* prev) override; // 0x3598C4
    bool IsFlowScreen() override; // 0x35995C (true)

public:
    bool IsFlow() override;        // 0x359A08 (true)
    bool IsPauseScreen() override; // 0x359964
    void Update(float dt) override; // 0x359B0C
    void GainedFocus() override;    // 0x3598B4
    void DrawFeatheredQuad(CVector2D* pos, CRGBA* colours);
    // 0x3669E8
    void Render(int stackPos) override; // 0x358794
    void OnBack() override;             // 0x35A0A8
};

VALIDATE_SIZE(FlowScreen, 0x78);
// Protected members: validate through a derived shell.
struct FlowScreenLayoutCheck : FlowScreen {
    static void Check() {
        VALIDATE_SIZE(MenuItem, 0x18);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, isPauseScreen, 0x15);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, presentsTex, 0x18);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, hasBriefs, 0x20);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, curCharTex, 0x28);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, newCharTex, 0x30);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, charCountdown, 0x38);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, panelFlip, 0x3C);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, statsStart, 0x40);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, briefsEnd, 0x44);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, selectedItem, 0x48);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, curItemOffset, 0x4C);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, selectOnScroll, 0x50);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, items, 0x58);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, lastMouseCoords, 0x68);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, totalOffset, 0x70);
        VALIDATE_OFFSET(FlowScreenLayoutCheck, timeClicked, 0x74);
        VALIDATE_OFFSET(FlowScreenLayoutCheck::MenuItem, itemTex, 0x0);
        VALIDATE_OFFSET(FlowScreenLayoutCheck::MenuItem, text, 0x8);
        VALIDATE_OFFSET(FlowScreenLayoutCheck::MenuItem, selected, 0x10);
    }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
