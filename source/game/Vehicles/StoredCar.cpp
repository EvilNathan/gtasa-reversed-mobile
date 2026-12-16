// CStoredCar::StoreCar / RestoreCar — originals in
// Control/garages.cpp, reimplemented from the arm64
// disassembly of the locked target build (StoreCar
// 0x3D9914, RestoreCar 0x3D9B60). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks kept as-is (see notes).

#include "StoredCar.h"

#include "Vehicle.h" // CVehicle, CVehicleModelInfo
#include "../Core/Streaming.h"     // CStreaming, CStreamingInfo
#include "../ModelInfo/ModelInfo.h" // CModelInfo::ms_modelInfoPtrs

// Subclass ctors (all reversed) are reached through asm
// labels: the subclass headers cannot be included together
// with Garage.h/AudioEngine.h (placeholder CAudioEngine in
// Automobile.h, CLink in Bike.h vs Streaming.h; TERAMATI by
// compiling the combinations). Sizes are the operator-new
// immediates in RestoreCar, matching each header's
// VALIDATE_SIZE. Dedupe when those headers can co-include.
extern "C" {
void ctorMonsterTruck(void*, int32, uint8)
    asm("_ZN13CMonsterTruckC1Eih"); // 0x697D68, size 0xBE0
void ctorQuadBike(void*, int32, uint8)
    asm("_ZN9CQuadBikeC1Eih"); // 0x69DA18, size 0xC00
void ctorHeli(void*, int32, uint8)
    asm("_ZN5CHeliC1Eih"); // 0x693764, size 0xC60
void ctorPlane(void*, int32, uint8)
    asm("_ZN6CPlaneC1Eih"); // 0x698F58, size 0xC68
void ctorBoat(void*, int32, uint8)
    asm("_ZN5CBoatC1Eih"); // 0x68CC18, size 0x9E0
void ctorBike(void*, int32, uint8)
    asm("_ZN5CBikeC1Eih"); // 0x681404, size 0xA18
void ctorBmx(void*, int32, uint8)
    asm("_ZN4CBmxC1Eih"); // 0x68A7D8, size 0xA40
void ctorTrailer(void*, int32, uint8)
    asm("_ZN8CTrailerC1Eih"); // 0x69E6A4, size 0xC38
void ctorAutomobile(void*, int32, uint8, uint8)
    asm("_ZN11CAutomobileC1Eihh"); // 0x66E500, size 0xBC8
} // extern "C"

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Vehicle fields with no canonical name at these offsets:
// +0x246 radio station byte inside m_VehicleAudioEntity,
// +0x232 byte set with the upgraded-stereo bit (name BELUM
// TERBUKTI), +0x800 CBike/CBmx flags byte.
uint8& RadioStationByte(CVehicle* vehicle) {
    return At<uint8>(vehicle, 0x246);
}

template <std::size_t Size>
CVehicle* make(void (*ctor)(void*, int32, uint8), int32 model) {
    void* mem = CVehicle::operator new(Size);
    ctor(mem, model, 1);
    return static_cast<CVehicle*>(mem);
}

} // namespace

