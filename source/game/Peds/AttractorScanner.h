#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "PedAttractor.h"    // C2dEffect, CEntity (canonical)
#include "../Task/TaskComplexFollowNodeRoute.h" // CTaskTimer

// CAttractorScanner -- original in Peds/PedIntelligence.cpp
// (DWARF decl PedIntelligence.h:194, size 0xE8). All 11 ledger
// rows (9 unique bodies; C1/C2 ctor and D1/D2 dtor share bodies)
// are reimplemented in AttractorScanner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The scanner keeps, per attractor subtype 0..9 (the
// C2dEffect ped-queue attr m_type at effect+0x34, TERAMATI),
// the nearest effect/entity seen in the last scan and its
// squared distance. Slots 4 and 7 start from
// CPedAttractorManager::ms_fSearchDistance^2, the rest from
// 25 (5^2) (TERAMATI in ctor/Clear). It lives inside
// CEventScanner at +0x20 in the original (INFERENSI from
// PedIntelligence.cpp's inlined Clear writes).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - C2dEffect/CEntity come from PedAttractor.h;
//   PedAttractorManager.h and ModelInfo/ModelInfo.h carry
//   duplicate C2dEffect definitions and must not be included
//   in the same TU. CPedAttractorManager is therefore reached
//   through asm-labelled externals in the .cpp.
// - CTaskTimer comes from TaskComplexFollowNodeRoute.h;
//   TaskSimpleCarDrive.h/TaskSimpleInAir.h carry duplicates.
// - CPtrList/CWorld sector arrays come from Core/World.h in
//   the .cpp only; CPed is forward-declared and its fields are
//   reached by raw offset (each offset noted in the .cpp).
// - The DWARF inline-only methods Activate/DeActivate/
//   IsActivated/Pause/SetEffectInUse/GetEffectInUse/GetTimer
//   emitted no ledger symbol and are not declared here; their
//   exact bodies are BELUM TERBUKTI from this batch.
// - DWARF gives no accessibility for the data members (private
//   by default) and for ScanForAttractorsInPtrList/AddEffect/
//   GetNearestAttractorInRange/GetNearestPedNotUsingAttractor;
//   everything is public here for the host tests. Access does
//   not affect ABI/mangling.

class CPed;
class CPtrList;

class CAttractorScanner {
public:
    // Statics (DWARF decl lines 198-199; values TERAMATI from
    // .rodata 0x75D748/0x75D74C of the locked build).
    static const int32 ms_iScanPeriod;  // 1500
    static const int32 ms_iScanLatency; // 3000

    bool m_bActivated;               // 0x00
    uint8 m_pad01[3];                // 0x01
    CTaskTimer m_timer;              // 0x04
    C2dEffect* m_pPreviousEffect;    // 0x10
    CEntity* m_pPreviousEntity;      // 0x18
    CEntity* m_entities[10];         // 0x20
    C2dEffect* m_effects[10];        // 0x70
    float m_minDistanceSquared[10];  // 0xC0

    CAttractorScanner();  // 0x5B66B0 C1/C2
    ~CAttractorScanner(); // 0x5B677C D1/D2, empty (ret)

    // 0x5B6780. Timer-gated sector + scripted-effect scan; on
    // a new nearest attractor queues a CEventAttractor (or the
    // scripted variant for subtype 7) on the ped.
    void ScanForAttractorsInRange(const CPed& ped);

    // 0x5B6728. Resets entities/effects/distances only;
    // m_bActivated, m_timer and the previous pair survive
    // (quirk TERAMATI).
    void Clear();

    // 0x5B7298. Static (no this in DWARF/disassembly).
    // modelIndex -1 matches any model; scriptName nullptr
    // matches any name; excludeEffect is skipped. The range
    // only bounds FindObjectsInRange; the best-distance
    // accumulator starts at 1e8, not range^2 (quirk TERAMATI).
    static bool GetClosestAttractorOfType(
        const CVector& pos, float range, int32 modelIndex,
        int32 attractorType, const char* scriptName,
        bool checkEmptySlot, const C2dEffect* excludeEffect,
        C2dEffect*& outEffect, CEntity*& outEntity);

    // 0x5B6BDC.
    void ScanForAttractorsInPtrList(CPtrList& list,
                                    const CPed& ped);
    // 0x5B6CCC. Subtype index is unchecked (quirk TERAMATI).
    void AddEffect(C2dEffect* effect, CEntity* entity,
                   const CPed& ped);
    // 0x5B6EB0. Slot 4 wins unconditionally when its entity
    // is non-null, even if its effect is null (quirk TERAMATI).
    void GetNearestAttractorInRange(C2dEffect*& outEffect,
                                    CEntity*& outEntity) const;
    // 0x5B7040. Static (no this in DWARF/disassembly).
    static CPed* GetNearestPedNotUsingAttractor(
        const C2dEffect& effect);
};

VALIDATE_SIZE(CAttractorScanner, 0xE8);
VALIDATE_OFFSET(CAttractorScanner, m_bActivated, 0x0);
VALIDATE_OFFSET(CAttractorScanner, m_timer, 0x4);
VALIDATE_OFFSET(CAttractorScanner, m_pPreviousEffect, 0x10);
VALIDATE_OFFSET(CAttractorScanner, m_pPreviousEntity, 0x18);
VALIDATE_OFFSET(CAttractorScanner, m_entities, 0x20);
VALIDATE_OFFSET(CAttractorScanner, m_effects, 0x70);
VALIDATE_OFFSET(CAttractorScanner, m_minDistanceSquared, 0xC0);
