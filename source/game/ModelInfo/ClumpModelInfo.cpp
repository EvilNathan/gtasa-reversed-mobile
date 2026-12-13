#include "ClumpModelInfo.h"

#include <cstring>
#include <strings.h>

#include "../Animation/AnimManager.h" // CAnimManager, CAnimBlock

// Bodies from the arm64 disassembly at 0x45B71C..0x45BF6C of the
// locked target. Quirks of the original are kept and noted.


// 2d-effect count of a clump's 2d-effect atomic: int32 at the
// plugin data inside its geometry, 0 when there is no plugin data
// (TERAMATI 0x45B764..0x45B790, repeated in SetClump).
static int32 Count2dEffects(RpAtomic* atomic) {
    const void* plugin = *reinterpret_cast<void* const*>(
        static_cast<const char*>(atomic->geometry) +
        g2dEffectPluginOffset);
    return plugin ? *static_cast<const int32*>(plugin) : 0;
}

// _ZL15SetAtomicPipeCBP8RpAtomicPv @ 0x45BA04 (static).
static RpAtomic* SetAtomicPipeCB(RpAtomic* atomic, void* /*data*/) {
    if (CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic))
        CCustomBuildingRenderer::AtomicSetup(atomic);
    else if (CCarFXRenderer::IsCCPCPipelineAttached(atomic))
        CCarFXRenderer::CustomCarPipeAtomicSetup(atomic);
    return atomic;
}

// _ZL25SetHierarchyForSkinAtomicP8RpAtomicPv @ 0x45BA4C (static).
// With an explicit hierarchy only the first atomic is set and
// iteration stops (returns nullptr); with nullptr every atomic gets
// the hierarchy of its own frame (TERAMATI).
static RpAtomic* SetHierarchyForSkinAtomic(RpAtomic* atomic, void* data) {
    if (data) {
        RpSkinAtomicSetHAnimHierarchy(
            atomic, static_cast<RpHAnimHierarchy*>(data));
        return nullptr;
    }
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(atomic) + 0x8);
    RpSkinAtomicSetHAnimHierarchy(atomic,
                                  GetAnimHierarchyFromFrame(frame));
    return atomic;
}

struct FindFrameData {
    const char* name;
    RwFrame* found;
};

struct FindFrameIdData {
    int32 id;
    RwFrame* found;
};


void CheckBones(RpHAnimHierarchy* /*hierarchy*/) {}

void CClumpModelInfo::Init() {
    CBaseModelInfo::Init();
    m_animFileIndex = static_cast<unsigned long long>(-1);
}

void CClumpModelInfo::Shutdown() { CBaseModelInfo::Shutdown(); }

CBoundingBox& CClumpModelInfo::GetBoundingBox() {
    // CColModel's CBoundingBox base sits at offset 0.
    return *reinterpret_cast<CBoundingBox*>(m_pColModel);
}

uint8 CClumpModelInfo::GetModelType() { return 5; }

int32 CClumpModelInfo::GetRwModelType() { return 2; }

unsigned long long CClumpModelInfo::GetAnimFileIndex() {
    return m_animFileIndex;
}

void CClumpModelInfo::DeleteRwObject() {
    // A null clump returns immediately: tex-dict ref, anim block
    // ref and collision model are all left alone (TERAMATI cbz to
    // the epilogue at 0x45B7DC).
    if (!m_pRwObject)
        return;
    RpClump* clump = GetClump();
    if (RpAtomic* atomic = Get2DEffectAtomic(clump))
        m_num2dEffects = static_cast<uint8>(m_num2dEffects -
                                            Count2dEffects(atomic));
    RpClumpDestroy(clump);
    m_pRwObject = nullptr;
    RemoveTexDictionaryRef();
    if (static_cast<long long>(GetAnimFileIndex()) != -1)
        CAnimManager::RemoveAnimBlockRef(
            static_cast<int32>(GetAnimFileIndex()));
    if (m_flags & (1u << 11))
        DeleteCollisionModel();
}

