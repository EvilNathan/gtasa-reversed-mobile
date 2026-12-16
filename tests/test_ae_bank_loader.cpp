// Host tests for CAEBankLoader. No device, no game
// process. Stubs for already-reversed symbols (CFileMgr)
// are weak and come first; the stub for the
// not-yet-reversed external (OS_FileRead) is strong. No
// libc/std:: new/delete/vtable/typeinfo symbols are
// stubbed.
#include <cstdio>
#include <cstring>
#include <exception>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Audio/AEBankLoader.h"
#include "../source/game/Core/FileMgr.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct FakeFile {
    std::vector<uint8> data;
    int32 sizeOverride = -1; // GetTotalSize result if >= 0
    std::size_t pos = 0;
};

struct Stub {
    std::map<std::string, FakeFile> files;
    std::vector<std::string> events; // open:/close:/read:
    std::string lastOpenMode;
    int32 lastReadSize = -1;
    // OS_FileRead behaviour: -1 = honest copy+return,
    // otherwise copy at most copyCap bytes and return
    // forcedReturn.
    int32 forcedReturn = -1;
    std::size_t copyCap = ~std::size_t(0);
};
static Stub g;

static void ResetStub() {
    g = Stub{};
}

// --- weak stubs: already reversed (CFileMgr) ---
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g.events.push_back(std::string("open:") + name);
    g.lastOpenMode = mode;
    auto it = g.files.find(name);
    if (it == g.files.end())
        return 0;
    it->second.pos = 0;
    return reinterpret_cast<unsigned long long>(&it->second);
}
__attribute__((weak)) int32
CFileMgr::GetTotalSize(unsigned long long file) {
    FakeFile* f = reinterpret_cast<FakeFile*>(file);
    if (f->sizeOverride >= 0)
        return f->sizeOverride;
    return static_cast<int32>(f->data.size());
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long) {
    g.events.push_back("close");
    return 0;
}

// --- strong stub: not yet reversed ---
int32 OS_FileRead(void* file, void* buffer, int32 size) {
    g.events.push_back("read");
    g.lastReadSize = size;
    FakeFile* f = reinterpret_cast<FakeFile*>(file);
    std::size_t avail =
        f->pos < f->data.size() ? f->data.size() - f->pos : 0;
    std::size_t n = size > 0 ? static_cast<std::size_t>(size) : 0;
    if (n > avail)
        n = avail;
    if (n > g.copyCap)
        n = g.copyCap;
    if (n)
        std::memcpy(buffer, f->data.data() + f->pos, n);
    f->pos += n;
    if (g.forcedReturn >= 0)
        return g.forcedReturn;
    return static_cast<int32>(n);
}

namespace {

std::vector<uint8> MakeBankSlotDat(int16 count, int records,
                                   uint8 fill) {
    std::vector<uint8> data(2 + records * sizeof(tBankSlot),
                            fill);
    std::memcpy(data.data(), &count, 2);
    return data;
}

int CountEvents(const char* prefix) {
    int n = 0;
    for (const auto& e : g.events)
        if (e.rfind(prefix, 0) == 0)
            ++n;
    return n;
}

void InstallGoodFiles() {
    g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data =
        MakeBankSlotDat(2, 2, 0x11);
    g.files["AUDIO\\CONFIG\\BANKLKUP.DAT"].data.assign(
        3 * sizeof(tBankLookup), 0x22);
    g.files["AUDIO\\CONFIG\\PAKFILES.DAT"].data.assign(
        2 * sizeof(tSfxPackFile), 0x33);
}

} // namespace

