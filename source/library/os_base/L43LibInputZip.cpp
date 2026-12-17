// L43_os_base -- see L43LibInputZip.h. Status: reversed, NOT
// verified on device. Quirks of the original are preserved and
// marked. Shortcut comments mark inlined helpers reproduced once.

#include "L43LibInputZip.h"

#include <cstdio>
#include <new>
#include <pthread.h>
#include <strings.h>
#include <sys/time.h>
#include <unistd.h>

// --- Globals defined in this chunk's TUs (raw zeroed storage for
// the ButtonContainers: ctor/global-init outside chunk, see header).
alignas(ButtonContainer<3>) unsigned char pointers_storage
    [sizeof(ButtonContainer<3>) * 4] asm("pointers");
alignas(ButtonContainer<100>) unsigned char keys_storage
    [sizeof(ButtonContainer<100>)] asm("keys");
alignas(ButtonContainer<16>) unsigned char gamepads_storage
    [sizeof(ButtonContainer<16>) * 4] asm("gamepads");
int32 testIndex = 0;             // 0x85DC80
bool resetPointer = false;       // 0x8B4EB9
bool inputUpdateFromApp = false; // 0x8B6090
bool clearInputNextUpdate = false; // 0x8B6091
void* storageMutex = nullptr;    // 0x8B5020
OSArray<ZIPFile*> ZIPFile::storageFiles; // 0x8B5010

namespace {

// Inline time-now reproduced from LIB_InputEvent / ZIPFile::
// Initialize (TERAMATI; globals at 0x8B4F20/0x8B4F28, names
// INFERENSI). Quirk: out-of-range usec reuses the fractional part
// of the previous reading + 0.00033 instead of usec/1e6.
double currentTime = 0.0; // 0x8B4F20
double lastTimeCheck = 0.0; // 0x8B4F28
double TimeNow() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    double frac;
    if (tv.tv_usec > 1000000 || tv.tv_usec < 0)
        frac = (currentTime -
                static_cast<double>(
                    static_cast<uint32>(currentTime))) +
               0.00033;
    else
        frac = static_cast<double>(tv.tv_usec) / 1000000.0;
    const double now = frac + static_cast<double>(tv.tv_sec);
    currentTime = now;
    if (now - lastTimeCheck > 5.0)
        lastTimeCheck = now;
    return now;
}

// OSFile handle fields touched by ZIP open paths (TERAMATI
// offsets; names INFERENSI): +0x30 entry length, +0x34 previous
// value + entry offset.
struct OSFileLayout {
    char pad[0x30];
    int32 length;   // 0x30
    int32 endPos;   // 0x34
};

// Open with the original retry loop (TERAMATI in ZIPFile::Open
// and OpenFromStorage): up to 20 attempts, usleep(30) after every
// failure including the last; proceeds regardless of failure
// (handle may be stale/null -- quirk preserved).
OSFile OpenEntryWithRetry(ZIPFile* zip, int32 entry,
                          OSFileAccessType access) {
    void* handle = nullptr;
    int32 attempts = 21;
    while (OS_FileOpen(static_cast<OSFileDataArea>(0), &handle,
                       zip->filename, access) != 0) {
        usleep(30);
        if (--attempts <= 1)
            break;
    }
    const ZIPFile::ZipEntry& e = zip->entries.dataPtr[entry];
    OS_FileSetPosition(handle, static_cast<int32>(e.offset));
    OSFileLayout* layout = static_cast<OSFileLayout*>(handle);
    layout->endPos = layout->endPos + static_cast<int32>(e.offset);
    layout->length = static_cast<int32>(e.length);
    return handle;
}

