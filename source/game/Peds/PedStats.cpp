// CPedStats — see PedStats.h. All 6 ledger symbols from the
// arm64 disassembly of the locked build; status reversed, NOT
// verified on device. Quirks are kept and marked TERAMATI.

#include "PedStats.h"

#include "../Core/FileLoader.h"
#include "../Core/FileMgr.h"
#include "DecisionMakerTypesFileLoader.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {
// PEDSTAT_NUM (DWARF); ePedStats itself is only forward-
// declared in PedStats.h, so the count is spelled out here.
constexpr int32 kNumPedStats = 43;
} // namespace

CPedStats* CPedStats::ms_apPedStats = nullptr; // 0xC8DCE0

// 0x55D410. operator new[] of 0x8BC bytes (43 * 0x34, no
// cookie: the class is trivial), every entry defaulted as
// below, then LoadPedStats and a tail call to
// LoadDefaultDecisionMaker. Only the bytes listed are written
// (TERAMATI): the name tail past "PLAYER\0" and the 0x33
// padding keep whatever operator new[] returned.
void CPedStats::Initialise() {
    ms_apPedStats = new CPedStats[kNumPedStats];
    for (int32 i = 0; i < kNumPedStats; ++i) {
        CPedStats& stats = ms_apPedStats[i];
        stats.m_ePedStatType = static_cast<ePedStats>(0);
        std::memcpy(stats.m_sPedStatName, "PLAYER", 7);
        stats.m_fFleeDistance = 20.0f;
        stats.m_fMaxHeadingChange = 15.0f;
        // '2' = 0x32 in all four int8 slots (TERAMATI).
        stats.m_nFear = 0x32;
        stats.m_nTemper = 0x32;
        stats.m_nLawfulness = 0x32;
        stats.m_nSexiness = 0x32;
        stats.m_fAttackMult = 1.0f;
        stats.m_fDefendMult = 1.0f;
        stats.m_nStatFlags = 0;
        stats.m_iDefaultDecisionMaker = 0;
    }
    LoadPedStats();
    CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker();
}

// 0x5605F8. Parses DATA\PEDSTATS.DAT: '#' and empty lines are
// skipped, every other line fills the next entry in order
// (m_ePedStatType is the running index, not parsed). Quirks
// kept (TERAMATI): no bounds check on the entry index (a 44th
// data line writes past the array), the sscanf result is
// ignored so a short line stores uninitialised stack values,
// %s is unbounded into a 40-byte stack buffer and the strcpy
// into the 24-byte name, and CloseFile runs even when the
// first LoadLine already returned null.
void CPedStats::LoadPedStats() {
    unsigned long long file =
        CFileMgr::OpenFile("DATA\\PEDSTATS.DAT", "r");
    int32 index = 0;
    char* line = CFileLoader::LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            char name[40];
            float fleeDistance;
            float maxHeadingChange;
            int32 fear;
            int32 temper;
            int32 lawfulness;
            int32 sexiness;
            float attackMult;
            float defendMult;
            int32 statFlags;
            int32 defaultDecisionMaker;
            std::sscanf(line, "%s %f %f %d %d %d %d %f %f %d %d",
                        name, &fleeDistance, &maxHeadingChange,
                        &fear, &temper, &lawfulness, &sexiness,
                        &attackMult, &defendMult, &statFlags,
                        &defaultDecisionMaker);
            CPedStats& stats = ms_apPedStats[index];
            stats.m_ePedStatType = static_cast<ePedStats>(index);
            std::strcpy(stats.m_sPedStatName, name);
            stats.m_fFleeDistance = fleeDistance;
            stats.m_fMaxHeadingChange = maxHeadingChange;
            ++index;
            // int32 -> int8/uint16 stores truncate (TERAMATI).
            stats.m_nFear = static_cast<int8>(fear);
            stats.m_nTemper = static_cast<int8>(temper);
            stats.m_nLawfulness = static_cast<int8>(lawfulness);
            stats.m_nSexiness = static_cast<int8>(sexiness);
            stats.m_fAttackMult = attackMult;
            stats.m_fDefendMult = defendMult;
            stats.m_nStatFlags = static_cast<uint16>(statFlags);
            stats.m_iDefaultDecisionMaker =
                static_cast<int8>(defaultDecisionMaker);
        }
        line = CFileLoader::LoadLine(file);
    }
    CFileMgr::CloseFile(file);
}

// 0x5C0830. delete[] only; ms_apPedStats is NOT nulled
// (TERAMATI), so a second Shutdown double-frees.
void CPedStats::Shutdown() {
    delete[] ms_apPedStats;
}

// 0x5C0848. Linear search over all 43 entries by name;
// nullptr when absent. No null check on ms_apPedStats or name
// (TERAMATI).
CPedStats* CPedStats::GetPedStatInfo(char* name) {
    for (int32 i = 0; i < kNumPedStats; ++i) {
        if (std::strcmp(ms_apPedStats[i].m_sPedStatName, name) == 0)
            return &ms_apPedStats[i];
    }
    return nullptr;
}

// 0x5C08A4. Same search, returning the index; an unknown name
// falls back to 16 (PEDSTAT_SENSIBLE_GUY, TERAMATI) instead of
// an error value.
ePedStats CPedStats::GetPedStatType(char* name) {
    for (int32 i = 0; i < kNumPedStats; ++i) {
        if (std::strcmp(ms_apPedStats[i].m_sPedStatName, name) == 0)
            return static_cast<ePedStats>(i);
    }
    return static_cast<ePedStats>(16);
}

// 0x5C0904. Byte-difference walk: returns the index when
// stats is exactly &ms_apPedStats[i] for i in 0..42, else 0
// (TERAMATI) — so index 0, a null stats (with a live array),
// a misaligned pointer and &ms_apPedStats[43] are all
// indistinguishable from "not found".
int32 CPedStats::FindIndexWithPedStat(CPedStats* stats) {
    const std::ptrdiff_t diff =
        reinterpret_cast<const char*>(stats) -
        reinterpret_cast<const char*>(ms_apPedStats);
    for (int32 i = 0; i < kNumPedStats; ++i) {
        if (diff == i * static_cast<std::ptrdiff_t>(sizeof(CPedStats)))
            return i;
    }
    return 0;
}
