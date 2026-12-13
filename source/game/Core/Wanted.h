#pragma once

#include "../../core/Types.h"
#include "Vector.h"  // CVector

// CWanted — Core/Wanted.cpp in the original (DWARF Core/Wanted.h:70,
// byte_size 0x3A0). All 33 ledger symbols reimplemented in Wanted.cpp
// from the arm64 disassembly at 0x504D58..0x506E28 of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (dedupe by coordinator; do not edit those
// files from here):
// - World.cpp/Shopping.cpp/CarCtrl.cpp/Automobile.h carry minimal
//   placeholder `class CWanted` declarations; Automobile.h's static
//   bUseNewsHeliInAdditionToPolice is uint8 there, bool here (DWARF),
//   and Automobile.cpp asm-labels it with a wrong length prefix
//   (33 instead of 30).
// - PlayerPed.cpp has a WantedPartial layout copy (offsets agree).
// - AudioEngine.h defines a static-only CAEPoliceScannerAudioEntity
//   (size 1); the real embedded entity below is 0x90 (DWARF offset
//   0x308..0x398). The two headers cannot be included together.
// - Automobile.h forward-declares `enum eCrimeType : int32;`, which
//   is compatible with the definition below (Core/Crime.h in the
//   original; values DWARF Crime.h:12).

class CCopPed;
class CPed;

// eWantedLevel — DWARF Wanted.h:17 (TERAMATI values).
enum eWantedLevel : int32 {
    WANTED_CLEAN = 0,
    WANTED_LEVEL1 = 1,
    WANTED_LEVEL2 = 2,
    WANTED_LEVEL3 = 3,
    WANTED_LEVEL4 = 4,
    WANTED_LEVEL5 = 5,
    WANTED_LEVEL6 = 6,
};

// eCrimeType — DWARF Core/Crime.h:12 (TERAMATI values).
enum eCrimeType : int32 {
    CRIME_NONE = 0,
    CRIME_POSSESSION_GUN = 1,
    CRIME_HIT_PED = 2,
    CRIME_HIT_COP = 3,
    CRIME_SHOOT_PED = 4,
    CRIME_SHOOT_COP = 5,
    CRIME_STEAL_CAR = 6,
    CRIME_RUN_REDLIGHT = 7,
    CRIME_RECKLESS_DRIVING = 8,
    CRIME_SPEEDING = 9,
    CRIME_RUNOVER_PED = 10,
    CRIME_RUNOVER_COP = 11,
    CRIME_DESTROY_HELI = 12,
    CRIME_PED_SET_ON_FIRE = 13,
    CRIME_COP_SET_ON_FIRE = 14,
    CRIME_CAR_SET_ON_FIRE = 15,
    CRIME_DESTROY_PLANE = 16,
    CRIME_CAUSE_EXPLOSION = 17,
    CRIME_STAB_PED = 18,
    CRIME_STAB_COP = 19,
    CRIME_DESTROY_VEHICLE = 20,
    CRIME_DAMAGE_TO_PROPERTY = 21,
    CRIME_TARGET_COP = 22,
    MAX_CRIMES = 23,
};

// CCrimeBeingQd — DWARF Wanted.h:57, byte_size 0x28 (TERAMATI).
// CrimeID is u_native (uint64 on arm64, mangling `y`).
class CCrimeBeingQd {
public:
    eCrimeType CrimeType;      // 0x00
    uint64 CrimeID;            // 0x08
    uint32 TimeOfQing;         // 0x10
    CVector Coors;             // 0x14
    bool bAlreadyReported;     // 0x20
    bool bPoliceDontReallyCare;  // 0x21
};
VALIDATE_SIZE(CCrimeBeingQd, 0x28);
VALIDATE_OFFSET(CCrimeBeingQd, CrimeID, 0x8);
VALIDATE_OFFSET(CCrimeBeingQd, TimeOfQing, 0x10);
VALIDATE_OFFSET(CCrimeBeingQd, Coors, 0x14);
VALIDATE_OFFSET(CCrimeBeingQd, bAlreadyReported, 0x20);

// CAEPoliceScannerAudioEntity — embedded at CWanted+0x308, size
// 0x90 (DWARF offsets TERAMATI); layout itself is that class's
// business, only the method CWanted calls is declared.
class CAEPoliceScannerAudioEntity {
public:
    void AddAudioEvent(int32 event, eCrimeType crime,
                       const CVector& pos);  // 0x479E68

private:
    uint8 m_pad[0x90];
};
VALIDATE_SIZE(CAEPoliceScannerAudioEntity, 0x90);

class CWanted {
public:
    int32 m_nWantedLevel;              // 0x00
    int32 m_nWantedLevelBeforeParole;  // 0x04
    uint32 m_LastTimeWantedDecreased;  // 0x08
    uint32 m_LastTimeWantedLevelChanged;  // 0x0C
    uint32 m_TimeOfParole;             // 0x10
    float m_fMultiplier;               // 0x14
    uint8 m_nCopsInPursuit;            // 0x18
    uint8 m_nMaxCopsInPursuit;         // 0x19
    uint8 m_nMaxCopCarsInPursuit;      // 0x1A
    uint8 m_nCopsBeatingSuspect;       // 0x1B
    uint16 m_nChanceOnRoadBlock;       // 0x1C
    // 0x1E bitfields, LSB first (DWARF bit_offset 7..2).
    uint8 m_PoliceBackOff : 1;         // bit 0
    uint8 m_PoliceBackOffGarage : 1;   // bit 1
    uint8 m_EverybodyBackOff : 1;      // bit 2
    uint8 m_swatRequired : 1;          // bit 3
    uint8 m_fbiRequired : 1;           // bit 4
    uint8 m_armyRequired : 1;          // bit 5
    uint8 m_pad1E : 2;                 // bits 6..7
    // 0x1F padding
    uint32 current_chase_time;         // 0x20
    uint32 current_chase_time_counter;  // 0x24
    uint8 m_bTimeCounting;             // 0x28 (bool8)
    // 0x29..0x2B padding
    eWantedLevel m_WantedLevel;        // 0x2C
    eWantedLevel m_WantedLevelBeforeParole;  // 0x30
    // 0x34..0x37 padding
    CCrimeBeingQd CrimesBeingQd[16];   // 0x38
    CCopPed* m_pCopsInPursuit[10];     // 0x2B8
    CAEPoliceScannerAudioEntity m_PoliceScannerAudioEntity;  // 0x308
    bool m_bStoredPoliceBackOff;       // 0x398 (private in DWARF)

