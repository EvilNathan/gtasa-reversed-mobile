#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CPedDebugVisualiser — original in Peds/PedDebugVisualiser.cpp
// (DWARF decl PedDebugVisualiser.h:48, size 0x01: no instance
// members, no vtable; the methods are non-static but ignore
// `this`). All 15 ledger symbols reimplemented in
// PedDebugVisualiser.cpp from the arm64 disassembly at
// 0x5A5878..0x5A5EB8 of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Most of the debug drawing is compiled out of this build
// (TERAMATI): six methods are a bare `ret`, and the others keep
// only their setup computations and external calls, discarding
// every result. Those quirks are preserved as-is.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/World.h (CPtrList/CSector/CRepeatSector/CWorld),
//   Core/Camera.h (CCamera/TheCamera), HUD/Font.h (CFont/CRGBA),
//   Renderer/Sprite.h (CSprite), ModelInfo/ModelInfo.h
//   (CModelInfo/C2dEffect), ModelInfo/BaseModelInfo.h
//   (CBaseModelInfo), Peds/PedAttractorManager.h
//   (ms_fSearchDistance) and Objects/Object.h (CObject flags)
//   cannot be included together with Peds/Ped.h (redefinition
//   of CPtrNode etc., TERAMATI by probe compile), so the .cpp
//   reaches those externals through asm labels and reads the
//   few fields it needs by their TERAMATI offsets.

class CPed;
class CPtrList; // Core/World.h (layout: head node ptr at +0x00)

class CPedDebugVisualiser {
public:
    // Statics (TERAMATI: adjacent in .bss, nDisplayDebugInfo
    // at 0xC89BF8, m_textDisplayFlags at 0xC89BF9).
    static uint8 nDisplayDebugInfo; // PedDebugVisualiser.h:54

    // CTextDisplayFlags (PedDebugVisualiser.h:94, size 0x04).
    class CTextDisplayFlags {
    public:
        bool m_bDisplayAnimList;    // 0x00
        bool m_bDisplayTasks;       // 0x01
        bool m_bDisplayPersonality; // 0x02
        bool m_bDisplayMoveState;   // 0x03

        CTextDisplayFlags(); // C1/C2 0x5A5EB0, zeroes all four
    };

    static CTextDisplayFlags m_textDisplayFlags; // h:106

    // If the world viewer is not in use, calls
    // FindPlayerPed(-1) and discards the result; the ped loop
    // itself is compiled out (TERAMATI 0x5A5878).
    void VisualisePedsNearPlayer(); // 0x5A5878
    // Walks the building lists of the sectors and the object
    // lists of the repeat sectors overlapped by the ped
    // position +/- CPedAttractorManager::ms_fSearchDistance.
    // The ped argument is only used for its position here and
    // not passed on in any observable way (the original does
    // not even load the register for the inner call).
    void VisualiseNearbyAttractors(const CPed& ped) const; // 0x5A5894
    void VisualiseAttractorsInPtrList(CPtrList& list,
                                      const CPed& ped) const; // 0x5A59FC
    // Empty in this build (bare ret, TERAMATI).
    void VisualiseOneAttractor(const CVector& pos,
                               const CVector& v1, const CVector& v2,
                               const CVector& v3) const; // 0x5A5B94
    void SetRenderStates(); // 0x5A5B98
    // Within 30 units of the camera: projects ped pos + 2z,
    // sets the font scale from the projected height and
    // fetches the ped's active task, discarding it; no text
    // is printed in this build (TERAMATI 0x5A5CDC).
    void VisualiseText(const CPed& ped) const; // 0x5A5CDC
    // Empty in this build (bare ret, TERAMATI).
    void VisualiseTextViaMenu(const CPed& ped) const; // 0x5A5DD4
    // Computes bounding-box corners and centre at the ped's z
    // and discards both (TERAMATI 0x5A5DD8).
    void VisualiseBoundingVolumes(CPed& ped) const; // 0x5A5DD8
    // Computes the player's hit side and the entity dirs for
    // the ped, or for its vehicle when it is in one, and
    // discards both (TERAMATI 0x5A5E40).
    void VisualiseHitSidesToPlayer(CPed& ped) const; // 0x5A5E40
    // Empty in this build (bare ret, TERAMATI).
    void VisualiseEvents(const CPed& ped) const;   // 0x5A5EA0
    void VisualiseTasks(const CPed& ped) const;    // 0x5A5EA4
    void VisualiseFOV(const CPed& ped) const;      // 0x5A5EA8
    void VisualisePosition(const CPed& ped) const; // 0x5A5EAC
};

VALIDATE_SIZE(CPedDebugVisualiser, 0x1);
VALIDATE_SIZE(CPedDebugVisualiser::CTextDisplayFlags, 0x4);
VALIDATE_OFFSET(CPedDebugVisualiser::CTextDisplayFlags,
                m_bDisplayAnimList, 0x0);
VALIDATE_OFFSET(CPedDebugVisualiser::CTextDisplayFlags,
                m_bDisplayTasks, 0x1);
VALIDATE_OFFSET(CPedDebugVisualiser::CTextDisplayFlags,
                m_bDisplayPersonality, 0x2);
VALIDATE_OFFSET(CPedDebugVisualiser::CTextDisplayFlags,
                m_bDisplayMoveState, 0x3);
