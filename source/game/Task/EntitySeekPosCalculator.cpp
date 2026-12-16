// CEntitySeekPosCalculator::ComputeEntitySeekPos
// reimplementation from the arm64 disassembly of the locked
// target build (0x58DF18, 4 bytes, weak symbol). Status:
// reversed, NOT verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The whole original body is one instruction:
//
//     58df18: ret
//
// So the base class computes nothing: `this`, the ped and the
// entity are never read, and outSeekPos is left exactly as the
// caller passed it (not zeroed, not set to the entity
// position). That is the quirk to keep — a "helpful" default
// such as copying the entity position would change behaviour
// for every caller that relies on the untouched vector, and
// the real seek positions come from subclass overrides
// (CEntitySeekPosCalculatorStandard, ...XYOffset, ...), which
// are separate classes not reversed here.

#include "EntitySeekPosCalculator.h"

void CEntitySeekPosCalculator::ComputeEntitySeekPos(
    const CPed& /*ped*/, const CEntity& /*entity*/,
    CVector& /*outSeekPos*/) const {}
