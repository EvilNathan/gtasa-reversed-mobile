// Host tests for StoredCar.cpp (CStoredCar, 2 ledger
// symbols). Every external is already reversed elsewhere, so
// all stubs below are weak and functional (out-of-line, so
// the real TUs win when linked into gtarev and these win
// over tests/collision_stubs.cpp's weak-inert stubs by link
// order); there are no not-yet-reversed externals. No
// libc/libm/std::/global new/delete or vtable/typeinfo stubs
// (CVehicle::operator new is the class pool allocator, a
// reversed external). Vehicles are raw storage at the DWARF
// offsets, so no real ctor runs and no vptr is asserted.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2
//       tests/test_stored_car.cpp
//       source/game/Vehicles/StoredCar.cpp
//       -o /tmp/test_stored_car
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/StoredCar.h"
#include "../source/game/Vehicles/Vehicle.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/ModelInfo/ModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- recording / control state ---------------------------------
static int requestModelCalls = 0, requestModelArg = -1;
static int requestModelFlags = -1;
static int requestUpgradeCalls = 0, requestUpgradeArgs[15];
static int hasUpgradeCalls = 0;
static bool upgradeLoaded = true;
static int ctorId = -1, ctorModel = -1, ctorCreatedBy = -1;
static int ctorCreatedBy2 = -1, ctorCalls = 0;
static int8 compsAtCtor[2] = {0, 0};
static std::size_t allocSize = 0;
static int32 ctorBaseType = 0;
static int remapIndex = 3, setRemapArg = -999, setRemapCalls = 0;
static int setupUpgradesCalls = 0;
static int16 upgradesAtSetup[15];

alignas(16) static char vehicleBuf[0xC68];
alignas(16) static char matrixBuf[0x50];
alignas(16) static char modelInfoBuf[0x100];

// --- weak stubs: already reversed ------------------------------
#define WEAK(ret, name, mangled, args)                                  \
    extern "C" __attribute__((weak)) ret name args asm(mangled);        \
    extern "C" __attribute__((weak)) ret name args

WEAK(void, stub_RequestModel, "_ZN10CStreaming12RequestModelEii",
     (int32 model, int32 flags)) {
    ++requestModelCalls;
    requestModelArg = model;
    requestModelFlags = flags;
}
WEAK(void, stub_RequestUpgrade,
     "_ZN10CStreaming21RequestVehicleUpgradeEii",
     (int32 model, int32)) {
    if (requestUpgradeCalls < 15)
        requestUpgradeArgs[requestUpgradeCalls] = model;
    ++requestUpgradeCalls;
}
WEAK(bool, stub_HasUpgrade,
     "_ZN10CStreaming23HasVehicleUpgradeLoadedEi", (int32)) {
    ++hasUpgradeCalls;
    return upgradeLoaded;
}
WEAK(void*, stub_VehicleNew, "_ZN8CVehiclenwEm", (std::size_t size)) {
    allocSize = size;
    std::memset(vehicleBuf, 0xEE, sizeof(vehicleBuf));
    return vehicleBuf;
}
static void CtorSetup(void* self, int id, int32 model, uint8 by) {
    ++ctorCalls;
    ctorId = id;
    ctorModel = model;
    ctorCreatedBy = by;
    compsAtCtor[0] = CVehicleModelInfo::ms_compsToUse[0];
    compsAtCtor[1] = CVehicleModelInfo::ms_compsToUse[1];
    std::memset(self, 0, 0x758);
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    At<void*>(self, 0x18) = matrixBuf;      // m_pMat
    At<int16>(self, 0x32) = int16(model);   // m_nModelIndex
    At<uint8>(self, 0x5A) = 0xFA;           // m_info type2/status31
    At<void*>(self, 0x5A0) = matrixBuf;     // pDriver non-null
    At<uint64>(self, 0x568) = ~0ull;        // vehicle flags
    At<uint8>(self, 0x800) = 0xE0;          // bike/bmx flags byte
    At<uint8>(self, 0x61A) = 0xFF;          // bomb byte
    At<uint8>(self, 0x232) = 0xEE;
    At<int32>(self, 0x684) = 7;             // door lock
    At<int32>(self, 0x734) = ctorBaseType;  // m_baseVehicleType
}
#define CTOR(name, mangled, id)                                         \
    WEAK(void, name, mangled, (void* self, int32 model, uint8 by)) {    \
        CtorSetup(self, id, model, by);                                 \
    }
