#pragma once

// L43_os_base -- OSWrapper base: LIBInput.cpp + LIBZipFile.cpp +
// LIBArray.h remainder (47 ledger symbols). Reimplemented from
// arm64 disassembly/DWARF/relocations of libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (dedupe outside this chunk):
// - OSArray<T> also defined in game/Audio/OALSource.h (and minimal
//   copies in HUD headers); do not include together. Only the
//   OSArray instantiations in this chunk's assignment are explicitly
//   instantiated in the .cpp (5 dtors + OSArray<int> copy ctor).
// - ZIPFile/APKFile/ButtonContainer/MobileMenu minimal layouts here
//   conflict with game stand-ins (AEMP3BankLoader.h ZIPFile,
//   HUD/MobileMenu.h MobileMenu/OSArray, HID.h MappingPair/OSArray,
//   HIDKeyboard.h KeyPair). Layouts below are DWARF-true.
// - Globals keys/gamepads are defined as zeroed raw storage
//   in the .cpp (asm-labelled); pointers is extern from L42
//   (batch33 dedupe): their original constructors/global
//   init are outside this chunk (BELUM TERBUKTI default delay/state),
//   so no ButtonContainer ctor/dtor symbols beyond the assignment
//   are emitted. base_time/windowSize/gMobileMenu/streams/
//   CHID::m_MappingPairs/CHIDKeyboard::m_KeyPairs are external.

#include "../../core/Types.h"

#include <cstdlib>
#include <cstring>

// OSArray<T> (LIBArray.h:19, size 0x10, TERAMATI).
template <typename T>
struct OSArray {
    uint32 numAlloced; // 0x00
    uint32 numEntries; // 0x04
    T* dataPtr;        // 0x08

    OSArray() : numAlloced(0), numEntries(0), dataPtr(nullptr) {}

    // Copy ctor (TERAMATI for <int> 0x360E24): zero, ReserveExact
    // (alloc = other.numEntries), then Add each element (growth
    // check per Add, never triggers for an exact reserve).
    OSArray(const OSArray& other)
        : numAlloced(0), numEntries(0), dataPtr(nullptr) {
        if (other.numEntries != 0) {
            dataPtr = static_cast<T*>(
                std::malloc(other.numEntries * sizeof(T)));
            numAlloced = other.numEntries;
            for (uint32 i = 0; i < other.numEntries; ++i)
                Add(other.dataPtr[i]);
        }
    }

    // ~OSArray (TERAMATI, e.g. 0x33682C): storage only, elements
    // are NOT destroyed/released (quirk).
    ~OSArray() {
        numEntries = 0;
        if (dataPtr)
            std::free(dataPtr);
        dataPtr = nullptr;
        numAlloced = 0;
    }

    // Inlined growth (TERAMATI everywhere): newCap =
    // 4 * needed / 3 + 3, malloc + memcpy + free (not realloc).
    void CheckSize(uint32 needed) {
        if (numAlloced < needed) {
            const uint32 newCap = 4 * needed / 3 + 3;
            T* newData = static_cast<T*>(
                std::malloc(newCap * sizeof(T)));
            if (dataPtr) {
                std::memcpy(newData, dataPtr,
                            numEntries * sizeof(T));
                std::free(dataPtr);
            }
            numAlloced = newCap;
            dataPtr = newData;
        }
    }

    void Add(const T& item) {
        CheckSize(numEntries + 1);
        dataPtr[numEntries++] = item;
    }

    // Reserve as inlined in ZIPFile::Initialize pooled path
    // (TERAMATI): exact alloc = count if alloc < count (NOT
    // numEntries + count), copying current entries.
    void ReserveExact(uint32 count) {
        if (numAlloced < count) {
            T* newData = static_cast<T*>(
                std::malloc(count * sizeof(T)));
            if (dataPtr) {
                std::memcpy(newData, dataPtr,
                            numEntries * sizeof(T));
                std::free(dataPtr);
            }
            numAlloced = count;
            dataPtr = newData;
        }
    }

