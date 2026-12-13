#include "BaseModelInfo.h"

#include <cstdint>
#include <cstring>

// Bodies from the arm64 disassembly at 0x45AA6C..0x45B71C and
// 0x45BF6C..0x45BF80 of the locked target. Quirks of the
// original are kept and noted.
//
// External dependencies, not yet reversed in this repo; declared
// here only so these classes link (addresses TERAMATI via
// PLT/GOT). CCustomBuildingRenderer/CCarFXRenderer are also
// declared in ClumpModelInfo.h (with a different CCarFXRenderer
// method set) and CAnimManager in Animation/AnimManager.h,
// which cannot be included here yet (CMemoryMgr redefinition
// via ColModel.h); dedupe when those land.
//   CTxdStore::FindTxdSlot  _ZN9CTxdStore11FindTxdSlotEPKc @ 0x6F8EA0
//   CTxdStore::AddTxdSlot   _ZN9CTxdStore10AddTxdSlotEPKcS1_b
//     @ 0x6F8A68
//   CTxdStore::AddRef       _ZN9CTxdStore6AddRefEi    @ 0x6F9068
//   CTxdStore::RemoveRef    _ZN9CTxdStore9RemoveRefEi @ 0x6F91C4
//   CAnimManager::AddAnimBlockRef
//     _ZN12CAnimManager15AddAnimBlockRefEi @ 0x4688B4
//   CAnimManager::RemoveAnimBlockRef
//     _ZN12CAnimManager18RemoveAnimBlockRefEi @ 0x4688D4
//   CCustomBuildingRenderer::IsCBPCPipelineAttached @ 0x38B5A8
//   CCustomBuildingRenderer::AtomicSetup            @ 0x38B550
//   CCarFXRenderer::IsCCPCPipelineAttached          @ 0x38B238
//   CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB
//     @ 0x38B214
//   CTagManager::SetupAtomic _ZN11CTagManager11SetupAtomicEP8RpAtomic
//     @ 0x4312DC
//   CModelInfo::ms_modelInfoPtrs
//     _ZN10CModelInfo16ms_modelInfoPtrsE @ 0xB666E0
//   CModelInfo::Get2dEffectStore
//     _ZN10CModelInfo16Get2dEffectStoreEv @ 0x45CC74
//   RpAtomicClone    _Z13RpAtomicCloneP8RpAtomic    @ 0x2BA76C
//   RpAtomicDestroy  _Z15RpAtomicDestroyP8RpAtomic  @ 0x2BA534
//   RpAtomicSetFrame _Z16RpAtomicSetFrameP8RpAtomicP7RwFrame
//     @ 0x2BA5C8
//   RwFrameCreate    _Z13RwFrameCreatev             @ 0x26F9E0
//   RwFrameDestroy   _Z14RwFrameDestroyP7RwFrame    @ 0x26FD08
//   Get2DEffectAtomic _Z17Get2DEffectAtomicP7RpClump @ 0x6F50CC
//   g2dEffectPluginOffset (int32)                   @ 0xCC0A00

struct RwFrame; // RenderWare, incomplete here

class CTxdStore {
public:
    static int32 FindTxdSlot(const char* name);
    static int32 AddTxdSlot(const char* name, const char* dbName,
                            bool unknown);
    static void AddRef(int32 slot);
    static void RemoveRef(int32 slot);
};

class CAnimManager {
public:
    static void AddAnimBlockRef(int32 block);
    static void RemoveAnimBlockRef(int32 block);
};

class CCustomBuildingRenderer {
public:
    static bool IsCBPCPipelineAttached(RpAtomic* atomic);
    static void AtomicSetup(RpAtomic* atomic);
};

class CCarFXRenderer {
public:
    static bool IsCCPCPipelineAttached(RpAtomic* atomic);
    static void SetCustomFXAtomicRenderPipelinesVMICB(
        RpAtomic* atomic, void* data);
};

class CTagManager {
public:
    static void SetupAtomic(RpAtomic* atomic);
};

class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
    static void* Get2dEffectStore();
};

