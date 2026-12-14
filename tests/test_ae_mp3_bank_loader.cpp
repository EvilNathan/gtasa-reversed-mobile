// Host tests for CAEMP3BankLoader. No device, no game
// process. Stubs for already-reversed symbols (CFileMgr)
// are weak and come first; stubs for not-yet-reversed
// externals (CAEBankLoader, ZIPFile, OSWrapper,
// BankLoadingThread/AddLoaderTask, CAEAudioUtility) are
// strong. No libc/std:: new/delete/vtable/typeinfo
// symbols are stubbed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Audio/AEMP3BankLoader.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct Stub {
    int baseCtor = 0, baseDtor = 0;
    uint8 baseInit = 1;
    tBankLookup lookup{};
    int semCreate = 0, semDelete = 0, semPost = 0;
    int mutexCreate = 0, mutexDelete = 0;
    int mutexObtain = 0, mutexRelease = 0;
    std::string mutexName;
    int threadLaunch = 0, threadWait = 0, threadClose = 0;
    uint32 (*threadFunc)(void*) = nullptr;
    void* threadArg = nullptr;
    uint32 threadStack = 0;
    std::string threadName;
    int threadA = -1, threadPriority = -1;
    int sleepCalls = 0;
    CAEMP3BankLoader* sleepClears = nullptr;
    int zipDtor = 0;
    std::vector<std::string> zipCreated;
    std::vector<LoadTask*> addedTasks;
    unsigned long long openResult = 0x1234;
    std::string openName, openMode;
    unsigned long long closedFile = 0;
    std::vector<int32> fileInts;
    std::size_t fileIdx = 0;
    uint32 convertResult = 777;
    uint32 convertBytes = 0, convertFreq = 0;
    uint16 convertChannels = 0;
};
static Stub g;
static int g_semSentinel, g_mutexSentinel, g_threadSentinel;

// --- weak stubs: already reversed (CFileMgr) ---
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g.openName = name;
    g.openMode = mode;
    return g.openResult;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    g.closedFile = file;
    return 0;
}

// --- strong stubs: not yet reversed ---
CAEBankLoader::CAEBankLoader() { ++g.baseCtor; }
CAEBankLoader::~CAEBankLoader() { ++g.baseDtor; }
uint8 CAEBankLoader::Initialise() { return g.baseInit; }
tBankLookup* CAEBankLoader::GetBankLookup(uint16) {
    return &g.lookup;
}
ZIPFile::~ZIPFile() { ++g.zipDtor; }

enum OSThreadPriority { OSTP_LOW = 0, OSTP_NORMAL = 1,
                        OSTP_HIGH = 2, OSTP_MAX = 3 };
void* OS_SemaphoreCreate() {
    ++g.semCreate;
    return &g_semSentinel;
}
void OS_SemaphoreDelete(void*) { ++g.semDelete; }
void OS_SemaphorePost(void*) { ++g.semPost; }
void* OS_MutexCreate(const char* name) {
    ++g.mutexCreate;
    g.mutexName = name;
    return &g_mutexSentinel;
}
void OS_MutexDelete(void*) { ++g.mutexDelete; }
void OS_MutexObtain(void*) { ++g.mutexObtain; }
void OS_MutexRelease(void*) { ++g.mutexRelease; }
void* OS_ThreadLaunch(uint32 (*func)(void*), void* arg,
                      uint32 stackSize, const char* name, int a,
                      OSThreadPriority priority) {
    ++g.threadLaunch;
    g.threadFunc = func;
    g.threadArg = arg;
    g.threadStack = stackSize;
    g.threadName = name;
    g.threadA = a;
    g.threadPriority = priority;
    return &g_threadSentinel;
}
void OS_ThreadWait(void*) { ++g.threadWait; }
void OS_ThreadClose(void*) { ++g.threadClose; }
void OS_ThreadSleep(int ms) {
    CHECK(ms == 1000);
    if (++g.sleepCalls >= 2 && g.sleepClears)
        g.sleepClears->bankIsLoading = false;
}
int32 OS_FileRead(void*, void* buffer, int32 size) {
    CHECK(size == 4);
    *static_cast<int32*>(buffer) = g.fileInts[g.fileIdx++];
    return size;
}
ZIPFile* ZIP_FileCreate(const char* name) {
    g.zipCreated.emplace_back(name);
    return new ZIPFile;
}
uint32 BankLoadingThread(void*) { return 0; }
void AddLoaderTask(LoadTask* task) { g.addedTasks.push_back(task); }