    // Shrink as inlined at end of ZIP parse (TERAMATI): exact
    // realloc to numEntries when alloc != numEntries.
    void Shrink() {
        if (numAlloced != numEntries) {
            T* newData = static_cast<T*>(
                std::malloc(numEntries * sizeof(T)));
            if (dataPtr) {
                std::memcpy(newData, dataPtr,
                            numEntries * sizeof(T));
                std::free(dataPtr);
            }
            numAlloced = numEntries;
            dataPtr = newData;
        }
    }
};
VALIDATE_SIZE(OSArray<void*>, 0x10);
VALIDATE_OFFSET(OSArray<void*>, numAlloced, 0x0);
VALIDATE_OFFSET(OSArray<void*>, numEntries, 0x4);
VALIDATE_OFFSET(OSArray<void*>, dataPtr, 0x8);

// --- OSWrapper enums (values TERAMATI via game/Core/Osw.h DWARF) ---
enum OSEventType : int32 {
    OSET_RequestExit = 0,
    OSET_KeyboardDown = 1,
    OSET_KeyboardUp = 2,
    OSET_PointerMove = 3,
    OSET_PointerButton = 4,
    OSET_GamepadConnection = 5,
    OSET_GamepadButtonDown = 6,
    OSET_GamepadButtonUp = 7,
    OSET_Pause = 8,
    OSET_Resume = 9,
    OSET_PointerWheel = 23,
};
enum OSKeyboardKey : int32 {};   // enumerators outside chunk
enum OSFileAccessType : int32 {}; // enumerators outside chunk
enum OSFileDataArea : int32 {};
enum OSPointerState : int32 {
    OSPS_Up = 0,       // INFERENSI names; values TERAMATI
    OSPS_Released = 1, // aged 0 -> 1 in Update
    OSPS_Down = 2,     // just pressed
    OSPS_Held = 3,     // aged 2 -> 3 in Update
};
using OSFile = void*; // DWARF typedef (INFERENSI pointer)

// External OS layer (not in this chunk).
int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name, OSFileAccessType access);
int32 OS_FileClose(void* handle);
int32 OS_FileRead(void* handle, void* buffer, int32 size);
int32 OS_FileSize(void* handle);
int32 OS_FileSetPosition(void* handle, int32 pos);
void OS_ApplicationEvent(OSEventType type, void* param);

// ButtonStateChange (LIBInput.cpp:24, size 0x20, TERAMATI).
struct ButtonStateChange {
    int32 buttonIndex;    // 0x00
    OSPointerState state; // 0x04
    int32 x;              // 0x08
    int32 y;              // 0x0C
    double timeStamp;     // 0x10
    float force;          // 0x18
    // 0x1C padding
};
VALIDATE_SIZE(ButtonStateChange, 0x20);
VALIDATE_OFFSET(ButtonStateChange, timeStamp, 0x10);
VALIDATE_OFFSET(ButtonStateChange, force, 0x18);

// ButtonContainer<N> (LIBInput.cpp:41, TERAMATI for N=3;
// N=16 size 0x188, N=100 size 0x868 from strides/disassembly).
template <int N>
struct ButtonContainer {
    OSPointerState curState[N];              // 0x00
    int32 curX;                              // N*4
    int32 curY;
    float curForce;
    int32 systemX;
    int32 systemY;
    float systemForce;
    // padding to 8 for pendingChanges (N=3: 0x24)
    OSArray<ButtonStateChange> pendingChanges;
    float doubleClickDelay;
    bool doubleClicked[N];
    // padding to 8 for lastUp
    double lastUp[N];
    int32 lastUpX[N];
    int32 lastUpY[N];
    float AccumulatedWheelDelta;
    float WheelDelta;