CTOR(stub_CtorMonster, "_ZN13CMonsterTruckC1Eih", 1)
CTOR(stub_CtorQuad, "_ZN9CQuadBikeC1Eih", 2)
CTOR(stub_CtorHeli, "_ZN5CHeliC1Eih", 3)
CTOR(stub_CtorPlane, "_ZN6CPlaneC1Eih", 4)
CTOR(stub_CtorBoat, "_ZN5CBoatC1Eih", 5)
CTOR(stub_CtorBike, "_ZN5CBikeC1Eih", 9)
CTOR(stub_CtorBmx, "_ZN4CBmxC1Eih", 10)
CTOR(stub_CtorTrailer, "_ZN8CTrailerC1Eih", 11)
WEAK(void, stub_CtorAuto, "_ZN11CAutomobileC1Eihh",
     (void* self, int32 model, uint8 by, uint8 by2)) {
    CtorSetup(self, 0, model, by);
    ctorCreatedBy2 = by2;
}
WEAK(int32, stub_GetRemap, "_ZN8CVehicle13GetRemapIndexEv", (void*)) {
    return remapIndex;
}
WEAK(void, stub_SetupUpgrades, "_ZN8CVehicle22SetupUpgradesAfterLoadEv",
     (void* self)) {
    ++setupUpgradesCalls;
    for (int i = 0; i < 15; ++i)
        upgradesAtSetup[i] = At<int16>(self, 0x57A + 2 * i);
    // Engine on + remap-colour bit off: RestoreCar must flip
    // both after this call.
    At<uint64>(self, 0x568) |= 0x10;
    At<uint64>(self, 0x568) &= ~(1ull << 58);
}
WEAK(void, stub_SetRemap, "_ZN8CVehicle8SetRemapEi",
     (void*, int32 index)) {
    ++setRemapCalls;
    setRemapArg = index;
}

__attribute__((weak)) CStreamingInfo
    CStreaming::ms_aInfoForModel[26316];
__attribute__((weak)) int8 CVehicleModelInfo::ms_compsToUse[2] = {
    -2, -2};
__attribute__((weak)) CBaseModelInfo*
    CModelInfo::ms_modelInfoPtrs[20000];

// --- fixtures ----------------------------------------------------
static CStoredCar MakeStored() {
    CStoredCar car{};
    car.CoorX = 10.0f;
    car.CoorY = -20.0f;
    car.CoorZ = 3.5f;
    car.FlagsLocal = 0x12345678;
    car.Bits = 0;
    car.ModelIndex = 411;
    for (int i = 0; i < 15; ++i)
        car.CarMods[i] = -1;
    car.Colour1 = 1;
    car.Colour2 = 2;
    car.Colour3 = 3;
    car.Colour4 = 4;
    car.RadioStation = 7;
    car.Comp1 = 5;
    car.Comp2 = -6;
    car.BombOnBoard = 3;
    car.PaintJob = -2;
    car.m_nNitroBoosts = 9;
    car.iFrontX = 50;
    car.iFrontY = -25;
    car.iFrontZ = 0;
    return car;
}

