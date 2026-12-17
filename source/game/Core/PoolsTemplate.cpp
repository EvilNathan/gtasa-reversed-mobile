#include "PoolsTemplate.h"

#include <cstddef>

// The five Is*PointerValid functions (see PoolsTemplate.h for
// evidence, layout and quirks). Status: reversed, NOT yet
// verified on device. Element fields are reached by raw
// offset, as in Pools.cpp, so this TU needs no complete
// CObject/CPed/CVehicle definition and cannot clash with the
// headers that own those classes.

namespace {

// CPool<T, U>::IsValidPtr(T*) (Templates/pool.h:426), inlined
// by the original into all five functions. File-local on
// purpose: the canonical CPool in Pools.h is not redefined
// or extended from here. `window` is the alignment window
// the original's modular-inverse index arithmetic accepts
// (32 for the 0x220 object stride, 8 for 0x9C8/0xC68);
// a pointer deeper inside a slot derives an out-of-range
// index in the original and is rejected here the same way.
template <typename Pool>
bool IsValidPtr(const Pool* pool, const void* ptr, int32 stride,
                int32 window) {
    const auto diff = static_cast<const uint8*>(ptr) -
                      reinterpret_cast<const uint8*>(pool->m_aStorage);
    if (diff < 0)
        return false;
    const int32 index = static_cast<int32>(diff / stride);
    if (index >= pool->m_nSize)
        return false;
    if (diff % stride >= window)
        return false;
    return static_cast<int8>(pool->m_aFlags[index]) >= 0;
}

template <typename T>
T Field(const void* object, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(object) + offset);
}

constexpr int32 kObjectStride = 0x220;  // sizeof(CCutsceneObject)
constexpr int32 kPedStride = 0x9C8;     // sizeof(CCopPed)
constexpr int32 kVehicleStride = 0xC68; // sizeof(CPlane)

} // namespace

bool IsObjectPointerValid_NotInWorld(CObject* object) { // 0x53F52C
    return IsValidPtr(CPools::ms_pObjectPool, object, kObjectStride, 32);
}

bool IsObjectPointerValid(CObject* object) { // 0x53F4B4
    if (!IsObjectPointerValid_NotInWorld(object))
        return false;
    // m_nFlags.bIsBIGBuilding (byte +0x29 bit 0) bypasses the
    // in-world entry-list check.
    if (Field<uint8>(object, 0x29) & 0x01)
        return true;
    return Field<void*>(object, 0xD8) != nullptr; // entry-list head
}

bool IsPedPointerValid_NotInWorld(CPed* ped) { // 0x59DF04
    return IsValidPtr(CPools::ms_pPedPool, ped, kPedStride, 8);
}

bool IsVehiclePointerValid_NotInWorld(CVehicle* vehicle) { // 0x6A9368
    return IsValidPtr(CPools::ms_pVehiclePool, vehicle, kVehicleStride, 8);
}

bool IsVehiclePointerValid(CVehicle* vehicle) { // 0x6A92E4
    if (!IsVehiclePointerValid_NotInWorld(vehicle))
        return false;
    // VEHICLE_TYPE_FAKE_PLANE bypasses the entry-list check.
    if (Field<int32>(vehicle, 0x734) == 8) // m_baseVehicleType
        return true;
    return Field<void*>(vehicle, 0xD8) != nullptr; // entry-list head
}