    static eWantedLevel MaximumWantedLevel;  // 0x88699C
    static int32 nMaximumWantedLevel;        // 0x8869A0
    static bool bUseNewsHeliInAdditionToPolice;  // 0xBDC730

    void Initialise();                 // 0x504D58
    static void InitialiseStaticVariables();  // 0x504E34
    void Reset();                      // 0x504E64
    void Update();                     // 0x504F00
    void UpdateWantedLevel();          // 0x50556C
    void RegisterCrime(eCrimeType type, const CVector& pos,
                       unsigned long long crimeId, bool policeDontReallyCare);
    // 0x5057CC
    void RegisterCrime_Immediately(eCrimeType type,
                                   const CVector& pos,
                                   unsigned long long crimeId,
                                   bool policeDontReallyCare);
    // 0x505B90
    void SetWantedLevel(int32 level);        // 0x505D2C
    void CheatWantedLevel(int32 level);      // 0x505DB0
    void SetWantedLevelNoDrop(int32 level);  // 0x505EB4
    void ClearWantedLevelAndGoOnParole();    // 0x506000
    static void SetMaximumWantedLevel(int32 level);  // 0x505E84
    // Declared in DWARF Wanted.h:124-136 but no symbols in the
    // target (inlined everywhere, TERAMATI symtab); bodies are
    // INFERENSI from the inlined uses.
    eWantedLevel GetWantedLevel() { return m_WantedLevel; }
    void SetSwatRequired(bool required) { m_swatRequired = required; }
    void SetFbiRequired(bool required) { m_fbiRequired = required; }
    void SetArmyRequired(bool required) {
        m_armyRequired = required;
    }
    bool PoliceBackOff() const {
        return m_PoliceBackOff || m_PoliceBackOffGarage ||
               m_EverybodyBackOff;
    }
    bool AreMiamiViceRequired();  // 0x506060
    bool AreSwatRequired();       // 0x506070
    bool AreFbiRequired();        // 0x506090
    bool AreArmyRequired();       // 0x5060B0
    int32 NumOfHelisRequired();   // 0x5060D0
    void ResetPolicePursuit();    // 0x504EFC (empty body)
    void ClearQdCrimes();         // 0x504DF0
    bool AddCrimeToQ(eCrimeType type, unsigned long long crimeId,
                     const CVector& pos, bool alreadyReported,
                     bool policeDontReallyCare);  // 0x5057E4
    void UpdateCrimesQ();         // 0x505720
    void ReportCrimeNow(eCrimeType type, const CVector& pos,
                        bool policeDontReallyCare);  // 0x505BF8
    bool CanCopJoinPursuit(CCopPed* cop) const;  // 0x506104
    bool SetPursuitCop(CCopPed* cop);            // 0x506868
    void RemovePursuitCop(CCopPed* cop);         // 0x506A80
    bool IsInPursuit(CCopPed* cop);              // 0x506B58
    void RemoveExcessPursuitCops();              // 0x506BDC
    int32 WorkOutPolicePresence(CVector pos, float radius);
    // 0x50535C
    static void UpdateEachFrame();  // 0x506DE4
    bool IsClosestCop(CPed* ped, const int32 num) const;  // 0x506600
    static bool CanCopJoinPursuit(CCopPed* cop,
                                  const uint8 maxCops,
                                  CCopPed** cops,
                                  uint8& numCops);  // 0x5062A0
    static CCopPed* ComputePursuitCopToDisplace(
        CCopPed* cop, CCopPed** cops);  // 0x506418
    static void RemovePursuitCop(CCopPed* cop, CCopPed** cops,
                                 uint8& numCops);  // 0x50654C
};
VALIDATE_SIZE(CWanted, 0x3A0);
VALIDATE_OFFSET(CWanted, m_nWantedLevelBeforeParole, 0x4);
VALIDATE_OFFSET(CWanted, m_LastTimeWantedDecreased, 0x8);
VALIDATE_OFFSET(CWanted, m_TimeOfParole, 0x10);
VALIDATE_OFFSET(CWanted, m_fMultiplier, 0x14);
VALIDATE_OFFSET(CWanted, m_nCopsInPursuit, 0x18);
VALIDATE_OFFSET(CWanted, m_nChanceOnRoadBlock, 0x1C);
VALIDATE_OFFSET(CWanted, current_chase_time, 0x20);
VALIDATE_OFFSET(CWanted, m_bTimeCounting, 0x28);
VALIDATE_OFFSET(CWanted, m_WantedLevel, 0x2C);
VALIDATE_OFFSET(CWanted, m_WantedLevelBeforeParole, 0x30);
VALIDATE_OFFSET(CWanted, CrimesBeingQd, 0x38);
VALIDATE_OFFSET(CWanted, m_pCopsInPursuit, 0x2B8);
VALIDATE_OFFSET(CWanted, m_PoliceScannerAudioEntity, 0x308);
VALIDATE_OFFSET(CWanted, m_bStoredPoliceBackOff, 0x398);
