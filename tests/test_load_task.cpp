// Host tests for LoadTask (source/game/HUD/LoadTask.cpp).
// Recording fakes for the externals: stubs for already
// reversed symbols (CAEMP3Decoder::DecodeEntireFile,
// CFileMgr::Seek, OALBuffer/OALBase, and the globals
// defined in AEMP3BankLoader.cpp/OALBase.cpp) are weak,
// declared up front and defined out-of-line, so the real
// definitions win when linked into gtarev; stubs for
// not-yet-reversed externals (OS_File*, ZIPFile::
// ReadExisting) are strong. ZIPFile::Find is reached
// through a fake vtable slot 0, as in the original. No
// libc/libm/std:: or global new/delete/vtable/typeinfo
// stubs, and no vptr assertions. Reversed != verified:
// these tests pin the behaviour read from the disassembly
// (0x3388E0/0x338A7C), not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/HUD/LoadTask.h"

enum OSFileAccessType : int32; // platform layer, as in the .cpp

#define WEAK __attribute__((weak))
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

struct BufferCall {
    OALBuffer* self;
    int arity;
    void* data;
    uint32 size;
    void* preloopData;
    uint32 preloopSize;
    uint32 frequency;
    uint32 channels;
};

struct FakeEntry {
    uint32 offset;
    uint32 length;
    char* filename;
};

// Same layout the code under test reads: vptr +0x00,
// entries +0x08, filename +0x18.
struct FakeZip {
    void** vtbl;
    OSArray<FakeEntry> entries;
    char filename[64];
};
static_assert(offsetof(FakeZip, entries) == 0x8, "");
static_assert(offsetof(FakeZip, filename) == 0x18, "");

struct State {
    std::vector<std::string> findPaths;
    int mp3Entry = -1;
    int wavEntry = -1;
    int openCalls = 0;
    int openArea = -1;
    int openAccess = -1;
    std::string openName;
    int32 openReturn = 0;
    void* openHandle = nullptr; // written to *handle
    int closeCalls = 0;
    void* closedHandle = nullptr;
    int readExistingCalls = 0;
    ZIPFile* readZip = nullptr;
    void* readHandle = nullptr;
    int32 readEntry = -1;
    void* readData = nullptr;
    uint32 readSize = 0;
    std::vector<uint8> fileContent;
    int decodeCalls = 0;
    uint8* decodeData = nullptr;
    uint32 decodeSize = 0;
    std::vector<uint8> decodedContent;
    uint32 decodedSize = 0;
    uint32 decodedChannels = 1;
    uint32 decodedFrequency = 22050;
    uint32 decodedLength = 2000;
    bool decodeReturnsNull = false;
    int killOnDecodeCall = 0; // 1-based, 0 = never
    uint8* decodeReturned = nullptr;
    int seekCalls = 0;
    unsigned long long seekFile = 0;
    int32 seekOffset = 0;
    int32 seekWhence = -1;
    int fileReadCalls = 0;
    void* fileReadHandle = nullptr;
    int32 fileReadSize = 0;
    bool infoFill = true;
    tSound info{};
    std::vector<BufferCall> bufferCalls;
    std::vector<OALBuffer*> buffers;
    std::vector<FakeZip*> zips;
};
State g;
int g_handleSentinel;

int FakeFind(ZIPFile*, const char* path) {
    g.findPaths.emplace_back(path);
    const std::string p(path);
    return p.size() >= 4 &&
                   p.compare(p.size() - 4, 4, ".mp3") == 0
               ? g.mp3Entry
               : g.wavEntry;
}
void* g_fakeVtbl[1] = {reinterpret_cast<void*>(&FakeFind)};

void Reset() {
    for (OALBuffer* buffer : g.buffers)
        delete buffer;
    for (FakeZip* zip : g.zips)
        delete zip;
    g = State();
    g.openHandle = &g_handleSentinel;
    std::free(bankInfo.dataPtr);
    bankInfo.numAlloced = 0;
    bankInfo.numEntries = 0;
    bankInfo.dataPtr = nullptr;
    soundInfoFile = 0x1234;
    killLoaderThread = false;
    LoadTask::lastZIP = nullptr;
    LoadTask::lastHandle = nullptr;
}

void SetBankInfo(const std::vector<BankData>& banks) {
    std::free(bankInfo.dataPtr);
    bankInfo.numEntries = static_cast<uint32>(banks.size());
    bankInfo.numAlloced = bankInfo.numEntries;
    bankInfo.dataPtr = static_cast<BankData*>(
        std::malloc(banks.size() * sizeof(BankData)));
    std::memcpy(bankInfo.dataPtr, banks.data(),
                banks.size() * sizeof(BankData));
}

