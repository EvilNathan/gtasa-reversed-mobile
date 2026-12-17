// Host tests for MiscFree4 (OSWOpenFile, TestModelIndices,
// CheckReferences, GetTextureCorners,
// CPool<COctTree, COctTree>::~CPool,
// ForceVehiclePipeOnAtomicCB). No device. Externals already
// reversed elsewhere (OS_FileOpen, CFileMgr::ms_dirName,
// CCarFXRenderer::CustomCarPipeAtomicSetup) are stubbed
// weak and recording, so the strong real definitions win
// if ever linked in; no libc/std::/vtable stubs. CEntity
// and RpAtomic are raw storage (no ctor runs, no vptr
// asserted); the pool storage is raw operator new[] memory
// matching the destructor's operator delete[].
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_misc_free4.cpp
//       source/game/Core/MiscFree4.cpp -o /tmp/test_misc_free4
#undef NDEBUG
#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>

#include "../source/game/Core/MiscFree4.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- weak recording stubs: already reversed -------------------
static int osOpenCalls = 0;
static OSFileDataArea osOpenArea;
static OSFileAccessType osOpenAccess;
static char osOpenName[600];
static OSFileError osOpenResult = OSFE_NoError;
static void* osOpenHandle = nullptr;

__attribute__((weak)) OSFileError
OS_FileOpen(OSFileDataArea area, void** file, const char* name,
            OSFileAccessType access) {
    ++osOpenCalls;
    osOpenArea = area;
    osOpenAccess = access;
    std::strcpy(osOpenName, name);
    *file = osOpenHandle;
    return osOpenResult;
}

__attribute__((weak)) char CFileMgr::ms_dirName[128];

static int carPipeCalls = 0;
static RpAtomic* carPipeAtomic = nullptr;

__attribute__((weak)) void
CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic* atomic) {
    ++carPipeCalls;
    carPipeAtomic = atomic;
}

// --- symbols under test with no header declaration ------------
extern "C" void CPoolCOctTreeD2(COctTreePool* pool)
    asm("_ZN5CPoolI8COctTreeS0_ED2Ev");
extern "C" void CPoolCOctTreeD2(COctTreePool* pool);

RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void* data)
    asm("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv");
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void* data);

namespace {

void CheckCorners(int32 x, int32 y, float xMin, float yMin,
                  float xMax, float yMax) {
    CVector2D corners[4];
    for (auto& c : corners) {
        c.x = 12345.0f;
        c.y = -12345.0f;
    }
    GetTextureCorners(x, y, corners);
    CHECK(corners[0].x == xMin && corners[0].y == yMin);
    CHECK(corners[1].x == xMax && corners[1].y == yMin);
    CHECK(corners[2].x == xMax && corners[2].y == yMax);
    CHECK(corners[3].x == xMin && corners[3].y == yMax);
}

COctTree* RawStorage(int32 count) {
    return static_cast<COctTree*>(
        ::operator new[](sizeof(COctTree) * count));
}

} // namespace

