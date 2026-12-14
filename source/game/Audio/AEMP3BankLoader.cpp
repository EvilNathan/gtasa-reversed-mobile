// CAEMP3BankLoader — see AEMP3BankLoader.h. Reimplemented
// from the arm64 disassembly of the locked target build
// (0x3379A4..0x338878). Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked.

#include "AEMP3BankLoader.h"

#include <cstdlib>
#include <cstring>

// --- Externals (original mangled names; not reversed yet,
// except CFileMgr which is reversed and declared in
// Core/FileMgr.h) ---

// DWARF OS_BASE/OS/OSThread.h:14.
enum OSThreadPriority { OSTP_LOW = 0, OSTP_NORMAL = 1,
                        OSTP_HIGH = 2, OSTP_MAX = 3 };

void* OS_SemaphoreCreate();  // 0x321EC0
void OS_SemaphoreDelete(void* sem); // 0x321EF8
void OS_SemaphorePost(void* sem);   // 0x321EFC
void* OS_MutexCreate(const char* name); // 0x31B4C0
void OS_MutexDelete(void* mutex);   // 0x31B550
void OS_MutexObtain(void* mutex);   // 0x31B5A0
void OS_MutexRelease(void* mutex);  // 0x31B5B4
void* OS_ThreadLaunch(uint32 (*func)(void*), void* arg,
                      uint32 stackSize, const char* name,
                      int a, OSThreadPriority priority); // 0x321B78
void OS_ThreadWait(void* thread);   // 0x321E58
void OS_ThreadClose(void* thread);  // 0x321E6C
void OS_ThreadSleep(int ms);        // 0x31FE08
int32 OS_FileRead(void* file, void* buffer, int32 size); // 0x31C190
ZIPFile* ZIP_FileCreate(const char* name); // 0x326C78

// Same-TU helpers, not in this class ledger.
uint32 BankLoadingThread(void* arg); // 0x3377D8
void AddLoaderTask(LoadTask* task);  // 0x33764C

class CAEAudioUtility {
public:
    static uint32 ConvertFromBytesToMS(uint32 bytes,
                                       uint32 frequency,
                                       uint16 channels); // 0x46DE98
};

// TU globals (see header). trashMutex belongs to
// Audio/OALManagement.cpp and stays external.
OSArray<BankData> bankInfo;
unsigned long long soundInfoFile;
void* loaderThread;
void* loaderSemaphore;
bool killLoaderThread;
ZIPFile* LoadTask::lastZIP;
void* LoadTask::lastHandle;
OSArray<LoadTask*> loaderTasks;
OSArray<LoadTask*> finishedTasks;
void* loaderMutex;

namespace {

// OSArray operations inlined in the original (LIBArray.h);
// OALSource.h only defines Add/Remove/Find/~OSArray.
// Growth TERAMATI: newCap = 4 * needed / 3 + 3, malloc +
// memcpy + free of the old buffer (not realloc).
template <typename T>
void ArrayRealloc(OSArray<T>& array, uint32 newCap) {
    T* newData = static_cast<T*>(std::malloc(newCap * sizeof(T)));
    if (array.dataPtr) {
        std::memcpy(static_cast<void*>(newData), array.dataPtr,
                    array.numEntries * sizeof(T));
        std::free(array.dataPtr);
    }
    array.numAlloced = newCap;
    array.dataPtr = newData;
}

template <typename T>
void ArrayCheckSize(OSArray<T>& array, uint32 needed) {
    if (array.numAlloced < needed)
        ArrayRealloc(array, 4 * needed / 3 + 3);
}

// Reserve: exact capacity, no growth factor (TERAMATI in
// Initialise's bankInfo.Reserve).
template <typename T>
void ArrayReserve(OSArray<T>& array, uint32 count) {
    if (array.numAlloced < count)
        ArrayRealloc(array, count);
}

template <typename T>
void ArrayAddZeroed(OSArray<T>& array, int32 count) {
    ArrayCheckSize(array,
                   array.numEntries + static_cast<uint32>(count));
    std::memset(static_cast<void*>(array.dataPtr + array.numEntries), 0,
                static_cast<std::size_t>(
                    static_cast<int64>(count)) *
                    sizeof(T));
    array.numEntries += static_cast<uint32>(count);
}

template <typename T>
void ArrayAddArray(OSArray<T>& array, const T* items,
                   uint32 count) {
    ArrayCheckSize(array, array.numEntries + count);
    if (count)
        std::memcpy(static_cast<void*>(array.dataPtr + array.numEntries), items,
                    count * sizeof(T));
    array.numEntries += count;
}

// Dealloc (also ~OSArray's body): storage only, elements
// are not released.
template <typename T>
void ArrayDealloc(OSArray<T>& array) {
    array.numEntries = 0;
    if (array.dataPtr)
        std::free(array.dataPtr);
    array.dataPtr = nullptr;
    array.numAlloced = 0;
}

} // namespace

