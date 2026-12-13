// Host tests for BaseModelInfo.cpp (CBaseModelInfo,
// CAtomicModelInfo, CDamageAtomicModelInfo, CLodAtomicModelInfo,
// CTimeInfo). RenderWare and the other external dependencies are
// stubbed with recording fakes; CKeyGen is the real one (linked
// from the gtarev library).
#include <cstdio>
#include <cstring>

#include "../source/game/ModelInfo/BaseModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

struct RwFrame; // incomplete, as in BaseModelInfo.cpp

// --- recording stubs -------------------------------------------------
CCamera TheCamera;
int32 g2dEffectPluginOffset = 0x40;

static int txdAddRefs = 0, txdRemoveRefs = 0, txdFindResult = -1,
           txdAddResult = 7;
class CTxdStore {
public:
    static int32 FindTxdSlot(const char*);
    static int32 AddTxdSlot(const char*, const char*, bool);
    static void AddRef(int32);
    static void RemoveRef(int32);
};
int32 CTxdStore::FindTxdSlot(const char*) { return txdFindResult; }
int32 CTxdStore::AddTxdSlot(const char*, const char*, bool) {
    return txdAddResult;
}
void CTxdStore::AddRef(int32) { txdAddRefs++; }
void CTxdStore::RemoveRef(int32) { txdRemoveRefs++; }

static int animAddRefs = 0, animRemoveRefs = 0;
class CAnimManager {
public:
    static void AddAnimBlockRef(int32);
    static void RemoveAnimBlockRef(int32);
};
void CAnimManager::AddAnimBlockRef(int32) { animAddRefs++; }
void CAnimManager::RemoveAnimBlockRef(int32) { animRemoveRefs++; }

static bool cbpcAttached = false, ccpcAttached = false;
static int cbpcSetups = 0, ccpcSetups = 0, tagSetups = 0;
class CCustomBuildingRenderer {
public:
    static bool IsCBPCPipelineAttached(RpAtomic*);
    static void AtomicSetup(RpAtomic*);
};
bool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*) {
    return cbpcAttached;
}
void CCustomBuildingRenderer::AtomicSetup(RpAtomic*) { cbpcSetups++; }
class CCarFXRenderer {
public:
    static bool IsCCPCPipelineAttached(RpAtomic*);
    static void SetCustomFXAtomicRenderPipelinesVMICB(RpAtomic*, void*);
};
bool CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic*) {
    return ccpcAttached;
}
void CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(RpAtomic*,
                                                          void*) {
    ccpcSetups++;
}
class CTagManager {
public:
    static void SetupAtomic(RpAtomic*);
};
void CTagManager::SetupAtomic(RpAtomic*) { tagSetups++; }

static CBaseModelInfo* modelInfoPtrs[20000] = {};
static char effectStore[8 + 4 * 0x40] = {};
class CModelInfo {
public:
    static CBaseModelInfo** ms_modelInfoPtrs;
    static void* Get2dEffectStore();
};
CBaseModelInfo** CModelInfo::ms_modelInfoPtrs = modelInfoPtrs;
void* CModelInfo::Get2dEffectStore() { return effectStore; }

// Fake RpAtomic storage: frame at +0x08, geometry at +0x30.
struct FakeAtomic {
    char buf[0xA8] = {};
    char geometry[0x80] = {};
    char frame[0xC8] = {};
    int32 pluginCount = 0;
    char pluginEffects[4 * 0x40] = {};
    FakeAtomic() {
        At<void*>(buf, 0x08) = frame;
        At<void*>(buf, 0x30) = geometry;
        At<void*>(geometry, g2dEffectPluginOffset) = &pluginCount;
    }
    RpAtomic* get() { return reinterpret_cast<RpAtomic*>(buf); }
};

static FakeAtomic clonePool[8];
static int cloneCount = 0, atomicDestroys = 0, frameDestroys = 0,
           frameCreates = 0;