    ~ButtonContainer();       // only <100> in assignment (0x336894)
    bool Update(bool clear);  // <3>/<100>/<16> in assignment
};
VALIDATE_SIZE(ButtonContainer<3>, 0x78);
VALIDATE_SIZE(ButtonContainer<16>, 0x188);
VALIDATE_SIZE(ButtonContainer<100>, 0x868);
VALIDATE_OFFSET(ButtonContainer<3>, curX, 0x0C);
VALIDATE_OFFSET(ButtonContainer<3>, systemX, 0x18);
VALIDATE_OFFSET(ButtonContainer<3>, pendingChanges, 0x28);
VALIDATE_OFFSET(ButtonContainer<3>, doubleClickDelay, 0x38);
VALIDATE_OFFSET(ButtonContainer<3>, doubleClicked, 0x3C);
VALIDATE_OFFSET(ButtonContainer<3>, lastUp, 0x40);
VALIDATE_OFFSET(ButtonContainer<3>, lastUpX, 0x58);
VALIDATE_OFFSET(ButtonContainer<3>, lastUpY, 0x64);
VALIDATE_OFFSET(ButtonContainer<3>, AccumulatedWheelDelta, 0x70);
VALIDATE_OFFSET(ButtonContainer<3>, WheelDelta, 0x74);
VALIDATE_OFFSET(ButtonContainer<100>, pendingChanges, 0x1A8);
VALIDATE_OFFSET(ButtonContainer<100>, doubleClicked, 0x1BC);
VALIDATE_OFFSET(ButtonContainer<16>, pendingChanges, 0x58);
VALIDATE_OFFSET(ButtonContainer<16>, doubleClicked, 0x6C);

// LIBInput globals (addresses TERAMATI from relocations).
extern ButtonContainer<3> pointers[4];   // 0x8B5028
extern ButtonContainer<100> keys;        // 0x8B5208
extern ButtonContainer<16> gamepads[4]; // 0x8B5A70
extern double base_time;                 // 0x8B4F08, external TU
extern int32 windowSize[2];              // 0x85DC54, external TU
extern int32 testIndex;                  // 0x85DC80
extern bool resetPointer;                // 0x8B4EB9
extern bool inputUpdateFromApp;          // 0x8B6090
extern bool clearInputNextUpdate;        // 0x8B6091

void LIB_InputEvent(OSEventType type, void* param); // 0x31CF84
bool LIB_InputUpdate(int32 mode);                   // 0x31E388
bool LIB_PointerGetCoordinates(int32 pointer, int32* x, int32* y,
                               float* force);       // 0x326FEC
int32 LIB_PointerGetButton(int32 pointer, int32 button); // 0x32703C
float LIB_PointerGetWheel(int32 pointer);           // 0x32706C
void LIB_PointerSetDoubleClickDelay(float delay);   // 0x327090
bool LIB_PointerDoubleClicked(int32 pointer, int32 button); // 0x3270AC
bool LIB_KeyboardIsDown(OSKeyboardKey key);         // 0x3270E8
OSPointerState LIB_KeyboardState(OSKeyboardKey key); // 0x327104
bool LIB_KeyboardPressed(OSKeyboardKey key);        // 0x327114
void LIB_KeyboardUpdateKey(OSKeyboardKey key);      // 0x32712C
bool LIB_KeyboardComboPressed(OSKeyboardKey key1,
                              OSKeyboardKey key2);  // 0x327164
bool LIB_KeyboardDoubleTapped(OSKeyboardKey key);   // 0x3271B8
OSPointerState LIB_GamepadState(int32 pad, int32 button); // 0x3271CC
void LIB_ClearInputNextUpdate();                    // 0x3271E4

// ZIPFile (LIBZipFile.h:10, size 0x128, TERAMATI).
class ZIPFile {
public:
    struct ZipEntry { // 0x10
        uint32 offset;  // 0x00
        uint32 length;  // 0x04
        char* filename; // 0x08
    };

    static OSArray<ZIPFile*> storageFiles; // 0x8B5010

    ZIPFile() : pooledName(nullptr) { filename[0] = '\0'; }
    ~ZIPFile(); // 0x3261B8 (D1/D2, non-virtual: vtable has 1 slot)

    bool Initialize(const char* name);          // 0x32624C
    virtual int32 Find(const char* name);       // 0x326A30, slot 0
    OSFile Open(int32 entry, OSFileAccessType access,
                uint32* length);                // 0x326B64
    void ReadExisting(OSFile file, int32 entry, void* data,
                      uint32 size);             // 0x326C1C
    void SortEntries();                         // 0x326124
    static int32 EntryCompare(const void* a, const void* b); // 0x326118
    static int32 FindFromStorage(const char* name,
                                 ZIPFile** out); // 0x31FFAC
    static OSFile OpenFromStorage(const char* name,
                                  OSFileAccessType access); // 0x31BE44

