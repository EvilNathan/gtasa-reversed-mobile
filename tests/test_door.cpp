// Host tests for Door.cpp (CDoor, 6 ledger symbols). Weak
// functional stubs for symbols already reversed elsewhere
// come first (out-of-line, so the real TUs win when linked
// into gtarev and these win over tests/collision_stubs.cpp's
// weak-inert stubs by link order); there are no
// not-yet-reversed externals. No libc/libm/std::/new/delete
// or vtable/typeinfo stubs (rand/sin/cos/pow are the real
// ones; rand is reseeded per check). The vehicle is raw
// zeroed storage at the DWARF offsets, so no ctor externals
// run and no vptr is asserted. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_door.cpp
//       source/game/Vehicles/Door.cpp -o /tmp/test_door
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

#include "../source/game/Vehicles/Door.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

static const float kNaN = std::numeric_limits<float>::quiet_NaN();

// --- recording / control state ---------------------------------
static CVector speedValue(0.0f, 0.0f, 0.0f);
static CVector lastSpeedPoint(0.0f, 0.0f, 0.0f);
static int getSpeedCalls = 0;
static int matrixCopyCalls = 0;
static int matrixDtorCalls = 0;

// --- weak stubs: already reversed ------------------------------
// CrossProduct / Multiply3x3 (Maths.cpp), CMatrix copy ctor
// and dtor (Matrix.cpp), CPhysical::GetSpeed (Physical.cpp),
// CTimer::ms_fTimeStep (Timer.cpp), TheCamera (Camera.cpp).
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y,
                   a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CVector Multiply3x3(const CVector& v,
                                          const CMatrix& m) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CMatrix::CMatrix(const CMatrix& other) {
    ++matrixCopyCalls;
    std::memcpy(this, &other, sizeof(*this));
}
__attribute__((weak)) CMatrix::~CMatrix() { ++matrixDtorCalls; }
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) CVector CPhysical::GetSpeed(CVector point) {
    ++getSpeedCalls;
    lastSpeedPoint = point;
    return speedValue;
}
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;
__attribute__((weak)) alignas(16) char stubTheCamera[8192]
    asm("TheCamera");

// Defined in Door.cpp under the original mangled name.
extern float doorSpeedCap asm("_ZN5CDoor21DOOR_SPEED_MAX_CAPPEDE");

// --- fixtures ----------------------------------------------------
alignas(16) static char vehicleStorage[0xC00];
static CVehicle* vehicle =
    reinterpret_cast<CVehicle*>(vehicleStorage);
static CMatrix vehicleMat;

static void ResetVehicle() {
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    std::memset(stubTheCamera, 0, sizeof(stubTheCamera));
    vehicleMat = CMatrix();
    vehicleMat.xx = vehicleMat.yy = vehicleMat.zz = 1.0f;
    At<CMatrix*>(vehicle, 0x18) = &vehicleMat; // m_pMat
    speedValue = CVector(0.0f, 0.0f, 0.0f);
    CTimer::ms_fTimeStep = 1.0f;
    doorSpeedCap = 0.5f;
}

static CDoor MakeDoor(float open, float closed, uint16 dirn,
                      uint8 axis, float angle, float angVel) {
    CDoor door;
    door.m_fOpenAngle = open;
    door.m_fClosedAngle = closed;
    door.m_nDirn = dirn;
    door.m_nAxis = axis;
    door.m_nDoorState = 0;
    door.m_fAngle = angle;
    door.m_fPrevAngle = 7.0f; // sentinel
    door.m_fAngVel = angVel;
    return door;
}

static bool Process(CDoor& door) {
    CVector a(0.0f, 0.0f, 0.0f), b(0.0f, 0.0f, 0.0f),
        c(0.0f, 0.0f, 0.0f);
    return door.Process(vehicle, a, b, c);
}

static bool ProcessImpact(CDoor& door) {
    CVector a(0.0f, 0.0f, 0.0f), b(0.0f, 0.0f, 0.0f),
        c(0.0f, 0.0f, 0.0f);
    return door.ProcessImpact(vehicle, a, b, c);
}

