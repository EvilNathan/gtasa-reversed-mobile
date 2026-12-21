#include "PcSave.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../HUD/MenuManager.h" // FrontEndMenuManager storage
#include "../HUD/Messages.h"    // CMessages::InsertNumberInString
#include "FileMgr.h"            // CFileMgr, OSFileDataArea
#include "GenericGameStorage.h" // CGenericGameStorage
#include "Text.h"               // CText, TheText

// C_PcSave bodies, reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x5D42D8..0x5D4808.
// Status: reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - SetSaveDirectory writes BOTH sprintfs into
//    DefaultPCSaveFileName: first "<dir>\GTASAmf", then
//    "<dir>\GTASAsf" overwriting it. MarketingPCSaveFileName is
//    never touched (the first destination load is the same GOT
//    slot as the second), so the marketing name keeps whatever it
//    already held.
//  - SaveSlot/PopulateSlotInfo/DeleteSlot reset the GLOBAL
//    PcSaveHelper.ErrorCode, not this->ErrorCode.
//  - SaveSlot calls GenericSave(0): the slot only reaches
//    MakeValidSaveName. It returns 0 on success and 2 when
//    GenericSave fails (Int8 return, never 1). The SC-cloud upload
//    runs only for slots 6/7 ((slot & 0xFE) == 6, uploading as
//    slot - 6) and IsSCCloudAvailable() is called before that slot
//    test, on every successful save.
//  - The marketing filename is selected by the byte at
//    FrontEndMenuManager+0xC0. DWARF names that member
//    m_UseDebugScripts (Frontend.h:415); the canonical
//    HUD/MenuManager.h calls it m_bUseDebugScripts and puts
//    m_PrefsMarketing at +0xBA, so the byte is read by offset
//    here rather than by the misleading name (conflict noted for
//    the coordinator; offset itself is TERAMATI in both).
//  - DeleteSlot does not call GenerateGameFilename; it duplicates
//    the logic with "%s%i.b" instead of "%s%i%s" + ".b" (same
//    result), and never calls SetDirMyDocuments.
//  - PopulateSlotInfo clears ms_SlotSaveDate[i][0] for all 9 slots
//    but never writes a date; a valid slot copies exactly 0x30
//    bytes of GXT text into ms_SlotFileName[i] and forces
//    element [24] to 0. The header probe seeks to offset 5 and
//    reads 0x1AC bytes; the version key is the first uint32 of
//    that buffer and the save name starts 4 bytes in, compared
//    with strncmp(..., TopLineEmptyFile, 26) as raw bytes.

// ---- External platform/cloud layer, not yet reversed -------------
// Mangled names/addresses TERAMATI from the locked binary; return
// types follow the existing declarations in Core/FileMgr.cpp and
// HUD/MenuManager.cpp where present, otherwise INFERENSI from use
// (the result is discarded at every call site here).
enum OSFileAccessType : int32;

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name,
                  OSFileAccessType access); // _Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType @ 0x31B7CC
int32 OS_FileRead(void* handle, void* buf,
                  int32 size); // _Z11OS_FileReadPvS_i @ 0x31C190
int32 OS_FileClose(void* handle); // _Z12OS_FileClosePv @ 0x31C04C
int32 OS_FileSize(void* handle);  // _Z11OS_FileSizePv @ 0x31C680
int32 OS_FileDelete(OSFileDataArea area,
                    const char* name); // _Z13OS_FileDelete14OSFileDataAreaPKc @ 0x31C590
bool IsCloudSlot(int32 slot);          // _Z11IsCloudSloti @ 0x355B4C
extern "C" char* GetRockstarID();      // import libSCAnd.so (UND, C linkage)
bool IsSCCloudAvailable();             // _Z18IsSCCloudAvailablev @ 0x341C1C
void SaveGameToSCCloud(int32 slot, const char* data,
                       int32 size); // _Z17SaveGameToSCCloudiPKci @ 0x341FDC
char* GxtCharToAscii(uint16* text,
                     uint8 flag); // _Z14GxtCharToAsciiPth @ 0x66D420

namespace {
uint8& FrontEndByteC0() {
    return reinterpret_cast<uint8*>(&FrontEndMenuManager)[0xC0];
}
} // namespace

// PcSaveHelper storage. The declared C_PcSave() has no symbol in
// the locked build, so the object is defined as raw zeroed storage
// under its symbol instead of emitting an out-of-line ctor that the
// original does not have (the original is .bss, ErrorCode starts 0).
alignas(C_PcSave) char PcSaveHelperStorage[sizeof(C_PcSave)]
    asm("PcSaveHelper") = {};
char DefaultPCSaveFileName[260] = "GTASAsf";
char MarketingPCSaveFileName[260] = "GTASAmf";
char TopLineEmptyFile[27] = "THIS FILE IS NOT VALID YET";
bool g_bSaving = false;

// 0x5D42D8
void C_PcSave::SetSaveDirectory(const char* dir) {
    std::sprintf(DefaultPCSaveFileName, "%s\\%s", dir, "GTASAmf");
    std::sprintf(DefaultPCSaveFileName, "%s\\%s", dir, "GTASAsf");
}