// 0x3D9914
void CStoredCar::StoreCar(CVehicle* vehicle) {
    ModelIndex = static_cast<uint16>(vehicle->m_nModelIndex);
    // GetPosition inlined (m_pMat ? t : m_transform), but the
    // front vector below dereferences m_pMat with NO null
    // check, so a matrix-less vehicle crashes here (quirk).
    const CVector pos = vehicle->GetPosition();
    CoorX = pos.x;
    CoorY = pos.y;
    CoorZ = pos.z;
    const CMatrix* mat = vehicle->m_pMat;
    iFrontX = static_cast<int8>(mat->xy * 100.0f);
    iFrontY = static_cast<int8>(mat->yy * 100.0f);
    iFrontZ = static_cast<int8>(mat->zy * 100.0f);
    Colour1 = vehicle->m_colour1;
    Colour2 = vehicle->m_colour2;
    Colour3 = vehicle->m_colour3;
    Colour4 = vehicle->m_colour4;
    RadioStation = RadioStationByte(vehicle);
    FlagsLocal = vehicle->hFlagsLocal;
    Comp1 = vehicle->m_comp1;
    Comp2 = vehicle->m_comp2;

    // Bits: physical flags 18/19/23/20/21, upgraded stereo,
    // then hFlagsLocal 17/19. Upper byte always zeroed.
    const uint32 phys = At<uint32>(vehicle, 0x64);
    Bits = static_cast<uint16>((phys >> 18) & 1);
    if (phys & (1u << 19))
        Bits |= 0x02;
    if (phys & (1u << 23))
        Bits |= 0x04;
    if (phys & (1u << 20))
        Bits |= 0x08;
    if (phys & (1u << 21))
        Bits |= 0x10;
    if (vehicle->m_nVehicleFlags.bUpgradedStereo)
        Bits |= 0x20;
    if (vehicle->hFlagsLocal & (1u << 17))
        Bits |= 0x40;
    if (vehicle->hFlagsLocal & (1u << 19))
        Bits |= 0x80;

    // Bomb only for base vehicle types 0 and 9; for any other
    // type BombOnBoard keeps its previous (stale) value.
    if (vehicle->m_baseVehicleType == 0 ||
        vehicle->m_baseVehicleType == 9)
        BombOnBoard = static_cast<int8>(At<uint8>(vehicle, 0x61A) & 7);

    for (int i = 0; i < 15; ++i)
        CarMods[i] = vehicle->m_upgrades[i];
    PaintJob = static_cast<int8>(vehicle->GetRemapIndex());
    m_nNitroBoosts = vehicle->m_nNitroBoosts;
}

