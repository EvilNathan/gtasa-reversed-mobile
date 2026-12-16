// CHandObject — reimplemented from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on device.
// See HandObject.h for layout/integration notes. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

#include "HandObject.h"

#include <cstring>


namespace {

// RpClump/RpAtomic forward-declared in ModelInfo/BaseModelInfo.h.
struct RpMaterial;
struct RpHAnimHierarchy;

extern "C" {
// RenderWare / animation externals (addresses TERAMATI via PLT).
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump"); // 0x6F54CC
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi"); // 0x255BE8
void RpAnimBlendClumpInit(RpClump* clump)
    asm("_Z20RpAnimBlendClumpInitP7RpClump"); // 0x46A7D4
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
    // 0x255B68
RpAtomic* GetFirstAtomic(RpClump* clump)
    asm("_Z14GetFirstAtomicP7RpClump"); // 0x6F5070
void RpMaterialSetTexture(RpMaterial* material, RwTexture* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
    // 0x2BE620
RwTexture* RwTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_"); // 0x2742C8
void SetCurrentTxd(int32 txd, const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc"); // 0x6F91EC
void PhysicalRemoveAndAdd(void* physical)
    asm("_ZN9CPhysical12RemoveAndAddEv"); // 0x4E08D0; the
    // CPhysical stand-in in Object.h does not declare it

extern CBaseModelInfo* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern int32 typeOfMirror asm("_ZN8CMirrors12TypeOfMirrorE");
    // 0xCFE670; 3 = spheremap (Renderer/Mirrors.h)
extern void* rwEngineInstance asm("RwEngineInstance"); // 0x89A358
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Owner reached through the shared CEntity/CPhysical prefix
// (CPed header conflict, see HandObject.h).
CEntity* OwnerEntity(CPed* owner) {
    return reinterpret_cast<CEntity*>(owner);
}
RpClump* OwnerClump(CPed* owner) {
    return reinterpret_cast<RpClump*>(OwnerEntity(owner)->m_pRwObject);
}

// Copy the owner's bone matrix into our placeable matrix. No
// null check on m_pMat, as in the original (quirk TERAMATI).
void CopyBoneMatrix(CHandObject* self, RwMatrixTag* matrices) {
    *self->m_pMat = CMatrix(&matrices[self->m_boneIndex], false);
}

// Zero the right/up/at basis vectors of one RwMatrix (floats
// 0,1,2, 4,5,6, 8,9,10); flags/pads/position are kept
// (TERAMATI store pattern in PreRender).
void ZeroBasis(RwMatrixTag* matrix) {
    float* f = reinterpret_cast<float*>(matrix);
    f[0] = f[1] = f[2] = 0.0f;
    f[4] = f[5] = f[6] = 0.0f;
    f[8] = f[9] = f[10] = 0.0f;
}

} // namespace

// 0x53B414 (C1/C2). Store/call order TERAMATI: CObject default
// ctor, hierarchy from the owner's clump, m_pOwner store,
// owner UpdateRpHAnim, bone index, virtual SetModelIndex
// (slot 6), RpAnimBlendClumpInit on our clump, texture lookup
// by the owner's model name in the owner's TXD, entity
// info/flags/ObjectCreatedBy, virtual SetIsStatic(false)
// (slot 5), model alpha, m_firstFrame.
CHandObject::CHandObject(int32 modelIndex, CPed* owner, bool isLeft) {
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(OwnerClump(owner));
    m_pOwner = owner;
    OwnerEntity(owner)->UpdateRpHAnim();
    m_boneIndex = RpHAnimIDGetIndex(hierarchy, isLeft ? 33 : 23);

    SetModelIndex(static_cast<uint32>(modelIndex));
    RpAnimBlendClumpInit(reinterpret_cast<RpClump*>(m_pRwObject));

    // Buffer size 0x40 INFERENSI from the stack frame (name at
    // sp+8, canary at sp+0x48); strcpy is unbounded in the
    // original (quirk), m_modelName is 21 bytes so it fits.
    // The model-info pointer is reloaded for the strcpy, after
    // SetCurrentTxd returns (TERAMATI).
    char name[64];
    SetCurrentTxd(
        ms_modelInfoPtrs[OwnerEntity(owner)->m_nModelIndex]
            ->m_txdIndex,
        nullptr);
    std::strcpy(
        name,
        ms_modelInfoPtrs[OwnerEntity(owner)->m_nModelIndex]
            ->m_modelName);
    m_pTexture = RwTextureRead(name, nullptr);
    if (!m_pTexture) {
        // In-place name transform through the RenderWare engine
        // function table at *RwEngineInstance + 0x230 (TERAMATI
        // call; what it does to the name is INFERENSI from the
        // same pattern in other TUs), then one retry. A second
        // failure leaves m_pTexture null (quirk).
        using Transform = void (*)(char*);
        void* table = *reinterpret_cast<void**>(rwEngineInstance);
        At<Transform>(table, 0x230)(name);
        m_pTexture = RwTextureRead(name, nullptr);
    }

    // m_info byte: keep nType (bits 0..2), status becomes 2
    // (byte 0x10). Flags qword: clear bit 0 (bUsesCollision),
    // set bits 10 and 28; bdummy carried through (TERAMATI
    // mask 0xFFFFFFFFEFFFFBFE | 0x10000400; bit names from
    // Entity.h, INFERENSI).
    m_info.nStatus = 2;
    m_nFlags.bUsesCollision = 0;
    m_nFlags.bStreamingDontDelete = 1; // bit 10
    m_nFlags.bLightObject = 1;      // bit 28
    ObjectCreatedBy = 5;            // 0x1A0

    SetIsStatic(false);

    // Hand model forced fully opaque (alpha byte +0x26).
    ms_modelInfoPtrs[modelIndex]->m_alpha = 0xFF;
    m_firstFrame = 1;
}

// D0 0x53B804 calls CObject::~CObject then the inherited
// CObject::operator delete; D1/D2 are folded with the base in
// the original (see header). No members of its own to destroy;
// m_pTexture is never released (quirk TERAMATI).
CHandObject::~CHandObject() = default;

// 0x53B5A4 (slot 11). Snap our matrix to the owner's bone
// matrix (no owner UpdateRpHAnim here, unlike PreRender —
// asymmetry TERAMATI), set flag bit 5, RemoveAndAdd.
void CHandObject::ProcessControl() {
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(OwnerClump(m_pOwner));
    RwMatrixTag* matrices =
        RpHAnimHierarchyGetMatrixArray(hierarchy);
    CopyBoneMatrix(this, matrices);

    // Whole-qword OR with 0x20 in the original (bit 5 =
    // bIsInSafePosition per Entity.h, INFERENSI).
    m_nFlags.bIsInSafePosition = 1;
    PhysicalRemoveAndAdd(this);
}

// 0x53B614 (slot 18).
void CHandObject::PreRender() {
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(OwnerClump(m_pOwner));
    CEntity* owner = OwnerEntity(m_pOwner);
    owner->UpdateRpHAnim();
    // Owner flags qword |= 0x800000 after the update (bit 23 =
    // bDontUpdateHierarchy per Entity.h, INFERENSI).
    owner->m_nFlags.bDontUpdateHierarchy = 1;

    RwMatrixTag* matrices =
        RpHAnimHierarchyGetMatrixArray(hierarchy);
    CopyBoneMatrix(this, matrices);

    if (m_firstFrame) {
        m_firstFrame = 0;
    } else {
        // Walk the node subtree after our bone, zeroing each
        // visited node's matrix basis (TERAMATI control flow;
        // node-info stride 0x18, flags at +8, hierarchy
        // node-info pointer at +0x18 — field names INFERENSI).
        // Flag bit 1 raises the depth, bit 0 lowers it and the
        // walk ends when it drops below zero; a node with
        // neither bit runs an inner scan zeroing matrices until
        // a bit-1 node. Depth arithmetic wraps as int32 in the
        // original.
        const uint8* nodeInfo = At<const uint8*>(hierarchy, 0x18);
        auto nodeFlags = [&](int32 index) {
            return At<const uint32>(
                const_cast<uint8*>(nodeInfo),
                static_cast<std::size_t>(index) * 0x18 + 8);
        };
        int32 depth = 0;
        int32 cur = m_boneIndex;
        for (;;) {
            ZeroBasis(&matrices[cur + 1]);
            ++cur;
            const uint32 flags = nodeFlags(cur);
            if (flags & 2) {
                depth = static_cast<int32>(
                    static_cast<uint32>(depth) + 1);
                if (depth < 0)
                    break;
                continue;
            }
            if (flags & 1) {
                depth = static_cast<int32>(
                    static_cast<uint32>(depth) - 1);
                if (depth < 0)
                    break;
                continue;
            }
            for (;;) {
                ++cur;
                ZeroBasis(&matrices[cur]);
                if (nodeFlags(cur) & 2)
                    break;
            }
            depth = static_cast<int32>(
                static_cast<uint32>(depth) + 1);
            if (depth < 0)
                break;
        }
    }

    // Lighting copied bit-exact from the owner (+0x188 both).
    m_lightingFromCollision =
        reinterpret_cast<CPhysical*>(m_pOwner)
            ->m_lightingFromCollision;

    if (m_pRwObject) {
        // Frame at clump +8, its RwMatrix at frame +0x20
        // (offsets TERAMATI, names INFERENSI).
        void* frame = At<void*>(m_pRwObject, 8);
        RwMatrixTag* rwMatrix = reinterpret_cast<RwMatrixTag*>(
            static_cast<uint8*>(frame) + 0x20);
        if (m_pMat)
            m_pMat->UpdateRwMatrix(rwMatrix);
        else
            m_transform.UpdateRwMatrix(rwMatrix);
    }
    UpdateRwFrame();
    UpdateRpHAnim();
}

// 0x53B7A8 (slot 19). Skipped entirely while a spheremap
// mirror renders (TypeOfMirror == 3). Otherwise the texture
// is (re)applied to the first material of the first atomic —
// chain atomic +0x30 -> +0x28 -> [0] (offsets TERAMATI, field
// names INFERENSI) — with no null checks (quirk), then a
// direct (non-virtual) CObject::Render tail call.
void CHandObject::Render() {
    if (typeOfMirror == 3)
        return;
    RpAtomic* atomic =
        GetFirstAtomic(reinterpret_cast<RpClump*>(m_pRwObject));
    void* geometry = At<void*>(atomic, 0x30);
    RpMaterial** materials = At<RpMaterial**>(geometry, 0x28);
    RpMaterialSetTexture(materials[0], m_pTexture);
    CObject::Render();
}
