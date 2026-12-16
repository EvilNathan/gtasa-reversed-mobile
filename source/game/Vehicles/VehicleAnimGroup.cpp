// CVehicleAnimGroup — Vehicles/VehicleAnimGroupData.cpp in the
// original. All 3 ledger symbols reimplemented from the arm64
// disassembly at 0x6B6F24..0x6B70B8 of the locked target build.
// Status: reversed, NOT yet verified on device.
//
// The switches below are the compiler's jump tables read back
// (TERAMATI): GetGroup's table at .rodata 0x762B70 holds a float
// exponent per anim 355..390 and the mask is literally
// (int32)exp2f(exponent) — kept as exp2f, not 1<<n, to preserve
// the original computation. ComputeCriticalBlendTime's bitmask
// 0x361BC01FFF + index table at 0x762C00 and
// ComputeAnimDoorOffsets' anim/exponent tables at
// 0x762D30/0x762D50 decode to the cases written here.

#include "VehicleAnimGroup.h"

#include <cmath> // exp2f (real libm, as in the original PLT call)

#include "../Animation/AnimManager.h" // CAnimManager, AssocGroupId,
                                     // AnimationId, association /
                                     // hierarchy / sequence layouts

namespace {
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}
} // namespace

// 0x6B6F24
int32 CVehicleAnimGroup::GetGroup(int32 animId) {
    float exponent;
    switch (animId) {
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS: // 355
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS: // 356
        exponent = 1.0f;
        break;
    case ANIM_VEH_OPEN_OUTSIDE_REAR_LHS: // 357
    case ANIM_VEH_OPEN_OUTSIDE_REAR_RHS: // 358
        exponent = 2.0f;
        break;
    case ANIM_VEH_GETIN_FRONT_LHS: // 359
    case ANIM_VEH_GETIN_FRONT_RHS: // 360
    case ANIM_VEH_GETIN_WINDOW:    // 363
        exponent = 3.0f;
        break;
    case ANIM_VEH_GETIN_REAR_LHS: // 361
    case ANIM_VEH_GETIN_REAR_RHS: // 362
        exponent = 4.0f;
        break;
    case ANIM_VEH_PULLOUT_LHS:    // 364
    case ANIM_VEH_PULLOUT_RHS:    // 365
    case ANIM_VEH_PULLOUT_WINDOW: // 366
        exponent = 5.0f;
        break;
    case ANIM_VEH_CLOSE_INSIDE_FRONT_LHS: // 367
    case ANIM_VEH_CLOSE_INSIDE_FRONT_RHS: // 368
        exponent = 6.0f;
        break;
    case ANIM_VEH_CLOSE_INSIDE_REAR_LHS: // 369
    case ANIM_VEH_CLOSE_INSIDE_REAR_RHS: // 370
        exponent = 7.0f;
        break;
    case ANIM_VEH_SHUFFLE_LHS: // 371
    case ANIM_VEH_SHUFFLE_RHS: // 372
        exponent = 8.0f;
        break;
    case ANIM_VEH_GETOUT_FRONT_LHS: // 373
    case ANIM_VEH_GETOUT_FRONT_RHS: // 374
        exponent = 9.0f;
        break;
    case ANIM_VEH_GETOUT_REAR_LHS: // 375
    case ANIM_VEH_GETOUT_REAR_RHS: // 376
        exponent = 10.0f;
        break;
    // 377 ANIM_VEH_GETOUT_WINDOW falls into default (exponent 0,
    // mask 1), like every anim outside 355..390 (quirk TERAMATI).
    case ANIM_VEH_JACKED_LHS: // 378
    case ANIM_VEH_JACKED_RHS: // 379
        exponent = 11.0f;
        break;
    case ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS: // 380
    case ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS: // 381
        exponent = 12.0f;
        break;
    case ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS: // 382
    case ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS: // 383
        exponent = 13.0f;
        break;
    case ANIM_VEH_JUMPOUT_LHS: // 384
    case ANIM_VEH_JUMPOUT_RHS: // 385
        exponent = 14.0f;
        break;
    case ANIM_VEH_CLOSE_DOOR_ROLLING: // 386
        exponent = 15.0f;
        break;
    case ANIM_VEH_FALL_OUT_LHS: // 387
    case ANIM_VEH_FALL_OUT_RHS: // 388
        exponent = 16.0f;
        break;
    case ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS: // 389
    case ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS: // 390
        exponent = 17.0f;
        break;
    default:
        exponent = 0.0f;
        break;
    }
    return (m_flags & static_cast<int32>(exp2f(exponent)))
               ? m_secondGroup
               : m_firstGroup;
}

