// Host tests for CPedType (reversed, NOT verified on device).
// Already-reversed externals (CFileMgr, CFileLoader,
// CGenericGameStorage) are stubbed weak; the not-yet-reversed
// CAcquaintance::GetAcquaintances/SetAcquaintances (which have
// weak inert stubs in collision_stubs.cpp) are stubbed strong,
// only in this test. No libc/std::/new/delete/vtable/typeinfo
// stubs.
#include "../source/game/Peds/PedType.h"
#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/GenericGameStorage.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// ---- fixture state ----
static std::string openedName, openedMode;
static unsigned long long closedFile = 0;
static std::vector<std::string> lines;
static std::size_t linePos = 0;
static std::vector<std::vector<uint8>> savedChunks;
static std::vector<uint8> loadSource;
static std::size_t loadPos = 0;

// ---- strong stubs: not yet reversed ----
uint32 CAcquaintance::GetAcquaintances(int32 slot) const {
    return m_nAcquaintances[slot];
}
void CAcquaintance::SetAcquaintances(int32 slot, uint32 value) {
    m_nAcquaintances[slot] = value;
}

// ---- weak stubs: already reversed ----
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    openedName = name;
    openedMode = mode;
    return 77;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    closedFile = file;
    return 0;
}
__attribute__((weak)) char*
CFileLoader::LoadLine(unsigned long long file) {
    CHECK(file == 77);
    if (linePos >= lines.size())
        return nullptr;
    return &lines[linePos++][0];
}
__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    savedChunks.emplace_back(p, p + size);
    return true;
}
__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, loadSource.data() + loadPos,
                static_cast<std::size_t>(size));
    loadPos += static_cast<std::size_t>(size);
    return true;
}

static uint32 chunkValue(std::size_t i) {
    uint32 v;
    std::memcpy(&v, savedChunks[i].data(), 4);
    return v;
}

