// Host tests for CMemoryHeap/CommonSize/HeapBlockDesc/
// HeapFreeBlockDesc. CFileMgr/CTimer/memMoved are external in the
// original, so the test provides capturing stubs.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../source/game/Animation/MemoryHeap.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- external stubs ---------------------------------------------------
int32 memMoved = 0;
static std::string written;
static std::string openedName;
static int timerStops = 0, timerUpdates = 0, fileCloses = 0;

unsigned long long CFileMgr::OpenFileForWriting(const char* filename) {
    openedName = filename;
    return 42;
}
void CFileMgr::Write(unsigned long long, char* data, int32 size) {
    written.append(data, static_cast<std::size_t>(size));
}
void CFileMgr::CloseFile(unsigned long long) { ++fileCloses; }
void CTimer::Stop() { ++timerStops; }
void CTimer::Update() { ++timerUpdates; }

// --- helpers ----------------------------------------------------------
static HeapBlockDesc* Header(void* ptr) {
    return reinterpret_cast<HeapBlockDesc*>(static_cast<char*>(ptr) - 0x18);
}
template <typename T>
static T ReadAt(const CMemoryHeap& heap, int offset) {
    T v;
    std::memcpy(&v, reinterpret_cast<const char*>(&heap) + offset, sizeof v);
    return v;
}
template <typename T>
static void WriteAt(CMemoryHeap& heap, int offset, T v) {
    std::memcpy(reinterpret_cast<char*>(&heap) + offset, &v, sizeof v);
}

struct Fixture {
    CMemoryHeap heap;
    void Init(std::size_t size, bool common) {
        // The original Init leaves m_pCommonSizes untouched when
        // common sizes are off; the game object is zero-initialised.
        std::memset(static_cast<void*>(&heap), 0, sizeof heap);
        heap.Init(std::malloc(size), size, common);
    }
    void Done() {
        heap.Shutdown();
        CHECK(ReadAt<void*>(heap, 0x0) == nullptr);
    }
};

static void TestFreeListAndCommonSize() {
    HeapFreeBlockDesc nodes[4] = {};
    const std::size_t sizes[4] = {64, 16, 48, 32};
    for (int i = 0; i < 4; ++i)
        nodes[i].hb.blockSize = sizes[i];

    HeapFreeBlockDesc head = {}, tail = {};
    head.m_pNextFreeBlock = &tail;
    tail.m_pPrevFreeBlock = &head;
    tail.hb.blockSize = 0x7FFFFFFF;
    for (auto& n : nodes)
        head.InsertOrderedHeapFreeBlock(&n);
    CHECK(head.m_pNextFreeBlock == &nodes[1]); // 16
    CHECK(nodes[1].m_pNextFreeBlock == &nodes[3]); // 32
    CHECK(nodes[3].m_pNextFreeBlock == &nodes[2]); // 48
    CHECK(nodes[2].m_pNextFreeBlock == &nodes[0]); // 64
    CHECK(head.FindSmallestFreeBlock(20) == &nodes[3]);
    CHECK(head.FindSmallestFreeBlock(64) == &nodes[0]);
    CHECK(head.FindSmallestFreeBlock(65) == &tail);

    nodes[3].RemoveHeapFreeBlock();
    CHECK(nodes[1].m_pNextFreeBlock == &nodes[2]);
    HeapFreeBlockDesc repl = {};
    nodes[2].ReplaceHeapFreeBlock(&repl);
    CHECK(nodes[1].m_pNextFreeBlock == &repl);
    CHECK(repl.m_pNextFreeBlock == &nodes[0]);
    CHECK(nodes[0].m_pPrevFreeBlock == &repl);

    // InsertHeapBlock is an empty body in the binary.
    HeapBlockDesc lone = {};
    lone.InsertHeapBlock(&nodes[0].hb);
    CHECK(lone.m_pPrevBlock == nullptr && lone.blockSize == 0);

    CommonSize cs = {};
    cs.Init(32);
    CHECK(cs.m_size == 32 && cs.m_count == 0 && cs.m_free == 0);
    CHECK(cs.Malloc() == nullptr);
    CHECK(cs.m_count == 1); // miss counter
    cs.Free(&nodes[0]);
    CHECK(cs.m_free == 1);
    CHECK(cs.Malloc() == &nodes[0].hb);
    CHECK(cs.m_free == 0);
}