// 0x3379A4. The loader thread is launched here, before
// Initialise; m_bInitialised is cleared only after the
// launch (quirk, TERAMATI ordering).
CAEMP3BankLoader::CAEMP3BankLoader() : bankIsLoading(false) {
    loaderSemaphore = OS_SemaphoreCreate();
    loaderMutex = OS_MutexCreate("BankLoaderMutex");
    loaderThread = OS_ThreadLaunch(&BankLoadingThread, this, 4,
                                   "BankLoader", 1, OSTP_LOW);
    m_bInitialised = 0;
}

// 0x337A40. Quirk: the SoundData buffers in each slot are
// not released here (only the sounds storage is freed);
// Service is the path that refcount-releases them.
CAEMP3BankLoader::~CAEMP3BankLoader() {
    killLoaderThread = true;
    OS_SemaphorePost(loaderSemaphore);
    OS_ThreadWait(loaderThread);
    OS_ThreadClose(loaderThread);
    loaderThread = nullptr;
    OS_SemaphoreDelete(loaderSemaphore);
    loaderSemaphore = nullptr;
    while (bankIsLoading)
        OS_ThreadSleep(1000);
    OS_MutexDelete(loaderMutex);
    loaderMutex = nullptr;
    CFileMgr::CloseFile(soundInfoFile);
    soundInfoFile = 0;
    for (uint32 i = 0; i < zipFiles.numEntries; ++i)
        delete zipFiles.dataPtr[i];
    for (uint32 i = 0; i < bankSlots.numEntries; ++i)
        ArrayDealloc(bankSlots.dataPtr[i].sounds);
    ArrayDealloc(bankSlots);
    ArrayDealloc(zipFiles);
    // Member ~OSArray runs again on the emptied arrays
    // (no-op), then ~CAEBankLoader.
}

// 0x337BD0. Quirks: m_pSfxPakLookupData is delete[]d and
// nulled here; bankSlots entries are stamped Bank=0xFFFF
// from index 0 (not from the old numEntries); the
// SOUNDINF.DAT handle is never checked for failure.
uint8 CAEMP3BankLoader::Initialise() {
    if (!CAEBankLoader::Initialise())
        return 0;
    for (int32 i = 0; i < m_nSfxPakCount; ++i) {
        // Buffer size INFERENSI (frame layout only).
        char path[64] = "AUDIO\\SFX\\";
        std::strcat(path, m_pSfxPakLookupData[i].BaseFilename);
        std::strcat(path, ".osw");
        zipFiles.Add(ZIP_FileCreate(path));
    }
    delete[] m_pSfxPakLookupData;
    m_pSfxPakLookupData = nullptr;
    ArrayAddZeroed(bankSlots, m_nBankSlotCount);
    for (uint32 i = 0;
         i < static_cast<uint32>(
                 static_cast<int32>(m_nBankSlotCount));
         ++i)
        bankSlots.dataPtr[i].Bank = 0xFFFF;
    soundInfoFile =
        CFileMgr::OpenFile("AUDIO/CONFIG/SOUNDINF.DAT", "rb");
    int32 count = 0;
    OS_FileRead(reinterpret_cast<void*>(soundInfoFile), &count, 4);
    ArrayReserve(bankInfo, static_cast<uint32>(count));
    int32 offset = count * 4 + 4;
    for (int32 i = 0; i < count; ++i) {
        BankData data;
        data.soundInfoOffset = offset;
        OS_FileRead(reinterpret_cast<void*>(soundInfoFile),
                    &data.numSounds, 4);
        bankInfo.Add(data);
        offset += data.numSounds * 12;
    }
    return 1;
}

