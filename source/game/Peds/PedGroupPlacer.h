#pragma once

#include "../../core/Types.h"
#include "PedType.h" // ePedType

// CPedGroupPlacer — original in Peds/PedGroup.cpp, decl
// Peds/PedGroup.h:524 (DWARF, size 0x01: no instance
// members, only the two static const gang sizes and const
// methods). All 4 ledger rows reimplemented in
// PedGroupPlacer.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Population.cpp carries a placeholder CPedGroupPlacer
//   (non-const statics, PlaceGroup returning void); DWARF
//   says static const int and bool returns. Merge it into
//   this header at dedupe.
// - ComputeRandomisedGangSize (PedGroup.h:536, static int)
//   has a DWARF declaration but no ledger/nm symbol: it is
//   inlined at its call sites (the min + randFrac*(max-min)
//   formula TERAMATI in CPopulation). Not declared here;
//   its standalone body is BELUM TERBUKTI.
// - The ctor/dtor (PedGroup.h:531-532) likewise have no
//   symbol; defaulted here (INFERENSI inline-empty).
// - The last parameter of every Place* function is never
//   read by the three worker bodies (TERAMATI); only
//   PlaceGroup dispatches on it. Its name/type beyond int32
//   (an enum in the original header, INFERENSI) is BELUM
//   TERBUKTI, as are the other parameter names.

class CVector;

class CPedGroupPlacer {
public:
    static const int32 ms_minGangSize; // 0x75D674, = 1
    static const int32 ms_maxGangSize; // 0x75D678, = 5

    CPedGroupPlacer() = default;
    ~CPedGroupPlacer() = default;

    // Ledger symbols in address order. Mode dispatch
    // (TERAMATI): 0/1 formation, 2/3 chat, 5 random,
    // anything else (incl. 4 and negatives) returns false.
    bool PlaceGroup(ePedType type, int32 num,
                    const CVector& pos, int32 mode) const;
    // 0x5B2D38
    bool PlaceFormationGroup(ePedType type, int32 num,
                             const CVector& pos,
                             int32 mode) const; // 0x5B2D64
    bool PlaceChatGroup(ePedType type, int32 num,
                        const CVector& pos,
                        int32 mode) const; // 0x5B32B8
    bool PlaceRandomGroup(ePedType type, int32 num,
                          const CVector& pos,
                          int32 mode) const; // 0x5B39C8
};

VALIDATE_SIZE(CPedGroupPlacer, 0x1);
