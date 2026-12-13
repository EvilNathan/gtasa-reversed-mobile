#include "ModelInfo.h"

#include <cstdint>
#include <cstring>

#include "../Core/KeyGen.h"    // CKeyGen::GetUppercaseKey
#include "../Core/MemoryMgr.h" // CMemoryMgr::Free

// Bodies from the arm64 disassembly at 0x45BF80..0x45D514 of the
// locked target (CModelInfo 0x45BF80..0x45D124,
// CModelInfoAccelerator 0x45D1C8..0x45D514). Quirks of the
// original are kept and noted in ModelInfo.h.
//
// External dependencies, not yet reversed in this repo; declared
// in ModelInfo.h only so this file links (addresses TERAMATI via
// PLT/GOT):
//   CTempColModels::ms_colModel*1/2 @ 0x9765D0..0x976758
//   CFileMgr::OpenFile            _ZN8CFileMgr8OpenFileEPKcS1_
//     @ 0x4D2B74
//   CFileMgr::OpenFileForWriting  @ 0x4D2C4C
//   CFileMgr::Write               _ZN8CFileMgr5WriteEyPci
//     @ 0x4D2CB4
//   CFileMgr::CloseFile           _ZN8CFileMgr9CloseFileEy
//     @ 0x4D2F4C
//   OS_FileRead                   _Z11OS_FileReadPvS_i @ 0x31C190
//   CMemoryMgr::Free              _ZN10CMemoryMgr4FreeEPv
//     @ 0x6F7A64
//   RwTextureDestroy              _Z16RwTextureDestroyP9RwTexture
//     @ 0x273E2C
//   RpAtomicDestroy               _Z15RpAtomicDestroyP8RpAtomic
//     @ 0x2BA534
//   RpAtomicSetFrame              _Z16RpAtomicSetFrameP8RpAtomicP7RwFrame
//     @ 0x2BA5C8
//   RwFrameDestroy                _Z14RwFrameDestroyP7RwFrame
//     @ 0x26FD08
//   CWeaponModelInfo/CVehicleModelInfo/CPedModelInfo bodies and
//   vtables (see ModelInfo.h).

CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];
int32 CModelInfo::ms_lastPositionSearched;
CModelInfoAccelerator gModelInfoAccelerator;

