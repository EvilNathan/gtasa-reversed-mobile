// Host test for L43_os_base (LIBInput/LIBZipFile/LIBArray
// remainder). Stubs only here: OS file layer (in-memory),
// OS_ApplicationEvent, base_time/windowSize, gMobileMenu +
// MobileMenu methods, MenuScreen vtable, streams/mapping/keypair
// global storage.
#include "../source/library/os_base/L43LibInputZip.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

// Triase host-suite: side-effect di dalam assert() hilang saat
// -DNDEBUG (Release) -> global tak terinisialisasi -> SEGV.
// Paksa assert selalu dievaluasi.
#undef assert
#define assert(cond)                                                     \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::fprintf(stderr, "ASSERT FAIL %s:%d: %s\n", __FILE__,    \
                         __LINE__, #cond);                               \
            std::abort();                                                \
        }                                                                \
    } while (0)

// --- Stubs -------------------------------------------------------
double base_time = 0.0;
int32 windowSize[2] = {1000, 1000};
alignas(ButtonContainer<3>) unsigned char pointers_storage
    [sizeof(ButtonContainer<3>) * 4] asm("pointers");
alignas(8) unsigned char streams_storage[16] asm("streams");
alignas(8) unsigned char mapping_pairs_storage[16]
    asm("_ZN4CHID14m_MappingPairsE");
alignas(8) unsigned char key_pairs_storage[16]
    asm("_ZN12CHIDKeyboard10m_KeyPairsE");

static int appEventCount = 0;
void OS_ApplicationEvent(OSEventType, void*) { ++appEventCount; }

namespace {
struct Handle {
    const uint8_t* data;
    std::size_t size;
    int32 pos;
    char pad[0x30 - 20];
    int32 length; // 0x30
    int32 endPos; // 0x34
};
static_assert(offsetof(Handle, length) == 0x30, "length offset");
std::map<std::string, std::vector<uint8_t>> files;
} // namespace

int32 OS_FileOpen(OSFileDataArea, void** handle, const char* name,
                  OSFileAccessType) {
    auto it = files.find(name);
    if (it == files.end())
        return 1;
    *handle = new Handle{it->second.data(), it->second.size(), 0,
                         {}, 0, 0};
    return 0;
}
int32 OS_FileClose(void* handle) {
    delete static_cast<Handle*>(handle);
    return 0;
}
int32 OS_FileRead(void* handle, void* buffer, int32 size) {
    Handle* h = static_cast<Handle*>(handle);
    if (size < 0)
        return 1;
    std::size_t avail = 0;
    if (h->pos >= 0 && static_cast<std::size_t>(h->pos) < h->size)
        avail = h->size - static_cast<std::size_t>(h->pos);
    const std::size_t n =
        avail < static_cast<std::size_t>(size)
            ? avail
            : static_cast<std::size_t>(size);
    std::memcpy(buffer, h->data + h->pos, n);
    h->pos += static_cast<int32>(n);
    return 0;
}
int32 OS_FileSize(void* handle) {
    return static_cast<int32>(static_cast<Handle*>(handle)->size);
}
int32 OS_FileSetPosition(void* handle, int32 pos) {
    static_cast<Handle*>(handle)->pos = pos;
    return 0;
}

// MobileMenu/MenuScreen stubs.
MobileMenu gMobileMenu;
static int removeTopCount = 0, retryCount = 0, nagCount = 0;
void MobileMenu::RemoveTopScreen(bool, bool) { ++removeTopCount; }
void MobileMenu::InitForRetry() { ++retryCount; }
void MobileMenu::InitForNag() { ++nagCount; }
void MenuScreen::Slot0() {}
void MenuScreen::Slot1() {}
void MenuScreen::Slot2() {}
void MenuScreen::Slot3() {}
void MenuScreen::Slot4() {}
static MenuScreen* slot5Arg = nullptr;
void MenuScreen::Slot5(MenuScreen* top) { slot5Arg = top; }

extern "C" void GlobalSubIHID() asm("_GLOBAL__sub_I_HID.cpp");
// streams OSArray dtor lives in native.cpp (outside chunk): stub.
void StreamsDtorStub(void*)
    asm("_ZN7OSArrayI24_rpGeometryStreamBuilderED2Ev");
