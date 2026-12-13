// Host tests for ModelInfo.cpp (CModelInfo +
// CModelInfoAccelerator). BaseModelInfo.cpp, ClumpModelInfo.cpp
// and KeyGen.cpp are linked for real; RenderWare, CFileMgr and
// the not-yet-reversed derived classes (weapon/vehicle/ped) are
// stubbed with recording fakes. Strong definitions here win over
// the weak ones in collision_stubs.cpp at integration time.
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/ModelInfo/ModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- recording stubs -------------------------------------------------
CCamera TheCamera;
int32 g2dEffectPluginOffset = 0x40;

static int txdAddSlotCalls = 0;
static std::string txdLastName, txdLastDb;
class CTxdStore {
public:
    static int32 FindTxdSlot(const char*);
    static int32 AddTxdSlot(const char*, const char*, bool);
    static void AddRef(int32);
    static void RemoveRef(int32);
};
int32 CTxdStore::FindTxdSlot(const char*) { return -1; }
int32 CTxdStore::AddTxdSlot(const char* name, const char* db, bool) {
    txdAddSlotCalls++;
    txdLastName = name;
    txdLastDb = db;
    return 7;
}
void CTxdStore::AddRef(int32) {}
void CTxdStore::RemoveRef(int32) {}

class CAnimBlock;
class CAnimBlendHierarchy;
class CAnimManager {
public:
    static void AddAnimBlockRef(int32);
    static void RemoveAnimBlockRef(int32);
    static void* GetAnimation(uint32, const CAnimBlock*);
    static void BlendAnimation(RpClump*, CAnimBlendHierarchy*, int32,
                               float);
    static int32 GetAnimationBlockIndex(const char*);
};
void CAnimManager::AddAnimBlockRef(int32) {}
void CAnimManager::RemoveAnimBlockRef(int32) {}
void* CAnimManager::GetAnimation(uint32, const CAnimBlock*) {
    return nullptr;
}
void CAnimManager::BlendAnimation(RpClump*, CAnimBlendHierarchy*,
                                  int32, float) {}
int32 CAnimManager::GetAnimationBlockIndex(const char*) { return -1; }
alignas(16) char stub_ms_aAnimBlocks[0x1000]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");

bool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*) {
    return false;
}
void CCustomBuildingRenderer::AtomicSetup(RpAtomic*) {}
bool CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic*) { return false; }
void CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic*) {}
void stub_SetAtomicRenderPipelinesVMICB(RpAtomic*, void*)
    asm("_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv");
void stub_SetAtomicRenderPipelinesVMICB(RpAtomic*, void*) {}
void stub_SetupAtomic(RpAtomic*) asm("_ZN11CTagManager11SetupAtomicEP8RpAtomic");
void stub_SetupAtomic(RpAtomic*) {}

void CVisibilityPlugins::SetClumpModelInfo(RpClump*, CClumpModelInfo*) {}
void CVisibilityPlugins::SetAtomicRenderCallback(
    RpAtomic*, RpAtomic* (*)(RpAtomic*)) {}
unsigned long long CVisibilityPlugins::GetFrameHierarchyId(RwFrame*) {
    return 0;
}
void CVisibilityPlugins::SetFrameHierarchyId(RwFrame*,
                                             unsigned long long) {}

static int rwTextureDestroyCalls = 0, rpAtomicDestroyCalls = 0,
           rwFrameDestroyCalls = 0, rpAtomicSetFrameCalls = 0,
           memoryFreeCalls = 0;
