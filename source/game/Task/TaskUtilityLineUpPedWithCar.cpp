// CTaskUtilityLineUpPedWithCar — see header. Bodies from the
// arm64 disassembly at 0x619B28..0x61AEBC of the locked target
// build. Reversed, NOT verified on device.
//
// Raw-offset field map (TERAMATI accesses; names INFERENSI
// where the owning class is not reversed yet):
//   CPed: +0x08 simple pos, +0x14 simple heading, +0x18
//     matrix*, +0x68 velocity, +0x6C4 current heading,
//     +0x6C8 desired heading.
//   CVehicle: +0x08 simple pos, +0x14 simple heading, +0x18
//     matrix*, +0x32 model index (int16; uint16 for the
//     0x241 test), +0x65 flags byte bit 0, +0x4A8 handling*
//     (fSeatOffsetDist +0xD4, AnimGroup +0xDE), +0x569 flags
//     byte bit 0, +0x734 base vehicle type (9 = bike),
//     +0x738 vehicle type. Vtable +0x1B0 =
//     GetHeightAboveRoad (INFERENSI name).
//   CAnimBlendAssociation: +0x28 hierarchy* (total time
//     +0x18), +0x30 blend amount, +0x38 current time,
//     +0x44 anim id (int16).
//   Model info: ms_modelInfoPtrs[model] -> +0x6C type,
//     +0x90 structure* (seat dummies at +0x00/+0x30 front,
//     +0x3C rear; same layout as TaskCarUtils.cpp SeatLocal).
//   CVehicleAnimGroupData::m_vehicleAnimGroups stride 0x94,
//     flags byte +0x08 (bit 5 tested).
//
// Externals via asm labels with the original mangled names.
// Bool8 return (IsUpsideDown) is spelled uint8 because the
// original masks it with 0xFF (TERAMATI).

#include "TaskUtilityLineUpPedWithCar.h"

#include <cmath>
#include <cstddef>

#include "../Core/General.h"   // CGeneral::LimitRadianAngle
#include "../Core/Timer.h"     // CTimer statics
#include "../Maths/Maths.h"    // CMatrix, Multiply3x3

extern void* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char m_vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");

// Returns CVector by value, so no C linkage.
CVector VehicleAnimGroup_ComputeAnimDoorOffsets(const void*, int32)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
CMatrix Matrix_Multiply(const CMatrix&, const CMatrix&)
    asm("_ZmlRK7CMatrixS1_");

