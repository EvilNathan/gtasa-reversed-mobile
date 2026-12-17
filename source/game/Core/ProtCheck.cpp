// ProtCheck.cpp — win/protCheck.cpp, 5/5 ledger functions:
// test 0x70BA74 (112 B), NotifyTrapFire 0x70BAE4 (4 B),
// NotifyTriggerFail 0x70BAE8 (4 B), SecuromDisplayInit
// 0x70BAEC (60 B), SecuromStateDisplay 0x70BB28 (604 B).
// Sizes/addresses from the ledger, confirmed against nm
// (TERAMATI). Status: reversed, NOT verified on device.
//
// Hash note (TERAMATI, for the coordinator): the copy read
// here (samptest jniLibs arm64-v8a/libGTASA.so) hashed
// ab39a4ce...3355 at 49,783,136 bytes, not the locked
// 12527bfd...c6af11 / 49,784,160 of docs/TARGET.md, yet every
// symbol address/size, DWARF decl and relocation used below
// matches the ledger exactly. Equivalence of the two files
// beyond that is BELUM TERBUKTI; re-check against a pristine
// locked copy at integration if one is available.
//
// Evidence: DWARF decl_file ../win/protCheck.cpp (test:17,
// NotifyTrapFire:35, NotifyTriggerFail:42, triggerDisplay:49
// UInt32[32] @0xD3DCC0, trapDisplay:50 UInt32[32] @0xD3DD40,
// SecuromDisplayInit:52, SecuromStateDisplay:65), disasm of
// 0x70BA74..0x70BD84, .rodata literals "This is a test"
// 0x7666E8 / "Trigger: %d" 0x7666F7 / "Trap: %d" 0x766703 and
// floats 0.8f 0x7109BC / 640.0f 0x739140 / 160.0f 0x7390A4 /
// 450.0f 0x73AC84 / 350.0f 0x740AFC (30.0f is an fmov
// immediate), and relocations: RwEngineInstance (GOT
// 0x84F318), triggerDisplay (GOT 0x84D580), trapDisplay (GOT
// 0x84A828), PLT CRGBA::CRGBA(uint8,uint8,uint8,uint8),
// CFont::SetColor/SetFontStyle/SetScale/SetEdge/SetDropColor/
// SetProportional/SetWrapx/SetRightJustifyWrap/SetOrientation/
// PrintString, AsciiToGxtChar and sprintf. Stack layout
// (TERAMATI gaps): GXT buffer 0x200 B at sp+8 (uint16[256]),
// the two CRGBA temporaries at sp+0x208/sp+0x210, sprintf
// buffer at sp+0x218; its exact declared size is BELUM
// TERBUKTI (only "Trigger: 31"-length output is ever
// produced), 256 is used here.

#include "ProtCheck.h"

#include <cstdio>
#include <cstring>

uint32 triggerDisplay[32];
uint32 trapDisplay[32];

// CRGBA (Renderer/color.h, size 4; canonical view in
// HUD/Font.h). User ctor + inline dtor declared like the
// original so by-value CRGBA arguments pass by invisible
// reference (TERAMATI: SetColor/SetDropColor take a pointer
// to the stack temporary, and no dtor call is emitted).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external
    ~CRGBA() {}
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CFont statics used here (HUD/Font.h canonical).
class CFont {
public:
    static void PrintString(float x, float y, uint16* str);
    static void SetProportional(uint8 on);
    static void SetScale(float scale);
    static void SetColor(CRGBA colour);
    static void SetRightJustifyWrap(float wrap);
    static void SetWrapx(float wrap);
    static void SetFontStyle(uint8 style);
    static void SetDropColor(CRGBA colour);
    static void SetEdge(int8 amount);
    static void SetOrientation(uint8 orientation);
};

void AsciiToGxtChar(const char* ascii, uint16* gxt); // external

extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

namespace {

// One display pass: 16 rows, left column counters[i] at
// xLeft, right column counters[i+16] at xRight, y = 140+12*i.
// Unrolled twice in the original (trigger, then trap);
// observable behaviour identical. The counter is reloaded
// after printing before the decrement (TERAMATI), which the
// plain -- below preserves.
void DisplayPass(uint32* counters, const char* format, float xLeft,
                 float xRight) {
    char str[256];
    uint16 gxt[256];
    int32 y = 140;
    for (int32 i = 0; i < 16; ++i) {
        if (counters[i] != 0) {
            std::sprintf(str, format, i);
            AsciiToGxtChar(str, gxt);
            CFont::PrintString(xLeft, static_cast<float>(y), gxt);
            --counters[i];
        }
        if (counters[i + 16] != 0) {
            std::sprintf(str, format, i + 16);
            AsciiToGxtChar(str, gxt);
            CFont::PrintString(xRight, static_cast<float>(y), gxt);
            --counters[i + 16];
        }
        y += 12;
    }
}

} // namespace

void test() {
    char str[] = "This is a test";
    using Compare = int32 (*)(const char*, const char*);
    Compare compare = *reinterpret_cast<Compare*>(
        static_cast<char*>(RwEngineInstance) + 0x210);
    compare(str, "This is a test");
}

void NotifyTrapFire(uint32 /*id*/) {}

void NotifyTriggerFail(uint32 /*id*/) {}

void SecuromDisplayInit() {
    for (int32 i = 0; i < 32; ++i) {
        triggerDisplay[i] = 1000;
        trapDisplay[i] = 1000;
    }
}

void SecuromStateDisplay() {
    CFont::SetColor(CRGBA(200, 200, 200, 255));
    CFont::SetFontStyle(1);
    CFont::SetScale(0.8f);
    CFont::SetEdge(2);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetProportional(1);
    CFont::SetWrapx(640.0f);
    CFont::SetRightJustifyWrap(0.0f);
    CFont::SetOrientation(1);
    DisplayPass(triggerDisplay, "Trigger: %d", 30.0f, 160.0f);
    DisplayPass(trapDisplay, "Trap: %d", 350.0f, 450.0f);
}