RpAtomic* RpAtomicClone(RpAtomic* atomic);
void RpAtomicDestroy(RpAtomic* atomic);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
RwFrame* RwFrameCreate();
void RwFrameDestroy(RwFrame* frame);
RpAtomic* Get2DEffectAtomic(RpClump* clump);
extern int32 g2dEffectPluginOffset;

namespace {

// RpAtomic field offsets (DWARF baclump.h): object.frame +0x08,
// geometry +0x30.
RwFrame* AtomicFrame(RpAtomic* atomic) {
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(atomic) + 0x08);
}
void* AtomicGeometry(RpAtomic* atomic) {
    return *reinterpret_cast<void**>(
        reinterpret_cast<char*>(atomic) + 0x30);
}

// 2d-effect count in the geometry plugin data, 0 when there is
// no plugin data (TERAMATI in SetAtomic/DeleteRwObject).
int32 Count2dEffects(RpAtomic* atomic) {
    const void* plugin = *reinterpret_cast<void* const*>(
        static_cast<const char*>(AtomicGeometry(atomic)) +
        g2dEffectPluginOffset);
    return plugin ? *static_cast<const int32*>(plugin) : 0;
}

void SetupPipelines(RpAtomic* atomic) {
    if (CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic))
        CCustomBuildingRenderer::AtomicSetup(atomic);
    else if (CCarFXRenderer::IsCCPCPipelineAttached(atomic))
        CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(
            atomic, nullptr);
}

// Clone + fresh frame; with a matrix, its 0x40 bytes land in
// frame->modelling (+0x20) before RpAtomicSetFrame (TERAMATI).
RwObject* CloneAtomic(RpAtomic* atomic, RwMatrixTag* matrix) {
    RpAtomic* clone = RpAtomicClone(atomic);
    RwFrame* frame = RwFrameCreate();
    if (matrix)
        std::memcpy(reinterpret_cast<char*>(frame) + 0x20, matrix,
                    sizeof(RwMatrixTag));
    RpAtomicSetFrame(clone, frame);
    return reinterpret_cast<RwObject*>(clone);
}

} // namespace

// --- CTimeInfo ---------------------------------------------------

CTimeInfo* CTimeInfo::FindOtherTimeModel(const char* name) {
    // 24-byte stack buffer, strcpy unchecked (TERAMATI).
    char nameCopy[24];
    std::strcpy(nameCopy, name);
    char* suffix = std::strstr(nameCopy, "_nt");
    if (suffix) {
        std::memcpy(suffix, "_dy", 4); // includes the NUL
    } else {
        suffix = std::strstr(nameCopy, "_dy");
        if (!suffix)
            return nullptr;
        std::memcpy(suffix, "_nt", 4);
    }
    const uint32 key = CKeyGen::GetUppercaseKey(nameCopy);
    for (int32 i = 0; i < 20000; i++) {
        CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[i];
        if (!modelInfo)
            continue;
        CTimeInfo* timeInfo = modelInfo->GetTimeInfo();
        if (!timeInfo)
            continue;
        if (modelInfo->m_hashKey == key) {
            m_otherModel = static_cast<int16>(i);
            return timeInfo;
        }
    }
    return nullptr; // m_otherModel left unchanged (TERAMATI)
}

// --- CBaseModelInfo ----------------------------------------------

CBaseModelInfo::CBaseModelInfo() : m_numRefs(0), m_txdIndex(-1) {}

CAtomicModelInfo* CBaseModelInfo::AsAtomicModelInfoPtr() {
    return nullptr;
}
CDamageAtomicModelInfo* CBaseModelInfo::AsDamageAtomicModelInfoPtr() {
    return nullptr;
}
CLodAtomicModelInfo* CBaseModelInfo::AsLodAtomicModelInfoPtr() {
    return nullptr;
}
CTimeInfo* CBaseModelInfo::GetTimeInfo() { return nullptr; }
void CBaseModelInfo::SetAnimFile(const char*) {}
void CBaseModelInfo::ConvertAnimFileIndex() {}
u_native CBaseModelInfo::GetAnimFileIndex() {
    return static_cast<u_native>(-1);
}

