#include "TaskComplexProstituteSolicit.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x28 flags qword (bit0 cleared
// around the line-of-sight test), +0x720 ped type int;
// ped +0x538 intelligence ptr, +0x585 byte bit0, +0x58C byte
// bit6, +0x708 vehicle ptr, +0x932 uint16 counter;
// intelligence +0xC8/+0xD0 entity slots, +0x228 scanned
// entity array (16 entries); vehicle +0x68 velocity,
// +0xB0 float (mass-like, INFERENSI), +0x198 audio entity,
// +0x4A8 model info (byte +0xCD bit1), +0x5A0 driver,
// +0x5E8/+0x5EC passenger bytes; wanted +0x2C level int;
// player info +0xF0 money int; camera +0xB4 int.
//
// The class statics are defined below with their original
// values/symbols, but the code uses literal immediates where
// the original does (100, 16, 0.5625, 56.25, 400, 1000, 2,
// 850/450/120, TERAMATI) instead of loading ms_f*/ms_i*.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* ExtFindPlayerWanted(int32 index) asm("_Z16FindPlayerWantedi");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
int32 ExtGetVehicleAppearance(const void* vehicle)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
bool ExtIsUpsideDown(const void* vehicle)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
bool ExtIsOnItsSide(const void* vehicle)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
bool ExtIsPlayerOnAMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
bool ExtIsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay,
               float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetPlayerInfo(void* ped)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
void ExtLookAt(void* manager, char* name, void* ped, void* entity,
               int32 a, int32 b, void* pos, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
uint16* ExtTextGet(void* text, const char* key)
    asm("_ZN5CText3GetEPKc");
void ExtAddMessage(const char* key, uint16* text, uint32 time,
                   uint16 flag, bool brief)
    asm("_ZN9CMessages10AddMessageEPKcPtjtb");
void ExtClearMessages(uint8 flag)
    asm("_ZN9CMessages13ClearMessagesEh");
bool ExtConversationYes(void* pad)
    asm("_ZN4CPad23ConversationYesJustDownEv");
bool ExtConversationNo(void* pad)
    asm("_ZN4CPad22ConversationNoJustDownEv");
int32 ExtGetAccelerate(void* pad) asm("_ZN4CPad13GetAccelerateEv");
int32 ExtGetBrake(void* pad) asm("_ZN4CPad8GetBrakeEv");
void* ExtGetPad(int32 index) asm("_ZN4CPad6GetPadEi");
void ExtStartShake(void* pad, int16 a, uint8 b, uint32 c)
    asm("_ZN4CPad10StartShakeEshj");
void ExtSetCJMood(int16 mood, uint32 time, int16 a, int16 b,
                  int16 c)
    asm("_ZN23CAEPedSpeechAudioEntity9SetCJMoodEsjsss");
void ExtSetWantedLevel(void* wanted, int32 level)
    asm("_ZN7CWanted14SetWantedLevelEi");
bool ExtLineOfSightClear(const CVector& from, const CVector& to,
                         bool a, bool b, bool c, bool d, bool e,
                         bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtIncrementStat(uint16 stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");
void ExtApplyTurnForce(void* physical, CVector force,
                       CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
void ExtAddAudioEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
void ExtAddHealth(void* info, int32 amount)
    asm("_ZN11CPlayerInfo9AddHealthEi");

void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtEnterCarAsPassengerCtor(void* self, void* vehicle,
                                int32 seat, bool flag)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void ExtCarDriveCtor(void* self, void* vehicle)
    asm("_ZN20CTaskComplexCarDriveC1EP8CVehicle");
void ExtInvertMatrix(const CMatrix& in, CMatrix& out)
    asm("_Z6InvertRK7CMatrixRS_");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");

int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern char theText[] asm("TheText");
extern char pads[] asm("Pads");
extern char theCamera[] asm("TheCamera");
extern char ikChainMan[] asm("g_ikChainMan");
extern uint8 cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntity"
        "I32CEntitySeekPosCalculatorXYOffsetE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset")
    __attribute__((weak));
} // extern "C"
} // namespace
// Outside extern "C"/anonymous namespace: return CVector.
extern CVector ExtGetPositionToOpenCarDoor(const void* vehicle,
                                           int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
extern CVector ExtMatrixTimesVector(const CMatrix& matrix,
                                    const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexProstituteSolicit;

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Original fmadd order: dx*dx + (dy*dy + dz*dz) with the
// first product fused (TERAMATI).
float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::fma(dx, dx, dy * dy + dz * dz);
}

void AddTextMessage(const char* key, uint32 time) {
    ExtAddMessage(key, ExtTextGet(theText, key), time, 1, true);
}

void SaveValue(int32 value) {
    if (useDataFence) {
        ExtAddDataFence();
    }
    void* buffer = std::malloc(4);
    *static_cast<int32*>(buffer) = value;
    ExtSaveData(buffer, 4);
    std::free(buffer);
}

} // namespace

const float Self::ms_fMaxSolicitDistanceSqr = 100.0f;
const int32 Self::ms_iGiveUpTime = 10000;
const float Self::ms_fMaxSolicitSpeedSqr = 4.0f;
const float Self::ms_fSlowEnoughSpeedForSexSqr = 0.5625f;
const float Self::ms_fMinSecludedDistForSexSqr = 400.0f;
const float Self::ms_fTooCloseDistForSexSqr = 56.25f;
const int32 Self::ms_iScanForPedsFreq = 1000;
const float Self::ms_fGiveUpDistanceSqr = 16.0f;
const int32 Self::ms_iChargePerSec = 2;
const int32 Self::ms_iHealthPerSec = 2;
const int32 Self::ms_iShagFreqSlow = 850;
const int32 Self::ms_iShagFreqMid = 450;
const int32 Self::ms_iShagFreqFast = 120;

Self::CTaskComplexProstituteSolicit(CPed* punter)
    : m_pPunterPed(punter),
      m_iLastTimeCarMoving(0),
      m_iNextTimeToScanForPeds(0),
      m_iSecondsCounter(0),
      m_iShaggingFreq(850),
      m_iShagTimeLeft(0) {
    // TERAMATI 0x62FA90: flag word +0x3C is masked to the
    // top three allocation bits and ORed with 0x2c0
    // (firstTime/waitAfterEnteringCar/doSexAudio); every
    // other low bit is cleared, NOT kept (r6 Clone diff
    // @52 orig c0 rev e6 under bitfield RMW assignments).
    uint16* flags = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(this) + 0x3C);
    *flags = static_cast<uint16>((*flags & 0xe000u) | 0x02c0u);
    ExtRegisterReference(punter,
                         reinterpret_cast<void**>(&m_pPunterPed));
}