namespace {

// The file-static stores, with their original local symbol names
// (TERAMATI) so a later dedupe/hook pass can find them. Elements
// are constructed here at static-init time, as in the original;
// Add*Model never constructs.
CStore<CAtomicModelInfo, 14000> ms_atomicModelStore
    asm("_ZL19ms_atomicModelStore");
CStore<CDamageAtomicModelInfo, 70> ms_damageAtomicModelStore
    asm("_ZL25ms_damageAtomicModelStore");
CStore<CLodAtomicModelInfo, 1> ms_lodModelStore
    asm("_ZL16ms_lodModelStore");
CStore<CTimeModelInfo, 169> ms_timeModelStore
    asm("_ZL17ms_timeModelStore");
CStore<CLodTimeModelInfo, 1> ms_lodTimeModelStore
    asm("_ZL20ms_lodTimeModelStore");
CStore<CWeaponModelInfo, 51> ms_weaponModelStore
    asm("_ZL19ms_weaponModelStore");
CStore<CClumpModelInfo, 92> ms_clumpModelStore
    asm("_ZL18ms_clumpModelStore");
CStore<CVehicleModelInfo, 212> ms_vehicleModelStore
    asm("_ZL20ms_vehicleModelStore");
CStore<CPedModelInfo, 278> ms_pedModelStore
    asm("_ZL16ms_pedModelStore");
CStore<C2dEffect, 100> ms_2dEffectStore asm("_ZL16ms_2dEffectStore");

// Every Add*Model body is this sequence (TERAMATI): take the
// next element with no bounds check, virtual Init(), register,
// return.
template <typename T, int N>
T* AddModel(CStore<T, N>& store, int32 modelId) {
    T* model = &store.m_items[store.m_count++];
    model->Init();
    CModelInfo::ms_modelInfoPtrs[modelId] = model;
    return model;
}

template <typename T, int N>
void ShutdownStore(CStore<T, N>& store) {
    for (int32 i = 0; i < store.m_count; i++)
        store.m_items[i].Shutdown();
}

// Pointer field inside C2dEffect::attr at the given byte offset
// (TERAMATI offsets in ShutDown; member names BELUM TERBUKTI).
void*& AttrPtr(C2dEffect& effect, int offset) {
    return *reinterpret_cast<void**>(effect.attr + offset);
}

Bool8 IsVehicleType(int32 modelId, int32 vehicleType) {
    CBaseModelInfo* model = CModelInfo::ms_modelInfoPtrs[modelId];
    if (!model)
        return 0;
    if (model->GetModelType() != 6)
        return 0;
    return static_cast<CVehicleModelInfo*>(model)->m_vehicleType ==
           vehicleType;
}

// Shared scan of GetModelInfo(name, id) and its UInt16 variant:
// from the cursor to the end, then from the cursor back to 0
// (cursor slot checked twice). The cursor is not bounds-checked
// (TERAMATI); on a hit it is updated to the found index.
CBaseModelInfo* ScanFromCursor(uint32 hashKey, int32* foundId) {
    const int32 last = CModelInfo::ms_lastPositionSearched;
    for (int32 i = last; i <= 19999; i++) {
        CBaseModelInfo* model = CModelInfo::ms_modelInfoPtrs[i];
        if (model && model->m_hashKey == hashKey) {
            *foundId = i;
            CModelInfo::ms_lastPositionSearched = i;
            return model;
        }
    }
    if (last >= 0) {
        for (int32 i = last; i >= 0; i--) {
            CBaseModelInfo* model = CModelInfo::ms_modelInfoPtrs[i];
            if (model && model->m_hashKey == hashKey) {
                *foundId = i;
                CModelInfo::ms_lastPositionSearched = i;
                return model;
            }
        }
    }
    return nullptr;
}

} // namespace

void CModelInfo::Initialise() {
    std::memset(ms_modelInfoPtrs, 0, sizeof(ms_modelInfoPtrs));
    ms_damageAtomicModelStore.m_count = 0;
    ms_lodModelStore.m_count = 0;
    ms_timeModelStore.m_count = 0;
    ms_lodTimeModelStore.m_count = 0;
    ms_weaponModelStore.m_count = 0;
    ms_clumpModelStore.m_count = 0;
    ms_vehicleModelStore.m_count = 0;
    ms_pedModelStore.m_count = 0;
    ms_2dEffectStore.m_count = 0;
    ms_atomicModelStore.m_count = 0;

    // Eight dummy car-component atomic models, ids 374..381
    // (TERAMATI 0x45BFF8..0x45C2A8, unrolled in the original).
    CColModel* const colModels[8] = {
        &CTempColModels::ms_colModelDoor1,
        &CTempColModels::ms_colModelBumper1,
        &CTempColModels::ms_colModelPanel1,
        &CTempColModels::ms_colModelBonnet1,
        &CTempColModels::ms_colModelBoot1,
        &CTempColModels::ms_colModelWheel1,
        &CTempColModels::ms_colModelBodyPart1,
        &CTempColModels::ms_colModelBodyPart2,
    };
    for (int32 i = 0; i < 8; i++) {
        CAtomicModelInfo* model = AddAtomicModel(374 + i);
        model->SetColModel(colModels[i], false);
        model->SetTexDictionary("generic", "txd");
        model->m_lodDistance = 80.0f;
    }
}

void CModelInfo::PrintModelInfoStoreUsage() {}

void CModelInfo::ReInit2dEffects() {
    ms_2dEffectStore.m_count = 0;
    for (int32 i = 0; i < 20000; i++) {
        if (ms_modelInfoPtrs[i])
            ms_modelInfoPtrs[i]->Init2dEffects();
    }
}

