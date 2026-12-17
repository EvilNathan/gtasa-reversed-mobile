#include "TagManager.h"

#include <climits>
#include <cmath>
#include <cstdlib>

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo/CAtomicModelInfo
#include "Entity.h"                     // CEntity, CRect

// Reimplemented from arm64 disassembly of the locked target build:
//   Init 0x430C0C, ShutdownForRestart 0x430C28, GetTagPos 0x430CB8,
//   AddTag 0x430CE0, FindTagDesc 0x430D0C, IsTag 0x430D58,
//   SetAlpha(CEntity) 0x430DCC, SetAlpha(RpAtomic) 0x430F28,
//   UpdateNumTagged 0x430F30, GetAlpha(CEntity) 0x430F88,
//   GetAlpha(RpAtomic) 0x430FDC, ResetAlpha 0x430FF0,
//   SetAlphaInArea 0x431034, GetPercentageTaggedInArea 0x431158,
//   GetPercentageTagged 0x431210, GetNearestTag 0x431248,
//   SetupAtomic 0x4312DC, RenderTagForPC 0x431300,
//   Save 0x580BFC, Load 0x580C80.
// Status: reversed, NOT yet verified on device.
//
// Externals (all already reversed elsewhere, reached by asm label
// with the original mangled name):
//   CVisibilityPlugins::SetUserValue 0x6F9D80 / GetUserValue
//   0x6F9D98 (the tag alpha lives in the atomic user value),
//   CGarages::TriggerMessage 0x3D795C,
//   CGenericGameStorage::_SaveDataToWorkBuffer 0x575490 /
//   _LoadDataFromWorkBuffer 0x575588,
//   CModelInfo::ms_modelInfoPtrs 0xB666E0, TheCamera 0xBBA8D0
//   (only m_WideScreenOn at +0x43 is read, TERAMATI 0x430E9C).

void CVisibilityPlugins_SetUserValue(RpAtomic* atomic, uint16 value)
    asm("_ZN18CVisibilityPlugins12SetUserValueEP8RpAtomict");
uint16 CVisibilityPlugins_GetUserValue(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins12GetUserValueEP8RpAtomic");
void CGarages_TriggerMessage(char* id, int16 number1, uint16 duration,
                             int16 number2)
    asm("_ZN8CGarages14TriggerMessageEPcsts");
bool CGenericGameStorage_SaveDataToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
bool CGenericGameStorage_LoadDataFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
extern CBaseModelInfo* g_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 g_theCamera[] asm("TheCamera");

CTagManager::TagDesc CTagManager::ms_tagDesc[150];
uint32 CTagManager::ms_numTags;
uint32 CTagManager::ms_numTagged;

namespace {

// DWARF layouts (bageomet.h/bamateri.h/baclump.h), only the fields
// this TU touches. Note the mobile RpMaterialList puts the
// materials pointer first (+0x00), numMaterials/space after it.
struct RpMaterialLayout {
    void* texture;   // 0x00
    uint32 color;    // 0x08, RwRGBA (alpha is the top byte, LE)
    void* pipeline;  // 0x10
};
struct RpGeometryLayout {
    uint8 m_pad0[0x10];
    uint32 flags;                   // 0x10
    uint8 m_pad1[0x14];
    RpMaterialLayout** materials;   // 0x28, matList.materials
};
struct RpAtomicLayout {
    uint8 m_pad0[0x30];
    RpGeometryLayout* geometry;     // 0x30
    uint8 m_pad1[0x38];
    RpAtomic* (*renderCallBack)(RpAtomic*); // 0x70
};
VALIDATE_OFFSET(RpMaterialLayout, color, 0x8);
VALIDATE_OFFSET(RpMaterialLayout, pipeline, 0x10);
VALIDATE_OFFSET(RpGeometryLayout, flags, 0x10);
VALIDATE_OFFSET(RpGeometryLayout, materials, 0x28);
VALIDATE_OFFSET(RpAtomicLayout, geometry, 0x30);
VALIDATE_OFFSET(RpAtomicLayout, renderCallBack, 0x70);

RpAtomicLayout* Atomic(RpAtomic* atomic) {
    return reinterpret_cast<RpAtomicLayout*>(atomic);
}

// Entity position by reference: matrix translation (+0x30 in
// CMatrix) when a matrix is allocated, else the simple transform
// at +0x08 (TERAMATI GetTagPos 0x430CB8 and every inlined copy).
CVector& TagPos(CEntity* entity) {
    return entity->m_pMat
               ? *reinterpret_cast<CVector*>(&entity->m_pMat->tx)
               : entity->m_transform.m_translate;
}

// fcvtzs semantics: truncation toward zero, NaN -> 0, saturating.
int Fcvtzs(float value) {
    if (std::isnan(value))
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483649.0f)
        return INT_MIN;
    return static_cast<int>(value);
}

constexpr uint8 kTaggedAlpha = 0xE5; // 229

} // namespace