static void TestHeapNoCommon() {
    Fixture f;
    f.Init(64 * 1024, false);
    CHECK(ReadAt<CommonSize*>(f.heap, 0x60) == nullptr);
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 0);  // m_memUsed
    CHECK(ReadAt<int32>(f.heap, 0x70) == -1); // m_id

    void* a = f.heap.Malloc(100); // aligned up to 112
    void* b = f.heap.Malloc(32);
    void* c = f.heap.Malloc(32);
    CHECK(a && b && c);
    CHECK(Header(a)->blockSize == 112);
    CHECK(Header(a)->isAllocated == 1 && Header(a)->refId == -1);
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 112 + 32 + 32 + 3 * 24);
    std::memset(a, 0xA1, 112);
    std::memset(c, 0xC3, 32);

    CMemoryHeap::SetDebugInfo(a, 0xDEADBEEF);
    CHECK(CMemoryHeap::GetDebugInfo(a) == 0xDEADBEEF);
    f.heap.PrintMemoryLeaks(); // no-op, must not crash
    f.heap.Free(nullptr);      // no-op

    f.heap.Free(b);
    // Holes: b (32) counted, the big trailing hole is the last
    // free block and excluded (quirk).
    CHECK(f.heap.GetSizeOfHoles() == 32);

    // c has free neighbours on both sides; smallest hole >= 32 is
    // b's, and restrict mode allows the move (24 + 32*1.25 > 32).
    CHECK(reinterpret_cast<void*>(f.heap.WhereShouldMemoryMove(c)) ==
          static_cast<char*>(b) - 0x18);
    int32 movedBefore = memMoved;
    void* c2 = f.heap.MoveMemory(c);
    CHECK(c2 == b);
    CHECK(memMoved == movedBefore + 32);
    CHECK(static_cast<unsigned char*>(c2)[0] == 0xC3);
    CHECK(static_cast<unsigned char*>(c2)[31] == 0xC3);

    f.heap.IntegrityCheck();
    CHECK(f.heap.Malloc(1024 * 1024) == nullptr);

    f.heap.Free(a);
    f.heap.Free(c2); // coalesces back into one big hole
    CHECK(f.heap.GetSizeOfHoles() == 0); // single hole excluded
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 0);
    f.Done();
}

static void TestRealloc() {
    Fixture f;
    f.Init(64 * 1024, false);
    void* a = f.heap.Malloc(32);
    void* b = f.heap.Malloc(32); // blocker
    std::memset(a, 0x5A, 32);
    void* a2 = f.heap.Realloc(a, 128); // next allocated: must move
    CHECK(a2 && a2 != a);
    CHECK(Header(a2)->blockSize == 128);
    CHECK(static_cast<unsigned char*>(a2)[31] == 0x5A);
    void* a3 = f.heap.Realloc(a2, 16); // shrink in place
    CHECK(a3 == a2 && Header(a3)->blockSize == 16);
    CHECK(f.heap.Realloc(a3, 1024 * 1024) == nullptr);
    CHECK(Header(a3)->blockSize == 16); // old block untouched

    void* z = f.heap.Realloc(nullptr, 48);
    CHECK(z && Header(z)->blockSize == 48);
    f.heap.Free(b);
    f.heap.Free(a3);
    f.heap.Free(z);
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 0);
    f.Done();

    Fixture g;
    g.Init(64 * 1024, false);
    void* x = g.heap.Malloc(32);
    void* y = g.heap.Malloc(32);
    g.heap.Free(y); // merges with the trailing hole
    void* x2 = g.heap.Realloc(x, 256); // grows into the hole
    CHECK(x2 == x && Header(x2)->blockSize == 256);
    g.heap.Free(x2);
    g.Done();
}