RpAtomic* RpAtomicClone(RpAtomic*) {
    return clonePool[cloneCount++].get();
}
void RpAtomicDestroy(RpAtomic*) { atomicDestroys++; }
void RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    At<void*>(atomic, 0x08) = frame;
}
RwFrame* RwFrameCreate() {
    frameCreates++;
    static char frames[8][0xC8];
    static int next = 0;
    std::memset(frames[next], 0, 0xC8);
    return reinterpret_cast<RwFrame*>(frames[next++]);
}
void RwFrameDestroy(RwFrame*) { frameDestroys++; }
static RpAtomic* clumpAtomic = nullptr;
RpAtomic* Get2DEffectAtomic(RpClump*) { return clumpAtomic; }

// CColModel destructor/operator delete stubs (counting only).
static int colModelDestroys = 0, colModelDeletes = 0;
CColModel::~CColModel() { colModelDestroys++; }
void CColModel::operator delete(void*) { colModelDeletes++; }

// Model info with a time info, for FindOtherTimeModel/SetColModel.
class FakeTimeModelInfo : public CAtomicModelInfo {
public:
    CTimeInfo timeInfo;
    CTimeInfo* GetTimeInfo() override { return &timeInfo; }
};

int main() {
    TheCamera.LODDistMultiplier = 1.0f;

    // Ctor + Init.
    CAtomicModelInfo mi;
    CHECK(mi.m_numRefs == 0 && mi.m_txdIndex == -1);
    mi.m_alpha = 123;
    mi.Init();
    CHECK(mi.m_pColModel == nullptr && mi.m_pRwObject == nullptr);
    CHECK(mi.m_numRefs == 0 && mi.m_txdIndex == -1);
    CHECK(mi.m_n2dEffects == -1 && mi.m_dynamicIndex == -1);
    CHECK(mi.m_num2dEffects == 0 && mi.m_flags == 0xC0);
    CHECK(mi.m_lodDistance == 2000.0f);
    CHECK(mi.m_alpha == 123); // Init does not touch alpha
    CHECK(mi.GetModelType() == 1 && mi.GetRwModelType() == 1);
    CHECK(mi.AsAtomicModelInfoPtr() == &mi);
    CHECK(mi.AsDamageAtomicModelInfoPtr() == nullptr);
    CHECK(mi.AsLodAtomicModelInfoPtr() == nullptr);
    CHECK(mi.GetTimeInfo() == nullptr);
    CHECK(mi.GetAnimFileIndex() == static_cast<u_native>(-1));

    // Name/hash/alpha.
    mi.SetModelName("TestModel");
    CHECK(std::strcmp(mi.GetModelName(), "TestModel") == 0);
    CHECK(mi.GetHashKey() == CKeyGen::GetUppercaseKey("TestModel"));
    mi.SetAlpha(0xE0);
    mi.IncreaseAlpha();
    CHECK(mi.GetAlpha() == 0xF0);
    mi.IncreaseAlpha();
    CHECK(mi.GetAlpha() == 0xFF);
    mi.IncreaseAlpha();
    CHECK(mi.GetAlpha() == 0xFF);

    // Flags: base bits, atomic bits, type enum.
    mi.SetDrawLast(1);
    CHECK(mi.GetDrawLast() == 1 && (mi.m_flags & 0x2));
    mi.SetDrawLast(0);
    CHECK(mi.GetDrawLast() == 0);
    CHECK(mi.GetIsBackFaceCulled() == 1 && mi.GetOwnsColModel() == 1);
    mi.SetWetRoadReflection(1);
    mi.SetIsPlantFriendly(1);
    mi.SetDontCollideWithFlyer(1);
    CHECK(mi.GetWetRoadReflection() == 1);
    CHECK(mi.GetIsPlantFriendly() == 1);
    CHECK(mi.GetDontCollideWithFlyer() == 1);
    mi.SetIsTree(1);
    CHECK(mi.GetIsTree() == 1 && mi.GetIsAnyTree() == 1);
    mi.SetIsPalmTree(1);
    CHECK(mi.GetIsTree() == 0 && mi.GetIsPalmTree() == 1);
    mi.SetIsTag(1);
    CHECK(mi.GetIsTag() == 1 && mi.GetIsAnyTree() == 0);
    mi.SetIsCrane(1);
    CHECK(mi.GetIsCrane() == 1 && mi.GetIsTag() == 0);
    mi.SetIsCodeGlass(0); // false leaves the field alone
    CHECK(mi.GetIsCrane() == 1);
    mi.Init();

    // SetupVehicleUpgradeFlags.
    mi.SetupVehicleUpgradeFlags("bnt_bonnet");
    CHECK(mi.GetIsUpgrade() == 1 && mi.GetUpgradeId() == 0);
    CHECK(mi.GetIsReplacementUpgrade() == 0);
    mi.SetupVehicleUpgradeFlags("wg_r_x"); // already set up: no-op
    CHECK(mi.GetUpgradeId() == 0);
    mi.Init();
    mi.m_flags = static_cast<uint16>(mi.m_flags | 0x700);
    mi.SetupVehicleUpgradeFlags("hydralics");
    CHECK(mi.GetUpgradeId() == 16);
    CHECK((mi.m_flags & 0xFF) == 0xC0); // low byte kept, high cleared
    mi.Init();
    mi.SetupVehicleUpgradeFlags("wheel_rim");
    CHECK(mi.GetUpgradeId() == 2 && mi.GetIsReplacementUpgrade() == 1);
    mi.Init();
    mi.m_flags = static_cast<uint16>(mi.m_flags | 0x700);
    mi.SetupVehicleUpgradeFlags("unknown_model");
    CHECK(mi.GetIsUpgrade() == 0 && (mi.m_flags & 0xFF00) == 0);

    // Tex dictionary + refs.
    mi.Init();
    txdFindResult = 42;
    mi.SetTexDictionary("txd", "db");
    CHECK(mi.GetTexDictionary() == 42);
    txdFindResult = -1;
    txdAddResult = 9;
    mi.SetTexDictionary("txd", "db");
    CHECK(mi.GetTexDictionary() == 9);
    mi.AddRef();
    mi.AddRef();
    mi.RemoveRef();
    CHECK(mi.GetNumRefs() == 1);
    CHECK(txdAddRefs == 2 && txdRemoveRefs == 1);
    mi.ClearTexDictionary();
    CHECK(mi.GetTexDictionary() == -1);

    // SetAtomic / DeleteRwObject.
    mi.Init();
    mi.SetTexDictionary("txd", "db"); // slot 9
    FakeAtomic atomicA, atomicB;
    atomicA.pluginCount = 2;
    atomicB.pluginCount = 3;
    cbpcAttached = true;
    mi.SetAtomic(atomicA.get());
    CHECK(mi.GetAtomic() == atomicA.get());
    CHECK(mi.m_num2dEffects == 2);
    CHECK(mi.GetHasBeenPreRendered() == 1);
    CHECK(cbpcSetups == 1 && ccpcSetups == 0);
    cbpcAttached = false;
    ccpcAttached = true;
    mi.SetIsTag(1);
    mi.SetAtomic(atomicB.get()); // replaces: 2 - 2 + 3
    CHECK(mi.m_num2dEffects == 3);
    CHECK(ccpcSetups == 1);
    CHECK(tagSetups == 1); // tag type triggers CTagManager
    mi.DeleteRwObject();
    CHECK(mi.m_pRwObject == nullptr && mi.m_num2dEffects == 0);
    CHECK(atomicDestroys == 1 && frameDestroys == 1);
    mi.DeleteRwObject(); // no-op without an atomic
    CHECK(atomicDestroys == 1);
    ccpcAttached = false;

    // CreateInstance + distance.
    mi.Init();
    CHECK(mi.CreateInstance() == nullptr);
    FakeAtomic atomicC;
    mi.SetAtomic(atomicC.get());
    mi.SetLodDistance(100.0f);
    TheCamera.LODDistMultiplier = 2.0f;
    CHECK(mi.GetLodDistance() == 200.0f);
    CHECK(mi.GetLodDistanceUnscaled() == 100.0f);
    CHECK(mi.GetAtomicFromDistance(150.0f) == atomicC.get());
    CHECK(mi.GetAtomicFromDistance(200.0f) == nullptr);
    CHECK(mi.IsVisibleFromDistance(150.0f));
    TheCamera.LODDistMultiplier = 1.0f;
    RwMatrixTag matrix = {};
    matrix.pos.x = 1.0f;
    matrix.pos.y = 2.0f;
    matrix.pos.z = 3.0f;
    const int refsBefore = mi.GetNumRefs();
    RwObject* instance = mi.CreateInstance(&matrix);
    CHECK(instance != nullptr);
    CHECK(mi.GetNumRefs() == refsBefore); // AddRef/RemoveRef pair
    void* cloneFrame = At<void*>(instance, 0x08);
    CHECK(cloneFrame != nullptr);
    CHECK(At<float>(cloneFrame, 0x20 + 0x30) == 1.0f);
    CHECK(At<float>(cloneFrame, 0x20 + 0x34) == 2.0f);
    CHECK(mi.CreateInstance() != nullptr);

    // 2d effects: store first, then geometry plugin effects.
    mi.Init();
    mi.SetAtomic(atomicC.get()); // pluginCount 0
    atomicC.pluginCount = 2;
    mi.m_num2dEffects = 3; // 1 store + 2 geometry
    C2dEffect* storeEffect = reinterpret_cast<C2dEffect*>(
        effectStore + 8 + 2 * 0x40);
    mi.Add2dEffect(storeEffect); // first: sets m_n2dEffects
    CHECK(mi.m_n2dEffects == 2 && mi.m_num2dEffects == 1);
    mi.m_num2dEffects = 3;
    CHECK(mi.Get2dEffect(0) == storeEffect);
    CHECK(mi.Get2dEffect(1) ==
          reinterpret_cast<C2dEffect*>(&atomicC.pluginCount + 1));
    CHECK(mi.Get2dEffect(2) ==
          reinterpret_cast<C2dEffect*>(
              reinterpret_cast<char*>(&atomicC.pluginCount) + 4 +
              0x40));
    mi.Init2dEffects();
    CHECK(mi.m_n2dEffects == -1 && mi.m_num2dEffects == 0);

    // Col model ownership + shutdown.
    mi.Init();
    static char colBuf[sizeof(CColModel)];
    CColModel* col = reinterpret_cast<CColModel*>(colBuf);
    mi.SetColModel(col, false);
    CHECK(mi.HasColModel() && !mi.DoesItOwnTheColModel());
    mi.DeleteCollisionModel(); // not owned: no delete
    CHECK(colModelDestroys == 0 && mi.m_pColModel == nullptr);
    mi.SetColModel(col, true);
    CHECK(mi.DoesItOwnTheColModel());
    mi.Shutdown();
    CHECK(colModelDestroys == 1 && colModelDeletes == 1);
    CHECK(mi.m_pColModel == nullptr && mi.m_txdIndex == -1);
    CHECK(mi.m_n2dEffects == -1 && mi.m_dynamicIndex == -1);
    CHECK(mi.GetOwnsColModel() == 1);

    // Damage atomic.
    CDamageAtomicModelInfo dmg;
    dmg.Init();
    CHECK(dmg.m_pDamageAtomic == nullptr);
    CHECK(dmg.AsDamageAtomicModelInfoPtr() == &dmg);
    FakeAtomic dmgAtomic, dmgDamaged;
    dmg.SetAtomic(dmgAtomic.get());
    dmg.SetDamagedAtomic(dmgDamaged.get());
    CHECK(dmg.GetDamagedAtomic() == dmgDamaged.get());
    CDamageAtomicModelInfo::SetCreateDamagedVersion(false);
    CHECK(dmg.CreateInstance() != nullptr);
    CDamageAtomicModelInfo::SetCreateDamagedVersion(true);
    const int clonesBefore = cloneCount;
    CHECK(dmg.CreateInstance() ==
          reinterpret_cast<RwObject*>(clonePool[clonesBefore].get()));
    dmg.SetDamagedAtomic(nullptr);
    CHECK(dmg.CreateInstance() == nullptr); // no fallback
    CDamageAtomicModelInfo::SetCreateDamagedVersion(false);
    dmg.SetDamagedAtomic(dmgDamaged.get());
    const int destroysBefore = atomicDestroys;
    dmg.DeleteRwObject(); // damaged + undamaged
    CHECK(atomicDestroys == destroysBefore + 2);
    CHECK(dmg.m_pDamageAtomic == nullptr &&
          dmg.m_pRwObject == nullptr);

    // Lod atomic.
    CLodAtomicModelInfo lod;
    lod.numChildren = 0;
    lod.numChildrenRendered = 0;
    lod.Init();
    CHECK(lod.GetModelType() == 8);
    CHECK(lod.AsLodAtomicModelInfoPtr() == &lod);
    lod.AddLodChild();
    lod.AddLodChild();
    CHECK(lod.GetNumLodChildren() == 2);
    CHECK(!lod.HasLodChildBeenRendered());
    lod.AddLodChildRendered();
    CHECK(lod.HasLodChildBeenRendered());
    lod.Init(); // counters not reset (quirk)
    CHECK(lod.GetNumLodChildren() == 2);
    lod.ResetLodRenderedCounter();
    CHECK(!lod.HasLodChildBeenRendered());

    // Time info.
    CTimeInfo timeInfo;
    timeInfo.SetTimes(20, 6);
    CHECK(timeInfo.GetTimeOn() == 20 && timeInfo.GetTimeOff() == 6);
    timeInfo.SetOtherTimeModel(-1);
    CHECK(timeInfo.GetOtherTimeModel() == -1);
    FakeTimeModelInfo dayModel, nightModel;
    dayModel.Init();
    dayModel.SetModelName("shop_dy");
    nightModel.Init();
    nightModel.SetModelName("shop_nt");
    modelInfoPtrs[100] = &dayModel;
    modelInfoPtrs[101] = &nightModel;
    CTimeInfo* found = timeInfo.FindOtherTimeModel("shop_nt");
    CHECK(found == &dayModel.timeInfo);
    CHECK(timeInfo.GetOtherTimeModel() == 100);
    found = timeInfo.FindOtherTimeModel("shop_dy");
    CHECK(found == &nightModel.timeInfo);
    CHECK(timeInfo.GetOtherTimeModel() == 101);
    CHECK(timeInfo.FindOtherTimeModel("shop") == nullptr);
    CHECK(timeInfo.GetOtherTimeModel() == 101); // unchanged
    CHECK(timeInfo.FindOtherTimeModel("missing_nt") == nullptr);
    CHECK(timeInfo.GetOtherTimeModel() == 101); // unchanged

    // SetColModel shares with the other time model.
    FakeTimeModelInfo timed;
    timed.Init();
    timed.timeInfo.m_otherModel = 100;
    dayModel.m_flags = static_cast<uint16>(dayModel.m_flags | 0x80);
    timed.SetColModel(col, true);
    CHECK(dayModel.m_pColModel == col);
    CHECK(dayModel.GetOwnsColModel() == 0);
    CHECK(timed.GetOwnsColModel() == 1);

    if (failures == 0)
        std::printf("test_base_model_info: PASS\n");
    return failures ? 1 : 0;
}
