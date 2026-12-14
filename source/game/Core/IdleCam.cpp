// CIdleCam — see IdleCam.h for scope/status. Bodies follow the
// arm64 disassembly of the locked target build function by
// function; addresses in comments are the original entry points.
// External classes not yet reversed (CInterestingEvents,
// CHandShaker) are reached through asm-labelled declarations
// carrying the original mangled names and raw field offsets
// (names for those offsets are BELUM TERBUKTI unless noted).
#include "IdleCam.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "../Maths/Maths.h" // CrossProduct, Multiply3x3
#include "General.h"        // CGeneral::GetATanOfXY
#include "Pad.h"            // CPad
#include "Timer.h"          // CTimer
#include "World.h"          // CWorld::GetIsLineOfSightClear

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

constexpr float kPi = 3.14159265358979323846f;

// currentPad ? currentPad : CPad::GetPad(0) (TERAMATI pattern).
CPad* GetPad();

bool IsPed(const CEntity* entity) { return entity->m_info.nType == 3; }

// Ped look-at height offset (TERAMATI): field at +0x720 (name
// BELUM TERBUKTI) equal to 5 or 0x16 selects 0.1f, else 0.5f.
float PedLookAtZOffset(const CEntity* ped) {
    int32 field = Field<int32>(ped, 0x720);
    return (field == 5 || field == 0x16) ? 0.1f : 0.5f;
}

// Sine ease shared by ProcessSlerp/ProcessFOVZoom (TERAMATI
// constants 270/180/pi): 0 at t=0, 1 at t=1.
float Ease(float t) {
    return 0.5f + 0.5f * std::sin((270.0f - t * 180.0f) * kPi /
                                  180.0f);
}

void WrapAngle(float& angle, float reference) {
    float diff = angle - reference;
    if (diff > kPi)
        angle -= 2.0f * kPi;
    else if (diff < -kPi)
        angle += 2.0f * kPi;
}

} // namespace

// --- Externals (asm-labelled, original mangled names) ---
CPed* FindPlayerPed(int32 player); // 0x4EFAE0, not yet reversed
extern CPad* currentPad asm("currentPad"); // 0xBBA8C8, Cam.cpp
extern uint8 g_InterestingEvents[] asm("g_InterestingEvents");
                                           // 0xC8C180
void CInterestingEvents_InvalidateNonVisibleEvents(void* events)
    asm("_ZN18CInterestingEvents26InvalidateNonVisibleEventsEv");
void* CInterestingEvents_GetInterestingEvent(void* events)
    asm("_ZN18CInterestingEvents19GetInterestingEventEv");
void CInterestingEvents_InvalidateEvent(void* events, const void* event)
    asm("_ZN18CInterestingEvents15InvalidateEventEPK17TInterestingEvent");
extern uint8 gHandShaker[] asm("gHandShaker"); // 0xBBA4F8, Cam.cpp
void CHandShaker_Process(void* shaker, float arg)
    asm("_ZN11CHandShaker7ProcessEf"); // 0x4B283C, not yet reversed

namespace {
CPad* GetPad() { return currentPad ? currentPad : CPad::GetPad(0); }
} // namespace

// Typed definition (0xBBB698). Cam.cpp still carries the old
// uint8[0xA8] definition; dedupe at integration (see header).
CIdleCam gIdleCam asm("gIdleCam");

// 0x4B1880. Leaves lastFrameProcessed and pCam untouched
// (TERAMATI quirk).
void CIdleCam::Init() {
    increaseMinimumTimeFactorforZoomedIn = 2.0f;
    degreeShakeIdleCam = 1.0f;
    timeMinimumToLookAtSomething = 5000.0f;
    timeTargetEntityWasLastVisible = -1.0f;
    zoomState = 3;
    zoomFrom = -1.0f;
    zoomTo = -1.0f;
    timeZoomStarted = -1.0f;
    curFOV = 70.0f;
    durationFOVZoom = 1000.0f;
    positionToSlerpFrom = CVector(0.0f, 0.0f, 0.0f);
    timeSlerpStarted = -1.0f;
    slerpDuration = 2000.0f;
    lastIdlePos.x = 0.0f;
    targetLOSFramestoReject = 14;
    targetLOSCounter = 0;
    zoomNearest = 15.0f;
    zoomFarthest = 70.0f;
    lastTimePadTouched = 0;
    idleTickerFrames = 0;
    pTarget = nullptr;
    lastIdlePos.y = 0.0f;
    lastIdlePos.z = 0.0f;
    slerpTime = 1.0f;
    timeControlsIdleForIdleToKickIn = 90000.0f;
    bForceAZoomOut = false;
    bHasZoomedIn = false;
    shakeBuildUpTime = 3000.0f;
    timeIdleCamStarted = -1.0f;
    timeLastTargetSelected = -1.0f;
    timeBeforeNewZoomIn = 12000.0f;
    timeLastZoomIn = -1.0f;
    timeToConsiderNonVisibleEntityAsOccluded = 3000.0f;
    distTooClose = 4.0f;
    distStartFOVZoom = 15.0f;
    distTooFar = 80.0f;
}