int main() {
    // FindPedType / aPedTypeNames (FIREMAN, not FIRE).
    CHECK(std::strcmp(aPedTypeNames[PEDTYPE_FIRE], "FIREMAN") == 0);
    for (int32 i = 0; i < PEDTYPE_LAST_PEDTYPE; ++i)
        CHECK(CPedType::FindPedType(aPedTypeNames[i]) == i);
    char unknown[] = "NOPE";
    char fire[] = "FIRE";
    CHECK(CPedType::FindPedType(unknown) == PEDTYPE_LAST_PEDTYPE);
    CHECK(CPedType::FindPedType(fire) == PEDTYPE_LAST_PEDTYPE);

    // GetPedFlag, incl. the negative-type shift quirk.
    CHECK(CPedType::GetPedFlag(0) == 1u);
    CHECK(CPedType::GetPedFlag(31) == 0x80000000u);
    CHECK(CPedType::GetPedFlag(32) == 0);
    CHECK(CPedType::GetPedFlag(100) == 0);
    CHECK(CPedType::GetPedFlag(-1) == 0x80000000u);
    CHECK(CPedType::GetPedFlag(-32) == 1u);

    // PoliceDontCareAboutCrimesAgainstPedType: 7..17 and 20.
    CHECK(!CPedType::PoliceDontCareAboutCrimesAgainstPedType(6));
    CHECK(CPedType::PoliceDontCareAboutCrimesAgainstPedType(7));
    CHECK(CPedType::PoliceDontCareAboutCrimesAgainstPedType(17));
    CHECK(!CPedType::PoliceDontCareAboutCrimesAgainstPedType(18));
    CHECK(CPedType::PoliceDontCareAboutCrimesAgainstPedType(20));
    CHECK(!CPedType::PoliceDontCareAboutCrimesAgainstPedType(21));
    CHECK(!CPedType::PoliceDontCareAboutCrimesAgainstPedType(-7));

    // Initialise + LoadPedData over a fake PED.DAT. The
    // acquaintance-before-type OOB write quirk is deliberately
    // not exercised here.
    lines = {
        "# comment",
        "",
        "CIVMALE",
        "Respect COP, GANG1",
        "Like CIVFEMALE\tPLAYER1",
        "Dislike CRIMINAL",
        "Hate GANG2,NOPE,MISSION8",
        "COP",
        "Hate CRIMINAL DEALER",
        "Respect",
    };
    CPedType::Initialise();
    CHECK(openedName == "DATA\\PED.DAT");
    CHECK(openedMode == "r");
    CHECK(closedFile == 77);
    CHECK(CPedType::ms_apPedTypes != nullptr);
    // Untouched types/slots stay zero (slot 2 included).
    for (int32 slot = 0; slot < 5; ++slot)
        CHECK(CPedType::GetPedTypeAcquaintances(slot, PEDTYPE_BUM) == 0);
    CHECK(CPedType::GetPedTypeAcquaintances(2, PEDTYPE_CIVMALE) == 0);
    CHECK(CPedType::GetPedTypeAcquaintances(0, PEDTYPE_CIVMALE) ==
          (CPedType::GetPedFlag(PEDTYPE_COP) |
           CPedType::GetPedFlag(PEDTYPE_GANG1)));
    CHECK(CPedType::GetPedTypeAcquaintances(1, PEDTYPE_CIVMALE) ==
          (CPedType::GetPedFlag(PEDTYPE_CIVFEMALE) |
           CPedType::GetPedFlag(PEDTYPE_PLAYER1)));
    CHECK(CPedType::GetPedTypeAcquaintances(3, PEDTYPE_CIVMALE) ==
          CPedType::GetPedFlag(PEDTYPE_CRIMINAL));
    // Unknown token contributes flag 0.
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_CIVMALE) ==
          (CPedType::GetPedFlag(PEDTYPE_GANG2) |
           CPedType::GetPedFlag(PEDTYPE_MISSION8)));
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_COP) ==
          (CPedType::GetPedFlag(PEDTYPE_CRIMINAL) |
           CPedType::GetPedFlag(PEDTYPE_DEALER)));
    // Bare "Respect" stores 0.
    CHECK(CPedType::GetPedTypeAcquaintances(0, PEDTYPE_COP) == 0);
    CHECK(&CPedType::GetPedTypeAcquaintances(PEDTYPE_COP) ==
          &CPedType::ms_apPedTypes[PEDTYPE_COP].m_acquaintances);

    // Set/Clear acquaintance semantics on a clean type.
    CPedType::SetPedTypeAsAcquaintance(4, PEDTYPE_BUM, 0x5);
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_BUM) == 0x5);
    // Partial overlap: whole call is a no-op (quirk).
    CPedType::SetPedTypeAsAcquaintance(4, PEDTYPE_BUM, 0x3);
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_BUM) == 0x5);
    // Moving bits to another slot clears them elsewhere.
    CPedType::SetPedTypeAsAcquaintance(0, PEDTYPE_BUM, 0x1);
    CHECK(CPedType::GetPedTypeAcquaintances(0, PEDTYPE_BUM) == 0x1);
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_BUM) == 0x4);
    CPedType::ClearPedTypeAsAcquaintance(4, PEDTYPE_BUM, 0x4);
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_BUM) == 0);
    CPedType::ClearPedTypeAsAcquaintance(4, PEDTYPE_BUM, 0x4);
    CHECK(CPedType::GetPedTypeAcquaintances(4, PEDTYPE_BUM) == 0);
    CPedType::ClearPedTypeAcquaintances(0, PEDTYPE_BUM);
    CHECK(CPedType::GetPedTypeAcquaintances(0, PEDTYPE_BUM) == 0);

    // Save: 32 types x 5 slots, type-major, 4 bytes each.
    CHECK(CPedType::Save());
    CHECK(savedChunks.size() == 160);
    for (const auto& c : savedChunks)
        CHECK(c.size() == 4);
    CHECK(chunkValue(PEDTYPE_CIVMALE * 5 + 4) ==
          CPedType::GetPedTypeAcquaintances(4, PEDTYPE_CIVMALE));
    CHECK(chunkValue(PEDTYPE_COP * 5 + 4) ==
          CPedType::GetPedTypeAcquaintances(4, PEDTYPE_COP));

    // Load: distinct pattern, same order.
    loadSource.clear();
    for (int32 type = 0; type < PEDTYPE_LAST_PEDTYPE; ++type)
        for (int32 slot = 0; slot < 5; ++slot) {
            uint32 v = static_cast<uint32>(type * 10 + slot);
            const uint8* p = reinterpret_cast<const uint8*>(&v);
            loadSource.insert(loadSource.end(), p, p + 4);
        }
    CHECK(CPedType::Load());
    CHECK(loadPos == loadSource.size());
    for (int32 type = 0; type < PEDTYPE_LAST_PEDTYPE; ++type)
        for (int32 slot = 0; slot < 5; ++slot)
            CHECK(CPedType::GetPedTypeAcquaintances(slot, type) ==
                  static_cast<uint32>(type * 10 + slot));

    // Shutdown frees but does not null the pointer (quirk);
    // do not call it again.
    CPedType* before = CPedType::ms_apPedTypes;
    CPedType::Shutdown();
    CHECK(CPedType::ms_apPedTypes == before);
    CPedType::ms_apPedTypes = nullptr;

    if (failures == 0)
        std::printf("test_ped_type: all checks passed\n");
    return failures ? 1 : 0;
}
