// Host tests for CAEDataStream. No device, no game
// process. All stubbed externals are not yet reversed
// (OS_File* platform layer, CAEStreamTransformer; the
// OS_File* symbols have weak-inert stubs in
// collision_stubs.cpp), so the recording stubs here are
// strong. No libc/std:: new/delete/vtable/typeinfo
// symbols are stubbed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEDataStream.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- stub state -------------------------------------------------
enum OSFileDataArea : int32;
enum OSFileAccessType : int32;

static struct {
    int openCalls = 0;
    int openArea = -1;
    int openAccess = -1;
    const char* openName = nullptr;
    void* openHandleIn = reinterpret_cast<void*>(1);
    int openResult = 0;
    int closeCalls = 0;
    void* closeHandle = nullptr;
    int closeResult = 0;
    int readCalls = 0;
    void* readHandle = nullptr;
    int32 readSize = -1;
    int readResult = -1; // -1: report bytes copied
    int sizeCalls = 0;
    int32 fileSize = 0;
    int getPosCalls = 0;
    int32 filePos = 0;
    int setPosCalls = 0;
    int32 setPos = -1;
    uint8 data[64] = {};
    int transformCalls = 0;
    void* transformBuffer = nullptr;
    unsigned long transformSize = 0;
    unsigned long transformPos = 0;
} S;

static int fakeHandleStorage;
static void* fakeHandle = &fakeHandleStorage;

static void reset() {
    S = decltype(S){};
    for (int i = 0; i < 64; ++i)
        S.data[i] = static_cast<uint8>(i);
}

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name, OSFileAccessType access) {
    ++S.openCalls;
    S.openArea = static_cast<int>(area);
    S.openAccess = static_cast<int>(access);
    S.openName = name;
    S.openHandleIn = *handle;
    if (S.openResult == 0)
        *handle = fakeHandle;
    return S.openResult;
}
int32 OS_FileClose(void* handle) {
    ++S.closeCalls;
    S.closeHandle = handle;
    return S.closeResult;
}
int32 OS_FileRead(void* handle, void* buf, int32 size) {
    ++S.readCalls;
    S.readHandle = handle;
    S.readSize = size;
    int32 copied = 0;
    if (size > 0 && S.filePos >= 0 && S.filePos < 64) {
        copied = size;
        if (S.filePos + copied > 64)
            copied = 64 - S.filePos;
        std::memcpy(buf, S.data + S.filePos,
                    static_cast<std::size_t>(copied));
        S.filePos += copied;
    }
    return S.readResult >= 0 ? S.readResult : copied;
}
int32 OS_FileSize(void*) {
    ++S.sizeCalls;
    return S.fileSize;
}
int32 OS_FileGetPosition(void*) {
    ++S.getPosCalls;
    return S.filePos;
}
int32 OS_FileSetPosition(void*, int32 pos) {
    ++S.setPosCalls;
    S.setPos = pos;
    S.filePos = pos;
    return 0;
}

CAEStreamTransformer AEStreamTransformer;
void CAEStreamTransformer::TransformBuffer(
    void* buffer, unsigned long size, unsigned long position) {
    ++S.transformCalls;
    S.transformBuffer = buffer;
    S.transformSize = size;
    S.transformPos = position;
    uint8* bytes = static_cast<uint8*>(buffer);
    for (unsigned long i = 0; i < size; ++i)
        bytes[i] ^= 0xFF;
}

static char* heapName(const char* name) {
    std::size_t len = std::strlen(name) + 1;
    char* copy = new char[len];
    std::memcpy(copy, name, len);
    return copy;
}

