#include "Crime.h"

#include "../Peds/Ped.h"       // CPed layout (0x540/0x54C/0x584/0x720)
#include "../Peds/PlayerPed.h" // CPlayerPed::SetWantedLevelNoDrop
#include "Entity.h"            // CEntity::GetType/GetPosition
#include "Localisation.h"      // CLocalisation::GermanGame 0x4D7834
#include "Text.h"              // TheText.Get 0x66DB9C

// Externals reached by asm label (no canonical declaration that
// can be included here; see Crime.h conflicts). All addresses
// TERAMATI from the PLT/GOT relocations of the locked build.
// FindPlayerPed(int) 0x4EFAE0 — not yet reversed.
CPlayerPed* ext_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
// IsPedPointerValid(CPed*) 0x59DE5C — not yet reversed.
bool ext_IsPedPointerValid(CPed* ped) asm("_Z17IsPedPointerValidP4CPed");
// CPedType::PoliceDontCareAboutCrimesAgainstPedType(int32)
// 0x5C0B90 — reversed, but Peds/PedType.h cannot be included
// with Peds/Ped.h (duplicate CAcquaintance), hence asm label.
bool ext_PoliceDontCare(int32 type)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
// CMessages::AddBigMessage(GxtChar*, uint32, uint16) 0x66C150.
void ext_AddBigMessage(uint16* text, uint32 time, uint16 style)
    asm("_ZN9CMessages13AddBigMessageEPtjt");

// CWorld::Players 0xBDC738 / PlayerInFocus 0xBDCAE8. Only Score
// (+0xF0, stride 0x1D8; PlayerInfo.h layout) is touched here.
struct PlayerInfoScoreView {
    uint8 m_pad[0xF0];
    int32 Score; // 0xF0
    uint8 m_tail[0x1D8 - 0xF4];
};
VALIDATE_SIZE(PlayerInfoScoreView, 0x1D8);
VALIDATE_OFFSET(PlayerInfoScoreView, Score, 0xF0);
extern PlayerInfoScoreView ext_Players[2] asm("_ZN6CWorld7PlayersE");
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");

namespace {

CWanted* WantedOf(CPed* ped) {
    return ped->m_pPlayerData->m_Wanted;
}

} // namespace

// 0x4CA068. Table at .rodata 0x74FF00 (TERAMATI floats) indexed
// by type-12 for CRIME_DESTROY_HELI..CRIME_DESTROY_VEHICLE;
// every other type (including out-of-range) gets 14.0f. The
// same table/default is inlined into ReportCrime.
float CCrime::FindImmediateDetectionRange(eCrimeType type) {
    static const float ranges[9] = {
        60.0f, // CRIME_DESTROY_HELI
        14.0f, // CRIME_PED_SET_ON_FIRE
        14.0f, // CRIME_COP_SET_ON_FIRE
        14.0f, // CRIME_CAR_SET_ON_FIRE
        60.0f, // CRIME_DESTROY_PLANE
        60.0f, // CRIME_CAUSE_EXPLOSION
        14.0f, // CRIME_STAB_PED
        14.0f, // CRIME_STAB_COP
        30.0f, // CRIME_DESTROY_VEHICLE
    };
    const uint32 index = static_cast<uint32>(type) - 12;
    if (index <= 8)
        return ranges[index];
    return 14.0f;
}

// 0x4C9E00.
void CCrime::ReportCrime(eCrimeType type, CEntity* victim,
                         CPed* committedBy) {
    if (!committedBy)
        return;
    // Only player peds (ped types 0/1) can commit crimes; the
    // unsigned compare also rejects negative ped types.
    if (static_cast<uint32>(committedBy->m_nPedType) > 1)
        return;

    bool policeDontReallyCare = false;
    if (victim && victim->GetType() == 3) // ped
        policeDontReallyCare =
            ext_PoliceDontCare(
                static_cast<CPed*>(victim)->m_nPedType);

    if (type == CRIME_NONE)
        return;

    if (type == CRIME_HIT_PED && victim && victim->GetType() == 3) {
        CPed* victimPed = static_cast<CPed*>(victim);
        if (ext_IsPedPointerValid(victimPed) &&
            WantedOf(committedBy)->m_WantedLevel == WANTED_CLEAN &&
            victimPed->m_nPedFlags.bBeingChasedByPolice) {
            // Hitting a fleeing suspect is rewarded, unless the
            // hit killed them: (state & ~1) == PED_DIE covers
            // PED_DIE (54) and PED_DEAD (55). Either way no
            // crime is registered.
            if ((victimPed->m_nPedState & ~1) != PED_DIE) {
                ext_AddBigMessage(TheText.Get("GOODBOY"), 5000, 0);
                ext_Players[ext_PlayerInFocus].Score += 50;
            }
            return;
        }
    }

    // Position snapshot for registration; the presence check
    // below re-reads the position (TERAMATI), so the two can
    // differ if a callee moves the committer.
    const CVector pos = committedBy->GetPosition();

    bool immediate = false;
    CPlayerPed* player = ext_FindPlayerPed(-1);
    if (!(WantedOf(player)->m_fMultiplier < 0.0f)) {
        const CVector presencePos = committedBy->GetPosition();
        // Quirk (TERAMATI): the presence check is invoked with
        // the player ped itself as `this`, not its CWanted;
        // harmless only because WorkOutPolicePresence ignores
        // `this` (see Wanted.cpp).
        if (reinterpret_cast<CWanted*>(player)
                ->WorkOutPolicePresence(
                    presencePos, FindImmediateDetectionRange(type)) !=
            0) {
            immediate = true;
        } else if (static_cast<uint32>(type) <= 14 &&
                   (0x6030u >> type) & 1u) {
            // CRIME_SHOOT_PED / CRIME_SHOOT_COP /
            // CRIME_PED_SET_ON_FIRE / CRIME_COP_SET_ON_FIRE are
            // reported immediately in the German version. The
            // mask test replaces the original 1<<type & 0x6030
            // (type <= 14 here, so no shift overflow either way).
            immediate = CLocalisation::GermanGame() != 0;
        }
        // Crime id is the victim pointer as u_native (quirk).
        const unsigned long long crimeId =
            static_cast<unsigned long long>(
                reinterpret_cast<uintptr_t>(victim));
        if (immediate) {
            WantedOf(ext_FindPlayerPed(-1))
                ->RegisterCrime_Immediately(type, pos, crimeId,
                                            policeDontReallyCare);
            WantedOf(ext_FindPlayerPed(-1))->SetWantedLevelNoDrop(1);
        } else {
            WantedOf(ext_FindPlayerPed(-1))
                ->RegisterCrime(type, pos, crimeId,
                                policeDontReallyCare);
        }
    }

    // Serious crimes bump the wanted level even when the
    // multiplier suppressed registration above.
    if (type == CRIME_STAB_COP || type == CRIME_SHOOT_COP)
        ext_FindPlayerPed(-1)->SetWantedLevelNoDrop(2);
    else if (type == CRIME_HIT_COP)
        ext_FindPlayerPed(-1)->SetWantedLevelNoDrop(1);
}
