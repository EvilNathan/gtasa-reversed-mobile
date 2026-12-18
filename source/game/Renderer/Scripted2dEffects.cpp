#include "Scripted2dEffects.h"

#include <cstdint>
#include <cstring>

// CScripted2dEffects -- see Scripted2dEffects.h. All 7
// ledger symbols from the arm64 disassembly of the locked
// target build. Status: reversed, NOT yet verified.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

// ---- external functions (original mangled names) ----
// GetPedAttractorManager() (0x5A0D64, not yet reversed)
// and CPedAttractorManager::RemoveEffect(const C2dEffect*)
// const (0x5A302C, reversed in Peds/PedAttractorManager.cpp;
// its header cannot be included here, see header note).
void* GetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
bool PedAttractorManagerRemoveEffect(const void* manager,
                                     const C2dEffect* effect)
    asm("_ZNK20CPedAttractorManager12RemoveEffectEPK9C2dEffect");

namespace {

// CEffectUserList flush, inlined in Init/AddScripted2DEffect
// in the original (all user types -1, m_bUseList false;
// pad bytes untouched, TERAMATI).
void FlushUserList(CEffectUserList& list) {
    for (int32 i = 0; i < 4; ++i) {
        list.m_userTypes[i] = -1;
        list.m_userTypesByPedType[i] = -1;
    }
    list.m_bUseList = false;
}

// CScriptedEffectPairs::Flush (0x6C09A0), inlined in
// Init/AddScripted2DEffect in the original: m_iNoOfPairs
// 0, every pair field -1, m_bUsePartnerImmediately false;
// pad bytes untouched (TERAMATI). Not called out-of-line
// so no dependency on that (separate-class) symbol.
void FlushEffectPairs(CScriptedEffectPairs& pairs) {
    pairs.m_iNoOfPairs = 0;
    for (CScriptedEffectPair& pair : pairs.m_pairs) {
        pair.m_iEffect1 = -1;
        pair.m_iWaitingTask1 = -1;
        pair.m_iPartnerTask1 = -1;
        pair.m_iPartnerUseMode1 = -1;
        pair.m_iEffect2 = -1;
        pair.m_iWaitingTask2 = -1;
        pair.m_iPartnerTask2 = 0; // INFERENSI r17 diff @28 orig=00
        pair.m_iPartnerUseMode2 = -1;
        pair.m_bUsePartnerImmediately = false;
    }
}

// Byte offset of effect from ms_effects, as in the
// original pointer-difference loops (0x6C0BD8/0x6C0C18).
// Unsigned arithmetic keeps nullptr/misaligned/foreign
// pointers well-defined here; they simply never match a
// slot offset, exactly as in the original.
std::uintptr_t EffectOffset(const C2dEffect* effect) {
    return reinterpret_cast<std::uintptr_t>(effect) -
           reinterpret_cast<std::uintptr_t>(
               CScripted2dEffects::ms_effects);
}

} // namespace

bool CScripted2dEffects::ms_activated[MAX_NUM_SCRIPTED_EFFECTS];
uint16 CScripted2dEffects::ScriptReferenceIndex
    [MAX_NUM_SCRIPTED_EFFECTS];
int32 CScripted2dEffects::ms_effectSequenceTaskIDs
    [MAX_NUM_SCRIPTED_EFFECTS];
CEffectUserList CScripted2dEffects::ms_userLists
    [MAX_NUM_SCRIPTED_EFFECTS];
C2dEffect CScripted2dEffects::ms_effects
    [MAX_NUM_SCRIPTED_EFFECTS];
CScriptedEffectPairs CScripted2dEffects::ms_effectPairs
    [MAX_NUM_SCRIPTED_EFFECTS];
bool CScripted2dEffects::ms_useAgainFlags
    [MAX_NUM_SCRIPTED_EFFECTS];
float CScripted2dEffects::ms_radii[MAX_NUM_SCRIPTED_EFFECTS];

// 0x582958: bare ret in the original.
void CScripted2dEffects::Save() {}

// 0x58295C: bare ret in the original.
void CScripted2dEffects::Load() {}

// 0x6C08A4
void CScripted2dEffects::Init() {
    std::memset(ms_activated, 0, sizeof(ms_activated));
    std::memset(ms_effectSequenceTaskIDs, 0xFF,
                sizeof(ms_effectSequenceTaskIDs));
    std::memset(ms_useAgainFlags, 0, sizeof(ms_useAgainFlags));
    for (int32 i = 0; i < MAX_NUM_SCRIPTED_EFFECTS; ++i) {
        ScriptReferenceIndex[i] = 1; // quirk: 1, not 0
        ms_radii[i] = -1.0f;
        FlushUserList(ms_userLists[i]);
        FlushEffectPairs(ms_effectPairs[i]);
    }
    // ms_effects deliberately untouched (quirk).
}

// 0x6C0A90
int32 CScripted2dEffects::AddScripted2DEffect(float radius) {
    for (int32 i = 0; i < MAX_NUM_SCRIPTED_EFFECTS; ++i) {
        if (ms_activated[i])
            continue;
        ms_activated[i] = true;
        ms_effectSequenceTaskIDs[i] = -1;
        FlushUserList(ms_userLists[i]);
        FlushEffectPairs(ms_effectPairs[i]);
        ms_useAgainFlags[i] = false;
        ms_radii[i] = radius;
        // ScriptReferenceIndex[i]/ms_effects[i] untouched.
        return i;
    }
    return -1;
}

// 0x6C0B64: no bounds check in the original.
void CScripted2dEffects::ReturnScripted2DEffect(int32 index) {
    ms_activated[index] = false;
    PedAttractorManagerRemoveEffect(GetPedAttractorManager(),
                                    &ms_effects[index]);
}

// 0x6C0BD8: &ms_effectPairs[-1] when not scripted (quirk).
const CScriptedEffectPairs& CScripted2dEffects::GetEffectPairs(
    const C2dEffect* effect) {
    const std::uintptr_t offset = EffectOffset(effect);
    for (int32 i = 0; i < MAX_NUM_SCRIPTED_EFFECTS; ++i) {
        if (offset == static_cast<std::uintptr_t>(i) *
                          sizeof(C2dEffect))
            return ms_effectPairs[i];
    }
    return *reinterpret_cast<const CScriptedEffectPairs*>(
        reinterpret_cast<std::uintptr_t>(ms_effectPairs) -
        sizeof(CScriptedEffectPairs));
}

// 0x6C0C18: -1 when not scripted (csinc ne -> -1,
// TERAMATI 0x6C0C48).
int32 CScripted2dEffects::GetIndex(const C2dEffect* effect) {
    const std::uintptr_t offset = EffectOffset(effect);
    for (int32 i = 0; i < MAX_NUM_SCRIPTED_EFFECTS; ++i) {
        if (offset == static_cast<std::uintptr_t>(i) *
                          sizeof(C2dEffect))
            return i;
    }
    return -1; // not scripted (TERAMATI r17 orig=-1)
}
