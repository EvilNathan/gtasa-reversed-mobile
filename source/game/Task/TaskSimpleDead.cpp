// CTaskSimpleDead — see TaskSimpleDead.h. Bodies reimplemented
// from the arm64 disassembly at 0x584D58 (CreateTask),
// 0x5F0EF0..0x5F1504 (ctor/dtor/ProcessPed) and
// 0x5FAF88..0x5FB10C (Clone/GetTaskType/MakeAbortable/
// Serialize) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names from the reversed
// Ped.h/Entity.h layouts where noted):
//   CPed: +0x08 position (when +0x18 matrix ptr is null, else
//     matrix+0x30), +0x18 matrix*, +0x20 clump, +0x28 entity
//     flags (bit 0 = bUsesCollision), +0x68 move speed x/y/z
//     (+0x68..0x73 zeroed on the non-drowned exit), +0x538
//     intelligence* (ped-scanner entities[16] at +0x228 inside
//     it), +0x584 ped flags (bit 0 bIsStanding, bit 1
//     bWasStanding, bit 8 bInVehicle, bit 28
//     bDoBloodyFootprints on scanned peds), +0x688/+0x690 IK
//     slope pitch/roll, +0x698 IK flags (bit 3 set on the
//     non-drowned exit), +0x6AC health, +0x6D8 ground
//     physical*, +0x6EC ground normal, +0x708 my vehicle*,
//     +0x730 weapon slots (stride 0x20, type int32 first),
//     +0x8DC current weapon slot (int8), +0x8E0 lock-on
//     target* (read on the player peds), +0x92C time of death
//     (written 200 on scanned peds in the blood radius).
//   CAnimBlendAssociation: +0x46 flags (uint16; bit 3 cleared
//     on the drowned-standing blend, no null check — quirk).
//   CWeaponInfo: +0x0C int32 passed to RemoveWeaponModel
//     (model id, INFERENSI). CEventDeadPed is 0x28 bytes
//     (EventDeadPed.h VALIDATE_SIZE).

#include "TaskSimpleDead.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtRemoveWeaponModel(void* ped, int32 model)
    asm("_ZN4CPed17RemoveWeaponModelEi");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtRemoveWeaponAnims(void* ped, int32 group, float delta)
    asm("_ZN4CPed17RemoveWeaponAnimsEif");
void ExtCreateDeadPedWeaponPickups(void* ped)
    asm("_ZN4CPed26CreateDeadPedWeaponPickupsEv");
void ExtCreateDeadPedMoney(void* ped)
    asm("_ZN4CPed18CreateDeadPedMoneyEv");
void ExtEventDeadPedCtor(void* event, void* ped, bool drowned,
                         int32 timeOfDeath)
    asm("_ZN13CEventDeadPedC1EP4CPedbi");
void ExtEventDeadPedDtor(void* event)
    asm("_ZN13CEventDeadPedD1Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetAccidentManager() asm("_Z18GetAccidentManagerv");
void ExtReportAccident(void* manager, void* ped)
    asm("_ZN16CAccidentManager14ReportAccidentEP4CPed");
void ExtDeadPedMakesTyresBloody(void* ped)
    asm("_ZN4CPed23DeadPedMakesTyresBloodyEv");
bool ExtBlood() asm("_ZN13CLocalisation5BloodEv");
bool ExtGetWaterLevelNoWaves(float x, float y, float z,
                             float* waterZ, float* a, float* b)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
bool ExtStoreStaticShadow(uint64 id, uint8 type, void* tex,
                          float* pos, float forwardX,
                          float forwardY, float sideX, float sideY,
                          int16 brightness, uint8 red, uint8 green,
                          uint8 blue, float depth, float scale,
                          float drawDist, bool fromTree,
                          float upDist)
    asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf");
void ExtAddPermanentShadow(uint8 type, void* tex, float* pos,
                           float forwardX, float forwardY,
                           float sideX, float sideY,
                           int16 brightness, uint8 red,
                           uint8 green, uint8 blue, float depth,
                           uint32 duration, float scale)
    asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern void* bloodPoolTex asm("gpBloodPoolTex");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 timerPrevMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
} // extern "C"

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

// The 0x14 bitfield byte is only ever read-modify-written in
// the original, so its upper bits survive every write here.
uint8& FlagsByte(CTaskSimpleDead* task) {
    return At<uint8>(task, 0x14);
}

// Entity position: matrix+0x30 when a matrix is present, else
// the +0x08 position (TERAMATI at every use below).
void EntityPos(const void* entity, float out[3]) {
    const void* matrix = At<void*>(entity, 0x18);
    const char* base = matrix
        ? static_cast<const char*>(matrix) + 0x30
        : static_cast<const char*>(entity) + 0x08;
    out[0] = At<float>(base, 0);
    out[1] = At<float>(base, 4);
    out[2] = At<float>(base, 8);
}