void StreamsDtorStub(void* p) {
    std::memset(p, 0, 16);
}

// --- Helpers -----------------------------------------------------
static void Put16(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(x & 0xFF);
    v.push_back(x >> 8);
}
static void Put32(std::vector<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i)
        v.push_back((x >> (8 * i)) & 0xFF);
}
static void AddZipEntry(std::vector<uint8_t>& zip, const char* name,
                        const char* data) {
    const uint32_t len = static_cast<uint32_t>(std::strlen(data));
    Put32(zip, 0x04034B50u);
    Put16(zip, 20); Put16(zip, 0); Put16(zip, 0); // ver/flags/method
    Put16(zip, 0); Put16(zip, 0);                 // time/date
    Put32(zip, 0);                                // crc
    Put32(zip, len); Put32(zip, len);             // comp/uncomp
    Put16(zip, static_cast<uint16_t>(std::strlen(name)));
    Put16(zip, 0);                                // extra
    zip.insert(zip.end(), name, name + std::strlen(name));
    zip.insert(zip.end(), data, data + len);
}
template <int N>
static void ResetContainer(ButtonContainer<N>& c) {
    for (int i = 0; i < N; ++i) {
        c.curState[i] = OSPS_Released;
        c.doubleClicked[i] = false;
        c.lastUp[i] = 0;
        c.lastUpX[i] = 0;
        c.lastUpY[i] = 0;
    }
    c.curX = c.curY = c.systemX = c.systemY = 0;
    c.curForce = c.systemForce = 0;
    c.AccumulatedWheelDelta = c.WheelDelta = 0;
    c.pendingChanges.numEntries = 0;
}

