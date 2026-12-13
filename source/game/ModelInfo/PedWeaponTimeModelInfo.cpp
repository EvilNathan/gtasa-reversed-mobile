#include "PedWeaponTimeModelInfo.h"

#include <cstring>
#include <strings.h>

// Bodies from the arm64 disassembly at 0x45D1A0..0x45D1C8,
// 0x45D514..0x45DD34 and 0x460B7C..0x460C28 of the locked
// target. Quirks of the original are kept and noted.

// Definition of the struct declared in ClumpModelInfo.h:24
// (size 0x10), needed to initialise m_pPedIds; identical layout,
// dedupe at integration.

// TERAMATI data at 0x85F950 (names/hierIds; flags all zero).
// Note the swapped lower-leg ids (12 before 11) — original data.
RwObjectNameIdAssocation CPedModelInfo::m_pPedIds[] = {
    {const_cast<char*>("Smid"), 1, 0},
    {const_cast<char*>("Shead"), 2, 0},
    {const_cast<char*>("Supperarml"), 3, 0},
    {const_cast<char*>("Supperarmr"), 4, 0},
    {const_cast<char*>("SLhand"), 5, 0},
    {const_cast<char*>("SRhand"), 6, 0},
    {const_cast<char*>("Supperlegl"), 7, 0},
    {const_cast<char*>("Supperlegr"), 8, 0},
    {const_cast<char*>("Sfootl"), 9, 0},
    {const_cast<char*>("Sfootr"), 10, 0},
    {const_cast<char*>("Slowerlegl"), 12, 0},
    {const_cast<char*>("Slowerlegr"), 11, 0},
    {nullptr, 0, 0},
};

// TERAMATI data at 0x85FA20. pName is null in every entry.
colModelNodeInfo CPedModelInfo::m_pColNodeInfos[] = {
    {nullptr, 5, 9, 0.05f, 0.0f, 0.0f, 0.15f},
    {nullptr, 3, 3, 0.2f, 0.0f, 0.0f, 0.2f},
    {nullptr, 3, 3, 0.0f, 0.0f, 0.0f, 0.2f},
    {nullptr, 2, 4, -0.1f, 0.0f, 0.0f, 0.2f},
    {nullptr, 32, 5, 0.06f, 0.0f, 0.0f, 0.14f},
    {nullptr, 22, 6, 0.06f, 0.0f, 0.0f, 0.14f},
    {nullptr, 33, 5, 0.05f, 0.0f, 0.0f, 0.14f},
    {nullptr, 23, 6, 0.05f, 0.0f, 0.0f, 0.14f},
    {nullptr, 42, 7, -0.1f, 0.0f, 0.0f, 0.18f},
    {nullptr, 52, 8, -0.1f, 0.0f, 0.0f, 0.18f},
    {nullptr, 43, 7, -0.18f, 0.0f, 0.0f, 0.16f},
    {nullptr, 53, 8, -0.18f, 0.0f, 0.0f, 0.16f},
};

namespace {

// RpClump/RpAtomic/RwFrame stay incomplete; fields are touched at
// their DWARF offsets (TERAMATI in the disassembly below):
// clump->frame +0x08, frame modelling matrix +0x20,
// atomic->frame +0x08, atomic->geometry +0x30,
// atomic->clump +0x58.
RwFrame* ClumpFrame(RpClump* clump) {
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(clump) + 0x8);
}
RwMatrixTag* FrameMatrix(RwFrame* frame) {
    return reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(frame) + 0x20);
}

// working2 = working1 post-concatenated with the bone matrix,
// then the point is transformed by it (TERAMATI, repeated in
// CreateHitColModelSkinned/AnimatePedColModelSkinned).
void TransformByBone(RpHAnimHierarchy* hierarchy, uint32 boneId,
                     RwV3d* point) {
    RwMatrixTag* working1 = CGame::m_pWorkingMatrix1;
    RwMatrixTag* working2 = CGame::m_pWorkingMatrix2;
    std::memcpy(working2, working1, sizeof(RwMatrixTag));
    RwMatrixTag* matrices =
        RpHAnimHierarchyGetMatrixArray(hierarchy);
    int32 index = RpHAnimIDGetIndex(hierarchy,
                                    static_cast<int32>(boneId));
    RwMatrixTransform(working2, &matrices[index],
                      static_cast<RwOpCombineType>(1));
    RwV3dTransformPoints(point, point, 1, working2);
}

// Bounding sphere/box around the bone-3 origin (TERAMATI in both
// Animate variants: radius 1.5, box centre +/- 1.2 per axis).
void SetHitBounds(CColModel* colModel, const RwV3d& centre) {
    CVector vec(centre.x, centre.y, centre.z);
    colModel->m_sphereBound.Set(1.5f, vec);
    CVector min(vec.x - 1.2f, vec.y - 1.2f, vec.z - 1.2f);
    CVector max(vec.x + 1.2f, vec.y + 1.2f, vec.z + 1.2f);
    colModel->m_boxBound.Set(min, max);
}

} // namespace

