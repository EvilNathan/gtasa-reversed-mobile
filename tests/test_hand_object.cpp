// Host tests for CHandObject (reversed, NOT verified on
// device). Externals already reversed in other TUs get weak
// recording stubs here (strong definitions there win when
// linked into the full lib); unreversed/wrapper-known
// externals get strong recording stubs so they win over the
// weak inert stubs in collision_stubs.cpp. Recording checks
// only run when the weak stubs are the ones actually called.

#include "../source/game/Objects/HandObject.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- recording state -----------------------------------------------------
static char g_order[64];
static int g_orderLen;
static void note(char c) {
    g_order[g_orderLen++] = c;
    g_order[g_orderLen] = 0;
}
static void resetOrder() { g_orderLen = 0; g_order[0] = 0; }
static bool g_stubbed; // weak CObject ctor stub ran

alignas(16) static char g_ownerBuf[0x200];
alignas(16) static char g_handClump[0x40];
alignas(16) static char g_ownerClump[0x40];
alignas(16) static char g_hierarchy[0x40];
alignas(16) static char g_nodeInfo[32 * 0x18];
static float g_matrices[16][16];
alignas(16) static char g_handMatrix[0x50];
alignas(16) static char g_frame[0x80];
alignas(16) static char g_atomic[0x40];
alignas(16) static char g_geometry[0x40];
alignas(16) static char g_material[0x40];
static void* g_materials[1] = {g_material};
alignas(16) static char g_texture[0x40];
alignas(16) static char g_ownerInfo[0x60];
alignas(16) static char g_handInfo[0x60];

static void* g_lastThis;
static void* g_lastMaterial;
static void* g_lastArg;
static long g_lastInt;
static int g_boneReturn = 2;
static void* g_textureQueue[4];
static int g_textureCalls;
static char g_textureNames[4][64];
static int g_transformCalls;
static int g_deleteCalls;

static void resetMatrices() {
    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 16; j++)
            g_matrices[i][j] = static_cast<float>(i * 100 + j);
}
static void setNodeFlags(int index, uint32 flags) {
    std::memcpy(g_nodeInfo + index * 0x18 + 8, &flags, 4);
}

// ---- weak stubs: reversed elsewhere --------------------------------------
__attribute__((weak)) void stub_objectCtor(void* self)
    asm("_ZN7CObjectC2Ev");
__attribute__((weak)) void stub_objectCtor(void* self) {
    note('C');
    g_stubbed = true;
    std::memset(self, 0, sizeof(CObject));
    CObject* o = static_cast<CObject*>(self);
    o->m_pRwObject = reinterpret_cast<RwObject*>(g_handClump);
    o->m_pMat = reinterpret_cast<CMatrix*>(g_handMatrix);
    o->m_nFlags.bUsesCollision = 1;  // ctor must clear
    o->m_nFlags.bIsVisible = 1;      // must survive
    o->m_nFlags.bdummy = 0xA5A5A5A5u;
    // m_info raw byte: type 5, status 28 -> ctor keeps type,
    // status becomes 2 (byte 0x15).
    reinterpret_cast<uint8*>(self)[0x5A] = 0xE5;
}
__attribute__((weak)) void stub_objectDtor(void*)
    asm("_ZN7CObjectD2Ev");
__attribute__((weak)) void stub_objectDtor(void*) { note('D'); }
__attribute__((weak)) void stub_setIsStatic(void*, bool v)
    asm("_ZN7CObject11SetIsStaticEb");
__attribute__((weak)) void stub_setIsStatic(void*, bool v) {
    note('S');
    g_lastInt = v;
}
__attribute__((weak)) void stub_setModelIndex(void*, uint32 v)
    asm("_ZN7CEntity13SetModelIndexEj");
__attribute__((weak)) void stub_setModelIndex(void*, uint32 v) {
    note('M');
    g_lastInt = static_cast<long>(v);
}
__attribute__((weak)) void stub_updateRpHAnim(void* self)
    asm("_ZN7CEntity13UpdateRpHAnimEv");
__attribute__((weak)) void stub_updateRpHAnim(void* self) {
    note('U');
    g_lastThis = self;
}
__attribute__((weak)) void stub_updateRwFrame(void* self)
    asm("_ZN7CEntity13UpdateRwFrameEv");
__attribute__((weak)) void stub_updateRwFrame(void* self) {
    note('F');
    g_lastThis = self;
}
__attribute__((weak)) void stub_removeAndAdd(void* self)
    asm("_ZN9CPhysical12RemoveAndAddEv");
