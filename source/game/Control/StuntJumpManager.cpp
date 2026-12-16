#include "StuntJumpManager.h"

#include <cmath>
#include <cstdint>
#include <new>

#include "../Core/Camera.h"     // CCamera/TheCamera, CEntity
#include "../Core/PlayerInfo.h" // CPlayerInfo (Score/PlayerState)
#include "../Core/Stats.h"      // CStats::IncrementStat
#include "../Core/Text.h"       // CText/TheText
#include "../Core/Timer.h"      // CTimer::ms_fTimeScale/ms_fTimeStep

// Reimplemented from arm64 disassembly of the locked target build:
//   CBoundBox::IsPointWithin 0x43029C, Init 0x430300,
//   Shutdown 0x4303BC, ShutdownForRestart 0x430438,
//   Update 0x4304D0, Render 0x430AE8, AddOne 0x430AEC,
//   SetActive 0x430BF8.
// Externals (TERAMATI via PLT/GOT relocations): operator new/new[]/
// delete/delete[]; FindPlayerPed 0x4EFAE0, FindPlayerVehicle
// 0x4EFDEC, CVehicle::GetVehicleAppearance 0x6A65DC,
// CVehicle::PickRandomPassenger 0x6AE0FC, CPed::Say 0x5A57C4,
// CCamera::SetCamPositionForFixedMode 0x4B80F0 / TakeControl
// 0x4BF474 / RestoreWithJumpCut 0x4B94B4, CStats::IncrementStat
// 0x4FAED0, CText::Get 0x66DB9C, CMessages::AddBigMessageQ
// 0x66C194 / AddBigMessageWithNumber 0x66C588,
// CHud::SetHelpMessage 0x51C3E0,
// CAudioEngine::ReportFrontendAudioEvent 0x49AADC; globals
// CWorld::Players 0xBDC738, CWorld::PlayerInFocus 0xBDCAE8,
// TheCamera 0xBBA8D0, TheText 0xCA0888, AudioEngine 0xBB65F8.
// Ped/vehicle fields are reached by raw offset (names for the
// flag bytes are BELUM TERBUKTI): ped m_pMyVehicle +0x708, ped
// flags +0x584 (bit 8); vehicle matrix +0x18 / position +0x8,
// m_info +0x5A, physical flags +0x65, m_vecMoveSpeed +0x68,
// m_nNoOfCollisionRecords +0xE9, pDriver +0x5A0, vehicle flags
// +0x56B. CPlayerInfo::Score +0xF0 / PlayerState +0x118 come
// from the canonical PlayerInfo.h.
//
// Quirks kept (TERAMATI):
// - Init allocates a 256-entry pool and sets only m_bActive; the
//   other statics (mp_Active, m_bHitReward, m_iTimer, counts,
//   state) and pool m_bDealWithNoMemory are left untouched. The
//   flag bytes are written (x|0x80)&0x80 per byte, net 0x80.
// - Shutdown frees the arrays only when m_nSize >= 1 (and only
//   when m_bOwnsArrays), always deletes the pool and nulls
//   mp_poolStuntJumps, and touches no other static.
// - ShutdownForRestart dereferences the pool with no null check,
//   marks every slot free, resets mp_Active/m_bHitReward/
//   m_iTimer/m_jumpState/m_iNumJumps/m_iNumCompleted, but NOT
//   m_bActive (and the pool itself survives).
// - AddOne's pool allocation is inlined: free index advances
//   first and wraps once; a full pool (or no pool) returns -1;
//   the generation in the flag byte increments on allocation.
//   If storage is null and the chosen index is 0 the element
//   pointer is null and -1 is returned AFTER the flag byte was
//   already consumed, without incrementing m_iNumJumps.
// - Update INACTIVE scans a hardcoded 256 slots (not m_nSize),
//   does not stop at the first matching start box (the last
//   match wins; stat/camera side effects run per match), and
//   its inlined box test lets a NaN z through, unlike
//   IsPointWithin. Speed gate is |m_vecMoveSpeed| * 50 < 20
//   (NaN speed passes). GetVehicleAppearance is called up to
//   three times (==4, driver check, ==5, ==3).
// - Update JUMPING: collision records != 0 with m_iTimer > 99
//   lands immediately WITHOUT the end-box test, so m_bHitReward
//   is not set that call. The passenger Say(37) fires only on
//   the call where the timer crosses 1000 (old <= 1000 < new);
//   the second FindPlayerVehicle result is not null-checked.
// - Update LANDED: after 300 ms the time scale/camera are
//   restored even when no reward is paid (no hit, or already
//   passed); reward is 10000 when the last jump completes,
//   else m_iScore. mp_Active is dereferenced unchecked when
//   m_bHitReward is set.
// - Timer step is (uint32)(ms_fTimeStep / 50.0f * 1000.0f) with
//   fcvtzu saturation (negative/NaN -> 0, huge -> UINT32_MAX).