// 0x3D9B60
CVehicle* CStoredCar::RestoreCar() {
    CStreaming::RequestModel(ModelIndex, 8);
    for (int i = 0; i < 15; ++i)
        if (CarMods[i] != -1)
            CStreaming::RequestVehicleUpgrade(CarMods[i], 0);
    // Not loaded yet: bail out (requests above still issued,
    // ms_compsToUse not yet written).
    if (CStreaming::ms_aInfoForModel[ModelIndex].m_status != 1)
        return nullptr;
    for (int i = 0; i < 15; ++i)
        if (CarMods[i] != -1 &&
            !CStreaming::HasVehicleUpgradeLoaded(CarMods[i]))
            return nullptr;

    CVehicleModelInfo::ms_compsToUse[0] = Comp1;
    CVehicleModelInfo::ms_compsToUse[1] = Comp2;

    // Switch on m_vehicleType - 1 (unsigned, > 10 = default):
    // train (6), not-used (7), fake plane (8), none (-1) and
    // anything else all fall through to CAutomobile (quirk).
    // Allocation is CVehicle::operator new (pool) via new.
    const int32 type = static_cast<CVehicleModelInfo*>(
                           CModelInfo::ms_modelInfoPtrs[ModelIndex])
                           ->m_vehicleType;
    CVehicle* vehicle;
    switch (type) {
    case VEHICLE_TYPE_MONSTERTRUCK:
        vehicle = make<0xBE0>(ctorMonsterTruck, ModelIndex);
        break;
    case VEHICLE_TYPE_QUADBIKE:
        vehicle = make<0xC00>(ctorQuadBike, ModelIndex);
        break;
    case VEHICLE_TYPE_HELI:
        vehicle = make<0xC60>(ctorHeli, ModelIndex);
        break;
    case VEHICLE_TYPE_PLANE:
        vehicle = make<0xC68>(ctorPlane, ModelIndex);
        break;
    case VEHICLE_TYPE_BOAT:
        vehicle = make<0x9E0>(ctorBoat, ModelIndex);
        break;
    case VEHICLE_TYPE_BIKE:
        vehicle = make<0xA18>(ctorBike, ModelIndex);
        At<uint8>(vehicle, 0x800) |= 0x10;
        break;
    case VEHICLE_TYPE_BMX:
        vehicle = make<0xA40>(ctorBmx, ModelIndex);
        At<uint8>(vehicle, 0x800) |= 0x10;
        break;
    case VEHICLE_TYPE_TRAILER:
        vehicle = make<0xC38>(ctorTrailer, ModelIndex);
        break;
    default:
        vehicle = static_cast<CVehicle*>(
            CVehicle::operator new(0xBC8));
        ctorAutomobile(vehicle, ModelIndex, 1, 1);
        break;
    }

    // Matrix rebuilt from the stored front vector with no
    // normalisation: right = (frontY, -frontX, 0), up = +Z.
    // m_pMat dereferenced with no null check (quirk).
    CMatrix* mat = vehicle->m_pMat;
    mat->tx = CoorX;
    mat->ty = CoorY;
    mat->tz = CoorZ;
    const float frontX = iFrontX / 100.0f;
    const float frontY = iFrontY / 100.0f;
    const float frontZ = iFrontZ / 100.0f;
    mat->xy = frontX;
    mat->yy = frontY;
    mat->zy = frontZ;
    mat->xx = frontY;
    mat->yx = -frontX;
    mat->zx = 0.0f;
    mat->xz = 0.0f;
    mat->yz = 0.0f;
    mat->zz = 1.0f;

    // Status 4, type preserved (m_info low 3 bits).
    At<uint8>(vehicle, 0x5A) =
        static_cast<uint8>(0x20 | (At<uint8>(vehicle, 0x5A) & 7));
    vehicle->pDriver = nullptr;
    RadioStationByte(vehicle) = RadioStation;
    // Vehicle flags: clear bFreebies (bit 7) and
    // bHasBeenOwnedByPlayer (bit 17), then set owned.
    uint64& vehicleFlags = At<uint64>(vehicle, 0x568);
    vehicleFlags = (vehicleFlags & 0xFFFFFFFFFFFDFF7Full) | 0x20000;
    vehicle->hFlagsLocal = FlagsLocal;
    vehicle->m_eDoorLockState = static_cast<eCarLockState>(1);

    // Bomb restored only for base vehicle type 0 — note the
    // asymmetry with StoreCar, which also stores it for 9.
    if (vehicle->m_baseVehicleType == 0) {
        uint8& bomb = At<uint8>(vehicle, 0x61A);
        bomb = static_cast<uint8>((bomb & ~7) | (BombOnBoard & 7));
    }
    uint32& phys = At<uint32>(vehicle, 0x64);
    if (Bits & 0x01)
        phys |= 1u << 18;
    if (Bits & 0x02)
        phys |= 1u << 19;
    if (Bits & 0x04)
        phys |= 1u << 23;
    if (Bits & 0x08)
        phys |= 1u << 20;
    if (Bits & 0x10)
        phys |= 1u << 21;
    if (Bits & 0x20) {
        // bHasBeenOwnedByPlayer + bUpgradedStereo, plus the
        // unnamed byte at +0x232.
        vehicleFlags |= 0x10000000020000ull;
        At<uint8>(vehicle, 0x232) = 1;
    }
    if (Bits & 0x40)
        vehicle->hFlagsLocal |= 1u << 17;
    if (Bits & 0x80)
        vehicle->hFlagsLocal |= 1u << 19;

    for (int i = 0; i < 15; ++i)
        vehicle->m_upgrades[i] = CarMods[i];
    vehicle->SetupUpgradesAfterLoad();
    vehicle->SetRemap(PaintJob);
    // Engine off, bDontSetColourWhenRemapping on — applied
    // after SetupUpgradesAfterLoad/SetRemap, whatever they set.
    vehicleFlags = (vehicleFlags & ~0x10ull) | (1ull << 58);
    vehicle->m_nNitroBoosts = m_nNitroBoosts;
    vehicle->m_colour1 = Colour1;
    vehicle->m_colour2 = Colour2;
    vehicle->m_colour3 = Colour3;
    vehicle->m_colour4 = Colour4;
    return vehicle;
}