// --- CPedModelInfo -----------------------------------------------

CPedModelInfo::~CPedModelInfo() {
    // Only the hit model is deleted; m_pHitColModel is not nulled
    // (TERAMATI 0x45DC9C).
    delete m_pHitColModel;
}

uint8 CPedModelInfo::GetModelType() { return 7; }

void CPedModelInfo::SetClump(RpClump* clump) {
    CClumpModelInfo::SetClump(clump);
    SetFrameIds(m_pPedIds);
    if (!m_pHitColModel)
        CreateHitColModelSkinned(clump);
    RpClumpForAllAtomics(
        GetClump(), CClumpModelInfo::SetAtomicRendererCB,
        reinterpret_cast<void*>(&CVisibilityPlugins::RenderPedCB));
    // Tail call in the original; the result is discarded by the
    // caller but the call itself is kept (TERAMATI 0x45D574).
    GetAnimHierarchyFromClump(clump);
}

void CPedModelInfo::DeleteRwObject() {
    CClumpModelInfo::DeleteRwObject();
    delete m_pHitColModel;
    m_pHitColModel = nullptr;
}

void CPedModelInfo::AddXtraAtomics(RpClump* /*clump*/) {}
void CPedModelInfo::SetFaceTexture(RwTexture* /*texture*/) {}

void CPedModelInfo::CreateHitColModelSkinned(RpClump* clump) {
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(clump);
    CColModel* colModel = new CColModel();
    colModel->AllocateData(12, 0, 0, 0, 0, false);
    RwMatrixInvert(CGame::m_pWorkingMatrix1,
                   FrameMatrix(ClumpFrame(clump)));
    CColSphere* spheres =
        colModel->GetCollisionData()->m_pSphereArray;
    for (int32 i = 0; i < 12; ++i) {
        const colModelNodeInfo& node = m_pColNodeInfos[i];
        RwV3d point{node.xOffset, node.yOffset, node.zOffset};
        TransformByBone(hierarchy, node.boneId, &point);
        CColSphere& sphere = spheres[i];
        sphere.m_vecCentre = CVector(point.x, point.y, point.z);
        sphere.m_fRadius = node.fRadius;
        sphere.m_data.m_nSurfaceType = 0x3E;
        sphere.m_data.m_nPieceType =
            static_cast<uint8>(node.nPieceType);
        // m_data.m_lighting is not written (TERAMATI).
    }
    colModel->m_sphereBound.Set(1.5f, CVector(0.0f, 0.0f, 0.0f));
    colModel->m_boxBound.Set(CVector(-0.5f, -0.5f, -1.2f),
                             CVector(0.5f, 0.5f, 1.2f));
    colModel->m_level = 0;
    m_pHitColModel = colModel;
}

CColModel* CPedModelInfo::AnimatePedColModelSkinned(RpClump* clump) {
    if (!m_pHitColModel) {
        CreateHitColModelSkinned(clump);
        return m_pHitColModel;
    }
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(clump);
    RwMatrixInvert(CGame::m_pWorkingMatrix1,
                   FrameMatrix(ClumpFrame(clump)));
    CColSphere* spheres =
        m_pHitColModel->GetCollisionData()->m_pSphereArray;
    for (int32 i = 0; i < 12; ++i) {
        const colModelNodeInfo& node = m_pColNodeInfos[i];
        RwV3d point{node.xOffset, node.yOffset, node.zOffset};
        TransformByBone(hierarchy, node.boneId, &point);
        spheres[i].m_vecCentre =
            CVector(point.x, point.y, point.z);
    }
    RwV3d centre{0.0f, 0.0f, 0.0f};
    TransformByBone(hierarchy, 3, &centre);
    SetHitBounds(m_pHitColModel, centre);
    return m_pHitColModel;
}

CColModel*
CPedModelInfo::AnimatePedColModelSkinnedWorld(RpClump* clump) {
    if (!m_pHitColModel)
        CreateHitColModelSkinned(clump);
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(clump);
    CColSphere* spheres =
        m_pHitColModel->GetCollisionData()->m_pSphereArray;
    for (int32 i = 0; i < 12; ++i) {
        const colModelNodeInfo& node = m_pColNodeInfos[i];
        RwV3d point{node.xOffset, node.yOffset, node.zOffset};
        RwMatrixTag* matrices =
            RpHAnimHierarchyGetMatrixArray(hierarchy);
        int32 index = RpHAnimIDGetIndex(
            hierarchy, static_cast<int32>(node.boneId));
        RwV3dTransformPoints(&point, &point, 1, &matrices[index]);
        spheres[i].m_vecCentre =
            CVector(point.x, point.y, point.z);
    }
    RwV3d centre{0.0f, 0.0f, 0.0f};
    RwMatrixTag* matrices =
        RpHAnimHierarchyGetMatrixArray(hierarchy);
    int32 index = RpHAnimIDGetIndex(hierarchy, 3);
    RwV3dTransformPoints(&centre, &centre, 1, &matrices[index]);
    SetHitBounds(m_pHitColModel, centre);
    return m_pHitColModel;
}