CStuntJumpPool* CStuntJumpManager::mp_poolStuntJumps;
CStuntJump* CStuntJumpManager::mp_Active;
bool CStuntJumpManager::m_bActive;
bool CStuntJumpManager::m_bHitReward;
int32 CStuntJumpManager::m_iTimer;
CStuntJumpManager::JumpState CStuntJumpManager::m_jumpState;
int32 CStuntJumpManager::m_iNumJumps;
int32 CStuntJumpManager::m_iNumCompleted;

class CPed;
class CVehicle;
CPed* FindPlayerPed(int32 player);               // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool); // 0x4EFDEC

extern CPlayerInfo g_Players[] asm("_ZN6CWorld7PlayersE");
extern uint8 g_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char g_AudioEngine[] asm("AudioEngine");

int32 StuntJump_VehicleAppearance(const void* vehicle)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
void* StuntJump_PickRandomPassenger(void* vehicle)
    asm("_ZN8CVehicle19PickRandomPassengerEv");
void StuntJump_PedSay(void* ped, uint16 phrase, uint32, float volume,
            uint8, uint8, uint8) asm("_ZN4CPed3SayEtjfhhh");
void StuntJump_AddBigMessageQ(uint16* text, uint32 time, uint16 style)
    asm("_ZN9CMessages14AddBigMessageQEPtjt");
void StuntJump_AddBigMessageWithNumber(uint16* text, uint32 time, uint16 style,
                             int32 number, int32, int32, int32, int32,
                             int32)
    asm("_ZN9CMessages23AddBigMessageWithNumberEPtjtiiiiii");
void StuntJump_SetHelpMessage(const char* key, uint16* text, bool, bool, bool,
                    uint32) asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void StuntJump_ReportFrontendAudioEvent(void* engine, int32 event, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// CPlaceable position (TERAMATI pattern): matrix translation at
// +0x30 when a matrix is allocated, else the transform at +0x8.
CVector VehiclePosition(void* vehicle) {
    char* matrix = Field<char*>(vehicle, 0x18);
    const char* pos = matrix ? matrix + 0x30
                             : static_cast<char*>(vehicle) + 0x8;
    return *reinterpret_cast<const CVector*>(pos);
}

// fcvtzu: truncates, saturates negative/NaN to 0, huge to max.
uint32 TimerStepMs() {
    const float ms = CTimer::ms_fTimeStep / 50.0f * 1000.0f;
    if (!(ms > 0.0f))
        return 0;
    if (ms >= 4294967296.0f)
        return UINT32_MAX;
    return static_cast<uint32>(ms);
}

} // namespace

// 0x43029C. Branch order gives the NaN behaviour in the header.
bool CBoundBox::IsPointWithin(const CVector& point) {
    if (point.x < m_vecMin.x || point.y < m_vecMin.y ||
        point.z < m_vecMin.z || point.x > m_vecMax.x ||
        point.y > m_vecMax.y)
        return false;
    return point.z <= m_vecMax.z;
}

// 0x430300. CPool ctor inlined: 256 entries of 0x44 bytes.
void CStuntJumpManager::Init() {
    auto* pool = static_cast<CStuntJumpPool*>(
        ::operator new(sizeof(CStuntJumpPool)));
    pool->m_aStorage = static_cast<CStuntJump*>(
        ::operator new[](256 * sizeof(CStuntJump)));
    pool->m_aFlags =
        static_cast<uint8*>(::operator new[](256));
    pool->m_nSize = 256;
    pool->m_nFreeIndex = -1; // so the first AddOne lands on slot 0
    pool->m_bOwnsArrays = true;
    // m_bDealWithNoMemory (+0x19) is never written (quirk).
    for (int32 i = 0; i < 256; ++i)
        pool->m_aFlags[i] =
            static_cast<uint8>((pool->m_aFlags[i] | 0x80) & 0x80);
    mp_poolStuntJumps = pool;
    m_bActive = true;
}