int main() {
    // OSArray<int> copy ctor + dtors of the instantiated types.
    {
        OSArray<int> a;
        a.Add(1); a.Add(2); a.Add(3);
        OSArray<int> b(a);
        assert(b.numEntries == 3 && b.dataPtr[2] == 3);
        OSArray<char*> c;
        c.Add(const_cast<char*>("x"));
        OSArray<LeaderboardQuerySt*> d;
        OSArray<MappingPair> e;
        OSArray<KeyPair> f;
    }

    for (int i = 0; i < 4; ++i) {
        ResetContainer(pointers[i]);
        ResetContainer(gamepads[i]);
    }
    ResetContainer(keys);

    // Keyboard down/up through LIB_InputEvent + LIB_InputUpdate.
    struct KeyPayload { int32 key; } kp{5};
    LIB_InputEvent(OSET_KeyboardDown, &kp);
    assert(keys.pendingChanges.numEntries == 1);
    assert(keys.pendingChanges.dataPtr[0].state == OSPS_Down);
    LIB_InputUpdate(1);
    assert(LIB_KeyboardPressed(static_cast<OSKeyboardKey>(5)));
    assert(LIB_KeyboardIsDown(static_cast<OSKeyboardKey>(5)));
    LIB_InputUpdate(1); // aging Down -> Held
    assert(LIB_KeyboardState(static_cast<OSKeyboardKey>(5)) ==
           OSPS_Held);
    assert(!LIB_KeyboardPressed(static_cast<OSKeyboardKey>(5)));
    keys.curState[6] = OSPS_Down;
    assert(LIB_KeyboardComboPressed(static_cast<OSKeyboardKey>(5),
                                    static_cast<OSKeyboardKey>(6)));
    LIB_KeyboardUpdateKey(static_cast<OSKeyboardKey>(6));
    assert(keys.curState[6] == OSPS_Held);
    LIB_InputEvent(OSET_KeyboardUp, &kp);
    LIB_InputUpdate(1);
    assert(LIB_KeyboardState(static_cast<OSKeyboardKey>(5)) ==
           OSPS_Up);
    assert(!LIB_KeyboardDoubleTapped(static_cast<OSKeyboardKey>(5)));
    assert(appEventCount == 2);

    // Pointer move/button/wheel + double click.
    struct MovePayload {
        int32 pointer; char pad[8]; int32 x; int32 y;
        char pad2[12]; float force;
    } mp{0, {}, 10, 20, {}, 0.5f};
    LIB_InputEvent(OSET_PointerMove, &mp);
    int32 x = 0, y = 0;
    float force = 0;
    LIB_InputUpdate(1);
    assert(LIB_PointerGetCoordinates(0, &x, &y, &force));
    assert(x == 10 && y == 20 && force == 0.5f);
    assert(!LIB_PointerGetCoordinates(2, &x, &y, &force));
    assert(LIB_PointerGetButton(0, 3) == -1);
    LIB_PointerSetDoubleClickDelay(0.5f);
    assert(pointers[3].doubleClickDelay == 0.5f);
    struct ButtonPayload {
        int32 pointer; int32 button; int32 x; int32 y;
        double timeStamp; float force; OSPointerState state;
    };
    auto click = [](double t) {
        ButtonPayload down{0, 0, 10, 20, t, 1.0f, OSPS_Down};
        LIB_InputEvent(OSET_PointerButton, &down);
        LIB_InputUpdate(1);
        LIB_InputUpdate(1); // age Down -> Held
        ButtonPayload up{0, 0, 10, 20, t + 0.1, 0.0f, OSPS_Up};
        LIB_InputEvent(OSET_PointerButton, &up);
        LIB_InputUpdate(1);
    };
    click(100.0);
    assert(!LIB_PointerDoubleClicked(0, 0));
    click(100.3); // up at 100.4, lastUp 100.1, within delay+radius
    assert(LIB_PointerDoubleClicked(0, 0));
    struct WheelPayload {
        int32 pointer; char pad[12]; float delta;
    } wp{0, {}, 2.5f};
    LIB_InputEvent(OSET_PointerWheel, &wp);
    LIB_InputUpdate(1);
    assert(LIB_PointerGetWheel(0) == 2.5f);
    assert(LIB_PointerGetWheel(2) == 0.0f);

    // Too-soon pending change: down+up in one Update returns
    // false and keeps the up for the next frame.
    {
        ButtonContainer<16>& g = gamepads[0];
        ButtonStateChange down{};
        down.buttonIndex = 3; down.state = OSPS_Down;
        down.x = 7; down.y = 8;
        ButtonStateChange up = down;
        up.state = OSPS_Up;
        g.pendingChanges.Add(down);
        g.pendingChanges.Add(up);
        assert(!g.Update(false));
        assert(g.pendingChanges.numEntries == 1);
        assert(g.curX == 7 && g.curY == 8);
        assert(g.Update(false)); // aged to Held, up processed
        assert(LIB_GamepadState(0, 3) == OSPS_Up);
    }
    // Gamepad event path.
    struct PadPayload { int32 pad; char pad_[4]; int32 button; }
        pp{1, {}, 2};
    LIB_InputEvent(OSET_GamepadButtonDown, &pp);
    LIB_InputUpdate(1);
    assert(LIB_GamepadState(1, 2) == OSPS_Down);

    // Clear-input-next-update.
    LIB_ClearInputNextUpdate();
    LIB_InputUpdate(1);
    assert(!clearInputNextUpdate);
    assert(pointers[0].curState[0] == OSPS_Released);
    assert(testIndex == -1 && resetPointer);

    // ZIP local-header scan: sorted, directory skipped.
    std::vector<uint8_t> zip;
    AddZipEntry(zip, "b.txt", "BB");
    AddZipEntry(zip, "dir/", "");
    AddZipEntry(zip, "a.txt", "A");
    Put32(zip, 0x02014B50u); // central directory: ends scan
    files["test.zip"] = zip;
    ZIPFile* z = ZIP_FileCreate("test.zip");
    assert(z != nullptr);
    assert(z->entries.numEntries == 2);
    assert(std::strcmp(z->entries.dataPtr[0].filename, "a.txt") == 0);
    assert(z->Find("./A.TXT ") == 0);
    assert(z->Find("b.txt") == 1);
    assert(z->Find("nope") == -1);
    uint32 len = 0;
    OSFile h = z->Open(1, static_cast<OSFileAccessType>(0), &len);
    assert(h != nullptr && len == 2);
    char data[8] = {};
    OS_FileRead(h, data, 2);
    assert(std::memcmp(data, "BB", 2) == 0);
    OS_FileClose(h);
    std::memset(data, 0, sizeof(data));
    void* h2 = nullptr;
    assert(OS_FileOpen(static_cast<OSFileDataArea>(0), &h2,
                       "test.zip",
                       static_cast<OSFileAccessType>(0)) == 0);
    z->ReadExisting(h2, 0, data, 999); // size ignored (quirk)
    assert(data[0] == 'A');
    OS_FileClose(h2);
    assert(ZIPFile::EntryCompare(&z->entries.dataPtr[0],
                                 &z->entries.dataPtr[1]) < 0);
    z->SortEntries(); // already sorted: no-op

    // Storage: add, duplicate rejected, find/open from storage.
    assert(ZIP_AddStorage(z));
    assert(ZIP_FileSet("test.zip")); // duplicate -> true (quirk)
    ZIPFile* found = nullptr;
    assert(ZIPFile::FindFromStorage("a.txt", &found) == 0);
    assert(found == z);
    OSFile sh = ZIPFile::OpenFromStorage(
        "b.txt", static_cast<OSFileAccessType>(0));
    assert(sh != nullptr);
    OS_FileClose(sh);
    assert(ZIPFile::OpenFromStorage(
               "missing", static_cast<OSFileAccessType>(0)) ==
           nullptr);
    LockStorage();
    UnlockStorage();

    // Pooled .idx path.
    files["pool.zip"] = {'x'};
    std::vector<uint8_t> idx;
    Put32(idx, 2);
    auto idxEntry = [&idx](uint32_t off, uint32_t length,
                           const char* name) {
        Put32(idx, off);
        Put32(idx, length);
        Put16(idx, static_cast<uint16_t>(std::strlen(name)));
        idx.insert(idx.end(), name, name + std::strlen(name));
    };
    idxEntry(100, 3, "m.dat");
    idxEntry(200, 4, "n.dat");
    files["pool.zip.idx"] = idx;
    ZIPFile* pool = ZIP_FileCreate("pool.zip");
    assert(pool != nullptr && pool->pooledName != nullptr);
    assert(pool->entries.numEntries == 2);
    assert(pool->Find("n.dat") == 1);
    assert(pool->entries.dataPtr[1].offset == 200);
    pool->~ZIPFile();
    operator delete(pool);

    // APKFile: assets/ prefix and .mp3 fallback.
    std::vector<uint8_t> apk;
    AddZipEntry(apk, "assets/bar.mp3", "M");
    AddZipEntry(apk, "assets/foo", "F");
    Put32(apk, 0x02014B50u);
    files["game.apk"] = apk;
    ZIPFile* a = ZIP_FileCreate("game.apk");
    assert(a != nullptr);
    assert(a->Find("foo") == 1);
    assert(a->Find("bar") == 0);
    assert(a->Find("zzz") == -1);
    a->~ZIPFile();
    operator delete(a);

    // Create failure.
    assert(ZIP_FileCreate("absent.zip") == nullptr);
    assert(ZIP_FileSet("absent.zip")); // true on failure (quirk)

    // Menu / CloudWaitScreen.
    Menu_ShowNag();
    Menu_ShowMissionRetry();
    assert(nagCount == 1 && retryCount == 1);
    MenuScreen s1, s2;
    gMobileMenu.screenStack.Add(&s1);
    Menu_ShowNag();
    assert(nagCount == 1); // stack non-empty: no-op
    gMobileMenu.screenStack.Add(&s2);
    CloudWaitScreen::SaveDone(nullptr);
    assert(slot5Arg == &s2);
    assert(removeTopCount == 1);

    // Global init zeroes the OSArray storage.
    std::memset(mapping_pairs_storage, 0xFF, 16);
    GlobalSubIHID();
    for (int i = 0; i < 16; ++i)
        assert(mapping_pairs_storage[i] == 0);

    // ButtonContainer<100> dtor frees pending storage.
    // (No post-dtor member check: the host optimizer legally
    // elides the dtor's nulling stores to the dead object,
    // keeping only free(); ASan leak check covers the free.)
    {
        alignas(ButtonContainer<100>) static unsigned char storage
            [sizeof(ButtonContainer<100>)];
        auto* big = new (storage) ButtonContainer<100>();
        ButtonStateChange c{};
        big->pendingChanges.Add(c);
        assert(big->pendingChanges.dataPtr != nullptr);
        big->~ButtonContainer();
    }

    std::printf("test_lib_l43_os_base: OK\n");
    return 0;
}