class CAEAudioUtility {
public:
    static uint32 ConvertFromBytesToMS(uint32 bytes,
                                       uint32 frequency,
                                       uint16 channels);
};
uint32 CAEAudioUtility::ConvertFromBytesToMS(uint32 bytes,
                                             uint32 frequency,
                                             uint16 channels) {
    if (!g.convertFreq) { // keep the first call's args
        g.convertBytes = bytes;
        g.convertFreq = frequency;
        g.convertChannels = channels;
    }
    return g.convertResult;
}

OSArray<OALBase*> OALBase::trashCan;
void* trashMutex = &g_mutexSentinel;

namespace {

OALBuffer* MakeBuffer(uint32 refCount) {
    OALBuffer* buffer = static_cast<OALBuffer*>(
        std::calloc(1, sizeof(OALBuffer)));
    buffer->refCount = refCount;
    return buffer;
}

SoundData MakeSound(OALBuffer* buffer, uint32 frequency,
                    uint32 length, int32 loop, uint16 infoFreq,
                    int16 headroom) {
    SoundData sound{};
    sound.buffer = buffer;
    sound.frequency = frequency;
    sound.length = length;
    sound.info.LoopStartOffset = loop;
    sound.info.Frequency = infoFreq;
    sound.info.Headroom = headroom;
    return sound;
}

// Install one bank slot by hand (storage malloc'd like the
// original OSArray growth would).
void SetSlot(CAEMP3BankLoader& loader, uint32 index, uint16 bank,
             uint16 single, const std::vector<SoundData>& sounds) {
    auto& slot = loader.bankSlots.dataPtr[index];
    slot.Bank = bank;
    slot.singleSound = single;
    slot.sounds.numAlloced = slot.sounds.numEntries =
        static_cast<uint32>(sounds.size());
    slot.sounds.dataPtr = static_cast<SoundData*>(
        std::malloc(sounds.size() * sizeof(SoundData)));
    std::memcpy(slot.sounds.dataPtr, sounds.data(),
                sounds.size() * sizeof(SoundData));
}


} // namespace