void CModelInfo::ShutDown() {
    ShutdownStore(ms_atomicModelStore);
    ShutdownStore(ms_damageAtomicModelStore);
    ShutdownStore(ms_lodModelStore);
    ShutdownStore(ms_timeModelStore);
    ShutdownStore(ms_lodTimeModelStore);
    ShutdownStore(ms_weaponModelStore);
    ShutdownStore(ms_clumpModelStore);
    ShutdownStore(ms_vehicleModelStore);
    ShutdownStore(ms_pedModelStore);

    // 2d-effect cleanup by type (TERAMATI 0x45C5E0..0x45C678):
    // type 0 owns two textures, type 7 owns a heap block and an
    // atomic; every other type is left alone.
    for (int32 i = 0; i < ms_2dEffectStore.m_count; i++) {
        C2dEffect& effect = ms_2dEffectStore.m_items[i];
        if (effect.m_type == 0) {
            if (AttrPtr(effect, 0x20)) {
                RwTextureDestroy(
                    static_cast<RwTexture*>(AttrPtr(effect, 0x20)));
                AttrPtr(effect, 0x20) = nullptr;
            }
            if (AttrPtr(effect, 0x28)) {
                RwTextureDestroy(
                    static_cast<RwTexture*>(AttrPtr(effect, 0x28)));
                AttrPtr(effect, 0x28) = nullptr;
            }
        } else if (effect.m_type == 7) {
            if (AttrPtr(effect, 0x18)) {
                CMemoryMgr::Free(AttrPtr(effect, 0x18));
                AttrPtr(effect, 0x18) = nullptr;
            }
            RpAtomic* atomic =
                static_cast<RpAtomic*>(AttrPtr(effect, 0x20));
            if (atomic) {
                // RpAtomic object.frame at +0x08 (TERAMATI).
                RwFrame* frame = *reinterpret_cast<RwFrame**>(
                    reinterpret_cast<char*>(atomic) + 0x08);
                if (frame) {
                    RpAtomicSetFrame(atomic, nullptr);
                    RwFrameDestroy(frame);
                }
                RpAtomicDestroy(atomic);
                AttrPtr(effect, 0x20) = nullptr;
            }
        }
    }

    // Counts reset; ms_modelInfoPtrs and ms_lastPositionSearched
    // are NOT cleared (TERAMATI).
    ms_atomicModelStore.m_count = 0;
    ms_damageAtomicModelStore.m_count = 0;
    ms_lodModelStore.m_count = 0;
    ms_timeModelStore.m_count = 0;
    ms_lodTimeModelStore.m_count = 0;
    ms_weaponModelStore.m_count = 0;
    ms_clumpModelStore.m_count = 0;
    ms_vehicleModelStore.m_count = 0;
    ms_pedModelStore.m_count = 0;
    ms_2dEffectStore.m_count = 0;
}

CBaseModelInfo* CModelInfo::GetModelInfo(const char* name,
                                         int32* id) {
    int32 foundId;
    CBaseModelInfo* model =
        ScanFromCursor(CKeyGen::GetUppercaseKey(name), &foundId);
    if (model && id)
        *id = foundId;
    return model;
}

CBaseModelInfo* CModelInfo::GetModelInfoUInt16(const char* name,
                                               uint16* id) {
    int32 foundId = 0; // a miss writes 0, unlike GetModelInfo
    CBaseModelInfo* model =
        ScanFromCursor(CKeyGen::GetUppercaseKey(name), &foundId);
    if (id)
        *id = static_cast<uint16>(foundId);
    return model;
}

CBaseModelInfo* CModelInfo::GetModelInfo(const char* name,
                                         int32 start, int32 end) {
    if (start > end)
        return nullptr;
    const uint32 hashKey = CKeyGen::GetUppercaseKey(name);
    for (int32 i = start; i <= end; i++) {
        CBaseModelInfo* model = ms_modelInfoPtrs[i];
        if (model && model->m_hashKey == hashKey)
            return model;
    }
    return nullptr;
}