static void ResetRestore(int32 vehicleType) {
    requestModelCalls = requestUpgradeCalls = hasUpgradeCalls = 0;
    ctorCalls = setupUpgradesCalls = setRemapCalls = 0;
    ctorId = ctorModel = ctorCreatedBy = ctorCreatedBy2 = -1;
    allocSize = 0;
    upgradeLoaded = true;
    ctorBaseType = 0;
    CVehicleModelInfo::ms_compsToUse[0] = -2;
    CVehicleModelInfo::ms_compsToUse[1] = -2;
    CStreaming::ms_aInfoForModel[411].m_status = 1;
    std::memset(modelInfoBuf, 0, sizeof(modelInfoBuf));
    At<int32>(modelInfoBuf, 0x6C) = vehicleType;
    CModelInfo::ms_modelInfoPtrs[411] =
        reinterpret_cast<CBaseModelInfo*>(modelInfoBuf);
}

int main() {
    // Layout (DWARF garages.h:50, size 0x40).
    CHECK(sizeof(CStoredCar) == 0x40);
    CHECK(offsetof(CStoredCar, FlagsLocal) == 0x0C);
    CHECK(offsetof(CStoredCar, Bits) == 0x10);
    CHECK(offsetof(CStoredCar, ModelIndex) == 0x12);
    CHECK(offsetof(CStoredCar, CarMods) == 0x14);
    CHECK(offsetof(CStoredCar, Colour1) == 0x32);
    CHECK(offsetof(CStoredCar, RadioStation) == 0x36);
    CHECK(offsetof(CStoredCar, Comp1) == 0x37);
    CHECK(offsetof(CStoredCar, BombOnBoard) == 0x39);
    CHECK(offsetof(CStoredCar, iFrontX) == 0x3C);

    // --- StoreCar ------------------------------------------------
    {
        alignas(16) static char veh[0x758];
        alignas(16) static char mat[0x50];
        std::memset(veh, 0, sizeof(veh));
        std::memset(mat, 0, sizeof(mat));
        At<void*>(veh, 0x18) = mat;
        At<float>(mat, 0x30) = 1.5f;   // tx
        At<float>(mat, 0x34) = -2.5f;  // ty
        At<float>(mat, 0x38) = 3.5f;   // tz
        At<float>(mat, 0x10) = 0.999f; // front x -> 99 (trunc)
        At<float>(mat, 0x14) = -0.999f;
        At<float>(mat, 0x18) = 1.5f;   // 150 wraps int8 -> -106
        At<int16>(veh, 0x32) = 411;
        At<uint32>(veh, 0x64) = (1u << 18) | (1u << 23) |
                                (1u << 21) | (1u << 0);
        At<uint8>(veh, 0x246) = 12;    // radio
        At<uint32>(veh, 0x4B8) = (1u << 17) | 0x55;
        At<uint8>(veh, 0x56E) = 0x10;  // upgraded stereo
        At<uint8>(veh, 0x574) = 10;
        At<uint8>(veh, 0x575) = 11;
        At<uint8>(veh, 0x576) = 12;
        At<uint8>(veh, 0x577) = 13;
        At<int8>(veh, 0x578) = 4;
        At<int8>(veh, 0x579) = -5;
        for (int i = 0; i < 15; ++i)
            At<int16>(veh, 0x57A + 2 * i) = int16(100 + i);
        At<uint8>(veh, 0x5EE) = 6;     // nitro
        At<uint8>(veh, 0x61A) = 0xF8 | 5;
        At<int32>(veh, 0x734) = 0;
        remapIndex = 200;              // truncates to int8 -56

        CStoredCar car{};
        car.Bits = 0xFF00;             // upper byte must clear
        car.BombOnBoard = 1;
        car.StoreCar(reinterpret_cast<CVehicle*>(veh));
        CHECK(car.ModelIndex == 411);
        CHECK(car.CoorX == 1.5f && car.CoorY == -2.5f &&
              car.CoorZ == 3.5f);
        CHECK(car.iFrontX == 99 && car.iFrontY == -99 &&
              car.iFrontZ == -106);
        CHECK(car.Colour1 == 10 && car.Colour4 == 13);
        CHECK(car.RadioStation == 12);
        CHECK(car.FlagsLocal == ((1u << 17) | 0x55));
        CHECK(car.Comp1 == 4 && car.Comp2 == -5);
        // bits 0,2,4,5,6 set; 1,3,7 clear
        CHECK(car.Bits == (0x01 | 0x04 | 0x10 | 0x20 | 0x40));
        CHECK(car.BombOnBoard == 5);
        CHECK(car.CarMods[0] == 100 && car.CarMods[14] == 114);
        CHECK(car.PaintJob == -56);
        CHECK(car.m_nNitroBoosts == 6);

        // Bomb stale for base type other than 0/9, stored for 9.
        At<int32>(veh, 0x734) = 1;
        car.BombOnBoard = 2;
        car.StoreCar(reinterpret_cast<CVehicle*>(veh));
        CHECK(car.BombOnBoard == 2);
        At<int32>(veh, 0x734) = 9;
        car.StoreCar(reinterpret_cast<CVehicle*>(veh));
        CHECK(car.BombOnBoard == 5);

        // All physical/stereo/hFlags bits set -> Bits 0xFF.
        At<uint32>(veh, 0x64) = ~0u;
        At<uint32>(veh, 0x4B8) = ~0u;
        car.StoreCar(reinterpret_cast<CVehicle*>(veh));
        CHECK(car.Bits == 0xFF);
    }

    // --- RestoreCar: type switch ---------------------------------
    {
        struct Case {
            int32 type;
            int ctor;
            std::size_t size;
        };
        const Case cases[] = {
            {-1, 0, 0xBC8}, {0, 0, 0xBC8},  {1, 1, 0xBE0},
            {2, 2, 0xC00},  {3, 3, 0xC60},  {4, 4, 0xC68},
            {5, 5, 0x9E0},  {6, 0, 0xBC8},  {7, 0, 0xBC8},
            {8, 0, 0xBC8},  {9, 9, 0xA18},  {10, 10, 0xA40},
            {11, 11, 0xC38}, {12, 0, 0xBC8},
        };
        for (const Case& c : cases) {
            ResetRestore(c.type);
            CStoredCar car = MakeStored();
            CVehicle* v = car.RestoreCar();
            CHECK(v == reinterpret_cast<CVehicle*>(vehicleBuf));
            CHECK(ctorId == c.ctor);
            CHECK(allocSize == c.size);
            CHECK(ctorModel == 411 && ctorCreatedBy == 1);
            if (c.ctor == 0)
                CHECK(ctorCreatedBy2 == 1);
            // Ctor preset 0xE0; only bike/bmx OR in 0x10.
            CHECK(At<uint8>(v, 0x800) ==
                  ((c.type == 9 || c.type == 10) ? 0xF0 : 0xE0));
            CHECK(compsAtCtor[0] == 5 && compsAtCtor[1] == -6);
        }
    }

    // --- RestoreCar: full state ----------------------------------
    {
        ResetRestore(0);
        CStoredCar car = MakeStored();
        car.Bits = 0xFF;
        car.CarMods[0] = 1000;
        car.CarMods[14] = 2000;
        CVehicle* v = car.RestoreCar();
        CHECK(v != nullptr);
        CHECK(requestModelCalls == 1 && requestModelArg == 411 &&
              requestModelFlags == 8);
        CHECK(requestUpgradeCalls == 2 &&
              requestUpgradeArgs[0] == 1000 &&
              requestUpgradeArgs[1] == 2000);
        CHECK(hasUpgradeCalls == 2);
        // Matrix: pos, front (.5,-.25,0), right (-.25,-.5,0), up +Z
        CHECK(At<float>(matrixBuf, 0x30) == 10.0f);
        CHECK(At<float>(matrixBuf, 0x34) == -20.0f);
        CHECK(At<float>(matrixBuf, 0x38) == 3.5f);
        CHECK(At<float>(matrixBuf, 0x10) == 0.5f);
        CHECK(At<float>(matrixBuf, 0x14) == -0.25f);
        CHECK(At<float>(matrixBuf, 0x18) == 0.0f);
        CHECK(At<float>(matrixBuf, 0x00) == -0.25f);
        CHECK(At<float>(matrixBuf, 0x04) == -0.5f);
        CHECK(At<float>(matrixBuf, 0x08) == 0.0f);
        CHECK(At<float>(matrixBuf, 0x20) == 0.0f);
        CHECK(At<float>(matrixBuf, 0x24) == 0.0f);
        CHECK(At<float>(matrixBuf, 0x28) == 1.0f);
        CHECK(At<uint8>(v, 0x5A) == 0x22); // status 4, type 2
        CHECK(At<void*>(v, 0x5A0) == nullptr);
        CHECK(At<uint8>(v, 0x246) == 7);
        CHECK(At<int32>(v, 0x684) == 1);
        CHECK(At<uint8>(v, 0x61A) == (0xF8 | 3)); // bomb, type 0
        CHECK(At<uint32>(v, 0x64) ==
              ((1u << 18) | (1u << 19) | (1u << 23) | (1u << 20) |
               (1u << 21)));
        CHECK(At<uint32>(v, 0x4B8) ==
              (0x12345678u | (1u << 17) | (1u << 19)));
        CHECK(At<uint8>(v, 0x232) == 1);
        // flags: ~0 masked (bits 7,17 clear), owned set, bit5
        // adds owned+stereo, then engine off + bit58 on.
        const uint64 expectFlags =
            ((((~0ull & 0xFFFFFFFFFFFDFF7Full) | 0x20000) |
              0x10000000020000ull) &
             ~0x10ull) |
            (1ull << 58);
        CHECK(At<uint64>(v, 0x568) == expectFlags);
        CHECK(setupUpgradesCalls == 1);
        CHECK(upgradesAtSetup[0] == 1000 &&
              upgradesAtSetup[1] == -1 &&
              upgradesAtSetup[14] == 2000);
        CHECK(setRemapCalls == 1 && setRemapArg == -2);
        CHECK(At<int8>(v, 0x5EE) == 9);
        CHECK(At<uint8>(v, 0x574) == 1 && At<uint8>(v, 0x577) == 4);
    }

    // Bits clear: nothing ORed, byte 0x232 untouched.
    {
        ResetRestore(0);
        CStoredCar car = MakeStored();
        CVehicle* v = car.RestoreCar();
        CHECK(At<uint32>(v, 0x64) == 0);
        CHECK(At<uint32>(v, 0x4B8) == 0x12345678u);
        CHECK(At<uint8>(v, 0x232) == 0xEE);
    }

    // Bomb asymmetry: base type 9 restores bits but not bomb.
    {
        ResetRestore(0);
        ctorBaseType = 9;
        CStoredCar car = MakeStored();
        car.Bits = 0x01;
        CVehicle* v = car.RestoreCar();
        CHECK(At<uint8>(v, 0x61A) == 0xFF);
        CHECK(At<uint32>(v, 0x64) == (1u << 18));
    }

    // --- RestoreCar: early returns -------------------------------
    {
        ResetRestore(0);
        CStreaming::ms_aInfoForModel[411].m_status = 0;
        CStoredCar car = MakeStored();
        car.CarMods[3] = 1000;
        CHECK(car.RestoreCar() == nullptr);
        CHECK(requestModelCalls == 1 && requestUpgradeCalls == 1);
        CHECK(hasUpgradeCalls == 0 && ctorCalls == 0);
        CHECK(CVehicleModelInfo::ms_compsToUse[0] == -2);
    }
    {
        ResetRestore(0);
        upgradeLoaded = false;
        CStoredCar car = MakeStored();
        car.CarMods[3] = 1000;
        CHECK(car.RestoreCar() == nullptr);
        CHECK(hasUpgradeCalls == 1 && ctorCalls == 0);
        CHECK(CVehicleModelInfo::ms_compsToUse[0] == -2);
    }

    if (failures == 0)
        std::printf("test_stored_car: all checks passed\n");
    return failures ? 1 : 0;
}