// 0x5D4338
int8 C_PcSave::SaveSlot(int8 slot, bool flag) {
    g_bSaving = true;
    CGenericGameStorage::MakeValidSaveName(slot);
    PcSaveHelper.ErrorCode = 0;
    CFileMgr::SetDirMyDocuments();
    if (!flag)
        CGenericGameStorage::DoGameSpecificStuffBeforeSave();
    bool saved = CGenericGameStorage::GenericSave(0);
    CFileMgr::SetDir("");

    int8 result;
    if (!saved) {
        result = 2;
    } else {
        result = 0;
        bool cloudAvailable = IsSCCloudAvailable();
        if ((slot & 0xFE) == 6 && cloudAvailable) {
            void* handle;
            if (OS_FileOpen(static_cast<OSFileDataArea>(1), &handle,
                            CGenericGameStorage::ms_ValidSaveName,
                            static_cast<OSFileAccessType>(0)) == 0) {
                int32 size = OS_FileSize(handle);
                char* data =
                    static_cast<char*>(std::malloc(size));
                OS_FileRead(handle, data, size);
                OS_FileClose(handle);
                SaveGameToSCCloud(slot - 6, data, size);
                std::free(data);
            }
        }
    }
    g_bSaving = false;
    return result;
}

// 0x5D444C
void C_PcSave::GenerateGameFilename(int32 slot, char* name) {
    if (FrontEndByteC0()) {
        std::sprintf(name, "%s%i%s", MarketingPCSaveFileName,
                     slot + 1, ".b");
    } else if (IsCloudSlot(slot)) {
        char* rockstarId = GetRockstarID();
        std::sprintf(name, "%s%i_%s%s", DefaultPCSaveFileName,
                     slot + 1, rockstarId, ".b");
    } else {
        std::sprintf(name, "%s%i%s", DefaultPCSaveFileName,
                     slot + 1, ".b");
    }
}

// 0x5D44E8
void C_PcSave::PopulateSlotInfo() {
    PcSaveHelper.ErrorCode = 0;
    for (int32 i = 0; i < 9; ++i) {
        CGenericGameStorage::ms_Slots[i] = 1;
        CGenericGameStorage::ms_SlotFileName[i][0] = 0;
        CGenericGameStorage::ms_SlotSaveDate[i][0] = 0;
    }

    char filename[268]; // stack slot 0x1F4..0x300 in the original
    for (int32 i = 0; i < 9; ++i) {
        GenerateGameFilename(i, filename);
        CFileMgr::SetDirMyDocuments();
        unsigned long long file =
            CFileMgr::OpenFile(filename, "rb");
        if (file) {
            CFileMgr::Seek(file, 5, 0);
            alignas(8) char header[0x1AC];
            OS_FileRead(reinterpret_cast<void*>(file), header,
                        0x1AC);
            uint32 versionKey;
            std::memcpy(&versionKey, header, sizeof(versionKey));
            if (CGenericGameStorage::GetSavedVersionNumber(
                    versionKey) >= 2 &&
                std::strncmp(header + 4, TopLineEmptyFile, 26) !=
                    0) {
                uint16 name[24];
                std::memcpy(name, header + 4, 0x30);
                CGenericGameStorage::ms_Slots[i] = 0;
                char* ascii = GxtCharToAscii(name, 0);
                uint16* gxt = TheText.Get(ascii);
                std::memcpy(CGenericGameStorage::ms_SlotFileName[i],
                            gxt, 0x30);
                CGenericGameStorage::ms_SlotFileName[i][24] = 0;
            }
            CFileMgr::CloseFile(file);
        }
        // TERAMATI disasm orig 0x5D4674: cbnz ms_Slots[i]
        // melewati CheckDataNotCorrupt -- hanya slot valid
        // (ms_Slots[i]==0, header terbaca) yang dicek
        // korupsinya. Kondisi lama !=0 terbalik: slot
        // kosong ikut dicek dan ms_LoadFileName tertulis
        // (fail A/B save_wave15 @95424 orig=00 rev='G').
        if (CGenericGameStorage::ms_Slots[i] == 0 &&
            !CGenericGameStorage::CheckDataNotCorrupt(i, filename)) {
            uint16* gxt = TheText.Get("FEC_SLC");
            CMessages::InsertNumberInString(
                gxt, i + 1, -1, -1, -1, -1, -1,
                CGenericGameStorage::ms_SlotFileName[i]);
        }
    }
    CFileMgr::SetDir("");
}

// 0x5D4708
bool C_PcSave::DeleteSlot(int8 slot) {
    PcSaveHelper.ErrorCode = 0;
    char filename[268]; // stack slot 0x14..0x120 in the original
    if (FrontEndByteC0()) {
        std::sprintf(filename, "%s%i.b", MarketingPCSaveFileName,
                     slot + 1);
    } else if (IsCloudSlot(slot)) {
        char* rockstarId = GetRockstarID();
        std::sprintf(filename, "%s%i_%s%s", DefaultPCSaveFileName,
                     slot + 1, rockstarId, ".b");
    } else {
        std::sprintf(filename, "%s%i.b", DefaultPCSaveFileName,
                     slot + 1);
    }

    bool result = true;
    OS_FileDelete(static_cast<OSFileDataArea>(1), filename);
    unsigned long long file = CFileMgr::OpenFile(filename, "rb");
    if (file) {
        CFileMgr::CloseFile(file);
        result = false;
    }
    return result;
}