int main() {
    // Ctor: semaphore, mutex, thread launch, then
    // m_bInitialised cleared.
    CAEMP3BankLoader* loader = new CAEMP3BankLoader;
    CHECK(g.baseCtor == 1);
    CHECK(g.semCreate == 1 && loaderSemaphore == &g_semSentinel);
    CHECK(g.mutexCreate == 1 && g.mutexName == "BankLoaderMutex");
    CHECK(loaderMutex == &g_mutexSentinel);
    CHECK(g.threadLaunch == 1 && g.threadFunc == &BankLoadingThread);
    CHECK(g.threadArg == loader && g.threadStack == 4);
    CHECK(g.threadName == "BankLoader" && g.threadA == 1);
    CHECK(g.threadPriority == OSTP_LOW);
    CHECK(loaderThread == &g_threadSentinel);
    CHECK(!loader->bankIsLoading && !loader->m_bInitialised);
    CHECK(loader->zipFiles.numEntries == 0);
    CHECK(loader->bankSlots.numEntries == 0);

    // Initialise failure: base says no, nothing else runs.
    g.baseInit = 0;
    CHECK(loader->Initialise() == 0);
    CHECK(g.zipCreated.empty());
    g.baseInit = 1;

    // Initialise: zip per sfx pak, slots stamped 0xFFFF,
    // SOUNDINF.DAT bank table with running offsets.
    loader->m_nSfxPakCount = 2;
    loader->m_nBankSlotCount = 3;
    loader->m_nBankCount = 10;
    loader->m_pSfxPakLookupData = new tSfxPackFile[2]();
    std::strcpy(loader->m_pSfxPakLookupData[0].BaseFilename, "FEET");
    std::strcpy(loader->m_pSfxPakLookupData[1].BaseFilename, "PAIN");
    g.fileInts = {2, 3, 5};
    CHECK(loader->Initialise() == 1);
    CHECK(g.zipCreated.size() == 2);
    CHECK(g.zipCreated[0] == "AUDIO\\SFX\\FEET.osw");
    CHECK(g.zipCreated[1] == "AUDIO\\SFX\\PAIN.osw");
    CHECK(loader->zipFiles.numEntries == 2);
    CHECK(loader->m_pSfxPakLookupData == nullptr);
    CHECK(loader->bankSlots.numEntries == 3);
    for (int i = 0; i < 3; ++i)
        CHECK(loader->bankSlots.dataPtr[i].Bank == 0xFFFF);
    CHECK(g.openName == "AUDIO/CONFIG/SOUNDINF.DAT");
    CHECK(g.openMode == "rb" && soundInfoFile == 0x1234);
    CHECK(bankInfo.numEntries == 2);
    CHECK(bankInfo.dataPtr[0].numSounds == 3);
    CHECK(bankInfo.dataPtr[0].soundInfoOffset == 12);
    CHECK(bankInfo.dataPtr[1].numSounds == 5);
    CHECK(bankInfo.dataPtr[1].soundInfoOffset == 48);
    loader->m_bInitialised = 1;

    // Whole-bank slot 0 (bank 7, sounds 0..1), single slot 1
    // (bank 8, sound 5 alone at index 0).
    OALBuffer* buf0 = MakeBuffer(1);
    OALBuffer* buf1 = MakeBuffer(2);
    OALBuffer* buf2 = MakeBuffer(1);
    SetSlot(*loader, 0, 7, 0xFFFF,
            {MakeSound(buf0, 22050, 1000, 441, 22050, -250),
             MakeSound(buf1, 11025, 2000, -1, 11025, 50)});
    SetSlot(*loader, 1, 8, 5,
            {MakeSound(buf2, 44100, 3000, 0, 44100, 100)});

    CHECK(loader->IsSoundBankLoaded(7, 0) == 1);
    CHECK(loader->IsSoundBankLoaded(8, 1) == 0);
    CHECK(loader->GetSoundBankLoadingStatus(7, 0) == 1);
    CHECK(loader->IsSoundLoaded(7, 1, 0) == 1);
    CHECK(loader->IsSoundLoaded(7, 2, 0) == 0);
    CHECK(loader->IsSoundLoaded(8, 5, 1) == 1);
    CHECK(loader->IsSoundLoaded(8, 0, 1) == 0);
    CHECK(loader->GetSoundLoadingStatus(8, 5, 1) == 1);

    uint16 freq = 0;
    CHECK(loader->GetSoundBuffer(1, 0, &freq) == buf1);
    CHECK(freq == 11025);
    CHECK(loader->GetSoundBuffer(2, 0, &freq) == nullptr);
    CHECK(loader->GetSoundBuffer(5, 1, &freq) == buf2);
    CHECK(freq == static_cast<uint16>(44100));

    CHECK(loader->GetSoundHeadroom(0, 0) == -2.5f);
    CHECK(loader->GetSoundHeadroom(5, 1) == 1.0f);
    CHECK(loader->GetLoopOffset(0, 0) == 441);
    CHECK(loader->GetLoopOffset(1, 0) == -1);
    CHECK(loader->GetLoopOffset(5, 1) == 0);

    // LoadSoundBank/LoadSound: already-loaded and guard
    // cases queue nothing; a fresh bank queues one task.
    g.lookup.PackFile = 1;
    loader->LoadSoundBank(7, 0);
    loader->LoadSound(7, 1, 0);
    loader->LoadSound(8, 5, 1);
    loader->LoadSound(11, 0, 0);      // bank > m_nBankCount
    loader->LoadSound(7, 0x190, 0);   // sound > 0x18F
    loader->LoadSoundBank(7, -1);     // slot < 0
    loader->LoadSoundBank(7, 4);      // slot > m_nBankSlotCount
    CHECK(g.addedTasks.empty());
    loader->LoadSoundBank(9, 2);
    CHECK(g.addedTasks.size() == 1);
    CHECK(g.addedTasks[0]->fromZIP ==
          loader->zipFiles.dataPtr[1]);
    CHECK(g.addedTasks[0]->bankId == 9);
    CHECK(g.addedTasks[0]->soundId == -1);
    CHECK(g.addedTasks[0]->intoSlotId == 2);
    delete g.addedTasks[0];
    g.addedTasks.clear();

    // LoadRequest dedupe: queued whole-bank task covers a
    // single-sound request for the same zip+bank.
    LoadTask* queued = new LoadTask();
    queued->fromZIP = loader->zipFiles.dataPtr[0];
    queued->bankId = 3;
    queued->soundId = -1;
    loaderTasks.Add(queued);
    loader->LoadRequest(loader->zipFiles.dataPtr[0], 3, 4, 0);
    CHECK(g.addedTasks.empty());
    loader->LoadRequest(loader->zipFiles.dataPtr[0], 4, 4, 0);
    CHECK(g.addedTasks.size() == 1);
    delete g.addedTasks[0];
    g.addedTasks.clear();
    loaderTasks.numEntries = 0;
    delete queued;

    // UpdateVirtualChannels.
    tVirtualChannelSettings settings;
    for (int i = 0; i < 300; ++i)
        settings.BankSlotIDs[i] = settings.SoundIDs[i] = -1;
    settings.BankSlotIDs[0] = 0; settings.SoundIDs[0] = 0;
    settings.BankSlotIDs[1] = 0; settings.SoundIDs[1] = 1;
    settings.BankSlotIDs[2] = 1; settings.SoundIDs[2] = 5;
    settings.BankSlotIDs[3] = 1; settings.SoundIDs[3] = 6;
    settings.BankSlotIDs[4] = 2; settings.SoundIDs[4] = 0;
    int16 lengths[300], loops[300];
    loader->UpdateVirtualChannels(&settings, lengths, loops);
    CHECK(lengths[0] == 1000 && loops[0] == 777);
    CHECK(g.convertBytes == 441 && g.convertFreq == 22050);
    CHECK(g.convertChannels == 1);
    CHECK(lengths[1] == 2000 && loops[1] == -1); // no loop
    CHECK(lengths[2] == 3000 && loops[2] == 777);
    CHECK(lengths[3] == -1 && loops[3] == -1);
    CHECK(lengths[4] == -1 && loops[4] == -1); // empty slot
    CHECK(lengths[5] == -1 && loops[5] == -1);

    // Service: finished task replaces slot 0; buf0 (ref 1)
    // goes to the trash can, buf1 (ref 2) drops to 1.
    loader->m_pBankSlotData = static_cast<tBankSlot*>(
        std::calloc(3, sizeof(tBankSlot)));
    LoadTask* done = new LoadTask();
    done->bankId = 9;
    done->soundId = -1;
    done->intoSlotId = 0;
    OALBuffer* buf3 = MakeBuffer(1);
    done->result.Add(MakeSound(buf3, 8000, 500, -1, 8000, 0));
    finishedTasks.Add(done);
    loader->Service();
    CHECK(finishedTasks.numEntries == 0);
    CHECK(loader->bankSlots.dataPtr[0].Bank == 9);
    CHECK(loader->bankSlots.dataPtr[0].singleSound == 0xFFFF);
    CHECK(loader->bankSlots.dataPtr[0].sounds.numEntries == 1);
    CHECK(loader->bankSlots.dataPtr[0].sounds.dataPtr[0].buffer ==
          buf3);
    CHECK(loader->m_pBankSlotData[0].Bank == 9);
    CHECK(OALBase::trashCan.numEntries == 1);
    CHECK(OALBase::trashCan.dataPtr[0] == buf0);
    CHECK(buf1->refCount == 1);

    // Uninitialised getters.
    loader->m_bInitialised = 0;
    CHECK(loader->IsSoundBankLoaded(9, 0) == 0);
    CHECK(loader->IsSoundLoaded(9, 0, 0) == 0);
    CHECK(loader->GetSoundHeadroom(0, 0) == 0.0f);
    CHECK(loader->GetLoopOffset(0, 0) == -1);
    loader->LoadSoundBank(1, 0);
    CHECK(g.addedTasks.empty());
    // GetSoundBuffer has no initialised check (quirk).
    CHECK(loader->GetSoundBuffer(0, 0, &freq) == buf3);

    // Dtor: kill flag, thread/semaphore/mutex teardown,
    // bankIsLoading wait, zip deletion, file close.
    loader->bankIsLoading = true;
    g.sleepClears = loader;
    delete loader;
    CHECK(killLoaderThread);
    CHECK(g.semPost == 1 && g.threadWait == 1);
    CHECK(g.threadClose == 1 && loaderThread == nullptr);
    CHECK(g.semDelete == 1 && loaderSemaphore == nullptr);
    CHECK(g.sleepCalls == 2);
    CHECK(g.mutexDelete == 1 && loaderMutex == nullptr);
    CHECK(g.closedFile == 0x1234 && soundInfoFile == 0);
    CHECK(g.zipDtor == 2);
    CHECK(g.baseDtor == 1);

    std::free(buf0);
    std::free(buf1);
    std::free(buf2);
    std::free(buf3);
    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures != 0;
}