ZIPFile* MakeZip(const char* filename,
                 const std::vector<uint32>& entryLengths) {
    FakeZip* zip = new FakeZip();
    zip->vtbl = g_fakeVtbl;
    zip->entries.numEntries =
        static_cast<uint32>(entryLengths.size());
    zip->entries.numAlloced = zip->entries.numEntries;
    zip->entries.dataPtr = static_cast<FakeEntry*>(
        std::malloc(entryLengths.size() * sizeof(FakeEntry)));
    for (std::size_t i = 0; i < entryLengths.size(); ++i)
        zip->entries.dataPtr[i] = {0, entryLengths[i], nullptr};
    std::strncpy(zip->filename, filename,
                 sizeof(zip->filename) - 1);
    zip->filename[sizeof(zip->filename) - 1] = '\0';
    g.zips.push_back(zip);
    return reinterpret_cast<ZIPFile*>(zip);
}

LoadTask MakeTask(ZIPFile* zip, int32 bank, int32 sound) {
    LoadTask task;
    task.fromZIP = zip;
    task.bankId = bank;
    task.soundId = sound;
    task.intoSlotId = 3;
    return task;
}

// Preset `out` with sentinels so the partial init (and
// what it leaves alone) is observable.
SoundData PresetOut() {
    SoundData out;
    std::memset(&out, 0x5A, sizeof(out));
    out.info.LoopStartOffset = 777;
    out.info.Frequency = 111;
    out.info.Headroom = 22;
    return out;
}

void CheckPartialInit(const SoundData& out) {
    CHECK(out.buffer == nullptr);
    CHECK(out.frequency == 0);
    CHECK(out.channels == 1);
    CHECK(out.length == 0);
    CHECK(out.info.BankOffset == 0);
    // Untouched by the prologue (quirk).
    CHECK(out.info.LoopStartOffset == 777);
    CHECK(out.info.Frequency == 111);
    CHECK(out.info.Headroom == 22);
}

std::vector<uint8> WavContent(uint32 rate, uint32 chunkSize) {
    std::vector<uint8> content(0x2C + chunkSize, 0x11);
    std::memcpy(content.data() + 0x18, &rate, 4);
    std::memcpy(content.data() + 0x28, &chunkSize, 4);
    return content;
}

void SetInfo(int32 loop, uint16 frequency) {
    g.info.BankOffset = 4242;
    g.info.LoopStartOffset = loop;
    g.info.Frequency = frequency;
    g.info.Headroom = -5;
}

} // namespace

// --- Weak stubs: already reversed, up front, out-of-line ---

WEAK OSArray<BankData> bankInfo;
WEAK unsigned long long soundInfoFile;
WEAK bool killLoaderThread;
WEAK ZIPFile* LoadTask::lastZIP;
WEAK void* LoadTask::lastHandle;
WEAK OSArray<OALBase*> OALBase::trashCan;
WEAK uint32 OALBase::livingCount;

WEAK uint8* StubDecodeEntireFile(uint8* data, uint32 size,
                                 uint32* decodedSize,
                                 uint32* channels,
                                 uint32* sampleRate,
                                 uint32* lengthMs)
    asm("_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_");
WEAK uint8* StubDecodeEntireFile(uint8* data, uint32 size,
                                 uint32* decodedSize,
                                 uint32* channels,
                                 uint32* sampleRate,
                                 uint32* lengthMs) {
    ++g.decodeCalls;
    g.decodeData = data;
    g.decodeSize = size;
    *decodedSize = g.decodedSize;
    *channels = g.decodedChannels;
    *sampleRate = g.decodedFrequency;
    *lengthMs = g.decodedLength;
    if (g.killOnDecodeCall == g.decodeCalls)
        killLoaderThread = true;
    if (g.decodeReturnsNull) {
        g.decodeReturned = nullptr;
        return nullptr;
    }
    uint8* out = static_cast<uint8*>(
        std::malloc(g.decodedContent.size() ? g.decodedContent.size()
                                            : 1));
    if (!g.decodedContent.empty())
        std::memcpy(out, g.decodedContent.data(),
                    g.decodedContent.size());
    g.decodeReturned = out;
    return out;
}

