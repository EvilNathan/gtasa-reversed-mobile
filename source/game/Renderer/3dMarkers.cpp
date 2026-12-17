// C3dMarkers — reimplemented from the arm64 disassembly of the
// locked target. Reversed, NOT verified. TERAMATI unless noted.

#include "3dMarkers.h"

#include "../Maths/Maths.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// ---- statics --------------------------------------------------------
uint8 C3dMarkers::IgnoreRenderLimit;
C3dMarkers::user3dMarkers C3dMarkers::ms_user3dMarkers[5];
RwRGBA C3dMarkers::m_user3dMarkerColor;
C3dMarkers::directionArrows C3dMarkers::ms_directionArrows[5];
RpClump* C3dMarkers::m_pRpClumpArray[7];
C3dMarker C3dMarkers::m_aMarkerArray[32];
int32 C3dMarkers::NumActiveMarkers;
CRGBA C3dMarkers::m_colDiamond;
// m_colDiamondMat: DWARF-declared, no symbol in binary; no definition.
float C3dMarkers::m_angleDiamond;

// ---- externals (asm-label = original mangled name) ------------------
extern char ext_HudColour[] asm("HudColour");
extern char ext_TheCamera[] asm("TheCamera");
extern char ext_ms_imf[] asm("_ZN12CPostEffects6ms_imfE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_nearClip asm("_ZN5CDraw13ms_fNearClipZE");
extern float ext_farClip asm("_ZN5CDraw12ms_fFarClipZE");

void ext_loadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ext_saveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
// CHudColours::GetRGBA(uint8) returns CRGBA by value; CRGBA
// is non-trivial in the original, so the return is sret in
// x8 with this in x0 (TERAMATI 0x51FED0). A local non-trivial
// 4-byte return type reproduces that ABI; declaring an
// explicit out-param shifted every register (r6 crash).
struct CRGBARet {
    uint8 r, g, b, a;
    ~CRGBARet() {}
};
CRGBARet ext_getRGBA(void* self, uint8 index)
    asm("_ZN11CHudColours7GetRGBAEh");
void ext_renderStateGet(int32 state, void* out)
    asm("_Z16RwRenderStateGet13RwRenderStatePv");
void ext_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void ext_frameSetIdentity(void* frame) asm("_Z18RwFrameSetIdentityP7RwFrame");
void ext_frameTranslate(void* frame, const CVector* pos, int32 combine)
    asm("_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType");
void ext_frameUpdateObjects(void* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void ext_frameDestroy(void* frame) asm("_Z14RwFrameDestroyP7RwFrame");
void ext_clumpForAllAtomics(void* clump, void* cb, void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void ext_clumpRender(void* clump) asm("_Z13RpClumpRenderP7RpClump");
void* ext_clumpCreate() asm("_Z13RpClumpCreatev");
void ext_clumpAddAtomic(void* clump, void* atomic)
    asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
void ext_clumpDestroy(void* clump) asm("_Z14RpClumpDestroyP7RpClump");
void ext_atomicDestroy(void* atomic) asm("_Z15RpAtomicDestroyP8RpAtomic");
void* ext_removeRefsCB(void* atomic, void* data)
    asm("_Z12RemoveRefsCBP8RpAtomicPv");
void ext_pushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void ext_popTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
int32 ext_findTxdSlot(const char* name) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void ext_setCurrentTxd(int32 slot, const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void ext_changeDir(const char* dir) asm("_ZN8CFileMgr9ChangeDirEPKc");
void* ext_getModelInfo(const char* name, int32* id)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void ext_requestModel(int32 id, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ext_loadAllRequested(bool priority)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void ext_modelAddRef(void* modelInfo) asm("_ZN14CBaseModelInfo6AddRefEv");
void ext_activateDirectional() asm("_Z19ActivateDirectionalv");
void ext_setAmbientColours(void* colours)
    asm("_Z17SetAmbientColoursP10RwRGBAReal");
void ext_setDirectionalColours(void* colours)
    asm("_Z21SetDirectionalColoursP10RwRGBAReal");
void ext_transformPoints(CVector* out, const CVector* in, int32 count,
                         const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
const CVector& ext_playerCentre(int32 player)
    asm("_Z23FindPlayerCentreOfWorldi");
bool ext_processLineOfSight(const CVector& start, const CVector& end,
                            void* colPoint, void** entity, bool a,
                            bool b, bool c, bool d, bool e, bool f,
                            bool g, bool h)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntity"
        "bbbbbbbb");
bool ext_getWaterLevel(float x, float y, float z, float* level,
                       float* a, float* b)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
// CMatrix operator*(CMatrix, CMatrix) returns by value (sret).
void ext_matrixMul(CMatrix* out, const CMatrix& a, const CMatrix& b)
    asm("_ZmlRK7CMatrixS1_");

// ---- helpers ----------------------------------------------------------
template <typename T>
static T& at(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
static const T& at(const void* base, int32 off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) + off);
}

static constexpr float kPi = 3.1415927410125732f; // .rodata 0x70C190

// Free-slot sentinel dword at +0x60: m_nType=0x101, used=active=0.
static void setSentinel(C3dMarker& m) {
    const uint32 v = 0x101;
    std::memcpy(&m.m_nType, &v, sizeof(v));
}

// C3dMarker::DeleteMarkerObject body, inlined at every call site
// in this TU (TERAMATI). Caller decides the guard condition.
static void deleteMarkerObject(C3dMarker& m) {
    void* obj = m.m_pRwObject;
    m.m_nIdentifier = 0;
    m.m_nStartTime = 0;
    setSentinel(m);
    void* frame = at<void*>(obj, 0x8);
    ext_atomicDestroy(obj);
    ext_frameDestroy(frame);
    m.m_pRwObject = nullptr;
}

// Render-state save/restore slots are fields of CPostEffects::ms_imf.
static int32& stateSlot(int32 off) { return at<int32>(ext_ms_imf, off); }
static void saveRenderStates(bool withState12) {
    ext_renderStateGet(20, &stateSlot(0x140));
    ext_renderStateGet(6, &stateSlot(0x144));
    ext_renderStateGet(8, &stateSlot(0x148));
    if (withState12)
        ext_renderStateGet(12, &stateSlot(0x150));
    ext_renderStateSet(20, reinterpret_cast<void*>(intptr_t(1)));
    ext_renderStateSet(6, reinterpret_cast<void*>(intptr_t(1)));
    ext_renderStateSet(8, nullptr);
    if (withState12)
        ext_renderStateSet(12, nullptr);
}
static void restoreRenderStates(bool withState12) {
    ext_renderStateSet(20, reinterpret_cast<void*>(
                               intptr_t(stateSlot(0x140))));
    ext_renderStateSet(6, reinterpret_cast<void*>(
                              intptr_t(stateSlot(0x144))));
    ext_renderStateSet(8, reinterpret_cast<void*>(
                              intptr_t(stateSlot(0x148))));
    if (withState12)
        ext_renderStateSet(12, reinterpret_cast<void*>(
                                   intptr_t(stateSlot(0x150))));
}

// Shared by Init/LoadMarker: stream model, wrap atomic in a clump.
static RpClump* loadClump(const char* name) {
    int32 id;
    void* modelInfo = ext_getModelInfo(name, &id);
    ext_requestModel(id, 2);
    ext_loadAllRequested(false);
    // Virtual CreateInstance at vtable+0x58 (TERAMATI; name INFERENSI).
    void** vtable = at<void**>(modelInfo, 0);
    auto create = reinterpret_cast<void* (*)(void*)>(vtable[0x58 / 8]);
    void* atomic = create(modelInfo);
    ext_modelAddRef(modelInfo);
    void* clump = ext_clumpCreate();
    void* frame = at<void*>(atomic, 0x8);
    ext_frameSetIdentity(frame);
    ext_clumpAddAtomic(clump, atomic);
    at<void*>(clump, 0x8) = frame;
    return static_cast<RpClump*>(clump);
}

// ---- user 3d markers --------------------------------------------------
int32 C3dMarkers::User3dMarkerFindFirstFreeSlot() {
    for (int32 i = 0; i < 5; i++)
        if (!ms_user3dMarkers[i].bActive)
            return i;
    return -1;
}

int32 C3dMarkers::User3dMarkerSet(float x, float y, float z,
                                  int32 colour) {
    const int32 slot = User3dMarkerFindFirstFreeSlot();
    if (slot < 0)
        return -1;
    user3dMarkers& m = ms_user3dMarkers[slot];
    m.pos = CVector(x, y, z);
    // Quirk: GetRGBA called three times, one byte taken from each.
    CRGBARet c = ext_getRGBA(ext_HudColour,
                             static_cast<uint8>(colour));
    m.r = c.r;
    c = ext_getRGBA(ext_HudColour, static_cast<uint8>(colour));
    m.g = c.g;
    c = ext_getRGBA(ext_HudColour, static_cast<uint8>(colour));
    m.b = c.b;
    m.bActive = true;
    return slot;
}

void C3dMarkers::User3dMarkerDelete(int32 slot) {
    if (static_cast<uint32>(slot) <= 4)
        ms_user3dMarkers[slot].bActive = false;
}

void C3dMarkers::User3dMarkerDeleteAll() {
    for (auto& m : ms_user3dMarkers)
        m.bActive = false;
}

RpAtomic* C3dMarkers::User3dMarkerAtomicCB(RpAtomic* atomic, void*) {
    void* geometry = at<void*>(atomic, 0x30);
    void* material = *at<void**>(geometry, 0x28);
    uint32 colour;
    std::memcpy(&colour, &m_user3dMarkerColor, sizeof(colour));
    at<uint32>(material, 0x8) = colour;
    return nullptr; // quirk: stops RpClumpForAllAtomics iteration
}

void C3dMarkers::User3dMarkersDraw() {
    bool any = false;
    for (auto& m : ms_user3dMarkers) {
        if (!m.bActive)
            continue;
        if (!any)
            saveRenderStates(false);
        CVector pos = m.pos;
        pos.z += std::sin(m_angleDiamond * kPi / 180.0f) * 0.25f;
        void* clump = m_pRpClumpArray[5];
        void* frame = at<void*>(clump, 0x8);
        ext_frameSetIdentity(frame);
        ext_frameTranslate(frame, &pos, 0);
        m_user3dMarkerColor = RwRGBA{static_cast<uint8>(m.r),
                                     static_cast<uint8>(m.g),
                                     static_cast<uint8>(m.b), 255};
        ext_clumpForAllAtomics(
            clump, reinterpret_cast<void*>(&User3dMarkerAtomicCB),
            nullptr);
        ext_clumpRender(clump);
        any = true;
    }
    if (any)
        restoreRenderStates(false);
}

bool C3dMarkers::LoadUser3dMarkers() {
    for (auto& m : ms_user3dMarkers)
        ext_loadData(&m, 0x1C);
    return true;
}

bool C3dMarkers::SaveUser3dMarkers() {
    // Quirk: malloc + copy + save + free per slot.
    for (auto& m : ms_user3dMarkers) {
        void* copy = std::malloc(0x1C);
        std::memcpy(copy, &m, 0x1C);
        ext_saveData(copy, 0x1C);
        std::free(copy);
    }
    return true;
}

// ---- direction arrows ---------------------------------------------------
void C3dMarkers::DirectionArrowsInit() {
    for (auto& a : ms_directionArrows)
        a.bActive = false;
}

int32 C3dMarkers::DirectionArrowFindFirstFreeSlot() {
    for (int32 i = 0; i < 5; i++)
        if (!ms_directionArrows[i].bActive)
            return i;
    return -1;
}

void C3dMarkers::DirectionArrowSet(CVector pos, float size, int32 r,
                                   int32 g, int32 b, int32 a, float nx,
                                   float ny, float nz) {
    const int32 slot = DirectionArrowFindFirstFreeSlot();
    if (slot < 0)
        return;
    directionArrows& arrow = ms_directionArrows[slot];
    pos.z += 3.0f;
    arrow.pos = pos;
    arrow.fSize = size;
    arrow.normal = CVector(nx, ny, nz);
    arrow.r = r;
    arrow.g = g;
    arrow.b = b;
    arrow.a = a;
    arrow.bActive = true;
}

void C3dMarkers::DirectionArrowsDraw() {
    bool any = false;
    for (auto& arrow : ms_directionArrows) {
        if (!arrow.bActive)
            continue;
        if (!any)
            saveRenderStates(true);
        void* clump = m_pRpClumpArray[5];
        void* frame = at<void*>(clump, 0x8);
        ext_frameSetIdentity(frame);
        ext_frameTranslate(frame, &arrow.pos, 0);

        CMatrix frameMat(
            reinterpret_cast<RwMatrixTag*>(static_cast<char*>(frame) +
                                           0x20),
            false);
        frameMat.UpdateRW();
        CMatrix mat;
        mat.m_pRwMat = nullptr;
        mat.m_owner = 0;
        mat.Attach(frameMat.m_pRwMat, false);
        CMatrix orient;
        orient.m_pRwMat = nullptr;
        orient.m_owner = 0;
        orient.SetUnity();
        const CVector& normal = arrow.normal;
        if (normal.x != 0.0f || normal.y != 0.0f || normal.z != 1.0f) {
            CVector right = CrossProduct(CVector(0.0f, 0.0f, 1.0f),
                                         normal);
            right.Normalise();
            CVector up = CrossProduct(normal, right);
            up.Normalise();
            orient.xx = right.x; orient.yx = right.y; orient.zx = right.z;
            orient.xy = up.x;    orient.yy = up.y;    orient.zy = up.z;
            orient.xz = normal.x; orient.yz = normal.y;
            orient.zz = normal.z;
        }
        {
            CMatrix tmp;
            tmp.m_pRwMat = nullptr;
            tmp.m_owner = 0;
            ext_matrixMul(&tmp, mat, orient);
            mat = tmp;
        } // ~tmp, as in original

        auto scaleBasis = [&mat](float s) {
            mat.xx *= s; mat.yx *= s; mat.zx *= s;
            mat.xy *= s; mat.yy *= s; mat.zy *= s;
            mat.xz *= s; mat.yz *= s; mat.zz *= s;
        };
        // Black pass at fSize, coloured pass at 0.8 * fSize.
        scaleBasis(arrow.fSize);
        mat.UpdateRW();
        ext_frameUpdateObjects(frame);
        const uint32 black = 0xFF000000u;
        std::memcpy(&m_user3dMarkerColor, &black, sizeof(black));
        ext_clumpForAllAtomics(
            clump, reinterpret_cast<void*>(&User3dMarkerAtomicCB),
            nullptr);
        ext_clumpRender(clump);
        scaleBasis(0.8f); // .rodata 0x7109BC
        mat.UpdateRW();
        ext_frameUpdateObjects(frame);
        m_user3dMarkerColor = RwRGBA{static_cast<uint8>(arrow.r),
                                     static_cast<uint8>(arrow.g),
                                     static_cast<uint8>(arrow.b),
                                     static_cast<uint8>(arrow.a)};
        ext_clumpForAllAtomics(
            clump, reinterpret_cast<void*>(&User3dMarkerAtomicCB),
            nullptr);
        ext_clumpRender(clump);
        arrow.bActive = false; // one-shot
        any = true;
    }
    if (any)
        restoreRenderStates(true);
}

// ---- lifecycle ----------------------------------------------------------
void C3dMarkers::Init() {
    for (auto& m : m_aMarkerArray) {
        m.m_pRwObject = nullptr;
        setSentinel(m);
        m.m_nIdentifier = 0;
        const uint32 white = 0xFFFFFFFFu;
        std::memcpy(&m.rwColour, &white, sizeof(white));
        m.m_nPulsePeriod = 1024;
        m.m_nRotateRate = 5;
        m.m_nStartTime = 0;
        m.m_fPulseFraction = 0.25f;
        m.m_fStdSize = 1.0f;
        m.m_fSize = 1.0f;
        m.m_fBrightness = 1.0f;
        m.m_fCameraRange = 0.0f;
        m.m_normal = CVector(0.0f, 0.0f, 1.0f);
        m.m_LastMapReadX = 30000;
        // m_LastMapReadY / m_LastMapReadResultZ / m_pMaterial /
        // m_mat / m_OnScreenTestTime untouched (TERAMATI).
        m.m_roofHeight = 65535.0f;
        m.m_lastPosition = CVector(0.0f, 0.0f, 0.0f);
    }
    for (auto*& clump : m_pRpClumpArray)
        clump = nullptr;
    NumActiveMarkers = 0;
    m_angleDiamond = 0.0f;
    // Quirk: FindTxdSlot before PushCurrentTxd; ChangeDir("\\")
    // is never restored.
    const int32 slot = ext_findTxdSlot("particle");
    ext_pushTxd();
    ext_setCurrentTxd(slot, nullptr);
    ext_changeDir("\\");
    m_pRpClumpArray[1] = loadClump("cylinder");
    m_pRpClumpArray[4] = loadClump("hoop");
    RpClump* diamond = loadClump("diamond_3");
    m_pRpClumpArray[0] = diamond;
    m_pRpClumpArray[5] = diamond;
    m_pRpClumpArray[6] = diamond;
    ext_popTxd();
}

void C3dMarkers::Shutdown() {
    for (auto& m : m_aMarkerArray)
        if (m.m_pRwObject)
            deleteMarkerObject(m);
    for (int32 i = 0; i < 7; i++) {
        void* clump = m_pRpClumpArray[i];
        if (!clump)
            continue;
        ext_clumpForAllAtomics(
            clump, reinterpret_cast<void*>(&ext_removeRefsCB), nullptr);
        ext_clumpDestroy(clump);
        // Null duplicate slots (diamond shared by 0/5/6) so each
        // clump is destroyed once; original is unrolled.
        for (int32 j = 0; j < 7; j++)
            if (j != i && m_pRpClumpArray[j] == clump)
                m_pRpClumpArray[j] = nullptr;
        m_pRpClumpArray[i] = nullptr;
    }
}

void C3dMarkers::Update() {
    m_angleDiamond += ext_timeStep * 5.0f;
    for (auto& m : m_aMarkerArray) {
        if (!m.m_bIsUsed)
            continue;
        m.m_mat.UpdateRW();
        ext_frameUpdateObjects(at<void*>(m.m_pRwObject, 0x8));
        m.m_bIsActive = true;
    }
}

void C3dMarkers::Render() {
    NumActiveMarkers = 0;
    ext_activateDirectional();
    // Function-local statics (0xCFE620/0xCFE630 in original).
    static float AmbientL[4];
    static float DirectL[4];
    ext_setAmbientColours(AmbientL);
    ext_setDirectionalColours(DirectL);
    User3dMarkersDraw();
    for (auto& m : m_aMarkerArray) {
        if (!m.m_bIsActive) {
            if (m.m_pRwObject)
                deleteMarkerObject(m);
            continue;
        }
        // Range gate: far markers only render if forced or type 4.
        bool render = m.m_fCameraRange < 150.0f || IgnoreRenderLimit ||
                      m.m_nType == 4;
        if (render) {
            CVector p(m.m_mat.tx, m.m_mat.ty, m.m_mat.tz);
            ext_transformPoints(&p, &p, 1, ext_TheCamera + 0xA60);
            render = !(p.y + 2.0f < ext_nearClip ||
                       p.y - 2.0f > ext_farClip ||
                       p.y * at<float>(ext_TheCamera, 0xB54) +
                               p.x * at<float>(ext_TheCamera, 0xB50) >
                           2.0f ||
                       p.y * at<float>(ext_TheCamera, 0xB60) +
                               p.x * at<float>(ext_TheCamera, 0xB5C) >
                           2.0f ||
                       p.z * at<float>(ext_TheCamera, 0xB70) +
                               p.y * at<float>(ext_TheCamera, 0xB6C) >
                           2.0f ||
                       p.z * at<float>(ext_TheCamera, 0xB7C) +
                               p.y * at<float>(ext_TheCamera, 0xB78) >
                           2.0f);
        }
        if (render)
            m.Render();
        NumActiveMarkers++;
        m.m_bIsUsed = false;
        m.m_bIsActive = false;
    }
    DirectionArrowsDraw();
}

void C3dMarkers::ForceRender(uint8 force) {
    IgnoreRenderLimit = force;
}

RpClump* C3dMarkers::LoadMarker(const char* name) {
    return loadClump(name);
}

// ---- placement ------------------------------------------------------------
void C3dMarkers::PlaceMarkerCone(unsigned long long id, CVector& pos, float size,
                                 uint8 r, uint8 g, uint8 b, uint8 /*a*/,
                                 uint16 pulsePeriod, float pulseFraction,
                                 int16 /*rotateRate*/, uint8 flag) {
    const void* camMatrix = at<void*>(ext_TheCamera, 0x18);
    const CVector& camPos =
        camMatrix ? at<CVector>(camMatrix, 0x30)
                  : at<CVector>(ext_TheCamera, 0x8);
    const float dx = pos.x - camPos.x;
    const float dy = pos.y - camPos.y;
    const float dz = pos.z - camPos.z;
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist < 1.6f) // .rodata 0x73EB00
        return;
    // Quirks: alpha argument ignored (m_colDiamond.a used),
    // rotateRate forced to 0, normal/flag zeroed.
    PlaceMarker(id, flag ? 5 : 6, pos, size, r, g, b, m_colDiamond.a,
                pulsePeriod, pulseFraction, 0, 0.0f, 0.0f, 0.0f,
                false);
}

C3dMarker* C3dMarkers::PlaceMarkerSet(unsigned long long id, uint16 type,
                                      CVector& pos, float size,
                                      uint8 r, uint8 g, uint8 b,
                                      uint8 a, uint16 pulsePeriod,
                                      float pulseFraction,
                                      int16 /*rotateRate*/) {
    // Quirks: alpha divided by 3, rotateRate forced to 1.
    const int32 alpha = static_cast<int32>(static_cast<float>(a) / 3.0f);
    return PlaceMarker(id, type, pos, size, r, g, b,
                       static_cast<uint8>(alpha), pulsePeriod,
                       pulseFraction, 1, 0.0f, 0.0f, 0.0f, false);
}

static float scaledStdSize(float size, float dist) {
    if (dist >= 25.0f)
        return size;
    if (dist <= 5.0f)
        return size + size * -0.3f; // .rodata 0x73E3C8
    return size + ((25.0f - dist) * (size * -0.3f)) / 20.0f;
}
static uint8 scaledAlpha(uint8 a, float size, float dist) {
    if (dist >= size + 12.0f)
        return a;
    const float alpha = static_cast<float>(a);
    if (dist <= size + 1.0f)
        return static_cast<uint8>(
            static_cast<int32>(alpha * 0.65f)); // .rodata 0x73DA4C
    return static_cast<uint8>(static_cast<int32>(
        alpha + (((size + 12.0f - dist) * -0.35f) / 11.0f) * alpha));
}

C3dMarker* C3dMarkers::PlaceMarker(unsigned long long id, uint16 type, CVector& pos,
                                   float size, uint8 r, uint8 g,
                                   uint8 b, uint8 a, uint16 pulsePeriod,
                                   float pulseFraction,
                                   int16 rotateRate, float nx, float ny,
                                   float nz, bool flag) {
    const CVector& centre = ext_playerCentre(0);
    const float dx = pos.x - centre.x;
    const float dy = pos.y - centre.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (type == 2)
        dist *= 0.25f;
    if (type > 6)
        return nullptr;

    C3dMarker* marker = nullptr;
    for (auto& m : m_aMarkerArray) {
        if (!m.m_bIsUsed && m.m_nIdentifier == id) {
            marker = &m;
            break;
        }
    }
    if (!marker) {
        for (auto& m : m_aMarkerArray) {
            if (m.m_nType == 0x101) {
                marker = &m;
                break;
            }
        }
    }
    if (!marker) {
        // Steal the farthest marker of a stealable type (0/3/5/6).
        if (!((0x69u >> type) & 1u))
            return nullptr;
        for (auto& m : m_aMarkerArray) {
            if (dist < m.m_fCameraRange && m.m_nType <= 6 &&
                ((1u << m.m_nType) & 0x69u) &&
                (!marker || m.m_fCameraRange > marker->m_fCameraRange))
                marker = &m;
        }
        if (!marker)
            return nullptr;
        marker->m_nType = 0x101;
    }
    C3dMarker& m = *marker;
    m.m_fCameraRange = dist;

    if (m.m_nIdentifier == id && m.m_nType == type) {
        // Existing marker: update in place.
        if (type == 0 || type == 5) {
            const float objField =
                at<float>(m.m_pRwObject, 0x44); // raw, TERAMATI
            const CVector& last = m.m_lastPosition;
            const float d2 = last.y * last.y + last.x * last.x +
                             last.z * last.z;
            if (d2 < 0.0001f ||
                static_cast<uint32>(ext_timeMs - m.m_OnScreenTestTime) >=
                    2000) {
                m.m_OnScreenTestTime = ext_timeMs;
                if (last.x != pos.x || last.y != pos.y ||
                    last.z != pos.z) {
                    m.m_lastPosition = pos;
                    CVector start(pos.x, pos.y, pos.z - 1.5f);
                    char colPoint[0x28];
                    void* entity = nullptr;
                    const bool hit = ext_processLineOfSight(
                        start, pos, colPoint, &entity, true, false,
                        false, false, false, false, false, false);
                    m.m_roofHeight =
                        hit ? at<float>(colPoint, 0x8) : 65535.0f;
                }
            }
            if (m.m_roofHeight < 65535.0f) {
                size *= 0.5f;
                pos.z = m.m_roofHeight + objField * -0.1f;
            }
        }
        if (type == 5 || type == 6) {
            const float amp = m.m_roofHeight < 65535.0f ? 0.15f : 0.3f;
            pos.z += std::sin(m_angleDiamond * kPi / 180.0f) * amp;
        }
        float stdSize;
        if ((1u << type) & 0x69u) {
            stdSize = scaledStdSize(size, dist);
            m.m_fStdSize = stdSize;
        } else {
            stdSize = m.m_fStdSize;
        }
        if (type != 3)
            m.rwColour.a = scaledAlpha(a, size, dist);
        // .rodata 0x7134D8 is -0.0f (TERAMATI): pulse term vanishes.
        m.m_fSize = stdSize + (stdSize * pulseFraction) * -0.0f;
        if (m.m_nRotateRate != 0) {
            const float tx = m.m_mat.tx, ty = m.m_mat.ty,
                        tz = m.m_mat.tz;
            m.m_mat.RotateZ(ext_timeStep *
                            static_cast<float>(m.m_nRotateRate) * kPi /
                            180.0f);
            m.m_mat.tx = tx;
            m.m_mat.ty = ty;
            if (static_cast<uint16>(m.m_LastMapReadX) !=
                    static_cast<uint16>(static_cast<int32>(tx)) ||
                static_cast<uint16>(m.m_LastMapReadY) !=
                    static_cast<uint16>(static_cast<int32>(ty)))
                m.m_mat.tz = tz;
        }
        if ((1u << type) & 0x63u) { // types 0/1/5/6
            m.m_mat.tx = pos.x;
            m.m_mat.ty = pos.y;
            if (static_cast<uint16>(m.m_LastMapReadX) !=
                    static_cast<uint16>(static_cast<int32>(pos.x)) ||
                static_cast<uint16>(m.m_LastMapReadY) !=
                    static_cast<uint16>(static_cast<int32>(pos.y)))
                m.m_mat.tz = pos.z;
            if (type == 1) {
                float level;
                if (ext_getWaterLevel(pos.x, pos.y, m.m_mat.tz, &level,
                                      nullptr, nullptr) &&
                    level >= m.m_mat.tz)
                    m.m_mat.tz = level;
                else
                    m.UpdateZCoordinate(centre, size);
            }
        } else if ((1u << type) & 0x14u) { // types 2/4
            m.m_mat.tx = pos.x;
            m.m_mat.ty = pos.y;
            if (type == 2 && flag) {
                if (static_cast<uint16>(m.m_LastMapReadX) !=
                        static_cast<uint16>(static_cast<int32>(pos.x)) ||
                    static_cast<uint16>(m.m_LastMapReadY) !=
                        static_cast<uint16>(static_cast<int32>(pos.y)))
                    m.m_mat.tz = pos.z;
                m.UpdateZCoordinate(pos, 10.0f);
            } else {
                m.m_mat.tz = pos.z;
            }
        }
        // type 3: translation untouched.
    } else {
        // New marker in this slot.
        if (m.m_nIdentifier != 0)
            deleteMarkerObject(m);
        m.m_LastMapReadX = 30000;
        if (type == 5 || type == 6)
            pos.z += std::sin(m_angleDiamond * kPi / 180.0f) * 0.3f;
        m.m_mat.SetTranslate(pos.x, pos.y, pos.z);
        m.AddMarker(id, type, size, r, g, b, a, pulsePeriod,
                    pulseFraction, rotateRate);
        if (type == 1) {
            float level;
            if (ext_getWaterLevel(m.m_mat.tx, m.m_mat.ty, m.m_mat.tz,
                                  &level, nullptr, nullptr) &&
                level >= m.m_mat.tz)
                m.m_mat.tz = level;
            else
                m.UpdateZCoordinate(centre, size);
            m.m_mat.UpdateRW();
            m.rwColour.a = scaledAlpha(a, size, dist);
        } else {
            m.m_mat.UpdateRW();
            if ((1u << type) & 0x69u)
                m.m_fStdSize = scaledStdSize(size, dist);
            if (type != 3)
                m.rwColour.a = scaledAlpha(a, size, dist);
        }
    }
    m.m_normal = CVector(nx, ny, nz);
    m.m_bIsUsed = true;
    return marker;
}
