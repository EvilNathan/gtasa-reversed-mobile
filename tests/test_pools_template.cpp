// Host tests for PoolsTemplate.cpp (the five Is*PointerValid
// functions). The only externals are the three CPools pool
// statics, already defined in Core/Pools.cpp, so they are
// weak here (the real TU wins when linked into gtarev) and
// pointed at fake pools below; no libc/libm/std::/global
// new/delete or vtable/typeinfo stubs. Elements are raw
// slot storage at the original strides, so no real ctor
// runs. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_pools_template.cpp
//       source/game/Core/PoolsTemplate.cpp
//       -o /tmp/test_pools_template
#undef NDEBUG
#include <cstdio>
#include <cstdint>
#include <cstring>

#include "../source/game/Core/PoolsTemplate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- weak stubs: already reversed in Core/Pools.cpp ----------
__attribute__((weak)) CObjectPool* CPools::ms_pObjectPool;
__attribute__((weak)) CPedPool* CPools::ms_pPedPool;
__attribute__((weak)) CVehiclePool* CPools::ms_pVehiclePool;

// --- fake pools ------------------------------------------------
constexpr int32 kObjectStride = 0x220;
constexpr int32 kPedStride = 0x9C8;
constexpr int32 kVehicleStride = 0xC68;
constexpr int32 kSlots = 4;

alignas(16) static uint8 objectStorage[kSlots * kObjectStride];
alignas(16) static uint8 pedStorage[kSlots * kPedStride];
alignas(16) static uint8 vehicleStorage[kSlots * kVehicleStride];
static uint8 objectFlags[kSlots];
static uint8 pedFlags[kSlots];
static uint8 vehicleFlags[kSlots];
static CObjectPool objectPool;
static CPedPool pedPool;
static CVehiclePool vehiclePool;

template <typename Pool>
static void InitPool(Pool& pool, uint8* storage, uint8* flags,
                     int32 stride) {
    std::memset(storage, 0, kSlots * stride);
    pool.m_aStorage =
        reinterpret_cast<typename Pool::StorageType*>(storage);
    pool.m_aFlags = flags;
    pool.m_nSize = kSlots;
    pool.m_nFreeIndex = 0;
    pool.m_bOwnsArrays = false;
    pool.m_bDealWithNoMemory = false;
    for (int32 i = 0; i < kSlots; ++i)
        flags[i] = 0x80; // free, generation 0
}

static CObject* ObjectAt(int32 slot, int32 offset = 0) {
    return reinterpret_cast<CObject*>(
        reinterpret_cast<std::uintptr_t>(objectStorage) +
        slot * kObjectStride + offset);
}
static CPed* PedAt(int32 slot, int32 offset = 0) {
    return reinterpret_cast<CPed*>(
        reinterpret_cast<std::uintptr_t>(pedStorage) +
        slot * kPedStride + offset);
}
static CVehicle* VehicleAt(int32 slot, int32 offset = 0) {
    return reinterpret_cast<CVehicle*>(
        reinterpret_cast<std::uintptr_t>(vehicleStorage) +
        slot * kVehicleStride + offset);
}
static void SetField(void* object, int32 offset, const void* value,
                     std::size_t size) {
    std::memcpy(static_cast<uint8*>(object) + offset, value, size);
}