void CBaseModelInfo::Init() {
    // m_hashKey, m_modelName and m_alpha are not touched
    // (TERAMATI).
    m_pColModel = nullptr;
    m_num2dEffects = 0;
    m_pRwObject = nullptr;
    m_numRefs = 0;
    m_txdIndex = -1;
    m_n2dEffects = -1;
    m_dynamicIndex = -1;
    m_lodDistance = 2000.0f;
    m_flags = 0xC0; // backFaceCulled + ownsColModel
}

void CBaseModelInfo::Shutdown() {
    DeleteRwObject();
    if (m_pColModel && (m_flags & 0x80))
        delete m_pColModel;
    m_pColModel = nullptr;
    m_num2dEffects = 0;
    m_flags = static_cast<uint16>(m_flags | 0x80);
    m_n2dEffects = -1;
    m_dynamicIndex = -1;
    m_txdIndex = -1;
}

void CBaseModelInfo::DeleteCollisionModel() {
    if (m_pColModel && (m_flags & 0x80))
        delete m_pColModel;
    m_pColModel = nullptr;
}

void CBaseModelInfo::SetColModel(CColModel* colModel, bool owns) {
    SetOwnsColModel(owns);
    m_pColModel = colModel;
    if (owns) {
        // Share with the other time model, which does not own
        // it. Neither pointer is null-checked (TERAMATI).
        CTimeInfo* timeInfo = GetTimeInfo();
        if (timeInfo && timeInfo->m_otherModel != -1) {
            CBaseModelInfo* other =
                CModelInfo::ms_modelInfoPtrs[timeInfo->m_otherModel];
            other->m_pColModel = colModel;
            other->m_flags =
                static_cast<uint16>(other->m_flags & ~0x80u);
        }
    }
}

void CBaseModelInfo::Init2dEffects() {
    m_n2dEffects = -1;
    m_num2dEffects = 0;
}

C2dEffect* CBaseModelInfo::Get2dEffect(int32 index) {
    const int32 numEffects = m_num2dEffects;
    void* geometry = nullptr;
    if (GetRwModelType() == 1 && m_pRwObject) {
        geometry = AtomicGeometry(
            reinterpret_cast<RpAtomic*>(m_pRwObject));
    } else if (GetRwModelType() == 2 && m_pRwObject) {
        RpAtomic* atomic = Get2DEffectAtomic(
            reinterpret_cast<RpClump*>(m_pRwObject));
        if (atomic)
            geometry = AtomicGeometry(atomic);
    }
    // Store effects come first, geometry-plugin effects after.
    // With no geometry and index >= numEffects the original
    // still loads the plugin pointer through the null geometry
    // and crashes; that path is kept as-is (TERAMATI 0x45B68C).
    if (geometry || numEffects <= index) {
        void* plugin = *reinterpret_cast<void* const*>(
            static_cast<const char*>(geometry) +
            g2dEffectPluginOffset);
        const int32 geometryCount =
            plugin ? *static_cast<const int32*>(plugin) : 0;
        const int32 storeCount = numEffects - geometryCount;
        if (storeCount <= index) {
            plugin = *reinterpret_cast<void* const*>(
                static_cast<const char*>(geometry) +
                g2dEffectPluginOffset);
            return reinterpret_cast<C2dEffect*>(
                static_cast<char*>(plugin) +
                (index - storeCount) * 0x40 + 4);
        }
    }
    return reinterpret_cast<C2dEffect*>(
        static_cast<char*>(CModelInfo::Get2dEffectStore()) +
        (m_n2dEffects + index) * 0x40 + 8);
}

void CBaseModelInfo::Add2dEffect(C2dEffect* effect) {
    if (m_n2dEffects >= 0) {
        m_num2dEffects++;
        return;
    }
    // 32-bit pointer arithmetic, as in the original (TERAMATI).
    const uint32 offset =
        static_cast<uint32>(reinterpret_cast<std::uintptr_t>(
            effect)) -
        (static_cast<uint32>(reinterpret_cast<std::uintptr_t>(
             CModelInfo::Get2dEffectStore())) +
         8);
    m_n2dEffects = static_cast<int16>(offset >> 6);
    m_num2dEffects = 1;
}

