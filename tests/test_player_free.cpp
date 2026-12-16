// Host tests for the Core/player.cpp free functions
// (PlayerFree, reversed, not device-verified). The only
// externals are data globals (defined here as raw storage —
// no vptr/vtable stubs, nothing is constructed) and the real
// libm atan2f. Players storage carries one guard slot BEFORE
// slot 0 so the raw Players[-1] reads of
// FindPlayerCentreOfWorld_NoSniperShift / FindPlayerHeading
// (quirk, TERAMATI) can be exercised safely.

#undef NDEBUG
#include "../source/game/Core/PlayerFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_V(v, vx, vy, vz)                                        \
    do {                                                           \
        const CVector& v_ = (v);                                   \
        CHECK(v_.x == (vx) && v_.y == (vy) && v_.z == (vz));          \
    } while (0)

// ---- external storage (data symbols, defined here) ----
// Guard slot + Players[0] + Players[1]; the Players symbol is
// aliased onto slot 0 (offset = sizeof(CPlayerInfo) = 0x1D8).
alignas(16) unsigned char playerFreePlayersStorage[3 * sizeof(CPlayerInfo)];
asm(".globl _ZN6CWorld7PlayersE\n"
    ".set _ZN6CWorld7PlayersE, playerFreePlayersStorage + 472");
static CPlayerInfo* Players() {
    return reinterpret_cast<CPlayerInfo*>(playerFreePlayersStorage +
                                          sizeof(CPlayerInfo));
}
uint8 playerFreeFocus asm("_ZN6CWorld13PlayerInFocusE");
bool playerFreeCarsAroundCamera
    asm("_ZN8CCarCtrl26bCarsGeneratedAroundCameraE");
alignas(16) unsigned char playerFreeCamera[0x100] asm("TheCamera");

// Fake ped/vehicle/camera bodies: raw bytes, fields poked at
// the canonical offsets the .cpp reads.
alignas(16) static unsigned char ped0[0x800], ped1[0x800];
alignas(16) static unsigned char veh0[0x800], veh1[0x800];
alignas(16) static unsigned char remote[0x800];
alignas(16) static unsigned char matA[0x50], matB[0x50];

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
// Transform position (+0x08), heading (+0x14), matrix ptr
// (+0x18); matrix xy/yy (+0x10/+0x14), translation (+0x30).
static void SetPlaceable(void* e, float x, float y, float z,
                         float heading = 0.0f) {
    At<CVector>(e, 0x8) = CVector{x, y, z};
    At<float>(e, 0x14) = heading;
    At<void*>(e, 0x18) = nullptr;
}
static void SetMatrix(void* e, void* mat, float xy, float yy,
                      float x, float y, float z) {
    At<void*>(e, 0x18) = mat;
    At<float>(mat, 0x10) = xy;
    At<float>(mat, 0x14) = yy;
    At<CVector>(mat, 0x30) = CVector{x, y, z};
}
static void SetPed(void* ped, bool inVehicle, void* vehicle) {
    At<uint8>(ped, 0x585) = inVehicle ? 1 : 0;
    At<void*>(ped, 0x708) = vehicle;
}
static void SetSpeed(void* e, float x, float y, float z) {
    At<CVector>(e, 0x68) = CVector{x, y, z};
}

static void Reset() {
    std::memset(playerFreePlayersStorage, 0,
                sizeof(playerFreePlayersStorage));
    std::memset(playerFreeCamera, 0, sizeof(playerFreeCamera));
    for (auto* buf : {ped0, ped1, veh0, veh1, remote})
        std::memset(buf, 0, 0x800);
    std::memset(matA, 0, sizeof(matA));
    std::memset(matB, 0, sizeof(matB));
    playerFreeFocus = 0;
    playerFreeCarsAroundCamera = false;
}

