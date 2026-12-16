// Host tests for VehicleSaveStructure.cpp (CVehicleSaveStructure,
// 2 ledger symbols). Every external is already reversed elsewhere,
// so all stubs below are weak and functional (out-of-line, so the
// real TUs win when linked into gtarev); there are no
// not-yet-reversed externals. No libc/libm/std::/global new/delete
// or vtable/typeinfo stubs. Vehicles are raw storage at the DWARF
// offsets, so no real ctor runs and no vptr is asserted.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2
//       tests/test_vehicle_save_structure.cpp
//       source/game/Vehicles/VehicleSaveStructure.cpp
//       -o /tmp/test_vehicle_save_structure
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/VehicleSaveStructure.h"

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

// --- recording state ---------------------------------------------
static int seq = 0;
static int seqSerializeAssign = 0, seqMatrixCtor = 0, seqSetMatrix = 0;
static int seqMatrixDtor = 0, seqSetCreatedBy = 0;
static const void* assignThis = nullptr;
static const void* assignSrc = nullptr;
static uint8 colour1AtAssign = 0;
static const void* ctorSrc = nullptr;
static char matrixAtSetMatrix[0x50];
static const void* setMatrixThis = nullptr;
static uint8 colour1AtSetMatrix = 0;
static int32 createdByArg = -1;
static bool createdByFlag = false;
static uint64 vehicleFlagsAtCreatedBy = 0;
static float healthAtCreatedBy = 0.0f;

// --- weak stubs: already reversed --------------------------------
// Mirror the reversed bodies' observable behaviour.
#define WEAK(ret, name, mangled, args)                                  \
    extern "C" __attribute__((weak)) ret name args asm(mangled);        \
    extern "C" __attribute__((weak)) ret name args

// CMatrixSerialize::operator= (Maths.cpp): 0x40 copy, m_pRwMat
// zeroed, m_owner untouched.
WEAK(void*, stub_SerializeAssign, "_ZN16CMatrixSerializeaSERK7CMatrix",
     (void* self, const void* other)) {
    seqSerializeAssign = ++seq;
    assignThis = self;
    assignSrc = other;
    colour1AtAssign = At<uint8>(self, 0x49);
    std::memcpy(self, other, 0x40);
    At<uint32>(self, 0x40) = 0;
    return self;
}
// CMatrix(CMatrixSerialize) (Matrix.cpp): 0x40 copy; m_pRwMat /
// m_owner from the canonical header's default member init.
WEAK(void, stub_MatrixCtor, "_ZN7CMatrixC1ERK16CMatrixSerialize",
     (void* self, const void* other)) {
    seqMatrixCtor = ++seq;
    ctorSrc = other;
    std::memcpy(self, other, 0x40);
    At<void*>(self, 0x40) = nullptr;
    At<uint32>(self, 0x48) = 0;
}
WEAK(void, stub_MatrixDtor, "_ZN7CMatrixD1Ev", (void*)) {
    seqMatrixDtor = ++seq;
}
WEAK(void, stub_SetMatrix, "_ZN10CPlaceable9SetMatrixERK7CMatrix",
     (void* self, const void* matrix)) {
    seqSetMatrix = ++seq;
    setMatrixThis = self;
    std::memcpy(matrixAtSetMatrix, matrix, 0x50);
    colour1AtSetMatrix = At<uint8>(self, 0x574);
}
// CVehicle::SetVehicleCreatedBy (Vehicle.cpp): writes the byte
// only when it changes (car-count calls omitted in the stub).
WEAK(void, stub_SetCreatedBy, "_ZN8CVehicle19SetVehicleCreatedByEib",
     (void* self, int32 createdBy, bool flag)) {
    seqSetCreatedBy = ++seq;
    createdByArg = createdBy;
    createdByFlag = flag;
    vehicleFlagsAtCreatedBy = At<uint64>(self, 0x568);
    healthAtCreatedBy = At<float>(self, 0x634);
    if (At<uint8>(self, 0x610) != createdBy)
        At<uint8>(self, 0x610) = static_cast<uint8>(createdBy);
}

// --- fixtures ------------------------------------------------------
alignas(16) static char vehicleBuf[0x758];
alignas(16) static char matrixBuf[0x50];