void CTagManager::Init() {
    // Alphas/entities are NOT cleared (TERAMATI 0x430C0C).
    ms_numTags = 0;
    ms_numTagged = 0;
}

void CTagManager::ShutdownForRestart() {
    for (int32 i = static_cast<int32>(ms_numTags) - 1; i >= 0; --i)
        ms_tagDesc[i].m_alpha = 0;
    // ms_numTags is NOT reset (TERAMATI 0x430C28).
    ms_numTagged = 0;
}

CVector& CTagManager::GetTagPos(int32 index) {
    return TagPos(ms_tagDesc[index].m_pEntity);
}

void CTagManager::AddTag(CEntity* entity) {
    ms_tagDesc[ms_numTags].m_pEntity = entity;
    ms_tagDesc[ms_numTags].m_alpha = 0;
    ++ms_numTags;
}

CTagManager::TagDesc* CTagManager::FindTagDesc(CEntity* entity) {
    for (int32 i = static_cast<int32>(ms_numTags) - 1; i >= 0; --i) {
        if (ms_tagDesc[i].m_pEntity == entity)
            return &ms_tagDesc[i];
    }
    return nullptr;
}

bool CTagManager::IsTag(const CEntity* entity) {
    CBaseModelInfo* modelInfo = g_modelInfoPtrs[entity->m_nModelIndex];
    // GetRwModelType() == rpATOMIC (vtable slot 10, 0x430D7C).
    if (modelInfo->GetRwModelType() != 1)
        return false;
    // Atomic type enum (m_flags bits 11..14) == 6, the tag type;
    // compare is on the raw field, so bit 15 is masked out here.
    if ((modelInfo->m_flags & 0x7800) != 0x3000)
        return false;
    // AsAtomicModelInfoPtr() (slot 2) is dereferenced unchecked;
    // the sign test on m_flags is bit 15 clear (not an upgrade).
    return static_cast<int16>(modelInfo->AsAtomicModelInfoPtr()->m_flags) >=
           0;
}

void CTagManager::SetAlpha(CEntity* entity, uint8 alpha) {
    if (entity->m_pRwObject) {
        CVisibilityPlugins_SetUserValue(
            reinterpret_cast<RpAtomic*>(entity->m_pRwObject), alpha);
    }
    // Unchecked: an entity that was never AddTag'ed crashes here
    // (FindTagDesc returns nullptr, +0x08 dereferenced, TERAMATI).
    TagDesc* desc = FindTagDesc(entity);
    if (alpha < kTaggedAlpha) {
        desc->m_alpha = alpha;
        UpdateNumTagged();
        return;
    }
    const uint8 oldAlpha = desc->m_alpha;
    desc->m_alpha = alpha;
    UpdateNumTagged();
    // Message only on the crossing into tagged, and not in
    // widescreen (TheCamera.m_WideScreenOn, +0x43).
    if (oldAlpha > kTaggedAlpha - 1 || g_theCamera[0x43] != 0)
        return;
    if (ms_numTagged == ms_numTags) {
        CGarages_TriggerMessage(const_cast<char*>("TAG_ALL"), -1, 5000, -1);
    } else {
        CGarages_TriggerMessage(const_cast<char*>("TAG_ONE"),
                                static_cast<int16>(ms_numTagged), 5000,
                                static_cast<int16>(ms_numTags));
    }
}