WEAK bool CFileMgr::Seek(unsigned long long file, int32 offset,
                         int32 whence) {
    ++g.seekCalls;
    g.seekFile = file;
    g.seekOffset = offset;
    g.seekWhence = whence;
    return true;
}

WEAK OALBuffer::OALBuffer(void* data, uint32 size,
                          uint32 frequency, uint32 channels)
    : bufferId(101), preloopBufferId(0), bufferSize(size) {
    g.bufferCalls.push_back({this, 4, data, size, nullptr, 0,
                             frequency, channels});
    g.buffers.push_back(this);
}
WEAK OALBuffer::OALBuffer(void* data, uint32 size,
                          void* preloopData,
                          uint32 preloopSize, uint32 frequency,
                          uint32 channels)
    : bufferId(102), preloopBufferId(103),
      bufferSize(size + preloopSize) {
    g.bufferCalls.push_back({this, 6, data, size, preloopData,
                             preloopSize, frequency, channels});
    g.buffers.push_back(this);
}
WEAK OALBuffer::~OALBuffer() {}
WEAK OALBase::~OALBase() { --livingCount; }

// --- Strong stubs: not yet reversed ---

int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name, OSFileAccessType access) {
    ++g.openCalls;
    g.openArea = static_cast<int>(area);
    g.openAccess = static_cast<int>(access);
    g.openName = name;
    *handle = g.openHandle;
    return g.openReturn;
}
int32 OS_FileClose(void* handle) {
    ++g.closeCalls;
    g.closedHandle = handle;
    return 0;
}
int32 OS_FileRead(void* handle, void* buffer, int32 size) {
    ++g.fileReadCalls;
    g.fileReadHandle = handle;
    g.fileReadSize = size;
    if (g.infoFill && size == 12)
        std::memcpy(buffer, &g.info, 12);
    return g.infoFill ? size : 0;
}
void StubReadExisting(ZIPFile* zip, void* handle, int32 entry,
                      void* data, uint32 size)
    asm("_ZN7ZIPFile12ReadExistingEPviS0_j");
void StubReadExisting(ZIPFile* zip, void* handle, int32 entry,
                      void* data, uint32 size) {
    ++g.readExistingCalls;
    g.readZip = zip;
    g.readHandle = handle;
    g.readEntry = entry;
    g.readData = data;
    g.readSize = size;
    const std::size_t n =
        g.fileContent.size() < size ? g.fileContent.size() : size;
    if (n)
        std::memcpy(data, g.fileContent.data(), n);
}