// 0x337F74. Installs every finished task into its slot:
// old buffers are refcount-released into the trash can,
// the task's sounds are appended (the slot was cleared,
// so this replaces), and the task is deleted.
void CAEMP3BankLoader::Service() {
    OS_MutexObtain(loaderMutex);
    for (uint32 i = 0; i < finishedTasks.numEntries; ++i) {
        LoadTask* task = finishedTasks.dataPtr[i];
        LoadedBankData& slot =
            bankSlots.dataPtr[task->intoSlotId];
        for (uint32 j = 0; j < slot.sounds.numEntries; ++j) {
            OALBuffer* buffer = slot.sounds.dataPtr[j].buffer;
            if (buffer && --buffer->refCount == 0) {
                OS_MutexObtain(trashMutex);
                OALBase::trashCan.Add(buffer);
                OS_MutexRelease(trashMutex);
            }
        }
        slot.sounds.numEntries = 0;
        ArrayAddArray(slot.sounds, task->result.dataPtr,
                      task->result.numEntries);
        slot.Bank = static_cast<uint16>(task->bankId);
        slot.singleSound = static_cast<uint16>(task->soundId);
        m_pBankSlotData[task->intoSlotId].Bank =
            static_cast<int16>(task->bankId);
        delete task;
    }
    finishedTasks.numEntries = 0;
    OS_MutexRelease(loaderMutex);
}

// 0x338270. No m_bInitialised or slot bounds check
// (quirk). A single-sound slot answers index 0 without a
// bounds check; otherwise sound must be in range.
OALBuffer* CAEMP3BankLoader::GetSoundBuffer(uint16 sound,
                                            int16 slot,
                                            uint16* frequency) {
    LoadedBankData& data = bankSlots.dataPtr[slot];
    uint32 index;
    if (data.singleSound == sound)
        index = 0;
    else if (data.sounds.numEntries <= sound)
        return nullptr;
    else
        index = sound;
    *frequency =
        static_cast<uint16>(data.sounds.dataPtr[index].frequency);
    return data.sounds.dataPtr[index].buffer;
}

// 0x3382CC. Drops the request if an equivalent task is
// already queued (a queued whole-bank task, soundId -1,
// also covers a single-sound request). The mutex is
// released before the task is allocated and queued.
void CAEMP3BankLoader::LoadRequest(ZIPFile* zip, int bank,
                                   int sound, int slot) {
    OS_MutexObtain(loaderMutex);
    for (uint32 i = 0; i < loaderTasks.numEntries; ++i) {
        LoadTask* task = loaderTasks.dataPtr[i];
        if (task->fromZIP == zip && task->bankId == bank &&
            (task->soundId == -1 || task->soundId == sound)) {
            OS_MutexRelease(loaderMutex);
            return;
        }
    }
    OS_MutexRelease(loaderMutex);
    LoadTask* task = new LoadTask();
    task->fromZIP = zip;
    task->bankId = bank;
    task->soundId = sound;
    task->intoSlotId = slot;
    AddLoaderTask(task);
}

// 0x3383A8. Guards are inclusive at the top end (bank ==
// m_nBankCount and slot == m_nBankSlotCount pass, quirk);
// unlike LoadSound there is no zipFiles bounds check.
void CAEMP3BankLoader::LoadSoundBank(uint16 bank, int16 slot) {
    if (!m_bInitialised || bank > m_nBankCount || slot < 0 ||
        slot > m_nBankSlotCount)
        return;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    if (data.Bank == bank &&
        static_cast<int16>(data.singleSound) == -1)
        return;
    LoadRequest(zipFiles.dataPtr[GetBankLookup(bank)->PackFile],
                bank, -1, slot);
}

// 0x338454. No bounds checks (quirk).
uint8 CAEMP3BankLoader::IsSoundBankLoaded(uint16 bank,
                                          int16 slot) {
    if (!m_bInitialised)
        return 0;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    return data.Bank == bank &&
           static_cast<int16>(data.singleSound) == -1;
}

// 0x33849C. Same inclusive-top guards as LoadSoundBank,
// plus sound <= 0x18F and a zipFiles bounds check.
void CAEMP3BankLoader::LoadSound(uint16 bank, uint16 sound,
                                 int16 slot) {
    if (!m_bInitialised || sound > 0x18F ||
        bank > m_nBankCount || slot < 0 ||
        slot > m_nBankSlotCount)
        return;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    if (data.Bank == bank) {
        if (data.singleSound == 0xFFFF) {
            if (data.sounds.numEntries > sound)
                return;
        } else if (data.singleSound == sound) {
            return;
        }
    }
    uint8 pack = GetBankLookup(bank)->PackFile;
    if (zipFiles.numEntries <= pack)
        return;
    LoadRequest(zipFiles.dataPtr[pack], bank, sound, slot);
}