// 0x4B0850. Subset of Init(); the bool additionally stamps the
// pad's LastTimeTouched with the current time (TERAMATI).
void CIdleCam::Reset(bool resetPadTime) {
    positionToSlerpFrom = CVector(0.0f, 0.0f, 0.0f);
    timeSlerpStarted = -1.0f;
    targetLOSCounter = 0;
    zoomState = 3;
    curFOV = 70.0f;
    lastIdlePos = CVector(0.0f, 0.0f, 0.0f);
    pTarget = nullptr;
    bForceAZoomOut = false;
    bHasZoomedIn = false;
    timeIdleCamStarted = -1.0f;
    timeLastTargetSelected = -1.0f;
    zoomFrom = -1.0f;
    zoomTo = -1.0f;
    timeZoomStarted = -1.0f;
    timeTargetEntityWasLastVisible = -1.0f;
    timeLastZoomIn = -1.0f;
    slerpTime = 1.0f;
    if (resetPadTime)
        GetPad()->LastTimeTouched = CTimer::m_snTimeInMilliseconds;
}

// 0x49FC2C. Ignores `this`, works on the globals (TERAMATI
// quirk). The interesting-events flag byte at +0x14C (name
// BELUM TERBUKTI) is stored twice on the non-follow-ped path.
void CIdleCam::IdleCamGeneralProcess() {
    uint8 flags = g_InterestingEvents[0x14C] & 0xFE;
    g_InterestingEvents[0x14C] = flags;
    if (TheCamera.Cams[TheCamera.ActiveCam].Mode != MODE_FOLLOWPED) {
        g_InterestingEvents[0x14C] = flags; // quirk: twice
        gIdleCam.idleTickerFrames = 0;
    }
}

// 0x4B1878. Dead stub in the original: always false.
bool CIdleCam::IsItTimeForIdleCam() { return false; }

// 0x4B19C8 (Process 0x4B1930 is the same body plus `return
// false`, TERAMATI).
void CIdleCam::ProcessIdleCamTicker() {
    if (lastTimePadTouched ==
        static_cast<int32>(GetPad()->LastTimeTouched)) {
        idleTickerFrames += static_cast<int32>(static_cast<uint32>(
            CTimer::ms_fTimeStep / 50.0f * 1000.0f));
    } else {
        lastTimePadTouched =
            static_cast<int32>(GetPad()->LastTimeTouched);
        idleTickerFrames = 0;
    }
}

// 0x4B1930
bool CIdleCam::Process() {
    ProcessIdleCamTicker();
    return false;
}

// 0x4B1A5C
void CIdleCam::SetTargetPlayer() {
    SetTarget(reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
    bForceAZoomOut = true;
}

// 0x4B1A94
void CIdleCam::Run() {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    ProcessTargetSelection();
    float elapsed = now - timeIdleCamStarted;
    float shake = elapsed < shakeBuildUpTime
                      ? elapsed / shakeBuildUpTime
                      : 1.0f;
    float rotX, rotZ;
    float t = ProcessSlerp(&rotX, &rotZ);
    slerpTime = t;
    ProcessFOVZoom(t);
    FinaliseIdleCamera(rotX, rotZ, shake);
}

// 0x4B1B1C
bool CIdleCam::IsTargetValid(CEntity* target) {
    if (!target)
        return false;
    if (target == reinterpret_cast<CEntity*>(FindPlayerPed(-1)))
        return true;
    CVector pos;
    GetLookAtPositionOnTarget(target, &pos);
    CVector delta(pCam->Source.x - pos.x, pCam->Source.y - pos.y,
                  pCam->Source.z - pos.z);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);
    if (dist < distTooClose || dist > distTooFar)
        return false;
    if (slerpTime < 1.0f)
        return true;
    CEntity* oldIgnore = CWorld::pIgnoreEntity;
    CWorld::pIgnoreEntity = target;
    bool clear = CWorld::GetIsLineOfSightClear(
        pCam->Source, pos, true, false, false, true, false, false,
        true);
    CWorld::pIgnoreEntity = oldIgnore;
    if (clear)
        return true;
    int32 counter = targetLOSCounter;
    targetLOSCounter = counter + 1;
    return counter <= targetLOSFramestoReject;
}

