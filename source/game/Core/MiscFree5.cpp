// MiscFree5 — see MiscFree5.h. Bodies reimplemented from
// the arm64 disassembly at 0x5572F4, 0x574A20, 0x5A0D64,
// 0x5A6F18, 0x5D3EA8 and 0x653140 of the locked target
// build (SHA-256 12527bfd...c6af11). Reversed, NOT verified
// on device. Claims TERAMATI unless marked otherwise.

#include "MiscFree5.h"

#include <cstring>
#include <new>

#include "../Events/EventGroup.h"      // CEventGroup::Add
#include "../Events/EventGroupEvent.h" // CEventGroupEvent
#include "../Events/EventGunAimedAt.h" // CEventGunAimedAt
#include "../Task/Task.h"              // CTask::GetTaskType

// 0xC885D8, byte global (GOT reloc TERAMATI). No canonical
// header owns it; declared as in Scripts/TheScripts.cpp.
extern uint8 DoingCheckpointLoad;

namespace {

// Externals whose canonical headers cannot coexist with
// Ped.h / PedAttractorManager.h in this TU (see header);
// asm labels carry the original mangled names (TERAMATI
// from the PLT relocations).
extern "C" {
// CWeaponInfo::GetWeaponInfo(eWeaponType, int8); only the
// first field (m_eFireType, +0x00) is read here.
int32* ExtGetWeaponInfo(eWeaponType type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
// CPedIntelligence::IsInSeeingRange(const CVector&) const.
bool ExtIsInSeeingRange(const void* intelligence,
                        const CVector& pos)
    asm("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector");
// CPedGroups::GetPedsGroup(const CPed*); group layout is
// only touched at m_intelligence (+0x60, TERAMATI).
void* ExtGetPedsGroup(const CPed* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
// CPedGroups::AreInSameGroup(const CPed*, const CPed*).
bool ExtAreInSameGroup(const CPed* a, const CPed* b)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
// CPedGroupIntelligence::AddEvent(CEvent&); return ignored.
bool ExtGroupAddEvent(void* groupIntelligence, CEvent& event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
}

eWeaponType CurrentWeaponType(const CPlayerPed* player) {
    // m_nCurrentWeapon is int8, sign-extended and unchecked
    // (TERAMATI ldrsb + lsl #5); slot stride 0x20.
    return player->m_WeaponSlots[player->m_nCurrentWeapon]
        .m_eWeaponType;
}

} // namespace

void MatchModelStringUint16(char*, uint16) {} // 0x5572F4

bool IsGameResuming(bool clear) { // 0x574A20
    const uint8 was = DoingCheckpointLoad;
    if (clear)
        DoingCheckpointLoad = 0;
    return was != 0;
}

CPedAttractorManager* GetPedAttractorManager() { // 0x5A0D64
    static CPedAttractorManager* p = nullptr; // 0xC89BF0
    if (!p) {
        // No ctor call in the original: raw zeroed storage.
        p = static_cast<CPedAttractorManager*>(
            ::operator new(sizeof(CPedAttractorManager)));
        std::memset(static_cast<void*>(p), 0,
                    sizeof(CPedAttractorManager));
    }
    return p;
}

void ResetDebugPedAICounters() {} // 0x5A6F18

GxtChar* GetSavedGameDateAndTime(int32 slot) { // 0x5D3EA8
    return CGenericGameStorage::ms_SlotSaveDate[slot];
}

void CheckForTargetToPutHandsUp(CPlayerPed* player,
                                CPed* target) { // 0x653140
    // Skill argument is the constant 1 (WEAPONSKILL_STD,
    // INFERENSI naming); called before the null check.
    const int32* weaponInfo =
        ExtGetWeaponInfo(CurrentWeaponType(player), 1);
    if (!target)
        return;
    if (*weaponInfo != 1) // FIRETYPE_INSTANT_HIT
        return;

    // Player position by reference, in place: matrix
    // translation (+0x30) or m_transform.m_translate (+0x08).
    const CVector& playerPos =
        player->m_pMat
            ? reinterpret_cast<const CVector&>(player->m_pMat->tx)
            : player->m_transform.m_translate;
    if (!ExtIsInSeeingRange(target->m_pPedIntelligence,
                            playerPos))
        return;

    // First non-null of m_tasks[0..2] (task manager at
    // intelligence+0x08); type 601 aborts (which task class
    // that is: BELUM TERBUKTI here). No task: proceed.
    CTask* const* tasks = reinterpret_cast<CTask* const*>(
        target->m_pPedIntelligence->m_taskManager);
    CTask* task = tasks[0] ? tasks[0]
                  : tasks[1] ? tasks[1]
                             : tasks[2];
    if (task && task->GetTaskType() == 601)
        return;

    // Weapon type re-read (not the cached first read);
    // silenced pistol (23) stays quiet. Speech id 176
    // meaning BELUM TERBUKTI.
    if (CurrentWeaponType(player) != WEAPONTYPE_PISTOL_SILENCED)
        player->Say(176, 0, 1.0f, 0, 0, 0);

    if (void* group = ExtGetPedsGroup(target)) {
        if (ExtAreInSameGroup(target, player))
            return;
        // Heap event with no null check after
        // CEvent::operator new (TERAMATI), wrapped in a
        // stack group event; m_intelligence at group+0x60.
        void* mem = CEvent::operator new(sizeof(CEventGunAimedAt));
        auto* event = ::new (mem) CEventGunAimedAt(player);
        CEventGroupEvent groupEvent(target, event);
        ExtGroupAddEvent(static_cast<char*>(group) + 0x60,
                         groupEvent);
    } else {
        CEventGunAimedAt event(player);
        reinterpret_cast<CEventGroup*>(
            target->m_pPedIntelligence->m_eventGroup)
            ->Add(event, false);
    }
}
