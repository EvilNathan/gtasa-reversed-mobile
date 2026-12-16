// CDecisionMakerTypesFileLoader bodies — see
// DecisionMakerTypesFileLoader.h. Addresses are the locked
// arm64 build (SHA-256 12527bfd...c6af11); status reversed, not
// verified. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The lazy-singleton pattern at every CDecisionMakerTypes call
// site (allocate 0xF1C0, construct, publish in
// m_pPedDecisionTypes) is GetDecisionMakerTypes inlined; it is
// factored into Types() below. AddDecisionMaker (in
// LoadDecisionMaker) and UnloadDecisionMaker (in ReStart) are
// likewise inlined in the original and called out-of-line
// here; CDecision::Set is inlined in the file parser and
// called out-of-line here. All three are the reversed bodies,
// so behaviour is identical (INFERENSI from the inlined code
// matching those bodies instruction for instruction in the
// Set case).

#include "DecisionMakerTypesFileLoader.h"

#include "../Core/FileMgr.h"

#include <cstdio>
#include <cstring>

// Reversed CDecision bodies (Decision.cpp), reached through
// asm labels because Decision.h cannot be included alongside
// DecisionMakerTypes.h yet (see header note).
void Decision_SetDefault(CDecision* decision)
    asm("_ZN9CDecision10SetDefaultEv");
void Decision_Set(CDecision* decision, int32* tasks,
                  float (*probs)[4], int32 (*bools)[2],
                  float (*unused)[6])
    asm("_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f");
void Decision_From(CDecision* decision, const CDecision& src)
    asm("_ZN9CDecision4FromERKS_");

namespace {

CDecisionMakerTypes& Types() {
    if (!CDecisionMakerTypes::m_pPedDecisionTypes)
        CDecisionMakerTypes::m_pPedDecisionTypes =
            new CDecisionMakerTypes;
    return *CDecisionMakerTypes::m_pPedDecisionTypes;
}

} // namespace

// Contents TERAMATI from the R_AARCH64_RELATIVE addends.
char* CDecisionMakerTypesFileLoader::ms_ped_DM_Names[5] = {
    const_cast<char*>("m_empty.ped"),
    const_cast<char*>("m_norm.ped"),
    const_cast<char*>("m_tough.ped"),
    const_cast<char*>("m_weak.ped"),
    const_cast<char*>("m_steal.ped"),
};
char* CDecisionMakerTypesFileLoader::ms_grp_DM_Names[1] = {
    const_cast<char*>("MISSION.grp"),
};

// 0x560780 — load the event indices, unload every slot, reload
// the five defaults (each: SetDefault all 41 decisions, parse
// the file into a scratch maker, From-copy into the default),
// then fill slots 0-7 with ped files and 8-9 with group files
// (type 0/1, flag 0, slot -1). All return values ignored.
void CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker() {
    Types().LoadEventIndices();
    for (int32 i = 0; i < 20; ++i)
        UnloadDecisionMaker(i);

    static const char* const kDefaultFiles[5] = {
        "RANDOM.ped", "m_norm.ped", "m_plyr.ped", "RANDOM.grp",
        "MISSION.grp",
    };
    static CDecisionMaker CDecisionMakerTypes::* const
        kDefaults[5] = {
            &CDecisionMakerTypes::
                m_defaultRandomPedDecisionMaker,
            &CDecisionMakerTypes::
                m_defaultMissionPedDecisionMaker,
            &CDecisionMakerTypes::
                m_defaultPlayerPedDecisionMaker,
            &CDecisionMakerTypes::
                m_defaultRandomPedGroupDecisionMaker,
            &CDecisionMakerTypes::
                m_defaultMissionPedGroupDecisionMaker,
        };

    CDecisionMaker maker;
    for (int32 i = 0; i < 5; ++i) {
        for (int32 j = 0; j < 41; ++j)
            Decision_SetDefault(&maker.m_decisions[j]);
        LoadDecisionMaker(kDefaultFiles[i], maker);
        CDecisionMaker& dst = Types().*kDefaults[i];
        for (int32 j = 0; j < 41; ++j)
            Decision_From(&dst.m_decisions[j],
                          maker.m_decisions[j]);
    }

    static const char* const kPedFiles[8] = {
        "GangMbr.ped", "Cop.ped",     "R_Norm.ped", "R_Tough.ped",
        "R_Weak.ped",  "Fireman.ped", "m_empty.ped", "Indoors.ped",
    };
    for (const char* name : kPedFiles)
        LoadDecisionMaker(name, 0, 0, -1);
    LoadDecisionMaker("RANDOM.grp", 1, 0, -1);
    LoadDecisionMaker("RANDOM2.grp", 1, 0, -1);
}