// Lazy recursive storage mutex (inlined in FindFromStorage /
// LockStorage / ZIP_AddStorage, TERAMATI): 0x30 allocation,
// pthread_mutexattr at +0x28, settype(1) = PTHREAD_MUTEX_RECURSIVE.
struct StorageMutexLayout {
    pthread_mutex_t mutex;     // 0x00
    pthread_mutexattr_t attr;  // 0x28 on arm64 (host may differ)
};
void EnsureStorageMutex() {
    if (!storageMutex) {
        void* mem = operator new(0x30);
        StorageMutexLayout* layout =
            static_cast<StorageMutexLayout*>(mem);
        // Original addresses the attr at fixed +0x28.
        pthread_mutexattr_t* attr = reinterpret_cast<pthread_mutexattr_t*>(
            static_cast<char*>(mem) + 0x28);
        pthread_mutexattr_init(attr);
        pthread_mutexattr_settype(attr, 1);
        pthread_mutex_init(&layout->mutex, attr);
        storageMutex = mem;
    }
}
void LockStorageMutex() {
    EnsureStorageMutex();
    pthread_mutex_lock(
        &static_cast<StorageMutexLayout*>(storageMutex)->mutex);
}

// SortEntries body, also inlined at the end of the ZIP parse in
// Initialize (TERAMATI): qsort only if an adjacent pair is out of
// order (strcasecmp(prev, cur) >= 1).
void SortEntriesImpl(ZIPFile* zip) {
    const uint32 count = zip->entries.numEntries;
    if (count < 2)
        return;
    for (uint32 i = 1; i < count; ++i) {
        if (strcasecmp(zip->entries.dataPtr[i - 1].filename,
                       zip->entries.dataPtr[i].filename) >= 1) {
            std::qsort(zip->entries.dataPtr, count,
                       sizeof(ZIPFile::ZipEntry),
                       &ZIPFile::EntryCompare);
            return;
        }
    }
}

} // namespace

// --- _GLOBAL__sub_I_* (TERAMATI): zero the OSArray (16 bytes),
// __cxa_atexit its destructor. Order: zero first, then register.
extern "C" void* __dso_handle;
extern "C" int __cxa_atexit(void (*fn)(void*), void* arg,
                            void* dso);
void StreamsDtor(void*)
    asm("_ZN7OSArrayI24_rpGeometryStreamBuilderED2Ev");
void MappingPairArrayDtor(void*)
    asm("_ZN7OSArrayI11MappingPairED2Ev");
void KeyPairArrayDtor(void*) asm("_ZN7OSArrayI7KeyPairED2Ev");
using AtexitFn = void (*)(void*);

extern "C" void GlobalSubINative() asm("_GLOBAL__sub_I_native.cpp");
extern "C" void GlobalSubINative() {
    std::memset(static_cast<void*>(&streams), 0, 16);
    __cxa_atexit(reinterpret_cast<AtexitFn>(&StreamsDtor),
                 &streams, __dso_handle);
}
extern "C" void GlobalSubIHID() asm("_GLOBAL__sub_I_HID.cpp");
extern "C" void GlobalSubIHID() {
    std::memset(static_cast<void*>(&CHID_m_MappingPairs), 0, 16);
    __cxa_atexit(reinterpret_cast<AtexitFn>(&MappingPairArrayDtor),
                 &CHID_m_MappingPairs, __dso_handle);
}
extern "C" void GlobalSubIHIDKeyboard()
    asm("_GLOBAL__sub_I_HIDKeyboard.cpp");
extern "C" void GlobalSubIHIDKeyboard() {
    std::memset(static_cast<void*>(&CHIDKeyboard_m_KeyPairs), 0, 16);
    __cxa_atexit(reinterpret_cast<AtexitFn>(&KeyPairArrayDtor),
                 &CHIDKeyboard_m_KeyPairs, __dso_handle);
}

// --- LIBInput ---------------------------------------------------