static void* lastSetFrameArg = reinterpret_cast<void*>(1);
void RwTextureDestroy(RwTexture*) { rwTextureDestroyCalls++; }
void RpAtomicDestroy(RpAtomic*) { rpAtomicDestroyCalls++; }
void RwFrameDestroy(RwFrame*) { rwFrameDestroyCalls++; }
void RpAtomicSetFrame(RpAtomic*, RwFrame* frame) {
    rpAtomicSetFrameCalls++;
    lastSetFrameArg = frame;
}
RpAtomic* RpAtomicClone(RpAtomic*) { return nullptr; }
RwFrame* RwFrameCreate() { return nullptr; }
RpAtomic* Get2DEffectAtomic(RpClump*) { return nullptr; }
RpAtomic* GetFirstAtomic(RpClump*) { return nullptr; }
const char* GetFrameNodeName(RwFrame*) { return ""; }
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump*) { return nullptr; }
RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame*) { return nullptr; }
RpClump* RpClumpClone(RpClump*) { return nullptr; }
void RpClumpDestroy(RpClump*) {}
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*)(RpAtomic*, void*), void*) {
    return clump;
}
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*)(RwFrame*, void*), void*) {
    return frame;
}
extern "C" {
RpSkin* RpSkinGeometryGetSkin(void*) { return nullptr; }
float* RpSkinGetVertexBoneWeights(RpSkin*) { return nullptr; }
void RpSkinAtomicSetHAnimHierarchy(RpAtomic*, RpHAnimHierarchy*) {}
}
void RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*,
                                      RtAnimAnimation*) {}
void RpAnimBlendClumpInit(RpClump*) {}
RpHAnimAnimation* RpAnimBlendCreateAnimationForHierarchy(
    RpHAnimHierarchy*) {
    return nullptr;
}
void CMemoryMgr::Free(void*) { memoryFreeCalls++; }

// CColModel dtor/operator delete (counting only; never called on
// the dummy models because Initialise passes owns=false).
CColModel::~CColModel() {}
void CColModel::operator delete(void*) {}

// CTempColModels dummy col models: plain buffers, only their
// addresses are handed to SetColModel.
alignas(16) char stub_colDoor[0x38]
    asm("_ZN14CTempColModels16ms_colModelDoor1E");
alignas(16) char stub_colBumper[0x38]
    asm("_ZN14CTempColModels18ms_colModelBumper1E");
alignas(16) char stub_colPanel[0x38]
    asm("_ZN14CTempColModels17ms_colModelPanel1E");
alignas(16) char stub_colBonnet[0x38]
    asm("_ZN14CTempColModels18ms_colModelBonnet1E");
alignas(16) char stub_colBoot[0x38]
    asm("_ZN14CTempColModels16ms_colModelBoot1E");
alignas(16) char stub_colWheel[0x38]
    asm("_ZN14CTempColModels17ms_colModelWheel1E");
alignas(16) char stub_colBody1[0x38]
    asm("_ZN14CTempColModels20ms_colModelBodyPart1E");
alignas(16) char stub_colBody2[0x38]
    asm("_ZN14CTempColModels20ms_colModelBodyPart2E");

// Fake CFileMgr file system: name -> byte content.
static std::map<std::string, std::vector<char>> fakeFiles;
struct FakeFile {
    std::string name;
    bool writing;
};
unsigned long long CFileMgr::OpenFile(const char* name, const char*) {
    if (!fakeFiles.count(name))
        return 0;
    return reinterpret_cast<unsigned long long>(
        new FakeFile{name, false});
}
unsigned long long CFileMgr::OpenFileForWriting(const char* name) {
    return reinterpret_cast<unsigned long long>(
        new FakeFile{name, true});
}
void CFileMgr::Write(unsigned long long file, char* data, int32 size) {
    FakeFile* f = reinterpret_cast<FakeFile*>(
        static_cast<uintptr_t>(file));
    fakeFiles[f->name].assign(data, data + size);
}
void CFileMgr::CloseFile(unsigned long long file) {
    delete reinterpret_cast<FakeFile*>(static_cast<uintptr_t>(file));
}
int32 OS_FileRead(void* file, void* data, int32 size) {
    FakeFile* f = static_cast<FakeFile*>(file);
    const std::vector<char>& content = fakeFiles[f->name];
    const int32 n = static_cast<int32>(content.size()) < size
                        ? static_cast<int32>(content.size())
                        : size;
    std::memcpy(data, content.data(), n);
    return n;
}