int main() {
    CHECK(sizeof(LoadTask) == 0x28);
    CHECK(offsetof(LoadTask, result) == 0x0);
    CHECK(offsetof(LoadTask, fromZIP) == 0x10);
    CHECK(offsetof(LoadTask, bankId) == 0x18);
    CHECK(offsetof(LoadTask, soundId) == 0x1C);
    CHECK(offsetof(LoadTask, intoSlotId) == 0x20);
    CHECK(sizeof(SoundData) == 0x20);
    CHECK(offsetof(SoundData, channels) == 0xC);
    CHECK(offsetof(SoundData, info) == 0x14);

    // No ZIP: existence only, numSounds > index, partial
    // init, nothing else touched.
    Reset();
    SetBankInfo({{0, 0}, {0, 0}, {0, 0}, {5, 999}});
    {
        LoadTask task = MakeTask(nullptr, 3, -1);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 4, out));
        CheckPartialInit(out);
        out = PresetOut();
        CHECK(!LoadTask_TryLoadSound(&task, 5, out));
        CheckPartialInit(out);
        CHECK(LoadTask_TryLoadSound(&task, -1, out));
        CHECK(g.findPaths.empty());
        CHECK(g.openCalls == 0 && g.bufferCalls.empty());
    }

    // MP3 success + lastZIP/lastHandle caching.
    Reset();
    {
        std::vector<BankData> banks(201, {0, 0});
        banks[200] = {9, 12345};
        SetBankInfo(banks);
        ZIPFile* zip = MakeZip("pack.osw", {1, 1, 1, 1, 1, 100});
        ZIPFile* zip2 = MakeZip("pack2.osw", {50});
        g.mp3Entry = 5;
        g.fileContent.assign(100, 0x22);
        g.decodedContent.assign(2000, 0x33);
        g.decodedSize = 2000;
        g.decodedChannels = 2;
        g.decodedFrequency = 44100;
        g.decodedLength = 1500;
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 200, 2);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 2, out));
        CHECK(g.findPaths.size() == 1);
        CHECK(g.findPaths[0] == "Bank_054/sound_003.mp3");
        CHECK(g.openCalls == 1 && g.openArea == 0 &&
              g.openAccess == 0);
        CHECK(g.openName == "pack.osw");
        CHECK(g.closeCalls == 0);
        CHECK(LoadTask::lastZIP == zip);
        CHECK(LoadTask::lastHandle == &g_handleSentinel);
        CHECK(g.readExistingCalls == 1 && g.readZip == zip);
        CHECK(g.readHandle == &g_handleSentinel);
        CHECK(g.readEntry == 5 && g.readSize == 100);
        CHECK(g.decodeCalls == 1 && g.decodeSize == 100);
        CHECK(g.decodeData == g.readData);
        CHECK(g.seekCalls == 1 && g.seekFile == 0x1234);
        CHECK(g.seekOffset == 12345 + 2 * 12);
        CHECK(g.seekWhence == 0);
        CHECK(g.fileReadCalls == 1 && g.fileReadSize == 12);
        CHECK(g.fileReadHandle ==
              reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234)));
        CHECK(out.buffer != nullptr);
        CHECK(out.frequency == 44100 && out.channels == 2);
        CHECK(out.length == 1500); // >999, loop<0: no trim
        CHECK(out.info.BankOffset == 4242);
        CHECK(out.info.LoopStartOffset == -1);
        CHECK(out.info.Frequency == 22050);
        CHECK(out.info.Headroom == -5);
        CHECK(g.bufferCalls.size() == 1);
        CHECK(g.bufferCalls[0].arity == 4);
        CHECK(g.bufferCalls[0].self == out.buffer);
        CHECK(g.bufferCalls[0].data == g.decodeReturned);
        CHECK(g.bufferCalls[0].size == 2000);
        CHECK(g.bufferCalls[0].frequency == 44100);
        CHECK(g.bufferCalls[0].channels == 2);

        // Same ZIP again: no close/reopen.
        g.mp3Entry = 5;
        CHECK(LoadTask_TryLoadSound(&task, 3, out));
        CHECK(g.openCalls == 1 && g.closeCalls == 0);

        // Different ZIP: old handle closed, new one opened.
        g.mp3Entry = 0;
        LoadTask task2 = MakeTask(zip2, 200, 0);
        CHECK(LoadTask_TryLoadSound(&task2, 0, out));
        CHECK(g.closeCalls == 1);
        CHECK(g.closedHandle == &g_handleSentinel);
        CHECK(g.openCalls == 2 && g.openName == "pack2.osw");
        CHECK(LoadTask::lastZIP == zip2);
    }

    // Same ZIP with a null cached handle never reopens;
    // a ZIP change with a null handle closes nothing.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        ZIPFile* other = MakeZip("b.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        g.decodedContent.assign(10, 0);
        g.decodedSize = 10;
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        LoadTask::lastZIP = zip;
        LoadTask::lastHandle = nullptr;
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(g.openCalls == 0 && g.closeCalls == 0);
        CHECK(g.readHandle == nullptr);
        LoadTask::lastZIP = other;
        LoadTask::lastHandle = nullptr;
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(g.closeCalls == 0 && g.openCalls == 1);
    }

    // Open failure is ignored; lastZIP still updated and
    // ReadExisting gets the (null) handle.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.openReturn = 7;
        g.openHandle = nullptr;
        g.fileContent.assign(10, 0);
        g.decodedContent.assign(10, 0);
        g.decodedSize = 10;
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(LoadTask::lastZIP == zip);
        CHECK(g.readHandle == nullptr);
        CHECK(out.buffer != nullptr);
    }

    // Both Find attempts fail: false, .mp3 before .wav,
    // no open/read, partial init only.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(!LoadTask_TryLoadSound(&task, 0, out));
        CheckPartialInit(out);
        CHECK(g.findPaths.size() == 2);
        CHECK(g.findPaths[0] == "Bank_001/sound_001.mp3");
        CHECK(g.findPaths[1] == "Bank_001/sound_001.wav");
        CHECK(g.openCalls == 0 && g.readExistingCalls == 0);
        CHECK(LoadTask::lastZIP == nullptr);
    }

    // Zero-length entry: success with null buffer, but
    // the pack file was already opened/cached.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {0});
        g.mp3Entry = 0;
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CheckPartialInit(out);
        CHECK(g.openCalls == 1 && LoadTask::lastZIP == zip);
        CHECK(g.readExistingCalls == 0 && g.decodeCalls == 0);
        CHECK(g.seekCalls == 0 && g.bufferCalls.empty());
    }

    // Bank-in-pack remapping at every range boundary
    // (zero-length entries short-circuit after Find).
    Reset();
    {
        ZIPFile* zip = MakeZip("a.osw", {0});
        g.mp3Entry = 0;
        const struct {
            int32 bank;
            const char* path;
        } table[] = {
            {-1, "Bank_000/sound_001.mp3"},
            {0, "Bank_001/sound_001.mp3"},
            {6, "Bank_007/sound_001.mp3"},
            {7, "Bank_001/sound_001.mp3"},
            {143, "Bank_137/sound_001.mp3"},
            {144, "Bank_001/sound_001.mp3"},
            {146, "Bank_003/sound_001.mp3"},
            {147, "Bank_001/sound_001.mp3"},
            {364, "Bank_218/sound_001.mp3"},
            {365, "Bank_001/sound_001.mp3"},
            {410, "Bank_046/sound_001.mp3"},
            {411, "Bank_001/sound_001.mp3"},
            {428, "Bank_018/sound_001.mp3"},
            {429, "Bank_001/sound_001.mp3"},
            {637, "Bank_209/sound_001.mp3"},
            {638, "Bank_001/sound_001.mp3"},
            {689, "Bank_052/sound_001.mp3"},
            {690, "Bank_001/sound_001.mp3"},
            {1000, "Bank_311/sound_001.mp3"},
        };
        for (const auto& row : table) {
            LoadTask task = MakeTask(zip, row.bank, 0);
            SoundData out = PresetOut();
            CHECK(LoadTask_TryLoadSound(&task, 0, out));
            CHECK(g.findPaths.back() == row.path);
        }
        // Negative sound index formats as sound_000.
        LoadTask task = MakeTask(zip, 0, -1);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, -1, out));
        CHECK(g.findPaths.back() == "Bank_001/sound_000.mp3");
    }

    // WAV fallback with a loop point: raw 44-byte header,
    // channels forced to 1, 6-arg buffer split at the
    // loop byte offset (first segment as data/size, rest
    // as preloopData/preloopSize).
    Reset();
    {
        SetBankInfo({{9, 500}});
        ZIPFile* zip = MakeZip("a.osw", {0x2C + 2000});
        g.wavEntry = 0;
        g.fileContent = WavContent(10000, 2000);
        SetInfo(100, 5000);
        LoadTask task = MakeTask(zip, 0, 1);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 1, out));
        CHECK(g.findPaths.size() == 2);
        CHECK(g.findPaths[1] == "Bank_001/sound_002.wav");
        CHECK(g.decodeCalls == 0);
        CHECK(out.channels == 1 && out.frequency == 10000);
        CHECK(out.length == 2000 * 500 / 10000);
        CHECK(g.seekOffset == 500 + 12);
        CHECK(g.bufferCalls.size() == 1);
        const BufferCall& call = g.bufferCalls[0];
        CHECK(call.arity == 6);
        CHECK(call.data ==
              static_cast<uint8*>(g.readData) + 0x2C);
        // loopBytes = 10000*100/5000 * 1ch * 2 = 400.
        CHECK(call.size == 400);
        CHECK(call.preloopData ==
              static_cast<uint8*>(g.readData) + 0x2C + 400);
        CHECK(call.preloopSize == 1600);
        CHECK(call.frequency == 10000 && call.channels == 1);
    }

    // WAV with a zero sample rate: length 0 (arm64 udiv),
    // no crash, buffer still created.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {0x2C + 100});
        g.wavEntry = 0;
        g.fileContent = WavContent(0, 100);
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(out.frequency == 0 && out.length == 0);
        CHECK(g.bufferCalls.size() == 1);
        CHECK(g.bufferCalls[0].size == 100);
    }

    // SOUNDINF read failure is ignored: the caller's info
    // tail (here loop -1) drives the buffer choice.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        g.decodedContent.assign(100, 0);
        g.decodedSize = 100;
        g.decodedLength = 2000;
        g.infoFill = false;
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        out.info.LoopStartOffset = -1;
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(out.info.BankOffset == 0);
        CHECK(out.info.LoopStartOffset == -1);
        CHECK(out.info.Frequency == 111);
        CHECK(g.bufferCalls.size() == 1);
        CHECK(g.bufferCalls[0].arity == 4);
    }

    // Decode returning null is not checked on the
    // no-trim path: buffer created from null/0, success.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        g.decodeReturnsNull = true;
        g.decodedSize = 0;
        g.decodedChannels = 2;
        g.decodedFrequency = 44100;
        g.decodedLength = 2000;
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(g.bufferCalls.size() == 1);
        CHECK(g.bufferCalls[0].data == nullptr);
        CHECK(g.bufferCalls[0].size == 0);
        CHECK(out.buffer != nullptr);
    }

    // Silence trim: 10 quiet negative samples, loud body,
    // 20 quiet trailing samples. Leading scan lands on
    // the first loud sample, step-back keeps one quiet
    // sample before it (sign change), trailing cut drops
    // exactly the 20 quiet samples; length recomputed.
    for (int32 loop : {-1, 0}) {
        Reset();
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        std::vector<int16> samples(2048, 10000);
        for (int i = 0; i < 10; ++i)
            samples[i] = -100;
        for (int i = 2028; i < 2048; ++i)
            samples[i] = 100;
        g.decodedContent.assign(
            reinterpret_cast<uint8*>(samples.data()),
            reinterpret_cast<uint8*>(samples.data()) + 4096);
        g.decodedSize = 4096;
        g.decodedChannels = 1;
        g.decodedFrequency = 22050;
        // loop -1 trims only when length <= 999; loop 0
        // trims regardless of the reported length.
        g.decodedLength = loop < 0 ? 500 : 5000;
        SetInfo(loop, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(g.bufferCalls.size() == 1);
        CHECK(g.bufferCalls[0].arity == 4); // loop < 1
        CHECK(g.bufferCalls[0].data ==
              g.decodeReturned + 9 * 2);
        CHECK(g.bufferCalls[0].size == 4096 - 18 - 40);
        CHECK(out.length == (4096 - 58) * 500 / 22050);
    }

    // Trim skipped: loop < 0 and length > 999 keeps the
    // decoded size, pointer and reported length.
    Reset();
    {
        SetBankInfo({{9, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        g.decodedContent.assign(4096, 0);
        g.decodedSize = 4096;
        g.decodedFrequency = 22050;
        g.decodedLength = 1000;
        SetInfo(-1, 22050);
        LoadTask task = MakeTask(zip, 0, 0);
        SoundData out = PresetOut();
        CHECK(LoadTask_TryLoadSound(&task, 0, out));
        CHECK(g.bufferCalls[0].data == g.decodeReturned);
        CHECK(g.bufferCalls[0].size == 4096);
        CHECK(out.length == 1000);
    }

    // Load, single sound: failure is ignored, the
    // half-filled SoundData is appended anyway.
    Reset();
    SetBankInfo({{0, 0}});
    {
        LoadTask task = MakeTask(nullptr, 0, 2);
        LoadTask_Load(&task);
        CHECK(task.result.numEntries == 1);
        CHECK(task.result.numAlloced == 4); // 4*1/3+3
        CHECK(task.result.dataPtr[0].buffer == nullptr);
        CHECK(task.result.dataPtr[0].channels == 1);
    }

    // Load, whole bank without ZIP: appends numSounds
    // entries, stops at the first failure.
    Reset();
    SetBankInfo({{3, 0}});
    {
        LoadTask task = MakeTask(nullptr, 0, -1);
        LoadTask_Load(&task);
        CHECK(task.result.numEntries == 3);
        for (uint32 i = 0; i < 3; ++i)
            CHECK(task.result.dataPtr[i].buffer == nullptr);
    }

    // Load, whole bank from ZIP: killLoaderThread is
    // checked only after an append — set during the 2nd
    // decode, exactly 2 sounds land; already set before
    // the load, exactly 1 lands.
    for (int killAt : {2, 1}) {
        Reset();
        SetBankInfo({{99, 0}});
        ZIPFile* zip = MakeZip("a.osw", {10});
        g.mp3Entry = 0;
        g.fileContent.assign(10, 0);
        g.decodedContent.assign(100, 0);
        g.decodedSize = 100;
        g.decodedLength = 2000;
        SetInfo(-1, 22050);
        g.killOnDecodeCall = killAt;
        LoadTask task = MakeTask(zip, 0, -1);
        LoadTask_Load(&task);
        CHECK(task.result.numEntries ==
              static_cast<uint32>(killAt));
        CHECK(g.decodeCalls == killAt);
        for (uint32 i = 0; i < task.result.numEntries; ++i)
            CHECK(task.result.dataPtr[i].buffer != nullptr);
    }

    Reset();
    if (failures == 0)
        std::printf("test_load_task: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