namespace {
// Event payload layouts (TERAMATI field offsets; names INFERENSI).
struct KeyboardPayload { int32 key; };                    // +0x00
struct PointerMovePayload {
    int32 pointer;      // 0x00
    char pad[8];
    int32 x;            // 0x0C
    int32 y;            // 0x10
    char pad2[0xC];
    float force;        // 0x20
};
struct PointerButtonPayload {
    int32 pointer;      // 0x00
    int32 button;       // 0x04
    int32 x;            // 0x08
    int32 y;            // 0x0C
    double timeStamp;   // 0x10
    float force;        // 0x18
    OSPointerState state; // 0x1C
};
struct GamepadButtonPayload {
    int32 pad;          // 0x00
    char pad_[4];
    int32 button;       // 0x08
};
struct PointerWheelPayload {
    int32 pointer;      // 0x00
    char pad[0xC];
    float delta;        // 0x10
};
} // namespace

// 0x31CF84. Handles 1/2/3/4/6/7/23, then always forwards to
// OS_ApplicationEvent (TERAMATI jump table).
void LIB_InputEvent(OSEventType type, void* param) {
    switch (type) {
    case OSET_KeyboardDown:
    case OSET_KeyboardUp: {
        const auto* p = static_cast<const KeyboardPayload*>(param);
        ButtonStateChange change;
        change.buttonIndex = p->key;
        change.state = (type == OSET_KeyboardDown) ? OSPS_Down
                                                   : OSPS_Up;
        change.x = keys.systemX;
        change.y = keys.systemY;
        change.timeStamp = TimeNow() - base_time;
        change.force = 0.0f;
        keys.pendingChanges.Add(change);
        break;
    }
    case OSET_PointerMove: {
        const auto* p = static_cast<const PointerMovePayload*>(param);
        ButtonContainer<3>& c = pointers[p->pointer];
        c.systemX = p->x;
        c.systemY = p->y;
        c.systemForce = p->force;
        break;
    }
    case OSET_PointerButton: {
        const auto* p =
            static_cast<const PointerButtonPayload*>(param);
        ButtonContainer<3>& c = pointers[p->pointer];
        ButtonStateChange change;
        change.buttonIndex = p->button;
        change.state = p->state;
        change.x = c.systemX; // old system coords (TERAMATI)
        change.y = c.systemY;
        change.timeStamp = p->timeStamp;
        change.force = p->force;
        c.pendingChanges.Add(change);
        c.systemX = p->x;
        c.systemY = p->y;
        c.systemForce = p->force;
        break;
    }
    case OSET_GamepadButtonDown:
    case OSET_GamepadButtonUp: {
        const auto* p =
            static_cast<const GamepadButtonPayload*>(param);
        ButtonContainer<16>& c = gamepads[p->pad];
        ButtonStateChange change;
        change.buttonIndex = p->button;
        change.state = (type == OSET_GamepadButtonDown) ? OSPS_Down
                                                        : OSPS_Up;
        change.x = c.systemX;
        change.y = c.systemY;
        change.timeStamp = TimeNow() - base_time;
        change.force = 0.0f;
        c.pendingChanges.Add(change);
        break;
    }
    case OSET_PointerWheel: {
        const auto* p =
            static_cast<const PointerWheelPayload*>(param);
        pointers[p->pointer].AccumulatedWheelDelta += p->delta;
        break;
    }
    default:
        break;
    }
    OS_ApplicationEvent(type, param);
}

// 0x31E388.
bool LIB_InputUpdate(int32 mode) {
    if (mode == 0 && inputUpdateFromApp)
        return false; // w0==0 already; return value INFERENSI
    inputUpdateFromApp = (mode != 0);
    const bool clear = clearInputNextUpdate;
    for (int32 i = 0; i < 4; ++i) {
        testIndex = i;
        pointers[i].Update(clear);
    }
    resetPointer = true;
    testIndex = -1;
    if (clearInputNextUpdate && clear)
        clearInputNextUpdate = false;
    keys.Update(false);
    bool result = false;
    for (int32 i = 0; i < 4; ++i)
        result = gamepads[i].Update(false);
    return result;
}

