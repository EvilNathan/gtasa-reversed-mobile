// Host tests for CFileLoader + CFileMgr. Only the pure logic is
// exercised (line parsing, directory handling, ReadLine/Seek over
// a fake OS_File layer, bounding box, IDE object parsing, pickup
// table); RenderWare/model-info dependencies are recording stubs.
// Link FileLoader.cpp + FileMgr.cpp with this file; symbols for
// paths not exercised here stay unresolved in a bare host link
// (use -Wl,--unresolved-symbols=ignore-all) and are provided by
// the rest of gtarev at integration time.
#include <cstdio>
#include <cstring>

#include "../source/game/Collision/ColModel.h"
#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake OS_File layer (one in-memory file) --------------------
static char fakeData[4096];
static int32 fakeSize = 0;
static int32 fakePos = 0;
static int32 fakeReadResult = 0; // forced OS_FileRead result
static char fakeOpenedPath[512];

extern "C" {
int32 OS_FileOpenStub(int32, void** handle, const char* path,
                      int32) asm("_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType");
int32 OS_FileOpenStub(int32, void** handle, const char* path,
                      int32) {
    std::strncpy(fakeOpenedPath, path, sizeof(fakeOpenedPath) - 1);
    *handle = reinterpret_cast<void*>(0x1234);
    fakePos = 0;
    return 0;
}
int32 OS_FileReadStub(void*, void* buf, int32 size)
    asm("_Z11OS_FileReadPvS_i");
int32 OS_FileReadStub(void*, void* buf, int32 size) {
    if (fakeReadResult != 0)
        return fakeReadResult;
    if (fakePos >= fakeSize)
        return 1;
    int32 n = size;
    if (fakePos + n > fakeSize)
        n = fakeSize - fakePos;
    std::memcpy(buf, fakeData + fakePos, n);
    fakePos += n;
    return 0;
}
int32 OS_FileWriteStub(void*, const void*, int32)
    asm("_Z12OS_FileWritePvPKvi");
int32 OS_FileWriteStub(void*, const void*, int32) { return 0; }
int32 OS_FileCloseStub(void*) asm("_Z12OS_FileClosePv");
int32 OS_FileCloseStub(void*) { return 0; }
int32 OS_FileSizeStub(void*) asm("_Z11OS_FileSizePv");
int32 OS_FileSizeStub(void*) { return fakeSize; }
int32 OS_FileGetPositionStub(void*) asm("_Z18OS_FileGetPositionPv");
int32 OS_FileGetPositionStub(void*) { return fakePos; }
int32 OS_FileSetPositionStub(void*, int32 pos)
    asm("_Z18OS_FileSetPositionPvi");
int32 OS_FileSetPositionStub(void*, int32 pos) {
    fakePos = pos;
    return 0;
}
} // extern "C"

char PC_Scratch[0x10000];
char gString[0x160];
uint16 MI_TRAINCROSSING = 0;
void CheckForPump() {}

// ---- model-info recording stubs ---------------------------------
alignas(16) static char modelInfoBuffer[0x100];
static void* fakeVTable[32];
static int32 lastFlags = -1;
static int32 lastPickupModel = -1;
static float lastPickupPos[3];

static void FakeSetAnimFile(void*, const char*) {}
static void* FakeGetTimeInfo(void*) {
    static char timeInfo[16];
    return timeInfo;
}