void CTagManager::SetAlpha(RpAtomic* atomic, uint8 alpha) {
    CVisibilityPlugins_SetUserValue(atomic, alpha);
}

void CTagManager::UpdateNumTagged() {
    ms_numTagged = 0;
    for (uint32 i = ms_numTags; i-- > 0;) {
        if (ms_tagDesc[i].m_alpha >= kTaggedAlpha)
            ++ms_numTagged;
    }
}

uint8 CTagManager::GetAlpha(CEntity* entity) {
    if (entity->m_pRwObject) {
        return static_cast<uint8>(CVisibilityPlugins_GetUserValue(
            reinterpret_cast<RpAtomic*>(entity->m_pRwObject)));
    }
    // No bounds check in the original (0x430FC4): an unknown entity
    // scans backwards past ms_tagDesc[0] until something matches.
    for (int32 i = static_cast<int32>(ms_numTags) - 1;; --i) {
        if (ms_tagDesc[i].m_pEntity == entity)
            return ms_tagDesc[i].m_alpha;
    }
}

uint8 CTagManager::GetAlpha(RpAtomic* atomic) {
    return static_cast<uint8>(CVisibilityPlugins_GetUserValue(atomic));
}

void CTagManager::ResetAlpha(CEntity* entity) {
    if (!entity->m_pRwObject)
        return;
    // Same unbounded backwards scan as GetAlpha(CEntity).
    for (int32 i = static_cast<int32>(ms_numTags) - 1;; --i) {
        if (ms_tagDesc[i].m_pEntity == entity) {
            CVisibilityPlugins_SetUserValue(
                reinterpret_cast<RpAtomic*>(entity->m_pRwObject),
                ms_tagDesc[i].m_alpha);
            return;
        }
    }
}

void CTagManager::SetAlphaInArea(CRect& rect, uint8 alpha) {
    for (uint32 i = ms_numTags; i-- > 0;) {
        const CVector& pos = TagPos(ms_tagDesc[i].m_pEntity);
        // Inclusive edges; the lt/gt branch shape also lets a NaN
        // position (or rect edge) through as "inside" (TERAMATI
        // 0x43109C), unlike GetPercentageTaggedInArea.
        if (!(pos.x < rect.left) && !(pos.x > rect.right) &&
            !(pos.y < rect.bottom) && !(pos.y > rect.top)) {
            CEntity* entity = ms_tagDesc[i].m_pEntity;
            if (entity->m_pRwObject) {
                CVisibilityPlugins_SetUserValue(
                    reinterpret_cast<RpAtomic*>(entity->m_pRwObject), alpha);
            }
            ms_tagDesc[i].m_alpha = alpha;
        }
    }
    UpdateNumTagged();
}

int CTagManager::GetPercentageTaggedInArea(CRect& rect) {
    int32 total = 0;
    int32 tagged = 0;
    for (uint32 i = ms_numTags; i-- > 0;) {
        const CVector& pos = TagPos(ms_tagDesc[i].m_pEntity);
        if (pos.x >= rect.left && pos.x <= rect.right &&
            pos.y >= rect.bottom && pos.y <= rect.top) {
            ++total;
            if (ms_tagDesc[i].m_alpha > kTaggedAlpha - 1)
                ++tagged;
        }
    }
    // 0/0 -> NaN -> fcvtzs -> 0 (TERAMATI 0x4311F0).
    return Fcvtzs(static_cast<float>(tagged) / static_cast<float>(total) *
                  100.0f);
}

int CTagManager::GetPercentageTagged() {
    // ms_numTagged is read as-is, NOT refreshed first (stale-count
    // quirk, TERAMATI 0x431210); unsigned conversion (ucvtf).
    return Fcvtzs(static_cast<float>(ms_numTagged) /
                  static_cast<float>(ms_numTags) * 100.0f);
}