void CBaseModelInfo::AddRef() {
    m_numRefs++;
    CTxdStore::AddRef(m_txdIndex);
}

void CBaseModelInfo::RemoveRef() {
    m_numRefs--;
    CTxdStore::RemoveRef(m_txdIndex);
}

void CBaseModelInfo::SetTexDictionary(const char* name,
                                      const char* dbName) {
    const int32 slot = CTxdStore::FindTxdSlot(name);
    m_txdIndex = static_cast<int16>(slot);
    // The -1 test is on the low 16 bits only (TERAMATI).
    if ((slot & 0xFFFF) == 0xFFFF)
        m_txdIndex = static_cast<int16>(
            CTxdStore::AddTxdSlot(name, dbName, false));
}

void CBaseModelInfo::ClearTexDictionary() { m_txdIndex = -1; }

void CBaseModelInfo::AddTexDictionaryRef() {
    CTxdStore::AddRef(m_txdIndex);
}

void CBaseModelInfo::RemoveTexDictionaryRef() {
    CTxdStore::RemoveRef(m_txdIndex);
}

// --- CAtomicModelInfo --------------------------------------------

CAtomicModelInfo* CAtomicModelInfo::AsAtomicModelInfoPtr() {
    return this;
}
void CAtomicModelInfo::Init() { CBaseModelInfo::Init(); }
uint8 CAtomicModelInfo::GetModelType() { return 1; }
int32 CAtomicModelInfo::GetRwModelType() { return 1; }

RpAtomic* CAtomicModelInfo::GetAtomicFromDistance(float distance) {
    return GetLodDistance() > distance ? GetAtomic() : nullptr;
}

void CAtomicModelInfo::SetAtomic(RpAtomic* atomic) {
    if (m_pRwObject)
        m_num2dEffects = static_cast<uint8>(
            m_num2dEffects -
            Count2dEffects(
                reinterpret_cast<RpAtomic*>(m_pRwObject)));
    m_pRwObject = reinterpret_cast<RwObject*>(atomic);
    // `atomic` is dereferenced unchecked (TERAMATI).
    m_num2dEffects = static_cast<uint8>(m_num2dEffects +
                                        Count2dEffects(atomic));
    AddTexDictionaryRef();
    if (GetAnimFileIndex() != static_cast<u_native>(-1))
        CAnimManager::AddAnimBlockRef(
            static_cast<int32>(GetAnimFileIndex()));
    SetupPipelines(atomic);
    // Tag type (6) with the upgrade marker clear (TERAMATI:
    // mask includes bit 15, unlike the GetIsTag field compare).
    if ((m_flags & 0xF800) == 0x3000)
        CTagManager::SetupAtomic(atomic);
    m_flags = static_cast<uint16>(m_flags | 1);
}

void CAtomicModelInfo::DeleteRwObject() {
    if (!m_pRwObject)
        return;
    RpAtomic* atomic = GetAtomic();
    m_num2dEffects =
        static_cast<uint8>(m_num2dEffects - Count2dEffects(atomic));
    RwFrame* frame = AtomicFrame(atomic);
    RpAtomicDestroy(atomic);
    RwFrameDestroy(frame);
    m_pRwObject = nullptr;
    RemoveTexDictionaryRef();
    if (GetAnimFileIndex() != static_cast<u_native>(-1))
        CAnimManager::RemoveAnimBlockRef(
            static_cast<int32>(GetAnimFileIndex()));
}

RwObject* CAtomicModelInfo::CreateInstance() {
    if (!m_pRwObject)
        return nullptr;
    AddRef();
    RwObject* instance = CloneAtomic(GetAtomic(), nullptr);
    RemoveRef();
    return instance;
}

RwObject* CAtomicModelInfo::CreateInstance(RwMatrixTag* matrix) {
    if (!m_pRwObject)
        return nullptr;
    AddRef();
    RwObject* instance = CloneAtomic(GetAtomic(), matrix);
    RemoveRef();
    return instance;
}