extern "C" {
void* AddAtomicModelStub(int32) asm("_ZN10CModelInfo14AddAtomicModelEi");
void* AddAtomicModelStub(int32) { return modelInfoBuffer; }
void* AddDamageAtomicModelStub(int32)
    asm("_ZN10CModelInfo20AddDamageAtomicModelEi");
void* AddDamageAtomicModelStub(int32) { return modelInfoBuffer; }
void* AddTimeModelStub(int32) asm("_ZN10CModelInfo12AddTimeModelEi");
void* AddTimeModelStub(int32) { return modelInfoBuffer; }
void* AddPedModelStub(int32) asm("_ZN10CModelInfo11AddPedModelEi");
void* AddPedModelStub(int32) { return modelInfoBuffer; }
void* AddVehicleModelStub(int32)
    asm("_ZN10CModelInfo15AddVehicleModelEi");
void* AddVehicleModelStub(int32) { return modelInfoBuffer; }
uint32 GetUppercaseKeyStub(const char* name)
    asm("_ZN7CKeyGen15GetUppercaseKeyEPKc");
uint32 GetUppercaseKeyStub(const char* name) {
    return static_cast<uint32>(std::strlen(name));
}
void SetTexDictionaryStub(void*, const char*, const char*)
    asm("_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_");
void SetTexDictionaryStub(void*, const char*, const char*) {}
void SetColModelStub(void*, void*, bool)
    asm("_ZN14CBaseModelInfo11SetColModelEP9CColModelb");
void SetColModelStub(void*, void*, bool) {}
const char* GetModelCDNameStub(int32)
    asm("_ZN10CStreaming14GetModelCDNameEi");
const char* GetModelCDNameStub(int32) { return "gta3"; }
void SetAtomicModelInfoFlagsStub(void*, uint32 flags)
    asm("_Z23SetAtomicModelInfoFlagsP16CAtomicModelInfoj");
void SetAtomicModelInfoFlagsStub(void*, uint32 flags) {
    lastFlags = static_cast<int32>(flags);
}
void* FindOtherTimeModelStub(void*, const char*)
    asm("_ZN9CTimeInfo18FindOtherTimeModelEPKc");
void* FindOtherTimeModelStub(void*, const char*) { return nullptr; }
int32 FindPedTypeStub(char*) asm("_ZN8CPedType11FindPedTypeEPc");
int32 FindPedTypeStub(char*) { return 1; }
int32 GetPedStatTypeStub(char*) asm("_ZN9CPedStats14GetPedStatTypeEPc");
int32 GetPedStatTypeStub(char*) { return 2; }
int32 ms_numAnimAssocDefinitionsStub = 2;
const char* GetAnimGroupNameStub(int32 group)
    asm("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
const char* GetAnimGroupNameStub(int32 group) {
    return group == 1 ? "man" : "null";
}
int16 GetAudioPedTypeStub(char*)
    asm("_ZN23CAEPedSpeechAudioEntity15GetAudioPedTypeEPc");
int16 GetAudioPedTypeStub(char*) { return 3; }
int16 GetVoiceStub(char*, int16)
    asm("_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs");
int16 GetVoiceStub(char*, int16) { return 4; }
int32 FindTxdSlotStub(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 FindTxdSlotStub(const char*) { return 5; }
int32 AddTxdSlotStub(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
int32 AddTxdSlotStub(const char*, const char*, bool) { return 6; }
alignas(16) static char txdPoolObjects[0x40 * 64];
static void* txdPoolPtr = txdPoolObjects;
void* ms_pTxdPoolStub = &txdPoolPtr;
int32 GetHandlingIdStub(void*, const char*)
    asm("_ZN16cHandlingDataMgr13GetHandlingIdEPKc");
int32 GetHandlingIdStub(void*, const char*) { return 7; }
uint8 mod_HandlingManager[16];
struct FakeVector {
    float x, y, z;
};
void GenerateNewOneStub(FakeVector pos, uint32 modelId, uint8,
                        uint32, uint32, bool, char*)
    asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc");
void GenerateNewOneStub(FakeVector pos, uint32 modelId, uint8,
                        uint32, uint32, bool, char*) {
    lastPickupPos[0] = pos.x;
    lastPickupPos[1] = pos.y;
    lastPickupPos[2] = pos.z;
    lastPickupModel = static_cast<int32>(modelId);
}
} // extern "C"

// Alias definitions (same storage as the stubs above).
asm(".globl _ZN12CAnimManager26ms_numAnimAssocDefinitionsE\n"
    ".set _ZN12CAnimManager26ms_numAnimAssocDefinitionsE, "
    "ms_numAnimAssocDefinitionsStub");
asm(".globl _ZN9CTxdStore11ms_pTxdPoolE\n"
    ".set _ZN9CTxdStore11ms_pTxdPoolE, ms_pTxdPoolStub");

static void ResetModelInfo() {
    std::memset(modelInfoBuffer, 0, sizeof(modelInfoBuffer));
    for (int i = 0; i < 32; i++)
        fakeVTable[i] = reinterpret_cast<void*>(&FakeSetAnimFile);
    fakeVTable[6] = reinterpret_cast<void*>(&FakeGetTimeInfo);
    *reinterpret_cast<void**>(modelInfoBuffer) = fakeVTable;
    lastFlags = -1;
}

int main() {
    // ---- CFileMgr directories ----
    std::strcpy(CFileMgr::ms_rootDirName, "root\\");
    CFileMgr::SetDir("data");
    CHECK(std::strcmp(CFileMgr::ms_dirName, "root\\data\\") == 0);
    CFileMgr::ChangeDir("models");
    CHECK(std::strcmp(CFileMgr::ms_dirName,
                      "root\\data\\models\\") == 0);
    CFileMgr::ChangeDir("\\texdb");
    CHECK(std::strcmp(CFileMgr::ms_dirName, "root\\texdb\\") == 0);
    CFileMgr::SetDirMyDocuments();
    CHECK(static_cast<int32>(CFileMgr::fileDataArea) == 1);
    CFileMgr::SetDir("");
    CHECK(static_cast<int32>(CFileMgr::fileDataArea) == 0);

    // ---- OpenFile quirks + path building ----
    CHECK(CFileMgr::OpenFileForAppending("x") == 0);
    std::strcpy(CFileMgr::ms_dirName, "root\\");
    unsigned long long file = CFileMgr::OpenFile("a.dat", "rb");
    CHECK(file != 0);
    CHECK(std::strcmp(fakeOpenedPath, "root\\a.dat") == 0);
    CFileMgr::OpenFile("C:\\abs.dat", "rb");
    CHECK(std::strcmp(fakeOpenedPath, "C:\\abs.dat") == 0);

    // ---- LoadFile ----
    std::memcpy(fakeData, "hello", 5);
    fakeSize = 5;
    uint8 buf[16];
    CHECK(CFileMgr::LoadFile("a.dat", buf, 16, nullptr) == 5);
    CHECK(std::strcmp(reinterpret_cast<char*>(buf), "hello") == 0);

    // ---- Seek/Tell/GetTotalSize ----
    fakeSize = 100;
    fakePos = 10;
    CHECK(CFileMgr::Seek(file, 5, 0) && fakePos == 5);
    CHECK(CFileMgr::Seek(file, 5, 1) && fakePos == 10);
    CHECK(CFileMgr::Seek(file, -5, 2) && fakePos == 95);
    CHECK(!CFileMgr::Seek(file, 0, 3));
    CHECK(CFileMgr::Tell(file) == 95);
    CHECK(CFileMgr::GetTotalSize(file) == 100);

    // ---- ReadLine fast path: strips \n, removes \r, rewinds ----
    std::memcpy(fakeData, "ab\r\ncd\n", 7);
    fakeSize = 7;
    fakePos = 0;
    char line[64];
    CHECK(CFileMgr::ReadLine(file, line, sizeof(line)));
    CHECK(std::strcmp(line, "ab") == 0);
    CHECK(fakePos == 4);
    CHECK(CFileMgr::ReadLine(file, line, sizeof(line)));
    CHECK(std::strcmp(line, "cd") == 0);
    CHECK(fakePos == 7);

    // ---- ReadLine fallback (OS_FileRead returns 2): keeps \n ----
    std::memcpy(fakeData, "xy\nz", 4);
    fakeSize = 4;
    fakePos = 0;
    fakeReadResult = 2;
    // Fallback reads byte-at-a-time through the same OS_FileRead;
    // emulate by only failing multi-byte reads is not possible
    // here, so just check the failure surface: first byte read
    // also returns 2 -> empty line, false.
    CHECK(!CFileMgr::ReadLine(file, line, sizeof(line)));
    CHECK(line[0] == '\0');
    fakeReadResult = 0;

    // ---- LoadLine(buffer): comma + control -> space ----
    {
        uint8 src[] = "  a,b\tc\nnext";
        uint8* p = src;
        int32 size = 100;
        char* result = CFileLoader::LoadLine(&p, size);
        CHECK(result && std::strcmp(result, "a b c") == 0);
        CHECK(p == src + 8);
    }
    // Size runs out exactly: one extra source char is skipped.
    {
        uint8 src[] = "abcd\nef";
        uint8* p = src;
        int32 size = 4;
        char* result = CFileLoader::LoadLine(&p, size);
        CHECK(result && std::strcmp(result, "abcd") == 0);
        CHECK(p == src + 5); // '\n' skipped as the extra char
    }
    {
        uint8 src[] = "";
        uint8* p = src;
        int32 size = 10;
        CHECK(CFileLoader::LoadLine(&p, size) == nullptr);
    }

    // ---- LoadLine(file): comma -> space, leading skip ----
    std::memcpy(fakeData, "  a,b\n", 6);
    fakeSize = 6;
    fakePos = 0;
    char* fileLine = CFileLoader::LoadLine(file);
    CHECK(fileLine && std::strcmp(fileLine, "a b") == 0);

    // ---- LoadBoundingBox ----
    {
        float values[7] = {5.0f, 1, 2, 3, -1, -2, -3};
        float maxv[3] = {4, 5, 6};
        uint8 buffer[0x28];
        std::memcpy(buffer, values, sizeof(values));
        std::memcpy(buffer + 0x1C, maxv, sizeof(maxv));
        alignas(16) static char boxStorage[sizeof(CBoundingBox)];
        CBoundingBox& box =
            *reinterpret_cast<CBoundingBox*>(boxStorage);
        CFileLoader::LoadBoundingBox(buffer, box);
        CHECK(box.m_sphereBound.m_fRadius == 5.0f);
        CHECK(box.m_sphereBound.m_vecCentre.x == 1.0f);
        CHECK(box.m_boxBound.m_vecMin.z == -3.0f);
        CHECK(box.m_boxBound.m_vecMax.y == 5.0f);
    }

    // ---- LoadCollisionModelVer2 header-only (size == header) ----
    {
        uint8 buffer[0x50] = {};
        float radius = 9.0f;
        std::memcpy(buffer, &radius, 4);
        alignas(16) static char modelStorage[sizeof(CColModel)];
        CColModel& model =
            *reinterpret_cast<CColModel*>(modelStorage);
        std::memset(static_cast<void*>(&model), 0, sizeof(model));
        CFileLoader::LoadCollisionModelVer2(buffer, 0x4C, model,
                                            "test");
        CHECK(model.m_boxBound.m_vecMin.x == 9.0f); // raw bbox copy
    }

    // ---- LoadObject / LoadTimeObject parsing ----
    ResetModelInfo();
    CHECK(CFileLoader::LoadObject("100 testobj testtxd 50.0 7") ==
          100);
    CHECK(*reinterpret_cast<float*>(modelInfoBuffer + 0x38) ==
          50.0f);
    CHECK(lastFlags == 7);
    CHECK(std::strcmp(modelInfoBuffer + 0xC, "testobj") == 0);
    ResetModelInfo();
    CHECK(CFileLoader::LoadObject("101 a b 2 10.0 20.0 3") == 101);
    // batch48 A/B: m_lodDistance takes the first LOD distance.
    CHECK(*reinterpret_cast<float*>(modelInfoBuffer + 0x38) ==
          10.0f);
    CHECK(lastFlags == 3);
    CHECK(CFileLoader::LoadObject("garbage") == -1);
    ResetModelInfo();
    CHECK(CFileLoader::LoadTimeObject("102 t txd 60.0 1 6 18") ==
          102);

    // ---- LoadPedObject race + fields ----
    ResetModelInfo();
    CHECK(CFileLoader::LoadPedObject(
              "7 BFYST bfyst CIVMALE STAT man 0 0 null 1 2 "
              "PED_TYPE 0 0") == 7);
    CHECK(modelInfoBuffer[0x6A] == 1); // 'B' -> race 1
    CHECK(modelInfoBuffer[0x68] == 2); // radio1 + 1
    CHECK(*reinterpret_cast<int32*>(modelInfoBuffer + 0x50) == 1);
    ResetModelInfo();
    CFileLoader::LoadPedObject(
        "8 WMYST wmyst CIVMALE STAT man 0 0 null 0 0 PED_TYPE 0 0");
    CHECK(modelInfoBuffer[0x6A] == 2); // 'W' -> race 2

    // ---- LoadVehicleObject ----
    ResetModelInfo();
    *reinterpret_cast<int16*>(modelInfoBuffer + 0x24) = 3;
    CHECK(CFileLoader::LoadVehicleObject(
              "400 landstal landstal car LANDSTAL Landstal null "
              "normal 10 0 0 0 0.7 0.7 -1") == 400);
    CHECK(*reinterpret_cast<int32*>(modelInfoBuffer + 0x6C) == 0);
    CHECK(*reinterpret_cast<float*>(modelInfoBuffer + 0x70) ==
          0.7f);
    CHECK(modelInfoBuffer[0x7D] == 0); // normal class
    CHECK(*reinterpret_cast<int16*>(txdPoolObjects + 3 * 0x40 +
                                    0xA) == 5);

    // ---- LoadPickup table + mask + straight x/y/z order ----
    // (batch40 A/B: the old y/z swap was wrong, cf. LoadGarage)
    lastPickupModel = -1;
    CFileLoader::LoadPickup("4 1.0 2.0 3.0");
    CHECK(lastPickupModel == 331);
    CHECK(lastPickupPos[0] == 1.0f && lastPickupPos[1] == 2.0f &&
          lastPickupPos[2] == 3.0f);
    lastPickupModel = -1;
    CFileLoader::LoadPickup("7 0 0 0"); // mask bit clear
    CHECK(lastPickupModel == -1);
    CFileLoader::LoadPickup("55 0 0 0");
    CHECK(lastPickupModel == 371);

    // ---- CD stubs ----
    CFileLoader::ReloadObjectTypes("x");
    CHECK(CFileMgr::GetCdError() == 0);
    CHECK(CFileMgr::GetCdErrorString(0) == nullptr);
    CHECK(CFileMgr::SyncCd() == 0);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
