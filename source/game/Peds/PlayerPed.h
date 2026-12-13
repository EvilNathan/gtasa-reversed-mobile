#pragma once

#include "Ped.h" // CPed (size 0x988), CPlayerPedData (partial)

// CPlayerPed — original in Peds/PlayerPed.cpp (DWARF decl
// PlayerPed.h:46, size 0x998). All 74 ledger CPlayerPed rows
// (72 unique addresses; C1/C2 ctor and D1/D2 dtor share bodies,
// D0 deleting dtor 0x5C0FB0 is compiler-generated from
// ~CPlayerPed + CPed::operator delete) are reimplemented in
// PlayerPed.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...c6af11). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CPlayerInfo (29 ledger rows, Core/player.cpp) is a different
// translation unit and is NOT part of this batch; only its
// partial layout in Core/World.h exists so far. PlayerPed.cpp
// reaches CWorld::Players by raw stride (0x1D8, TERAMATI) via an
// asm-labelled extern, because World.h cannot be included with
// Ped.h (duplicate CPtrNode/CPhysical stand-ins — see Ped.h
// header note).
//
// Vtable _ZTV10CPlayerPed @ 0x8330E8 (address point +0x10):
// CPed's 27 slots with ProcessControl (slot 11), SetMoveAnim
// (slot 24, weak 4-byte ret at 0x5C9C18 — the real work is in
// SetRealMoveAnim), Save (slot 25) and Load (slot 26)
// overridden (DWARF vtable_elem_location TERAMATI).
//
// Integration conflicts (do not edit those files from here):
// - CPlayerPedData in Ped.h is partial (opaque tail from
//   +0x50); the full DWARF layout (player.h:48, size 0xD8) is
//   reproduced as a local accessor struct in PlayerPed.cpp.
//   Dedupe into Ped.h when integrating.
// - eSprintType below is the full DWARF enum (PlayerPed.h:37);
//   any other full definition must dedupe against this one.
// - CPad / CPlayerInfo / CEventDamage are forward-declared;
//   PlayerPed.cpp reaches their fields by raw offset with the
//   offset noted (names TERAMATI from DWARF where given).

class CPad;
class CPlayerInfo;
class CEventDamage;

enum eSprintType : int32 {
    SPRINT_ON_FOOT = 0,
    SPRINT_ON_BMX = 1,
    SPRINT_ON_WATER = 2,
    SPRINT_UNDER_WATER = 3,
};

class CPlayerPed : public CPed {
public:
    static bool bDebugPlayerInfo; // no symbol (optimised out?)
    static bool bDebugPlayerInvincible; // 0xC8DCE8
    static bool bDebugTargetting;       // 0xC8DCE9
    static bool bDebugTapToTarget;      // 0xC8DCEA
    static bool bSwipeTargetHeads;      // 0xC8DCEB
    static bool bHasDisplayedPlayerQuitEnterCarHelpText; // 0xC8DCEC

    CPed* m_pMouseLockOnRecruitPed; // 0x988
    int32 m_iMouseLockOnRecruitTimer; // 0x990
    // 0x994..0x997 tail padding

    CPlayerPed(int32 playerId, bool groupCreated); // C1/C2 0x5C0BAC
    ~CPlayerPed() override; // D1/D2 0x5C0EFC, D0 0x5C0FB0

    static void SetupPlayerPed(int32 playerId);      // 0x5C0FD4
    static void RemovePlayerPed(int32 playerId);     // 0x5C10B4
    static void DeactivatePlayerPed(int32 playerId); // 0x5C1140
    static void ReactivatePlayerPed(int32 playerId); // 0x5C1158

