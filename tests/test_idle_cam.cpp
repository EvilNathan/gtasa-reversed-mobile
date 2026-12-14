// Host tests for CIdleCam (IdleCam.cpp). Pure-logic and quirk
// checks only; no device. Externals get weak stubs below (real
// definitions win when linked into gtarev).
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/IdleCam.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/World.h"

#define WEAK __attribute__((weak))
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            return 1;                                                   \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// --- controllable stub state ---
static void* stub_player;
static bool stub_los_clear = true;
static void* stub_event;
static int stub_register_count, stub_cleanup_count;
static int stub_invalidate_event_count;
static float stub_handshaker_arg;
static char __attribute__((aligned(16))) stub_pad[0x200];

__attribute__((weak, aligned(16))) char stub_TheCamera[0xE00] asm("TheCamera");
WEAK void* stub_currentPad asm("currentPad");
__attribute__((weak, aligned(16))) char stub_gInteresting[0x200]
    asm("g_InterestingEvents");
__attribute__((weak, aligned(16))) char stub_gHandShaker[0x400] asm("gHandShaker");
WEAK uint32 stub_ms asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK float stub_step asm("_ZN6CTimer12ms_fTimeStepE");
WEAK void* stub_pIgnore asm("_ZN6CWorld13pIgnoreEntityE");