// 0x4303BC. CPool dtor inlined; see quirk list above.
void CStuntJumpManager::Shutdown() {
    if (mp_poolStuntJumps) {
        CStuntJumpPool* pool = mp_poolStuntJumps;
        if (pool->m_nSize >= 1) {
            if (pool->m_bOwnsArrays) {
                if (pool->m_aStorage)
                    ::operator delete[](pool->m_aStorage);
                if (pool->m_aFlags)
                    ::operator delete[](pool->m_aFlags);
            }
            pool->m_aStorage = nullptr;
            pool->m_aFlags = nullptr;
        }
        ::operator delete(pool);
    }
    mp_poolStuntJumps = nullptr;
}

// 0x430438. No pool null check (quirk).
void CStuntJumpManager::ShutdownForRestart() {
    for (int32 i = 0; i < mp_poolStuntJumps->m_nSize; ++i)
        mp_poolStuntJumps->m_aFlags[i] = static_cast<uint8>(
            (mp_poolStuntJumps->m_aFlags[i] | 0x80) & 0x80);
    mp_Active = nullptr;
    m_bHitReward = false;
    m_iTimer = 0;
    m_jumpState = JUMP_INACTIVE;
    m_iNumJumps = 0;
    m_iNumCompleted = 0;
}

// 0x430AE8.
void CStuntJumpManager::Render() {}

// 0x430AEC. CPool::New inlined, then the element is filled in.
int32 CStuntJumpManager::AddOne(const CBoundBox& bbStart,
                                const CBoundBox& bbEnd,
                                const CVector& vecCamera,
                                int32 iScore) {
    CStuntJumpPool* pool = mp_poolStuntJumps;
    if (!pool)
        return -1;
    int32 index = pool->m_nFreeIndex;
    bool wrapped = false;
    for (;;) {
        ++index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return -1;
            index = 0;
            wrapped = true;
        }
        pool->m_nFreeIndex = index;
        const int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag >= 0)
            continue; // occupied
        pool->m_aFlags[index] = static_cast<uint8>(flag & 0x7F);
        const uint8 used = pool->m_aFlags[pool->m_nFreeIndex];
        pool->m_aFlags[pool->m_nFreeIndex] = static_cast<uint8>(
            (used & 0x80) | ((used + 1) & 0x7F));
        break;
    }
    auto* jump = reinterpret_cast<CStuntJump*>(
        reinterpret_cast<char*>(pool->m_aStorage) +
        pool->m_nFreeIndex * sizeof(CStuntJump));
    if (!jump)
        return -1;
    jump->m_bbStart = bbStart;
    jump->m_bbEnd = bbEnd;
    jump->m_vecCamera = vecCamera;
    jump->m_bPassed = false;
    jump->m_bFound = false;
    jump->m_iScore = iScore;
    ++m_iNumJumps;
    return index;
}

// 0x430BF8.
void CStuntJumpManager::SetActive(bool active) {
    m_bActive = active;
}