int main() {
    InitPool(objectPool, objectStorage, objectFlags, kObjectStride);
    InitPool(pedPool, pedStorage, pedFlags, kPedStride);
    InitPool(vehiclePool, vehicleStorage, vehicleFlags, kVehicleStride);
    CPools::ms_pObjectPool = &objectPool;
    CPools::ms_pPedPool = &pedPool;
    CPools::ms_pVehiclePool = &vehiclePool;

    // Layout pinned by PoolsTemplate.h VALIDATE_*; re-assert
    // the pool size here so the test fails loudly on drift.
    CHECK(sizeof(CObjectPool) == 0x20);
    CHECK(sizeof(CPedPool) == 0x20);
    CHECK(sizeof(CVehiclePool) == 0x20);

    // _NotInWorld: free slot (bit 7 set) is invalid, occupied
    // is valid, generation bits are ignored.
    CHECK(!IsObjectPointerValid_NotInWorld(ObjectAt(0)));
    objectFlags[0] = 0x00;
    CHECK(IsObjectPointerValid_NotInWorld(ObjectAt(0)));
    objectFlags[0] = 0x7F; // generation 127, still occupied
    CHECK(IsObjectPointerValid_NotInWorld(ObjectAt(0)));
    objectFlags[0] = 0xFF; // free, generation 127
    CHECK(!IsObjectPointerValid_NotInWorld(ObjectAt(0)));
    objectFlags[0] = 0x00;

    pedFlags[1] = 0x03;
    CHECK(IsPedPointerValid_NotInWorld(PedAt(1)));
    CHECK(!IsPedPointerValid_NotInWorld(PedAt(0))); // free
    vehicleFlags[2] = 0x01;
    CHECK(IsVehiclePointerValid_NotInWorld(VehicleAt(2)));
    CHECK(!IsVehiclePointerValid_NotInWorld(VehicleAt(3))); // free

    // Null, before-storage, past-the-end and last-slot edges.
    CHECK(!IsObjectPointerValid_NotInWorld(nullptr));
    CHECK(!IsPedPointerValid_NotInWorld(nullptr));
    CHECK(!IsVehiclePointerValid_NotInWorld(nullptr));
    CHECK(!IsPedPointerValid_NotInWorld(PedAt(0, -kPedStride)));
    CHECK(!IsPedPointerValid_NotInWorld(PedAt(0, -1)));
    pedFlags[kSlots - 1] = 0x00;
    CHECK(IsPedPointerValid_NotInWorld(PedAt(kSlots - 1)));
    CHECK(!IsPedPointerValid_NotInWorld(PedAt(kSlots)));

    // Alignment-window quirk: within the first 32 (object) /
    // 8 (ped, vehicle) bytes of an occupied slot still
    // counts as that slot; deeper inside is rejected.
    CHECK(IsObjectPointerValid_NotInWorld(ObjectAt(0, 31)));
    CHECK(!IsObjectPointerValid_NotInWorld(ObjectAt(0, 32)));
    CHECK(IsPedPointerValid_NotInWorld(PedAt(1, 7)));
    CHECK(!IsPedPointerValid_NotInWorld(PedAt(1, 8)));
    CHECK(IsVehiclePointerValid_NotInWorld(VehicleAt(2, 7)));
    CHECK(!IsVehiclePointerValid_NotInWorld(VehicleAt(2, 8)));

    // IsObjectPointerValid: occupied but not in world (entry
    // head null, bIsBIGBuilding clear) is invalid; either
    // condition alone makes it valid; a free slot stays
    // invalid even with both set.
    CHECK(!IsObjectPointerValid(ObjectAt(0)));
    void* head = objectStorage;
    SetField(ObjectAt(0), 0xD8, &head, sizeof(head));
    CHECK(IsObjectPointerValid(ObjectAt(0)));
    void* nullHead = nullptr;
    SetField(ObjectAt(0), 0xD8, &nullHead, sizeof(nullHead));
    objectStorage[0x29] = 0x01; // bIsBIGBuilding
    CHECK(IsObjectPointerValid(ObjectAt(0)));
    objectStorage[0x29] = 0xFE; // other flag bits do not count
    CHECK(!IsObjectPointerValid(ObjectAt(0)));
    objectStorage[0x29] = 0x01;
    SetField(ObjectAt(0), 0xD8, &head, sizeof(head));
    objectFlags[0] = 0x80;
    CHECK(!IsObjectPointerValid(ObjectAt(0)));
    objectFlags[0] = 0x00;
    CHECK(!IsObjectPointerValid(nullptr));

    // IsVehiclePointerValid: occupied but not in world is
    // invalid; entry head or base type 8 (FAKE_PLANE) alone
    // makes it valid; other base types do not; a free slot
    // stays invalid even with both set.
    CHECK(!IsVehiclePointerValid(VehicleAt(2)));
    int32 baseType = 8;
    SetField(VehicleAt(2), 0x734, &baseType, sizeof(baseType));
    CHECK(IsVehiclePointerValid(VehicleAt(2)));
    baseType = 7;
    SetField(VehicleAt(2), 0x734, &baseType, sizeof(baseType));
    CHECK(!IsVehiclePointerValid(VehicleAt(2)));
    SetField(VehicleAt(2), 0xD8, &head, sizeof(head));
    CHECK(IsVehiclePointerValid(VehicleAt(2)));
    baseType = 8;
    SetField(VehicleAt(2), 0x734, &baseType, sizeof(baseType));
    vehicleFlags[2] = 0x80;
    CHECK(!IsVehiclePointerValid(VehicleAt(2)));
    vehicleFlags[2] = 0x01;
    CHECK(!IsVehiclePointerValid(nullptr));

    if (failures == 0)
        std::printf("test_pools_template: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
