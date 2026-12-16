#include "Checkpoints.h"

#include <cmath>
#include <cstdint>

// Reimplemented from arm64 disassembly of the locked target build:
//   Init 0x6E4424, Update 0x6E4D78, Render 0x6E5A30,
//   Shutdown 0x6E87C8, UpdatePos 0x6E87CC, SetHeading 0x6E8838,
//   PlaceMarker 0x6E88C8, DeleteCP 0x6E8B30.
// Externals (TERAMATI via PLT/GOT relocations):
//   FindPlayerCoors(int) 0x4EFEA8 (CVector by value),
//   FindPlayerCentreOfWorld(int) 0x4F0480 (returns CVector*;
//   CarCtrl.cpp/Population.cpp declare a CVector return, wrong),
//   CVector::Normalise 0x5390C8 (already reversed),
//   CCheckpoint::Render 0x6E8314 (unmapped, separate class),
//   RwRenderStateSet(RwRenderState, void*) 0x27D668 (RwBool
//   return, ignored here; Automobile.h declares an int32-state
//   overload with a different mangling), cosf/sinf@LIBC.
// No light canonical header declares the FindPlayer*/Rw*
// functions, so they are declared locally with the original
// signatures (same declarations as Automobile.h:328 / Bike.h:301
// where those exist).
//
// Quirks kept (TERAMATI):
// - NumActiveCPts is never incremented/decremented (Init only).
// - Update dispatches on m_nType for all 32 slots, used or not.
// - UpdatePos/SetHeading match on identifier only (no used
//   check), first match only; DeleteCP deletes every match.
// - PlaceMarker leaves m_rotFlag/m_multiSize untouched, reuses
//   a used slot with the same id (converting type 3/5->6, 7->8
//   when within 2.0 of the player, sampled via 4 separate
//   FindPlayerCoors(-1) calls), else takes the first type-257
//   slot, else evicts the slot with the largest m_fCameraRange
//   exceeding the new marker's 2D distance from
//   FindPlayerCentreOfWorld(0), else returns nullptr.
// - Type 5 Update assigns m_multiSize = +/-0.1 (not +=) and adds
//   it to every m_pointDir component before Normalise; the type
//   is then re-read and re-dispatched (8/7/6 checks follow).
// - NaN comparisons follow the original branch directions
//   (b.le/b.ge/b.lt fall-throughs), noted per site below.

CVector FindPlayerCoors(int32 player);
CVector* FindPlayerCentreOfWorld(int32 player);
int32 RwRenderStateSet(RwRenderState state, void* value);

CCheckpoint CCheckpoints::m_aCheckPtArray[32];
int32 CCheckpoints::NumActiveCPts;

namespace {

// Shared rotFlag flip for Update types 5/6/7: above hi the flag
// clears, below lo it sets; returns the direction index. NaN
// multiSize clears the flag (b.le not taken) and selects the
// negative step (b.ge/b.lt fall-through).
bool RotDirection(CCheckpoint& cp, float multi, float hi, float lo) {
    if (!(multi <= hi) && cp.m_rotFlag)
        cp.m_rotFlag = false;
    if (multi < lo) {
        if (!cp.m_rotFlag)
            cp.m_rotFlag = true;
        return true;
    }
    return cp.m_rotFlag;
}

// 2D squared distance, fmadd order dx*dx + dy*dy (fabs first in
// Update; squaring makes it bit-identical except NaN payloads).
float Dist2D2(float dx, float dy) {
    return std::fma(dx, dx, dy * dy);
}

} // namespace

// 0x6E4424.
void CCheckpoints::Init() {
    for (CCheckpoint& cp : m_aCheckPtArray) {
        cp.m_nType = 257;
        cp.m_bIsUsed = false;
        cp.m_rotFlag = true;
        cp.m_nIdentifier = 0;
        cp.rwColour = RwRGBA{255, 255, 255, 255};
        cp.m_nPulsePeriod = 1024;
        cp.m_nRotateRate = 5;
        cp.m_pos = CVector(0.0f, 0.0f, 0.0f);
        cp.m_pointDir = CVector(0.0f, 0.0f, 0.0f);
        cp.m_fPulseFraction = 0.25f; // rodata 0x764D70
        cp.m_fSize = 1.0f;
        cp.m_fCameraRange = 0.0f;
        cp.m_multiSize = 0.0f;
    }
    NumActiveCPts = 0;
}

// 0x6E87C8. Single ret.
void CCheckpoints::Shutdown() {}

// 0x6E4D78.
void CCheckpoints::Update() {
    const CVector player = FindPlayerCoors(-1);
    const float playerZMinus = player.z - 0.75f;
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_nType == 5) {
            const float step =
                RotDirection(cp, cp.m_multiSize, 0.5f, -0.5f)
                    ? 0.1f
                    : -0.1f; // table 0x764DB0
            cp.m_multiSize = step;
            cp.m_pointDir.x += step;
            cp.m_pointDir.y += step;
            cp.m_pointDir.z += step;
            cp.m_pointDir.Normalise();
            // fall through: type re-read below (TERAMATI)
        }
        // Common tail for types 8 and 7-turned-8.
        auto type8Tail = [&]() {
            const float dist2 = Dist2D2(
                std::fabs(player.x - cp.m_pos.x),
                std::fabs(player.y - cp.m_pos.y));
            if (!(dist2 <= cp.m_fSize * cp.m_fSize)) { // NaN converts
                cp.m_nType = 7;
                cp.m_rotFlag = true;
                cp.m_multiSize = 0.02f;
            }
            if (!(cp.m_pos.z <= playerZMinus)) // NaN adds
                cp.m_pos.z += cp.m_multiSize;
        };
        if (cp.m_nType == 8) {
            type8Tail();
        } else if (cp.m_nType == 7) {
            const float dist2 = Dist2D2(
                std::fabs(player.x - cp.m_pos.x),
                std::fabs(player.y - cp.m_pos.y));
            if (dist2 <= cp.m_fSize * cp.m_fSize) {
                cp.m_nType = 8;
                cp.m_multiSize = -0.1f;
                type8Tail();
            } else { // NaN lands here (b.le not taken)
                const float step =
                    RotDirection(cp, cp.m_multiSize, 0.2f, -0.2f)
                        ? 0.02f
                        : -0.02f; // table 0x764DB8
                cp.m_multiSize += step;
                cp.m_pos.z += cp.m_multiSize;
            }
        } else if (cp.m_nType == 6) {
            const float step =
                RotDirection(cp, cp.m_multiSize, 0.75f, 0.0f)
                    ? 0.01f
                    : -0.01f; // table 0x764DC0
            cp.m_multiSize += step;
            if (cp.m_multiSize < 0.0f) // NaN keeps type (b.ge)
                cp.m_nType = 257;
        }
    }
}