// Is ped the lock-on target (+0x8E0) of player 0 or player 1?
// Player 0 is dereferenced without a null check and player 1
// is looked up twice (quirks kept, TERAMATI).
bool IsPlayerLockOnTarget(const void* ped) {
    if (At<void*>(ExtFindPlayerPed(0), 0x8E0) == ped)
        return true;
    return ExtFindPlayerPed(1) &&
           At<void*>(ExtFindPlayerPed(1), 0x8E0) == ped;
}

// GetMaxBloodPoolRadius, inlined in the original: the cap
// constant's bits are 0x3F400001 (one ulp above 0.75).
constexpr float kMaxBloodPoolRadius = 0.75000006f;
constexpr float kBloodRadiusRate = 0.000150000007f; // 0x391D4952

} // namespace

CTaskSimpleDead::CTaskSimpleDead(int32 iTimeOfDeath,
                                 bool bHasDrowned)
    : m_iTimeOfDeath(iTimeOfDeath) {
    FlagsByte(this) = static_cast<uint8>(
        (FlagsByte(this) & 0xF8) | (bHasDrowned ? 0x02 : 0x00) |
        0x01);
}

CTaskSimpleDead::~CTaskSimpleDead() = default;

CTask* CTaskSimpleDead::Clone() const {
    return new CTaskSimpleDead(m_iTimeOfDeath, m_bHasDrowned);
}

int32 CTaskSimpleDead::GetTaskType() const { return 218; }

bool CTaskSimpleDead::MakeAbortable(CPed*, int32,
                                    const CEvent*) {
    return true;
}

void CTaskSimpleDead::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 218) {
        ExtClassSerializeError(218, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iTimeOfDeath);
    SaveValue<uint8>(m_bHasDrowned);
}

CTask* CTaskSimpleDead::CreateTask() {
    const int32 timeOfDeath = LoadValue<int32>();
    const uint8 hasDrowned = LoadValue<uint8>();
    return new CTaskSimpleDead(timeOfDeath, hasDrowned != 0);
}

