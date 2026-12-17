// Host tests for the Core/Game.cpp free functions (GameFree,
// reversed, not device-verified). Weak out-of-line stubs for
// the already-reversed externals (CMemoryMgr::MoveMemory,
// CCollisionData::GetLinkPtr); ms_modelInfoPtrs storage and the
// gNumMemMoved counter are reached through their original
// symbols. No libc/libm/std::/new/delete/vtable/typeinfo stubs:
// the fake model-info vtable is a plain function-pointer array
// in this file, memcpy is the real one.

#undef NDEBUG
#include "../source/game/Core/GameFree.h"

#include "../source/game/Collision/ColModel.h" // CColModel layout

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// Original file-static counter, defined in GameFree.cpp.
extern int32 gNumMemMoved asm("_ZL12gNumMemMoved");
// CModelInfo::ms_modelInfoPtrs storage (0xB666E0 in original).
void* g_modelInfoPtrs[20000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// Controllable MoveMemory: identity by default; a mapping entry
// returns `to` and optionally copies `copy` bytes old -> new,
// like a real block move.
struct Mapping {
    void* from;
    void* to;
    std::size_t copy;
};
static std::vector<Mapping> mappings_;
static std::vector<void*> moveCalls_;
static std::vector<std::string> log_;

__attribute__((weak)) void* stubMoveMemory(void* ptr)
    asm("_ZN10CMemoryMgr10MoveMemoryEPv");
__attribute__((weak)) void* stubMoveMemory(void* ptr) {
    moveCalls_.push_back(ptr);
    log_.push_back("MoveMemory");
    for (const Mapping& m : mappings_) {
        if (m.from == ptr) {
            if (m.copy != 0 && m.to != nullptr)
                std::memcpy(m.to, ptr, m.copy);
            return m.to;
        }
    }
    return ptr;
}

// GetLinkPtr stub: returns the controllable link slot address;
// the code under test stores the new data pointer into *slot.
static void* linkItem_ = nullptr;
static int getLinkCalls_ = 0;
__attribute__((weak)) void* stubGetLinkPtr(void* self)
    asm("_ZN14CCollisionData10GetLinkPtrEv");
__attribute__((weak)) void* stubGetLinkPtr(void* self) {
    getLinkCalls_++;
    log_.push_back("GetLinkPtr");
    (void)self;
    return &linkItem_;
}

static void Reset() {
    mappings_.clear();
    moveCalls_.clear();
    log_.clear();
    linkItem_ = nullptr;
    getLinkCalls_ = 0;
    gNumMemMoved = 0;
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
}

// Byte-buffer helpers: fake objects live in alignas(16) arrays,
// fields poked at their TERAMATI offsets.
template <typename T>
static T& At(char* base, std::size_t offset) {
    return *reinterpret_cast<T*>(base + offset);
}
static char* P(char* base, std::size_t offset) { return base + offset; }

static void TestMoveMem() {
    alignas(16) static char buf[0x100];
    void* ptr = nullptr;

    Reset();
    CHECK(!MoveMem(&ptr));
    CHECK(ptr == nullptr);
    CHECK(moveCalls_.empty());
    CHECK(gNumMemMoved == 0);

    // Identity: counter still bumped, pointer untouched.
    Reset();
    ptr = P(buf, 0x10);
    CHECK(!MoveMem(&ptr));
    CHECK(ptr == P(buf, 0x10));
    CHECK(moveCalls_.size() == 1 && moveCalls_[0] == P(buf, 0x10));
    CHECK(gNumMemMoved == 1);

    // Moved.
    Reset();
    ptr = P(buf, 0x10);
    mappings_.push_back({P(buf, 0x10), P(buf, 0x80), 0});
    CHECK(MoveMem(&ptr));
    CHECK(ptr == P(buf, 0x80));
    CHECK(gNumMemMoved == 1);

    // Quirk: moved to nullptr counts as a move.
    Reset();
    ptr = P(buf, 0x10);
    mappings_.push_back({P(buf, 0x10), nullptr, 0});
    CHECK(MoveMem(&ptr));
    CHECK(ptr == nullptr);
    CHECK(gNumMemMoved == 1);
}

// CCollisionData fake: array pointers at 0x08/0x10/0x18/0x20/
// 0x28/0x30, each pointing at a distinct sentinel in `arena`.
struct ColFixture {
    alignas(16) char model[0x38];
    alignas(16) char data[0x58];
    alignas(16) char arena[0x1000];

    ColFixture() { ResetAll(); }
    void ResetAll() {
        std::memset(model, 0, sizeof(model));
        std::memset(data, 0, sizeof(data));
        std::memset(arena, 0, sizeof(arena));
        At<void*>(model, 0x30) = data; // m_pColData
        At<void*>(data, 0x08) = P(arena, 0x00); // spheres
        At<void*>(data, 0x10) = P(arena, 0x10); // boxes
        At<void*>(data, 0x18) = P(arena, 0x20); // lines/disks
        At<void*>(data, 0x20) = P(arena, 0x30); // tri verts
        At<void*>(data, 0x28) = P(arena, 0x40); // triangles
        At<void*>(data, 0x30) = P(arena, 0x50); // planes
    }
    CColModel& Model() {
        return *reinterpret_cast<CColModel*>(model);
    }
    void SetSingleAlloc(bool single) {
        // m_useSingleAlloc is bit 1 of the flag byte at 0x29.
        if (single)
            model[0x29] |= 0x02;
        else
            model[0x29] &= ~0x02;
    }
    void MapAllArraysMoved() {
        // Each array moves +0x400 within the arena.
        for (int i = 0; i < 6; i++)
            mappings_.push_back(
                {P(arena, i * 0x10), P(arena, 0x400 + i * 0x10), 0});
    }
};

static void TestMoveColMultiple() {
    ColFixture f;

    // No data: false, no calls, either bool.
    Reset();
    f.ResetAll();
    At<void*>(f.model, 0x30) = nullptr;
    CHECK(!MoveColModelMemory(f.Model(), true));
    CHECK(!MoveColModelMemory(f.Model(), false));
    CHECK(moveCalls_.empty());
    CHECK(gNumMemMoved == 0);

    // All move, stop=false: everything updated in TERAMATI
    // order (spheres, lines, boxes, verts, triangles, planes)
    // yet the result is false (quirk).
    Reset();
    f.ResetAll();
    f.MapAllArraysMoved();
    CHECK(!MoveColModelMemory(f.Model(), false));
    CHECK(moveCalls_.size() == 6);
    CHECK(moveCalls_[0] == P(f.arena, 0x00));
    CHECK(moveCalls_[1] == P(f.arena, 0x20)); // lines before boxes
    CHECK(moveCalls_[2] == P(f.arena, 0x10));
    CHECK(moveCalls_[3] == P(f.arena, 0x30));
    CHECK(moveCalls_[4] == P(f.arena, 0x40));
    CHECK(moveCalls_[5] == P(f.arena, 0x50));
    CHECK(At<void*>(f.data, 0x08) == P(f.arena, 0x400));
    CHECK(At<void*>(f.data, 0x10) == P(f.arena, 0x410));
    CHECK(At<void*>(f.data, 0x18) == P(f.arena, 0x420));
    CHECK(At<void*>(f.data, 0x20) == P(f.arena, 0x430));
    CHECK(At<void*>(f.data, 0x28) == P(f.arena, 0x440));
    CHECK(At<void*>(f.data, 0x30) == P(f.arena, 0x450));
    CHECK(gNumMemMoved == 6);
    CHECK(getLinkCalls_ == 0);

    // stop=true: first move returns at once, rest untouched.
    Reset();
    f.ResetAll();
    f.MapAllArraysMoved();
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(moveCalls_.size() == 1);
    CHECK(At<void*>(f.data, 0x08) == P(f.arena, 0x400));
    CHECK(At<void*>(f.data, 0x18) == P(f.arena, 0x20));
    CHECK(At<void*>(f.data, 0x30) == P(f.arena, 0x50));
    CHECK(gNumMemMoved == 1);

    // stop=true, spheres identity, lines move: stops there.
    Reset();
    f.ResetAll();
    mappings_.push_back({P(f.arena, 0x20), P(f.arena, 0x420), 0});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(moveCalls_.size() == 2);
    CHECK(At<void*>(f.data, 0x18) == P(f.arena, 0x420));
    CHECK(At<void*>(f.data, 0x10) == P(f.arena, 0x10));
    CHECK(gNumMemMoved == 2);

    // All identity, stop=true: false, counter bumped per array.
    Reset();
    f.ResetAll();
    CHECK(!MoveColModelMemory(f.Model(), true));
    CHECK(moveCalls_.size() == 6);
    CHECK(gNumMemMoved == 6);

    // Null arrays are skipped without calls or counter bumps;
    // only the plane array moves and decides the result.
    Reset();
    f.ResetAll();
    for (int i = 0; i < 5; i++)
        At<void*>(f.data, 0x08 + i * 0x08) = nullptr;
    mappings_.push_back({P(f.arena, 0x50), P(f.arena, 0x450), 0});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(moveCalls_.size() == 1);
    CHECK(gNumMemMoved == 1);
    CHECK(At<void*>(f.data, 0x30) == P(f.arena, 0x450));
}

static void TestMoveColSingle() {
    ColFixture f;
    // New block location inside the arena; the stub copies the
    // 0x58-byte header there, like a real block move.
    char* newData = P(f.arena, 0x800);

    // Moved, stop=true: inner pointers rebased by the delta,
    // link item repointed, plane MoveMem never reached, and
    // gNumMemMoved untouched (quirk).
    Reset();
    f.ResetAll();
    f.SetSingleAlloc(true);
    mappings_.push_back({f.data, newData, 0x58});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(At<void*>(f.model, 0x30) == newData);
    const std::ptrdiff_t delta = newData - f.data;
    CHECK(At<char*>(newData, 0x08) == P(f.arena, 0x00) + delta);
    CHECK(At<char*>(newData, 0x10) == P(f.arena, 0x10) + delta);
    CHECK(At<char*>(newData, 0x18) == P(f.arena, 0x20) + delta);
    CHECK(At<char*>(newData, 0x20) == P(f.arena, 0x30) + delta);
    CHECK(At<char*>(newData, 0x28) == P(f.arena, 0x40) + delta);
    // Plane pointer itself is not rebased, only the link item.
    CHECK(At<void*>(newData, 0x30) == P(f.arena, 0x50));
    CHECK(getLinkCalls_ == 1);
    CHECK(linkItem_ == newData);
    CHECK(moveCalls_.size() == 1);
    CHECK(gNumMemMoved == 0);

    // Moved, stop=false: plane array then goes through MoveMem
    // (counter +1) and the result is still false.
    Reset();
    f.ResetAll();
    f.SetSingleAlloc(true);
    mappings_.push_back({f.data, newData, 0x58});
    mappings_.push_back({P(f.arena, 0x50), P(f.arena, 0x450), 0});
    CHECK(!MoveColModelMemory(f.Model(), false));
    CHECK(At<void*>(newData, 0x30) == P(f.arena, 0x450));
    CHECK(moveCalls_.size() == 2);
    CHECK(gNumMemMoved == 1);
    CHECK(linkItem_ == newData);

    // Identity block, stop=true: falls through to the plane
    // MoveMem, whose move decides the result.
    Reset();
    f.ResetAll();
    f.SetSingleAlloc(true);
    mappings_.push_back({P(f.arena, 0x50), P(f.arena, 0x450), 0});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(At<void*>(f.model, 0x30) == f.data);
    CHECK(getLinkCalls_ == 0);
    CHECK(gNumMemMoved == 1);

    // Null inner pointers stay null under rebase; no plane
    // array means GetLinkPtr is never called.
    Reset();
    f.ResetAll();
    f.SetSingleAlloc(true);
    At<void*>(f.data, 0x08) = nullptr;
    At<void*>(f.data, 0x30) = nullptr;
    mappings_.push_back({f.data, newData, 0x58});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(At<void*>(newData, 0x08) == nullptr);
    CHECK(At<char*>(newData, 0x10) == P(f.arena, 0x10) + delta);
    CHECK(getLinkCalls_ == 0);

    // Negative delta rebases backwards.
    Reset();
    f.ResetAll();
    f.SetSingleAlloc(true);
    char* backData = P(f.arena, 0x900);
    std::memcpy(backData, f.data, 0x58);
    At<void*>(backData, 0x08) = P(f.arena, 0x200);
    At<void*>(f.model, 0x30) = backData;
    mappings_.push_back({backData, P(f.arena, 0x800), 0x58});
    CHECK(MoveColModelMemory(f.Model(), true));
    CHECK(At<char*>(P(f.arena, 0x800), 0x08) == P(f.arena, 0x100));
}

// RpGeometry fake in a big arena so a "move" is a +0x400 shift
// with the 0xA8 header copied by the stub.
struct GeomFixture {
    alignas(16) char arena[0x1000];
    char* geom = P(arena, 0x00);
    char* morph = P(arena, 0x200);

    GeomFixture() { ResetAll(); }
    void ResetAll() {
        std::memset(arena, 0, sizeof(arena));
        At<void*>(geom, 0x38) = P(arena, 0x300); // triangles
        At<void*>(geom, 0x40) = P(arena, 0x310); // preLitLum
        At<void*>(geom, 0x48) = P(arena, 0x320); // texCoords[0]
        At<void*>(geom, 0x50) = P(arena, 0x330); // texCoords[1]
        At<void*>(geom, 0x58) = P(arena, 0x340); // texCoords[2]
        At<void*>(geom, 0xA0) = morph;           // morphTarget
        At<void*>(morph, 0x00) = geom;           // parentGeom
    }
    RpGeometry* Geom() {
        return reinterpret_cast<RpGeometry*>(geom);
    }
};

static void TestMoveGeometry() {
    GeomFixture f;

    // Identity: nullptr, nothing touched, counter untouched.
    Reset();
    f.ResetAll();
    CHECK(MoveGeometryMemory(f.Geom()) == nullptr);
    CHECK(At<void*>(f.geom, 0x38) == P(f.arena, 0x300));
    CHECK(At<void*>(f.morph, 0x00) == f.geom);
    CHECK(gNumMemMoved == 0);

    // Moved +0x400: four pointers rebased, texCoords[2] left
    // stale (quirk), morphTarget parent repointed.
    Reset();
    f.ResetAll();
    char* moved = P(f.arena, 0x400);
    mappings_.push_back({f.geom, moved, 0xA8});
    CHECK(MoveGeometryMemory(f.Geom()) ==
          reinterpret_cast<RpGeometry*>(moved));
    CHECK(At<void*>(moved, 0x38) == P(f.arena, 0x700));
    CHECK(At<void*>(moved, 0x40) == P(f.arena, 0x710));
    CHECK(At<void*>(moved, 0x48) == P(f.arena, 0x720));
    CHECK(At<void*>(moved, 0x50) == P(f.arena, 0x730));
    CHECK(At<void*>(moved, 0x58) == P(f.arena, 0x340));
    CHECK(At<void*>(f.morph, 0x00) == moved);
    CHECK(gNumMemMoved == 0);

    // Null inner pointers stay null.
    Reset();
    f.ResetAll();
    At<void*>(f.geom, 0x40) = nullptr;
    At<void*>(f.geom, 0x50) = nullptr;
    mappings_.push_back({f.geom, moved, 0xA8});
    CHECK(MoveGeometryMemory(f.Geom()) != nullptr);
    CHECK(At<void*>(moved, 0x40) == nullptr);
    CHECK(At<void*>(moved, 0x50) == nullptr);
    CHECK(At<void*>(moved, 0x38) == P(f.arena, 0x700));
}

// TidyUpModelInfo2 fixture: entity (m_pRwObject 0x20, model
// index 0x32), model info (vtable 0x00, m_numRefs 0x22,
// m_pRwObject 0x40), two atomics (geometry 0x30).
static void* ctlAtomicInfo = nullptr;
static void* stubAsAtomic(void* self) {
    log_.push_back("AsAtomicModelInfoPtr");
    (void)self;
    return ctlAtomicInfo;
}

struct TidyFixture {
    alignas(16) char entity[0x60];
    alignas(16) char modelInfo[0x48];
    alignas(16) char modelAtomic[0xA8];
    alignas(16) char entityAtomic[0xA8];
    void* vtable[4];
    GeomFixture geom;

    TidyFixture() {
        vtable[0] = nullptr;
        vtable[1] = nullptr;
        vtable[2] = reinterpret_cast<void*>(&stubAsAtomic);
        vtable[3] = nullptr;
        ResetAll();
    }
    void ResetAll() {
        std::memset(entity, 0, sizeof(entity));
        std::memset(modelInfo, 0, sizeof(modelInfo));
        std::memset(modelAtomic, 0, sizeof(modelAtomic));
        std::memset(entityAtomic, 0, sizeof(entityAtomic));
        geom.ResetAll();
        At<void*>(modelInfo, 0x00) = vtable;
        At<int16>(modelInfo, 0x22) = 1; // m_numRefs
        At<void*>(modelInfo, 0x40) = modelAtomic;
        At<void*>(modelAtomic, 0x30) = geom.geom;
        At<void*>(entityAtomic, 0x30) = geom.geom;
        At<void*>(entity, 0x20) = entityAtomic;
        At<int16>(entity, 0x32) = 5; // m_nModelIndex
        ctlAtomicInfo = modelInfo;
    }
    CEntity* Entity() {
        return reinterpret_cast<CEntity*>(entity);
    }
    void Install() { g_modelInfoPtrs[5] = modelInfo; }
};

static void TestTidyUpModelInfo2() {
    TidyFixture f;
    char* moved = P(f.geom.arena, 0x400);

    // Not an atomic model: false, no move attempted.
    Reset();
    f.ResetAll();
    f.Install();
    ctlAtomicInfo = nullptr;
    CHECK(!TidyUpModelInfo2(f.Entity(), true));
    CHECK(moveCalls_.empty());
    CHECK(log_.size() == 1);

    // m_numRefs > 1: false, no move attempted.
    Reset();
    f.ResetAll();
    f.Install();
    At<int16>(f.modelInfo, 0x22) = 2;
    CHECK(!TidyUpModelInfo2(f.Entity(), true));
    CHECK(moveCalls_.empty());

    // Shared geometry, moved, stop=true: both atomics updated.
    Reset();
    f.ResetAll();
    f.Install();
    mappings_.push_back({f.geom.geom, moved, 0xA8});
    CHECK(TidyUpModelInfo2(f.Entity(), true));
    CHECK(At<void*>(f.modelAtomic, 0x30) == moved);
    CHECK(At<void*>(f.entityAtomic, 0x30) == moved);
    CHECK(At<void*>(moved, 0x38) == P(f.geom.arena, 0x700));
    CHECK(gNumMemMoved == 0);

    // Same, stop=false: move happens, result false (quirk).
    Reset();
    f.ResetAll();
    f.Install();
    mappings_.push_back({f.geom.geom, moved, 0xA8});
    CHECK(!TidyUpModelInfo2(f.Entity(), false));
    CHECK(At<void*>(f.modelAtomic, 0x30) == moved);
    CHECK(At<void*>(f.entityAtomic, 0x30) == moved);

    // Entity atomic holds a different geometry: only the model
    // atomic is updated, the entity's is left stale (quirk).
    Reset();
    f.ResetAll();
    f.Install();
    At<void*>(f.entityAtomic, 0x30) = P(f.geom.arena, 0x600);
    mappings_.push_back({f.geom.geom, moved, 0xA8});
    CHECK(TidyUpModelInfo2(f.Entity(), true));
    CHECK(At<void*>(f.modelAtomic, 0x30) == moved);
    CHECK(At<void*>(f.entityAtomic, 0x30) ==
          P(f.geom.arena, 0x600));

    // Entity and model share the very same atomic object.
    Reset();
    f.ResetAll();
    f.Install();
    At<void*>(f.entity, 0x20) = f.modelAtomic;
    mappings_.push_back({f.geom.geom, moved, 0xA8});
    CHECK(TidyUpModelInfo2(f.Entity(), true));
    CHECK(At<void*>(f.modelAtomic, 0x30) == moved);

    // Geometry does not move: false either way, atomics keep
    // the old geometry. m_numRefs 0 and negative also pass the
    // gate (only > 1 refuses).
    for (int16 refs : {int16(0), int16(-3), int16(1)}) {
        Reset();
        f.ResetAll();
        f.Install();
        At<int16>(f.modelInfo, 0x22) = refs;
        CHECK(!TidyUpModelInfo2(f.Entity(), true));
        CHECK(moveCalls_.size() == 1);
        CHECK(At<void*>(f.modelAtomic, 0x30) == f.geom.geom);
        CHECK(At<void*>(f.entityAtomic, 0x30) == f.geom.geom);
    }

    // The model index selects the table entry.
    Reset();
    f.ResetAll();
    At<int16>(f.entity, 0x32) = 7;
    g_modelInfoPtrs[7] = f.modelInfo;
    mappings_.push_back({f.geom.geom, moved, 0xA8});
    CHECK(TidyUpModelInfo2(f.Entity(), true));
    CHECK(At<void*>(f.modelAtomic, 0x30) == moved);
}

int main() {
    TestMoveMem();
    TestMoveColMultiple();
    TestMoveColSingle();
    TestMoveGeometry();
    TestTidyUpModelInfo2();
    if (failures == 0)
        std::printf("test_game_free: all checks passed\n");
    return failures ? 1 : 0;
}