// 0x326FEC. Quirk: only pointer > 1 rejected; negative indexes
// before the array.
bool LIB_PointerGetCoordinates(int32 pointer, int32* x, int32* y,
                               float* force) {
    if (pointer > 1)
        return false;
    *x = pointers[pointer].curX;
    *y = pointers[pointer].curY;
    if (force)
        *force = pointers[pointer].curForce;
    return true;
}

// 0x32703C. Negative pointer/button not rejected (quirk).
int32 LIB_PointerGetButton(int32 pointer, int32 button) {
    if (pointer > 1 || button > 2)
        return -1;
    return pointers[pointer].curState[button];
}

// 0x32706C.
float LIB_PointerGetWheel(int32 pointer) {
    if (pointer > 1)
        return 0.0f;
    return pointers[pointer].WheelDelta;
}

// 0x327090. All four pointers, not just the two readable ones.
void LIB_PointerSetDoubleClickDelay(float delay) {
    for (int32 i = 0; i < 4; ++i)
        pointers[i].doubleClickDelay = delay;
}

// 0x3270AC.
bool LIB_PointerDoubleClicked(int32 pointer, int32 button) {
    if (pointer > 1 || button > 2)
        return false;
    return pointers[pointer].doubleClicked[button];
}

// 0x3270E8. (state | 1) == 3, i.e. Down or Held.
bool LIB_KeyboardIsDown(OSKeyboardKey key) {
    return (keys.curState[key] | 1) == 3;
}

// 0x327104.
OSPointerState LIB_KeyboardState(OSKeyboardKey key) {
    return keys.curState[key];
}

// 0x327114.
bool LIB_KeyboardPressed(OSKeyboardKey key) {
    return keys.curState[key] == OSPS_Down;
}

// 0x32712C. Age one key: Up -> Released, Down -> Held.
void LIB_KeyboardUpdateKey(OSKeyboardKey key) {
    const OSPointerState state = keys.curState[key];
    if (static_cast<uint32>(state + 1) < 2)
        keys.curState[key] = OSPS_Released;
    else if (state == OSPS_Down)
        keys.curState[key] = OSPS_Held;
}

// 0x327164. Both down, and at least one just pressed.
bool LIB_KeyboardComboPressed(OSKeyboardKey key1,
                              OSKeyboardKey key2) {
    const OSPointerState s1 = keys.curState[key1];
    if ((s1 | 1) != 3)
        return false;
    const OSPointerState s2 = keys.curState[key2];
    if ((s2 | 1) != 3)
        return false;
    if (s1 == OSPS_Down)
        return true;
    return s2 == OSPS_Down;
}

// 0x3271B8.
bool LIB_KeyboardDoubleTapped(OSKeyboardKey key) {
    return keys.doubleClicked[key];
}

// 0x3271CC. No bounds checks at all (quirk).
OSPointerState LIB_GamepadState(int32 pad, int32 button) {
    return gamepads[pad].curState[button];
}

// 0x3271E4.
void LIB_ClearInputNextUpdate() { clearInputNextUpdate = true; }