int main() {
    // Layout (DWARF door.h:77, size 0x18).
    CHECK(sizeof(CDoor) == 0x18);
    CHECK(offsetof(CDoor, m_fOpenAngle) == 0x0);
    CHECK(offsetof(CDoor, m_fClosedAngle) == 0x4);
    CHECK(offsetof(CDoor, m_nDirn) == 0x8);
    CHECK(offsetof(CDoor, m_nAxis) == 0xA);
    CHECK(offsetof(CDoor, m_nDoorState) == 0xB);
    CHECK(offsetof(CDoor, m_fAngle) == 0xC);
    CHECK(offsetof(CDoor, m_fPrevAngle) == 0x10);
    CHECK(offsetof(CDoor, m_fAngVel) == 0x14);
    CHECK(doorSpeedCap == 0.5f); // .data initial value

    // Open: full ratio snaps and sets state, prev recorded.
    CDoor door = MakeDoor(1.2f, 0.0f, 0, 0, 0.3f, 0.4f);
    door.Open(1.0f);
    CHECK(door.m_fAngle == 1.2f);
    CHECK(door.m_fPrevAngle == 0.3f);
    CHECK(door.m_nDoorState == 1);
    CHECK(door.m_fAngVel == 0.4f); // untouched on this path
    door.Open(2.5f);
    CHECK(door.m_fAngle == 1.2f);
    // dirn bit7: state left alone.
    door = MakeDoor(1.2f, 0.0f, 0x80, 0, 0.3f, 0.4f);
    door.m_nDoorState = 3;
    door.Open(1.0f);
    CHECK(door.m_fAngle == 1.2f);
    CHECK(door.m_nDoorState == 3);
    // Partial ratio: open * ratio, no closed offset, state
    // untouched even if it was 1.
    door = MakeDoor(1.2f, 0.5f, 0, 0, 0.3f, 0.4f);
    door.m_nDoorState = 1;
    door.Open(0.5f);
    CHECK_NEAR(door.m_fAngle, 0.6f);
    CHECK(door.m_fPrevAngle == 0.3f);
    CHECK(door.m_nDoorState == 1);
    CHECK(door.m_fAngVel == 0.4f);
    // Ratio 0 (and -0 result) zeroes the velocity.
    door.Open(0.0f);
    CHECK(door.m_fAngle == 0.0f);
    CHECK(door.m_fAngVel == 0.0f);
    door = MakeDoor(-1.2f, 0.0f, 0, 0, 0.3f, 0.4f);
    door.Open(0.0f);
    CHECK(door.m_fAngle == 0.0f); // -0.0f == 0.0f
    CHECK(door.m_fAngVel == 0.0f);
    // Negative ratio unclamped; NaN ratio takes the scale path.
    door = MakeDoor(1.2f, 0.0f, 0, 0, 0.3f, 0.4f);
    door.Open(-0.5f);
    CHECK_NEAR(door.m_fAngle, -0.6f);
    CHECK(door.m_fAngVel == 0.4f);
    door.Open(kNaN);
    CHECK(std::isnan(door.m_fAngle));
    CHECK(door.m_fAngVel == 0.4f);

    // GetAngleOpenRatio / IsClosed / IsFullyOpen.
    door = MakeDoor(1.2f, 0.2f, 0, 0, 0.6f, 0.0f);
    CHECK_NEAR(door.GetAngleOpenRatio(), 0.5f);
    CHECK(!door.IsClosed());
    door.m_fAngle = 0.2f;
    CHECK(door.IsClosed());
    door.m_fOpenAngle = 0.0f;
    CHECK(door.GetAngleOpenRatio() == 0.0f);
    door.m_fOpenAngle = kNaN;
    CHECK(std::isnan(door.GetAngleOpenRatio()));
    door = MakeDoor(1.2f, 0.0f, 0, 0, 0.71f, 0.0f);
    CHECK(door.IsFullyOpen()); // 1.2 - 0.5 <= 0.71 in double
    door.m_fAngle = 0.69f;
    CHECK(!door.IsFullyOpen());
    door.m_fAngle = -0.71f;
    CHECK(door.IsFullyOpen()); // magnitudes only
    door = MakeDoor(0.4f, 0.0f, 0, 0, 0.0f, 0.0f);
    CHECK(door.IsFullyOpen()); // open < 0.5: even closed counts
    door.m_fAngle = kNaN;
    CHECK(!door.IsFullyOpen());

    // ProcessImpact: identity matrix, dirn 1 axis = +y column,
    // axis 0, rel = speed (0,0,10): cross(rel, axis).x = -10.
    ResetVehicle();
    speedValue = CVector(0.0f, 0.0f, 10.0f);
    door = MakeDoor(-1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    int copies = matrixCopyCalls;
    CHECK(ProcessImpact(door)); // open < closed: -10 < -threshold
    CHECK(matrixCopyCalls == copies + 1); // unused copy still made
    door = MakeDoor(1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    CHECK(!ProcessImpact(door)); // -10 > threshold is false
    // dirn 4 negates the column: impact = +0.2 > threshold max
    // (0.75 + 0.75) * 0.1 = 0.15.
    speedValue = CVector(0.0f, 0.0f, 0.2f);
    door = MakeDoor(1.0f, 0.0f, 4, 0, 0.0f, 0.0f);
    CHECK(ProcessImpact(door));
    // Impact 0.05 is under the threshold minimum 0.075.
    speedValue = CVector(0.0f, 0.0f, 0.05f);
    CHECK(!ProcessImpact(door));
    // Axis 2 takes cross.z: dirn 0 axis +x, rel (0,10,0)
    // gives cross (0,0,-10).
    speedValue = CVector(0.0f, 10.0f, 0.0f);
    door = MakeDoor(-1.0f, 0.0f, 0, 2, 0.0f, 0.0f);
    CHECK(ProcessImpact(door));
    // Axis 1 quirk: impact is speed.x, no cross product.
    speedValue = CVector(1.0f, 0.0f, 0.0f);
    door = MakeDoor(1.0f, 0.0f, 0, 1, 0.0f, 0.0f);
    CHECK(ProcessImpact(door));
    speedValue = CVector(-1.0f, 0.0f, 0.0f);
    CHECK(!ProcessImpact(door));
    // Direction >5: zero axis here (uninitialised in the
    // original), so axis 0 impact is 0; axis 1 still speed.x.
    speedValue = CVector(1.0f, 0.0f, 10.0f);
    door = MakeDoor(1.0f, 0.0f, 9, 0, 0.0f, 0.0f);
    CHECK(!ProcessImpact(door));
    door.m_nAxis = 1;
    CHECK(ProcessImpact(door));
    // vecA and CrossProduct(vecB, vecC) are subtracted:
    // cross((1,0,0),(0,1,0)) = (0,0,1), rel = (0,0,-1) with
    // dirn 4 / axis 0 gives impact +1... via -column +y:
    // cross((0,0,-1),(0,-1,0)).x = -1. Open < closed wins.
    ResetVehicle();
    door = MakeDoor(-1.0f, 0.0f, 4, 0, 0.0f, 0.0f);
    {
        CVector a(0.0f, 0.0f, 0.0f), b(1.0f, 0.0f, 0.0f),
            c(0.0f, 1.0f, 0.0f);
        CHECK(door.ProcessImpact(vehicle, a, b, c));
        CHECK(lastSpeedPoint.y == 1.0f); // GetSpeed(vecC)
    }
    // rand() is consumed exactly once per call.
    std::srand(42);
    std::rand();
    int second = std::rand();
    std::srand(42);
    ProcessImpact(door);
    CHECK(std::rand() == second);
    // NaN impact / angle report false.
    speedValue = CVector(kNaN, 0.0f, 0.0f);
    door = MakeDoor(1.0f, 0.0f, 0, 1, 0.0f, 0.0f);
    CHECK(!ProcessImpact(door));
    // NaN open angle takes the open >= closed branch.
    speedValue = CVector(1.0f, 0.0f, 0.0f);
    door = MakeDoor(kNaN, 0.0f, 0, 1, 0.0f, 0.0f);
    CHECK(ProcessImpact(door));
    speedValue = CVector(-1.0f, 0.0f, 0.0f);
    CHECK(!ProcessImpact(door));

    // Process, plain path: dirn 0 / axis 0 / angle 0 gives
    // impact 0 (rel is (0,0,0.008), axis +x). No add when both
    // impact and velocity are tiny; state reset; prev angle
    // untouched.
    ResetVehicle();
    door = MakeDoor(1.0f, 0.0f, 0, 0, 0.0f, 0.0f);
    door.m_nDoorState = 3;
    copies = matrixCopyCalls;
    CHECK(!Process(door));
    CHECK(matrixCopyCalls == copies + 1);
    CHECK(door.m_fAngle == 0.0f);
    CHECK(door.m_fAngVel == 0.0f);
    CHECK(door.m_nDoorState == 0);
    CHECK(door.m_fPrevAngle == 7.0f);
    // dirn bit7: state survives.
    door = MakeDoor(1.0f, 0.0f, 0x80, 0, 0.0f, 0.0f);
    door.m_nDoorState = 3;
    CHECK(!Process(door));
    CHECK(door.m_nDoorState == 3);
    // dirn 1 / axis 0: impact = rel.z = dt * 0.008.
    door = MakeDoor(1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.008f * 0.97f);
    CHECK_NEAR(door.m_fAngle, 0.008f * 0.97f);
    // dirn bit5: rel.z term is dt * 0.0016 instead.
    door = MakeDoor(1.0f, 0.0f, 0x21, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.0016f * 0.97f);
    // dt scales the term; matrix scale applies after it.
    CTimer::ms_fTimeStep = 2.0f;
    door = MakeDoor(1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.016f * 0.97f);
    ResetVehicle();
    vehicleMat.zz = 10.0f;
    door = MakeDoor(1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.08f * 0.97f);
    ResetVehicle();
    // Axis 1 quirk: impact = cosf(angle) = 1 at angle 0.
    doorSpeedCap = 10.0f;
    door = MakeDoor(2.0f, 0.0f, 0, 1, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.97f);
    CHECK_NEAR(door.m_fAngle, 0.97f);
    ResetVehicle();
    // Speed cap: DOOR_SPEED_MAX_CAPPED, or 0.05 with bit8.
    door = MakeDoor(2.0f, 0.0f, 0, 0, 0.0f, 10.0f);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == 0.5f);
    CHECK(door.m_fAngle == 0.5f);
    door = MakeDoor(2.0f, 0.0f, 0x100, 0, 0.0f, 10.0f);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == 0.05f);
    door = MakeDoor(2.0f, -2.0f, 0, 0, 0.0f, -10.0f);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == -0.5f);
    // NaN velocity clamps to +cap on the plain path.
    door = MakeDoor(2.0f, 0.0f, 0, 0, 0.0f, kNaN);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == 0.5f);
    CHECK(door.m_fAngle == 0.5f);
    // Damping variants: base type 5 -> 0.98, model 0x220 ->
    // 0.92 plus spring term, else 0.97 (checked above).
    At<int32>(vehicle, 0x734) = 5; // m_baseVehicleType
    door = MakeDoor(1.0f, 0.0f, 0, 0, 0.0f, 0.1f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.098f);
    ResetVehicle();
    At<int16>(vehicle, 0x32) = 0x220; // m_nModelIndex
    door = MakeDoor(1.0f, 0.0f, 0, 0, 0.5f, 0.1f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.1f * 0.92f - 0.005f);
    CHECK_NEAR(door.m_fAngle, 0.5f + 0.1f * 0.92f - 0.005f);
    ResetVehicle();

    // Process, spring path (dirn bit6): gain/damp selection.
    At<int32>(vehicle, 0x734) = 1;
    door = MakeDoor(1.0f, 0.0f, 0x40, 0, 0.0f, 0.01f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.01f * 0.98f); // pow(0.98, 1)
    // Gain: dirn 1 impact 0.008 * 0.025, then damp 0.98.
    door = MakeDoor(1.0f, 0.0f, 0x41, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.008f * 0.025f * 0.98f);
    // Wide screen: gain 0, damp 0.95.
    At<uint8>(stubTheCamera, 0x43) = 1;
    door = MakeDoor(1.0f, 0.0f, 0x41, 0, 0.0f, 0.01f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.01f * 0.95f);
    ResetVehicle();
    // Base type 0: contact wheels byte +0xB94 decides.
    door = MakeDoor(1.0f, 0.0f, 0x41, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == 0.0f); // gain 0, damp 0.95 of 0
    At<uint8>(vehicle, 0xB94) = 2;
    door = MakeDoor(1.0f, 0.0f, 0x41, 0, 0.0f, 0.0f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngVel, 0.008f * 0.025f * 0.98f);
    ResetVehicle();
    // Spring term and 0.02 clamp; NaN survives this clamp.
    At<uint8>(stubTheCamera, 0x43) = 1;
    door = MakeDoor(1.0f, 0.0f, 0x40, 0, 0.5f, 0.0f);
    CHECK(!Process(door)); // spring -0.06*0.5 = -0.03, clamped
    CHECK(door.m_fAngVel == -0.02f);
    door = MakeDoor(1.0f, 0.0f, 0x40, 0, 0.0f, 1.0f);
    CHECK(!Process(door));
    CHECK(door.m_fAngVel == 0.02f);
    door = MakeDoor(1.0f, 0.0f, 0x40, 0, 0.0f, kNaN);
    CHECK(!Process(door));
    CHECK(std::isnan(door.m_fAngVel));
    CHECK(std::isnan(door.m_fAngle));
    CHECK(door.m_nDoorState == 0);
    ResetVehicle();

    // Limit hits, plain path (damp 0.97, impact 0).
    door = MakeDoor(0.1f, 0.0f, 0, 0, 0.09f, 0.1f);
    CHECK(!Process(door)); // open hit
    CHECK(door.m_fAngle == 0.1f);
    CHECK_NEAR(door.m_fAngVel, 0.097f * -0.8f);
    CHECK(door.m_nDoorState == 1);
    door = MakeDoor(1.0f, 0.0f, 0, 0, 0.01f, -0.1f);
    CHECK(!Process(door)); // closed hit, bounce -0.4
    CHECK(door.m_fAngle == 0.0f);
    CHECK_NEAR(door.m_fAngVel, -0.097f * -0.4f);
    CHECK(door.m_nDoorState == 2);
    door = MakeDoor(1.0f, 0.0f, 0x20, 0, 0.01f, -0.1f);
    CHECK(!Process(door)); // bit5: bounce -0.9
    CHECK_NEAR(door.m_fAngVel, -0.097f * -0.9f);
    CHECK(door.m_nDoorState == 2);
    // Slam: dirn bit4, fast closed hit.
    door = MakeDoor(1.0f, 0.0f, 0x10, 0, 0.01f, -0.2f);
    CHECK(Process(door));
    CHECK(door.m_fAngle == 0.0f);
    CHECK(door.m_fAngVel == 0.0f);
    CHECK(door.m_nDoorState == 4);
    // Slow closed hit with bit4 still bounces.
    door = MakeDoor(1.0f, 0.0f, 0x10, 0, 0.01f, -0.05f);
    CHECK(!Process(door));
    CHECK(door.m_nDoorState == 2);
    // Bit7 blocks the slam and every state store.
    door = MakeDoor(1.0f, 0.0f, 0x90, 0, 0.01f, -0.2f);
    door.m_nDoorState = 7;
    CHECK(!Process(door));
    CHECK(door.m_fAngle == 0.0f);
    CHECK_NEAR(door.m_fAngVel, -0.194f * -0.4f);
    CHECK(door.m_nDoorState == 7);
    // Open angle below closed angle: limits swap sides.
    door = MakeDoor(-1.0f, 0.0f, 0, 0, -0.09f, -0.1f);
    door.m_fAngle = -0.99f;
    CHECK(!Process(door)); // open hit at -1
    CHECK(door.m_fAngle == -1.0f);
    CHECK_NEAR(door.m_fAngVel, -0.097f * -0.8f);
    CHECK(door.m_nDoorState == 1);
    door = MakeDoor(-1.0f, 0.0f, 0, 0, -0.01f, 0.1f);
    CHECK(!Process(door)); // closed hit at 0
    CHECK(door.m_fAngle == 0.0f);
    CHECK_NEAR(door.m_fAngVel, 0.097f * -0.4f);
    CHECK(door.m_nDoorState == 2);
    // Landing exactly on the open limit is not a hit.
    door = MakeDoor(0.097f, 0.0f, 0, 0, 0.0f, 0.1f);
    CHECK(!Process(door));
    CHECK_NEAR(door.m_fAngle, 0.097f);
    CHECK_NEAR(door.m_fAngVel, 0.097f);
    CHECK(door.m_nDoorState == 0);
    // CrossProduct(vecB, vecC) feeds rel: cross = (0,0,1),
    // rel.z = -0.992, dirn 1 impact = rel.z, capped at -0.5,
    // closed hit bounces to +0.2.
    ResetVehicle();
    door = MakeDoor(1.0f, 0.0f, 1, 0, 0.0f, 0.0f);
    {
        CVector a(0.0f, 0.0f, 0.0f), b(1.0f, 0.0f, 0.0f),
            c(0.0f, 1.0f, 0.0f);
        CHECK(!door.Process(vehicle, a, b, c));
    }
    CHECK(door.m_fAngle == 0.0f);
    CHECK_NEAR(door.m_fAngVel, 0.2f);
    CHECK(door.m_nDoorState == 2);
    CHECK(getSpeedCalls > 0);
    CHECK(matrixDtorCalls >= matrixCopyCalls); // + fixture temps

    if (failures == 0) {
        std::printf("test_door: all checks passed\n");
        return 0;
    }
    std::printf("test_door: %d failures\n", failures);
    return 1;
}
