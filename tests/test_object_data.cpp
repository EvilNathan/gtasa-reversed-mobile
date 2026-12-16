// Host tests for CObjectData/CObjectInfo (reversed, NOT
// verified on device). Externals already reversed elsewhere
// (CFileMgr, CFileLoader, CModelInfo, FxManager_c/g_fxMan) are
// stubbed weak at the front; no libc/std::/new/delete or
// vtable/typeinfo stubs. CObject is a raw 0x1F8 buffer accessed
// at Object.h offsets (Object.h's partial CObjectInfo collides
// with the full one in ObjectData.h).
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Core/FileLoader.h"
#include "../source/game/Fx/FxManager.h"
#include "../source/game/ModelInfo/ModelInfo.h"
#include "../source/game/Objects/ObjectData.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// ---- recording state / fakes ----
static std::string setDirArg;
static std::string openName, openMode;
static unsigned long long closedFile = 0;
static std::vector<std::string> lines;
static std::size_t linePos = 0;
static std::string fxLookupName;
static char fxSentinel;
alignas(8) static char modelBufs[24][0x48];
static std::map<std::string, char*> modelsByName;
static int modelCount = 0;

static char* MakeModel(const char* name) {
    char* buf = modelBufs[modelCount++];
    std::memset(buf, 0, 0x48);
    At<int16>(buf, 0x2A) = -7; // m_dynamicIndex sentinel
    modelsByName[name] = buf;
    return buf;
}
static int16 DynIndex(char* model) { return At<int16>(model, 0x2A); }

// ---- weak stubs: already reversed elsewhere ----
__attribute__((weak)) void StubSetDir(const char* dir)
    asm("_ZN8CFileMgr6SetDirEPKc");
__attribute__((weak)) void StubSetDir(const char* dir) {
    setDirArg = dir;
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    openName = name;
    openMode = mode;
    return 42;
}
__attribute__((weak)) void CFileMgr::CloseFile(
    unsigned long long file) {
    closedFile = file;
}
__attribute__((weak)) char* CFileLoader::LoadLine(
    unsigned long long) {
    if (linePos >= lines.size()) {
        return nullptr;
    }
    return const_cast<char*>(lines[linePos++].c_str());
}
__attribute__((weak)) CBaseModelInfo* CModelInfo::GetModelInfo(
    const char* name, int32*) {
    auto it = modelsByName.find(name);
    return it == modelsByName.end()
               ? nullptr
               : reinterpret_cast<CBaseModelInfo*>(it->second);
}
__attribute__((weak)) CBaseModelInfo*
    CModelInfo::ms_modelInfoPtrs[20000];
__attribute__((weak)) FxSystemBP_c* FxManager_c::FindFxSystemBP(
    char* name) {
    fxLookupName = name;
    return reinterpret_cast<FxSystemBP_c*>(&fxSentinel);
}
asm(".weak g_fxMan\n.data\ng_fxMan:\n.zero 280\n.text");

static void ResetArray() {
    std::memset(static_cast<void*>(CObjectData::ms_aObjectInfo), 0,
                sizeof(CObjectData::ms_aObjectInfo));
}

