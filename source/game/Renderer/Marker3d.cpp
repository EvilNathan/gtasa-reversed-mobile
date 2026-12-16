// C3dMarker — reimplemented from the arm64 disassembly of the
// locked target (0x6E72E0..0x6E78A8). Reversed, NOT verified.
// TERAMATI unless noted INFERENSI / BELUM TERBUKTI.

#include "Marker3d.h"

#include "../Maths/Maths.h" // CrossProduct (reversed)

// ---- externals (asm-label = original mangled name) ------------------
// Already reversed elsewhere in this repo: CMatrix::SetUnity/Attach/
// UpdateRW/operator=/~CMatrix, CVector::Normalise, CrossProduct,
// CColStore::HasCollisionLoaded, CWorld::FindGroundZFor3DCoord,
// CTimer::m_snTimeInMilliseconds, C3dMarkers::m_pRpClumpArray.
// The rest are RenderWare / emu / free functions not yet reversed;
// declared here, bound by mangled name at integration.
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");

void ext_clumpForAllAtomics(void* clump, void* cb, void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
// MarkerAtomicCB (0x6E72D8, 8 bytes): *(void**)data = atomic and
// returns the atomic unchanged, so ForAllAtomics keeps walking and
// the LAST atomic wins (TERAMATI; unlike User3dMarkerAtomicCB).
void* ext_markerAtomicCB(void* atomic, void* data)
    asm("_Z14MarkerAtomicCBP8RpAtomicPv");
void* ext_atomicClone(void* atomic) asm("_Z13RpAtomicCloneP8RpAtomic");
void* ext_frameCreate() asm("_Z13RwFrameCreatev");
void ext_atomicSetFrame(void* atomic, void* frame)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
void ext_setAtomicRenderCallback(void* atomic, void* cb)
    asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
void ext_atomicDestroy(void* atomic) asm("_Z15RpAtomicDestroyP8RpAtomic");
void ext_frameDestroy(void* frame) asm("_Z14RwFrameDestroyP7RwFrame");
void ext_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void ext_frameUpdateObjects(void* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void ext_enableAlphaModulate(float alpha)
    asm("_Z23emu_EnableAlphaModulatef");
void ext_disableAlphaModulate() asm("_Z24emu_DisableAlphaModulatev");
void ext_setBrightMarkerColours(float brightness)
    asm("_Z22SetBrightMarkerColoursf");
void ext_resetAmbientDirectional()
    asm("_Z33ReSetAmbientAndDirectionalColoursv");
bool ext_hasCollisionLoaded(const CVector& pos, int32 area)
    asm("_ZN9CColStore18HasCollisionLoadedERK7CVectori");
float ext_findGroundZ(float x, float y, float z, bool* found,
                      void** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
// CMatrix operator*(CMatrix, CMatrix) returns by value (sret);
// not yet reversed in this repo (ledger: unmapped).
void ext_matrixMul(CMatrix* out, const CMatrix& a, const CMatrix& b)
    asm("_ZmlRK7CMatrixS1_");

template <typename T>
static T& at(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// 0x6E72E0. Clones the marker atomic for the type, attaches m_mat
// to its frame matrix and stamps the scalar fields. Quirk: type
// 3 -> clump[0], 2 -> clump[1], anything else clump[type] with no
// bounds check (type >= 7 reads past m_pRpClumpArray[7]).
// m_bIsUsed/m_bIsActive/m_fBrightness/m_fCameraRange/m_normal and
// m_LastMapReadX/Y/ResultZ are left untouched (caller sets them).
uint8 C3dMarker::AddMarker(unsigned long long id, uint16 type, float size,
                           uint8 r, uint8 g, uint8 b, uint8 a,
                           uint16 pulsePeriod, float pulseFraction,
                           int16 rotateRate) {
    m_nIdentifier = id;
    m_mat.SetUnity();

    void* clump;
    if (type == 3)
        clump = C3dMarkers::m_pRpClumpArray[0];
    else if (type == 2)
        clump = C3dMarkers::m_pRpClumpArray[1];
    else
        clump = C3dMarkers::m_pRpClumpArray[type];

    void* data = nullptr;
    ext_clumpForAllAtomics(
        clump, reinterpret_cast<void*>(&ext_markerAtomicCB), &data);
    void* atomic = ext_atomicClone(data);
    ext_atomicSetFrame(atomic, ext_frameCreate());
    ext_setAtomicRenderCallback(atomic, nullptr);

    void* geometry = at<void*>(atomic, 0x30);
    // Attach to the frame's RwMatrix (frame + 0x20), not owned.
    m_mat.Attach(reinterpret_cast<RwMatrixTag*>(
                     static_cast<char*>(at<void*>(atomic, 0x8)) + 0x20),
                 false);
    at<uint32>(geometry, 0x10) |= 0x40; // geometry flags
    m_pRwObject = static_cast<RwObject*>(atomic);
    // First material of the geometry's material list.
    m_pMaterial = static_cast<RpMaterial*>(at<void**>(geometry, 0x28)[0]);

    rwColour.r = r;
    rwColour.g = g;
    rwColour.b = b;
    rwColour.a = a;
    m_fPulseFraction = pulseFraction;
    m_fStdSize = size;
    m_fSize = size;
    m_nPulsePeriod = pulsePeriod;
    m_nRotateRate = rotateRate;
    m_nType = type;
    m_roofHeight = 65535.0f; // .rodata bits 0x477FFF00 (TERAMATI)
    m_lastPosition = CVector(0.0f, 0.0f, 0.0f);
    m_nStartTime = ext_timeMs;
    m_OnScreenTestTime = ext_timeMs;
    return m_pRwObject != nullptr;
}

// 0x6E7460. No null check on m_pRwObject (quirk: crashes on a
// free slot). The 0x101 dword also clears m_bIsUsed/m_bIsActive.
void C3dMarker::DeleteMarkerObject() {
    void* obj = m_pRwObject;
    m_nIdentifier = 0;
    m_nStartTime = 0;
    const uint32 sentinel = 0x101;
    __builtin_memcpy(&m_nType, &sentinel, sizeof(sentinel));
    void* frame = at<void*>(obj, 0x8);
    ext_atomicDestroy(obj);
    ext_frameDestroy(frame);
    m_pRwObject = nullptr;
}

// 0x6E74A4.
void C3dMarker::Render() {
    if (!m_pRwObject)
        return;

    ext_renderStateSet(20, reinterpret_cast<void*>(
                               intptr_t(m_nType == 1 ? 1 : 2)));
    m_mat.UpdateRW();

    CMatrix mat;
    mat.Attach(m_mat.m_pRwMat, false);

    if (static_cast<uint32>(m_nType - 3) <= 1) { // types 3 and 4
        CMatrix orient;
        orient.SetUnity();
        if (!(m_normal.x == 0.0f && m_normal.y == 0.0f &&
              m_normal.z == 1.0f)) {
            CVector right = CrossProduct(CVector(0.0f, 0.0f, 1.0f),
                                         m_normal);
            right.Normalise();
            CVector up = CrossProduct(m_normal, right);
            up.Normalise();
            orient.xx = right.x;
            orient.yx = right.y;
            orient.zx = right.z;
            orient.xy = up.x;
            orient.yy = up.y;
            orient.zy = up.z;
            orient.xz = m_normal.x;
            orient.yz = m_normal.y;
            orient.zz = m_normal.z;
        }
        CMatrix result;
        ext_matrixMul(&result, mat, orient);
        mat = result;
    }

    const float size = m_fSize;
    mat.xx *= size;
    mat.yx *= size;
    mat.zx *= size;
    mat.xy *= size;
    mat.yy *= size;
    mat.zy *= size;
    mat.xz *= size;
    mat.yz *= size;
    mat.zz *= size;
    if (m_nType == 2) { // quirk: at-column stretched x20
        mat.xz *= 20.0f;
        mat.yz *= 20.0f;
        mat.zz *= 20.0f;
    }
    mat.UpdateRW();
    ext_frameUpdateObjects(at<void*>(m_pRwObject, 0x8));

    float alpha;
    if (m_nType <= 6 && ((1u << m_nType) & 0x61u)) { // types 0, 5, 6
        rwColour.a = 0xFF; // quirk: alpha forced opaque
        alpha = 255.0f;
    } else {
        alpha = static_cast<float>(rwColour.a);
    }
    ext_enableAlphaModulate(alpha / 255.0f);
    uint32 colour;
    __builtin_memcpy(&colour, &rwColour, sizeof(colour));
    at<uint32>(m_pMaterial, 0x8) = colour;
    ext_setBrightMarkerColours(m_fBrightness);

    ext_renderStateSet(8, nullptr);
    if (m_nType == 3)
        ext_renderStateSet(20, reinterpret_cast<void*>(intptr_t(1)));
    // RpAtomic render callback at +0x70 (INFERENSI field name).
    auto renderCB = at<void (*)(void*)>(m_pRwObject, 0x70);
    renderCB(m_pRwObject);
    ext_renderStateSet(8, reinterpret_cast<void*>(intptr_t(1)));
    ext_disableAlphaModulate();
    ext_resetAmbientDirectional();
}

// 0x6E776C. pos.z is ignored; the collision/ground probes use the
// matrix position, pos only gates by 2D distance (< 100 units,
// squared 10000.0 at .rodata 0x73E798). LastMapReadX/Y are stamped
// whenever the probes run, even if no ground was found (quirk).
void C3dMarker::UpdateZCoordinate(CVector pos, float size) {
    if (IsZCoordinateUpToDate())
        return;
    const float dx = pos.x - m_mat.tx;
    const float dy = pos.y - m_mat.ty;
    if (dx * dx + dy * dy >= 10000.0f)
        return;
    const CVector& atPos = reinterpret_cast<const CVector&>(m_mat.tx);
    if (!ext_hasCollisionLoaded(atPos, 0))
        return;
    bool found;
    const float ground =
        ext_findGroundZ(m_mat.tx, m_mat.ty, m_mat.tz + 1.0f, &found,
                        nullptr);
    if (found)
        m_mat.tz = ground + size * -0.05f; // .rodata 0x745FF4
    m_LastMapReadX = static_cast<int16>(static_cast<int32>(m_mat.tx));
    m_LastMapReadY = static_cast<int16>(static_cast<int32>(m_mat.ty));
}

// 0x6E7840. Compares as uint16 of the truncated int32 position,
// so e.g. tx = -1.5 matches LastMapReadX = -1 (TERAMATI).
bool C3dMarker::IsZCoordinateUpToDate() {
    return static_cast<uint16>(m_LastMapReadX) ==
               static_cast<uint16>(static_cast<int32>(m_mat.tx)) &&
           static_cast<uint16>(m_LastMapReadY) ==
               static_cast<uint16>(static_cast<int32>(m_mat.ty));
}

// 0x6E7878. IsZCoordinateUpToDate inlined in the original.
void C3dMarker::SetZCoordinateIfNotUpToDate(float z) {
    if (!IsZCoordinateUpToDate())
        m_mat.tz = z;
}