// 0x33857C. No bounds checks (quirk).
uint8 CAEMP3BankLoader::IsSoundLoaded(uint16 bank, uint16 sound,
                                      int16 slot) {
    if (!m_bInitialised)
        return 0;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    if (data.Bank != bank)
        return 0;
    if (data.singleSound == 0xFFFF)
        return data.sounds.numEntries > sound;
    return data.singleSound == sound;
}

// 0x3385E4. No bounds check on sound (quirk); a
// single-sound slot reads index 0.
float CAEMP3BankLoader::GetSoundHeadroom(uint16 sound,
                                         int16 slot) {
    if (!m_bInitialised)
        return 0.0f;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    uint32 index = data.singleSound == sound ? 0 : sound;
    return data.sounds.dataPtr[index].info.Headroom / 100.0f;
}

// 0x338638. Body identical to IsSoundBankLoaded
// (TERAMATI): 1 only once the whole bank is installed,
// no distinct "loading" value.
uint8 CAEMP3BankLoader::GetSoundBankLoadingStatus(uint16 bank,
                                                  int16 slot) {
    if (!m_bInitialised)
        return 0;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    return data.Bank == bank &&
           static_cast<int16>(data.singleSound) == -1;
}

// 0x338680. No bounds check on sound (quirk). LoopStart
// Offset < 1 is returned as-is; otherwise scaled by
// frequency / info.Frequency (integer, truncating).
int CAEMP3BankLoader::GetLoopOffset(uint16 sound, int16 slot) {
    if (!m_bInitialised)
        return -1;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    uint32 index = data.singleSound == sound ? 0 : sound;
    SoundData& soundData = data.sounds.dataPtr[index];
    int loop = soundData.info.LoopStartOffset;
    if (loop < 1)
        return loop;
    return static_cast<int>(soundData.frequency *
                            static_cast<uint32>(loop) /
                            soundData.info.Frequency);
}

// 0x3386D8. Body identical to IsSoundLoaded (TERAMATI).
uint8 CAEMP3BankLoader::GetSoundLoadingStatus(uint16 bank,
                                              uint16 sound,
                                              int16 slot) {
    if (!m_bInitialised)
        return 0;
    LoadedBankData& data = bankSlots.dataPtr[slot];
    if (data.Bank != bank)
        return 0;
    if (data.singleSound == 0xFFFF)
        return data.sounds.numEntries > sound;
    return data.singleSound == sound;
}

// 0x338740. Fills lengths/loopTimes for the 300 virtual
// channels, -1 where the slot does not hold the requested
// sound. Quirk: the length is written before the
// LoopStartOffset/initialised checks, so a sound with no
// loop (or an uninitialised loader) keeps its length and
// a -1 loop time; ConvertFromBytesToMS gets channels=1.
void CAEMP3BankLoader::UpdateVirtualChannels(
    tVirtualChannelSettings* settings, int16* soundLengths,
    int16* loopTimes) {
    for (int i = 0; i < 300; ++i) {
        soundLengths[i] = -1;
        loopTimes[i] = -1;
        int16 slot = settings->BankSlotIDs[i];
        int16 sound = settings->SoundIDs[i];
        if (slot < 0 || sound < 0)
            continue;
        LoadedBankData& data = bankSlots.dataPtr[slot];
        if (static_cast<int16>(data.Bank) == -1)
            continue;
        if (data.singleSound != 0xFFFF &&
            data.singleSound != sound)
            continue;
        if (data.singleSound == 0xFFFF &&
            data.sounds.numEntries <= static_cast<uint32>(sound))
            continue;
        uint32 index = data.singleSound == 0xFFFF
                           ? static_cast<uint32>(sound)
                           : 0;
        SoundData& soundData = data.sounds.dataPtr[index];
        soundLengths[i] = static_cast<int16>(soundData.length);
        if (soundData.info.LoopStartOffset == -1)
            continue;
        loopTimes[i] = static_cast<int16>(
            CAEAudioUtility::ConvertFromBytesToMS(
                static_cast<uint32>(GetLoopOffset(sound, slot)),
                soundData.frequency, 1));
    }
}