int main() {
    // Ctor: only m_bInitialised is cleared (quirk); the
    // rest of the object is left untouched.
    {
        alignas(CAEBankLoader) uint8 raw[sizeof(CAEBankLoader)];
        std::memset(raw, 0xA5, sizeof(raw));
        CAEBankLoader* loader = new (raw) CAEBankLoader;
        CHECK(loader->m_bInitialised == 0);
        CHECK(raw[0] == 0xA5 && raw[0x18] == 0xA5 &&
              raw[0x1E] == 0xA5);
        loader->m_bInitialised = 0; // dtor frees nothing
        loader->~CAEBankLoader();
    }

    // Dtor, not initialised: frees nothing.
    {
        CAEBankLoader loader;
        loader.m_pBankSlotData = new tBankSlot[1]();
        loader.m_pBankLookupData = new tBankLookup[1]();
        loader.m_pSfxPakLookupData = new tSfxPackFile[1]();
        loader.m_pBankSlotData[0].Bank = 7;
        // ~CAEBankLoader at scope end must not free these;
        // verified by the manual delete[] below (a double
        // free would abort / trip ASAN).
        struct Guard {
            CAEBankLoader& l;
            ~Guard() {
                CHECK(l.m_pBankSlotData[0].Bank == 7);
                delete[] l.m_pBankSlotData;
                delete[] l.m_pBankLookupData;
                delete[] l.m_pSfxPakLookupData;
            }
        } guard{loader};
    }

    // Dtor, initialised: frees slot+lookup, leaks sfx
    // (quirk). Sfx contents must survive the dtor.
    {
        CAEBankLoader* loader = new CAEBankLoader;
        loader->m_pBankSlotData = new tBankSlot[1]();
        loader->m_pBankLookupData = new tBankLookup[1]();
        loader->m_pSfxPakLookupData = new tSfxPackFile[1]();
        std::strcpy(loader->m_pSfxPakLookupData[0].BaseFilename,
                    "SFX01");
        loader->m_bInitialised = 1;
        tSfxPackFile* sfx = loader->m_pSfxPakLookupData;
        delete loader; // frees slot+lookup only
        CHECK(std::strcmp(sfx[0].BaseFilename, "SFX01") == 0);
        delete[] sfx;
    }

    // Initialise: full success, data and counts land,
    // GetBankLookup bounds.
    {
        ResetStub();
        InstallGoodFiles();
        CAEBankLoader loader;
        CHECK(loader.GetBankLookup(0) == nullptr);
        CHECK(loader.Initialise() == 1);
        CHECK(loader.m_bInitialised == 1);
        CHECK(g.lastOpenMode == "rb");
        CHECK(loader.m_nBankSlotCount == 2);
        CHECK(loader.m_nBankCount == 3);
        CHECK(loader.m_nSfxPakCount == 2);
        CHECK(loader.m_pBankSlotData[1].Sounds[399].BankOffset ==
              0x11111111);
        CHECK(loader.GetBankLookup(0) ==
              &loader.m_pBankLookupData[0]);
        CHECK(loader.GetBankLookup(2)->PackFile == 0x22);
        CHECK(loader.GetBankLookup(3) == nullptr);
        CHECK(loader.GetBankLookup(0xFFFF) == nullptr);
        delete[] loader.m_pSfxPakLookupData; // dtor leaks it
        loader.m_pSfxPakLookupData = nullptr;
    }

    // Initialise short-circuits: missing BANKSLOT.DAT
    // means the other files are never opened.
    {
        ResetStub();
        InstallGoodFiles();
        g.files.erase("AUDIO\\CONFIG\\BANKSLOT.DAT");
        CAEBankLoader loader;
        loader.m_pBankSlotData = nullptr;
        loader.m_pBankLookupData = nullptr;
        CHECK(loader.Initialise() == 0);
        CHECK(loader.m_bInitialised == 0);
        CHECK(CountEvents("open:") == 1);
    }

    // Initialise short-circuits at BANKLKUP and leaves a
    // previously set m_bInitialised standing (quirk).
    {
        ResetStub();
        InstallGoodFiles();
        g.files["AUDIO\\CONFIG\\BANKLKUP.DAT"].data.assign(13, 0);
        CAEBankLoader loader;
        loader.m_bInitialised = 1; // pre-set
        loader.m_pBankLookupData = nullptr;
        CHECK(loader.Initialise() == 0);
        CHECK(loader.m_bInitialised == 1);
        CHECK(CountEvents("open:") == 2); // PAKFILES untouched
        CHECK(loader.m_pBankLookupData == nullptr);
        CHECK(loader.m_nBankCount == 1); // stays set (quirk)
        // dtor frees the slot array, lookup is nullptr.
    }

    // LoadBankSlotFile: size <= 2 rejected, file closed.
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data = {1, 0};
        CAEBankLoader loader;
        CHECK(loader.LoadBankSlotFile() == 0);
        CHECK(CountEvents("close") == 1);
        CHECK(CountEvents("read") == 0);
    }

    // LoadBankSlotFile: non-multiple size fails after the
    // read, array freed and nulled.
    {
        ResetStub();
        auto data = MakeBankSlotDat(1, 1, 0x44);
        data.push_back(0x55); // one trailing byte
        g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data = data;
        CAEBankLoader loader;
        CHECK(loader.LoadBankSlotFile() == 0);
        CHECK(loader.m_pBankSlotData == nullptr);
        CHECK(loader.m_nBankSlotCount == 1);
        CHECK(g.lastReadSize ==
              static_cast<int32>(sizeof(tBankSlot)));
    }

    // LoadBankSlotFile: read returning 0 fails even when
    // the size divides evenly.
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data =
            MakeBankSlotDat(1, 1, 0x44);
        g.forcedReturn = 0;
        CAEBankLoader loader;
        CHECK(loader.LoadBankSlotFile() == 0);
        CHECK(loader.m_pBankSlotData == nullptr);
    }

    // LoadBankSlotFile: short nonzero read still succeeds
    // (quirk: only zero is tested).
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data =
            MakeBankSlotDat(1, 1, 0x44);
        g.forcedReturn = 1;
        g.copyCap = 1;
        CAEBankLoader loader;
        CHECK(loader.LoadBankSlotFile() == 1);
        CHECK(loader.m_pBankSlotData != nullptr);
        delete[] loader.m_pBankSlotData;
    }

    // LoadBankSlotFile: byte count comes from the file
    // size, not the header count (quirk). Header says 1
    // slot, file holds 2 records: 2 records are requested
    // (copy capped here so the test does not overflow the
    // 1-slot allocation the way the original would).
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\BANKSLOT.DAT"].data =
            MakeBankSlotDat(1, 2, 0x44);
        g.forcedReturn = 2 * static_cast<int32>(sizeof(tBankSlot));
        g.copyCap = sizeof(tBankSlot);
        CAEBankLoader loader;
        CHECK(loader.LoadBankSlotFile() == 1);
        CHECK(g.lastReadSize ==
              2 * static_cast<int32>(sizeof(tBankSlot)));
        delete[] loader.m_pBankSlotData;
    }

    // LoadBankLookupFile: empty file rejected, closed.
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\BANKLKUP.DAT"].data = {};
        CAEBankLoader loader;
        CHECK(loader.LoadBankLookupFile() == 0);
        CHECK(CountEvents("close") == 1);
        CHECK(CountEvents("read") == 0);
    }

    // LoadBankLookupFile: count truncation to int16
    // (65540 records -> count 4, short read, size check
    // fails, array freed/nulled, count stays 4).
    {
        ResetStub();
        FakeFile& f = g.files["AUDIO\\CONFIG\\BANKLKUP.DAT"];
        f.sizeOverride = 65540 * 12;
        g.forcedReturn = 48;
        CAEBankLoader loader;
        CHECK(loader.LoadBankLookupFile() == 0);
        CHECK(loader.m_nBankCount == 4);
        CHECK(g.lastReadSize == 48);
        CHECK(loader.m_pBankLookupData == nullptr);
        CHECK(CountEvents("close") == 1);
    }

    // LoadBankLookupFile: truncation going negative
    // (40000 records -> count -25536) makes operator
    // new[] throw; the file is left unclosed (quirk).
    {
        ResetStub();
        FakeFile& f = g.files["AUDIO\\CONFIG\\BANKLKUP.DAT"];
        f.sizeOverride = 40000 * 12;
        CAEBankLoader loader;
        bool threw = false;
        try {
            loader.LoadBankLookupFile();
        } catch (const std::exception&) {
            threw = true;
        }
        CHECK(threw);
        CHECK(loader.m_nBankCount == -25536);
        CHECK(CountEvents("close") == 0);
    }

    // LoadSFXPakLookupFile: success and non-multiple
    // failure (count stays set, pointer nulled).
    {
        ResetStub();
        g.files["AUDIO\\CONFIG\\PAKFILES.DAT"].data.assign(
            2 * sizeof(tSfxPackFile), 0x66);
        CAEBankLoader loader;
        CHECK(loader.LoadSFXPakLookupFile() == 1);
        CHECK(loader.m_nSfxPakCount == 2);
        CHECK(loader.m_pSfxPakLookupData[1].FileCopyLSNs[9] ==
              0x66666666);
        delete[] loader.m_pSfxPakLookupData;

        ResetStub();
        g.files["AUDIO\\CONFIG\\PAKFILES.DAT"].data.assign(
            sizeof(tSfxPackFile) + 1, 0x66);
        CAEBankLoader loader2;
        CHECK(loader2.LoadSFXPakLookupFile() == 0);
        CHECK(loader2.m_nSfxPakCount == 1);
        CHECK(loader2.m_pSfxPakLookupData == nullptr);
        CHECK(CountEvents("close") == 1);
    }

    // GetBankLookup: negative count rejects every bank
    // (signed comparison).
    {
        CAEBankLoader loader;
        loader.m_bInitialised = 1;
        loader.m_nBankCount = -1;
        loader.m_pBankSlotData = nullptr;
        loader.m_pBankLookupData = new tBankLookup[1]();
        CHECK(loader.GetBankLookup(0) == nullptr);
        // dtor frees lookup (initialised), slot is nullptr.
    }

    if (failures == 0)
        std::printf("all CAEBankLoader tests passed\n");
    return failures ? 1 : 0;
}