int main() {
    CHECK(sizeof(CAEDataStream) == 0x38);

    // Ctor: fields set, m_File left untouched (poison).
    reset();
    {
        alignas(CAEDataStream) unsigned char storage[sizeof(CAEDataStream)];
        std::memset(storage, 0xAA, sizeof(storage));
        CAEDataStream* s = new (storage) CAEDataStream(
            42, heapName("track.mp3"), 100, 500, true);
        std::uintptr_t fileBits;
        std::memcpy(&fileBits, &s->m_File, sizeof(fileBits));
        CHECK(fileBits == static_cast<std::uintptr_t>(-1) / 0xFF * 0xAA);
        CHECK(s->m_pHeader == nullptr);
        CHECK(std::strcmp(s->m_pFileName, "track.mp3") == 0);
        CHECK(!s->m_bInitialised);
        CHECK(s->m_cur == 0);
        CHECK(s->m_start == 100);
        CHECK(s->m_size == 500);
        CHECK(s->m_ID == 42);
        CHECK(s->m_bEncrypted);
        CHECK(s->m_cRefs == 1);
        s->~CAEDataStream(); // not initialised: no close
        CHECK(S.closeCalls == 0);
    }

    // Initialise: opens (area/access 0), seeks to start,
    // second call is a no-op; nonzero size kept as-is.
    reset();
    {
        CAEDataStream s(7, heapName("a.wav"), 16, 32, false);
        s.m_File = reinterpret_cast<void*>(1);
        CHECK(s.Initialise());
        CHECK(S.openCalls == 1);
        CHECK(S.openArea == 0);
        CHECK(S.openAccess == 0);
        CHECK(std::strcmp(S.openName, "a.wav") == 0);
        CHECK(S.openHandleIn == nullptr); // cleared first
        CHECK(s.m_File == fakeHandle);
        CHECK(S.setPosCalls == 1 && S.setPos == 16);
        CHECK(s.m_bInitialised);
        CHECK(s.m_cur == 0);
        CHECK(s.m_size == 32);
        CHECK(S.sizeCalls == 0);
        CHECK(s.Initialise());
        CHECK(S.openCalls == 1);
    } // dtor closes the initialised stream
    CHECK(S.closeCalls == 1);
    CHECK(S.closeHandle == fakeHandle);

    // Initialise with size 0: m_size becomes the whole
    // file size, not file size minus m_start (quirk).
    reset();
    S.fileSize = 1000;
    {
        CAEDataStream s(7, heapName("b.wav"), 100, 0, false);
        CHECK(s.Initialise());
        CHECK(S.sizeCalls == 1);
        CHECK(s.m_size == 1000);
        CHECK(s.m_cur == 0);
    }

    // Initialise open failure: stays uninitialised, no seek.
    reset();
    S.openResult = 3;
    {
        CAEDataStream s(7, heapName("missing"), 0, 10, false);
        CHECK(!s.Initialise());
        CHECK(!s.m_bInitialised);
        CHECK(S.setPosCalls == 0);
    }
    CHECK(S.closeCalls == 0);

    // FillBuffer: clamps to remaining, advances m_cur.
    reset();
    {
        CAEDataStream s(1, nullptr, 0, 10, false);
        s.m_File = fakeHandle;
        s.m_cur = 8;
        uint8 buf[16] = {};
        CHECK(s.FillBuffer(buf, 16) == 2);
        CHECK(S.readSize == 2);
        CHECK(buf[0] == 0 && buf[1] == 1);
        CHECK(s.m_cur == 10);
        CHECK(S.transformCalls == 0);
        // At end: zero count, still calls OS_FileRead.
        CHECK(s.FillBuffer(buf, 4) == 0);
        CHECK(S.readCalls == 2 && S.readSize == 0);
        CHECK(s.m_cur == 10);
    }

    // FillBuffer encrypted: transform at pre-read m_cur
    // with the clamped count; short read still advances.
    reset();
    S.readResult = 0; // reports nothing read
    {
        CAEDataStream s(1, nullptr, 0, 100, true);
        s.m_File = fakeHandle;
        s.m_cur = 5;
        S.filePos = 5;
        uint8 buf[8] = {};
        CHECK(s.FillBuffer(buf, 4) == 4);
        CHECK(s.m_cur == 9);
        CHECK(S.transformCalls == 1);
        CHECK(S.transformBuffer == buf);
        CHECK(S.transformSize == 4);
        CHECK(S.transformPos == 5);
        CHECK(buf[0] == (5 ^ 0xFF));
    }

    // FillBuffer quirks: m_cur past m_size wraps the
    // remaining count huge; size truncates to 32 bits.
    reset();
    {
        CAEDataStream s(1, nullptr, 0, 10, false);
        s.m_File = fakeHandle;
        s.m_cur = 20;
        uint8 buf[16] = {};
        CHECK(s.FillBuffer(buf, 5) == 5);
        CHECK(s.m_cur == 25);
        s.m_cur = 0;
        CHECK(s.FillBuffer(buf, 0x100000005ULL) == 5);
        CHECK(S.readSize == 5);
    }

    // GetCurrentPosition: real file position minus start,
    // m_cur ignored; before start zero-extends (quirk).
    reset();
    {
        CAEDataStream s(1, nullptr, 100, 500, false);
        s.m_File = fakeHandle;
        s.m_cur = 3;
        S.filePos = 107;
        CHECK(s.GetCurrentPosition() == 7);
        S.filePos = 93;
        CHECK(s.GetCurrentPosition() == 0xFFFFFFF9L);
    }

    // Seek: whence 0/1/2/other, no clamp.
    reset();
    {
        CAEDataStream s(1, nullptr, 100, 500, false);
        s.m_File = fakeHandle;
        CHECK(s.Seek(10, 0) == 10);
        CHECK(S.setPos == 110 && s.m_cur == 10);
        S.filePos = 200;
        CHECK(s.Seek(5, 1) == 105);
        CHECK(S.setPos == 205 && s.m_cur == 105);
        // End minus offset (quirk), not end plus offset.
        CHECK(s.Seek(10, 2) == 490);
        CHECK(S.setPos == 590 && s.m_cur == 490);
        CHECK(s.Seek(-10, 2) == 510);
        CHECK(S.setPos == 610);
        // Unknown whence: absolute file position.
        CHECK(s.Seek(150, 99) == 50);
        CHECK(S.setPos == 150 && s.m_cur == 50);
        CHECK(s.Seek(1000, 0) == 1000); // past end, no clamp
    }

    // Close: always 0, ignores OS result, repeatable,
    // handle not nulled.
    reset();
    S.closeResult = 5;
    {
        CAEDataStream s(1, nullptr, 0, 10, false);
        s.m_File = fakeHandle;
        s.m_bInitialised = true;
        CHECK(s.Close() == 0);
        CHECK(!s.m_bInitialised);
        CHECK(s.m_File == fakeHandle);
        CHECK(s.Close() == 0);
        CHECK(S.closeCalls == 2);
    } // dtor: no longer initialised, no third close
    CHECK(S.closeCalls == 2);

    // Dtor: m_pHeader is not freed here (quirk).
    reset();
    {
        void* header = std::malloc(16);
        {
            CAEDataStream s(1, nullptr, 0, 10, false);
            s.m_pHeader = static_cast<tTrackHeader*>(header);
        }
        std::free(header); // would double-free if dtor freed it
    }

    if (failures == 0)
        std::printf("all CAEDataStream tests passed\n");
    return failures ? 1 : 0;
}