// Not-yet-reversed derived classes: minimal bodies matching the
// observed Init/GetModelType behaviour (see ModelInfo.h).
CWeaponModelInfo::~CWeaponModelInfo() {}
void CWeaponModelInfo::Init() {
    CClumpModelInfo::Init();
    m_weaponInfo = 0;
}
uint8 CWeaponModelInfo::GetModelType() { return 4; }
void CWeaponModelInfo::SetClump(RpClump*) {}

CVehicleModelInfo::CVehicleModelInfo() {}
CVehicleModelInfo::~CVehicleModelInfo() {}
void CVehicleModelInfo::Init() {
    CClumpModelInfo::Init();
    m_vehicleType = -1;
}
uint8 CVehicleModelInfo::GetModelType() { return 6; }
void CVehicleModelInfo::SetClump(RpClump*) {}
void CVehicleModelInfo::DeleteRwObject() {}

CPedModelInfo::~CPedModelInfo() {}
uint8 CPedModelInfo::GetModelType() { return 7; }
void CPedModelInfo::SetClump(RpClump*) {}
void CPedModelInfo::DeleteRwObject() {}

// --- tests -----------------------------------------------------------

static void TestInitialiseAndAdd() {
    CModelInfo::Initialise();
    for (int32 id = 374; id <= 381; id++) {
        CBaseModelInfo* m = CModelInfo::ms_modelInfoPtrs[id];
        CHECK(m != nullptr);
        CHECK(m->GetModelType() == 1);
        CHECK(m->m_lodDistance == 80.0f);
        CHECK(m->m_pColModel != nullptr);
        CHECK(m->m_txdIndex == 7);
        CHECK((m->m_flags & 0x80) == 0); // owns=false
    }
    CHECK(CModelInfo::ms_modelInfoPtrs[373] == nullptr);
    CHECK(CModelInfo::ms_modelInfoPtrs[382] == nullptr);
    CHECK(reinterpret_cast<char*>(CModelInfo::ms_modelInfoPtrs[375]) -
              reinterpret_cast<char*>(
                  CModelInfo::ms_modelInfoPtrs[374]) ==
          0x48);
    CHECK(CModelInfo::ms_modelInfoPtrs[374]->m_pColModel ==
          reinterpret_cast<CColModel*>(stub_colDoor));
    CHECK(CModelInfo::ms_modelInfoPtrs[381]->m_pColModel ==
          reinterpret_cast<CColModel*>(stub_colBody2));
    CHECK(txdAddSlotCalls == 8);
    CHECK(txdLastName == "generic" && txdLastDb == "txd");

    CAtomicModelInfo* atomic = CModelInfo::AddAtomicModel(1000);
    CHECK(CModelInfo::ms_modelInfoPtrs[1000] == atomic);
    CHECK(reinterpret_cast<char*>(atomic) -
              reinterpret_cast<char*>(
                  CModelInfo::ms_modelInfoPtrs[381]) ==
          0x48);
    CHECK(atomic->m_lodDistance == 2000.0f); // Init ran

    CHECK(CModelInfo::AddDamageAtomicModel(1001)->GetModelType() == 1);
    CHECK(CModelInfo::AddLodAtomicModel(1002)->GetModelType() == 8);
    CTimeModelInfo* time = CModelInfo::AddTimeModel(1003);
    CHECK(time->GetModelType() == 3);
    CHECK(time->GetTimeInfo() == &time->m_time);
    CLodTimeModelInfo* lodTime = CModelInfo::AddLodTimeModel(1004);
    CHECK(lodTime->GetModelType() == 3);
    CHECK(lodTime->GetTimeInfo() == &lodTime->m_time);
    CWeaponModelInfo* weapon = CModelInfo::AddWeaponModel(1005);
    CHECK(weapon->GetModelType() == 4);
    CHECK(weapon->m_weaponInfo == 0);
    CHECK(CModelInfo::AddClumpModel(1006)->GetModelType() == 5);
    CVehicleModelInfo* vehicle = CModelInfo::AddVehicleModel(1007);
    CHECK(vehicle->GetModelType() == 6);
    CHECK(vehicle->m_vehicleType == -1);
    CHECK(CModelInfo::AddPedModel(1008)->GetModelType() == 7);
    for (int32 id = 1001; id <= 1008; id++)
        CHECK(CModelInfo::ms_modelInfoPtrs[id] != nullptr);
}