// ButtonContainer<N>::Update (TERAMATI, identical for 3/16/100).
template <int N>
bool ButtonContainer<N>::Update(bool clear) {
    WheelDelta = AccumulatedWheelDelta;
    AccumulatedWheelDelta = 0.0f;
    for (int32 i = 0; i < N; ++i) {
        const OSPointerState state = curState[i];
        if (static_cast<uint32>(state + 1) < 2)
            curState[i] = OSPS_Released;
        else if (state == OSPS_Down)
            curState[i] = OSPS_Held;
        if (doubleClicked[i])
            doubleClicked[i] = false;
    }
    if (clear) {
        pendingChanges.numEntries = 0;
        for (int32 i = 0; i < N; ++i) {
            doubleClicked[i] = false;
            curState[i] = OSPS_Released;
        }
    } else {
        for (uint32 i = 0; i < pendingChanges.numEntries; ++i) {
            const ButtonStateChange& change =
                pendingChanges.dataPtr[i];
            const int32 button = change.buttonIndex;
            const OSPointerState cur = curState[button];
            if (cur == change.state)
                continue;
            if (cur == OSPS_Released && change.state == OSPS_Up)
                continue;
            if (cur == OSPS_Held) {
                if (change.state == OSPS_Down)
                    continue;
            } else if (static_cast<uint32>(cur + 1) < 2 ||
                       cur == OSPS_Down) {
                // Change too soon after the previous one: keep it
                // (and the rest) for next frame. Quirk: reads
                // pendingChanges[i-1] for cur coords/force and
                // memmoves the remainder to the front.
                curX = pendingChanges.dataPtr[i - 1].x;
                curY = pendingChanges.dataPtr[i - 1].y;
                curForce = pendingChanges.dataPtr[i - 1].force;
                std::memmove(pendingChanges.dataPtr,
                             &pendingChanges.dataPtr[i],
                             (pendingChanges.numEntries - i) *
                                 sizeof(ButtonStateChange));
                pendingChanges.numEntries -= i;
                return false;
            }
            curState[button] = change.state;
            if (change.state == OSPS_Up) {
                if (doubleClickDelay >
                        static_cast<float>(change.timeStamp -
                                           lastUp[button]) &&
                    std::abs(curX - lastUpX[button]) <
                        windowSize[0] / 10 &&
                    std::abs(curY - lastUpY[button]) <
                        windowSize[0] / 10)
                    doubleClicked[button] = true;
                lastUp[button] = change.timeStamp;
                lastUpX[button] = curX;
                lastUpY[button] = curY;
            }
        }
    }
    curX = systemX;
    curY = systemY;
    curForce = systemForce;
    pendingChanges.numEntries = 0;
    return true;
}

// ButtonContainer<100>::~ButtonContainer (0x336894): pendingChanges
// storage only (inlined ~OSArray).
template <int N>
ButtonContainer<N>::~ButtonContainer() {
    pendingChanges.numEntries = 0;
    if (pendingChanges.dataPtr)
        std::free(pendingChanges.dataPtr);
    pendingChanges.dataPtr = nullptr;
    pendingChanges.numAlloced = 0;
}

// --- LIBZipFile -------------------------------------------------

// 0x3261B8 (D1/D2). Quirk: pooledName != nullptr frees the pool
// and skips freeing individual entry filenames.
ZIPFile::~ZIPFile() {
    if (pooledName) {
        std::free(pooledName);
        pooledName = nullptr;
    } else {
        for (uint32 i = 0; i < entries.numEntries; ++i)
            std::free(entries.dataPtr[i].filename);
    }
    entries.numEntries = 0;
    if (entries.dataPtr)
        std::free(entries.dataPtr);
    entries.dataPtr = nullptr;
    entries.numAlloced = 0;
}

// 0x326118.
int32 ZIPFile::EntryCompare(const void* a, const void* b) {
    return strcasecmp(static_cast<const ZipEntry*>(a)->filename,
                      static_cast<const ZipEntry*>(b)->filename);
}

// 0x326124.
void ZIPFile::SortEntries() { SortEntriesImpl(this); }