void CAtomicModelInfo::SetupVehicleUpgradeFlags(const char* name) {
    if (m_flags & 0x8000) // already set up
        return;
    // High byte cleared up front, even when nothing matches
    // (TERAMATI).
    m_flags = static_cast<uint16>(m_flags & 0xFF);
    struct UpgradePrefix {
        const char* prefix;
        int32 id;
    };
    // Tables TERAMATI at 0x82ED68 / 0x82EE48 (16-byte entries);
    // compare lengths are the prefix lengths.
    static const UpgradePrefix pUpgradePrefixes[] = {
        {"bnt_", 0},       {"bntl_", 1},  {"bntr_", 2},
        {"spl_", 6},       {"wg_l_", 8},  {"wg_r_", 9},
        {"fbb_", 10},      {"bbb_", 11},  {"lgt_", 12},
        {"rf_", 14},       {"nto_", 15},  {"hydralics", 16},
        {"stereo", 17},
    };
    static const UpgradePrefix pReplacementPrefixes[] = {
        {"chss_", 1},   {"wheel_", 2},  {"exh_", 19},
        {"fbmp_", 12},  {"rbmp_", 13},  {"misc_a_", 20},
        {"misc_b_", 21}, {"misc_c_", 22},
    };
    for (const UpgradePrefix& entry : pUpgradePrefixes) {
        if (std::strncmp(entry.prefix, name,
                         std::strlen(entry.prefix)) == 0) {
            m_flags = static_cast<uint16>(
                (m_flags & 0xFF) | (entry.id << 10) | 0x8000);
            return;
        }
    }
    for (const UpgradePrefix& entry : pReplacementPrefixes) {
        if (std::strncmp(entry.prefix, name,
                         std::strlen(entry.prefix)) == 0) {
            m_flags = static_cast<uint16>(
                (m_flags & 0xFF) | (entry.id << 10) | 0x8100);
            return;
        }
    }
}

// --- CDamageAtomicModelInfo --------------------------------------

bool CDamageAtomicModelInfo::m_bCreateDamagedVersion = false;

CDamageAtomicModelInfo*
CDamageAtomicModelInfo::AsDamageAtomicModelInfoPtr() {
    return this;
}

void CDamageAtomicModelInfo::Init() {
    CBaseModelInfo::Init();
    m_pDamageAtomic = nullptr;
}

void CDamageAtomicModelInfo::SetDamagedAtomic(RpAtomic* atomic) {
    m_pDamageAtomic = atomic;
    SetupPipelines(atomic);
}

void CDamageAtomicModelInfo::DeleteRwObject() {
    if (m_pDamageAtomic) {
        RwFrame* frame = AtomicFrame(m_pDamageAtomic);
        RpAtomicDestroy(m_pDamageAtomic);
        RwFrameDestroy(frame);
        m_pDamageAtomic = nullptr;
    }
    CAtomicModelInfo::DeleteRwObject();
}

RwObject* CDamageAtomicModelInfo::CreateInstance() {
    if (m_bCreateDamagedVersion) {
        // No fallback to the undamaged atomic, and no
        // AddRef/RemoveRef on this path (TERAMATI).
        if (!m_pDamageAtomic)
            return nullptr;
        return CloneAtomic(m_pDamageAtomic, nullptr);
    }
    if (!m_pRwObject)
        return nullptr;
    AddRef();
    RwObject* instance = CloneAtomic(GetAtomic(), nullptr);
    RemoveRef();
    return instance;
}

RwObject* CDamageAtomicModelInfo::CreateInstance(
    RwMatrixTag* matrix) {
    if (m_bCreateDamagedVersion) {
        if (!m_pDamageAtomic)
            return nullptr;
        return CloneAtomic(m_pDamageAtomic, matrix);
    }
    if (!m_pRwObject)
        return nullptr;
    AddRef();
    RwObject* instance = CloneAtomic(GetAtomic(), matrix);
    RemoveRef();
    return instance;
}

// --- CLodAtomicModelInfo -----------------------------------------

uint8 CLodAtomicModelInfo::GetModelType() { return 8; }
CLodAtomicModelInfo* CLodAtomicModelInfo::AsLodAtomicModelInfoPtr() {
    return this;
}
void CLodAtomicModelInfo::Init() { CAtomicModelInfo::Init(); }
