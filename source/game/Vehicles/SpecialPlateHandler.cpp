// CSpecialPlateHandler — reversed from arm64 disassembly of
// the locked target build (see SpecialPlateHandler.h).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked otherwise. The only
// external call is libc strcpy (PLT 0x22B850 -> GOT 0x846CD8,
// R_AARCH64_JUMP_SLOT strcpy@LIBC), unbounded in both uses.
#include "SpecialPlateHandler.h"

#include <cstring>

namespace {
// Slot addressing as raw 0x10-byte strides from `this`, as in
// the original: Add/Remove index without bounds checks, so
// out-of-range counts/indices address memory outside the
// 15-slot array (quirk preserved, not sanitized).
TSpecialPlate* Slot(CSpecialPlateHandler* self, int32 i) {
    return reinterpret_cast<TSpecialPlate*>(
        reinterpret_cast<char*>(self) + i * 0x10);
}
} // namespace

// 0x68F268 (132 bytes, fully unrolled): count = 0; every
// slot generatorIndex = -1 and plateText[0] = 0. Quirk: the
// remaining 11 plateText bytes per slot are left untouched.
void CSpecialPlateHandler::Init() {
    m_nSpecialPlates = 0;
    for (int32 i = 0; i < 15; i++) {
        m_aSpecialPlates[i].generatorIndex = -1;
        m_aSpecialPlates[i].plateText[0] = 0;
    }
}

// 0x68F2EC (420 bytes, scan fully unrolled): out[0] = 0
// first; if m_nSpecialPlates == 0 return -1. Otherwise scan
// ALL 15 slots (quirk: count is only tested against zero —
// a match beyond count, or with count negative, is still
// found; empty slots match a search for -1). First match:
// strcpy(out, plateText), return slot index. No match: -1,
// out stays empty.
int32 CSpecialPlateHandler::Find(int32 index, char* out) {
    out[0] = 0;
    if (m_nSpecialPlates == 0)
        return -1;
    for (int32 i = 0; i < 15; i++) {
        if (m_aSpecialPlates[i].generatorIndex == index) {
            std::strcpy(out, m_aSpecialPlates[i].plateText);
            return i;
        }
    }
    return -1;
}

// 0x68F490 (80 bytes): no-op only when m_nSpecialPlates ==
// 15 exactly (quirk: count > 15 or negative still writes,
// at slot[count], outside the array). Otherwise store index
// at slot[count], strcpy plate into its plateText
// (unbounded: >11 chars overruns into following slots),
// then count++. Count is reloaded from memory for the
// plate destination and again for the increment, as in the
// original (observable only if plate aliases the handler).
void CSpecialPlateHandler::Add(int32 index, char* plate) {
    if (m_nSpecialPlates == 15)
        return;
    Slot(this, m_nSpecialPlates)->generatorIndex = index;
    std::strcpy(Slot(this, m_nSpecialPlates)->plateText, plate);
    m_nSpecialPlates = m_nSpecialPlates + 1;
}

// 0x68F4E0 (68 bytes): index is a SLOT index (Find's return
// value), not a generator index. No-op if index < 0 or
// m_nSpecialPlates == 0. Otherwise clear slot[index]
// (generatorIndex = -1, plateText[0] = 0; rest untouched),
// then if count-1 > index copy the whole 16-byte last slot
// over slot[index] (swap-remove; the vacated last slot
// keeps its old contents), and count--. Quirks: no
// upper-bound check (index >= count still clears that slot
// and decrements count, no copy since count-1 <= index);
// negative count is not rejected either (only == 0 is).
// Count is reloaded before the final decrement, as in the
// original.
void CSpecialPlateHandler::Remove(int32 index) {
    if (index < 0)
        return;
    if (m_nSpecialPlates == 0)
        return;
    TSpecialPlate* slot = Slot(this, index);
    slot->generatorIndex = -1;
    slot->plateText[0] = 0;
    const int32 last = m_nSpecialPlates - 1;
    if (last > index)
        *slot = *Slot(this, last);
    m_nSpecialPlates = m_nSpecialPlates - 1;
}