WEAK void* stub_GetPad(int) asm("_ZN4CPad6GetPadEi");
WEAK void* stub_GetPad(int) { return stub_pad; }
WEAK void* stub_FindPlayerPed(int) asm("_Z13FindPlayerPedi");
WEAK void* stub_FindPlayerPed(int) { return stub_player; }
WEAK bool stub_LOS(const CVector&, const CVector&, bool, bool, bool,
                   bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
WEAK bool stub_LOS(const CVector&, const CVector&, bool, bool, bool,
                   bool, bool, bool, bool) {
    return stub_los_clear;
}
WEAK void stub_Register(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_Register(void*, void**) { stub_register_count++; }
WEAK void stub_CleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void stub_CleanUp(void*, void**) { stub_cleanup_count++; }
WEAK float stub_GetATanOfXY(float, float)
    asm("_ZN8CGeneral11GetATanOfXYEff");
WEAK float stub_GetATanOfXY(float x, float y) {
    return std::atan2(x, y);
}
WEAK void stub_Normalise(void*) asm("_ZN7CVector9NormaliseEv");
WEAK void stub_Normalise(void* p) {
    CVector& v = *static_cast<CVector*>(p);
    float mag = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (mag > 0.0f) {
        v.x /= mag;
        v.y /= mag;
        v.z /= mag;
    } else {
        v.x = 1.0f; // original zero quirk: y/z untouched
    }
}
WEAK CVector stub_Cross(const CVector&, const CVector&)
    asm("_Z12CrossProductRK7CVectorS1_");
WEAK CVector stub_Cross(const CVector& a, const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
WEAK CVector stub_Multiply3x3(const CVector&, const float*)
    asm("_Z11Multiply3x3RK7CVectorRK7CMatrix");
WEAK CVector stub_Multiply3x3(const CVector& v, const float* m) {
    // Columns: right (xx,yx,zx), forward (xy,yy,zy), up (xz,yz,zz).
    return CVector(m[0] * v.x + m[4] * v.y + m[8] * v.z,
                   m[1] * v.x + m[5] * v.y + m[9] * v.z,
                   m[2] * v.x + m[6] * v.y + m[10] * v.z);
}
WEAK void stub_InvalidateNonVisible(void*)
    asm("_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv");
WEAK void stub_InvalidateNonVisible(void*) {}
WEAK void* stub_GetEvent(void*)
    asm("_ZN18CInterestingEvents19GetInterestingEventEv");
WEAK void* stub_GetEvent(void*) { return stub_event; }
WEAK void stub_InvalidateEvent(void*, const void*)
    asm("_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent");
WEAK void stub_InvalidateEvent(void*, const void*) {
    stub_invalidate_event_count++;
}
WEAK void stub_HandShakerProcess(void*, float)
    asm("_ZN11CHandShaker7ProcessEf");
WEAK void stub_HandShakerProcess(void*, float arg) {
    stub_handshaker_arg = arg;
}

// Entity fixture in raw storage (type byte at +0x5A, ped field
// at +0x720); position via simple transform (m_pMat null).
struct FakeEntity {
    char __attribute__((aligned(16))) buf[0x800];
    CEntity* get() { return reinterpret_cast<CEntity*>(buf); }
    void init(float x, float y, float z, int type, int field720 = 0) {
        std::memset(buf, 0, sizeof(buf));
        get()->m_pMat = nullptr;
        get()->m_transform.m_translate = CVector(x, y, z);
        buf[0x5A] = static_cast<char>(type);
        *reinterpret_cast<int32*>(buf + 0x720) = field720;
    }
};

static CCam cam_storage;
static CIdleCam MakeIdle() {
    CIdleCam idle; // ctor = Init()
    idle.pCam = &cam_storage;
    cam_storage.Source = CVector(0.0f, 0.0f, 0.0f);
    cam_storage.Front = CVector(0.0f, 1.0f, 0.0f);
    cam_storage.Up = CVector(0.0f, 0.0f, 1.0f);
    cam_storage.FOV = 70.0f;
    return idle;
}

int main() {
    // Init values + untouched fields (quirk).
    {
        char __attribute__((aligned(16))) raw[sizeof(CIdleCam)];
        std::memset(raw, 0xAB, sizeof(raw));
        CIdleCam& idle = *reinterpret_cast<CIdleCam*>(raw);
        idle.Init();
        CHECK(idle.pTarget == nullptr);
        CHECK(idle.curFOV == 70.0f && idle.zoomState == 3);
        CHECK(idle.slerpDuration == 2000.0f && idle.slerpTime == 1.0f);
        CHECK(idle.timeMinimumToLookAtSomething == 5000.0f);
        CHECK(idle.distTooClose == 4.0f && idle.distTooFar == 80.0f);
        CHECK(idle.targetLOSFramestoReject == 14);
        CHECK(idle.timeControlsIdleForIdleToKickIn == 90000.0f);
        CHECK(idle.positionToSlerpFrom.z == 0.0f);
        CHECK(idle.timeSlerpStarted == -1.0f);
        // Untouched by Init: sentinel bytes survive.
        CHECK(idle.lastFrameProcessed == static_cast<int32>(0xABABABAB));
        CHECK(reinterpret_cast<uintptr_t>(idle.pCam) ==
              static_cast<uintptr_t>(0xABABABABABABABABULL));
    }
    // Reset subset + pad stamp.
    {
        CIdleCam idle = MakeIdle();
        idle.idleTickerFrames = 42;
        stub_ms = 777;
        *reinterpret_cast<uint32*>(stub_pad + 0x134) = 1;
        stub_currentPad = nullptr;
        idle.Reset(true);
        CHECK(idle.zoomState == 3 && idle.curFOV == 70.0f);
        CHECK(idle.idleTickerFrames == 42); // not reset (quirk)
        CHECK(*reinterpret_cast<uint32*>(stub_pad + 0x134) == 777);
    }
    // Dead stub + ticker.
    {
        CIdleCam idle = MakeIdle();
        CHECK(!idle.IsItTimeForIdleCam());
        stub_currentPad = stub_pad;
        *reinterpret_cast<uint32*>(stub_pad + 0x134) = 100;
        idle.lastTimePadTouched = 100;
        idle.idleTickerFrames = 5;
        stub_step = 1.0f; // 1/50*1000 = 20
        CHECK(!idle.Process());
        CHECK(idle.idleTickerFrames == 25);
        *reinterpret_cast<uint32*>(stub_pad + 0x134) = 200;
        idle.ProcessIdleCamTicker();
        CHECK(idle.lastTimePadTouched == 200);
        CHECK(idle.idleTickerFrames == 0);
        stub_currentPad = nullptr;
    }
    // GeneralProcess: flag cleared, ticker zeroed unless follow-ped.
    {
        std::memset(stub_gInteresting, 0, sizeof(stub_gInteresting));
        stub_gInteresting[0x14C] = 0x03;
        gIdleCam.idleTickerFrames = 9;
        CCamera& camera = *reinterpret_cast<CCamera*>(stub_TheCamera);
        camera.ActiveCam = 0;
        camera.Cams[0].Mode = MODE_FOLLOWPED;
        gIdleCam.IdleCamGeneralProcess();
        CHECK(stub_gInteresting[0x14C] == 0x02);
        CHECK(gIdleCam.idleTickerFrames == 9);
        camera.Cams[0].Mode = MODE_BEHINDCAR;
        gIdleCam.IdleCamGeneralProcess();
        CHECK(gIdleCam.idleTickerFrames == 0);
    }
    // GetLookAtPositionOnTarget ped offsets.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity ped, car;
        ped.init(1, 2, 3, 3, 0);
        car.init(1, 2, 3, 2, 5);
        CVector out;
        idle.GetLookAtPositionOnTarget(ped.get(), &out);
        CHECK(Near(out.z, 3.5f));
        ped.init(1, 2, 3, 3, 5);
        idle.GetLookAtPositionOnTarget(ped.get(), &out);
        CHECK(Near(out.z, 3.1f));
        idle.GetLookAtPositionOnTarget(car.get(), &out);
        CHECK(Near(out.z, 3.0f));
    }
    // IsTargetValid: null/player/distance/LOS counter.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity player, nearEnt, farEnt;
        player.init(0, 0, 0, 3);
        nearEnt.init(0, 2, 0, 2);  // dist 2 < distTooClose 4
        farEnt.init(0, 20, 0, 2);
        stub_player = player.get();
        CHECK(!idle.IsTargetValid(nullptr));
        CHECK(idle.IsTargetValid(player.get()));
        CHECK(!idle.IsTargetValid(nearEnt.get()));
        idle.slerpTime = 0.5f; // LOS skipped while slerping
        stub_los_clear = false;
        CHECK(idle.IsTargetValid(farEnt.get()));
        idle.slerpTime = 1.0f;
        idle.targetLOSCounter = 14;
        CHECK(idle.IsTargetValid(farEnt.get())); // 14 <= 14
        CHECK(idle.targetLOSCounter == 15);
        CHECK(!idle.IsTargetValid(farEnt.get())); // 15 > 14
        stub_los_clear = true;
        CHECK(idle.IsTargetValid(farEnt.get()));
        CHECK(stub_pIgnore == nullptr); // restored
    }
    // SetTarget reference bookkeeping + slerp origin.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity a, b;
        a.init(0, 10, 0, 2);
        b.init(0, 20, 0, 2);
        stub_ms = 1000;
        stub_register_count = stub_cleanup_count = 0;
        idle.lastIdlePos = CVector(9, 9, 9);
        idle.SetTarget(a.get());
        // No old target: origin = Source + Front.
        CHECK(Near(idle.positionToSlerpFrom.y, 1.0f));
        CHECK(stub_register_count == 1 && stub_cleanup_count == 0);
        CHECK(idle.timeLastTargetSelected == 1000.0f);
        idle.SetTarget(b.get());
        // Old target: origin = lastIdlePos.
        CHECK(Near(idle.positionToSlerpFrom.x, 9.0f));
        CHECK(stub_register_count == 2 && stub_cleanup_count == 1);
        idle.SetTarget(nullptr);
        CHECK(idle.pTarget == nullptr && stub_cleanup_count == 2);
    }
    // ProcessSlerp endpoints (t from timeLastTargetSelected).
    {
        CIdleCam idle = MakeIdle();
        FakeEntity target;
        target.init(0, 20, 0, 2);
        idle.pTarget = target.get();
        idle.positionToSlerpFrom = CVector(20, 0, 0);
        idle.timeLastTargetSelected = 0.0f;
        float rotX = -9, rotZ = -9;
        stub_ms = 0;
        float t = idle.ProcessSlerp(&rotX, &rotZ);
        CHECK(t == 0.0f);
        // from=(20,0,0): rotZ=atan2(20,0)+pi, rotX=atan2(20,0)
        CHECK(Near(rotZ, 1.5707963f + 3.1415927f));
        CHECK(Near(rotX, 1.5707963f));
        stub_ms = 2000; // t=1: to=(0,20,0)
        t = idle.ProcessSlerp(&rotX, &rotZ);
        CHECK(t == 1.0f);
        CHECK(Near(rotZ, 3.1415927f));
        CHECK(Near(rotX, 1.5707963f));
        // LOS counter exhausted: aim at lastIdlePos instead.
        idle.targetLOSCounter = 14;
        idle.lastIdlePos = CVector(20, 0, 0);
        idle.ProcessSlerp(&rotX, &rotZ);
        CHECK(Near(rotZ, 1.5707963f + 3.1415927f));
    }
    // VectorToAnglesRotXRotZ.
    {
        CIdleCam idle = MakeIdle();
        CVector v(0, 1, 0);
        float rotX, rotZ;
        idle.VectorToAnglesRotXRotZ(&v, &rotX, &rotZ);
        CHECK(Near(rotZ, 3.1415927f));
        CHECK(Near(rotX, 1.5707963f));
    }
    // ProcessFOVZoom state machine.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity target;
        target.init(0, 20, 0, 2); // dist 20 > distStartFOVZoom 15
        idle.pTarget = target.get();
        stub_ms = 100000;
        idle.timeLastZoomIn = 0.0f;
        stub_los_clear = false; // blocked LOS: stay zoomed out
        idle.ProcessFOVZoom(1.0f);
        CHECK(idle.zoomState == 3 && Near(cam_storage.FOV, 70.0f));
        stub_los_clear = true; // clear LOS: zoom in
        idle.ProcessFOVZoom(1.0f);
        CHECK(idle.zoomState == 0);
        CHECK(idle.zoomTo == 15.0f && idle.zoomFrom == 70.0f);
        stub_ms = 100500; // halfway through durationFOVZoom
        idle.ProcessFOVZoom(0.0f);
        CHECK(Near(idle.curFOV, 42.5f));
        idle.curFOV = 15.5f; // within 1 of nearest: snap, state 2
        idle.ProcessFOVZoom(0.0f);
        CHECK(idle.zoomState == 2 && idle.bHasZoomedIn);
        CHECK(Near(idle.curFOV, 15.0f));
        // Force zoom out while zoomed in.
        idle.bForceAZoomOut = true;
        idle.ProcessFOVZoom(0.0f);
        CHECK(idle.zoomState == 1 && !idle.bForceAZoomOut);
        CHECK(idle.zoomTo == 70.0f);
        idle.curFOV = 69.5f;
        idle.ProcessFOVZoom(0.0f);
        CHECK(idle.zoomState == 3 && Near(idle.curFOV, 70.0f));
        // Invalid zoomState: FOV untouched, force flag cleared.
        idle.zoomState = 7;
        idle.curFOV = 33.0f;
        idle.bForceAZoomOut = true;
        idle.ProcessFOVZoom(0.0f);
        CHECK(Near(cam_storage.FOV, 33.0f) && !idle.bForceAZoomOut);
    }
    // ProcessTargetSelection: interesting event adopted; fallback
    // to player when nothing valid.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity player, eventEnt;
        player.init(0, 0, 0, 3);
        eventEnt.init(0, 20, 0, 2);
        stub_player = player.get();
        char __attribute__((aligned(16))) event[0x20] = {};
        *reinterpret_cast<void**>(event + 0x08) = eventEnt.get();
        stub_event = event;
        stub_los_clear = true;
        stub_ms = 100000;
        idle.timeLastTargetSelected = 0.0f;
        idle.ProcessTargetSelection();
        CHECK(idle.pTarget == eventEnt.get());
        // Same event again but now invalid (too close): invalidated,
        // then final check keeps it (elapsed reset by SetTarget).
        eventEnt.init(0, 2, 0, 2);
        idle.timeLastTargetSelected = 0.0f;
        stub_invalidate_event_count = 0;
        idle.ProcessTargetSelection();
        CHECK(stub_invalidate_event_count == 1);
        // No event, no target, minimum time not elapsed: fallback
        // assigns the player.
        CIdleCam idle2 = MakeIdle();
        stub_event = nullptr;
        stub_ms = 1000;
        idle2.timeLastTargetSelected = 1000.0f;
        idle2.ProcessTargetSelection();
        CHECK(idle2.pTarget == player.get());
        CHECK(idle2.bForceAZoomOut);
    }
    // FinaliseIdleCamera: orthonormal Front/Up, hand-shaker called.
    {
        CIdleCam idle = MakeIdle();
        std::memset(stub_gHandShaker, 0, sizeof(stub_gHandShaker));
        float* m = reinterpret_cast<float*>(stub_gHandShaker + 0x40);
        m[0] = m[5] = m[10] = 1.0f; // identity rotation
        idle.degreeShakeIdleCam = 2.0f;
        idle.FinaliseIdleCamera(0.0f, 0.0f, 0.5f);
        CHECK(Near(stub_handshaker_arg, 1.0f));
        // rotX=rotZ=0: Front=(-1,0,0), Up=(0,0,1) after passes.
        CHECK(Near(cam_storage.Front.x, -1.0f));
        CHECK(Near(cam_storage.Front.y, 0.0f));
        CHECK(Near(cam_storage.Up.z, 1.0f));
        CHECK(Near(idle.lastIdlePos.x, -1.0f));
    }
    // Run end-to-end smoke.
    {
        CIdleCam idle = MakeIdle();
        FakeEntity player;
        player.init(0, 20, 0, 3);
        stub_player = player.get();
        stub_event = nullptr;
        stub_los_clear = true;
        stub_ms = 50000;
        idle.timeIdleCamStarted = 47000.0f;
        idle.timeLastTargetSelected = 48000.0f;
        idle.Run();
        CHECK(idle.pTarget == player.get());
        // Fallback SetTarget stamped timeLastTargetSelected=now,
        // so this frame's slerp t is 0.
        CHECK(Near(idle.slerpTime, 0.0f));
    }
    std::printf("test_idle_cam: all checks passed\n");
    return 0;
}