// 0x32624C. Two formats (TERAMATI):
//  - "<name>.idx" present: pooled index (count, then per entry
//    offset/length/u16 nameLen/name). Read whole if < 2 MiB, else
//    streamed. Entries are written from index 0 while numEntries
//    grows by count (quirk if entries already existed); no sort.
//  - otherwise: scan ZIP local file headers of <name> itself,
//    stored entries only in effect (length = compressed size,
//    offset = data start), skipping directories; then Shrink +
//    SortEntries. The file handle is never closed on this path
//    (quirk). TimeNow() side effect on the pooled path only.
bool ZIPFile::Initialize(const char* name) {
    void* handle = nullptr;
    if (OS_FileOpen(static_cast<OSFileDataArea>(0), &handle, name,
                    static_cast<OSFileAccessType>(0)) != 0)
        return false;
    std::strcpy(filename, name); // 260-byte field, no bound (quirk)
    char buf[512];
    std::snprintf(buf, 512, "%s.idx", filename);
    void* idxHandle = nullptr;
    if (OS_FileOpen(static_cast<OSFileDataArea>(0), &idxHandle, buf,
                    static_cast<OSFileAccessType>(0)) != 0) {
        // ZIP local-header scan.
        int32 pos = 0;
        uint32 sig = 0;
        OS_FileSetPosition(handle, 0);
        OS_FileRead(handle, &sig, 4);
        if (sig != 0x04034B50u) {
            entries.Shrink();
            SortEntriesImpl(this);
            return true;
        }
        for (;;) {
            uint16_t flags = 0;
            uint32 compressedSize = 0;
            uint32 uncompressedSize = 0;
            int16_t nameLen = 0;
            int16_t extraLen = 0;
            OS_FileSetPosition(handle, pos + 6);
            OS_FileRead(handle, &flags, 2);
            OS_FileSetPosition(handle, pos + 18);
            OS_FileRead(handle, &compressedSize, 4);
            OS_FileRead(handle, &uncompressedSize, 4);
            OS_FileRead(handle, &nameLen, 2);
            OS_FileRead(handle, &extraLen, 2);
            if (nameLen != 0) {
                OS_FileRead(handle, buf, nameLen);
                buf[static_cast<uint16_t>(nameLen)] = '\0';
            } else {
                buf[0] = '\0';
            }
            const int32 dataPos = pos + nameLen + extraLen + 30;
            const uint32 nameLenU = static_cast<uint16_t>(nameLen);
            if (nameLenU != 0 && buf[nameLenU - 1] != '/' &&
                buf[nameLenU - 1] != '\\') {
                ZipEntry entry;
                entry.offset = static_cast<uint32>(dataPos);
                entry.length = compressedSize;
                entry.filename = strdup(buf);
                entries.Add(entry);
            }
            pos = static_cast<int32>(compressedSize) + dataPos;
            if (flags & 8) { // data descriptor
                OS_FileSetPosition(handle, pos);
                OS_FileRead(handle, &sig, 4);
                if (sig == 0x08074B50u)
                    pos += 4;
                pos += 12;
            }
            OS_FileSetPosition(handle, pos);
            OS_FileRead(handle, &sig, 4);
            if (sig != 0x04034B50u)
                break;
        }
        entries.Shrink();
        SortEntriesImpl(this);
        return true;
    }
    // Pooled .idx path.
    handle = idxHandle;
    const int32 size = OS_FileSize(handle);
    (void)TimeNow();
    if (size >= 0x200000) {
        uint32 count = 0;
        OS_FileRead(handle, &count, 4);
        entries.ReserveExact(count);
        entries.CheckSize(entries.numEntries + count);
        const uint32 base = entries.numEntries;
        entries.numEntries = base + count;
        pooledName = static_cast<char*>(
            std::malloc(size - 9 * static_cast<int32>(count)));
        char* pool = pooledName;
        for (uint32 i = 0; i < count; ++i) {
            ZipEntry& entry = entries.dataPtr[i]; // from 0 (quirk)
            OS_FileRead(handle, &entry.offset, 4);
            OS_FileRead(handle, &entry.length, 4);
            uint16_t nameLen = 0;
            OS_FileRead(handle, &nameLen, 2);
            entry.filename = pool;
            OS_FileRead(handle, pool, nameLen);
            pool[nameLen] = '\0';
            pool += nameLen + 1;
        }
        OS_FileClose(handle);
        return true;
    }
    char* data = static_cast<char*>(std::malloc(size));
    OS_FileRead(handle, data, size);
    OS_FileClose(handle);
    const uint32 count = *reinterpret_cast<uint32*>(data);
    entries.ReserveExact(count);
    entries.CheckSize(entries.numEntries + count);
    const uint32 base = entries.numEntries;
    entries.numEntries = base + count;
    pooledName = static_cast<char*>(
        std::malloc(size - 9 * static_cast<int32>(count)));
    const char* src = data + 4;
    char* pool = pooledName;
    for (uint32 i = 0; i < count; ++i) {
        ZipEntry& entry = entries.dataPtr[i]; // from 0 (quirk)
        std::memcpy(&entry.offset, src, 4);
        std::memcpy(&entry.length, src + 4, 4);
        uint16_t nameLen = 0;
        std::memcpy(&nameLen, src + 8, 2);
        entry.filename = pool;
        std::memcpy(pool, src + 10, nameLen);
        pool[nameLen] = '\0';
        pool += nameLen + 1;
        src += 10 + nameLen;
    }
    std::free(data);
    return true;
}