CEntity* CTagManager::GetNearestTag(const CVector& pos) {
    int32 nearest = -1;
    float nearestDist = 3.4028234663852886e38f; // FLT_MAX, 0x7442C4
    for (int32 i = static_cast<int32>(ms_numTags) - 1; i >= 0; --i) {
        const CVector& tagPos = TagPos(ms_tagDesc[i].m_pEntity);
        const float dx = pos.x - tagPos.x;
        const float dy = pos.y - tagPos.y;
        const float dist = dx * dx + dy * dy; // 2D only, z ignored
        // Strict <: on a tie the highest index (seen first in this
        // backwards scan) wins; NaN never wins and fminnm keeps the
        // old bound (TERAMATI 0x4312A4).
        if (dist < nearestDist)
            nearest = i;
        nearestDist = dist < nearestDist ? dist : nearestDist;
    }
    // No tags (or none within FLT_MAX): nearest stays -1 and this
    // reads ms_tagDesc[-1].m_pEntity, as in the original
    // (0x4312C4/0x4312D4).
    return ms_tagDesc[nearest].m_pEntity;
}

void CTagManager::SetupAtomic(RpAtomic* atomic) {
    RpGeometryLayout* geometry = Atomic(atomic)->geometry;
    // Second material only (materials[1], TERAMATI disasm
    // 0x4312DC ldr [materials,#8]): pipeline cleared, geometry
    // flag 0x40 set, user value zeroed. No null checks.
    geometry->materials[1]->pipeline = nullptr;
    geometry->flags |= 0x40;
    CVisibilityPlugins_SetUserValue(atomic, 0);
}

void CTagManager::RenderTagForPC(RpAtomic* atomic) {
    // materials[1] (TERAMATI disasm 0x431300).
    RpMaterialLayout* material = Atomic(atomic)->geometry->materials[1];
    const uint32 color = material->color;
    // GetUserValue is called twice (TERAMATI 0x431324/0x431330):
    // once masked to a byte, once to 16 bits. The magic multiply
    // is the compiler's unsigned divide by 255, kept exact so a
    // user value above 255 behaves as in the original.
    const uint32 alphaByte = CVisibilityPlugins_GetUserValue(atomic) & 0xFF;
    const uint32 alphaFull = CVisibilityPlugins_GetUserValue(atomic) & 0xFFFF;
    const uint32 alpha = static_cast<uint32>(
        (static_cast<uint64>(alphaByte * alphaFull) * 0x80808081u) >> 39);
    material->color =
        (color & 0x00FFFFFFu) | ((alpha & 0xFFu) << 24);
    // Tail call in the original; its return value passes through
    // even though the DWARF return type is void.
    Atomic(atomic)->renderCallBack(atomic);
}

bool CTagManager::Save() {
    // malloc result unchecked, storage return values ignored
    // (TERAMATI 0x580BFC). Only ms_numTags + the alphas are saved;
    // entities must be re-AddTag'ed in the same order before Load.
    uint32* numTags = static_cast<uint32*>(std::malloc(4));
    *numTags = ms_numTags;
    CGenericGameStorage_SaveDataToWorkBuffer(numTags, 4);
    std::free(numTags);
    for (uint32 i = 0; i < ms_numTags; ++i)
        CGenericGameStorage_SaveDataToWorkBuffer(&ms_tagDesc[i].m_alpha, 1);
    return true;
}

bool CTagManager::Load() {
    // ms_numTags is overwritten from the save (no 150 cap) and
    // ms_numTagged is NOT recomputed (TERAMATI 0x580C80).
    CGenericGameStorage_LoadDataFromWorkBuffer(&ms_numTags, 4);
    for (uint32 i = 0; i < ms_numTags; ++i)
        CGenericGameStorage_LoadDataFromWorkBuffer(&ms_tagDesc[i].m_alpha, 1);
    return true;
}
