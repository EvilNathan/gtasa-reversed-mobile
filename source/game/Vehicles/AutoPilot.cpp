// CAutoPilot::ModifySpeed / RemoveOnePathNode — original in
// Control/autopilot.cpp (DWARF decl autopilot.cpp:26 for
// ModifySpeed). Reimplemented from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked otherwise.

#include "AutoPilot.h"

#include <cmath>

#include "../Control/Curves.h" // CCurves::CalcSpeedScaleFactor
#include "../Core/Timer.h"     // CTimer::m_snTimeInMilliseconds

// CCarPathLink (Control/pathfind.h:343, size 0xE, DWARF via
// Core/PathFind.h). Local copy because PathFind.h cannot be
// included with Vehicle.h (see AutoPilot.h); the member name
// gives OneWayLaneOffset its original mangled symbol
// _ZN12CCarPathLink16OneWayLaneOffsetEv (0x3E0074, reversed
// in Core/PathFind.cpp).
struct CCarPathLink {
    int16 CoorsX;     // 0x00, world units * 8
    int16 CoorsY;     // 0x02
    CNodeAddress Node1; // 0x04, unused here
    int8 DirXb;       // 0x08, direction * 100
    int8 DirYb;       // 0x09
    uint8 Width;      // 0x0A
    uint8 LanesTo : 3;   // 0x0B bits 0..2
    uint8 LanesFro : 3;  //      bits 3..5
    uint8 m_padBits : 2; //      bits 6..7
    uint8 m_pad[2];      // 0x0C
    float OneWayLaneOffset(); // 0x3E0074
};
VALIDATE_SIZE(CCarPathLink, 0xE);
VALIDATE_OFFSET(CCarPathLink, DirXb, 0x8);
VALIDATE_OFFSET(CCarPathLink, Width, 0xA);

// ThePaths (CPathFind, 0x9869C0, size 0x4CA8) by its original
// C symbol; only pNodes (+0x1008) and pLinks (+0x1248), each
// void*/CCarPathLink* [72], are touched here (TERAMATI).
extern char ThePathsRaw[] asm("ThePaths");

static void* PathNodes(uint32 region) {
    return *reinterpret_cast<void**>(ThePathsRaw + 0x1008 +
                                     region * sizeof(void*));
}
static CCarPathLink* PathLinks(uint32 region) {
    return *reinterpret_cast<CCarPathLink**>(
        ThePathsRaw + 0x1248 + region * sizeof(void*));
}

// 0x3A68F0. Sets ActualSpeed (floored at 0.01) and rescales
// the link traversal timing so the fraction already travelled
// is preserved at the new speed: the new duration is
// (1000 / ActualSpeed) * CalcSpeedScaleFactor over the
// lane-offset link endpoints, and TimeToLeaveLink is backed
// out from now by the travelled fraction of the new duration.
//
// Quirks preserved (TERAMATI):
// - The loaded-region guard tests pNodes[region], not
//   pLinks[region]; if nodes are loaded but links are not,
//   the link dereference below faults exactly as in the
//   original. Region is Address >> 10 with no mask and no
//   empty-address check (0xFFFF reads region 63, index 1023).
// - ActualSpeed is stored before the guard, so it updates
//   even when the timing rescale is skipped. fmaxnm semantics:
//   a NaN speed becomes 0.01 (fmaxf matches).
// - The travelled fraction is not clamped and divides by the
//   old TimeToGetToNextLink, so a zero/negative old duration
//   yields inf/NaN/negative fractions that flow into the
//   final truncation. Elapsed time is unsigned 32-bit
//   (now - TimeToLeaveLink wraps, then ucvtf).
// - Endpoint Y is dirX*lane - CoorsY*0.125 (negated base Y,
//   same pattern as CCarCtrl::UpdateCarOnRails); Z is 0.
// - Both results truncate toward zero (fcvtzs). Out-of-range
//   or NaN inputs saturate in the original instruction; the
//   C++ cast is UB there instead (BELUM TERBUKTI on device).
void CAutoPilot::ModifySpeed(float speed) {
    ActualSpeed = std::fmax(speed, 0.01f);

    const uint32 oldRegion = OldLink.Address >> 10;
    if (!PathNodes(oldRegion))
        return;
    const uint32 newRegion = NewLink.Address >> 10;
    if (!PathNodes(newRegion))
        return;

    CCarPathLink* oldLink =
        PathLinks(oldRegion) + (OldLink.Address & 0x3FF);
    CCarPathLink* newLink =
        PathLinks(newRegion) + (NewLink.Address & 0x3FF);

    const float fraction =
        static_cast<float>(CTimer::m_snTimeInMilliseconds -
                           static_cast<uint32>(TimeToLeaveLink)) /
        static_cast<float>(TimeToGetToNextLink);

    const float invertOld = InvertDirOldLink;
    const float invertNew = InvertDirNewLink;
    const float laneOld =
        (oldLink->OneWayLaneOffset() + OldLane) * 5.4f;
    const float laneNew =
        (newLink->OneWayLaneOffset() + NewLane) * 5.4f;

    const CVector pointOld(
        oldLink->CoorsX * 0.125f +
            oldLink->DirYb * 0.01f * invertOld * laneOld,
        oldLink->DirXb * 0.01f * invertOld * laneOld -
            oldLink->CoorsY * 0.125f,
        0.0f);
    const CVector pointNew(
        newLink->CoorsX * 0.125f +
            newLink->DirYb * 0.01f * invertNew * laneNew,
        newLink->DirXb * 0.01f * invertNew * laneNew -
            newLink->CoorsY * 0.125f,
        0.0f);

    TimeToGetToNextLink = static_cast<int32>(
        (1000.0f / ActualSpeed) *
        CCurves::CalcSpeedScaleFactor(
            pointOld, pointNew, oldLink->DirXb * 0.01f * invertOld,
            oldLink->DirYb * 0.01f * invertOld,
            newLink->DirXb * 0.01f * invertNew,
            newLink->DirYb * 0.01f * invertNew));
    // Original is a single fmsub: now - fraction * newDuration.
    TimeToLeaveLink = static_cast<int32>(
        static_cast<float>(CTimer::m_snTimeInMilliseconds) -
        fraction * static_cast<float>(TimeToGetToNextLink));
}

// 0x3A6B68. Drops the first queued path node: decrements
// NumPathNodes and shifts the list down by one. Quirks
// (TERAMATI): the decrement happens even when the count is
// already <= 0 (0 becomes -1, no shift); the vacated last
// slot is not cleared; the count is re-read on every loop
// iteration and the index is int16, so a count above the
// 8-entry list shifts past the array exactly as the original
// does. The int16 decrement wraps (via uint16 here to avoid
// signed-overflow UB; same stored bits).
void CAutoPilotRemoveOnePathNode(CAutoPilot* self) {
    self->NumPathNodes = static_cast<int16>(
        static_cast<uint16>(self->NumPathNodes) - 1);
    if (self->NumPathNodes < 1)
        return;
    for (int16 i = 0; i < self->NumPathNodes;
         i = static_cast<int16>(i + 1))
        self->aPathNodeList[i] = self->aPathNodeList[i + 1];
}