int main() {
    // ---- FindPlayerVehicle ----
    Reset();
    CHECK(FindPlayerVehicle(0, true) == nullptr); // no ped
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    Players()[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    SetPed(ped0, false, veh0);
    // Not in vehicle: null even with remote + includeRemote.
    CHECK(FindPlayerVehicle(0, true) == nullptr);
    SetPed(ped0, true, veh0);
    CHECK(FindPlayerVehicle(0, false) ==
          reinterpret_cast<CVehicle*>(veh0));
    CHECK(FindPlayerVehicle(0, true) ==
          reinterpret_cast<CVehicle*>(remote));
    Players()[0].pRemoteVehicle = nullptr;
    // includeRemote but no remote: falls through to my vehicle.
    CHECK(FindPlayerVehicle(0, true) ==
          reinterpret_cast<CVehicle*>(veh0));
    SetPed(ped0, true, nullptr);
    CHECK(FindPlayerVehicle(0, false) == nullptr);
    // Negative index resolves to player in focus.
    playerFreeFocus = 1;
    Players()[1].pPed = reinterpret_cast<CPlayerPed*>(ped1);
    SetPed(ped1, true, veh1);
    CHECK(FindPlayerVehicle(-1, false) ==
          reinterpret_cast<CVehicle*>(veh1));
    CHECK(FindPlayerVehicle(-5, false) ==
          reinterpret_cast<CVehicle*>(veh1));

    // ---- FindPlayerTrain ----
    Reset();
    CHECK(FindPlayerTrain(0) == nullptr);
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPed(ped0, false, veh0);
    At<int32>(veh0, 0x734) = 6;
    CHECK(FindPlayerTrain(0) == nullptr); // not in vehicle
    SetPed(ped0, true, nullptr);
    CHECK(FindPlayerTrain(0) == nullptr); // no vehicle
    SetPed(ped0, true, veh0);
    At<int32>(veh0, 0x734) = 5;
    CHECK(FindPlayerTrain(0) == nullptr); // base type != 6
    At<int32>(veh0, 0x734) = 6;
    CHECK(FindPlayerTrain(0) == reinterpret_cast<CVehicle*>(veh0));

    // ---- FindPlayerCoors ----
    Reset();
    CHECK_V(FindPlayerCoors(0), 0.0f, 0.0f, 0.0f); // null ped
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPlaceable(ped0, 1, 2, 3);
    SetPlaceable(veh0, 4, 5, 6);
    SetPed(ped0, false, veh0);
    CHECK_V(FindPlayerCoors(0), 1, 2, 3);
    SetPed(ped0, true, veh0);
    CHECK_V(FindPlayerCoors(0), 4, 5, 6);
    SetMatrix(veh0, matA, 0, 1, 7, 8, 9);
    CHECK_V(FindPlayerCoors(0), 7, 8, 9); // matrix wins
    SetPed(ped0, true, nullptr);
    CHECK_V(FindPlayerCoors(0), 1, 2, 3); // in-vehicle, no veh

    // ---- FindPlayerSpeed (reference identity) ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetSpeed(ped0, 1, 2, 3);
    SetSpeed(veh0, 4, 5, 6);
    SetPed(ped0, false, veh0);
    CHECK(&FindPlayerSpeed(0) == &At<CVector>(ped0, 0x68));
    CHECK_V(FindPlayerSpeed(0), 1, 2, 3);
    SetPed(ped0, true, veh0);
    CHECK(&FindPlayerSpeed(0) == &At<CVector>(veh0, 0x68));
    CHECK_V(FindPlayerSpeed(0), 4, 5, 6);

    // ---- IsPlayerRemotePlane ----
    Reset();
    CHECK(!IsPlayerRemotePlane()); // no ped
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    Players()[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    At<int32>(remote, 0x738) = 4;
    SetPed(ped0, false, veh0);
    CHECK(!IsPlayerRemotePlane()); // not in vehicle
    SetPed(ped0, true, veh0);
    CHECK(IsPlayerRemotePlane());
    At<int32>(remote, 0x738) = 3;
    CHECK(!IsPlayerRemotePlane()); // vehicle type != 4
    At<int32>(remote, 0x738) = 4;
    Players()[0].pRemoteVehicle = nullptr;
    CHECK(!IsPlayerRemotePlane()); // no remote
    // Focus slot is the one consulted.
    playerFreeFocus = 1;
    CHECK(!IsPlayerRemotePlane());

    // ---- FindPlayerEntity ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPed(ped0, false, veh0);
    CHECK(FindPlayerEntity(0) == reinterpret_cast<CEntity*>(ped0));
    SetPed(ped0, true, veh0);
    CHECK(FindPlayerEntity(0) == reinterpret_cast<CEntity*>(veh0));
    SetPed(ped0, true, nullptr);
    CHECK(FindPlayerEntity(0) == reinterpret_cast<CEntity*>(ped0));

    // ---- FindPlayerWanted ----
    Reset();
    auto* wanted0 = reinterpret_cast<CWanted*>(veh0);
    auto* wanted1 = reinterpret_cast<CWanted*>(veh1);
    Players()[0].PlayerPedData.m_Wanted = wanted0;
    Players()[1].PlayerPedData.m_Wanted = wanted1;
    CHECK(FindPlayerWanted(0) == wanted0);
    CHECK(FindPlayerWanted(1) == wanted1);
    playerFreeFocus = 1;
    CHECK(FindPlayerWanted(-1) == wanted1);

    // ---- FindPlayerCentreOfWorld ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    Players()[1].pPed = reinterpret_cast<CPlayerPed*>(ped1);
    SetPlaceable(ped0, 1, 2, 3);
    SetPlaceable(ped1, 10, 20, 30);
    SetPlaceable(veh1, 40, 50, 60);
    SetPlaceable(remote, 70, 80, 90);
    SetPlaceable(playerFreeCamera, 100, 110, 120);
    SetPed(ped0, false, nullptr);
    SetPed(ped1, false, nullptr);
    CHECK(&FindPlayerCentreOfWorld(0) == &At<CVector>(ped0, 0x8));
    // Quirk: middle step is the FOCUS ped's vehicle, even when
    // asking for player 0 (on foot).
    playerFreeFocus = 1;
    SetPed(ped1, true, veh1);
    CHECK_V(FindPlayerCentreOfWorld(0), 40, 50, 60);
    SetPed(ped1, false, veh1);
    CHECK_V(FindPlayerCentreOfWorld(0), 1, 2, 3);
    // Remote of the resolved index beats the vehicle step.
    Players()[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    SetPed(ped1, true, veh1);
    CHECK_V(FindPlayerCentreOfWorld(0), 70, 80, 90);
    // Camera flag beats everything; matrix position used.
    playerFreeCarsAroundCamera = true;
    SetMatrix(playerFreeCamera, matA, 0, 1, 101, 111, 121);
    CHECK(&FindPlayerCentreOfWorld(0) == &At<CVector>(matA, 0x30));
    CHECK_V(FindPlayerCentreOfWorld(-1), 101, 111, 121);

    // ---- FindPlayerCentreOfWorld_NoSniperShift ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPlaceable(ped0, 1, 2, 3);
    SetPlaceable(veh0, 4, 5, 6);
    SetPlaceable(remote, 7, 8, 9);
    SetPed(ped0, false, veh0);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(0), 1, 2, 3);
    SetPed(ped0, true, veh0);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(0), 4, 5, 6);
    Players()[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(0), 7, 8, 9);
    // Quirk: player == -1 reads Players[-1].pRemoteVehicle raw.
    Reset();
    playerFreeFocus = 0;
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPlaceable(ped0, 1, 2, 3);
    SetPed(ped0, false, nullptr);
    SetPlaceable(remote, 7, 8, 9);
    Players()[-1].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(-1), 7, 8, 9);
    // No raw remote, focus ped on foot, Players[-1].pPed null:
    // static NullVec (zero, stable address).
    Players()[-1].pRemoteVehicle = nullptr;
    const CVector& nullVec =
        FindPlayerCentreOfWorld_NoSniperShift(-1);
    CHECK_V(nullVec, 0.0f, 0.0f, 0.0f);
    CHECK(&FindPlayerCentreOfWorld_NoSniperShift(-1) == &nullVec);
    // Focus ped in vehicle: vehicle step uses resolved index.
    SetPlaceable(veh0, 4, 5, 6);
    SetPed(ped0, true, veh0);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(-1), 4, 5, 6);
    // Camera flag as in the plain variant.
    playerFreeCarsAroundCamera = true;
    SetPlaceable(playerFreeCamera, 10, 11, 12);
    CHECK_V(FindPlayerCentreOfWorld_NoSniperShift(-1), 10, 11, 12);

    // ---- FindPlayerHeading ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPlaceable(ped0, 0, 0, 0, 1.25f);
    SetPed(ped0, false, veh0);
    CHECK(FindPlayerHeading(0) == 1.25f); // transform heading
    // In vehicle with matrix: atan2f(-xy, yy).
    SetPlaceable(veh0, 0, 0, 0, 2.5f);
    SetMatrix(veh0, matA, 1.0f, 1.0f, 0, 0, 0);
    SetPed(ped0, true, veh0);
    CHECK(std::fabs(FindPlayerHeading(0) -
                    std::atan2(-1.0f, 1.0f)) < 1e-6f);
    // Remote vehicle (raw index) beats the ped's vehicle.
    SetPlaceable(remote, 0, 0, 0, 3.5f);
    Players()[0].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    CHECK(FindPlayerHeading(0) == 3.5f);
    // Quirk: player == -1, no raw remote, focus ped on foot:
    // heading comes from Players[-1].pPed raw.
    Reset();
    playerFreeFocus = 0;
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    SetPlaceable(ped0, 0, 0, 0, 1.25f);
    SetPed(ped0, false, nullptr);
    Players()[-1].pPed = reinterpret_cast<CPlayerPed*>(ped1);
    SetPlaceable(ped1, 0, 0, 0, 4.5f);
    CHECK(FindPlayerHeading(-1) == 4.5f);
    // Raw remote at -1 wins over everything.
    SetPlaceable(remote, 0, 0, 0, 5.5f);
    Players()[-1].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(remote);
    CHECK(FindPlayerHeading(-1) == 5.5f);

    // ---- FindPlayerHeight ----
    Reset();
    Players()[0].pPed = reinterpret_cast<CPlayerPed*>(ped0);
    Players()[1].pPed = reinterpret_cast<CPlayerPed*>(ped1);
    SetPlaceable(ped0, 1, 2, 33);
    SetPlaceable(ped1, 1, 2, 44);
    SetPlaceable(veh0, 1, 2, 99);
    SetPed(ped0, true, veh0); // vehicle ignored
    CHECK(FindPlayerHeight() == 33.0f);
    SetMatrix(ped0, matB, 0, 1, 5, 6, 77);
    CHECK(FindPlayerHeight() == 77.0f); // matrix z
    playerFreeFocus = 1;
    CHECK(FindPlayerHeight() == 44.0f);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all player_free tests passed\n");
    return 0;
}
