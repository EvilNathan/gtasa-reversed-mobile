#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D (canonical)

// CFollowLeaderOffSets — original in Task/TaskSeekEntity.cpp
// (DWARF decl Task/TaskSeekEntity.h:823, size 0x84; ctor decl
// :920, def TaskSeekEntity.cpp:116). Both ledger symbols
// (C1/C2, same address 0x662940, 116 bytes) reimplemented in
// FollowLeaderOffSets.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF TERAMATI): m_offsets CVector2D[8] at 0x00
// (:915), m_movingOffsets CVector2D[8] at 0x40 (:916),
// m_fScale float at 0x80 (:918). No vptr, no padding: the
// ctor writes every byte 0x00..0x83 and calls nothing.
//
// The unnamed index enum below is DWARF TERAMATI
// (TaskSeekEntity.h:829). Quirk kept: the ctor's standing
// offsets at index 1/2 are (1,1)/(0,1), i.e. CENTRE_FRONT
// and RIGHT_FRONT hold each other's expected values; every
// other index matches its name. Do not "fix" the order —
// callers (and GetOffSet's row/col mapping, inline-only)
// were built around the table as written.
//
// GetOffSet/GetMovingOffSet/GetScale and the dtor are
// declared in DWARF (:842/:901/:906/:911/:921) but have no
// ledger/out-of-line symbol in the locked build (inline-only,
// TERAMATI via nm); they are not declared here, as this task
// covers only the ctor rows. Their bodies are BELUM TERBUKTI
// from this class alone.
//
// Integration conflict (do not edit those files from here;
// dedupe when integrating): TaskComplexFollowLeaderInFormation.h
// still defines a minimal CFollowLeaderOffSets (nested
// CVector2D, no ctor) for its ms_offsets declaration — do not
// include both headers in one TU; replace that minimal
// definition with an include of this header. There is no
// Task/TaskSeekEntity.h in the repo yet. ms_offsets itself
// (CTaskComplexFollowLeaderInFormation::ms_offsets, BSS
// 0xC9F594) is defined nowhere in the repo yet and is NOT
// defined here: it is another class's static, not one of
// this class's ledger rows.

class CFollowLeaderOffSets {
public:
    enum {
        LEFT_FRONT = 0,
        CENTRE_FRONT = 1,
        RIGHT_FRONT = 2,
        LEFT_CENTRE = 3,
        RIGHT_CENTRE = 4,
        LEFT_REAR = 5,
        CENTRE_REAR = 6,
        RIGHT_REAR = 7,
        MAX_NUM_OFFSETS = 8
    };

    CFollowLeaderOffSets(); // 0x662940 (C1/C2)

    // Private in the original (INFERENSI: DWARF gives no
    // accessibility for the members, the class default);
    // public here like CVector2D/CRange2D so VALIDATE_OFFSET
    // and existing repo callers can name them. Layout and
    // mangling unaffected.
    CVector2D m_offsets[MAX_NUM_OFFSETS];       // 0x00
    CVector2D m_movingOffsets[MAX_NUM_OFFSETS]; // 0x40
    float m_fScale;                             // 0x80
};
VALIDATE_SIZE(CFollowLeaderOffSets, 0x84);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_offsets, 0x0);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_movingOffsets, 0x40);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_fScale, 0x80);