    void SetInitialState(bool groupCreated); // 0x5C0D50
    void ProcessControl() override;          // 0x5C2088
    void SetMoveAnim() override;             // 0x5C9C18 (weak, empty)
    void ReApplyMoveAnims();                 // 0x5C40EC
    void SetRealMoveAnim();                  // 0x5C1170
    void ResetSprintEnergy();                // 0x5C868C
    bool HandleSprintEnergy(bool sprint, float amount); // 0x5C3140
    float ControlButtonSprint(eSprintType type);        // 0x5C86B8
    float GetButtonSprintResults(eSprintType type);     // 0x5C41A0
    void ResetPlayerBreath();                           // 0x5C895C
    void HandlePlayerBreath(bool decrease, float mult); // 0x5C3010
    void ProcessPlayerWeapon(CPad* pad);    // 0x5C4310 (empty)
    void ProcessWeaponSwitch(CPad* pad);    // 0x5C3278
    void PickWeaponAllowedFor2Player();     // 0x5C4330
    void MakeChangesForNewWeapon(int32 slot);        // 0x5C4314
    void MakeChangesForNewWeapon(eWeaponType type);  // 0x5C43FC
    bool DoesPlayerWantNewWeapon(eWeaponType type, bool arg); // 0x5C4204
    void ProcessAnimGroups();               // 0x5C37E0
    bool FindWeaponLockOnTarget();          // 0x5C494C
    CEntity* FindSprayableBuilding();       // 0x5C470C
    void RotatePlayerToTrackTarget();       // 0x5C5AA0 (empty)
    bool MovementDisabledBecauseOfTargeting(); // 0x5C5AA4 (false)
    bool FindNextWeaponLockOnTarget(CEntity* target, bool arg); // 0x5C5AAC
    float FindTargetPriority(CEntity* entity); // 0x5C597C
    void HandleTapToTarget(float x, float y, bool arg); // 0x5C623C
    void HandleMeleeTargeting();            // 0x5C6BE0
    void EvaluateTarget(CEntity* target, CEntity** outTarget,
                        float* outPriority, float maxDistance,
                        float compensation, bool arg); // 0x5C5020
    void EvaluateNeighbouringTarget(CEntity* target,
                                    CEntity** outTarget,
                                    float* outPriority,
                                    float maxDistance,
                                    float compensation,
                                    bool arg); // 0x5C602C
    void UpdateCameraWeaponModes(CPad* pad); // 0x5C436C
    void ClearWeaponTarget();               // 0x5C3228
    void Compute3rdPersonMouseTarget(bool melee); // 0x5C6F1C
    void Clear3rdPersonMouseTarget();       // 0x5C310C
    void DrawTriangleForMouseRecruitPed() const; // 0x5C7284
    float GetWeaponRadiusOnScreen();        // 0x5C4528
    void Busted();                          // 0x5C76C0
    void SetWantedLevel(int32 level);       // 0x5C76D0
    void CheatWantedLevel(int32 level);     // 0x5C7700
    void SetWantedLevelNoDrop(int32 level); // 0x5C76E8
    bool DoesTargetHaveToBeBroken(CEntity* target,
                                  CWeapon* weapon); // 0x5C6D9C
    bool CanIKReachThisTarget(CVector pos, CWeapon* weapon,
                              bool arg); // 0x5C4F90
    void KeepAreaAroundPlayerClear();       // 0x5C7718
    CPlayerInfo* GetPlayerInfoForThisPlayerPed(); // 0x5C7A2C
    void DoStuffToGoOnFire();               // 0x5C7A58
    void AnnoyPlayerPed(bool arg);          // 0x5C7A74
    void ClearAdrenaline();                 // 0x5C7AA8
    void SetPlayerMoveBlendRatio(CVector* point); // 0x5C7AD4
    CPad* GetPadFromPlayer();               // 0x5C1F9C
    // DWARF return type Bool8; uint8 has the same ABI.
    uint8 CanPlayerStartMission();          // 0x5C1FC4
    CPed* FindPedToAttack();                // 0x5C7B60
    void ProcessGroupBehaviour(CPad* pad);  // 0x5C3C70
    void ForceGroupToAlwaysFollow(bool enable); // 0x5C82BC
    void ForceGroupToNeverFollow(bool enable);  // 0x5C82F0
    void DisbandPlayerGroup();              // 0x5C7D6C
    void MakeThisPedJoinOurGroup(CPed* ped); // 0x5C7E00
    void PlayerHasJustAttackedSomeone();    // 0x5C8354 (tail-branch to PlayerWantsToAttack)
    void PlayerWantsToAttack();             // 0x5C8358
    void MakeGroupRespondToPlayerTakingDamage(
        const CEventDamage& event);         // 0x5C8464
    static bool PedCanBeTargettedVehicleWise(CPed* ped); // 0x5C45CC
    void TellGroupToStartFollowingPlayer(bool a, bool b,
                                         bool c); // 0x5C1D34
    void MakePlayerGroupDisappear();        // 0x5C8524
    void MakePlayerGroupReappear();         // 0x5C85D4
    bool Save() override;                   // 0x577390
    bool Load() override;                   // 0x5774B8
    void DisplayTargettingDebug();          // 0x5C51B0
    bool IsHidden() const;                  // 0x5C40B8
};

VALIDATE_SIZE(CPlayerPed, 0x998);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPlayerPed, m_pMouseLockOnRecruitPed, 0x988);
VALIDATE_OFFSET(CPlayerPed, m_iMouseLockOnRecruitTimer, 0x990);
#pragma GCC diagnostic pop