// 0x6B6F74
float CVehicleAnimGroup::ComputeCriticalBlendTime(int32 animId) {
    switch (animId) {
    case ANIM_VEH_ALIGN_LHS:            // 351
    case ANIM_VEH_ALIGN_RHS:            // 352
    case ANIM_VEH_ALIGNHI_LHS:          // 353
    case ANIM_VEH_ALIGNHI_RHS:          // 354
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS: // 355
    case ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS: // 356
    case ANIM_VEH_OPEN_OUTSIDE_REAR_LHS:  // 357
    case ANIM_VEH_OPEN_OUTSIDE_REAR_RHS:  // 358
    case ANIM_VEH_GETIN_FRONT_LHS:      // 359
    case ANIM_VEH_GETIN_FRONT_RHS:      // 360
    case ANIM_VEH_GETIN_REAR_LHS:       // 361
    case ANIM_VEH_GETIN_REAR_RHS:       // 362
    case ANIM_VEH_GETIN_WINDOW:         // 363
        return m_criticalBlendTimes[0];
    case ANIM_VEH_JUMPOUT_LHS: // 384
    case ANIM_VEH_JUMPOUT_RHS: // 385
        return m_criticalBlendTimes[1];
    case ANIM_VEH_GETOUT_FRONT_LHS: // 373
    case ANIM_VEH_GETOUT_FRONT_RHS: // 374
    case ANIM_VEH_GETOUT_REAR_LHS:  // 375
    case ANIM_VEH_GETOUT_REAR_RHS:  // 376
        return m_criticalBlendTimes[2];
    case ANIM_VEH_JACKED_LHS: // 378
    case ANIM_VEH_JACKED_RHS: // 379
        return m_criticalBlendTimes[3];
    case ANIM_VEH_FALL_OUT_LHS: // 387
    case ANIM_VEH_FALL_OUT_RHS: // 388
        return m_criticalBlendTimes[4];
    default:
        return 0.0f;
    }
}

// 0x6B6FB4
CVector CVehicleAnimGroup::ComputeAnimDoorOffsets(int32 door) {
    CVector& offset = m_offsets[door]; // unchecked (quirk)
    // Squared length, fmadd order TERAMATI; NaN also takes the
    // "already computed" path (fcmp/b.ne), returning as-is.
    if (offset.z * offset.z +
            (offset.x * offset.x + offset.y * offset.y) !=
        0.0f)
        return offset;

    int32 animId;
    switch (door) {
    case 1:
        animId = ANIM_VEH_GETIN_REAR_LHS; // 361
        break;
    case 2:
        animId = ANIM_VEH_GETIN_WINDOW; // 363
        break;
    case 3:
        animId = ANIM_VEH_GETOUT_FRONT_LHS; // 373
        break;
    case 4:
        animId = ANIM_VEH_GETOUT_REAR_LHS; // 375
        break;
    case 5:
        animId = ANIM_VEH_JACKED_LHS; // 378
        break;
    case 6:
        animId = ANIM_VEH_JACKED_RHS; // 379
        break;
    default: // door 0 and anything else (quirk TERAMATI)
        animId = ANIM_VEH_GETIN_FRONT_LHS; // 359
        break;
    }
    // The original inlines GetGroup's flag test with the same
    // exponent GetGroup(animId) would use for every case above
    // (tables at 0x762D50 vs 0x762B70, TERAMATI), so calling
    // GetGroup is equivalent.
    CAnimBlendStaticAssociation* assoc =
        CAnimManager::GetAnimAssociation(
            static_cast<AssocGroupId>(GetGroup(animId)),
            static_cast<AnimationId>(animId));
    CAnimBlendHierarchy* hierarchy = assoc->m_pAnimBlendHierarchy;
    // Sequence[0] pointer is loaded before UncompressAnimation
    // and only its fields are read after (quirk TERAMATI: a
    // sequences-array swap inside Uncompress would not be seen).
    // No null check on assoc/hierarchy/sequence (quirk).
    CAnimBlendSequence* sequence = hierarchy->GetAnimSequences();
    CAnimManager::UncompressAnimation(hierarchy);

    const int32 last = At<int16>(sequence, 0x6) - 1; // m_iNumKeyFrames
    if (last < 0)
        return offset; // still zero; cache stays empty
    const uint16 bitsFlag = At<uint16>(sequence, 0x4); // m_bitsFlag
    uint8* keyFrames = At<uint8*>(sequence, 0x8);      // m_pKeyFrames
    // 32-byte frames when translation is present (flag 0x2),
    // else 20-byte; the 12 bytes at +0x14 are copied either way,
    // so a no-translation frame reads past its own end (quirk).
    const char* frame =
        reinterpret_cast<const char*>(keyFrames) +
        last * ((bitsFlag & 0x2) ? 32 : 20);
    offset = At<CVector>(frame, 0x14);
    return offset;
}