CBaseModelInfo* CModelInfo::GetModelInfoFromHashKey(uint32 hashKey,
                                                    int32* id) {
    for (int32 i = 0; i < 20000; i++) {
        CBaseModelInfo* model = ms_modelInfoPtrs[i];
        if (model && model->m_hashKey == hashKey) {
            if (id)
                *id = i;
            return model;
        }
    }
    return nullptr;
}

CBaseModelInfo* CModelInfo::GetModelInfoFast(
    CModelInfoAccelerator* accelerator, const char* name,
    int32* id) {
    const uint16 modelId = accelerator->GetNextModelInfoId();
    if (modelId == 0xFFFF)
        return nullptr;
    CBaseModelInfo* model = ms_modelInfoPtrs[modelId];
    if (!model)
        return nullptr;
    if (model->m_hashKey != CKeyGen::GetUppercaseKey(name))
        return nullptr;
    if (id)
        *id = modelId;
    return model;
}

CAtomicModelInfo* CModelInfo::AddAtomicModel(int32 modelId) {
    return AddModel(ms_atomicModelStore, modelId);
}

CDamageAtomicModelInfo* CModelInfo::AddDamageAtomicModel(
    int32 modelId) {
    return AddModel(ms_damageAtomicModelStore, modelId);
}

CLodAtomicModelInfo* CModelInfo::AddLodAtomicModel(int32 modelId) {
    return AddModel(ms_lodModelStore, modelId);
}

CTimeModelInfo* CModelInfo::AddTimeModel(int32 modelId) {
    return AddModel(ms_timeModelStore, modelId);
}

CLodTimeModelInfo* CModelInfo::AddLodTimeModel(int32 modelId) {
    return AddModel(ms_lodTimeModelStore, modelId);
}

CWeaponModelInfo* CModelInfo::AddWeaponModel(int32 modelId) {
    return AddModel(ms_weaponModelStore, modelId);
}

CClumpModelInfo* CModelInfo::AddClumpModel(int32 modelId) {
    return AddModel(ms_clumpModelStore, modelId);
}

CVehicleModelInfo* CModelInfo::AddVehicleModel(int32 modelId) {
    return AddModel(ms_vehicleModelStore, modelId);
}

CPedModelInfo* CModelInfo::AddPedModel(int32 modelId) {
    return AddModel(ms_pedModelStore, modelId);
}

CStore<C2dEffect, 100>& CModelInfo::Get2dEffectStore() {
    return ms_2dEffectStore;
}

Bool8 CModelInfo::IsBoatModel(int32 modelId) {
    return IsVehicleType(modelId, 5);
}

Bool8 CModelInfo::IsCarModel(int32 modelId) {
    return IsVehicleType(modelId, 0);
}

Bool8 CModelInfo::IsTrainModel(int32 modelId) {
    return IsVehicleType(modelId, 6);
}

Bool8 CModelInfo::IsHeliModel(int32 modelId) {
    return IsVehicleType(modelId, 3);
}

Bool8 CModelInfo::IsPlaneModel(int32 modelId) {
    return IsVehicleType(modelId, 4);
}

Bool8 CModelInfo::IsBikeModel(int32 modelId) {
    return IsVehicleType(modelId, 9);
}

Bool8 CModelInfo::IsFakePlaneModel(int32 modelId) {
    return IsVehicleType(modelId, 8);
}

Bool8 CModelInfo::IsMonsterTruckModel(int32 modelId) {
    return IsVehicleType(modelId, 1);
}

Bool8 CModelInfo::IsQuadBikeModel(int32 modelId) {
    return IsVehicleType(modelId, 2);
}

Bool8 CModelInfo::IsBmxModel(int32 modelId) {
    return IsVehicleType(modelId, 10);
}

Bool8 CModelInfo::IsTrailerModel(int32 modelId) {
    return IsVehicleType(modelId, 11);
}