Self::~CTaskComplexProstituteSolicit() {
    if (void* player = ExtFindPlayerPed(-1)) {
        void* intelligence = At<void*>(player, 0x540);
        void** slot = &At<void*>(intelligence, 0xC8);
        if (*slot) {
            ExtCleanUpOldReference(*slot, slot);
            *slot = nullptr;
        }
        // Orig membersihkan sex-cam hanya bila player ada
        // (wave111 A/B 2026-12-19: player null flags16 tetap
        // ffff, rev lama feff).
        m_bSexCamModeEnabled = 0;
    }
}

CTask* Self::Clone() const {
    return new Self(m_pPunterPed);
}

int32 Self::GetTaskType() const {
    return 1309;
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    const bool aborted =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (aborted) {
        m_bSexCamModeEnabled = 0;
    }
    return aborted;
}

bool Self::IsTaskValid(CPed* ped, CPed* punter) {
    void* player = ExtFindPlayerPed(-1);
    if (!punter || player != punter) {
        return false;
    }
    if (!(At<uint8>(punter, 0x585) & 1)) {
        return false;
    }
    if (At<uint8>(punter, 0x58C) & 0x40) {
        return false;
    }
    void* vehicle = At<void*>(punter, 0x708);
    if (!vehicle) {
        return false;
    }
    void* intelligence = At<void*>(punter, 0x538);
    void* slotPed = At<void*>(intelligence, 0xC8);
    if (slotPed && slotPed != ped) {
        return false;
    }
    if (ExtGetVehicleAppearance(vehicle) != 1) {
        return false;
    }
    if (ExtIsUpsideDown(vehicle) || ExtIsOnItsSide(vehicle)) {
        return false;
    }
    void* task = ExtGetSimplestActiveTask(
        static_cast<uint8*>(intelligence) + 8);
    if (static_cast<CTask*>(task)->GetTaskType() != 709) {
        return false;
    }
    if (At<void*>(vehicle, 0x5A0) != punter) {
        return false;
    }
    void* pedVehicle = At<void*>(ped, 0x708);
    if (pedVehicle && pedVehicle != vehicle) {
        return false;
    }
    if (pedVehicle) {
        if (At<uint8>(vehicle, 0x5E8) != 1) {
            return false;
        }
    } else if (At<uint8>(vehicle, 0x5E8) != 0) {
        return false;
    }
    if (At<uint8>(vehicle, 0x5EC) == 0) {
        return false;
    }
    void* modelInfo = At<void*>(vehicle, 0x4A8);
    if (At<uint8>(modelInfo, 0xCD) & 2) {
        return false;
    }
    if (DistSq(EntityPos(punter), EntityPos(ped)) > 100.0f) {
        return false;
    }
    if (ExtIsPlayerOnAMission()) {
        return false;
    }
    return !ExtIsCoopGameGoingOn();
}