__attribute__((weak)) void stub_removeAndAdd(void* self) {
    note('A');
    g_lastThis = self;
}
__attribute__((weak)) void stub_objectRender(void* self)
    asm("_ZN7CObject6RenderEv");
__attribute__((weak)) void stub_objectRender(void* self) {
    note('R');
    g_lastThis = self;
}
__attribute__((weak)) void stub_matrixCtor(void* self, void* src,
                                           bool owner)
    asm("_ZN7CMatrixC1EP11RwMatrixTagb");
__attribute__((weak)) void stub_matrixCtor(void* self, void* src,
                                           bool owner) {
    note('X');
    g_lastArg = src;
    g_lastInt = owner;
    std::memset(self, 0, 0x50);
    std::memcpy(self, src, 0x40);
}
__attribute__((weak)) void* stub_matrixAssign(void* self,
                                              const void* src)
    asm("_ZN7CMatrixaSERKS_");
__attribute__((weak)) void* stub_matrixAssign(void* self,
                                              const void* src) {
    note('=');
    std::memcpy(self, src, 0x50);
    return self;
}
__attribute__((weak)) void stub_matrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void stub_matrixDtor(void*) { note('x'); }
__attribute__((weak)) void stub_matrixUpdateRw(const void*,
                                               void* arg)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void stub_matrixUpdateRw(const void*,
                                               void* arg) {
    note('W');
    g_lastArg = arg;
}
__attribute__((weak)) void stub_transformUpdateRw(const void*,
                                                  void* arg)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
__attribute__((weak)) void stub_transformUpdateRw(const void*,
                                                  void* arg) {
    note('w');
    g_lastArg = arg;
}
__attribute__((weak)) void stub_clumpInit(void* clump)
    asm("_Z20RpAnimBlendClumpInitP7RpClump");
__attribute__((weak)) void stub_clumpInit(void* clump) {
    note('I');
    g_lastArg = clump;
}
__attribute__((weak)) void stub_setCurrentTxd(int32 txd,
                                              const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void stub_setCurrentTxd(int32 txd,
                                              const char* name) {
    note('T');
    g_lastInt = txd;
    g_lastArg = const_cast<char*>(name);
}
__attribute__((weak)) void* stub_objectNew(std::size_t size)
    asm("_ZN7CObjectnwEm");
__attribute__((weak)) void* stub_objectNew(std::size_t size) {
    return std::malloc(size);
}
__attribute__((weak)) void stub_objectDelete(void* p)
    asm("_ZN7CObjectdlEPv");
__attribute__((weak)) void stub_objectDelete(void* p) {
    g_deleteCalls++;
    std::free(p);
}
__attribute__((weak)) void* stub_msModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) int32 stub_typeOfMirror
    asm("_ZN8CMirrors12TypeOfMirrorE");