static CVehicleModelInfo* g_vehicle;

static void TestLookup() {
    g_vehicle = CModelInfo::AddVehicleModel(411);
    g_vehicle->SetModelName("landstal");
    CAtomicModelInfo* other = CModelInfo::AddAtomicModel(500);
    other->SetModelName("admiral");

    int32 id = -777;
    CModelInfo::ms_lastPositionSearched = 0;
    CHECK(CModelInfo::GetModelInfo("LANDSTAL", &id) == g_vehicle);
    CHECK(id == 411);
    CHECK(CModelInfo::ms_lastPositionSearched == 411);

    // Backward scan from a cursor past the target.
    CModelInfo::ms_lastPositionSearched = 19999;
    id = -777;
    CHECK(CModelInfo::GetModelInfo("admiral", &id) == other);
    CHECK(id == 500);

    // Miss: id and cursor untouched.
    CModelInfo::ms_lastPositionSearched = 123;
    id = -777;
    CHECK(CModelInfo::GetModelInfo("nosuchmodel", &id) == nullptr);
    CHECK(id == -777);
    CHECK(CModelInfo::ms_lastPositionSearched == 123);
    CHECK(CModelInfo::GetModelInfo("nosuchmodel", nullptr) == nullptr);

    // UInt16 variant: miss writes 0.
    uint16 id16 = 999;
    CHECK(CModelInfo::GetModelInfoUInt16("nosuchmodel", &id16) ==
          nullptr);
    CHECK(id16 == 0);
    CHECK(CModelInfo::GetModelInfoUInt16("landstal", &id16) ==
          g_vehicle);
    CHECK(id16 == 411);

    // Ranged lookup, inclusive bounds, no cursor update.
    CModelInfo::ms_lastPositionSearched = 123;
    CHECK(CModelInfo::GetModelInfo("landstal", 411, 411) == g_vehicle);
    CHECK(CModelInfo::GetModelInfo("landstal", 412, 900) == nullptr);
    CHECK(CModelInfo::GetModelInfo("landstal", 900, 412) == nullptr);
    CHECK(CModelInfo::ms_lastPositionSearched == 123);

    // Hash-key lookup.
    id = -777;
    CHECK(CModelInfo::GetModelInfoFromHashKey(
              CKeyGen::GetUppercaseKey("landstal"), &id) == g_vehicle);
    CHECK(id == 411);
    id = -777;
    CHECK(CModelInfo::GetModelInfoFromHashKey(0xDEADBEEF, &id) ==
          nullptr);
    CHECK(id == -777);
}

static void TestIsVehicle() {
    struct Case {
        int32 type;
        Bool8 (*fn)(int32);
    };
    const Case cases[] = {
        {0, &CModelInfo::IsCarModel},
        {1, &CModelInfo::IsMonsterTruckModel},
        {2, &CModelInfo::IsQuadBikeModel},
        {3, &CModelInfo::IsHeliModel},
        {4, &CModelInfo::IsPlaneModel},
        {5, &CModelInfo::IsBoatModel},
        {6, &CModelInfo::IsTrainModel},
        {8, &CModelInfo::IsFakePlaneModel},
        {9, &CModelInfo::IsBikeModel},
        {10, &CModelInfo::IsBmxModel},
        {11, &CModelInfo::IsTrailerModel},
    };
    for (const Case& c : cases) {
        g_vehicle->m_vehicleType = c.type;
        CHECK(c.fn(411) == 1);
        CHECK(CModelInfo::IsVehicleModelType(411) == c.type);
        for (const Case& other : cases)
            if (other.type != c.type)
                CHECK(other.fn(411) == 0);
    }
    // Non-vehicle and empty slots.
    CHECK(CModelInfo::IsCarModel(500) == 0);
    CHECK(CModelInfo::IsCarModel(9999) == 0);
    CHECK(CModelInfo::IsVehicleModelType(500) == -1);
    CHECK(CModelInfo::IsVehicleModelType(9999) == -1);
    CHECK(CModelInfo::IsVehicleModelType(20000) == -1);
}