static void FillVehicle() {
    std::memset(vehicleBuf, 0xEE, sizeof(vehicleBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    for (int i = 0; i < 16; ++i)
        At<float>(matrixBuf, 4 * i) = 100.0f + i;
    At<void*>(matrixBuf, 0x40) = vehicleBuf; // m_pRwMat sentinel
    At<uint32>(matrixBuf, 0x48) = 7;         // m_owner sentinel
    At<void*>(vehicleBuf, 0x18) = matrixBuf; // m_pMat
    At<uint64>(vehicleBuf, 0x568) = 0x0123456789ABCDEFull;
    At<uint8>(vehicleBuf, 0x574) = 10;
    At<uint8>(vehicleBuf, 0x575) = 11;
    At<uint8>(vehicleBuf, 0x576) = 12;
    At<uint8>(vehicleBuf, 0x577) = 13;
    At<uint16>(vehicleBuf, 0x59C) = 0xBEEF;
    At<uint8>(vehicleBuf, 0x5EC) = 3;
    At<float>(vehicleBuf, 0x600) = 0.25f;
    At<float>(vehicleBuf, 0x608) = 0.5f;
    At<float>(vehicleBuf, 0x60C) = 0.75f;
    At<uint8>(vehicleBuf, 0x610) = 2;
    At<float>(vehicleBuf, 0x634) = 987.5f;
    At<int32>(vehicleBuf, 0x684) = 4;
    At<uint32>(vehicleBuf, 0x64) = 0xDEADBEEFu;
    At<float>(vehicleBuf, 0xB0) = 1500.0f;
    At<float>(vehicleBuf, 0xB4) = 3000.0f;
    At<float>(vehicleBuf, 0xC4) = 0.8f;
}

int main() {
    // Layout (DWARF Vehicle.h:841, size 0x80).
    CHECK(sizeof(CVehicleSaveStructure) == 0x80);
    CHECK(offsetof(CVehicleSaveStructure, m_Matrix) == 0x00);
    CHECK(offsetof(CVehicleSaveStructure, m_VehicleCreatedBy) == 0x48);
    CHECK(offsetof(CVehicleSaveStructure, m_Colour1) == 0x49);
    CHECK(offsetof(CVehicleSaveStructure, m_CarAlarmState) == 0x4E);
    CHECK(offsetof(CVehicleSaveStructure, m_nMaxPassengers) == 0x50);
    CHECK(offsetof(CVehicleSaveStructure, m_fSteerAngle) == 0x54);
    CHECK(offsetof(CVehicleSaveStructure, m_nVehicleFlags) == 0x60);
    CHECK(offsetof(CVehicleSaveStructure, m_nHealth) == 0x68);
    CHECK(offsetof(CVehicleSaveStructure, m_eDoorLockState) == 0x6C);
    CHECK(offsetof(CVehicleSaveStructure, m_nPhysicalFlags) == 0x70);
    CHECK(offsetof(CVehicleSaveStructure, m_fBuoyancyConstant) == 0x7C);

    // --- Construct -------------------------------------------------
    {
        FillVehicle();
        alignas(16) static char saveBuf[0x80];
        std::memset(saveBuf, 0xEE, sizeof(saveBuf));
        auto* save = reinterpret_cast<CVehicleSaveStructure*>(saveBuf);
        seq = 0;
        save->Construct(reinterpret_cast<CVehicle*>(vehicleBuf));

        // Matrix first, from *vehicle->m_pMat, before any field.
        CHECK(seqSerializeAssign == 1);
        CHECK(assignThis == saveBuf);
        CHECK(assignSrc == matrixBuf);
        CHECK(colour1AtAssign == 0xEE);
        CHECK(std::memcmp(saveBuf, matrixBuf, 0x40) == 0);
        CHECK(save->m_Matrix.m_pRwMat == 0);
        CHECK(At<uint8>(saveBuf, 0x44) == 0xEE); // m_owner untouched

        CHECK(save->m_VehicleCreatedBy == 2);
        CHECK(save->m_Colour1 == 10 && save->m_Colour2 == 11 &&
              save->m_Colour3 == 12 && save->m_Colour4 == 13);
        CHECK(save->m_CarAlarmState == 0xBEEF);
        CHECK(save->m_nMaxPassengers == 3);
        CHECK(save->m_fSteerAngle == 0.25f);
        CHECK(save->m_fGasPedal == 0.5f);
        CHECK(save->m_fBrakePedal == 0.75f);
        CHECK(At<uint64>(saveBuf, 0x60) == 0x0123456789ABCDEFull);
        CHECK(save->m_nHealth == 987.5f);
        CHECK(save->m_eDoorLockState == CARLOCK_LOCKED_PLAYER_INSIDE);
        CHECK(At<uint32>(saveBuf, 0x70) == 0xDEADBEEFu);
        CHECK(save->m_fMass == 1500.0f);
        CHECK(save->m_fTurnMass == 3000.0f);
        CHECK(save->m_fBuoyancyConstant == 0.8f);
        // Padding never written.
        CHECK(At<uint8>(saveBuf, 0x4D) == 0xEE);
        CHECK(At<uint8>(saveBuf, 0x51) == 0xEE &&
              At<uint8>(saveBuf, 0x52) == 0xEE &&
              At<uint8>(saveBuf, 0x53) == 0xEE);
    }

    // --- Extract ---------------------------------------------------
    {
        CVehicleSaveStructure save{};
        for (int i = 0; i < 16; ++i)
            At<float>(&save.m_Matrix, 4 * i) = 200.0f + i;
        save.m_Matrix.m_pRwMat = 0x12345678;
        save.m_Matrix.m_owner = true;
        save.m_VehicleCreatedBy = 5;
        save.m_Colour1 = 20;
        save.m_Colour2 = 21;
        save.m_Colour3 = 22;
        save.m_Colour4 = 23;
        save.m_CarAlarmState = 0x1234;
        save.m_nMaxPassengers = 7;
        save.m_fSteerAngle = -0.25f;
        save.m_fGasPedal = 0.125f;
        save.m_fBrakePedal = 0.375f;
        At<uint64>(&save, 0x60) = 0xFEDCBA9876543210ull;
        save.m_nHealth = 555.25f;
        save.m_eDoorLockState = CARLOCK_LOCKED;
        At<uint32>(&save, 0x70) = 0x0BADF00Du;
        save.m_fMass = 999.0f;
        save.m_fTurnMass = 1999.0f;
        save.m_fBuoyancyConstant = 0.6f;

        FillVehicle(); // sentinels everywhere, createdBy = 2
        seq = 0;
        save.Extract(reinterpret_cast<CVehicle*>(vehicleBuf));

        // Matrix ctor -> SetMatrix -> dtor, all before field copies
        // and before SetVehicleCreatedBy.
        CHECK(seqMatrixCtor == 1 && seqSetMatrix == 2 &&
              seqMatrixDtor == 3 && seqSetCreatedBy == 4);
        CHECK(ctorSrc == &save.m_Matrix);
        CHECK(setMatrixThis == vehicleBuf);
        CHECK(std::memcmp(matrixAtSetMatrix, &save.m_Matrix, 0x40) == 0);
        CHECK(At<void*>(matrixAtSetMatrix, 0x40) == nullptr);
        CHECK(At<uint32>(matrixAtSetMatrix, 0x48) == 0);
        CHECK(colour1AtSetMatrix == 10); // not yet overwritten

        // SetVehicleCreatedBy(saved byte, true), after vehicle
        // flags, before health.
        CHECK(createdByArg == 5 && createdByFlag == true);
        CHECK(vehicleFlagsAtCreatedBy == 0xFEDCBA9876543210ull);
        CHECK(healthAtCreatedBy == 987.5f);
        CHECK(At<uint8>(vehicleBuf, 0x610) == 5);

        CHECK(At<uint8>(vehicleBuf, 0x574) == 20);
        CHECK(At<uint8>(vehicleBuf, 0x575) == 21);
        CHECK(At<uint8>(vehicleBuf, 0x576) == 22);
        CHECK(At<uint8>(vehicleBuf, 0x577) == 23);
        CHECK(At<uint16>(vehicleBuf, 0x59C) == 0x1234);
        CHECK(At<uint8>(vehicleBuf, 0x5EC) == 7);
        CHECK(At<float>(vehicleBuf, 0x600) == -0.25f);
        CHECK(At<float>(vehicleBuf, 0x608) == 0.125f);
        CHECK(At<float>(vehicleBuf, 0x60C) == 0.375f);
        CHECK(At<uint64>(vehicleBuf, 0x568) == 0xFEDCBA9876543210ull);
        CHECK(At<float>(vehicleBuf, 0x634) == 555.25f);
        CHECK(At<int32>(vehicleBuf, 0x684) == 2);
        CHECK(At<uint32>(vehicleBuf, 0x64) == 0x0BADF00Du);
        CHECK(At<float>(vehicleBuf, 0xB0) == 999.0f);
        CHECK(At<float>(vehicleBuf, 0xB4) == 1999.0f);
        CHECK(At<float>(vehicleBuf, 0xC4) == 0.6f);
        // Neighbours untouched: 2nd steer, forced seed, comp1,
        // mass multiplier, createdBy padding.
        CHECK(At<uint32>(vehicleBuf, 0x604) == 0xEEEEEEEEu);
        CHECK(At<uint16>(vehicleBuf, 0x59E) == 0xEEEE);
        CHECK(At<uint8>(vehicleBuf, 0x578) == 0xEE);
        CHECK(At<uint32>(vehicleBuf, 0xB8) == 0xEEEEEEEEu);
        CHECK(At<uint8>(vehicleBuf, 0x611) == 0xEE);
    }

    // --- Round trip --------------------------------------------------
    {
        FillVehicle();
        CVehicleSaveStructure save{};
        save.Construct(reinterpret_cast<CVehicle*>(vehicleBuf));
        std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
        At<void*>(vehicleBuf, 0x18) = matrixBuf;
        save.Extract(reinterpret_cast<CVehicle*>(vehicleBuf));
        CHECK(At<uint8>(vehicleBuf, 0x574) == 10);
        CHECK(At<uint16>(vehicleBuf, 0x59C) == 0xBEEF);
        CHECK(At<uint64>(vehicleBuf, 0x568) == 0x0123456789ABCDEFull);
        CHECK(At<uint8>(vehicleBuf, 0x610) == 2);
        CHECK(At<float>(vehicleBuf, 0x634) == 987.5f);
        CHECK(At<uint32>(vehicleBuf, 0x64) == 0xDEADBEEFu);
        CHECK(At<float>(vehicleBuf, 0xC4) == 0.8f);
        CHECK(std::memcmp(matrixAtSetMatrix, matrixBuf, 0x40) == 0);
    }

    if (failures == 0)
        std::printf("test_vehicle_save_structure: all checks passed\n");
    return failures ? 1 : 0;
}