    OSArray<ZipEntry> entries; // 0x08
    char filename[260];        // 0x18
    char* pooledName;          // 0x120
};
VALIDATE_SIZE(ZIPFile, 0x128);
VALIDATE_SIZE(ZIPFile::ZipEntry, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ZIPFile, entries, 0x08);
VALIDATE_OFFSET(ZIPFile, filename, 0x18);
VALIDATE_OFFSET(ZIPFile, pooledName, 0x120);
#pragma GCC diagnostic pop

// APKFile (LIBZipFile.cpp:32, size 0x128, TERAMATI).
class APKFile : public ZIPFile {
public:
    int32 Find(const char* name) override; // 0x3371E8
};
VALIDATE_SIZE(APKFile, 0x128);

extern void* storageMutex; // 0x8B5020, OSMutex (pointer, INFERENSI)

ZIPFile* ZIP_FileCreate(const char* name); // 0x326C78
bool ZIP_FileSet(const char* name);        // 0x326F38
bool ZIP_AddStorage(ZIPFile* zip);         // 0x326DEC
void LockStorage();                        // 0x326D74
void UnlockStorage();                      // 0x326DDC

// Types only needed for the OSArray dtor instantiations /
// global-init symbols in this chunk (layouts DWARF TERAMATI).
struct LeaderboardQuerySt { // LIBGameService.h:148, size 0x18
    int32 queryId;          // 0x00
    int32 count;            // 0x04
    float* scores;          // 0x08
    const char** names;     // 0x10
};
VALIDATE_SIZE(LeaderboardQuerySt, 0x18);
struct MappingPair {   // HID.h:175, size 0x84
    int32 m_Mapping;   // 0x00 HIDMapping
    char m_szMapping[128]; // 0x04
};
VALIDATE_SIZE(MappingPair, 0x84);
struct KeyPair {       // HIDKeyboard.h:73, size 0x0C
    OSKeyboardKey m_key; // 0x00
    char m_szTag[8];     // 0x04
};
VALIDATE_SIZE(KeyPair, 0x0C);
struct _rpGeometryStreamBuilder; // incomplete, native.cpp

extern OSArray<_rpGeometryStreamBuilder> streams; // 0x89B288
extern OSArray<MappingPair> CHID_m_MappingPairs
    asm("_ZN4CHID14m_MappingPairsE");             // 0x8BE718
extern OSArray<KeyPair> CHIDKeyboard_m_KeyPairs
    asm("_ZN12CHIDKeyboard10m_KeyPairsE");        // 0x8BE730

// MobileMenu minimal (MobileMenu.h:115, size 0xD0; only fields/
// methods touched by CloudWaitScreen::SaveDone/Menu_Show* here).
struct MenuScreen {
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    // vtable slot 5 (TERAMATI call in SaveDone); real name/signature
    // BELUM TERBUKTI, INFERENSI takes the top screen.
    virtual void Slot5(MenuScreen* top);
    char pad_[0x10];
};
class MobileMenu {
public:
    char pad0_[0x20];
    OSArray<MenuScreen*> screenStack; // 0x20
    MenuScreen* pendingScreen;        // 0x30
    char pad1_[0xD0 - 0x38];
    void RemoveTopScreen(bool popAll, bool keepPending);
    void InitForRetry();
    void InitForNag();
};
VALIDATE_SIZE(MobileMenu, 0xD0);
VALIDATE_OFFSET(MobileMenu, screenStack, 0x20);
VALIDATE_OFFSET(MobileMenu, pendingScreen, 0x30);
extern MobileMenu gMobileMenu; // 0x8BE780

class CloudWaitScreen {
public:
    static void SaveDone(void* data); // 0x367610 (static, TERAMATI)
};
void Menu_ShowMissionRetry(); // 0x368108
void Menu_ShowNag();          // 0x368130