// 0x4B1C80. Dereferences target unconditionally (TERAMATI).
void CIdleCam::GetLookAtPositionOnTarget(CEntity* target,
                                         CVector* out) {
    *out = target->GetPosition();
    if (IsPed(target))
        out->z += PedLookAtZOffset(target);
}

// 0x4B1CE0. Flow mirrors the disassembly branch-for-branch,
// including the fallback that first assigns pTarget = player
// and then SetTarget(FindPlayerPed(-1)) again.
void CIdleCam::ProcessTargetSelection() {
    CEntity* player =
        reinterpret_cast<CEntity*>(FindPlayerPed(-1));
    float elapsed =
        static_cast<float>(CTimer::m_snTimeInMilliseconds) -
        timeLastTargetSelected;
    if (zoomState != 3 && targetLOSCounter <= 0)
        elapsed /= increaseMinimumTimeFactorforZoomedIn;

    if (!(elapsed <= timeMinimumToLookAtSomething)) {
        CInterestingEvents_InvalidateNonVisibleEvents(
            g_InterestingEvents);
        void* event =
            CInterestingEvents_GetInterestingEvent(g_InterestingEvents);
        if (event) {
            // TInterestingEvent entity at +0x08 (TERAMATI offset,
            // struct name BELUM TERBUKTI).
            CEntity* entity = Field<CEntity*>(event, 0x08);
            CEntity* old = pTarget;
            bool valid = IsTargetValid(entity);
            if (old == entity) {
                if (!valid) {
                    CInterestingEvents_InvalidateEvent(
                        g_InterestingEvents, event);
                    if (pTarget)
                        goto finalCheck;
                    goto fallback;
                }
                goto checkTarget;
            }
            if (!valid)
                goto checkTarget;
            if (zoomState != 3) {
                bForceAZoomOut = true;
                goto checkTarget;
            }
            SetTarget(entity);
            if (pTarget)
                goto finalCheck;
            goto fallback;
        }
        if (pTarget) {
            if (IsTargetValid(pTarget))
                goto checkTarget;
            if (pTarget == player)
                goto checkTarget;
        } else if (!player) {
            goto checkTarget;
        }
        if (zoomState == 3)
            SetTarget(reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
        bForceAZoomOut = true;
    }

checkTarget:
    if (!pTarget) {
    fallback:
        bForceAZoomOut = true;
        pTarget = player;
        SetTarget(reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
        bForceAZoomOut = true;
    }
finalCheck:
    if (!IsTargetValid(pTarget)) {
        if (!(elapsed <= timeMinimumToLookAtSomething)) {
            if (zoomState == 3)
                SetTarget(
                    reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
            bForceAZoomOut = true;
            // Counter read after the possible SetTarget above
            // (which zeroes it) — TERAMATI order.
            if (targetLOSCounter >= 1) {
                SetTarget(
                    reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
                bForceAZoomOut = true;
            }
        }
    }
    if (targetLOSCounter > targetLOSFramestoReject) {
        SetTarget(reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
        bForceAZoomOut = true;
    }
}

// 0x4B1EFC
void CIdleCam::SetTarget(CEntity* target) {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    CEntity* old = pTarget;
    if (old)
        positionToSlerpFrom = lastIdlePos;
    else
        positionToSlerpFrom = CVector(pCam->Source.x + pCam->Front.x,
                                      pCam->Source.y + pCam->Front.y,
                                      pCam->Source.z + pCam->Front.z);
    if (target) {
        if (old)
            old->CleanUpOldReference(&pTarget);
        pTarget = target;
        target->RegisterReference(&pTarget);
    } else if (old) {
        old->CleanUpOldReference(&pTarget);
        pTarget = nullptr;
    }
    timeSlerpStarted = now;
    timeLastTargetSelected = now;
    targetLOSCounter = 0;
    bHasZoomedIn = false;
}

// 0x4B1FC8. Note t is measured from timeLastTargetSelected, not
// timeSlerpStarted (TERAMATI quirk). pTarget is dereferenced
// unconditionally via the look-at position.
float CIdleCam::ProcessSlerp(float* rotX, float* rotZ) {
    CVector targetPos;
    GetLookAtPositionOnTarget(pTarget, &targetPos);
    if (targetLOSCounter >= targetLOSFramestoReject)
        targetPos = lastIdlePos;
    CVector from = CVector(positionToSlerpFrom.x - pCam->Source.x,
                           positionToSlerpFrom.y - pCam->Source.y,
                           positionToSlerpFrom.z - pCam->Source.z);
    CVector to = CVector(targetPos.x - pCam->Source.x,
                         targetPos.y - pCam->Source.y,
                         targetPos.z - pCam->Source.z);
    float fromRotZ = CGeneral::GetATanOfXY(from.x, from.y) + kPi;
    float fromRotX = CGeneral::GetATanOfXY(
        std::sqrt(from.x * from.x + from.y * from.y), from.z);
    float toRotZ = CGeneral::GetATanOfXY(to.x, to.y) + kPi;
    float toRotX = CGeneral::GetATanOfXY(
        std::sqrt(to.x * to.x + to.y * to.y), to.z);
    WrapAngle(toRotX, fromRotX);
    WrapAngle(toRotZ, fromRotZ);
    float t = std::fmin(
        (static_cast<float>(CTimer::m_snTimeInMilliseconds) -
         timeLastTargetSelected) /
            slerpDuration,
        1.0f);
    float ease = Ease(t);
    *rotX = fromRotX + (toRotX - fromRotX) * ease;
    *rotZ = fromRotZ + (toRotZ - fromRotZ) * ease;
    return t;
}

// 0x4B21E0. zoomState: 0 zooming in, 1 zooming out, 2 zoomed
// in, 3 zoomed out (INFERENSI names, transitions TERAMATI).
// Flow mirrors the disassembly, including the counter>=11 path
// that flips state 2->1 without refreshing zoomFrom/zoomTo/
// timeZoomStarted (stale interpolation, TERAMATI quirk).
void CIdleCam::ProcessFOVZoom(float slerp) {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    float nearest = zoomNearest;
    int32 entryZoomState = zoomState;
    bool wantZoomIn = false;
    if (pTarget) {
        CVector pos;
        GetLookAtPositionOnTarget(pTarget, &pos);
        CVector delta = CVector(pCam->Source.x - pos.x,
                                pCam->Source.y - pos.y,
                                pCam->Source.z - pos.z);
        float dist = std::sqrt(delta.x * delta.x +
                               delta.y * delta.y +
                               delta.z * delta.z);
        if (IsPed(pTarget)) {
            int32 field = Field<int32>(pTarget, 0x720);
            bool special = field == 5 || field == 0x16;
            if (special)
                nearest *= 0.5f;
            if (dist < 8.0f && special)
                bForceAZoomOut = true;
            wantZoomIn = special;
        }
        wantZoomIn = wantZoomIn || dist > distStartFOVZoom;
    }

    if (!(slerp < 1.0f)) {
        if (wantZoomIn) {
            if (now - timeLastZoomIn <= timeBeforeNewZoomIn)
                goto zoomStateCheck;
            if (pTarget) {
                CVector pos;
                GetLookAtPositionOnTarget(pTarget, &pos);
                CEntity* oldIgnore = CWorld::pIgnoreEntity;
                CWorld::pIgnoreEntity = pTarget;
                bool clear = CWorld::GetIsLineOfSightClear(
                    pCam->Source, pos, true, false, false, true,
                    false, false, true);
                CWorld::pIgnoreEntity = oldIgnore;
                wantZoomIn = !clear;
            } else {
                wantZoomIn = false;
            }
            if (targetLOSCounter >= 11 && zoomState == 2) {
                zoomState = 1;
                goto forceCheck;
            }
            if (zoomState != 3)
                goto zoomStateCheck;
            if (!(wantZoomIn || bHasZoomedIn)) {
                zoomState = 0;
                zoomTo = nearest;
                if (entryZoomState != 0) {
                    zoomFrom = curFOV;
                    timeZoomStarted = now;
                }
            }
            goto forceCheck;
        }
        if (zoomState == 2) {
            timeZoomStarted = now;
            zoomState = 1;
            zoomFrom = curFOV;
            zoomTo = zoomFarthest;
        }
        goto forceCheck;
    }

zoomStateCheck:
    if (zoomState == 2) {
        timeLastZoomIn = now;
        if (bForceAZoomOut)
            goto zoomOut;
    }
    goto doSwitch;

forceCheck:
    if (bForceAZoomOut && zoomState == 2)
        goto zoomOut;
    goto doSwitch;

zoomOut:
    timeZoomStarted = now;
    bForceAZoomOut = false;
    zoomState = 1;
    zoomFrom = curFOV;
    zoomTo = zoomFarthest;
    if (std::fabs(curFOV - zoomFarthest) < 1.0f) {
        zoomState = 3;
        curFOV = zoomFarthest;
        goto end;
    }
    goto interpolate;

doSwitch:
    bForceAZoomOut = false;
    switch (zoomState) {
    case 0:
        if (std::fabs(curFOV - nearest) < 1.0f) {
            curFOV = nearest;
            zoomState = 2;
            bHasZoomedIn = true;
            goto end;
        }
        goto interpolate;
    case 1:
        if (std::fabs(curFOV - zoomFarthest) < 1.0f) {
            zoomState = 3;
            curFOV = zoomFarthest;
            goto end;
        }
        goto interpolate;
    case 2:
        curFOV = nearest;
        goto end;
    case 3:
        curFOV = zoomFarthest;
        goto end;
    default:
        goto end;
    }

interpolate: {
    float t = (now - timeZoomStarted) / durationFOVZoom;
    curFOV = zoomFrom + (zoomTo - zoomFrom) * Ease(t);
}
end:
    pCam->FOV = curFOV;
}

// 0x4B25D0. Orthonormalises Front/Up three times, resetting Up
// to (0,0,1) before the last pass (TERAMATI quirk).
void CIdleCam::FinaliseIdleCamera(float rotX, float rotZ,
                                  float shake) {
    pCam->Front = CVector(-std::cos(rotZ) * std::cos(rotX),
                          -std::cos(rotX) * std::sin(rotZ),
                          std::sin(rotX));
    pCam->Front.Normalise();
    lastIdlePos = CVector(pCam->Source.x + pCam->Front.x,
                          pCam->Source.y + pCam->Front.y,
                          pCam->Source.z + pCam->Front.z);
    CHandShaker_Process(gHandShaker, degreeShakeIdleCam * shake);
    float roll = Field<float>(gHandShaker, 0x08) *
                 degreeShakeIdleCam * shake;
    // Hand-shaker rotation matrix at +0x40 (TERAMATI offset).
    pCam->Front = Multiply3x3(
        pCam->Front,
        *reinterpret_cast<CMatrix*>(gHandShaker + 0x40));
    pCam->Up = CVector(std::sin(roll), 0.0f, std::cos(roll));

    auto orthonormalise = [this]() {
        CVector tmp = CrossProduct(pCam->Front, pCam->Up);
        tmp.Normalise();
        pCam->Up = CrossProduct(tmp, pCam->Front);
    };
    auto fixZeroFront = [this]() {
        if (pCam->Front.x == 0.0f && pCam->Front.y == 0.0f)
            pCam->Front.x = pCam->Front.y = 0.0001f;
    };
    orthonormalise();
    fixZeroFront();
    orthonormalise();
    pCam->Up = CVector(0.0f, 0.0f, 1.0f);
    pCam->Front.Normalise();
    fixZeroFront();
    orthonormalise();
}

// 0x4B2B6C
void CIdleCam::VectorToAnglesRotXRotZ(CVector* vec, float* rotX,
                                      float* rotZ) {
    *rotZ = CGeneral::GetATanOfXY(vec->x, vec->y) + kPi;
    *rotX = CGeneral::GetATanOfXY(
        std::sqrt(vec->x * vec->x + vec->y * vec->y), vec->z);
}