int main() {
    char fileName[] = "DATA\\OBJECT.DAT";

    // Presets + partly-written entry 0 tail quirk.
    ResetArray();
    CObjectData::ms_aObjectInfo[0].bExplodes = 7;
    CObjectData::ms_aObjectInfo[0].nFxType = 9;
    lines.clear();
    linePos = 0;
    CObjectData::Initialise(fileName, true); // bool ignored
    CHECK(setDirArg.empty());
    CHECK(openName == "DATA\\OBJECT.DAT");
    CHECK(openMode == "rb");
    CHECK(closedFile == 42);
    const CObjectInfo& p0 = CObjectData::ms_aObjectInfo[0];
    CHECK_F(p0.fMass, 99999.0f);
    CHECK_F(p0.fTurnMass, 99999.0f);
    CHECK_F(p0.fAirResistance, 0.99f);
    CHECK_F(p0.fElasticity, 0.1f);
    CHECK(p0.fBuoyancyConstant == 1599.9841f);
    CHECK_F(p0.field14, 0.0f);
    CHECK_F(p0.fDamageMultiplier, 1.0f);
    CHECK(p0.field1C == 0 && p0.field1D == 0 && p0.field1E == 2);
    CHECK(p0.bExplodes == 7 && p0.nFxType == 9); // tail untouched
    CHECK(CObjectData::ms_aObjectInfo[1].field1D == 0 &&
          CObjectData::ms_aObjectInfo[1].field1E == 0);
    CHECK(CObjectData::ms_aObjectInfo[2].field1D == 4 &&
          CObjectData::ms_aObjectInfo[2].field1E == 2);
    CHECK(CObjectData::ms_aObjectInfo[3].field1D == 4 &&
          CObjectData::ms_aObjectInfo[3].field1E == 0);
    CHECK(CObjectData::ms_aObjectInfo[4].field1D == 5 &&
          CObjectData::ms_aObjectInfo[4].field1E == 2);
    CHECK(CObjectData::ms_aObjectInfo[4].bExplodes == 7);

    // Parsing, dedupe, fast path, unresolved model, '*' stop.
    ResetArray();
    char* modelA = MakeModel("modelA");
    char* modelB = MakeModel("modelB");
    char* modelC = MakeModel("modelC");
    char* modelD = MakeModel("modelD");
    char* modelE = MakeModel("modelE");
    char* modelF = MakeModel("modelF");
    char* modelG = MakeModel("modelG");
    char* modelH = MakeModel("modelH");
    char* modelI = MakeModel("modelI");
    const char* recA =
        "modelA 100 200 0.5 0.2 50 1.5 2 3 6 1 1 2 1 2 3 fxname "
        "0.7 4 5 6 0.9 11 12";
    lines = {
        "; comment",
        "",
        recA,
        // identical record, other model: dedupes onto slot 5
        "modelB 100 200 0.5 0.2 50 1.5 2 3 6 1 1 2 1 2 3 fxname "
        "0.7 4 5 6 0.9 11 12",
        // different mass: new slot 6; fxType 0 = no lookup
        "modelC 101 200 0.5 0.2 50 1.5 2 3 6 1 1 0 1 2 3 none "
        "0.7 4 5 6 0.9 11 12",
        // unresolved model: slot not consumed
        "ghost 555 1 1 1 50 1 1 1 1 1 1 0 0 0 0 none 0 0 0 0 0 "
        "0 0",
        // takes the slot ghost would have used (7)
        "modelD 102 200 0.5 0.2 25 1.5 2 3 6 1 1 0 1 2 3 none "
        "0.7 4 5 6 0.9 11 12",
        // fast path: default-looking head, junk tail
        "modelE 99999 1 9 9 50 9 1 0 4 0 1 0 9 9 9 none 9 9 9 9 "
        "9 9 9",
        "modelF 99999 1 9 9 50 9 1 0 0 5 1 0 9 9 9 none 9 9 9 9 "
        "9 9 9",
        "modelG 99999 1 9 9 50 9 1 0 0 0 1 0 9 9 9 none 9 9 9 9 "
        "9 9 9",
        "modelH 99999 1 9 9 50 9 1 0 4 1 1 0 9 9 9 none 9 9 9 9 "
        "9 9 9",
        "*",
        "modelI 1 1 1 1 50 1 1 1 1 1 1 0 0 0 0 none 0 0 0 0 0 0 0",
    };
    linePos = 0;
    fxLookupName.clear();
    CObjectData::Initialise(fileName, false);
    CHECK(DynIndex(modelA) == 5);
    CHECK(DynIndex(modelB) == 5);
    CHECK(DynIndex(modelC) == 6);
    CHECK(DynIndex(modelD) == 7);
    CHECK(DynIndex(modelE) == 3);
    CHECK(DynIndex(modelF) == 0);
    CHECK(DynIndex(modelG) == 1);
    CHECK(DynIndex(modelH) == 2);
    CHECK(DynIndex(modelI) == -7); // after '*', unread
    const CObjectInfo& a = CObjectData::ms_aObjectInfo[5];
    CHECK_F(a.fMass, 100.0f);
    CHECK_F(a.fTurnMass, 200.0f);
    CHECK_F(a.fAirResistance, 0.5f);
    CHECK_F(a.fElasticity, 0.2f);
    CHECK_F(a.fBuoyancyConstant, 1.6f); // 100*.008*(100/50)
    CHECK_F(a.field14, 1.5f);
    CHECK_F(a.fDamageMultiplier, 2.0f);
    CHECK(a.field1C == 3 && a.field1D == 6 && a.field1E == 1);
    CHECK(a.bExplodes == 1 && a.nFxType == 2);
    CHECK_F(a.vecFxOffset.x, 1.0f);
    CHECK_F(a.vecFxOffset.y, 2.0f);
    CHECK_F(a.vecFxOffset.z, 3.0f);
    CHECK(a.pFxSystemBP ==
          reinterpret_cast<FxSystemBP_c*>(&fxSentinel));
    CHECK(fxLookupName == "fxname");
    CHECK_F(a.fBreakThreshold, 0.7f);
    CHECK_F(a.vecBreak.x, 4.0f);
    CHECK_F(a.vecBreak.y, 5.0f);
    CHECK_F(a.vecBreak.z, 6.0f);
    CHECK_F(a.fBreakArg, 0.9f);
    CHECK(a.field4C == 11 && a.field50 == 12);
    CHECK(CObjectData::ms_aObjectInfo[6].pFxSystemBP == nullptr);
    CHECK_F(CObjectData::ms_aObjectInfo[7].fBuoyancyConstant,
            102.0f * 0.008f * 4.0f);

    // SetObjectData: raw CObject buffer at Object.h offsets.
    alignas(8) static char objBuf[0x1F8];
    alignas(8) static char colBuf[0x38];
    auto& obj = *reinterpret_cast<CObject*>(objBuf);
    char* setter = MakeModel("setter");
    CModelInfo::ms_modelInfoPtrs[100] =
        reinterpret_cast<CBaseModelInfo*>(setter);
    At<void*>(setter, 0x30) = colBuf; // m_pColModel
    At<float>(colBuf, 0x08) = 2.5f;   // m_boxBound.m_vecMin.z

    // index -1: preset 0, hardcoded mass, flags only.
    std::memset(objBuf, 0, sizeof(objBuf));
    At<int16>(setter, 0x2A) = -1;
    At<uint32>(objBuf, 0x64) = 0xFFFFFFFFu;
    At<uint32>(objBuf, 0x1A4) = 0xDEADBEEFu;
    At<uint8>(objBuf, 0x1A8) = 0x55;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<CObjectInfo*>(objBuf, 0x1C4) ==
          &CObjectData::ms_aObjectInfo[0]);
    CHECK_F(At<float>(objBuf, 0xB0), 99999.0f);
    CHECK_F(At<float>(objBuf, 0xB4), 99999.0f);
    CHECK(At<uint32>(objBuf, 0x64) ==
          ((0xFFFFFFFFu & 0xFF7FFFF1u) | 0x8000000Cu));
    CHECK(At<uint32>(objBuf, 0x1A4) == 0xDEADBEEFu);
    CHECK(At<uint8>(objBuf, 0x1A8) == 0x55);

    // Light record, field1D case 6 (parsed slot 5).
    std::memset(objBuf, 0, sizeof(objBuf));
    At<int16>(setter, 0x2A) = 5;
    At<uint32>(objBuf, 0x1A4) = 0xFFFFFFFFu;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<CObjectInfo*>(objBuf, 0x1C4) ==
          &CObjectData::ms_aObjectInfo[5]);
    CHECK_F(At<float>(objBuf, 0xB0), 100.0f);
    CHECK_F(At<float>(objBuf, 0xB4), 200.0f);
    CHECK_F(At<float>(objBuf, 0xBC), 0.5f);
    CHECK_F(At<float>(objBuf, 0xC0), 0.2f);
    CHECK_F(At<float>(objBuf, 0xC4), 1.6f);
    CHECK(At<uint8>(objBuf, 0x1A8) == 3);
    CHECK(At<uint32>(objBuf, 0x64) == 0x20u);
    CHECK(At<uint32>(objBuf, 0x1A4) == 0xFFFF3FFFu);

    // Heavy + field1C 0 + case 9.
    CObjectInfo& heavy = CObjectData::ms_aObjectInfo[10];
    std::memset(static_cast<void*>(&heavy), 0, sizeof(heavy));
    heavy.fMass = 100000.0f;
    heavy.field1C = 0;
    heavy.field1D = 9;
    std::memset(objBuf, 0, sizeof(objBuf));
    At<int16>(setter, 0x2A) = 10;
    At<uint32>(objBuf, 0x64) = 0xFFFFFFFFu;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<uint32>(objBuf, 0x64) ==
          ((((0xFFFFFFFFu & ~0xEu) | 0x8000000Cu) & ~0x82u) |
           0x80u));

    // Heavy + field1C nonzero + case 7 (no bit 31).
    heavy.field1C = 2;
    heavy.field1D = 7;
    std::memset(objBuf, 0, sizeof(objBuf));
    At<uint32>(objBuf, 0x64) = 0xFFFFFFFFu;
    At<uint32>(objBuf, 0x1A4) = 0xFFFFFFFFu;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<uint32>(objBuf, 0x64) ==
          (((0xFFFFFFFFu & ~0xEu) | 0xCu) | 0x2Cu));
    CHECK(At<uint32>(objBuf, 0x1A4) == 0xFFFF7FFFu);

    // Case 8: COM = (0, 0, min.z * 0.8).
    heavy.fMass = 10.0f;
    heavy.field1D = 8;
    std::memset(objBuf, 0, sizeof(objBuf));
    At<float>(objBuf, 0xC8) = 9.0f;
    At<float>(objBuf, 0xCC) = 9.0f;
    At<float>(objBuf, 0xD0) = 9.0f;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<uint32>(objBuf, 0x64) == 0x40u);
    CHECK_F(At<float>(objBuf, 0xC8), 0.0f);
    CHECK_F(At<float>(objBuf, 0xCC), 0.0f);
    CHECK_F(At<float>(objBuf, 0xD0), 2.0f);

    // NaN mass counts as heavy (!(mass < 99998)).
    heavy.fMass = NAN;
    heavy.field1C = 1;
    heavy.field1D = 5; // default: no switch action
    std::memset(objBuf, 0, sizeof(objBuf));
    At<uint32>(objBuf, 0x64) = 0xFFFFFFFFu;
    CObjectData::SetObjectData(100, obj);
    CHECK(At<uint32>(objBuf, 0x64) ==
          ((0xFFFFFFFFu & ~0xEu) | 0xCu));

    if (failures == 0) {
        std::printf("test_object_data: all checks passed\n");
        return 0;
    }
    std::printf("test_object_data: %d failures\n", failures);
    return 1;
}