// 0x4304D0.
void CStuntJumpManager::Update() {
    if (!mp_poolStuntJumps)
        return;
    CPed* ped = FindPlayerPed(-1);
    const uint8 playerInFocus = g_PlayerInFocus;
    const JumpState state = m_jumpState;

    if (state == JUMP_LANDED) {
        m_iTimer += static_cast<int32>(TimerStepMs());
        if (m_iTimer < 300)
            return;
        CTimer::ms_fTimeScale = 1.0f;
        TheCamera.RestoreWithJumpCut();
        if (m_bHitReward && !mp_Active->m_bPassed) {
            mp_Active->m_bPassed = true;
            ++m_iNumCompleted;
            CStats::IncrementStat(145, 1.0f);
            const int32 reward = m_iNumCompleted == m_iNumJumps
                                     ? 10000
                                     : mp_Active->m_iScore;
            g_Players[playerInFocus].Score += reward;
            StuntJump_ReportFrontendAudioEvent(g_AudioEngine, 43, 0.0f, 1.0f);
            if (uint16* text = TheText.Get("USJ"))
                StuntJump_AddBigMessageQ(text, 5000, 4);
            if (m_iNumCompleted == m_iNumJumps) {
                if (uint16* text = TheText.Get("USJ_ALL"))
                    StuntJump_SetHelpMessage("USJ_ALL", text, false, false,
                                   false, 0);
            }
            if (uint16* text = TheText.Get("REWARD"))
                StuntJump_AddBigMessageWithNumber(text, 6000, 5, reward, -1,
                                        -1, -1, -1, -1);
        }
        m_jumpState = JUMP_INACTIVE;
        mp_Active = nullptr;
        return;
    }

    void* vehicle = Field<void*>(ped, 0x708); // m_pMyVehicle

    if (state == JUMP_JUMPING) {
        if (!mp_Active) {
            m_jumpState = JUMP_INACTIVE;
            return;
        }
        int32 oldTimer = m_iTimer;
        bool landed;
        if (Field<uint8>(vehicle, 0xE9) != 0 && oldTimer > 99) {
            landed = true; // end box not tested (quirk)
        } else {
            landed = g_Players[playerInFocus].PlayerState != 0;
            if ((Field<uint8>(vehicle, 0x5A) & 0xF8) == 0x28 ||
                (Field<uint8>(vehicle, 0x56B) & 0x40) != 0 ||
                (Field<uint8>(vehicle, 0x65) & 0x01) != 0)
                landed = true;
            else if ((Field<uint8>(ped, 0x585) & 0x01) == 0)
                landed = true;
            if (mp_Active->m_bbEnd.IsPointWithin(
                    VehiclePosition(vehicle)))
                m_bHitReward = true;
        }
        if (landed) {
            m_jumpState = JUMP_LANDED;
            m_iTimer = 0;
            oldTimer = 0;
        }
        m_iTimer = oldTimer + static_cast<int32>(TimerStepMs());
        if (oldTimer > 1000 || m_iTimer < 1001)
            return;
        if (!FindPlayerVehicle(-1, false))
            return;
        void* passenger =
            StuntJump_PickRandomPassenger(FindPlayerVehicle(-1, false));
        if (passenger)
            StuntJump_PedSay(passenger, 37, 0, 1.0f, 0, 0, 0);
        return;
    }

    if (state != JUMP_INACTIVE)
        return;
    if (!m_bActive)
        return;
    if (g_Players[playerInFocus].PlayerState != 0)
        return;
    if (!vehicle)
        return;
    if ((Field<uint64>(ped, 0x584) & 0x100) == 0)
        return;
    if (StuntJump_VehicleAppearance(vehicle) == 4)
        return;
    if (Field<void*>(vehicle, 0x5A0) != ped) // pDriver
        return;
    if (StuntJump_VehicleAppearance(vehicle) == 5)
        return;
    if (StuntJump_VehicleAppearance(vehicle) == 3)
        return;
    if (Field<uint8>(vehicle, 0xE9) != 0)
        return;
    const CVector speed = Field<CVector>(vehicle, 0x68);
    const float magnitude =
        std::sqrt(std::fma(speed.z, speed.z,
                           std::fma(speed.x, speed.x,
                                    speed.y * speed.y))) *
        50.0f;
    if (magnitude < 20.0f)
        return;

    for (int32 i = 0; i < 256; ++i) {
        CStuntJumpPool* pool = mp_poolStuntJumps;
        if (static_cast<int8>(pool->m_aFlags[i]) < 0)
            continue; // free slot
        CStuntJump* jump = &pool->m_aStorage[i];
        const CVector pos = VehiclePosition(vehicle);
        const CBoundBox& box = jump->m_bbStart;
        // Inlined test: NaN z passes here (quirk, see above).
        if (pos.x < box.m_vecMin.x || pos.y < box.m_vecMin.y ||
            pos.z < box.m_vecMin.z || pos.x > box.m_vecMax.x ||
            pos.y > box.m_vecMax.y || pos.z > box.m_vecMax.z)
            continue;
        m_jumpState = JUMP_JUMPING;
        mp_Active = jump;
        m_iTimer = 0;
        m_bHitReward = false;
        if (!jump->m_bFound) {
            jump->m_bFound = true;
            CStats::IncrementStat(144, 1.0f);
        }
        CTimer::ms_fTimeScale = 0.3f;
        TheCamera.SetCamPositionForFixedMode(mp_Active->m_vecCamera,
                                             CVector(0.0f, 0.0f, 0.0f));
        TheCamera.TakeControl(
            reinterpret_cast<CEntity*>(vehicle), 15, 2, 1);
    }
}