void Self::GetRidOfPlayerProstitute() {
    void* player = ExtFindPlayerPed(-1);
    void* intelligence = At<void*>(player, 0x540);
    void* prostitute = At<void*>(intelligence, 0xC8);
    if (!prostitute) {
        return;
    }
    void* task = ExtFindTaskByType(At<void*>(prostitute, 0x538),
                                   1309);
    if (!task) {
        return;
    }
    At<uint16>(task, 0x3A) = 0;
    At<uint16>(task, 0x3C) |= 4;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!IsTaskValid(ped, m_pPunterPed)) {
        m_bHadEnough = 1;
        return nullptr;
    }
    void* vehicle = At<void*>(m_pPunterPed, 0x708);
    m_InitialVehiclePos = EntityPos(vehicle);
    void* intelligence = At<void*>(m_pPunterPed, 0x540);
    // Slot +0xC8 is overwritten without cleaning the old
    // reference (quirk, TERAMATI).
    At<void*>(intelligence, 0xC8) = ped;
    void* player = ExtFindPlayerPed(-1);
    void* playerIntelligence = At<void*>(player, 0x540);
    void** slot = &At<void*>(playerIntelligence, 0xC8);
    ExtRegisterReference(*slot, slot);
    void** slot2 = &At<void*>(intelligence, 0xD0);
    if (*slot2 != ped) {
        if (*slot2) {
            ExtCleanUpOldReference(*slot2, slot2);
        }
        *slot2 = ped;
        ExtRegisterReference(*slot2, slot2);
    }
    return CreateSubTask(907, ped);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    void* vehicle = m_pPunterPed
        ? At<void*>(m_pPunterPed, 0x708)
        : nullptr;
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 5000, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 700: {
        void* task = ExtTaskNew(0x70);
        ExtEnterCarAsPassengerCtor(task, vehicle, 8, false);
        return static_cast<CTask*>(task);
    }
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, vehicle, 0, 0, true, false);
        return static_cast<CTask*>(task);
    }
    case 725: {
        m_bWaitingToStopInSecludedSpot = 1;
        m_bHavingSex = 0;
        void* task = ExtTaskNew(0x38);
        ExtCarDriveCtor(task, vehicle);
        return static_cast<CTask*>(task);
    }
    case 907: {
        // Inline CTaskComplexSeekEntity<XYOffset> ctor
        // (TERAMATI stores); seek the nearer car door.
        alignas(8) char matrixStorage[0x50];
        std::memset(matrixStorage + 0x40, 0, 12);
        CMatrix& inverse =
            *reinterpret_cast<CMatrix*>(matrixStorage);
        const CMatrix& vehicleMatrix = *reinterpret_cast<CMatrix*>(
            At<void*>(vehicle, 0x18));
        ExtInvertMatrix(vehicleMatrix, inverse);
        const CVector door10 =
            ExtGetPositionToOpenCarDoor(vehicle, 10);
        const CVector door8 =
            ExtGetPositionToOpenCarDoor(vehicle, 8);
        const CVector& pedPos = EntityPos(ped);
        const CVector& chosen =
            DistSq(pedPos, door10) < DistSq(pedPos, door8)
                ? door10
                : door8;
        const CVector offset =
            ExtMatrixTimesVector(inverse, chosen);

        void* task = ExtTaskNew(0x70);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtSeekEntity + 0x10;
        At<void*>(task, 0x18) = vehicle;
        At<uint32>(task, 0x20) = 50000;
        At<uint32>(task, 0x24) = 1000;
        At<float>(task, 0x28) = 1.0f;
        At<float>(task, 0x2C) = 2.0f;
        At<float>(task, 0x30) = 0.0f;
        At<float>(task, 0x34) = 2.0f;
        At<uint64>(task, 0x38) = 0;
        At<uint16>(task, 0x40) = 0;
        At<uint64>(task, 0x44) = 0;
        At<uint16>(task, 0x4C) = 0;
        At<void*>(task, 0x50) = vtSeekPosCalc + 0x10;
        At<CVector>(task, 0x58) = offset;
        At<uint32>(task, 0x68) = 6;
        At<uint8>(task, 0x6C) &= 0xF0;
        if (vehicle) {
            ExtRegisterReference(vehicle,
                                 &At<void*>(task, 0x18));
        }
        ExtMatrixDtor(matrixStorage);
        return static_cast<CTask*>(task);
    }
    case 920: {
        void* task = ExtTaskNew(0x38);
        ExtTurnToFaceCtor(task, m_pPunterPed,
                          headingChangeRateFrac,
                          headingTolerance);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_pPunterPed && !IsTaskValid(ped, m_pPunterPed)) {
        m_bHadEnough = 1;
    }
    switch (m_pSubTask->GetTaskType()) {
    case 704:
        ExtLookAt(ikChainMan, const_cast<char*>("TaskProzzy"),
                  ped, m_pPunterPed, 2500, -1, nullptr, 0, 0.25f,
                  500, 3, 0);
        return CreateSubTask(1302, ped);
    case 907:
        ExtLookAt(ikChainMan, const_cast<char*>("TaskProzzy"),
                  ped, m_pPunterPed, 5000, -1, nullptr, 0, 0.25f,
                  500, 3, 0);
        return CreateSubTask(920, ped);
    case 203:
        if (!m_bAgreedToSex) {
            return CreateSubTask(1302, ped);
        }
        if (cheatsActive[0x62] ||
            At<int32>(ExtGetPlayerInfo(ExtFindPlayerPed(-1)),
                      0xF0) > 19) {
            return CreateSubTask(700, ped);
        }
        ExtClearMessages(0);
        AddTextMessage("PROS_06", 2000);
        AddTextMessage("PROS_09", 3000);
        return CreateSubTask(1302, ped);
    case 700:
        ExtPedSay(ped, 197, 0, 1.0f, 0, 0, 0);
        m_InitialVehiclePos =
            EntityPos(At<void*>(m_pPunterPed, 0x708));
        return CreateSubTask(725, ped);
    case 725:
        return CreateSubTask(704, ped);
    case 920:
        ExtPedSay(ped, 192, 0, 1.0f, 0, 0, 0);
        AddTextMessage("PROS_04", 5000);
        return CreateSubTask(203, ped);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    // Sex-cam flag follows having-sex (TERAMATI sync).
    m_bSexCamModeEnabled = m_bHavingSex;
    if (!IsTaskValid(ped, m_pPunterPed)) {
        m_bHadEnough = 1;
        m_bSexCamModeEnabled = 0;
    }
    const int32 timeStepMs = static_cast<int32>(
        timerTimeStep / 50.0f * 1000.0f);

    if (m_bHadEnough) {
        if (m_iShagTimeLeft != 0) {
            m_iShagTimeLeft = static_cast<int16>(
                static_cast<uint16>(m_iShagTimeLeft) - timeStepMs);
            if (m_iShagTimeLeft < 1) {
                ExtSetCJMood(9, 120000, -1, -1, -1);
                ExtPedSay(m_pPunterPed, 11, 0, 1.0f, 0, 0, 0);
                m_iShagTimeLeft = 0;
            }
            return m_pSubTask;
        }
        if (m_pSubTask->GetTaskType() == 704) {
            return m_pSubTask;
        }
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            return CreateSubTask(704, ped);
        }
        return m_pSubTask;
    }

    const int32 subType = m_pSubTask->GetTaskType();
    if (subType == 203) {
        if (ExtConversationYes(pads)) {
            m_bAgreedToSex = 1;
            if (m_pPunterPed) {
                ExtPedSay(m_pPunterPed, 196, 0, 1.0f, 0, 0, 0);
            }
            return CreateNextSubTask(ped);
        }
        if (!ExtConversationNo(pads)) {
            return m_pSubTask;
        }
        if (m_pPunterPed) {
            ExtPedSay(m_pPunterPed, 195, 0, 1.0f, 0, 0, 0);
        }
        m_bHadEnough = 1;
        return m_pSubTask;
    }
    if (subType == 907 || subType == 700) {
        void* vehicle = At<void*>(m_pPunterPed, 0x708);
        if (DistSq(EntityPos(vehicle), m_InitialVehiclePos) >
            16.0f) {
            m_bHadEnough = 1;
        }
        return m_pSubTask;
    }
    if (subType != 725) {
        return m_pSubTask;
    }

    const uint32 now = timerMs;
    if (At<int32>(theCamera, 0xB4) == 1) {
        m_bWaitAfterEnteringCar = 1;
        m_bNoMoreHealth = 1;
        m_bDoSexAudio = 0;
        m_iLastTimeCarMoving = now;
        m_iShagTimeLeft = 8000;
        return m_pSubTask;
    }
    void* vehicle = At<void*>(m_pPunterPed, 0x708);
    const float vx = At<float>(vehicle, 0x68) * 50.0f;
    const float vy = At<float>(vehicle, 0x6C) * 50.0f;
    const float vz = At<float>(vehicle, 0x70) * 50.0f;
    const float speedSqr = std::fma(vx, vx, vy * vy + vz * vz);
    if (speedSqr >= 0.5625f || m_bWaitAfterEnteringCar) {
        m_bWaitAfterEnteringCar = 0;
        m_iLastTimeCarMoving = now;
    }
    void* wanted = ExtFindPlayerWanted(-1);
    if (now > m_iNextTimeToScanForPeds) {
        m_iNextTimeToScanForPeds = now + 1000;
        m_bPedsNearby = 0;
        m_bPedsReallyNear = 0;
        m_bCopNearby = 0;
        void* intelligence = At<void*>(ped, 0x538);
        for (int i = 0; i < 16; ++i) {
            void* entity =
                At<void*>(intelligence, 0x228 + 8 * i);
            if (!entity || entity == m_pPunterPed ||
                At<int32>(entity, 0x720) == 22) {
                continue;
            }
            const float dist =
                DistSq(EntityPos(entity), EntityPos(ped));
            if (dist < 56.25f) {
                m_bPedsReallyNear = 1;
            }
            if (dist < 400.0f) {
                m_bPedsNearby = 1;
            }
            if (At<int32>(entity, 0x720) != 6 || !wanted ||
                !m_bHavingSex || At<int32>(wanted, 0x2C) > 0) {
                continue;
            }
            uint64& vehicleFlags = At<uint64>(vehicle, 0x28);
            const uint64 saved = vehicleFlags;
            vehicleFlags = saved & ~uint64(1);
            const bool clear = ExtLineOfSightClear(
                EntityPos(entity), EntityPos(m_pPunterPed), true,
                true, false, true, false, true, false);
            vehicleFlags =
                (vehicleFlags & ~uint64(1)) | (saved & 1);
            if (clear) {
                m_bCopNearby = 1;
            }
        }
    }

    if (m_bWaitingToStopInSecludedSpot) {
        if (speedSqr >= 0.5625f ||
            now - m_iLastTimeCarMoving < 4001) {
            return m_pSubTask;
        }
        if (m_bPedsNearby) {
            if (!m_bHavePrintedSecludedMessage) {
                AddTextMessage("PROS_01", 3000);
                m_bHavePrintedSecludedMessage = 1;
            }
            return m_pSubTask;
        }
        m_bWaitingToStopInSecludedSpot = 0;
        m_bHavingSex = 1;
        m_iSecondsCounter = now;
        AddTextMessage("PROS_02", 2000);
        return m_pSubTask;
    }
    if (!m_bHavingSex) {
        return m_pSubTask;
    }
    if (m_bFirstTime) {
        m_bFirstTime = 0;
        m_iShagTimeLeft = 15000;
        ExtIncrementStat(190, 1.0f);
    }
    bool moving = (ExtGetAccelerate(pads) & 0xFFFF) != 0;
    if (!moving) {
        moving = (ExtGetBrake(pads) & 0xFFFF) != 0;
    }
    const int32 random = std::rand();
    bool copSaw = false;
    if (wanted && m_bCopNearby) {
        if (At<int32>(wanted, 0x2C) > 0) {
            // Already wanted: only the moving check below.
        } else {
            ExtSetWantedLevel(ExtFindPlayerWanted(-1), 1);
            copSaw = true;
        }
    }
    if (moving) {
        m_bWaitingToStopInSecludedSpot = 1;
        m_bHavingSex = 0;
        m_bNoMoreHealth = 1;
        m_iLastTimeCarMoving = now;
        if (static_cast<uint32>(random) >= 0x1FFFFFFF &&
            m_iShagTimeLeft > 2999) {
            m_iShagTimeLeft = 8000;
            return m_pSubTask;
        }
        m_bHadEnough = 1;
        m_iShagTimeLeft = 0;
        AddTextMessage("PROS_09", 3000);
        return m_pSubTask;
    }
    if (copSaw || m_bPedsReallyNear) {
        m_bWaitingToStopInSecludedSpot = 1;
        m_bHavingSex = 0;
        m_bNoMoreHealth = 1;
        m_iLastTimeCarMoving = now;
        if (m_iShagTimeLeft > 2999) {
            AddTextMessage("PROS_01", 3000);
            m_iShagTimeLeft = 8000;
        } else {
            m_bHadEnough = 1;
            m_iShagTimeLeft = 0;
        }
        return m_pSubTask;
    }

    m_iShaggingFreq = static_cast<int16>(
        static_cast<uint16>(m_iShaggingFreq) - timeStepMs);
    if (m_iShaggingFreq < 1) {
        // -2^-31 factor is a literal in the original (quirk:
        // the result is in [-0.9, -0.5], TERAMATI).
        float shake = std::fma(
            static_cast<float>(std::rand()) * -0x1p-31f, 0.4f,
            -0.5f);
        if (m_iShagTimeLeft >= 10001) {
            m_iShaggingFreq = 850;
        } else if (m_iShagTimeLeft >= 5001) {
            m_iShaggingFreq = 450;
        } else if (m_iShagTimeLeft >= 1001) {
            m_iShaggingFreq = 120;
        } else {
            m_iShaggingFreq = 850;
            shake *= 0.5f;
            ExtStartShake(ExtGetPad(0), 1000, 120, 0);
        }
        const CVector& vehiclePos = EntityPos(vehicle);
        const CVector& punterPos = EntityPos(m_pPunterPed);
        float force = std::fmin(At<float>(vehicle, 0xB0) / 15.0f,
                                150.0f);
        force = std::fmax(force, At<float>(m_pPunterPed, 0xB0));
        force *= shake;
        const CVector& target =
            (random & 1) ? punterPos : EntityPos(ped);
        ExtApplyTurnForce(vehicle, CVector(0.0f, 0.0f, force),
                          CVector(target.x - vehiclePos.x,
                                  target.y - vehiclePos.y, 0.0f));
        ExtAddAudioEvent(static_cast<uint8*>(vehicle) + 0x198,
                         108, 0.0f);
        if ((static_cast<uint32>(random) >> 28) != 0 &&
            m_bDoSexAudio) {
            ExtPedSay(ped,
                      (random & 0xFFFF) > 0xFE ? 116 : 112, 0,
                      0.5f, 0, 0, 0);
        }
    }

    m_iShagTimeLeft = static_cast<int16>(
        static_cast<uint16>(m_iShagTimeLeft) - timeStepMs);
    if (m_iShagTimeLeft < 1) {
        m_iShagTimeLeft = 3000;
        m_bHavingSex = 0;
        m_bHadEnough = 1;
    }
    if (now - m_iSecondsCounter < 1001) {
        return m_pSubTask;
    }
    m_iSecondsCounter = now;
    void* info = ExtGetPlayerInfo(m_pPunterPed);
    int32& money = At<int32>(info, 0xF0);
    if (cheatsActive[0x62]) {
        money += 2;
    } else if (money - 2 >= 0) {
        money -= 2;
        ExtIncrementStat(33, 2.0f);
        At<uint16>(ped, 0x932) += 1;
    } else {
        money = 0;
        m_bHavingSex = 0;
        m_bHadEnough = 1;
        m_iShagTimeLeft = 0;
        ExtClearMessages(0);
        AddTextMessage("PROS_06", 2000);
        AddTextMessage("PROS_09", 3000);
    }
    if (!m_bNoMoreHealth) {
        ExtAddHealth(info, 2);
    }
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue(GetTaskType());
    if (GetTaskType() != 1309) {
        ExtClassSerializeError(1309, GetTaskType());
        return;
    }
    SaveValue(m_pPunterPed ? ExtGetPedRef(m_pPunterPed) : -1);
}