void CClumpModelInfo::SetClump(RpClump* clump) {
    if (m_pRwObject) {
        if (RpAtomic* atomic = Get2DEffectAtomic(GetClump()))
            m_num2dEffects = static_cast<uint8>(
                m_num2dEffects - Count2dEffects(atomic));
    }
    m_pRwObject = reinterpret_cast<RwObject*>(clump);
    if (clump) {
        if (RpAtomic* atomic = Get2DEffectAtomic(clump))
            m_num2dEffects = static_cast<uint8>(
                m_num2dEffects + Count2dEffects(atomic));
    }
    // Called even when clump is nullptr (TERAMATI).
    CVisibilityPlugins::SetClumpModelInfo(clump, this);
    AddTexDictionaryRef();
    if (static_cast<long long>(GetAnimFileIndex()) != -1)
        CAnimManager::AddAnimBlockRef(
            static_cast<int32>(GetAnimFileIndex()));
    RpClumpForAllAtomics(clump, SetAtomicPipeCB, this);

    RpAtomic* atomic = GetFirstAtomic(clump);
    if (!atomic)
        return;
    if (!RpSkinGeometryGetSkin(atomic->geometry))
        return;
    if (m_flags & (1u << 9)) { // complex hierarchy
        RpClumpForAllAtomics(clump, SetHierarchyForSkinAtomic,
                             nullptr);
        return;
    }
    atomic = GetFirstAtomic(clump);
    // *(float*)(*(void**)(geometry + 0xA0) + 0x14) *= 1.2f; the
    // field names are BELUM TERBUKTI, offsets TERAMATI 0x45B904.
    void* p = *reinterpret_cast<void**>(
        static_cast<char*>(atomic->geometry) + 0xA0);
    *reinterpret_cast<float*>(static_cast<char*>(p) + 0x14) *= 1.2f;

    RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromClump(clump);
    RpClumpForAllAtomics(clump, SetHierarchyForSkinAtomic, hierarchy);

    atomic = GetFirstAtomic(clump);
    RpSkin* skin = RpSkinGeometryGetSkin(atomic->geometry);
    void* geometry = atomic->geometry;
    // numVertices at geometry+0x1C (INFERENSI name, TERAMATI
    // offset). The original re-calls RpSkinGetVertexBoneWeights
    // and re-reads the count on every iteration; kept as-is.
    if (RpSkinGetVertexBoneWeights(skin) &&
        *reinterpret_cast<int32*>(static_cast<char*>(geometry) +
                                  0x1C) >= 1) {
        for (int32 i = 0;
             i < *reinterpret_cast<int32*>(
                     static_cast<char*>(geometry) + 0x1C);
             ++i) {
            float* w = RpSkinGetVertexBoneWeights(skin) + i * 4;
            const float sum = w[0] + w[1] + w[2] + w[3];
            w[0] /= sum;
            w[1] /= sum;
            w[2] /= sum;
            w[3] /= sum;
        }
    }
    hierarchy->flags = 0x3000;
}

RwObject* CClumpModelInfo::CreateInstance(RwMatrixTag* matrix) {
    if (!m_pRwObject)
        return nullptr;
    RwObject* object = CreateInstance(); // virtual, slot 11
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(object) + 0x8);
    frame->modelling = *matrix;
    return object;
}

RwObject* CClumpModelInfo::CreateInstance() {
    if (!m_pRwObject)
        return nullptr;
    AddRef();
    RpClump* clump = RpClumpClone(GetClump());
    RpAtomic* atomic = GetFirstAtomic(clump);
    if (atomic && RpSkinGeometryGetSkin(atomic->geometry) &&
        !(m_flags & (1u << 9))) {
        RpHAnimHierarchy* hierarchy = GetAnimHierarchyFromClump(clump);
        RpClumpForAllAtomics(clump, SetHierarchyForSkinAtomic,
                             hierarchy);
        RtAnimInterpolatorSetCurrentAnim(
            hierarchy->currentAnim,
            RpAnimBlendCreateAnimationForHierarchy(hierarchy));
        hierarchy->flags = 0x3000;
    }
    if (m_flags & (1u << 8)) { // animated
        RpAnimBlendClumpInit(clump);
        CAnimBlendHierarchy* anim = CAnimManager::GetAnimation(
            m_hashKey,
            &CAnimManager::ms_aAnimBlocks[static_cast<int32>(
                m_animFileIndex)]);
        if (anim)
            CAnimManager::BlendAnimation(clump, anim, 2, 1.0f);
    }
    RemoveRef();
    return reinterpret_cast<RwObject*>(clump);
}

void CClumpModelInfo::SetAnimFile(const char* name) {
    // "null" (any case) leaves m_animFileIndex untouched, leaking
    // whatever it held before (TERAMATI 0x45BBF8).
    if (strcasecmp(name, "null") == 0)
        return;
    char* copy = new char[std::strlen(name) + 1];
    m_animFileIndex = reinterpret_cast<unsigned long long>(copy);
    std::strcpy(copy, name);
}

