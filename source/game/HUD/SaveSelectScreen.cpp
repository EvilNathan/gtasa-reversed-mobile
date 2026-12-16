// SaveSelectScreen — FrontEnd/MobileMenu.cpp (class defined
// in the .cpp at line 3342). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Render is a bare tail-call to CharSelectScreen::Render;
//   IsSaveLoadDeleteScreen unconditionally returns true.
// - GetColor: autosave items and cloud slots 6/7
//   ((slotNum|1)==7) with UseCloudSaves set are pale yellow
//   (255,255,128,255); everything else is white. Unlike
//   GetTitle it never asks IsSCCloudAvailable(), so the
//   yellow shows even when the cloud service is unavailable.
//   The autosave branch short-circuits before slotNum /
//   UseCloudSaves are read.
// - GetTitle: an autosave item always prefixes the
//   TheText "MOB_ASV" string plus one space (in the shared
//   function-local static chars[256], overwritten on every
//   autosave call) before the save name; a plain item returns
//   the save name pointer directly (ms_SlotFileName row or
//   TheText's buffer), no copy.
// - GetSaveName (inlined in GetTitle): ms_Slots[slotNum]==0
//   means the slot has a save, so ms_SlotFileName[slotNum]
//   (stride 0x208 bytes = GxtChar[260]) is returned as-is.
//   Otherwise slots 6/7 with UseCloudSaves set show
//   "FEM_CS<slotNum+1>" when IsSCCloudAvailable() and the
//   literal tag "FEM_NC" when it is not; all other empty
//   slots show "FEM_SL<slotNum+1>" (so an empty autosave
//   slot 8 reads FEM_SL9 after the MOB_ASV prefix). The tag
//   is sprintf'ed into the shared gString and looked up in
//   TheText.
// - slotNum indexes ms_Slots[9] and ms_SlotFileName[9]
//   unchecked in both GetColor's cloud test path and
//   GetTitle; the strcpy/strcat into chars[256] are likewise
//   unbounded.
#include "SaveSelectScreen.h"

#include <cstdio>

// ---- external globals (asm-labelled to original symbols) ----
extern uint8 useCloudSaves asm("UseCloudSaves"); // 0x85DDF8
extern int32 msSlots[] asm("_ZN19CGenericGameStorage8ms_SlotsE");
// 0xC99488, int32[9]
extern GxtChar msSlotFileName[][260]
    asm("_ZN19CGenericGameStorage15ms_SlotFileNameE");
// 0xC994AC, GxtChar[9][260]
extern uint8 TheText[] asm("TheText"); // 0xCA0888
extern char gString[] asm("gString");  // 0xBC0CE8

namespace {

extern "C" {
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C
void GxtCharStrcpy(GxtChar* dst, const GxtChar* src)
    asm("_Z13GxtCharStrcpyPtPKt"); // 0x6CBF58
void GxtCharStrcat(GxtChar* dst, GxtChar* src)
    asm("_Z13GxtCharStrcatPtS_"); // 0x6CBF18
bool IsSCCloudAvailable() asm("_Z18IsSCCloudAvailablev");
// 0x341C1C
} // extern "C"

// SaveSelection::GetSaveName, inlined at both GetTitle call
// sites in the original (see header note); file-local here so
// no _ZN16SaveSelectScreen13SaveSelection11GetSaveNameEv
// symbol is emitted, matching the locked build (TERAMATI).
GxtChar* GetSaveName(int32 slotNum) {
    if (msSlots[slotNum] == 0)
        return msSlotFileName[slotNum];
    if ((slotNum | 1) == 7 && useCloudSaves != 0) {
        if (IsSCCloudAvailable())
            std::sprintf(gString, "FEM_CS%d", slotNum + 1);
        else
            // Direct byte stores in the original (no call);
            // the exact source form is INFERENSI.
            std::sprintf(gString, "FEM_NC");
    } else {
        std::sprintf(gString, "FEM_SL%d", slotNum + 1);
    }
    return CTextGet(TheText, gString);
}

} // namespace

// 0x36627C (D0; D1/D2 aliases are ours only, see header note)
SaveSelectScreen::~SaveSelectScreen() {}

// 0x366270
void SaveSelectScreen::Render(int x) {
    CharSelectScreen::Render(x);
}

// 0x366274
bool SaveSelectScreen::IsSaveLoadDeleteScreen() { return true; }

// 0x3662A8
CRGBA SaveSelectScreen::SaveSelection::GetColor() {
    if (autosave || ((slotNum | 1) == 7 && useCloudSaves != 0))
        return CRGBA(255, 255, 128, 255);
    return CRGBA(255, 255, 255, 255);
}

// 0x3662F8
GxtChar* SaveSelectScreen::SaveSelection::GetTitle() {
    if (!autosave)
        return GetSaveName(slotNum);
    // 0x200 bytes in the locked build
    // (_ZZN16SaveSelectScreen13SaveSelection8GetTitleEvE5chars).
    static GxtChar chars[256];
    GxtCharStrcpy(chars, CTextGet(TheText, "MOB_ASV"));
    GxtChar space[2] = {' ', 0};
    GxtCharStrcat(chars, space);
    GxtCharStrcat(chars, GetSaveName(slotNum));
    return chars;
}