// ---- strong stubs: unreversed / wrapper-known ----------------------------
void* stub_getHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* stub_getHierarchy(void* clump) {
    note('H');
    g_lastArg = clump;
    return g_hierarchy;
}
int32 stub_boneIndex(void*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 stub_boneIndex(void*, int32 id) {
    note('B');
    g_lastInt = id;
    return g_boneReturn;
}
void* stub_matrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* stub_matrixArray(void*) {
    note('G');
    return g_matrices;
}
void* stub_textureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
void* stub_textureRead(const char* name, const char* mask) {
    note('K');
    CHECK(mask == nullptr);
    std::strncpy(g_textureNames[g_textureCalls], name, 63);
    return g_textureQueue[g_textureCalls++];
}
void* stub_firstAtomic(void* clump) asm("_Z14GetFirstAtomicP7RpClump");
void* stub_firstAtomic(void* clump) {
    note('a');
    g_lastArg = clump;
    return g_atomic;
}
void stub_setTexture(void* material, void* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
void stub_setTexture(void* material, void* texture) {
    note('t');
    g_lastMaterial = material;
    g_lastArg = texture;
}
alignas(16) static char g_engineTable[0x240];
static void* g_engineTableHolder = g_engineTable;
void* stub_rwEngineInstance asm("RwEngineInstance") =
    &g_engineTableHolder;
static void engineTransform(char* name) {
    g_transformCalls++;
    std::strcat(name, "2");
}

// ---- weak inert stubs for the remaining vtable slots ---------------------
#define STUB(mangled)                                                      \
    extern "C" __attribute__((weak)) void stub_##mangled()                 \
        asm(#mangled);                                                     \
    extern "C" __attribute__((weak)) void stub_##mangled() {}
STUB(_ZN7CEntity3AddERK5CRect)
STUB(_ZN7CEntity14DeleteRwObjectEv)
STUB(_ZN7CEntity21SetModelIndexNoCreateEj)
STUB(_ZN7CEntity30FlagToDestroyWhenNextProcessedEv)
STUB(_ZN7CObject13SetupLightingEv)
STUB(_ZN7CObject14CreateRwObjectEv)
STUB(_ZN7CObject14RemoveLightingEb)
STUB(_ZN7CObject30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_)
STUB(_ZN7CObject31SpecialEntityCalcCollisionStepsERbS0_)
STUB(_ZN7CObject8TeleportE7CVectorh)
STUB(_ZN9CPhysical3AddEv)
STUB(_ZN9CPhysical6RemoveEv)
STUB(_ZN9CPhysical12ProcessShiftEv)
STUB(_ZN9CPhysical13TestCollisionEb)
STUB(_ZN9CPhysical16ProcessCollisionEv)
STUB(_ZNK9CPhysical12GetBoundRectEv)
#undef STUB

static CEntity* ownerEntity() {
    return reinterpret_cast<CEntity*>(g_ownerBuf);
}
static CPed* ownerPed() { return reinterpret_cast<CPed*>(g_ownerBuf); }

int main() {
    CHECK(sizeof(CHandObject) == 0x218);

    // Fixtures.
    std::memset(g_ownerBuf, 0, sizeof(g_ownerBuf));
    ownerEntity()->m_pRwObject =
        reinterpret_cast<RwObject*>(g_ownerClump);
    ownerEntity()->m_nModelIndex = 7;
    float lighting = 0.375f;
    std::memcpy(g_ownerBuf + 0x188, &lighting, 4);
    std::memset(g_ownerInfo, 0, sizeof(g_ownerInfo));
    std::memset(g_handInfo, 0, sizeof(g_handInfo));
    auto* ownerInfo =
        reinterpret_cast<CBaseModelInfo*>(g_ownerInfo);
    auto* handInfo = reinterpret_cast<CBaseModelInfo*>(g_handInfo);
    ownerInfo->m_txdIndex = 42;
    std::strcpy(ownerInfo->m_modelName, "handtex");
    handInfo->m_alpha = 0x12;
    stub_msModelInfoPtrs[7] = g_ownerInfo;
    stub_msModelInfoPtrs[394] = g_handInfo;
    stub_msModelInfoPtrs[395] = g_handInfo;
    void* nodeInfoPtr = g_nodeInfo;
    std::memcpy(g_hierarchy + 0x18, &nodeInfoPtr, 8);
    void* framePtr = g_frame;
    std::memcpy(g_handClump + 8, &framePtr, 8);
    void* geometryPtr = g_geometry;
    std::memcpy(g_atomic + 0x30, &geometryPtr, 8);
    void** materialsPtr = g_materials;
    std::memcpy(g_geometry + 0x28, &materialsPtr, 8);
    void* transformPtr =
        reinterpret_cast<void*>(&engineTransform);
    std::memcpy(g_engineTable + 0x230, &transformPtr, 8);
    resetMatrices();

    // Ctor, left hand, texture found on first read.
    g_textureQueue[0] = g_texture;
    g_textureCalls = 0;
    g_transformCalls = 0;
    g_boneReturn = 2;
    resetOrder();
    alignas(16) static char buf[sizeof(CHandObject)];
    CHandObject* p = ::new (buf) CHandObject(394, ownerPed(), true);
    CHECK(p->m_pOwner == ownerPed());
    CHECK(p->m_boneIndex == 2);
    CHECK(p->m_pTexture ==
          reinterpret_cast<RwTexture*>(g_texture));
    CHECK(p->m_firstFrame == 1);
    CHECK(p->ObjectCreatedBy == 5);
    CHECK(handInfo->m_alpha == 0xFF);
    CHECK(g_textureCalls == 1);
    CHECK(g_transformCalls == 0);
    CHECK(std::strcmp(g_textureNames[0], "handtex") == 0);
    if (g_stubbed) {
        CHECK(std::strcmp(g_order, "CHUBMITKS") == 0);
        CHECK(p->m_nFlags.bUsesCollision == 0);
        CHECK(p->m_nFlags.bIsVisible == 1);
        CHECK(p->m_nFlags.bStreamingDontDelete == 1);
        CHECK(p->m_nFlags.bLightObject == 1);
        CHECK(p->m_nFlags.bdummy == 0xA5A5A5A5u);
        CHECK(reinterpret_cast<uint8*>(p)[0x5A] == 0x15);
    }

    // ProcessControl: bone matrix copied, bit 5 set, RemoveAndAdd.
    p->m_nFlags.bIsInSafePosition = 0;
    resetOrder();
    p->ProcessControl();
    CHECK(p->m_nFlags.bIsInSafePosition == 1);
    if (g_stubbed) {
        CHECK(std::strcmp(g_order, "HGX=xA") == 0);
        float* copied = reinterpret_cast<float*>(g_handMatrix);
        CHECK(copied[12] == g_matrices[2][12]);
        CHECK(copied[0] == g_matrices[2][0]);
    }

    // PreRender first frame: walk skipped, flag cleared.
    resetMatrices();
    resetOrder();
    p->PreRender();
    CHECK(p->m_firstFrame == 0);
    CHECK(g_matrices[3][0] == 300.0f);
    CHECK(ownerEntity()->m_nFlags.bDontUpdateHierarchy == 1);
    CHECK(p->m_lightingFromCollision == lighting);
    if (g_stubbed) {
        CHECK(std::strcmp(g_order, "HUGX=xWFU") == 0);
        CHECK(g_lastArg == g_frame + 0x20);
    }

    // PreRender second frame: subtree basis zeroing walk.
    // bone=2; node flags drive depth: 3:+1 4:+1 5:-1 6:scan
    // (7:0 8:+1) 9:-1 10:-1 11:-1 -> exit. Mats 3..11 zeroed.
    resetMatrices();
    for (int i = 0; i < 32; i++)
        setNodeFlags(i, 0);
    setNodeFlags(3, 2);
    setNodeFlags(4, 2);
    setNodeFlags(5, 1);
    setNodeFlags(6, 0);
    setNodeFlags(7, 0);
    setNodeFlags(8, 2);
    setNodeFlags(9, 1);
    setNodeFlags(10, 1);
    setNodeFlags(11, 1);
    p->PreRender();
    for (int i = 3; i <= 11; i++) {
        CHECK(g_matrices[i][0] == 0.0f && g_matrices[i][1] == 0.0f &&
              g_matrices[i][2] == 0.0f && g_matrices[i][4] == 0.0f &&
              g_matrices[i][5] == 0.0f && g_matrices[i][6] == 0.0f &&
              g_matrices[i][8] == 0.0f && g_matrices[i][9] == 0.0f &&
              g_matrices[i][10] == 0.0f);
        // pads + position kept
        CHECK(g_matrices[i][3] == i * 100 + 3);
        CHECK(g_matrices[i][12] == i * 100 + 12);
    }
    CHECK(g_matrices[2][0] == 200.0f);  // own bone untouched
    CHECK(g_matrices[12][0] == 1200.0f); // past subtree untouched

    // Render: spheremap mirror skips everything.
    stub_typeOfMirror = 3;
    resetOrder();
    p->Render();
    CHECK(g_orderLen == 0);
    stub_typeOfMirror = 0;
    resetOrder();
    p->Render();
    if (g_stubbed)
        CHECK(std::strcmp(g_order, "atR") == 0);
CHECK(g_lastMaterial == g_material);
    p->~CHandObject();

    // Ctor, right hand, texture only after engine transform.
    g_textureQueue[0] = nullptr;
    g_textureQueue[1] = g_texture;
    g_textureCalls = 0;
    g_transformCalls = 0;
    resetOrder();
    CHandObject* q = ::new (buf) CHandObject(395, ownerPed(), false);
    CHECK(q->m_pTexture ==
          reinterpret_cast<RwTexture*>(g_texture));
    CHECK(g_textureCalls == 2);
    CHECK(g_transformCalls == 1);
    CHECK(std::strcmp(g_textureNames[0], "handtex") == 0);
    CHECK(std::strcmp(g_textureNames[1], "handtex2") == 0);
    if (g_stubbed)
        CHECK(std::strcmp(g_order, "CHUBMITKKS") == 0);
    q->~CHandObject();

    // Heap path: inherited CObject operator new/delete (D0).
    g_textureQueue[0] = g_texture;
    g_textureCalls = 0;
    g_deleteCalls = 0;
    resetOrder();
    CHandObject* heap = new CHandObject(394, ownerPed(), true);
    delete heap;
    if (g_stubbed) {
        CHECK(g_deleteCalls == 1);
        CHECK(std::strstr(g_order, "D") != nullptr);
    }

    if (failures == 0)
        std::printf("test_hand_object: all checks passed\n");
    return failures ? 1 : 0;
}