static void TestAccelerator() {
    // Recording run: no file yet.
    CModelInfoAccelerator acc;
    CHECK(acc.m_pArrayModelInfoIds == nullptr);
    CHECK(acc.m_nModelInfosAdded == 0);
    CHECK(!acc.m_bHasRun && !acc.m_bFileFound);
    CHECK(acc.m_FileName[0] == '\0');

    char name[] = "accel.dat";
    acc.Begin(name);
    CHECK(!acc.m_bFileFound);
    CHECK(acc.m_pArrayModelInfoIds != nullptr);
    CHECK(std::strcmp(acc.m_FileName, "accel.dat") == 0);

    CBaseModelInfo* info = nullptr;
    int32 id = -777;
    char landstal[] = "landstal";
    acc.GetEntry(&info, &id, landstal);
    CHECK(info == g_vehicle);
    CHECK(id == 411);
    CHECK(acc.m_pArrayModelInfoIds[0] == 411);

    id = -777;
    char nosuch[] = "nosuchmodel";
    acc.GetEntry(&info, &id, nosuch);
    CHECK(info == nullptr);
    CHECK(id == -777); // untouched on a miss
    CHECK(acc.m_pArrayModelInfoIds[1] == 0xFFFF);

    acc.AddModelInfoId(500);
    CHECK(acc.m_nModelInfosAdded == 3);

    acc.EndOfLoadPhase(); // writes the file, frees the array
    CHECK(acc.m_pArrayModelInfoIds == nullptr);
    CHECK(fakeFiles["accel.dat"].size() == 0xA08C);
    const uint16* written =
        reinterpret_cast<const uint16*>(fakeFiles["accel.dat"].data());
    CHECK(written[0] == 411 && written[1] == 0xFFFF &&
          written[2] == 500);

    // Replay run: file found, ids resolve by position.
    CModelInfoAccelerator acc2;
    acc2.Begin(name);
    CHECK(acc2.m_bFileFound);
    id = -777;
    acc2.GetEntry(&info, &id, landstal);
    CHECK(info == g_vehicle);
    CHECK(id == 411);
    id = -777;
    acc2.GetEntry(&info, &id, nosuch); // recorded 0xFFFF
    CHECK(info == nullptr);
    CHECK(id == -777);
    // Third entry is id 500 ("admiral") but the name mismatches.
    id = -777;
    acc2.GetEntry(&info, &id, landstal);
    CHECK(info == nullptr);
    CHECK(id == -777);
    CHECK(acc2.m_nModelInfosAdded == 3);
    acc2.EndOfLoadPhase(); // file found: no rewrite, array freed
    CHECK(acc2.m_pArrayModelInfoIds == nullptr);
    CHECK(reinterpret_cast<const uint16*>(
              fakeFiles["accel.dat"].data())[0] == 411);

    // GetModelInfoFast against an empty slot.
    CModelInfoAccelerator acc3;
    acc3.AllocModelInfoIds();
    acc3.AddModelInfoId(9999); // empty slot
    acc3.m_nModelInfosAdded = 0;
    id = -777;
    CHECK(CModelInfo::GetModelInfoFast(&acc3, "landstal", &id) ==
          nullptr);
    CHECK(id == -777);
    acc3.FreeModelInfoIds();
    CHECK(acc3.m_pArrayModelInfoIds == nullptr);
    acc3.FreeModelInfoIds(); // double free is a no-op

    // End() operates on the global, not on this (quirk).
    gModelInfoAccelerator.Init();
    gModelInfoAccelerator.AllocModelInfoIds();
    gModelInfoAccelerator.m_bFileFound = true; // suppress write
    CModelInfoAccelerator acc4;
    char other[] = "other.dat";
    acc4.End(other);
    CHECK(acc4.m_bHasRun);
    CHECK(gModelInfoAccelerator.m_pArrayModelInfoIds == nullptr);
    // Second End is a no-op; Begin still copies the name but
    // does not allocate once m_bHasRun.
    gModelInfoAccelerator.AllocModelInfoIds();
    acc4.End(other);
    CHECK(gModelInfoAccelerator.m_pArrayModelInfoIds != nullptr);
    acc4.Begin(other);
    CHECK(std::strcmp(acc4.m_FileName, "other.dat") == 0);
    CHECK(acc4.m_pArrayModelInfoIds == nullptr);
    gModelInfoAccelerator.FreeModelInfoIds();
}