// 0x326A30. Binary search; strips "./" or ".\\" prefix, converts
// '\\' to '/', trims trailing spaces. Buffer ~0xB8 on stack in the
// original (exact bound BELUM TERBUKTI); no length check (quirk).
int32 ZIPFile::Find(const char* name) {
    if (name[0] == '.' && (name[1] == '\\' || name[1] == '/'))
        name += 2;
    char buf[184];
    const std::size_t len = std::strlen(name);
    for (std::size_t i = 0; i <= len; ++i)
        buf[i] = (name[i] == '\\') ? '/' : name[i];
    if (len != 0) {
        std::size_t i = len - 1;
        while (buf[i] == ' ') {
            buf[i] = '\0';
            if (i == 0)
                break;
            --i;
        }
    }
    int32 lo = 0;
    int32 hi = static_cast<int32>(entries.numEntries) - 1;
    while (lo <= hi) {
        const int32 mid = lo + (hi - lo) / 2;
        const int32 cmp =
            strcasecmp(buf, entries.dataPtr[mid].filename);
        if (cmp >= 1) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
            if (cmp == 0)
                return mid;
        }
    }
    return -1;
}

// 0x3371E8. Tries "assets/<name>", then "assets/<name>.mp3".
// Original builds the prefix without a NUL in the first 8 bytes
// and strcats (stack-garbage quirk); strcpy here is the intended
// behaviour (shortcut).
int32 APKFile::Find(const char* name) {
    char buf[0x110];
    std::strcpy(buf, "assets/");
    std::strcat(buf, name);
    int32 result = ZIPFile::Find(buf);
    if (result == -1) {
        std::strcat(buf, ".mp3");
        result = ZIPFile::Find(buf);
    }
    return result;
}

// 0x326B64.
OSFile ZIPFile::Open(int32 entry, OSFileAccessType access,
                     uint32* length) {
    OSFile handle = OpenEntryWithRetry(this, entry, access);
    if (length)
        *length = entries.dataPtr[entry].length;
    return handle;
}

// 0x326C1C. Quirk: size argument ignored; reads entry.length.
void ZIPFile::ReadExisting(OSFile file, int32 entry, void* data,
                           uint32 /*size*/) {
    OS_FileSetPosition(
        file, static_cast<int32>(entries.dataPtr[entry].offset));
    OS_FileRead(file, data,
                static_cast<int32>(entries.dataPtr[entry].length));
}

// 0x31FFAC.
int32 ZIPFile::FindFromStorage(const char* name, ZIPFile** out) {
    LockStorageMutex();
    for (uint32 i = 0; i < storageFiles.numEntries; ++i) {
        ZIPFile* zip = storageFiles.dataPtr[i];
        const int32 result = zip->Find(name); // virtual slot 0
        if (result != -1) {
            *out = zip;
            UnlockStorage();
            return result;
        }
    }
    UnlockStorage();
    *out = nullptr;
    return -1;
}

// 0x31BE44.
OSFile ZIPFile::OpenFromStorage(const char* name,
                                OSFileAccessType access) {
    ZIPFile* zip = nullptr;
    const int32 entry = FindFromStorage(name, &zip);
    if (entry == -1)
        return nullptr;
    return OpenEntryWithRetry(zip, entry, access);
}