static void TestCommonSizes() {
    Fixture f;
    f.Init(64 * 1024, true);
    CommonSize* bins = ReadAt<CommonSize*>(f.heap, 0x60);
    CHECK(bins != nullptr);
    CHECK(bins[0].m_size == 16 && bins[1].m_size == 32);
    CHECK(bins[63].m_size == 1024);
    CHECK(bins[1].m_free == 0);

    void* a = f.heap.Malloc(32); // bin miss, then general list
    void* b = f.heap.Malloc(32);
    CHECK(a && b && a != b);
    CHECK(bins[1].m_count == 2);
    f.heap.Free(a); // filed in bin 1
    CHECK(bins[1].m_free == 1);
    void* c = f.heap.Malloc(32); // reuses the binned block
    CHECK(c == a);
    CHECK(bins[1].m_free == 0);

    f.heap.Free(c);
    void* d = f.heap.Malloc(48); // larger bins miss; 32-block stays
    CHECK(d && d != c);
    CHECK(bins[1].m_free == 1);
    void* e = f.heap.Malloc(2000); // > 0x400: general list
    CHECK(e && Header(e)->blockSize == 2000);
    f.heap.IntegrityCheck();
    f.heap.Free(b);
    f.heap.Free(d);
    f.heap.Free(e);
    // Only the common-size array allocation remains accounted.
    CHECK(ReadAt<int32>(f.heap, 0x6C) ==
          static_cast<int32>(64 * sizeof(CommonSize)) + 24);
    f.Done();
}

static void TestMoveMemoryAlignedAndParseHeap() {
    Fixture f;
    f.Init(64 * 1024, false);
    WriteAt<int32>(f.heap, 0x70, 1); // m_id -> refId 1 -> 'A'
    void* a = f.heap.Malloc(64);
    void* b = f.heap.Malloc(64);
    void* c = f.heap.Malloc(64);
    std::memset(c, 0x77, 64);
    f.heap.Free(a); // 64-byte hole at the front
    WriteAt<bool>(f.heap, 0x68, false); // m_restrictMemoryMove off

    void* ptr2 = static_cast<char*>(c) + 32;
    int32 movedBefore = memMoved;
    void* c2 = f.heap.MoveMemory(c, &ptr2, 16);
    CHECK(c2 == a);
    CHECK(memMoved == movedBefore + 64);
    CHECK(static_cast<unsigned char*>(c2)[63] == 0x77);
    CHECK(reinterpret_cast<uintptr_t>(ptr2) % 16 == 0);
    CHECK(ptr2 >= c2 && ptr2 < static_cast<char*>(c2) + 64);

    written.clear();
    f.heap.ParseHeap();
    CHECK(openedName == "heap.txt");
    CHECK(timerStops == 1 && timerUpdates == 1 && fileCloses == 1);
    CHECK(written.rfind("\n    0K:#", 0) == 0);
    CHECK(written.find("#AAAA") != std::string::npos); // 64B, refId 1
    f.heap.Free(b);
    f.heap.Free(c2);
    f.Done();
}

static void TestRegister() {
    Fixture f;
    f.Init(4096, false);
    WriteAt<int32>(f.heap, 0x70, 7);
    HeapFreeBlockDesc block = {};
    block.hb.blockSize = 80;
    f.heap.RegisterMalloc(&block.hb);
    CHECK(block.hb.isAllocated == 1 && block.hb.refId == 7);
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 80 + 24);
    f.heap.RegisterFree(&block);
    CHECK(ReadAt<int32>(f.heap, 0x6C) == 0);
    f.Done();
}

int main() {
    TestFreeListAndCommonSize();
    TestHeapNoCommon();
    TestRealloc();
    TestCommonSizes();
    TestMoveMemoryAlignedAndParseHeap();
    TestRegister();
    if (failures == 0)
        std::printf("test_memory_heap: PASS\n");
    return failures ? 1 : 0;
}
