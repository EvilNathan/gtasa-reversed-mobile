#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer;
                                        // CTask via TaskAttack.h

// CTaskComplexSunbathe — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:1651, size 0x50). All 14 ledger symbols
// reimplemented in TaskComplexSunbathe.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 417. Subtask types (TERAMATI): 202 pause (inline
// CTaskSimplePause), 418 timed "sunbathe" anim, 428 "start
// sunbathing", 429 "idle sunbathing", 430 "stop sunbathing"
// (CTaskSimpleRunAnim), 1302 = keep existing subtask / end.
// Anim groups: 47 for the timed anim, 48 for the others.
// Sunbathing only 10:00-17:59 and weather types
// {0,1,2,3,5,6,10,11,13,14,17,18} (CanSunbathe, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask from TaskAttack.h.
// - Peds/Population.cpp carries a local stand-in
//   CTaskComplexSunbathe (public CTask, wrong size 0x58) used
//   for CanSunbathe/ctor; replace with this header at dedupe.
// - CPed/CObject/CEvent/CAnimBlock are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline CTaskSimplePause gets
//   its vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CPed;
class CObject;
class CEvent;
class CAnimBlock;

class CTaskComplexSunbathe : public CTaskComplex {
public:
    enum eSunbatherType : int32 {
        SUNBATHER_MALE_1 = 0,
        SUNBATHER_MALE_2 = 1,
        SUNBATHER_FEMALE_1 = 2,
        SUNBATHER_FEMALE_2 = 3,
        SUNBATHER_FEMALE_3 = 4,
    };

    // Registers the towel reference and sets its
    // ObjectCreatedBy byte (+0x1A0) to 5; looks up the "beach"
    // and "sunbathe" anim blocks and their indices.
    // m_SunbatherType is NOT initialised here (quirk, TERAMATI;
    // CreateFirstSubTask sets it). Padding 0x1D..0x1F untouched.
    CTaskComplexSunbathe(CObject* towel, bool startStanding);
    // 0x5F3030 (C1/C2)
    // Cleans up the towel reference, sets its ObjectCreatedBy
    // to 3, releases any held anim-block refs (TERAMATI).
    ~CTaskComplexSunbathe() override; // 0x5F30E4 / D0 0x5F315C

    CTask* Clone() const override;     // 0x5FBE7C
    int32 GetTaskType() const override; // 0x5FBEB4, returns 417
    // Event types 2 and 3 are refused outright (TERAMATI;
    // names BELUM TERBUKTI); otherwise delegates to the
    // subtask (no null check) and sets m_bAborted on success.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F31DC
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F3270
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F3A64
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F3C7C

    static bool CanSunbathe(); // 0x5F3A1C
    // False only when the player ped is in a vehicle moving
    // faster than 0.2 (speed^2 > 0.04f) (TERAMATI; the name is
    // the original's, the reading is INFERENSI). Does not use
    // `this` (TERAMATI).
    bool ShouldLoadSunbatheAnims(); // 0x5F364C

public: // protected in the original (DWARF)
    bool m_bStartStanding;          // 0x18
    bool m_bBathing;                // 0x19
    bool m_bBeachAnimsReferenced;   // 0x1A
    bool m_bSunbatheAnimsReferenced; // 0x1B
    bool m_bAborted;                // 0x1C
    uint8 m_pad1D[3];               // 0x1D
    CTaskTimer m_BathingTimer;      // 0x20
    eSunbatherType m_SunbatherType; // 0x2C
    CAnimBlock* m_pBeachAnimBlock;    // 0x30
    CAnimBlock* m_pSunbatheAnimBlock; // 0x38
    int32 m_BeachAnimBlockIndex;      // 0x40
    int32 m_SunbatheAnimBlockIndex;   // 0x44
    CObject* m_pTowel;                // 0x48

    // Protected in the original (DWARF); public here like the
    // members below. ped is never dereferenced (TERAMATI).
    // Returns the current subtask when its type already
    // matches.
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5F36BC
};
VALIDATE_SIZE(CTaskComplexSunbathe, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSunbathe, m_bStartStanding, 0x18);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_bBathing, 0x19);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_bBeachAnimsReferenced,
                0x1A);
VALIDATE_OFFSET(CTaskComplexSunbathe,
                m_bSunbatheAnimsReferenced, 0x1B);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_bAborted, 0x1C);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_BathingTimer, 0x20);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_SunbatherType, 0x2C);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_pBeachAnimBlock, 0x30);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_pSunbatheAnimBlock,
                0x38);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_BeachAnimBlockIndex,
                0x40);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_SunbatheAnimBlockIndex,
                0x44);
VALIDATE_OFFSET(CTaskComplexSunbathe, m_pTowel, 0x48);
#pragma GCC diagnostic pop