// 0x6E5A30. Tail-calls RwRenderStateSet(cullMode, 2).
void CCheckpoints::Render() {
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_bIsUsed)
            cp.Render();
    }
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void*>(
                         static_cast<std::uintptr_t>(2)));
}

// 0x6E87CC.
void CCheckpoints::UpdatePos(uint32 id, CVector& pos) {
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_nIdentifier != id)
            continue;
        cp.m_pos.x = pos.x;
        cp.m_pos.y = pos.y;
        if (cp.m_nType == 8) {
            // z untouched
        } else if (cp.m_nType == 7) {
            cp.m_pos.z = pos.z + cp.m_multiSize;
        } else {
            cp.m_pos.z = pos.z;
        }
        return;
    }
}

// 0x6E8838. angle = heading * pi / 180 (rodata 0x70C190/0x70C0DC);
// pointDir = (cos, sin, z-untouched) then Normalise.
void CCheckpoints::SetHeading(uint32 id, float heading) {
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_nIdentifier != id)
            continue;
        const float angle = heading * 3.14159265358979323846f / 180.0f;
        cp.m_pointDir.x = std::cos(angle);
        cp.m_pointDir.y = std::sin(angle);
        cp.m_pointDir.Normalise();
        return;
    }
}

// 0x6E88C8.
CCheckpoint* CCheckpoints::PlaceMarker(uint32 id, uint16 type,
                                       CVector& pos, CVector& pointTo,
                                       float size, uint8 r, uint8 g,
                                       uint8 b, uint8 a,
                                       uint16 pulsePeriod,
                                       float pulseFraction,
                                       int16 rotateRate) {
    const CVector* centre = FindPlayerCentreOfWorld(0);
    const float cameraRange = std::sqrt(
        Dist2D2(pos.x - centre->x, pos.y - centre->y));

    CCheckpoint* slot = nullptr;
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_bIsUsed && cp.m_nIdentifier == id) {
            slot = &cp;
            break;
        }
    }
    if (slot) {
        // Types 3/5/7 near the player convert to 6/6/8. The
        // original samples FindPlayerCoors(-1) four times and
        // mixes components (x, x, y, y); kept as-is.
        if (type <= 7 && (1u << type) & 0xA8u) {
            const float dx1 = pos.x - FindPlayerCoors(-1).x;
            const float dx2 = pos.x - FindPlayerCoors(-1).x;
            const float dy1 = pos.y - FindPlayerCoors(-1).y;
            const float dy2 = pos.y - FindPlayerCoors(-1).y;
            const float dist =
                std::sqrt(std::fma(dx1, dx2, dy1 * dy2));
            if (!(dist >= 2.0f)) // NaN converts (b.ge not taken)
                type = (type == 7) ? 8 : 6;
        }
    } else {
        for (CCheckpoint& cp : m_aCheckPtArray) {
            if (cp.m_nType == 257) {
                slot = &cp;
                break;
            }
        }
        if (!slot) {
            // Evict the largest m_fCameraRange that exceeds the
            // new distance; ties keep the earlier slot. NaN
            // ranges win (b.ge/b.le fall-throughs).
            for (CCheckpoint& cp : m_aCheckPtArray) {
                if (cameraRange >= cp.m_fCameraRange)
                    continue;
                if (slot && cp.m_fCameraRange <= slot->m_fCameraRange)
                    continue;
                slot = &cp;
            }
            if (!slot)
                return nullptr;
            slot->m_nType = 257; // redundant, overwritten below
        }
    }

    slot->m_fSize = size;
    slot->m_fCameraRange = cameraRange;
    slot->rwColour = RwRGBA{r, g, b, a};
    slot->m_nRotateRate = rotateRate;
    slot->m_pos = pos;
    slot->m_pointDir = pointTo;
    slot->m_fPulseFraction = pulseFraction;
    slot->m_nIdentifier = id;
    slot->m_nType = type;
    slot->m_bIsUsed = true;
    slot->m_nPulsePeriod = pulsePeriod;
    slot->m_pointDir.x -= slot->m_pos.x;
    slot->m_pointDir.y -= slot->m_pos.y;
    slot->m_pointDir.z -= slot->m_pos.z;
    slot->m_pointDir.Normalise();
    return slot;
}

// 0x6E8B30. Deletes every match; NumActiveCPts untouched.
void CCheckpoints::DeleteCP(uint32 id, uint16 type) {
    for (CCheckpoint& cp : m_aCheckPtArray) {
        if (cp.m_bIsUsed && cp.m_nIdentifier == id &&
            cp.m_nType == type) {
            cp.m_bIsUsed = false;
            cp.m_nType = 257;
            cp.m_nIdentifier = 0;
        }
    }
}