namespace {

extern "C" {
int32 VehicleAnimGroup_GetGroup(const void*, int32)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
float VehicleAnimGroup_ComputeCriticalBlendTime(const void*, int32)
    asm("_ZN17CVehicleAnimGroup24ComputeCriticalBlendTimeEi");
void Bike_GetCorrectedWorldDoorPosition(const CVehicle*, CVector&,
                                        CVector, CVector)
    asm("_ZN5CBike29GetCorrectedWorldDoorPositionER7CVectorS0_S0_");
uint8 Vehicle_IsUpsideDown(const CVehicle*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
void PedPlacement_FindZCoorForPed(CVector*)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void RtQuatConvertFromMatrix(void*, const RwMatrixTag*)
    asm("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag");
void RtQuatSetupSlerpCache(void*, void*, void*)
    asm("_Z21RtQuatSetupSlerpCacheP6RtQuatS0_P16RtQuatSlerpCache");
void Placeable_SetMatrix(void*, const CMatrix&)
    asm("_ZN10CPlaceable9SetMatrixERK7CMatrix");
}

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

CMatrix* MatrixPtr(const void* entity) {
    return At<CMatrix*>(entity, 0x18);
}
const CVector& PosOf(const void* entity) {
    const CMatrix* mat = MatrixPtr(entity);
    return mat ? At<CVector>(mat, 0x30) : At<CVector>(entity, 0x8);
}
void* Handling(const CVehicle* vehicle) {
    return At<void*>(vehicle, 0x4A8);
}
void* AnimGroup(const CVehicle* vehicle) {
    const uint8 group = At<uint8>(Handling(vehicle), 0xDE);
    return m_vehicleAnimGroups + group * 0x94;
}
float AnimRatio(const CAnimBlendAssociation* anim) {
    return At<float>(anim, 0x38) /
           At<float>(At<void*>(anim, 0x28), 0x18);
}
float HeightAboveRoad(const CVehicle* vehicle) {
    using Fn = float (*)(const CVehicle*);
    void* vtable = At<void*>(vehicle, 0);
    return At<Fn>(vtable, 0x1B0)(vehicle);
}

// RtQuat / RtQuatSlerpCache layout INFERENSI from the inlined
// slerp: two quats, then the angle and a flag word; when the
// flag is 0 the weights go through the polynomial sine below
// (constants TERAMATI), otherwise they are used as-is.
struct RtQuat {
    float x, y, z, w;
};
struct RtQuatSlerpCache {
    RtQuat a;
    RtQuat b;
    float angle;
    int32 flag;
};

float SinApprox(float x) {
    const float x2 = x * x;
    float poly = 1.5896910177115586e-10f;
    poly = -2.5050759688838298e-08f + poly * x2;
    poly = 2.7557314297155244e-06f + poly * x2;
    poly = -0.00019841270113829523f + poly * x2;
    poly = 0.008333333767950535f + poly * x2;
    poly = -0.1666666716337204f + poly * x2;
    return x + poly * (x * x2);
}

// Inlined RtQuatSlerp (TERAMATI): t <= 0 gives the first
// quat, t >= 1 the second, else cache.b * w(t) + cache.a *
// w(1 - t). Which quat is "first" depends on the call site.
RtQuat Slerp(const RtQuatSlerpCache& cache, float t,
             const RtQuat& atZero, const RtQuat& atOne) {
    if (t <= 0.0f)
        return atZero;
    if (t >= 1.0f)
        return atOne;
    float w0 = t;
    float w1 = 1.0f - t;
    if (cache.flag == 0) {
        w0 = SinApprox(w0 * cache.angle);
        w1 = SinApprox(w1 * cache.angle);
    }
    return RtQuat{cache.b.x * w0 + cache.a.x * w1,
                  cache.b.y * w0 + cache.a.y * w1,
                  cache.b.z * w0 + cache.a.z * w1,
                  cache.b.w * w0 + cache.a.w * w1};
}

// Inlined quat -> RwMatrix -> CMatrix -> SetMatrix tail shared
// by both slerp branches (TERAMATI, incl. flags word 2).
void SetPedMatrixFromQuat(CPed* ped, const RtQuat& q,
                          const CVector& pos) {
    const float s = 2.0f / (q.x * q.x + q.y * q.y + q.z * q.z +
                            q.w * q.w);
    const float xs = q.x * s, ys = q.y * s, zs = q.z * s;
    const float wx = q.w * xs, wy = q.w * ys, wz = q.w * zs;
    const float xx = q.x * xs, xy = q.x * ys, xz = q.x * zs;
    const float yy = q.y * ys, yz = q.y * zs, zz = q.z * zs;
    RwMatrixTag rw{};
    rw.right = RwV3d{1.0f - (yy + zz), xy + wz, xz - wy};
    rw.flags = 2;
    rw.up = RwV3d{xy - wz, 1.0f - (xx + zz), yz + wx};
    rw.at = RwV3d{xz + wy, yz - wx, 1.0f - (xx + yy)};
    rw.pos = RwV3d{0.0f, 0.0f, 0.0f};
    CMatrix mat;
    mat.UpdateMatrix(&rw);
    mat.tx = pos.x;
    mat.ty = pos.y;
    mat.tz = pos.z;
    Placeable_SetMatrix(ped, mat);
}

} // namespace

// 0x619B28.
CTaskUtilityLineUpPedWithCar::CTaskUtilityLineUpPedWithCar(
    const CVector& initialBlendVector, int32 blendTime,
    int32 zFlag, int32 targetDoor)
    : m_vInitialBlendVector(initialBlendVector),
      m_fGroundZCoord(-999.99f),
      m_iBlendTime(static_cast<int32>(
          CTimer::m_snTimeInMilliseconds +
          static_cast<uint32>(blendTime))),
      m_nZFlag(zFlag), m_iTargetDoor(targetDoor) {}

// 0x619B60. Empty (TERAMATI).
CTaskUtilityLineUpPedWithCar::~CTaskUtilityLineUpPedWithCar() {}

// 0x61AB08.
CVector CTaskUtilityLineUpPedWithCar::GetLocalPositionToOpenCarDoor(
    CVehicle* vehicle, float blend, CAnimBlendAssociation* anim) {
    void* modelInfo =
        ms_modelInfoPtrs[At<int16>(vehicle, 0x32)];
    const int32 door = m_iTargetDoor;

    // Seat-offset scale is zeroed for the (flags bit 0 set and
    // door 9/11) case (TERAMATI: (door | 2) == 11).
    float seatOffset = 0.0f;
    if (!((At<uint8>(vehicle, 0x569) & 0x1) &&
          ((door | 2) == 11)))
        seatOffset = At<float>(Handling(vehicle), 0xD4) * blend;

    int32 offsetIndex;
    const auto doorSwitchIndex = [door]() {
        switch (door) {
        case 8:
        case 10:
            return 0;
        case 9:
        case 11:
            return 1;
        case 18:
            return 2;
        default:
            return 3;
        }
    };
    const auto defaultIndex = [door]() {
        if (door == 9 || door == 11)
            return 1;
        return door == 18 ? 2 : 0;
    };
    if (anim) {
        const int32 animId = At<int16>(anim, 0x44);
        // Anim sets TERAMATI from the mask 0xC78F over
        // animId - 373, the 0x60 pair, and 108..110.
        if ((animId >= 373 && animId <= 376) ||
            (animId >= 380 && animId <= 383) || animId == 387 ||
            animId == 388 || animId == 378 || animId == 379 ||
            (animId >= 108 && animId <= 110)) {
            offsetIndex = (animId == 378 || animId == 379)
                              ? 0
                              : doorSwitchIndex();
        } else {
            offsetIndex = defaultIndex();
        }
    } else {
        offsetIndex = defaultIndex();
    }

    CVector offset;
    if (anim && (At<int16>(anim, 0x44) == 389 ||
                 At<int16>(anim, 0x44) == 390) &&
        (At<uint8>(AnimGroup(vehicle), 0x8) & 0x20)) {
        // Blend two identical-index offsets by the anim blend
        // amount, read twice around the second call (quirk).
        const CVector first = VehicleAnimGroup_ComputeAnimDoorOffsets(
            AnimGroup(vehicle), offsetIndex);
        const float amount = At<float>(anim, 0x30);
        const CVector second =
            VehicleAnimGroup_ComputeAnimDoorOffsets(
                AnimGroup(vehicle), offsetIndex);
        const float rest = 1.0f - At<float>(anim, 0x30);
        offset = CVector(amount * second.x + rest * first.x,
                         amount * second.y + rest * first.y,
                         amount * second.z + rest * first.z);
    } else {
        offset = VehicleAnimGroup_ComputeAnimDoorOffsets(
            AnimGroup(vehicle), offsetIndex);
    }

    void* structure = At<void*>(modelInfo, 0x90);
    const auto seat = [&](bool rear) {
        if (rear)
            return At<CVector>(structure, 0x3C);
        const int32 type = At<int32>(modelInfo, 0x6C);
        return At<CVector>(structure, type == 5 ? 0x0 : 0x30);
    };

    CVector result;
    CVector bikeA = offset;
    CVector bikeB;
    switch (door) {
    case 8:
    case 9: {
        const CVector s = seat(door == 9);
        bikeB = CVector(seatOffset + s.x, s.y, s.z);
        bikeA.x = -offset.x;
        result = CVector(offset.x + bikeB.x, s.y - offset.y,
                         s.z - offset.z);
        break;
    }
    case 10:
    case 11: {
        const CVector s = seat(door == 11);
        bikeB = CVector(-(seatOffset + s.x), s.y, s.z);
        result = CVector(bikeB.x - offset.x, s.y - offset.y,
                         s.z - offset.z);
        break;
    }
    case 18: {
        const CVector s = seat(false);
        bikeB = s;
        result = CVector(offset.x + s.x, offset.y + s.y,
                         offset.z + s.z);
        break;
    }
    default: {
        const CVector s = seat(false);
        bikeA = CVector(0.0f, 0.0f, 0.0f);
        bikeB = s;
        result = s;
        break;
    }
    }

    if (At<int32>(vehicle, 0x734) == 9 && door != 18) {
        Bike_GetCorrectedWorldDoorPosition(vehicle, result, bikeA,
                                           bikeB);
        const CVector& vehPos = PosOf(vehicle);
        result = CVector(result.x - vehPos.x, result.y - vehPos.y,
                         result.z - vehPos.z);
        result = Multiply3x3(result, *MatrixPtr(vehicle));
    }
    return result;
}

// 0x61AA50.
CVector CTaskUtilityLineUpPedWithCar::GetPositionToOpenCarDoor(
    CVehicle* vehicle, float blend, CAnimBlendAssociation* anim) {
    CMatrix mat(*MatrixPtr(vehicle));
    const CVector local =
        GetLocalPositionToOpenCarDoor(vehicle, blend, anim);
    CVector result = Multiply3x3(mat, local);
    const CVector& vehPos = PosOf(vehicle);
    result.x += vehPos.x;
    result.y += vehPos.y;
    result.z += vehPos.z;
    return result;
}

// 0x619B64.
bool CTaskUtilityLineUpPedWithCar::ProcessPed(
    CPed* ped, CVehicle* vehicle, CAnimBlendAssociation* anim) {
    if (m_nZFlag == 0) {
        At<CVector>(ped, 0x68) = CVector(0.0f, 0.0f, 0.0f);
        At<float>(ped, 0x74) = 0.0f;
    }

    CMatrix* vehMat = MatrixPtr(vehicle);
    // Dereferenced before any null check (quirk, TERAMATI).
    const float vehZz = vehMat->zz;
    const int32 door = m_iTargetDoor;
    const auto matrixHeading = [&]() {
        return std::atan2(-vehMat->xy, vehMat->yy);
    };
    if (vehZz <= -0.8f) {
        float heading;
        if (vehMat) {
            heading = matrixHeading();
        } else {
            heading = At<float>(vehicle, 0x14);
            if ((door & ~1) == 8)
                heading += -kPi;
        }
        At<float>(ped, 0x6C8) = heading;
    } else if (door == 18) {
        At<float>(ped, 0x6C8) =
            vehMat ? matrixHeading()
                   : At<float>(vehicle, 0x14) + kPi;
    } else if (m_nZFlag != 2) {
        At<float>(ped, 0x6C8) =
            vehMat ? matrixHeading() : At<float>(vehicle, 0x14);
    }

    // Anim-driven blend factors: blendRatio feeds
    // GetLocalPositionToOpenCarDoor, groundBlend feeds the
    // output-z blend. Anim-id groups TERAMATI from the jump
    // table at 0x760010 (animId - 108, 0x11B entries).
    float blendRatio = 0.0f;
    float groundBlend = 0.0f;
    if (anim) {
        const int32 animId = At<int16>(anim, 0x44);
        const bool model241 =
            At<uint16>(vehicle, 0x32) == 0x241;
        const auto criticalBlendTime = [&]() {
            void* group = AnimGroup(vehicle);
            // Return value discarded in the original (quirk).
            (void)VehicleAnimGroup_GetGroup(group, animId);
            return VehicleAnimGroup_ComputeCriticalBlendTime(
                group, animId);
        };
        if ((animId >= 373 && animId <= 376) || animId == 378 ||
            animId == 379 || animId == 384 || animId == 385 ||
            animId == 387 || animId == 388) {
            blendRatio = AnimRatio(anim);
            const float crit = criticalBlendTime();
            const float ratio = AnimRatio(anim);
            const float absCrit = std::fabs(crit);
            if (crit > 0.0f) {
                groundBlend = ratio >= absCrit
                                  ? 0.0f
                                  : 1.0f - ratio / absCrit;
            } else if (ratio >= absCrit) {
                groundBlend =
                    1.0f - (ratio - absCrit) / (1.0f - absCrit);
            } else {
                groundBlend = 1.0f;
            }
        } else if ((animId >= 364 && animId <= 366) ||
                   (animId >= 380 && animId <= 383)) {
            blendRatio = 1.0f;
            groundBlend = 0.0f;
        } else if (animId >= 359 && animId <= 363) {
            const float ratio = AnimRatio(anim);
            const float crit = criticalBlendTime();
            const float absCrit = std::fabs(crit);
            float factor;
            if (absCrit >= 10.0f) {
                factor = 1.0f;
            } else if (crit > 0.0f) {
                factor = ratio < absCrit ? ratio / absCrit : 1.0f;
            } else {
                factor = ratio < absCrit
                             ? 0.0f
                             : (ratio - absCrit) / (1.0f - absCrit);
            }
            blendRatio = 1.0f - ratio;
            groundBlend = model241 ? 1.0f : factor;
        } else if ((animId >= 367 && animId <= 372) ||
                   animId == 386) {
            groundBlend = 1.0f;
        } else if (animId >= 351 && animId <= 354) {
            blendRatio = 1.0f;
            const float crit = criticalBlendTime();
            const float absCrit = std::fabs(crit);
            float factor = 0.0f;
            if (absCrit >= 10.0f) {
                const float ratio = AnimRatio(anim);
                if (crit - 11.0f > 0.0f) {
                    factor = ratio >= absCrit - 11.0f
                                 ? 1.0f
                                 : ratio / (absCrit - 11.0f);
                } else {
                    factor = ratio < absCrit - 11.0f
                                 ? 0.0f
                                 : (ratio - (absCrit - 11.0f)) /
                                       (1.0f - (absCrit - 11.0f));
                }
            }
            groundBlend = model241 ? 1.0f : factor;
        } else if (animId >= 355 && animId <= 358) {
            blendRatio = 1.0f;
            const float crit = criticalBlendTime();
            groundBlend =
                model241 ? 1.0f
                         : (std::fabs(crit) < 10.0f ? 0.0f : 1.0f);
        } else if (animId == 389 || animId == 390) {
            blendRatio = 1.0f;
            groundBlend =
                (At<uint8>(AnimGroup(vehicle), 0x8) & 0x20)
                    ? 1.0f
                    : 0.0f;
        } else if (animId == 108 || animId == 109) {
            blendRatio = AnimRatio(anim);
            groundBlend = 0.0f;
        }
    }

    const auto worldDoorPos = [&](float blend) {
        CMatrix mat(*MatrixPtr(vehicle));
        const CVector local =
            GetLocalPositionToOpenCarDoor(vehicle, blend, anim);
        CVector result = Multiply3x3(mat, local);
        const CVector& vehPos = PosOf(vehicle);
        result.x += vehPos.x;
        result.y += vehPos.y;
        result.z += vehPos.z;
        return result;
    };

    CVector target;
    float firstX, firstY, firstZ;
    CVector groundVec;
    float groundInputZ;
    const int32 baseType = At<int32>(vehicle, 0x734);
    if (m_nZFlag == 2) {
        target = PosOf(ped);
        firstX = target.x;
        firstY = target.y;
        firstZ = target.z;
        groundVec = target;
        groundInputZ = target.z;
    } else {
        target = worldDoorPos(blendRatio);
        firstX = target.x;
        firstY = target.y;
        firstZ = target.z;
        groundVec = target;
        groundInputZ = target.z;
    }
    if (baseType != 9 && m_nZFlag != 2) {
        // Second pass at full blend supplies the output x/y
        // and the ground vector; firstX/firstY/firstZ stay
        // from the first pass (quirk, TERAMATI).
        target = worldDoorPos(1.0f);
        groundVec = target;
        groundInputZ = target.z;
    }

    if (At<uint8>(vehicle, 0x65) & 0x1) {
        if (baseType == 5) {
            if (Vehicle_IsUpsideDown(vehicle) & 0xFF)
                target.z += 1.0f;
            groundInputZ = target.z;
        }
    } else {
        const CVector& vehPos = PosOf(vehicle);
        const CVector delta(groundVec.x - vehPos.x,
                            groundVec.y - vehPos.y,
                            groundVec.z - vehPos.z);
        float rightX, rightY, rightZ;
        if (vehMat) {
            rightX = vehMat->xx;
            rightY = vehMat->yx;
            rightZ = vehMat->zx;
        } else {
            const float heading = At<float>(vehicle, 0x14);
            rightX = std::cos(heading);
            rightY = std::sin(heading);
            rightZ = 0.0f;
        }
        const float dot = delta.x * rightX + delta.y * rightY +
                          delta.z * rightZ;
        const float groundRef = vehPos.z - HeightAboveRoad(vehicle) +
                                dot * (vehMat ? vehMat->zx : 0.0f) +
                                1.0f;
        PedPlacement_FindZCoorForPed(&target);
        if (target.z < groundRef - 0.5f)
            target.z = groundInputZ;
        else
            groundInputZ = target.z;
    }
    m_fGroundZCoord = groundInputZ;

    float compareZ = firstZ;
    float finalZ = groundVec.z;
    if (m_nZFlag == 1 || m_nZFlag == 2) {
        const float pedZ = PosOf(ped).z;
        const float velZ = At<float>(ped, 0x70) +
                           CTimer::ms_fTimeStep * -0.008f;
        if (pedZ + velZ < m_fGroundZCoord) {
            At<float>(ped, 0x68) = 0.0f;
            At<float>(ped, 0x6C) = 0.0f;
            At<float>(ped, 0x70) = 0.0f;
            finalZ = m_fGroundZCoord;
            compareZ = m_fGroundZCoord;
        } else {
            At<float>(ped, 0x70) = velZ;
            finalZ = pedZ;
            compareZ = pedZ;
        }
    }

    if (m_fGroundZCoord > compareZ) {
        float base;
        if (anim && baseType == 9) {
            const int32 animId = At<int16>(anim, 0x44);
            float factor = 0.0f;
            bool applied = false;
            if (animId >= 359 && animId <= 362) {
                const float doubled = 2.0f * AnimRatio(anim);
                factor = doubled > 1.0f ? 1.0f : doubled;
            } else if (animId >= 373 && animId <= 376) {
                factor = 1.0f - blendRatio;
            } else if (animId == 363) {
                finalZ = m_fGroundZCoord +
                         (compareZ - m_fGroundZCoord) * groundBlend;
                applied = true;
            }
            if (!applied) {
                base = PosOf(vehicle).z -
                       HeightAboveRoad(vehicle) + 1.0f -
                       m_fGroundZCoord;
                finalZ = m_fGroundZCoord + base * factor;
            }
        } else {
            finalZ = m_fGroundZCoord +
                     (compareZ - m_fGroundZCoord) * groundBlend;
        }
    } else if (m_nZFlag == 0) {
        finalZ = m_fGroundZCoord +
                 (compareZ - m_fGroundZCoord) * groundBlend;
    }

    CVector outPos(target.x, target.y, finalZ);

    // Blend-time interpolation of position and heading.
    if (CTimer::m_snTimeInMilliseconds <
        static_cast<uint32>(m_iBlendTime)) {
        float desired =
            CGeneral::LimitRadianAngle(At<float>(ped, 0x6C8));
        const float current = At<float>(ped, 0x6C4);
        const float t =
            static_cast<float>(static_cast<uint32>(m_iBlendTime) -
                               CTimer::m_snTimeInMilliseconds) /
            600.0f;
        float initX = m_vInitialBlendVector.x;
        float initY = m_vInitialBlendVector.y;
        if (t <= 0.0f) {
            initX = 0.0f;
            initY = 0.0f;
            m_vInitialBlendVector.x = 0.0f;
            m_vInitialBlendVector.y = 0.0f;
        }
        outPos.x = firstX - t * initX;
        outPos.y = firstY - t * initY;
        outPos.z = finalZ;
        m_vInitialBlendVector.z = 0.0f;
        if (current + kPi < desired)
            desired += -kTwoPi;
        else if (current - kPi > desired)
            desired += kTwoPi;
        At<float>(ped, 0x6C4) =
            current - (1.0f - t) * (current - desired);
    } else {
        At<float>(ped, 0x6C4) = At<float>(ped, 0x6C8);
    }

    if (anim) {
        const int32 animId = At<int16>(anim, 0x44);
        if (animId >= 373 && animId <= 377) {
            // Slerp vehicle orientation -> ped heading
            // orientation; cache order swapped vs the
            // 359..362 branch (TERAMATI).
            CMatrix vehCopy(*MatrixPtr(vehicle));
            RwMatrixTag rwVeh{};
            vehCopy.CopyToRwMatrix(&rwVeh);
            RtQuat quatVeh{};
            RtQuatConvertFromMatrix(&quatVeh, &rwVeh);
            CMatrix pedCopy(*MatrixPtr(ped));
            pedCopy.SetRotateZOnly(At<float>(ped, 0x6C4));
            RwMatrixTag rwPed{};
            pedCopy.CopyToRwMatrix(&rwPed);
            RtQuat quatPed{};
            RtQuatConvertFromMatrix(&quatPed, &rwPed);
            RtQuatSlerpCache cache{};
            RtQuatSetupSlerpCache(&quatVeh, &quatPed, &cache);
            const RtQuat q =
                Slerp(cache, AnimRatio(anim), quatVeh, quatPed);
            SetPedMatrixFromQuat(ped, q, outPos);
            return false;
        }
        if (animId >= 359 && animId <= 362) {
            CMatrix vehCopy(*MatrixPtr(vehicle));
            if (animId == 363) {
                // Dead in the original: 363 never reaches
                // this branch (quirk, TERAMATI).
                CMatrix rotateZ;
                rotateZ.SetRotateZ(kPi);
                vehCopy = Matrix_Multiply(vehCopy, rotateZ);
            }
            RwMatrixTag rwVeh{};
            vehCopy.CopyToRwMatrix(&rwVeh);
            RtQuat quatVeh{};
            RtQuatConvertFromMatrix(&quatVeh, &rwVeh);
            CMatrix pedCopy(*MatrixPtr(ped));
            RwMatrixTag rwPed{};
            pedCopy.CopyToRwMatrix(&rwPed);
            RtQuat quatPed{};
            RtQuatConvertFromMatrix(&quatPed, &rwPed);
            RtQuatSlerpCache cache{};
            RtQuatSetupSlerpCache(&quatPed, &quatVeh, &cache);
            const RtQuat q =
                Slerp(cache, AnimRatio(anim), quatPed, quatVeh);
            SetPedMatrixFromQuat(ped, q, outPos);
            return false;
        }
    }

    if (vehZz > -0.8f && blendRatio <= 0.2f && baseType != 9 &&
        At<int32>(vehicle, 0x738) != 2) {
        CMatrix mat(*MatrixPtr(vehicle));
        const CVector local =
            GetLocalPositionToOpenCarDoor(vehicle, 0.0f, anim);
        const CVector rotated = Multiply3x3(mat, local);
        mat.tx += rotated.x;
        mat.ty += rotated.y;
        mat.tz += rotated.z;
        Placeable_SetMatrix(ped, mat);
        return false;
    }

    if (CMatrix* pedMat = MatrixPtr(ped)) {
        pedMat->tx = outPos.x;
        pedMat->ty = outPos.y;
        pedMat->tz = outPos.z;
        const CVector savedPos(pedMat->tx, pedMat->ty, pedMat->tz);
        pedMat->SetRotate(0.0f, 0.0f, At<float>(ped, 0x6C4));
        pedMat->tx += savedPos.x;
        pedMat->ty += savedPos.y;
        pedMat->tz += savedPos.z;
    } else {
        At<CVector>(ped, 0x8) = outPos;
        At<float>(ped, 0x14) = At<float>(ped, 0x6C4);
    }
    return false;
}