void CPedModelInfo::IncrementVoice() {
    if (m_FirstVoice < 0 || m_LastVoice < 0) {
        m_NextVoice = -1;
        return;
    }
    // The incremented value is stored before the range check
    // overwrites it (TERAMATI 0x45DC70).
    m_NextVoice = static_cast<int16>(m_NextVoice + 1);
    if (m_NextVoice > m_LastVoice || m_NextVoice < m_FirstVoice)
        m_NextVoice = m_FirstVoice;
}

// --- PedModelInfo.cpp free callbacks -----------------------------

// data is RpAtomic***: appends atomic and advances the cursor.
RpAtomic* GetAtomicListCB(RpAtomic* atomic, void* data) {
    RpAtomic*** list = static_cast<RpAtomic***>(data);
    **list = atomic;
    ++*list;
    return atomic;
}

// data is RpAtomic***: moves the next listed atomic onto this
// atomic's frame and into this atomic's clump.
RpAtomic* AttachAtomicsFromListCB(RpAtomic* atomic, void* data) {
    RpAtomic*** list = static_cast<RpAtomic***>(data);
    RpAtomic* other = **list;
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(atomic) + 0x8);
    RpClump* clump = *reinterpret_cast<RpClump**>(
        reinterpret_cast<char*>(atomic) + 0x58);
    RpClump* otherClump = *reinterpret_cast<RpClump**>(
        reinterpret_cast<char*>(other) + 0x58);
    RpAtomicSetFrame(other, frame);
    RpClumpRemoveAtomic(otherClump, other);
    RpClumpAddAtomic(clump, other);
    ++*list;
    return atomic;
}

// data is int32*: counts atomics.
RpAtomic* CountAtomicsCB(RpAtomic* atomic, void* data) {
    ++*static_cast<int32*>(data);
    return atomic;
}

namespace {
struct FindFrameData {
    const char* name;
    RwFrame* found;
};
} // namespace

// data is FindFrameData. Both names are compared from their
// second character (TERAMATI +1 on both sides), case-insensitively.
// Returns nullptr once found, the frame while still searching.
RwFrame* FindPedFrameFromNameCB(RwFrame* frame, void* data) {
    FindFrameData* find = static_cast<FindFrameData*>(data);
    if (strcasecmp(find->name + 1, GetFrameNodeName(frame) + 1) ==
        0) {
        find->found = frame;
        return nullptr;
    }
    RwFrameForAllChildren(frame, FindPedFrameFromNameCB, data);
    return find->found ? nullptr : frame;
}

// data is float*: receives the atomic's bounding-sphere radius
// (atomic +0x44), resyncing it first when flag bit 1 of the byte
// at +0x78 is set (TERAMATI). Always returns nullptr.
RpAtomic* FindHeadRadiusCB(RwObject* object, void* data) {
    char* atomic = reinterpret_cast<char*>(object);
    if (atomic[0x78] & 2)
        _rpAtomicResyncInterpolatedSphere(
            reinterpret_cast<RpAtomic*>(object));
    *static_cast<float*>(data) =
        *reinterpret_cast<float*>(atomic + 0x44);
    return nullptr;
}

// --- CWeaponModelInfo --------------------------------------------

void CWeaponModelInfo::Init() {
    CClumpModelInfo::Init();
    m_weaponInfo = 0;
}

uint8 CWeaponModelInfo::GetModelType() { return 4; }

void CWeaponModelInfo::SetClump(RpClump* clump) {
    CClumpModelInfo::SetClump(clump);
    // The clump argument, not m_pRwObject (TERAMATI).
    RpClumpForAllAtomics(
        clump, CClumpModelInfo::SetAtomicRendererCB,
        reinterpret_cast<void*>(
            &CVisibilityPlugins::RenderWeaponCB));
    RwFrame* frame =
        CClumpModelInfo::GetFrameFromName(clump, "gunflash");
    if (!frame)
        return;
    RpAtomic* atomic = GetFirstObject(frame);
    if (!atomic)
        return;
    CVehicle_SetComponentAtomicAlpha(atomic, 0);
    char* bytes = reinterpret_cast<char*>(atomic);
    bytes[2] = 0;
    // *(float*)(*(*(atomic->geometry + 0x28)) + 0x18) = 16.0f
    // (TERAMATI offsets; field names BELUM TERBUKTI).
    void* geometry = *reinterpret_cast<void**>(bytes + 0x30);
    void* morph = *reinterpret_cast<void**>(
        static_cast<char*>(geometry) + 0x28);
    *reinterpret_cast<float*>(static_cast<char*>(morph) + 0x18) =
        16.0f;
}

// --- CTimeModelInfo / CLodTimeModelInfo --------------------------

uint8 CTimeModelInfo::GetModelType() { return 3; }
CTimeInfo* CTimeModelInfo::GetTimeInfo() { return &m_time; }

uint8 CLodTimeModelInfo::GetModelType() { return 3; }
CTimeInfo* CLodTimeModelInfo::GetTimeInfo() { return &m_time; }