// 0x5BA704 — parse into a scratch maker (result ignored, so a
// missing file still registers a default-constructed maker;
// quirk TERAMATI), then AddDecisionMaker inlined in the
// original. Returns the slot or -1.
int32 CDecisionMakerTypesFileLoader::LoadDecisionMaker(
    const char* name, uint8 type, uint8 flag, int32 slot) {
    CDecisionMaker maker;
    LoadDecisionMaker(name, maker);
    return Types().AddDecisionMaker(maker, type, flag, slot);
}

// 0x5BA844 — parse data\\decision\\allowed\\<name>: first line
// discarded unconditionally, then one decision per line. Each
// line is event id, an unused int, then per row: task, probs
// in column order 2,3,1,0, bools in order 1,0, and six unused
// floats (the never-read 4th CDecision::Set argument; quirks
// TERAMATI). sscanf result ignored and buffers uninitialised
// on a short line (quirk TERAMATI). The decision lands in
// maker.m_decisions[m_eventIndices[eventId]], both indices
// unchecked. False only when the file cannot be opened.
bool CDecisionMakerTypesFileLoader::LoadDecisionMaker(
    const char* name, CDecisionMaker& maker) {
    CFileMgr::SetDir("data\\decision\\allowed\\");
    const unsigned long long file =
        CFileMgr::OpenFile(name, "r");
    CFileMgr::SetDir("");
    if (!file)
        return false;

    char line[512];
    CFileMgr::ReadLine(file, line, 512);
    while (CFileMgr::ReadLine(file, line, 512)) {
        int32 eventId;
        int32 unused;
        int32 tasks[6];
        float probs[6][4];
        int32 bools[6][2];
        float unusedFloats[6][6];
        std::sscanf(
            line,
            "%d, %d, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f \n",
                &eventId, &unused, &tasks[0], &probs[0][2],
                &probs[0][3], &probs[0][1], &probs[0][0], &bools[0][1],
                &bools[0][0], &unusedFloats[0][0], &unusedFloats[0][1], &unusedFloats[0][2],
                &unusedFloats[0][3], &unusedFloats[0][4], &unusedFloats[0][5], &tasks[1],
                &probs[1][2], &probs[1][3], &probs[1][1], &probs[1][0],
                &bools[1][1], &bools[1][0], &unusedFloats[1][0], &unusedFloats[1][1],
                &unusedFloats[1][2], &unusedFloats[1][3], &unusedFloats[1][4], &unusedFloats[1][5],
                &tasks[2], &probs[2][2], &probs[2][3], &probs[2][1],
                &probs[2][0], &bools[2][1], &bools[2][0], &unusedFloats[2][0],
                &unusedFloats[2][1], &unusedFloats[2][2], &unusedFloats[2][3], &unusedFloats[2][4],
                &unusedFloats[2][5], &tasks[3], &probs[3][2], &probs[3][3],
                &probs[3][1], &probs[3][0], &bools[3][1], &bools[3][0],
                &unusedFloats[3][0], &unusedFloats[3][1], &unusedFloats[3][2], &unusedFloats[3][3],
                &unusedFloats[3][4], &unusedFloats[3][5], &tasks[4], &probs[4][2],
                &probs[4][3], &probs[4][1], &probs[4][0], &bools[4][1],
                &bools[4][0], &unusedFloats[4][0], &unusedFloats[4][1], &unusedFloats[4][2],
                &unusedFloats[4][3], &unusedFloats[4][4], &unusedFloats[4][5], &tasks[5],
                &probs[5][2], &probs[5][3], &probs[5][1], &probs[5][0],
                &bools[5][1], &bools[5][0], &unusedFloats[5][0], &unusedFloats[5][1],
                &unusedFloats[5][2], &unusedFloats[5][3], &unusedFloats[5][4], &unusedFloats[5][5]);
        CDecision decision;
        Decision_Set(&decision, tasks, probs, bools,
                     unusedFloats);
        maker.m_decisions[Types().m_eventIndices[eventId]] =
            decision;
    }
    CFileMgr::CloseFile(file);
    return true;
}

// 0x5BA6B4
void CDecisionMakerTypesFileLoader::UnloadDecisionMaker(
    int32 slot) {
    Types().RemoveDecisionMaker(slot);
}

// 0x5BA508 — unload the ten mission slots only (10-19);
// slots 0-9 loaded by LoadDefaultDecisionMaker stay.
void CDecisionMakerTypesFileLoader::ReStart() {
    for (int32 i = 10; i < 20; ++i)
        UnloadDecisionMaker(i);
}

// 0x5BA4D8 — index unchecked (quirk TERAMATI).
void CDecisionMakerTypesFileLoader::GetPedDMName(int32 index,
                                                 char* buf) {
    std::strcpy(buf, ms_ped_DM_Names[index]);
}

// 0x5BA4F0 — index unchecked; the array has one entry.
void CDecisionMakerTypesFileLoader::GetGrpDMName(int32 index,
                                                 char* buf) {
    std::strcpy(buf, ms_grp_DM_Names[index]);
}
