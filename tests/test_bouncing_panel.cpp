// Host tests for BouncingPanel.cpp (CBouncingPanel, 3
// ledger symbols + 5 BOUNCE_* statics). Weak functional
// stubs for symbols already reversed elsewhere come first
// (out-of-line, so the real TUs win when linked into gtarev
// and these win over tests/collision_stubs.cpp's weak-inert
// stubs by link order); there are no not-yet-reversed
// externals. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs (pow is the real one). The vehicle
// is raw zeroed storage at the DWARF offsets, so no ctor
// externals run and no vptr is asserted. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2
//       tests/test_bouncing_panel.cpp
//       source/game/Vehicles/BouncingPanel.cpp
//       -o /tmp/test_bouncing_panel
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Vehicles/BouncingPanel.h"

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
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

static const float kNaN = std::numeric_limits<float>::quiet_NaN();

// --- recording / control state ---------------------------------
static CVector speedValue(0.0f, 0.0f, 0.0f);
static CVector lastSpeedPoint(0.0f, 0.0f, 0.0f);
static int getSpeedCalls = 0;
static int matrixCtorCalls = 0;
static int matrixDtorCalls = 0;
static int updateRwCalls = 0;

// --- weak stubs: already reversed ------------------------------
// CMatrix(RwMatrixTag*, bool)/UpdateRW/dtor (Matrix.cpp),
// Multiply3x3/CrossProduct (Maths.cpp), CPhysical::GetSpeed
// (Physical.cpp), CTimer::ms_fTimeStep (Timer.cpp). Formulas
// follow the canonical reversed bodies.
__attribute__((weak)) CMatrix::CMatrix(RwMatrixTag* matrix,
                                       bool owner)
    : xx(matrix->right.x), yx(matrix->right.y),
      zx(matrix->right.z), xy(matrix->up.x), yy(matrix->up.y),
      zy(matrix->up.z), xz(matrix->at.x), yz(matrix->at.y),
      zz(matrix->at.z), tx(matrix->pos.x), ty(matrix->pos.y),
      tz(matrix->pos.z), m_pRwMat(matrix),
      m_owner(owner ? 1u : 0u) {
    ++matrixCtorCalls;
}
__attribute__((weak)) CMatrix::~CMatrix() { ++matrixDtorCalls; }
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) void CMatrix::UpdateRW() const {
    ++updateRwCalls;
    if (!m_pRwMat)
        return;
    m_pRwMat->right = {xx, yx, zx};
    m_pRwMat->up = {xy, yy, zy};
    m_pRwMat->at = {xz, yz, zz};
    m_pRwMat->pos = {tx, ty, tz};
}
__attribute__((weak)) CVector Multiply3x3(const CMatrix& m,
                                          const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CVector Multiply3x3(const CVector& v,
                                          const CMatrix& m) {
    return CVector(m.xx * v.x + m.yx * v.y + m.zx * v.z,
                   m.xy * v.x + m.yy * v.y + m.zy * v.z,
                   m.xz * v.x + m.yz * v.y + m.zz * v.z);
}
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y,
                   a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CVector CPhysical::GetSpeed(CVector point) {
    ++getSpeedCalls;
    lastSpeedPoint = point;
    return speedValue;
}
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;

// Defined in BouncingPanel.cpp under the original mangled
// names.
extern float bounceSpringDamp
    asm("_ZN14CBouncingPanel23BOUNCE_SPRING_DAMP_MULTE");
extern float bounceSpringReturn
    asm("_ZN14CBouncingPanel25BOUNCE_SPRING_RETURN_MULTE");
extern float bounceVelLimit
    asm("_ZN14CBouncingPanel23BOUNCE_VEL_CHANGE_LIMITE");
extern float bounceHangingDamp
    asm("_ZN14CBouncingPanel24BOUNCE_HANGING_DAMP_MULTE");
extern float bounceHangingReturn
    asm("_ZN14CBouncingPanel26BOUNCE_HANGING_RETURN_MULTE");

// --- fixtures ----------------------------------------------------
alignas(16) static char vehicleStorage[0xC00];
static CVehicle* vehicle =
    reinterpret_cast<CVehicle*>(vehicleStorage);
static CMatrix vehicleMat;
static RwFrame frame;

static void ResetWorld() {
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    vehicleMat = CMatrix();
    vehicleMat.xx = vehicleMat.yy = vehicleMat.zz = 1.0f;
    At<CMatrix*>(vehicle, 0x18) = &vehicleMat; // m_pMat
    frame = RwFrame{};
    frame.modelling.right = {1.0f, 0.0f, 0.0f};
    frame.modelling.up = {0.0f, 1.0f, 0.0f};
    frame.modelling.at = {0.0f, 0.0f, 1.0f};
    frame.modelling.pos = {0.0f, 0.0f, 0.0f};
    speedValue = CVector(0.0f, 0.0f, 0.0f);
    CTimer::ms_fTimeStep = 1.0f;
    bounceSpringDamp = 0.95f;
    bounceSpringReturn = 0.1f;
    bounceVelLimit = 0.1f;
    bounceHangingDamp = 0.98f;
    bounceHangingReturn = 0.02f;
}

static CBouncingPanel MakePanel(int16 axis, float mult) {
    CBouncingPanel panel;
    panel.SetPanel(21, axis, mult);
    return panel;
}

// Identity vehicle matrix + frame at origin: point = 0,
// cross = 0, so delta == speedValue - vecMove.
static void Process(CBouncingPanel& panel, float ret, float damp) {
    panel.ProcessPanel(vehicle, &frame, CVector(0.0f, 0.0f, 0.0f),
                       CVector(0.0f, 0.0f, 0.0f), ret, damp);
}

int main() {
    // Layout (DWARF door.h:150, size 0x20).
    CHECK(sizeof(CBouncingPanel) == 0x20);
    CHECK(offsetof(CBouncingPanel, m_nComponentIndex) == 0x0);
    CHECK(offsetof(CBouncingPanel, m_nBounceAxis) == 0x2);
    CHECK(offsetof(CBouncingPanel, m_fBounceApplyMult) == 0x4);
    CHECK(offsetof(CBouncingPanel, m_vecBounceAngle) == 0x8);
    CHECK(offsetof(CBouncingPanel, m_vecBounceTurnSpeed) == 0x14);
    // .data initial values, before any test mutates them.
    CHECK(bounceSpringDamp == 0.95f);
    CHECK(bounceSpringReturn == 0.1f);
    CHECK(bounceVelLimit == 0.1f);
    CHECK(bounceHangingDamp == 0.98f);
    CHECK(bounceHangingReturn == 0.02f);

    // SetPanel stores fields and zeroes angle/turn.
    {
        CBouncingPanel panel;
        panel.m_vecBounceAngle = CVector(1.0f, 2.0f, 3.0f);
        panel.m_vecBounceTurnSpeed = CVector(4.0f, 5.0f, 6.0f);
        panel.SetPanel(17, 2, -0.25f);
        CHECK(panel.m_nComponentIndex == 17);
        CHECK(panel.m_nBounceAxis == 2);
        CHECK(panel.m_fBounceApplyMult == -0.25f);
        CHECK(panel.m_vecBounceAngle.x == 0.0f);
        CHECK(panel.m_vecBounceAngle.z == 0.0f);
        CHECK(panel.m_vecBounceTurnSpeed.y == 0.0f);

        // ResetPanel touches only the component index.
        panel.m_vecBounceAngle = CVector(1.0f, 2.0f, 3.0f);
        panel.ResetPanel();
        CHECK(panel.m_nComponentIndex == -1);
        CHECK(panel.m_nBounceAxis == 2);
        CHECK(panel.m_fBounceApplyMult == -0.25f);
        CHECK(panel.m_vecBounceAngle.x == 1.0f);
    }

    // Impact mapping per axis, clamped to +-0.1, mult 2,
    // ret 0 / damp 1 (no spring, pow(1, dt) = 1), dt 1:
    // delta = (0.05, -0.2, 0.3) -> clamped (0.05, -0.1, 0.1).
    {
        ResetWorld();
        speedValue = CVector(0.05f, -0.2f, 0.3f);
        CBouncingPanel panel = MakePanel(0, 2.0f);
        const int ctor0 = matrixCtorCalls;
        const int dtor0 = matrixDtorCalls;
        const int upd0 = updateRwCalls;
        Process(panel, 0.0f, 1.0f);
        CHECK(matrixCtorCalls == ctor0 + 1);
        CHECK(matrixDtorCalls == dtor0 + 1);
        CHECK(updateRwCalls == upd0 + 1);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, 0.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, 0.2f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.z, -0.2f);
        // Angle integrates the (undamped here) turn speed.
        CHECK_NEAR(panel.m_vecBounceAngle.y, 0.2f);
        CHECK_NEAR(panel.m_vecBounceAngle.z, -0.2f);
        // Axis 0 writes yx = angle.z, zx = angle.y only.
        CHECK_NEAR(frame.modelling.right.y, -0.2f); // yx
        CHECK_NEAR(frame.modelling.right.z, 0.2f);  // zx
        CHECK(frame.modelling.right.x == 1.0f);
        CHECK(frame.modelling.up.x == 0.0f);
        CHECK(frame.modelling.at.y == 0.0f);
    }
    {
        ResetWorld();
        speedValue = CVector(0.05f, -0.2f, 0.3f);
        CBouncingPanel panel = MakePanel(1, 2.0f);
        Process(panel, 0.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, 0.2f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, 0.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.z, -0.2f);
        // Axis 1 writes xy = angle.z, zy = angle.x only.
        CHECK_NEAR(frame.modelling.up.x, -0.2f); // xy
        CHECK_NEAR(frame.modelling.up.z, 0.2f);  // zy
        CHECK(frame.modelling.right.y == 0.0f);
        CHECK(frame.modelling.at.x == 0.0f);
    }
    {
        ResetWorld();
        speedValue = CVector(0.05f, -0.2f, 0.3f);
        CBouncingPanel panel = MakePanel(2, 2.0f);
        Process(panel, 0.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.2f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, 0.1f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.z, 0.0f);
        // Axis 2 writes yz = angle.x, xz = angle.y only.
        CHECK_NEAR(frame.modelling.at.y, -0.2f); // yz
        CHECK_NEAR(frame.modelling.at.x, 0.1f);  // xz
        CHECK(frame.modelling.right.y == 0.0f);
        CHECK(frame.modelling.up.x == 0.0f);
    }

    // BOUNCE_VEL_CHANGE_LIMIT is read live from the static.
    {
        ResetWorld();
        bounceVelLimit = 0.01f;
        speedValue = CVector(0.0f, 0.0f, 0.3f);
        CBouncingPanel panel = MakePanel(0, 1.0f);
        Process(panel, 0.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, 0.01f);
    }

    // NaN delta clamps to -limit (fmaxnm quirk).
    {
        ResetWorld();
        speedValue = CVector(0.0f, 0.0f, kNaN);
        CBouncingPanel panel = MakePanel(0, 1.0f);
        Process(panel, 0.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, -0.1f);
    }

    // Constants branch: ret <= -1, axis 0/1 -> SPRING
    // (return 0.1, damp 0.95); axis 2 -> HANGING (0.02,
    // 0.98). dt 1, no impact.
    {
        ResetWorld();
        CBouncingPanel panel = MakePanel(0, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 2.0f, 3.0f);
        Process(panel, -2.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.095f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, -0.19f);
        CHECK_NEAR(panel.m_vecBounceAngle.x, 0.905f);
        CHECK_NEAR(panel.m_vecBounceAngle.z, 2.715f);
    }
    {
        ResetWorld();
        CBouncingPanel panel = MakePanel(2, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        Process(panel, -2.0f, -2.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.0196f);
        CHECK_NEAR(panel.m_vecBounceAngle.x, 0.9804f);
    }
    // Boundary: exactly -1 is not > -1, either parameter.
    {
        ResetWorld();
        CBouncingPanel panel = MakePanel(0, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        Process(panel, -1.0f, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.095f);
    }
    {
        ResetWorld();
        CBouncingPanel panel = MakePanel(0, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        Process(panel, 5.0f, -1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.095f);
    }
    // NaN parameter also takes the constants branch.
    {
        ResetWorld();
        CBouncingPanel panel = MakePanel(0, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        Process(panel, kNaN, 1.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.095f);
    }

    // Custom pair: damping pow(damp, dt) applies before the
    // angle integration and is what stays stored.
    {
        ResetWorld();
        CTimer::ms_fTimeStep = 2.0f;
        CBouncingPanel panel = MakePanel(0, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        Process(panel, 0.5f, 0.5f);
        // turn.x = -(1*0.5*2) * 0.5^2 = -0.25
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.25f);
        // angle.x = 1 + 2 * -0.25 = 0.5
        CHECK_NEAR(panel.m_vecBounceAngle.x, 0.5f);
    }

    // Axis outside 0..2 (incl. negative, read unsigned): no
    // impact, no frame write, spring integration still runs
    // on the SPRING constants.
    for (int16 axis : {int16(3), int16(-1)}) {
        ResetWorld();
        speedValue = CVector(0.3f, 0.3f, 0.3f);
        CBouncingPanel panel = MakePanel(axis, 1.0f);
        panel.m_vecBounceAngle = CVector(1.0f, 0.0f, 0.0f);
        const int upd0 = updateRwCalls;
        Process(panel, -2.0f, -2.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.095f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, 0.0f);
        CHECK_NEAR(panel.m_vecBounceAngle.x, 0.905f);
        CHECK(frame.modelling.right.y == 0.0f);
        CHECK(frame.modelling.up.x == 0.0f);
        CHECK(frame.modelling.at.y == 0.0f);
        CHECK(updateRwCalls == upd0 + 1); // UpdateRW always
    }

    // Point/cross/delta wiring with a rotated vehicle
    // matrix: M rows (0,-1,0),(1,0,0),(0,0,1), frame pos
    // (1,0,0) -> point (0,1,0); vecTurn (0,0,2) x point =
    // (-2,0,0); delta = 0 - ((1,1,1) + (-2,0,0)) = (1,-1,-1)
    // rotated back by Multiply3x3(delta, M) = (-1,-1,-1).
    {
        ResetWorld();
        vehicleMat.xx = 0.0f;
        vehicleMat.xy = -1.0f;
        vehicleMat.yx = 1.0f;
        vehicleMat.yy = 0.0f;
        frame.modelling.pos = {1.0f, 0.0f, 0.0f};
        CBouncingPanel panel = MakePanel(2, 1.0f);
        const int spd0 = getSpeedCalls;
        panel.ProcessPanel(vehicle, &frame,
                           CVector(1.0f, 1.0f, 1.0f),
                           CVector(0.0f, 0.0f, 2.0f), 0.0f, 1.0f);
        CHECK(getSpeedCalls == spd0 + 1);
        CHECK_NEAR(lastSpeedPoint.x, 0.0f);
        CHECK_NEAR(lastSpeedPoint.y, 1.0f);
        CHECK_NEAR(lastSpeedPoint.z, 0.0f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.x, -0.1f);
        CHECK_NEAR(panel.m_vecBounceTurnSpeed.y, -0.1f);
        // Frame translation survives the UpdateRW round trip.
        CHECK(frame.modelling.pos.x == 1.0f);
    }

    if (failures == 0)
        std::printf("test_bouncing_panel: all checks passed\n");
    return failures ? 1 : 0;
}