static void* AttrPtr(C2dEffect& e, int offset) {
    return *reinterpret_cast<void**>(e.attr + offset);
}
static void SetAttrPtr(C2dEffect& e, int offset, void* p) {
    *reinterpret_cast<void**>(e.attr + offset) = p;
}

static void TestReInitAndShutDown() {
    CStore<C2dEffect, 100>& store = CModelInfo::Get2dEffectStore();
    store.m_count = 3;
    g_vehicle->m_num2dEffects = 3;
    g_vehicle->m_n2dEffects = 2;
    CModelInfo::ReInit2dEffects();
    CHECK(store.m_count == 0);
    CHECK(g_vehicle->m_num2dEffects == 0);
    CHECK(g_vehicle->m_n2dEffects == -1);

    // Type 0: two textures destroyed and nulled.
    store.m_count = 3;
    C2dEffect& light = store.m_items[0];
    light.m_type = 0;
    SetAttrPtr(light, 0x20, reinterpret_cast<void*>(0x1000));
    SetAttrPtr(light, 0x28, reinterpret_cast<void*>(0x2000));
    // Type 7: heap block freed, atomic + frame destroyed.
    C2dEffect& sign = store.m_items[1];
    sign.m_type = 7;
    alignas(16) static char fakeAtomic[0x40];
    *reinterpret_cast<void**>(fakeAtomic + 0x08) =
        reinterpret_cast<void*>(0x3000); // frame
    SetAttrPtr(sign, 0x18, reinterpret_cast<void*>(0x4000));
    SetAttrPtr(sign, 0x20, fakeAtomic);
    // Other types are left alone.
    C2dEffect& other = store.m_items[2];
    other.m_type = 1;
    SetAttrPtr(other, 0x20, reinterpret_cast<void*>(0x5000));

    CBaseModelInfo* firstAtomic = CModelInfo::ms_modelInfoPtrs[374];
    CModelInfo::ms_lastPositionSearched = 411;
    CModelInfo::ShutDown();

    CHECK(rwTextureDestroyCalls == 2);
    CHECK(AttrPtr(light, 0x20) == nullptr);
    CHECK(AttrPtr(light, 0x28) == nullptr);
    CHECK(memoryFreeCalls == 1);
    CHECK(AttrPtr(sign, 0x18) == nullptr);
    CHECK(rpAtomicSetFrameCalls == 1);
    CHECK(lastSetFrameArg == nullptr);
    CHECK(rwFrameDestroyCalls == 1);
    CHECK(rpAtomicDestroyCalls == 1);
    CHECK(AttrPtr(sign, 0x20) == nullptr);
    CHECK(AttrPtr(other, 0x20) == reinterpret_cast<void*>(0x5000));

    // Counts reset, ptrs and cursor not cleared.
    CHECK(store.m_count == 0);
    CHECK(CModelInfo::ms_modelInfoPtrs[374] == firstAtomic);
    CHECK(CModelInfo::ms_lastPositionSearched == 411);
    CHECK(CModelInfo::AddAtomicModel(600) ==
          static_cast<CAtomicModelInfo*>(firstAtomic));
    CHECK(CModelInfo::AddVehicleModel(601) ==
          CModelInfo::ms_modelInfoPtrs[1007]);

    CModelInfo::PrintModelInfoStoreUsage(); // empty, must not crash
}

int main() {
    TestInitialiseAndAdd();
    TestLookup();
    TestIsVehicle();
    TestAccelerator();
    TestReInitAndShutDown();
    if (failures == 0)
        std::printf("test_model_info: all checks passed\n");
    return failures ? 1 : 0;
}
