#include "UpsideDownCarCheck.h"

#include <cstddef>

#include "../Core/Pools.h" // CPools::ms_pVehiclePool
#include "../Core/Timer.h" // CTimer::ms_fTimeStep

// Reimplemented from arm64 disassembly of the locked target
// build: Init 0x3F0940, IsCarUpsideDown(int) 0x3F0A08,
// IsCarUpsideDown(const CVehicle*) 0x3F0AC4, UpdateTimers
// 0x3F0B4C, AreAnyCarsUpsideDown 0x3F0CA0, AddCarToCheck
// 0x3F0D28, RemoveCarFromCheck 0x3F0DB0,
// HasCarBeenUpsideDownForAWhile 0x3F0E2C.
// Externals (TERAMATI via GOT relocations):
// CPools::ms_pVehiclePool, CTimer::ms_fTimeStep, and CVehicle
// vtable slot 58 CanPedStepOutCar (slot order in
// Vehicles/Vehicle.h; that header cannot be included next to
// Core/Pools.h, so vehicle fields are reached by raw offset —
// canonical offsets in Vehicles/Vehicle.h, Automobile.h,
// Bike.h, Core/Entity.h/Matrix.h).
//
// Quirks kept (TERAMATI):
// - IsCarUpsideDown(int) validates nothing: no sign check, no
//   pool flag-byte check; storage stride 0xC68 (sizeof CPlane)
//   indexed by handle>>8, `this` unused. A stale handle reads
//   whatever vehicle now occupies the slot.
// - Upside-down test dereferences m_pMat with no null check.
//   zz < 0 alone qualifies; the 0 <= zz < 0.3 band also needs
//   contact wheels < 4 (unsigned). NaN zz never qualifies.
//   Either way CanPedStepOutCar(false) must return true, and
//   only its low bit is tested.
// - UpdateTimers is the only function that validates handles
//   (sign + flag byte); invalid/empty slots are reset to
//   {-1, 0} every call. Delta is computed once:
//   (uint32)(ms_fTimeStep / 50.0f * 1000.0f) via fcvtzu, so
//   negative/NaN timestep adds 0 and huge values saturate.
//   Timer resets to 0 whenever the car is not upside down
//   (including CanPedStepOutCar refusing).
// - AddCarToCheck takes the first slot with CarID < 0 and
//   stores carId unchecked: adding a negative id leaves the
//   slot "empty", so the next add overwrites it. Duplicates
//   take multiple slots. Remove acts on every match,
//   HasCarBeenUpsideDownForAWhile only on the first; carId -1
//   matches empty slots in both.
// - "For a while" / AreAny threshold is timer > 2000 unsigned
//   (strictly greater); AreAny also requires CarID >= 0.

namespace {

template <typename T>
T At(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

// Shared body of both IsCarUpsideDown overloads and the
// inlined copy in UpdateTimers.
uint8 CheckVehicle(const CVehicle* vehicle) {
    const int32 type = At<int32>(vehicle, 0x734); // m_nVehicleType
    uint8 contactWheels = 0;
    if (type == 9) // CBike::nNoOfContactWheels
        contactWheels = At<uint8>(vehicle, 0xA08);
    else if (type == 0) // CAutomobile::nNoOfContactWheels
        contactWheels = At<uint8>(vehicle, 0xB94);
    const void* mat = At<const void*>(vehicle, 0x18); // m_pMat
    const float zz = At<float>(mat, 0x28);            // no null check
    if (!(zz < 0.0f || (zz < 0.3f && contactWheels < 4)))
        return 0;
    // Vtable slot 58: CVehicle::CanPedStepOutCar(bool).
    void* const* vtable = At<void* const*>(vehicle, 0);
    const bool canStepOut =
        reinterpret_cast<bool (*)(const CVehicle*, bool)>(
            vtable[58])(vehicle, false);
    return canStepOut ? 1 : 0;
}

// fcvtzu semantics: truncate toward zero, saturate, NaN -> 0.
uint32 Fcvtzu(float value) {
    if (!(value > 0.0f))
        return 0;
    if (value >= 4294967296.0f)
        return 0xFFFFFFFFu;
    return static_cast<uint32>(value);
}

} // namespace

// 0x3F0940.
void CUpsideDownCarCheck::Init() {
    for (auto& data : Cars) {
        data.CarID = -1;
        data.UpsideDownTimer = 0;
    }
}

// 0x3F0A08. No validation (see header).
uint8 CUpsideDownCarCheck::IsCarUpsideDown(int32 carId) {
    CVehiclePool* pool = CPools::ms_pVehiclePool;
    const uint32 index = static_cast<uint32>(carId) >> 8;
    const CVehicle* vehicle = reinterpret_cast<const CVehicle*>(
        reinterpret_cast<const char*>(pool->m_aStorage) +
        index * 0xC68);
    return CheckVehicle(vehicle);
}

// 0x3F0AC4.
uint8 CUpsideDownCarCheck::IsCarUpsideDown(
    const CVehicle* vehicle) {
    return CheckVehicle(vehicle);
}

// 0x3F0B4C.
void CUpsideDownCarCheck::UpdateTimers() {
    const uint32 delta =
        Fcvtzu(CTimer::ms_fTimeStep / 50.0f * 1000.0f);
    for (auto& data : Cars) {
        const int32 carId = data.CarID;
        CVehicle* vehicle = nullptr;
        if (carId >= 0) {
            CVehiclePool* pool = CPools::ms_pVehiclePool;
            const uint32 index =
                static_cast<uint32>(carId) >> 8;
            if (pool->m_aFlags[index] == (carId & 0xFF))
                vehicle = reinterpret_cast<CVehicle*>(
                    reinterpret_cast<char*>(pool->m_aStorage) +
                    index * 0xC68);
        }
        if (!vehicle) {
            data.CarID = -1;
            data.UpsideDownTimer = 0;
        } else if (CheckVehicle(vehicle)) {
            data.UpsideDownTimer += delta;
        } else {
            data.UpsideDownTimer = 0;
        }
    }
}

// 0x3F0CA0.
uint8 CUpsideDownCarCheck::AreAnyCarsUpsideDown() {
    for (auto& data : Cars)
        if (data.CarID >= 0 && data.UpsideDownTimer > 2000)
            return 1;
    return 0;
}

// 0x3F0D28.
void CUpsideDownCarCheck::AddCarToCheck(int32 carId) {
    for (auto& data : Cars) {
        if (data.CarID < 0) {
            data.CarID = carId;
            data.UpsideDownTimer = 0;
            return;
        }
    }
}

// 0x3F0DB0. Every matching slot, duplicates included.
void CUpsideDownCarCheck::RemoveCarFromCheck(int32 carId) {
    for (auto& data : Cars)
        if (data.CarID == carId) {
            data.CarID = -1;
            data.UpsideDownTimer = 0;
        }
}

// 0x3F0E2C. First match only.
uint8 CUpsideDownCarCheck::HasCarBeenUpsideDownForAWhile(
    int32 carId) {
    for (auto& data : Cars)
        if (data.CarID == carId)
            return data.UpsideDownTimer > 2000 ? 1 : 0;
    return 0;
}