bool CTaskSimpleDead::ProcessPed(CPed* ped) {
    bool wasStanding = false;    // standing/was-standing, first time
    bool isPlayerTarget = false; // lock-on target, first time

    if (m_bFirstTime) {
        if (At<uint8>(ped, 0x585) & 0x01) { // bInVehicle
            const int32 door = ExtComputeTargetDoorToExit(
                At<void*>(ped, 0x708), ped);
            // (door | 1) == 11 picks anim 0xBB, else 0xBC
            // (quirk kept; anim names BELUM TERBUKTI).
            ExtBlendAnimation(At<void*>(ped, 0x20), 0,
                              ((door | 1) == 0x0B) ? 0xBB : 0xBC,
                              4.0f);
        }
        ExtSetPedState(ped, 55);
        FlagsByte(this) &= static_cast<uint8>(~0x01);
        wasStanding = (At<uint64>(ped, 0x584) & 0x03) != 0;
        isPlayerTarget = IsPlayerLockOnTarget(ped);
        if (!m_bHasDrowned && !isPlayerTarget &&
            !At<void*>(ped, 0x6D8))
            At<uint64>(ped, 0x28) &= ~uint64(1); // bUsesCollision
        At<float>(ped, 0x6AC) = 0.0f;           // health
        const int8 slot = At<int8>(ped, 0x8DC);
        void* info = ExtGetWeaponInfo(
            At<int32>(ped, 0x730 + slot * 0x20), 1);
        ExtRemoveWeaponModel(ped, At<int32>(info, 0x0C));
        At<uint8>(ped, 0x8DC) = 0;
        if (!ExtIsPlayer(ped)) {
            ExtRemoveWeaponAnims(ped, 0, -1000.0f);
            ExtCreateDeadPedWeaponPickups(ped);
            ExtCreateDeadPedMoney(ped);
        }
        alignas(8) char event[0x28];
        ExtEventDeadPedCtor(event, ped, m_bHasDrowned,
                            m_iTimeOfDeath);
        ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
        ExtReportAccident(ExtGetAccidentManager(), ped);
        ExtEventDeadPedDtor(event);
    }

    bool updateSlope = false;
    if ((FlagsByte(this) & 0x03) == 0x02 &&
        (At<uint8>(ped, 0x584) & 0x01)) {
        // Drowned but still standing: drop collision, clear
        // m_bHasDrowned (quirk), blend anim 0x27 and fall into
        // the slope update. The blend result is dereferenced
        // without a null check (quirk kept).
        At<uint64>(ped, 0x28) &= ~uint64(1);
        FlagsByte(this) &= static_cast<uint8>(~0x02);
        void* anim =
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 0x27, 8.0f);
        At<uint16>(anim, 0x46) &= static_cast<uint16>(~0x08);
        updateSlope = true;
    } else if ((At<uint64>(ped, 0x28) & 0x01) && !m_bHasDrowned &&
               (At<uint8>(ped, 0x584) & 0x01) &&
               !At<void*>(ped, 0x6D8)) {
        if (isPlayerTarget || IsPlayerLockOnTarget(ped)) {
            updateSlope = wasStanding;
        } else {
            At<uint64>(ped, 0x28) &= ~uint64(1);
            updateSlope = true;
        }
    } else {
        updateSlope = wasStanding;
    }

    if (updateSlope) {
        // Slope roll/pitch from the ground normal dotted with
        // the matrix right/forward rows (row names INFERENSI);
        // the matrix pointer is dereferenced unchecked here.
        const float* matrix = At<float*>(ped, 0x18);
        const float nx = At<float>(ped, 0x6EC);
        const float ny = At<float>(ped, 0x6F0);
        const float nz = At<float>(ped, 0x6F4);
        float roll = ny * matrix[1];
        roll = nx * matrix[0] + roll;
        roll = nz * matrix[2] + roll;
        At<float>(ped, 0x690) =
            std::asin(std::fmin(std::fmax(roll, -1.0f), 1.0f));
        float pitch = ny * matrix[5];
        pitch = nx * matrix[4] + pitch;
        pitch = nz * matrix[6] + pitch;
        At<float>(ped, 0x688) =
            std::asin(std::fmin(std::fmax(pitch, -1.0f), 1.0f));
    }

    ExtDeadPedMakesTyresBloody(ped);

    if (ExtBlood() && !m_bHasDrowned) {
        const uint32 elapsed =
            timerMs - static_cast<uint32>(m_iTimeOfDeath);
        const uint32 since2000 = elapsed - 2000;
        float radius = 0.0f;
        if (elapsed >= 2000) {
            radius = elapsed > 7000
                ? kMaxBloodPoolRadius
                : static_cast<float>(since2000) * kBloodRadiusRate;
        }
        const float radiusSq = radius * radius;
        void* intelligence = At<void*>(ped, 0x538);
        for (int32 i = 0; i < 16; ++i) {
            void* other = At<void*>(intelligence, 0x228 + i * 8);
            if (!other)
                continue;
            float otherPos[3];
            float myPos[3];
            EntityPos(other, otherPos);
            EntityPos(ped, myPos);
            const float dx = otherPos[0] - myPos[0];
            const float dy = otherPos[1] - myPos[1];
            const float dz = otherPos[2] - myPos[2];
            const float distSq = dx * dx + dy * dy + dz * dz;
            // Original skips on fcmp b.ge, so a NaN distance
            // still writes (quirk kept).
            if (!(distSq >= radiusSq)) {
                At<int32>(other, 0x92C) = 200;
                At<uint64>(other, 0x584) |= uint64(1) << 28;
            }
        }

        if (elapsed >= 2001 && !m_bBloodPuddleCreated) {
            float pos[3];
            EntityPos(ped, pos);
            // The water check only runs on the frame the
            // 2000 ms mark is crossed (TERAMATI unsigned
            // comparison against the frame delta).
            if (since2000 <= timerMs - timerPrevMs) {
                float waterZ;
                if (ExtGetWaterLevelNoWaves(pos[0], pos[1], pos[2],
                                            &waterZ, nullptr,
                                            nullptr)) {
                    float now[3];
                    EntityPos(ped, now);
                    // fcmp b.gt skip: NaN also marks created.
                    if (!(now[2] > waterZ))
                        FlagsByte(this) |= 0x04;
                }
            }
            if (!m_bBloodPuddleCreated && ExtBlood()) {
                if ((since2000 >> 3) > 0x270) {
                    ExtAddPermanentShadow(
                        1, bloodPoolTex, pos, kMaxBloodPoolRadius,
                        0.0f, 0.0f, -kMaxBloodPoolRadius, 255, 200,
                        0, 0, 4.0f, 40000, 1.0f);
                    FlagsByte(this) |= 0x04;
                } else {
                    // The static-shadow id is this+0x11, inside
                    // m_iTimeOfDeath (quirk kept, TERAMATI).
                    // This path does not set
                    // m_bBloodPuddleCreated, so it repeats
                    // until the permanent shadow takes over.
                    const float extent =
                        static_cast<float>(since2000) *
                        kBloodRadiusRate;
                    ExtStoreStaticShadow(
                        static_cast<uint64>(
                            reinterpret_cast<uintptr_t>(this) +
                            0x11),
                        1, bloodPoolTex, pos, extent, 0.0f, 0.0f,
                        -extent, 255, 200, 0, 0, 4.0f, 1.0f, 40.0f,
                        false, 0.0f);
                }
            }
        }
    }

    if (m_bHasDrowned) {
        At<uint64>(ped, 0x584) &= ~uint64(0x03);
    } else {
        At<int32>(ped, 0x698) |= 0x08;
        At<int32>(ped, 0x68) = 0;
        At<uint64>(ped, 0x6C) = 0;
    }
    return false;
}