// 0x326C78. ".apk" anywhere in the name selects APKFile
// (strstr, TERAMATI). APK allocation is memset first (TERAMATI);
// ZIP allocation only gets ctor fields.
ZIPFile* ZIP_FileCreate(const char* name) {
    const bool isApk = std::strstr(name, ".apk") != nullptr;
    void* mem = operator new(0x128);
    ZIPFile* zip;
    if (isApk) {
        std::memset(mem, 0, 0x128);
        zip = new (mem) APKFile();
    } else {
        zip = new (mem) ZIPFile();
    }
    if (!zip->Initialize(name)) {
        zip->ZIPFile::~ZIPFile();
        operator delete(zip);
        return nullptr;
    }
    return zip;
}

// 0x326DEC. Returns false (without adding) on duplicate filename
// (strcasecmp); the caller owns deletion in that case.
bool ZIP_AddStorage(ZIPFile* zip) {
    LockStorageMutex();
    for (uint32 i = 0; i < ZIPFile::storageFiles.numEntries; ++i) {
        if (strcasecmp(ZIPFile::storageFiles.dataPtr[i]->filename,
                       zip->filename) == 0) {
            UnlockStorage();
            return false;
        }
    }
    ZIPFile::storageFiles.Add(zip);
    UnlockStorage();
    return true;
}

// 0x326F38. Returns true on create failure AND on duplicate
// (deleting the duplicate), false when added (TERAMATI).
bool ZIP_FileSet(const char* name) {
    ZIPFile* zip = ZIP_FileCreate(name);
    if (!zip)
        return true;
    if (ZIP_AddStorage(zip))
        return false;
    zip->ZIPFile::~ZIPFile();
    operator delete(zip);
    return true;
}

// 0x326D74.
void LockStorage() { LockStorageMutex(); }

// 0x326DDC. No null check (quirk: crashes if never locked).
void UnlockStorage() {
    pthread_mutex_unlock(
        &static_cast<StorageMutexLayout*>(storageMutex)->mutex);
}

// --- Menu / CloudWaitScreen -------------------------------------

// 0x367610. Static; data ignored. If at least 2 screens, calls
// vtable slot 5 of the second-from-top with the top screen, then
// RemoveTopScreen(false, false) unconditionally.
void CloudWaitScreen::SaveDone(void* /*data*/) {
    const uint32 count = gMobileMenu.screenStack.numEntries;
    if (count >= 2) {
        MenuScreen* below = gMobileMenu.screenStack.dataPtr[count - 2];
        MenuScreen* top = gMobileMenu.screenStack.dataPtr[count - 1];
        below->Slot5(top);
    }
    gMobileMenu.RemoveTopScreen(false, false);
}

// 0x368108.
void Menu_ShowMissionRetry() {
    if (gMobileMenu.screenStack.numEntries == 0 &&
        gMobileMenu.pendingScreen == nullptr)
        gMobileMenu.InitForRetry();
}

// 0x368130.
void Menu_ShowNag() {
    if (gMobileMenu.screenStack.numEntries == 0 &&
        gMobileMenu.pendingScreen == nullptr)
        gMobileMenu.InitForNag();
}

// --- Explicit instantiations: exactly the assignment's template
// symbols (OSArray dtors x5, OSArray<int> copy ctor,
// ButtonContainer Update x3, ButtonContainer<100> dtor).
template OSArray<LeaderboardQuerySt*>::~OSArray();
template OSArray<ZIPFile*>::~OSArray();
template OSArray<char*>::~OSArray();
template OSArray<MappingPair>::~OSArray();
template OSArray<KeyPair>::~OSArray();
template OSArray<int>::OSArray(const OSArray<int>&);
template bool ButtonContainer<3>::Update(bool);
template bool ButtonContainer<100>::Update(bool);
template bool ButtonContainer<16>::Update(bool);
template ButtonContainer<100>::~ButtonContainer();