int32 CModelInfo::IsVehicleModelType(int32 modelId) {
    if (modelId > 19999)
        return -1;
    CBaseModelInfo* model = ms_modelInfoPtrs[modelId];
    if (!model || model->GetModelType() != 6)
        return -1;
    return static_cast<CVehicleModelInfo*>(model)->m_vehicleType;
}

// ---- CModelInfoAccelerator --------------------------------------

namespace {
// Id array size in bytes: 0xA08C = 20542 uint16 entries
// (TERAMATI at every alloc/read/write site).
constexpr int32 kModelInfoIdsBytes = 0xA08C;
} // namespace

CModelInfoAccelerator::CModelInfoAccelerator() { Init(); }

CModelInfoAccelerator::~CModelInfoAccelerator() {}

void CModelInfoAccelerator::Init() {
    m_nModelInfosAdded = 0;
    m_bHasRun = false;
    m_bFileFound = false;
    m_pArrayModelInfoIds = nullptr;
    m_FileName[0] = '\0';
}

bool CModelInfoAccelerator::GetModelInfoIdFile() {
    const unsigned long long file = CFileMgr::OpenFile(m_FileName, "rb");
    m_bFileFound = file != 0;
    AllocModelInfoIds();
    if (file) {
        OS_FileRead(reinterpret_cast<void*>(
                        static_cast<uintptr_t>(file)),
                    m_pArrayModelInfoIds, kModelInfoIdsBytes);
        CFileMgr::CloseFile(file);
    }
    return m_bFileFound;
}

void CModelInfoAccelerator::AllocModelInfoIds() {
    m_pArrayModelInfoIds =
        new uint16[kModelInfoIdsBytes / sizeof(uint16)];
    std::memset(m_pArrayModelInfoIds, 0, kModelInfoIdsBytes);
}

void CModelInfoAccelerator::EndOfLoadPhase() {
    if (!m_bFileFound) {
        const unsigned long long file =
            CFileMgr::OpenFileForWriting(m_FileName);
        if (file) {
            CFileMgr::Write(
                file,
                reinterpret_cast<char*>(m_pArrayModelInfoIds),
                kModelInfoIdsBytes);
            CFileMgr::CloseFile(file);
        }
    }
    FreeModelInfoIds();
}

void CModelInfoAccelerator::FreeModelInfoIds() {
    if (m_pArrayModelInfoIds)
        delete[] m_pArrayModelInfoIds;
    m_pArrayModelInfoIds = nullptr;
}

void CModelInfoAccelerator::AddModelInfoId(uint16 id) {
    m_pArrayModelInfoIds[m_nModelInfosAdded] = id;
    m_nModelInfosAdded++;
}

uint16 CModelInfoAccelerator::GetNextModelInfoId() {
    const uint16 id = m_pArrayModelInfoIds[m_nModelInfosAdded];
    m_nModelInfosAdded++;
    return id;
}

void CModelInfoAccelerator::GetEntry(CBaseModelInfo** info,
                                     int32* id, char* name) {
    if (m_bFileFound) {
        *info = CModelInfo::GetModelInfoFast(this, name, id);
        return;
    }
    *info = CModelInfo::GetModelInfo(name, id);
    // *id is dereferenced unchecked on a hit (TERAMATI).
    m_pArrayModelInfoIds[m_nModelInfosAdded] =
        *info ? static_cast<uint16>(*id) : uint16(0xFFFF);
    m_nModelInfosAdded++;
}

void CModelInfoAccelerator::Begin(char* name) {
    std::strcpy(m_FileName, name);
    if (m_bHasRun)
        return;
    GetModelInfoIdFile();
}

void CModelInfoAccelerator::End(char* /*name*/) {
    if (m_bHasRun)
        return;
    // The global instance, not this one (TERAMATI 0x45D4B4).
    gModelInfoAccelerator.EndOfLoadPhase();
    m_bHasRun = true;
}