int main() {
    CHECK(sizeof(COctTreePool) == 0x20);
    CHECK(sizeof(COctTree) == 0x30);
    CHECK(sizeof(CVector2D) == 0x8);

    // --- OSWOpenFile: prefix unless ':' anywhere in name ---
    std::strcpy(CFileMgr::ms_dirName, "DIR\\");
    void* handle = nullptr;
    void* sentinel = &handle;
    osOpenHandle = sentinel;
    osOpenResult = OSFE_FileNotFound;

    osOpenCalls = 0;
    CHECK(OSWOpenFile(OSFDA_User, &handle, "file.dat",
                      OSFAT_Read) == OSFE_FileNotFound);
    CHECK(osOpenCalls == 1);
    CHECK(osOpenArea == OSFDA_User);
    CHECK(osOpenAccess == OSFAT_Read);
    CHECK(std::strcmp(osOpenName, "DIR\\file.dat") == 0);
    CHECK(handle == sentinel); // handle passes through

    // Empty name opens the directory string itself.
    CHECK(OSWOpenFile(OSFDA_Storage, &handle, "", OSFAT_Write) ==
          OSFE_FileNotFound);
    CHECK(std::strcmp(osOpenName, "DIR\\") == 0);
    CHECK(osOpenArea == OSFDA_Storage);
    CHECK(osOpenAccess == OSFAT_Write);

    // ':' anywhere bypasses the prefix verbatim (quirk).
    osOpenResult = OSFE_NoError;
    const char* colonNames[] = {"C:\\file.dat", ":file", "a:b",
                                "file:", "sub/dir:x"};
    for (const char* name : colonNames) {
        CHECK(OSWOpenFile(OSFDA_User, &handle, name,
                          OSFAT_ReadWrite) == OSFE_NoError);
        CHECK(std::strcmp(osOpenName, name) == 0);
    }

    // Empty dir name: plain name, no separator added.
    CFileMgr::ms_dirName[0] = '\0';
    OSWOpenFile(OSFDA_User, &handle, "plain.dat", OSFAT_Read);
    CHECK(std::strcmp(osOpenName, "plain.dat") == 0);

    // --- TestModelIndices: empty, callable repeatedly ------
    TestModelIndices();
    TestModelIndices();

    // --- CheckReferences: walk only, nothing written -------
    alignas(CEntity) char entityBuf[sizeof(CEntity)];
    std::memset(entityBuf, 0xA5, sizeof(entityBuf));
    CEntity* entity = reinterpret_cast<CEntity*>(entityBuf);
    entity->pReferences = nullptr;
    CheckReferences(entity); // empty list
    CHECK(entity->pReferences == nullptr);

    CReference nodes[3];
    CEntity* owners[3] = {entity, nullptr, entity};
    for (int i = 0; i < 3; ++i) {
        nodes[i].pNext = i < 2 ? &nodes[i + 1] : nullptr;
        nodes[i].ppReferenceAddress = &owners[i];
    }
    entity->pReferences = &nodes[0];
    CheckReferences(entity);
    // List and owners untouched by the walk.
    CHECK(entity->pReferences == &nodes[0]);
    for (int i = 0; i < 3; ++i) {
        CHECK(nodes[i].pNext == (i < 2 ? &nodes[i + 1] : nullptr));
        CHECK(nodes[i].ppReferenceAddress == &owners[i]);
    }
    CHECK(owners[0] == entity && owners[1] == nullptr &&
          owners[2] == entity);
    // Single node whose ppReferenceAddress is null: never read.
    nodes[0].pNext = nullptr;
    nodes[0].ppReferenceAddress = nullptr;
    CheckReferences(entity);

    // --- GetTextureCorners ---------------------------------
    CheckCorners(6, 5, 0, 0, 500, 500);
    CheckCorners(0, 11, -3000, -3000, -2500, -2500);
    CheckCorners(0, 0, -3000, 2500, -2500, 3000);
    CheckCorners(-1, 12, -3500, -3500, -3000, -3000);
    CheckCorners(12, -1, 3000, 3000, 3500, 3500);
    // int32 wrap kept: INT_MAX tile == -1 tile, INT_MIN y
    // flips to the y == 0 row.
    CheckCorners(INT_MAX, 5, -3500, 0, -3000, 500);
    CheckCorners(6, INT_MIN, 0, 2500, 500, 3000);

    // --- CPool<COctTree, COctTree>::~CPool -----------------
    // m_nSize < 1: returns touching nothing (quirk), even
    // when it owns the arrays.
    for (int32 size : {0, -3}) {
        COctTreePool pool;
        pool.m_aStorage = RawStorage(2);
        pool.m_aFlags =
            static_cast<uint8*>(::operator new[](2));
        pool.m_nSize = size;
        pool.m_nFreeIndex = 7;
        pool.m_bOwnsArrays = true;
        pool.m_bDealWithNoMemory = true;
        COctTree* storage = pool.m_aStorage;
        uint8* flags = pool.m_aFlags;
        CPoolCOctTreeD2(&pool);
        CHECK(pool.m_aStorage == storage);
        CHECK(pool.m_aFlags == flags);
        CHECK(pool.m_nSize == size);
        CHECK(pool.m_nFreeIndex == 7);
        CHECK(pool.m_bOwnsArrays && pool.m_bDealWithNoMemory);
        ::operator delete[](storage);
        ::operator delete[](flags);
    }

    // Owns arrays: both freed (element dtors never run),
    // pointers nulled, size/free index zeroed, flags kept.
    {
        COctTreePool pool;
        pool.m_aStorage = RawStorage(4);
        pool.m_aFlags =
            static_cast<uint8*>(::operator new[](4));
        pool.m_nSize = 4;
        pool.m_nFreeIndex = 3;
        pool.m_bOwnsArrays = true;
        pool.m_bDealWithNoMemory = false;
        CPoolCOctTreeD2(&pool);
        CHECK(pool.m_aStorage == nullptr);
        CHECK(pool.m_aFlags == nullptr);
        CHECK(pool.m_nSize == 0);
        CHECK(pool.m_nFreeIndex == 0);
        CHECK(pool.m_bOwnsArrays); // left as-is
        CHECK(!pool.m_bDealWithNoMemory);
    }

    // Does not own: nothing freed (storage still usable),
    // but pointers are still nulled and counters zeroed.
    {
        COctTreePool pool;
        pool.m_aStorage = RawStorage(2);
        pool.m_aFlags =
            static_cast<uint8*>(::operator new[](2));
        std::memset(reinterpret_cast<uint8*>(pool.m_aStorage), 0x5A,
                    sizeof(COctTree));
        pool.m_aFlags[0] = 0x80;
        pool.m_nSize = 2;
        pool.m_nFreeIndex = 1;
        pool.m_bOwnsArrays = false;
        pool.m_bDealWithNoMemory = true;
        COctTree* storage = pool.m_aStorage;
        uint8* flags = pool.m_aFlags;
        CPoolCOctTreeD2(&pool);
        CHECK(pool.m_aStorage == nullptr);
        CHECK(pool.m_aFlags == nullptr);
        CHECK(pool.m_nSize == 0 && pool.m_nFreeIndex == 0);
        CHECK(!pool.m_bOwnsArrays && pool.m_bDealWithNoMemory);
        CHECK(reinterpret_cast<uint8*>(storage)[0] == 0x5A);
        CHECK(flags[0] == 0x80);
        ::operator delete[](storage);
        ::operator delete[](flags);
    }

    // Owns with one/both pointers null: no crash, still
    // nulled and zeroed.
    for (int variant = 0; variant < 3; ++variant) {
        COctTreePool pool;
        pool.m_aStorage = variant == 1 ? RawStorage(1) : nullptr;
        pool.m_aFlags = variant == 0
                            ? static_cast<uint8*>(
                                  ::operator new[](1))
                            : nullptr;
        pool.m_nSize = 1;
        pool.m_nFreeIndex = 9;
        pool.m_bOwnsArrays = true;
        pool.m_bDealWithNoMemory = true;
        CPoolCOctTreeD2(&pool);
        CHECK(pool.m_aStorage == nullptr);
        CHECK(pool.m_aFlags == nullptr);
        CHECK(pool.m_nSize == 0 && pool.m_nFreeIndex == 0);
    }

    // --- ForceVehiclePipeOnAtomicCB ------------------------
    alignas(RpAtomic) char atomicBuf[sizeof(RpAtomic)];
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(atomicBuf);
    carPipeCalls = 0;
    carPipeAtomic = nullptr;
    CHECK(ForceVehiclePipeOnAtomicCB(atomic, nullptr) == atomic);
    CHECK(carPipeCalls == 1 && carPipeAtomic == atomic);
    // `data` ignored, whatever it holds.
    CHECK(ForceVehiclePipeOnAtomicCB(
              atomic, reinterpret_cast<void*>(0x1234)) == atomic);
    CHECK(carPipeCalls == 2 && carPipeAtomic == atomic);
    // No null check here: nullptr passes to the callee and
    // is returned as-is.
    CHECK(ForceVehiclePipeOnAtomicCB(nullptr, atomic) == nullptr);
    CHECK(carPipeCalls == 3 && carPipeAtomic == nullptr);

    if (failures == 0)
        std::printf("test_misc_free4: OK\n");
    return failures ? 1 : 0;
}
