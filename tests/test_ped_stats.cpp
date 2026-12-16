// Host tests for CPedStats (reversed, NOT verified on
// device). Already-reversed externals (CFileMgr, CFileLoader,
// CDecisionMakerTypesFileLoader) are stubbed weak. No
// libc/std::/new/delete/vtable/typeinfo stubs.
#include "../source/game/Peds/PedStats.h"
#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Peds/DecisionMakerTypesFileLoader.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#undef NDEBUG
static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// ---- fixture state ----
static std::string openedName, openedMode;
static unsigned long long closedFile = 0;
static int closeCount = 0;
static int loadDefaultCount = 0;
static std::vector<std::string> lines;
static std::size_t linePos = 0;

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
    ++closeCount;
    return 0;
}
__attribute__((weak)) char*
CFileLoader::LoadLine(unsigned long long file) {
    CHECK(file == 77);
    if (linePos >= lines.size())
        return nullptr;
    return &lines[linePos++][0];
}
__attribute__((weak)) void
CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker() {
    ++loadDefaultCount;
}

int main() {
    // Shutdown on a null array is a no-op (delete[] guard).
    CHECK(CPedStats::ms_apPedStats == nullptr);
    CPedStats::Shutdown();
    CHECK(CPedStats::ms_apPedStats == nullptr);

    // Initialise: defaults for all 43 entries, then
    // LoadPedStats over a fake PEDSTATS.DAT (comment/empty
    // lines skipped, data lines fill entries 0 and 1 in
    // order), then LoadDefaultDecisionMaker.
    lines = {
        "# comment",
        "",
        "COP 12.5 7.5 300 -1 2 3 1.5 0.5 74565 -2",
        "MEDIC 1.25 2.5 4 5 6 7 0.25 2.0 9 10",
    };
    CPedStats::Initialise();
    CHECK(CPedStats::ms_apPedStats != nullptr);
    CHECK(openedName == "DATA\\PEDSTATS.DAT");
    CHECK(openedMode == "r");
    CHECK(closedFile == 77);
    CHECK(closeCount == 1);
    CHECK(loadDefaultCount == 1);

    const CPedStats& cop = CPedStats::ms_apPedStats[0];
    CHECK(static_cast<int32>(cop.m_ePedStatType) == 0);
    CHECK(std::strcmp(cop.m_sPedStatName, "COP") == 0);
    CHECK(cop.m_fFleeDistance == 12.5f);
    CHECK(cop.m_fMaxHeadingChange == 7.5f);
    CHECK(cop.m_nFear == 44); // 300 truncated to int8
    CHECK(cop.m_nTemper == -1);
    CHECK(cop.m_nLawfulness == 2);
    CHECK(cop.m_nSexiness == 3);
    CHECK(cop.m_fAttackMult == 1.5f);
    CHECK(cop.m_fDefendMult == 0.5f);
    CHECK(cop.m_nStatFlags == 0x2345); // 74565 truncated
    CHECK(cop.m_iDefaultDecisionMaker == -2);

    const CPedStats& medic = CPedStats::ms_apPedStats[1];
    CHECK(static_cast<int32>(medic.m_ePedStatType) == 1);
    CHECK(std::strcmp(medic.m_sPedStatName, "MEDIC") == 0);
    CHECK(medic.m_fFleeDistance == 1.25f);
    CHECK(medic.m_iDefaultDecisionMaker == 10);

    // Untouched entries keep the Initialise defaults, incl.
    // the last one (index 42, PEDSTAT_COWARD slot).
    for (int32 i : {2, 42}) {
        const CPedStats& stats = CPedStats::ms_apPedStats[i];
        CHECK(static_cast<int32>(stats.m_ePedStatType) == 0);
        CHECK(std::strcmp(stats.m_sPedStatName, "PLAYER") == 0);
        CHECK(stats.m_fFleeDistance == 20.0f);
        CHECK(stats.m_fMaxHeadingChange == 15.0f);
        CHECK(stats.m_nFear == 0x32);
        CHECK(stats.m_nTemper == 0x32);
        CHECK(stats.m_nLawfulness == 0x32);
        CHECK(stats.m_nSexiness == 0x32);
        CHECK(stats.m_fAttackMult == 1.0f);
        CHECK(stats.m_fDefendMult == 1.0f);
        CHECK(stats.m_nStatFlags == 0);
        CHECK(stats.m_iDefaultDecisionMaker == 0);
    }

    // GetPedStatInfo / GetPedStatType, incl. the last entry
    // and the unknown-name fallbacks (nullptr / 16).
    std::strcpy(CPedStats::ms_apPedStats[42].m_sPedStatName,
                "COWARD");
    char copName[] = "COP";
    char cowardName[] = "COWARD";
    char playerName[] = "PLAYER";
    char unknownName[] = "NOPE";
    CHECK(CPedStats::GetPedStatInfo(copName) ==
          &CPedStats::ms_apPedStats[0]);
    CHECK(CPedStats::GetPedStatInfo(cowardName) ==
          &CPedStats::ms_apPedStats[42]);
    // Duplicate default names resolve to the first match.
    CHECK(CPedStats::GetPedStatInfo(playerName) ==
          &CPedStats::ms_apPedStats[2]);
    CHECK(CPedStats::GetPedStatInfo(unknownName) == nullptr);
    CHECK(static_cast<int32>(CPedStats::GetPedStatType(copName)) == 0);
    CHECK(static_cast<int32>(
              CPedStats::GetPedStatType(cowardName)) == 42);
    CHECK(static_cast<int32>(
              CPedStats::GetPedStatType(unknownName)) == 16);

    // FindIndexWithPedStat: exact entries only; 0, null,
    // misaligned and one-past-the-end all return 0.
    CHECK(CPedStats::FindIndexWithPedStat(
              &CPedStats::ms_apPedStats[0]) == 0);
    CHECK(CPedStats::FindIndexWithPedStat(
              &CPedStats::ms_apPedStats[1]) == 1);
    CHECK(CPedStats::FindIndexWithPedStat(
              &CPedStats::ms_apPedStats[42]) == 42);
    CHECK(CPedStats::FindIndexWithPedStat(
              &CPedStats::ms_apPedStats[43]) == 0);
    CHECK(CPedStats::FindIndexWithPedStat(nullptr) == 0);
    CHECK(CPedStats::FindIndexWithPedStat(
              reinterpret_cast<CPedStats*>(
                  reinterpret_cast<char*>(
                      CPedStats::ms_apPedStats) + 1)) == 0);

    // LoadPedStats with an immediately-empty file still
    // closes it and touches nothing.
    lines.clear();
    linePos = 0;
    CPedStats::LoadPedStats();
    CHECK(closeCount == 2);
    CHECK(std::strcmp(CPedStats::ms_apPedStats[0].m_sPedStatName,
                      "COP") == 0);

    // Shutdown frees but does not null the pointer (quirk);
    // do not touch the array afterwards.
    CPedStats* before = CPedStats::ms_apPedStats;
    CPedStats::Shutdown();
    CHECK(CPedStats::ms_apPedStats == before);

    if (failures == 0)
        std::printf("test_ped_stats: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