void CClumpModelInfo::ConvertAnimFileIndex() {
    if (static_cast<long long>(m_animFileIndex) == -1)
        return;
    const int32 index = CAnimManager::GetAnimationBlockIndex(
        reinterpret_cast<const char*>(m_animFileIndex));
    // The name buffer is freed only when non-null, but a null
    // m_animFileIndex still reaches GetAnimationBlockIndex above
    // (TERAMATI 0x45BC50).
    if (m_animFileIndex)
        delete[] reinterpret_cast<char*>(m_animFileIndex);
    m_animFileIndex =
        static_cast<unsigned long long>(static_cast<long long>(index));
}

RpAtomic* CClumpModelInfo::SetAtomicRendererCB(RpAtomic* atomic,
                                               void* data) {
    CVisibilityPlugins::SetAtomicRenderCallback(
        atomic, reinterpret_cast<RpAtomic* (*)(RpAtomic*)>(data));
    return atomic;
}

RwFrame* CClumpModelInfo::FindFrameFromNameCB(RwFrame* frame,
                                              void* data) {
    auto* find = static_cast<FindFrameData*>(data);
    if (strcasecmp(find->name, GetFrameNodeName(frame)) == 0) {
        find->found = frame;
        return nullptr;
    }
    RwFrameForAllChildren(frame, FindFrameFromNameCB, data);
    return find->found ? nullptr : frame;
}

RwFrame* CClumpModelInfo::FindFrameFromNameWithoutIdCB(RwFrame* frame,
                                                       void* data) {
    auto* find = static_cast<FindFrameData*>(data);
    // Frames that already have a hierarchy id are never matched by
    // name; the name is not even compared (TERAMATI 0x45BD30).
    if (CVisibilityPlugins::GetFrameHierarchyId(frame) == 0 &&
        strcasecmp(find->name, GetFrameNodeName(frame)) == 0) {
        find->found = frame;
        return nullptr;
    }
    RwFrameForAllChildren(frame, FindFrameFromNameWithoutIdCB, data);
    return find->found ? nullptr : frame;
}

RwFrame* CClumpModelInfo::FindFrameFromIdCB(RwFrame* frame,
                                            void* data) {
    auto* find = static_cast<FindFrameIdData*>(data);
    if (static_cast<long long>(
            CVisibilityPlugins::GetFrameHierarchyId(frame)) ==
        find->id) {
        find->found = frame;
        return nullptr;
    }
    RwFrameForAllChildren(frame, FindFrameFromIdCB, data);
    return find->found ? nullptr : frame;
}

RwFrame* CClumpModelInfo::FillFrameArrayCB(RwFrame* frame,
                                           void* data) {
    const long long id = static_cast<long long>(
        CVisibilityPlugins::GetFrameHierarchyId(frame));
    if (id >= 1)
        static_cast<RwFrame**>(data)[id] = frame;
    RwFrameForAllChildren(frame, FillFrameArrayCB, data);
    return frame;
}

RwFrame* CClumpModelInfo::GetFrameFromId(RpClump* clump, int32 id) {
    FindFrameIdData find{id, nullptr};
    RwFrameForAllChildren(clump->frame, FindFrameFromIdCB, &find);
    return find.found;
}

RwFrame* CClumpModelInfo::GetFrameFromName(RpClump* clump,
                                           const char* name) {
    FindFrameData find{name, nullptr};
    RwFrameForAllChildren(clump->frame, FindFrameFromNameCB, &find);
    return find.found;
}

void CClumpModelInfo::FillFrameArray(RpClump* clump,
                                     RwFrame** frames) {
    RwFrameForAllChildren(clump->frame, FillFrameArrayCB, frames);
}

void CClumpModelInfo::SetFrameIds(RwObjectNameIdAssocation* data) {
    for (; data->pName; ++data) {
        if (data->flags & 1)
            continue;
        FindFrameData find{data->pName, nullptr};
        RwFrameForAllChildren(GetClump()->frame,
                              FindFrameFromNameWithoutIdCB, &find);
        if (find.found)
            CVisibilityPlugins::SetFrameHierarchyId(
                find.found,
                static_cast<unsigned long long>(
                    static_cast<long long>(data->hierId)));
    }
}
