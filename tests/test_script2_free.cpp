// Host tests for Script2Free (Control/script2.cpp, 2 opcode
// handlers 300/400; reversed, NOT device-verified). Stub
// practice follows tests/test_script3_free.cpp: data symbols
// defined here with their original mangled names, typed stubs
// for external symbols driven by controllable state, real
// libc/libm. No libc/libm/std::/new/delete/vtable stubs
// (the 444 vtable slot is filled with a plain function).

#undef NDEBUG
#include "../source/game/Core/Script2Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static std::vector<std::string> log_;
static void Log(const std::string& name) { log_.push_back(name); }
static bool LogHas(const char* sub) {
    for (auto& s : log_)
        if (s.find(sub) != std::string::npos)
            return true;
    return false;
}
static int LogIndex(const char* sub) {
    for (std::size_t i = 0; i < log_.size(); i++)
        if (log_[i].find(sub) != std::string::npos)
            return static_cast<int>(i);
    return -1;
}

// ---- controllable stub state ----
static int32 ctlCollectN, ctlStoreN, ctlCompare, ctlPeek;
static std::string ctlLabel = "TEST";
static float ctlGroundZ = 10.0f;
static bool ctlBool, ctlIsPlayer;
static uint8 ctlFading;
static int32 ctlInt = 42;
static void* ctlPtr;
static CVector ctlVec;
static uint16 ctlText[4] = {65, 0, 0, 0};
static std::string ctlLastLabel;
static int32 ctlArgs[20];
static float ctlFloats[20];
static unsigned long long ctlId;

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static float ParamF(int i) {
    extern int32 g_params[];
    float f;
    std::memcpy(&f, &g_params[i], 4);
    return f;
}
static void SetParamF(int i, float f) {
    extern int32 g_params[];
    std::memcpy(&g_params[i], &f, 4);
}

// ---- external class declarations (same minimal set as the
// .cpp; coordinator dedupe) ----
class CEntity;
class CObject;
class CVehicle;
enum eWeaponType : int32;
enum eCopType : int32;
enum ePedType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;
enum eZoneType : int32;

class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
    void RemoveEntityFromList(int32 handle, uint8 type);
};
class CUpsideDownCarCheck {
public:
    void AddCarToCheck(int32 handle);
    void RemoveCarFromCheck(int32 handle);
    bool HasCarBeenUpsideDownForAWhile(int32 handle);
};

class CTheScripts {
public:
    static CMissionCleanup MissionCleanUp;       // 0x9F5C70
    static CUpsideDownCarCheck UpsideDownCars;   // 0x9F5ECC
    static int32 OnAMissionFlag;                 // 0x9F83F8
    static uint8 bAddNextMessageToPreviousBriefs; // 0x9FF3C0
    static uint8 bScriptHasFadedOut;             // 0x9FF3C1
    static bool IsVehicleStopped(CVehicle* vehicle);
    static void CleanUpThisPed(class CPed* ped);
    static void CleanUpThisVehicle(CVehicle* vehicle);
    static void CleanUpThisObject(CObject* object);
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
};
class CAudioEngine {
public:
    void ReportMissionAudioEvent(uint16 event, CVector& pos);
};
class CCarCtrl {
public:
    static float CarDensityMultiplier; // 0x85EBF4
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToEnterAsPassenger(
        const CVehicle& vehicle, int32 seat);
};
class CCarGenerator {
public:
    void SwitchOn();
    void SwitchOff();
};
class CCamera {
public:
    void Restore();
    void TakeControl(CEntity* entity, int16 a, int16 b, int32 c);
    void TakeControlNoEntity(const CVector& pos, int16 a, int32 b);
    void SetCamPositionForFixedMode(const CVector& pos,
                                    const CVector& target);
    void SetFadeColour(uint8 r, uint8 g, uint8 b);
    void Fade(float time, int16 direction);
    uint8 GetFading();
};
class CCutsceneMgr {
public:
    static uint8 IntroTextIsActiveHack; // 0xBA892A
};
class CEntity {
public:
    void UpdateRwFrame();
};
struct RwMatrixTag;
class CMatrix {
public:
    void SetRotateZOnly(float angle);
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CMessages {
public:
    static void AddBigMessageWithNumber(uint16* text, uint32 time,
                                        uint16 style, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f);
    static void AddMessageWithNumber(const char* label, uint16* text,
                                     uint32 time, uint16 style,
                                     int32 a, int32 b, int32 c,
                                     int32 d, int32 e, int32 f,
                                     bool brief);
    static void AddMessageJumpQWithNumber(uint16* text, uint32 time,
                                          uint16 style, int32 a,
                                          int32 b, int32 c, int32 d,
                                          int32 e, int32 f,
                                          bool brief);
};
class COnscreenTimer {
public:
    void AddClock(uint32 var, char* text, bool countDown);
    void ClearClock(uint32 var);
    void ClearCounter(uint32 var);
};
class CUserDisplay {
public:
    static COnscreenTimer OnscnTimer; // 0xBDC5D0
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
    void StartShake(int16 duration, uint8 freq, uint32 a);
};
class CPathFind {
public:
    void SwitchRoadsOffInArea(float minX, float maxX, float minY,
                              float maxY, float minZ, float maxZ,
                              bool a, bool b, bool c);
};
class CPed {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    bool IsPlayer() const;
    int32 GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
    void SetCurrentWeapon(int32 slot);
    void SetAmmo(eWeaponType weapon, uint32 ammo);
    void RemoveWeaponModel(int32 model);
    void SetCharCreatedBy(uint8 createdBy);
};
class CCopPed : public CPed {
public:
    explicit CCopPed(eCopType type);
};
class CEmergencyPed : public CPed {
public:
    CEmergencyPed(uint32 type, uint32 model);
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType type, uint32 model);
};
class CPhysical {
public:
    bool GetHasCollidedWith(CEntity* entity);
};
class CPlayerInfo {
public:
    void MakePlayerSafe(bool safe, float radius);
};
class CPopulation {
public:
    static int32 ms_nTotalMissionPeds; // 0xC90AAC
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32 index);
    static int32 SetEntityBlip(eBlipType type, int32 entity,
                               uint32 colour, eBlipDisplay display,
                               char* name);
    static int32 SetCoordBlip(eBlipType type, CVector pos,
                              uint32 colour, eBlipDisplay display,
                              char* name);
    static void ClearBlip(int32 blip);
    static void ChangeBlipColour(int32 blip, uint32 colour);
    static void ChangeBlipScale(int32 blip, int32 scale);
    static void ChangeBlipDisplay(int32 blip, eBlipDisplay display);
};
class CRestart {
public:
    static void AddHospitalRestartPoint(const CVector& pos,
                                        float heading, int32 a);
    static void AddPoliceRestartPoint(const CVector& pos,
                                      float heading, int32 a);
    static void OverrideNextRestart(const CVector& pos,
                                    float heading);
};
class CShadows {
public:
    static void StoreShadowToBeRendered(uint8 type, CVector* pos,
                                        float a, float b, float c,
                                        float d, int16 e, uint8 f,
                                        uint8 g, uint8 h);
};
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CTaskUtilityLineUpPedWithCar;
class CTaskSimpleCarSetPedInAsPassenger {
public:
    CTaskSimpleCarSetPedInAsPassenger(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* lineUp);
    ~CTaskSimpleCarSetPedInAsPassenger();
    bool ProcessPed(CPed* ped);

private:
    // Stack object at sp+0x18 in the original, field written at
    // +0x38, canary at sp+0x58: size 0x40 (INFERENSI).
    char _raw[0x40];
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInAsPassenger, 0x40);
class CText {
public:
    uint16* Get(const char* key);
};
class CTheCarGenerators {
public:
    static char CarGeneratorArray[]; // 0xCA27B0, stride 0x20
    static int32 CreateCarGenerator(float x, float y, float z,
                                    float heading, int32 model,
                                    int16 a, int16 b, uint8 c,
                                    uint8 d, uint8 e, uint16 f,
                                    uint16 g, uint8 h, uint8 i);
};
class CTheZones {
public:
    static bool DoesPointLieWithinZoneWithGivenName(
        const CVector* pos, unsigned long long name, eZoneType type);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds; // 0xBDC558
    static float ms_fTimeScale;           // 0xBDC578
};
class CWanted {
public:
    static void SetMaximumWantedLevel(int32 level);
};
class CWeaponInfo {
public:
    static CWeaponInfo* GetWeaponInfo(eWeaponType weapon, int8 skill);
};
class CWeather {
public:
    static void ForceWeather(int16 weather);
    static void ForceWeatherNow(int16 weather);
    static void ReleaseWeather();
};
class CWorld {
public:
    static char Players[]; // 0xBDC738, stride 0x1D8
    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static float FindGroundZForCoord(float x, float y);
};

// ---- data-symbol storage ----
int32 g_params[64] asm("ScriptParams");
alignas(16) char g_theText[256] asm("TheText");
alignas(16) char g_theCamera[256] asm("TheCamera");
alignas(16) char g_audioEngine[256] asm("AudioEngine");
alignas(16) char g_thePaths[262144] asm("ThePaths");
CMissionCleanup CTheScripts::MissionCleanUp;
CUpsideDownCarCheck CTheScripts::UpsideDownCars;
int32 CTheScripts::OnAMissionFlag;
uint8 CTheScripts::bAddNextMessageToPreviousBriefs;
uint8 CTheScripts::bScriptHasFadedOut;
float CCarCtrl::CarDensityMultiplier;
char CTheCarGenerators::CarGeneratorArray[0x20 * 16];
uint8 CCutsceneMgr::IntroTextIsActiveHack;
COnscreenTimer CUserDisplay::OnscnTimer;
int32 CPopulation::ms_nTotalMissionPeds;
uint32 CTimer::m_snTimeInMilliseconds;
float CTimer::ms_fTimeScale;
char CWorld::Players[8192];

struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
static PoolView g_pedPool, g_vehiclePool, g_objectPool;
PoolView* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
PoolView* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;
PoolView* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &g_objectPool;

// ---- typed stubs ----
void CMissionCleanup::AddEntityToList(int32 handle, uint8 type) {
    Log("MissionCleanUp::AddEntityToList");
    ctlArgs[0] = handle;
    ctlArgs[1] = type;
}
void CMissionCleanup::RemoveEntityFromList(int32 handle,
                                           uint8 type) {
    Log("MissionCleanUp::RemoveEntityFromList");
    ctlArgs[0] = handle;
    ctlArgs[1] = type;
}
void CUpsideDownCarCheck::AddCarToCheck(int32 handle) {
    Log("UpsideDownCars::AddCarToCheck");
    ctlArgs[2] = handle;
}
void CUpsideDownCarCheck::RemoveCarFromCheck(int32 handle) {
    Log("UpsideDownCars::RemoveCarFromCheck");
    ctlArgs[2] = handle;
}
bool CUpsideDownCarCheck::HasCarBeenUpsideDownForAWhile(
    int32 handle) {
    Log("UpsideDownCars::HasCarBeenUpsideDownForAWhile");
    ctlArgs[2] = handle;
    return ctlBool;
}
bool CTheScripts::IsVehicleStopped(CVehicle* vehicle) {
    Log("IsVehicleStopped");
    ctlPtr = vehicle;
    return ctlBool;
}
void CTheScripts::CleanUpThisPed(CPed* ped) {
    Log("CleanUpThisPed");
    ctlPtr = ped;
}
void CTheScripts::CleanUpThisVehicle(CVehicle* vehicle) {
    Log("CleanUpThisVehicle");
    ctlPtr = vehicle;
}
void CTheScripts::CleanUpThisObject(CObject* object) {
    Log("CleanUpThisObject");
    ctlPtr = object;
}
void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos,
                                             CEntity* entity) {
    Log("ClearSpaceForMissionEntity");
    ctlVec = pos;
    ctlPtr = entity;
}
void CAudioEngine::ReportMissionAudioEvent(uint16 event,
                                           CVector& pos) {
    Log("ReportMissionAudioEvent");
    ctlArgs[3] = event;
    ctlVec = pos;
}
int32 CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(
    const CVehicle& vehicle, int32 seat) {
    Log("ComputeTargetDoorToEnterAsPassenger");
    ctlPtr = const_cast<CVehicle*>(&vehicle);
    ctlArgs[4] = seat;
    return 7;
}
void CCarGenerator::SwitchOn() {
    Log("CarGenerator::SwitchOn");
    ctlPtr = this;
}
void CCarGenerator::SwitchOff() {
    Log("CarGenerator::SwitchOff");
    ctlPtr = this;
}
void CCamera::Restore() { Log("Camera::Restore"); }
void CCamera::TakeControl(CEntity* entity, int16 a, int16 b,
                          int32 c) {
    Log("Camera::TakeControl");
    ctlPtr = entity;
    ctlArgs[5] = a;
    ctlArgs[6] = b;
    ctlArgs[7] = c;
}
void CCamera::TakeControlNoEntity(const CVector& pos, int16 a,
                                  int32 b) {
    Log("Camera::TakeControlNoEntity");
    ctlVec = pos;
    ctlArgs[5] = a;
    ctlArgs[6] = b;
}
void CCamera::SetCamPositionForFixedMode(const CVector& pos,
                                         const CVector& target) {
    Log("Camera::SetCamPositionForFixedMode");
    ctlVec = pos;
    ctlFloats[0] = target.x;
    ctlFloats[1] = target.y;
    ctlFloats[2] = target.z;
}
void CCamera::SetFadeColour(uint8 r, uint8 g, uint8 b) {
    Log("Camera::SetFadeColour");
    ctlArgs[5] = r;
    ctlArgs[6] = g;
    ctlArgs[7] = b;
}
void CCamera::Fade(float time, int16 direction) {
    Log("Camera::Fade");
    ctlFloats[3] = time;
    ctlArgs[5] = direction;
}
uint8 CCamera::GetFading() {
    Log("Camera::GetFading");
    return ctlFading;
}
void CEntity::UpdateRwFrame() {
    Log("Entity::UpdateRwFrame");
    ctlPtr = this;
}
void CMatrix::SetRotateZOnly(float angle) {
    Log("Matrix::SetRotateZOnly");
    ctlPtr = this;
    ctlFloats[4] = angle;
}
void CMatrix::UpdateRwMatrix(RwMatrixTag* rwMatrix) const {
    Log("Matrix::UpdateRwMatrix");
    ctlPtr = rwMatrix;
}
void CMessages::AddBigMessageWithNumber(uint16* text, uint32 time,
                                        uint16 style, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f) {
    Log("AddBigMessageWithNumber");
    ctlPtr = text;
    ctlArgs[8] = static_cast<int32>(time);
    ctlArgs[9] = style;
    ctlArgs[10] = a;
    ctlArgs[11] = b;
    ctlArgs[12] = c;
    ctlArgs[13] = d;
    ctlArgs[14] = e;
    ctlArgs[15] = f;
}
void CMessages::AddMessageWithNumber(const char* label,
                                     uint16* text, uint32 time,
                                     uint16 style, int32 a, int32 b,
                                     int32 c, int32 d, int32 e,
                                     int32 f, bool brief) {
    Log("AddMessageWithNumber");
    ctlLastLabel = label;
    ctlPtr = text;
    ctlArgs[8] = static_cast<int32>(time);
    ctlArgs[9] = style;
    ctlArgs[10] = a;
    ctlArgs[11] = b;
    ctlArgs[12] = c;
    ctlArgs[13] = d;
    ctlArgs[14] = e;
    ctlArgs[15] = f;
    ctlArgs[16] = brief;
}
void CMessages::AddMessageJumpQWithNumber(uint16* text, uint32 time,
                                          uint16 style, int32 a,
                                          int32 b, int32 c, int32 d,
                                          int32 e, int32 f,
                                          bool brief) {
    Log("AddMessageJumpQWithNumber");
    ctlPtr = text;
    ctlArgs[8] = static_cast<int32>(time);
    ctlArgs[9] = style;
    ctlArgs[10] = a;
    ctlArgs[11] = b;
    ctlArgs[12] = c;
    ctlArgs[13] = d;
    ctlArgs[14] = e;
    ctlArgs[15] = f;
    ctlArgs[16] = brief;
}
void COnscreenTimer::AddClock(uint32 var, char* text,
                              bool countDown) {
    Log("OnscnTimer::AddClock");
    ctlArgs[17] = static_cast<int32>(var);
    ctlPtr = text;
    ctlArgs[18] = countDown;
}
void COnscreenTimer::ClearClock(uint32 var) {
    Log("OnscnTimer::ClearClock");
    ctlArgs[17] = static_cast<int32>(var);
}
void COnscreenTimer::ClearCounter(uint32 var) {
    Log("OnscnTimer::ClearCounter");
    ctlArgs[17] = static_cast<int32>(var);
}
alignas(16) static uint8 g_pad[256];
CPad* CPad::GetPad(int32 pad) {
    Log("Pad::GetPad");
    ctlArgs[17] = pad;
    return reinterpret_cast<CPad*>(g_pad);
}
void CPad::StartShake(int16 duration, uint8 freq, uint32 a) {
    Log("Pad::StartShake");
    ctlArgs[18] = duration;
    ctlArgs[19] = freq;
    ctlArgs[3] = static_cast<int32>(a);
}
void CPathFind::SwitchRoadsOffInArea(float minX, float maxX,
                                     float minY, float maxY,
                                     float minZ, float maxZ, bool a,
                                     bool b, bool c) {
    Log("SwitchRoadsOffInArea");
    ctlFloats[5] = minX;
    ctlFloats[6] = maxX;
    ctlFloats[7] = minY;
    ctlFloats[8] = maxY;
    ctlFloats[9] = minZ;
    ctlFloats[10] = maxZ;
    ctlArgs[17] = a;
    ctlArgs[18] = b;
    ctlArgs[19] = c;
}
alignas(16) static uint8 g_pedObjects[0x9C8 * 4];
alignas(16) static uint8 g_vehicleObjects[0xC68 * 4];
alignas(16) static uint8 g_objectObjects[0x220 * 4];
static uint8 g_pedFlags[4], g_vehicleFlags[4], g_objectFlags[4];
alignas(16) static uint8 g_mat[256];
alignas(16) static uint8 g_misc[8192];
static CRunningScript g_script;

void* CPed::operator new(std::size_t size) {
    Log("Ped::operator new");
    ctlArgs[17] = static_cast<int32>(size);
    // Hand back pool slot 2 so the pool-handle computation in
    // case 456 lands on a real index.
    return g_pedObjects + 2 * 0x9C8;
}
bool CPed::IsPlayer() const {
    Log("Ped::IsPlayer");
    return ctlIsPlayer;
}
int32 CPed::GiveWeapon(eWeaponType weapon, uint32 ammo, bool a) {
    Log("Ped::GiveWeapon");
    ctlPtr = this;
    ctlArgs[17] = static_cast<int32>(weapon);
    ctlArgs[18] = static_cast<int32>(ammo);
    ctlArgs[19] = a;
    return ctlInt;
}
void CPed::SetCurrentWeapon(int32 slot) {
    Log("Ped::SetCurrentWeapon");
    ctlPtr = this;
    ctlArgs[17] = slot;
}
void CPed::SetAmmo(eWeaponType weapon, uint32 ammo) {
    Log("Ped::SetAmmo");
    ctlPtr = this;
    ctlArgs[17] = static_cast<int32>(weapon);
    ctlArgs[18] = static_cast<int32>(ammo);
}
void CPed::RemoveWeaponModel(int32 model) {
    Log("Ped::RemoveWeaponModel");
    ctlArgs[17] = model;
}
void CPed::SetCharCreatedBy(uint8 createdBy) {
    Log("Ped::SetCharCreatedBy");
    ctlPtr = this;
    ctlArgs[17] = createdBy;
}
CCopPed::CCopPed(eCopType type) {
    Log("CCopPed");
    ctlArgs[18] = static_cast<int32>(type);
}
CEmergencyPed::CEmergencyPed(uint32 type, uint32 model) {
    Log("CEmergencyPed");
    ctlArgs[18] = static_cast<int32>(type);
    ctlArgs[19] = static_cast<int32>(model);
}
CCivilianPed::CCivilianPed(ePedType type, uint32 model) {
    Log("CCivilianPed");
    ctlArgs[18] = static_cast<int32>(type);
    ctlArgs[19] = static_cast<int32>(model);
}
bool CPhysical::GetHasCollidedWith(CEntity* entity) {
    Log("GetHasCollidedWith");
    ctlPtr = entity;
    ctlArgs[17] = static_cast<int32>(
        reinterpret_cast<uint8*>(this) - g_pedObjects);
    return ctlBool;
}
void CPlayerInfo::MakePlayerSafe(bool safe, float radius) {
    Log("MakePlayerSafe");
    ctlPtr = this;
    ctlArgs[17] = safe;
    ctlFloats[11] = radius;
}
int32 CRadar::GetActualBlipArrayIndex(int32 index) {
    Log("GetActualBlipArrayIndex");
    ctlArgs[17] = index;
    return 0;
}
int32 CRadar::SetEntityBlip(eBlipType type, int32 entity,
                            uint32 colour, eBlipDisplay display,
                            char* name) {
    Log("SetEntityBlip");
    ctlArgs[17] = static_cast<int32>(type);
    ctlArgs[18] = entity;
    ctlArgs[19] = static_cast<int32>(colour);
    ctlArgs[3] = static_cast<int32>(display);
    ctlLastLabel = name;
    return 77;
}
int32 CRadar::SetCoordBlip(eBlipType type, CVector pos,
                           uint32 colour, eBlipDisplay display,
                           char* name) {
    Log("SetCoordBlip");
    ctlArgs[17] = static_cast<int32>(type);
    ctlVec = pos;
    ctlArgs[18] = static_cast<int32>(colour);
    ctlArgs[19] = static_cast<int32>(display);
    ctlLastLabel = name;
    return 78;
}
void CRadar::ClearBlip(int32 blip) {
    Log("ClearBlip");
    ctlArgs[17] = blip;
}
void CRadar::ChangeBlipColour(int32 blip, uint32 colour) {
    Log("ChangeBlipColour");
    ctlArgs[17] = blip;
    ctlArgs[18] = static_cast<int32>(colour);
}
void CRadar::ChangeBlipScale(int32 blip, int32 scale) {
    Log("ChangeBlipScale");
    ctlArgs[17] = blip;
    ctlArgs[18] = scale;
}
void CRadar::ChangeBlipDisplay(int32 blip, eBlipDisplay display) {
    Log("ChangeBlipDisplay");
    ctlArgs[17] = blip;
    ctlArgs[18] = static_cast<int32>(display);
}
void CRestart::AddHospitalRestartPoint(const CVector& pos,
                                       float heading, int32 a) {
    Log("AddHospitalRestartPoint");
    ctlVec = pos;
    ctlFloats[12] = heading;
    ctlArgs[17] = a;
}
void CRestart::AddPoliceRestartPoint(const CVector& pos,
                                     float heading, int32 a) {
    Log("AddPoliceRestartPoint");
    ctlVec = pos;
    ctlFloats[12] = heading;
    ctlArgs[17] = a;
}
void CRestart::OverrideNextRestart(const CVector& pos,
                                   float heading) {
    Log("OverrideNextRestart");
    ctlVec = pos;
    ctlFloats[12] = heading;
}
void CShadows::StoreShadowToBeRendered(uint8 type, CVector* pos,
                                       float a, float b, float c,
                                       float d, int16 e, uint8 f,
                                       uint8 g, uint8 h) {
    Log("StoreShadowToBeRendered");
    ctlArgs[17] = type;
    ctlVec = *pos;
    ctlFloats[13] = a;
    ctlFloats[14] = b;
    ctlFloats[15] = c;
    ctlFloats[16] = d;
    ctlArgs[18] = e;
    ctlArgs[19] = f;
    ctlArgs[3] = g;
    ctlArgs[4] = h;
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag* rwMatrix) const {
    Log("SimpleTransform::UpdateRwMatrix");
    ctlPtr = rwMatrix;
}
CTaskSimpleCarSetPedInAsPassenger::CTaskSimpleCarSetPedInAsPassenger(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* lineUp) {
    Log("TaskSetPedInAsPassenger");
    ctlPtr = vehicle;
    ctlArgs[17] = door;
    ctlArgs[18] = lineUp != nullptr;
}
CTaskSimpleCarSetPedInAsPassenger::
    ~CTaskSimpleCarSetPedInAsPassenger() {
    Log("~TaskSetPedInAsPassenger");
}
bool CTaskSimpleCarSetPedInAsPassenger::ProcessPed(CPed* ped) {
    Log("TaskSetPedInAsPassenger::ProcessPed");
    ctlPtr = ped;
    ctlArgs[19] = Field<uint8>(this, 0x38);
    return true;
}
uint16* CText::Get(const char* key) {
    Log("Text::Get");
    ctlLastLabel = key;
    return ctlText;
}
int32 CTheCarGenerators::CreateCarGenerator(
    float x, float y, float z, float heading, int32 model,
    int16 a, int16 b, uint8 c, uint8 d, uint8 e, uint16 f,
    uint16 g, uint8 h, uint8 i) {
    Log("CreateCarGenerator");
    ctlFloats[13] = x;
    ctlFloats[14] = y;
    ctlFloats[15] = z;
    ctlFloats[16] = heading;
    ctlArgs[10] = model;
    ctlArgs[11] = a;
    ctlArgs[12] = b;
    ctlArgs[13] = c;
    ctlArgs[14] = d;
    ctlArgs[15] = e;
    ctlArgs[16] = f;
    ctlArgs[17] = g;
    ctlArgs[18] = h;
    ctlArgs[19] = i;
    return 55;
}
bool CTheZones::DoesPointLieWithinZoneWithGivenName(
    const CVector* pos, unsigned long long name, eZoneType type) {
    Log("DoesPointLieWithinZoneWithGivenName");
    ctlVec = *pos;
    ctlId = name;
    ctlArgs[17] = static_cast<int32>(type);
    return ctlBool;
}
void CWanted::SetMaximumWantedLevel(int32 level) {
    Log("SetMaximumWantedLevel");
    ctlArgs[17] = level;
}
CWeaponInfo* CWeaponInfo::GetWeaponInfo(eWeaponType weapon,
                                        int8 skill) {
    Log("GetWeaponInfo");
    ctlArgs[17] = static_cast<int32>(weapon);
    ctlArgs[18] = skill;
    return reinterpret_cast<CWeaponInfo*>(g_misc);
}
void CWeather::ForceWeather(int16 weather) {
    Log("ForceWeather");
    ctlArgs[17] = weather;
}
void CWeather::ForceWeatherNow(int16 weather) {
    Log("ForceWeatherNow");
    ctlArgs[17] = weather;
}
void CWeather::ReleaseWeather() { Log("ReleaseWeather"); }
void CWorld::Add(CEntity* entity) {
    Log("World::Add");
    ctlPtr = entity;
}
void CWorld::Remove(CEntity* entity) {
    Log("World::Remove");
    ctlPtr = entity;
}
float CWorld::FindGroundZForCoord(float x, float y) {
    Log("FindGroundZForCoord");
    ctlFloats[17] = x;
    ctlFloats[18] = y;
    return ctlGroundZ;
}

// ---- CRunningScript stubs ----
void CRunningScript::CollectParameters(int16 count) {
    Log("CollectParameters");
    ctlCollectN = count;
}
void CRunningScript::StoreParameters(int16 count) {
    Log("StoreParameters");
    ctlStoreN = count;
}
void CRunningScript::ReadTextLabelFromScript(char* out,
                                             uint8 length) {
    Log("ReadTextLabelFromScript");
    ctlArgs[19] = length;
    std::strncpy(out, ctlLabel.c_str(), length);
    out[length] = '\0';
}
int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {
    Log("CollectNextParameterWithoutIncreasingPC");
    return ctlPeek;
}
void CRunningScript::UpdateCompareFlag(uint8 result) {
    Log("UpdateCompareFlag");
    ctlCompare = result;
}
uint16 CRunningScript::GetIndexOfGlobalVariable() {
    Log("GetIndexOfGlobalVariable");
    return static_cast<uint16>(ctlInt);
}
void CRunningScript::GetCorrectPedModelIndexForEmergencyServiceType(
    int32 type, int32* model) {
    Log("GetCorrectPedModelIndexForEmergencyServiceType");
    ctlArgs[17] = type;
    *model = 123;
}
void CRunningScript::CharInAreaCheckCommand(int32 commandId) {
    Log("CharInAreaCheckCommand");
    ctlArgs[17] = commandId;
}
void CRunningScript::CarInAreaCheckCommand(int32 commandId) {
    Log("CarInAreaCheckCommand");
    ctlArgs[17] = commandId;
}
void CRunningScript::LocateCarCommand(int32 commandId) {
    Log("LocateCarCommand");
    ctlArgs[17] = commandId;
}

static void Reset() {
    log_.clear();
    ctlCollectN = ctlStoreN = ctlCompare = ctlPeek = 0;
    ctlLabel = "TEST";
    ctlGroundZ = 10.0f;
    ctlBool = ctlIsPlayer = false;
    ctlFading = 0;
    ctlInt = 42;
    ctlPtr = nullptr;
    ctlVec = CVector();
    ctlLastLabel.clear();
    std::memset(ctlArgs, 0, sizeof(ctlArgs));
    std::memset(ctlFloats, 0, sizeof(ctlFloats));
    ctlId = 0;
    std::memset(g_params, 0, sizeof(g_params));
    std::memset(g_pedObjects, 0, sizeof(g_pedObjects));
    std::memset(g_vehicleObjects, 0, sizeof(g_vehicleObjects));
    std::memset(g_objectObjects, 0, sizeof(g_objectObjects));
    std::memset(g_mat, 0, sizeof(g_mat));
    std::memset(g_misc, 0, sizeof(g_misc));
    std::memset(CWorld::Players, 0, sizeof(CWorld::Players));
    std::memset(CTheCarGenerators::CarGeneratorArray, 0,
                sizeof(CTheCarGenerators::CarGeneratorArray));
    std::memset(&g_script, 0, sizeof(g_script));
    std::strcpy(g_script.ScriptName, "TESTSCR");
    for (int i = 0; i < 4; i++)
        g_pedFlags[i] = g_vehicleFlags[i] = g_objectFlags[i] =
            static_cast<uint8>(i + 1);
    g_pedPool = {g_pedObjects, g_pedFlags, 4, 0};
    g_vehiclePool = {g_vehicleObjects, g_vehicleFlags, 4, 0};
    g_objectPool = {g_objectObjects, g_objectFlags, 4, 0};
    CTheScripts::OnAMissionFlag = 0;
    CTheScripts::bAddNextMessageToPreviousBriefs = 0;
    CTheScripts::bScriptHasFadedOut = 0;
    CCutsceneMgr::IntroTextIsActiveHack = 0;
    CPopulation::ms_nTotalMissionPeds = 0;
    CTimer::m_snTimeInMilliseconds = 0;
    CTimer::ms_fTimeScale = 0.0f;
    CCarCtrl::CarDensityMultiplier = 0.0f;
}
static uint8* Ped(int i) { return g_pedObjects + i * 0x9C8; }
static uint8* Veh(int i) { return g_vehicleObjects + i * 0xC68; }
static uint8* Obj(int i) { return g_objectObjects + i * 0x220; }
static int32 PedHandle(int i) { return g_pedFlags[i] | (i << 8); }
static int32 VehHandle(int i) {
    return g_vehicleFlags[i] | (i << 8);
}
static int32 ObjHandle(int i) {
    return g_objectFlags[i] | (i << 8);
}

extern "C" int wave_br_script2free_anchor;
int main() {
    if (wave_br_script2free_anchor != 1) return 99;
    // Dispatch ranges / no-ops / default.
    Reset();
    CHECK(g_script.ProcessCommands300To399(300) == -1);
    CHECK(g_script.ProcessCommands300To399(310) == -1);
    CHECK(g_script.ProcessCommands300To399(400) == -1);
    CHECK(g_script.ProcessCommands300To399(312) == -1);
    CHECK(g_script.ProcessCommands300To399(330) == -1);
    CHECK(g_script.ProcessCommands300To399(354) == 0);
    CHECK(g_script.ProcessCommands300To399(358) == 0);
    CHECK(g_script.ProcessCommands300To399(385) == 0);
    CHECK(g_script.ProcessCommands300To399(393) == 0);
    CHECK(g_script.ProcessCommands400To499(399) == -1);
    CHECK(g_script.ProcessCommands400To499(500) == -1);
    CHECK(g_script.ProcessCommands400To499(402) == -1);
    CHECK(g_script.ProcessCommands400To499(433) == -1);
    CHECK(g_script.ProcessCommands400To499(498) == -1);

    // 311 unchecked vehicle model compare.
    Reset();
    g_params[0] = VehHandle(1);
    Field<int16>(Veh(1), 0x32) = 411;
    g_params[1] = 411;
    CHECK(g_script.ProcessCommands300To399(311) == 0);
    CHECK(ctlCollectN == 2 && ctlCompare == 1);
    g_params[1] = 412;
    g_script.ProcessCommands300To399(311);
    CHECK(ctlCompare == 0);

    // 331 car generator, z > -100 gets +0.015, else kept.
    Reset();
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    SetParamF(3, 90.0f);
    g_params[4] = 411; g_params[5] = -1; g_params[6] = 2;
    g_params[7] = 3; g_params[8] = 4; g_params[9] = 5;
    g_params[10] = 600; g_params[11] = 700;
    g_script.ProcessCommands300To399(331);
    CHECK(ctlCollectN == 12 && ctlStoreN == 1 && g_params[0] == 55);
    CHECK_F(ctlFloats[15], 3.015f);
    CHECK(ctlArgs[10] == 411 && ctlArgs[11] == -1 &&
          ctlArgs[18] == 0 && ctlArgs[19] == 1);
    SetParamF(2, -101.0f);
    g_script.ProcessCommands300To399(331);
    CHECK_F(ctlFloats[15], -101.0f);

    // 332 generator switch: 0 off, <101 on+store, >=101 on only.
    Reset();
    g_params[0] = 2; g_params[1] = 0;
    g_script.ProcessCommands300To399(332);
    CHECK(LogHas("SwitchOff"));
    CHECK(ctlPtr == CTheCarGenerators::CarGeneratorArray + 0x40);
    log_.clear();
    g_params[1] = 50;
    g_script.ProcessCommands300To399(332);
    CHECK(LogHas("SwitchOn"));
    CHECK(Field<uint16>(CTheCarGenerators::CarGeneratorArray,
                        0x40 + 0x1A) == 50);
    g_params[1] = 101;
    g_script.ProcessCommands300To399(332);
    CHECK(Field<uint16>(CTheCarGenerators::CarGeneratorArray,
                        0x40 + 0x1A) == 50);

    // 334/335/337 onscreen timer.
    Reset();
    ctlInt = 0x12345;
    g_params[0] = 1;
    g_script.ProcessCommands300To399(334);
    CHECK(ctlArgs[17] == 0x2345 && ctlPtr == nullptr &&
          ctlArgs[18] == 1);
    g_script.ProcessCommands300To399(335);
    CHECK(LogHas("ClearClock") && ctlArgs[17] == 0x2345);
    g_script.ProcessCommands300To399(337);
    CHECK(LogHas("ClearCounter"));

    // 340 zone check: sub-entity position, packed name.
    Reset();
    ctlLabel = "ZONE1";
    ctlBool = true;
    g_params[0] = PedHandle(1);
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = g_misc;
    Field<CVector>(g_misc, 0x08) = CVector(1.0f, 2.0f, 3.0f);
    g_script.ProcessCommands300To399(340);
    CHECK(ctlCompare == 1);
    CHECK_F(ctlVec.x, 1.0f);
    CHECK_F(ctlVec.z, 3.0f);
    char zoneName[9] = {};
    std::memcpy(zoneName, &ctlId, 8);
    CHECK(std::strcmp(zoneName, "ZONE1") == 0);
    CHECK(LogHas("Ped::IsPlayer"));

    // 344/345/346 camera control.
    Reset();
    g_params[0] = VehHandle(1); g_params[1] = 2; g_params[2] = 3;
    g_script.ProcessCommands300To399(344);
    CHECK(ctlPtr == Veh(1) && ctlArgs[5] == 2 && ctlArgs[7] == 1);
    g_params[0] = -1;
    log_.clear();
    g_script.ProcessCommands300To399(344);
    CHECK(!LogHas("TakeControl"));
    g_params[0] = PedHandle(1);
    ctlIsPlayer = true;
    g_script.ProcessCommands300To399(345);
    CHECK(ctlPtr == nullptr);
    ctlIsPlayer = false;
    g_script.ProcessCommands300To399(345);
    CHECK(ctlPtr == Ped(1));
    g_script.ProcessCommands300To399(346);
    CHECK(LogHas("Camera::Restore"));

    // 347/349/351/352.
    Reset();
    g_params[0] = 1; g_params[1] = 500; g_params[2] = 7;
    g_script.ProcessCommands300To399(347);
    CHECK(ctlArgs[18] == 500 && ctlArgs[19] == 7);
    SetParamF(0, 0.5f);
    g_script.ProcessCommands300To399(349);
    CHECK_F(CTimer::ms_fTimeScale, 0.5f);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    SetParamF(3, 4.0f); SetParamF(4, 5.0f); SetParamF(5, 6.0f);
    g_script.ProcessCommands300To399(351);
    CHECK_F(ctlVec.z, 3.0f);
    CHECK_F(ctlFloats[2], 6.0f);
    SetParamF(2, -101.0f);
    g_params[3] = 9;
    g_script.ProcessCommands300To399(352);
    CHECK_F(ctlVec.z, ctlGroundZ);
    CHECK(ctlArgs[5] == 9 && ctlArgs[6] == 1);

    // 353/356/357/359/360/361 blips and fade colour.
    Reset();
    ctlPeek = 1234;
    g_params[0] = 10; g_params[1] = 20; g_params[2] = 3;
    g_script.ProcessCommands300To399(353);
    CHECK(ctlArgs[17] == 1 && ctlArgs[18] == 10 &&
          ctlArgs[19] == 20 && g_params[0] == 77 &&
          ctlStoreN == 1);
    CHECK(ctlLastLabel == "TESTSCR");
    g_params[0] = 77;
    g_script.ProcessCommands300To399(356);
    CHECK(LogHas("ClearBlip") && ctlArgs[17] == 77);
    g_params[1] = 0xFF0000;
    g_script.ProcessCommands300To399(357);
    CHECK(ctlArgs[18] == 0xFF0000);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, -101.0f);
    g_params[3] = 30; g_params[4] = 2;
    g_script.ProcessCommands300To399(359);
    CHECK(ctlArgs[17] == 4 && ctlArgs[18] == 30 &&
          g_params[0] == 78);
    CHECK_F(ctlVec.z, ctlGroundZ);
    g_params[0] = 78; g_params[1] = 5;
    g_script.ProcessCommands300To399(360);
    CHECK(LogHas("ChangeBlipScale") && ctlArgs[18] == 5);
    g_params[0] = 1; g_params[1] = 2; g_params[2] = 3;
    g_script.ProcessCommands300To399(361);
    CHECK(ctlArgs[5] == 1 && ctlArgs[7] == 3);

    // 362 fade + mission flag, 363 fading.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = 1500; g_params[1] = 1;
    CTheScripts::bScriptHasFadedOut = 1;
    g_script.ProcessCommands300To399(362);
    CHECK_F(ctlFloats[3], 1.5f);
    CHECK(CTheScripts::bScriptHasFadedOut == 0);
    g_params[1] = 0;
    g_script.ProcessCommands300To399(362);
    CHECK(CTheScripts::bScriptHasFadedOut == 1);
    g_script.IsThisAMissionScript = 0;
    g_params[1] = 1;
    g_script.ProcessCommands300To399(362);
    CHECK(CTheScripts::bScriptHasFadedOut == 1);
    ctlFading = 1;
    g_script.ProcessCommands300To399(363);
    CHECK(ctlCompare == 1);

    // 364/365/366 restart points.
    Reset();
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    SetParamF(3, 45.0f);
    g_params[4] = 6;
    g_script.ProcessCommands300To399(364);
    CHECK(LogHas("AddHospitalRestartPoint") && ctlArgs[17] == 6);
    g_script.ProcessCommands300To399(365);
    CHECK(LogHas("AddPoliceRestartPoint"));
    g_script.ProcessCommands300To399(366);
    CHECK(LogHas("OverrideNextRestart"));
    CHECK_F(ctlFloats[12], 45.0f);

    // 367 shadow: angled and zero-angle paths.
    Reset();
    g_params[0] = 2;
    SetParamF(1, 1.0f); SetParamF(2, 2.0f); SetParamF(3, 3.0f);
    SetParamF(4, 0.0f); SetParamF(5, 4.0f);
    g_params[6] = 10; g_params[7] = 1; g_params[8] = 2;
    g_params[9] = 3;
    g_script.ProcessCommands300To399(367);
    CHECK(ctlCollectN == 10 && ctlArgs[17] == 2);
    CHECK_F(ctlVec.y, 2.0f);
    CHECK(ctlFloats[13] == 0.0f && std::signbit(ctlFloats[13]));
    CHECK_F(ctlFloats[14], 4.0f);
    CHECK_F(ctlFloats[15], 4.0f);
    CHECK_F(ctlFloats[16], 0.0f);
    SetParamF(4, 1.5707963f);
    g_script.ProcessCommands300To399(367);
    CHECK_F(ctlFloats[13], -4.0f);
    CHECK_F(ctlFloats[14], 0.0f);
    CHECK_F(ctlFloats[16], 4.0f);

    // 370/372/374 heading get (matrix and transform paths).
    Reset();
    g_params[0] = PedHandle(1);
    Field<float>(Ped(1), 0x14) = 1.5707963f;
    g_script.ProcessCommands300To399(370);
    CHECK_F(ParamF(0), 90.0f);
    CHECK(ctlStoreN == 1);
    g_params[0] = VehHandle(1);
    Field<void*>(Veh(1), 0x18) = g_mat;
    Field<float>(g_mat, 0x10) = -1.0f;
    Field<float>(g_mat, 0x14) = 0.0f;
    g_script.ProcessCommands300To399(372);
    CHECK_F(ParamF(0), 90.0f);
    g_params[0] = ObjHandle(1);
    Field<float>(Obj(1), 0x14) = -1.5707963f;
    g_script.ProcessCommands300To399(374);
    CHECK_F(ParamF(0), 270.0f);

    // 371 set ped heading: fields, matrix rotate, rw sync,
    // sub-entity early return.
    Reset();
    g_params[0] = PedHandle(1);
    SetParamF(1, 180.0f);
    Field<void*>(Ped(1), 0x18) = g_mat;
    Field<void*>(Ped(1), 0x20) = g_misc;
    Field<void*>(g_misc, 0x08) = g_misc + 0x100;
    g_script.ProcessCommands300To399(371);
    CHECK_F(Field<float>(Ped(1), 0x6C4), 3.1415927f);
    CHECK_F(Field<float>(Ped(1), 0x6C8), 3.1415927f);
    CHECK(LogHas("Matrix::SetRotateZOnly"));
    CHECK(LogHas("Matrix::UpdateRwMatrix"));
    CHECK(ctlPtr == g_misc + 0x120);
    log_.clear();
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = g_misc;
    SetParamF(1, 90.0f);
    g_script.ProcessCommands300To399(371);
    CHECK(!LogHas("SetRotateZOnly"));
    CHECK_F(Field<float>(Ped(1), 0x6C4), 3.1415927f);

    // 373/375 set heading without matrix.
    Reset();
    g_params[0] = VehHandle(1);
    SetParamF(1, -90.0f);
    g_script.ProcessCommands300To399(373);
    CHECK_F(Field<float>(Veh(1), 0x14), 4.712389f);
    g_params[0] = ObjHandle(1);
    SetParamF(1, 90.0f);
    g_script.ProcessCommands300To399(375);
    CHECK_F(Field<float>(Obj(1), 0x14), 1.5707963f);
    CHECK(LogIndex("World::Remove") <
          LogIndex("Entity::UpdateRwFrame"));
    CHECK(LogIndex("Entity::UpdateRwFrame") <
          LogIndex("World::Add"));

    // 377/379/384/388/389/399.
    Reset();
    ctlBool = true;
    g_params[0] = PedHandle(1); g_params[1] = ObjHandle(1);
    g_script.ProcessCommands300To399(377);
    CHECK(ctlCompare == 1 && ctlPtr == Obj(1));
    g_params[1] = -5;
    g_script.ProcessCommands300To399(377);
    CHECK(ctlPtr == nullptr);
    g_params[0] = PedHandle(1); g_params[1] = 30;
    g_params[2] = 200;
    g_script.ProcessCommands300To399(379);
    CHECK(LogHas("SetAmmo") && ctlArgs[17] == 30 &&
          ctlArgs[18] == 200);
    uint8 pc[8] = {0, 0x34, 0x12, 0, 0, 0, 0, 0};
    g_script.PCPointer = pc;
    g_script.ProcessCommands300To399(384);
    CHECK(CTheScripts::OnAMissionFlag == 0x1234);
    CHECK(g_script.PCPointer == pc + 3);
    g_params[0] = PedHandle(1);
    Field<float>(Ped(1), 0x6AC) = 2.5f;
    g_params[1] = 2;
    g_script.ProcessCommands300To399(388);
    CHECK(ctlCompare == 1);
    g_params[1] = 3;
    g_script.ProcessCommands300To399(388);
    CHECK(ctlCompare == 0);
    g_params[0] = VehHandle(1);
    Field<float>(Veh(1), 0x634) = 1.5f;
    g_params[1] = 1;
    g_script.ProcessCommands300To399(389);
    CHECK(ctlCompare == 1);
    g_params[0] = 999;
    g_script.ProcessCommands300To399(399);
    CHECK(ctlCompare == 1 && ctlArgs[2] == 999);

    // 390/391/392/394/395/396/397/398.
    Reset();
    g_params[0] = 10;
    g_script.ProcessCommands300To399(390);
    CHECK(g_params[0] == 77 && ctlStoreN == 1);
    CHECK(LogHas("ChangeBlipScale"));
    g_script.ProcessCommands300To399(391);
    g_script.ProcessCommands300To399(392);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_script.ProcessCommands300To399(394);
    CHECK(g_params[0] == 78);
    g_params[0] = 78; g_params[1] = 2;
    g_script.ProcessCommands300To399(395);
    CHECK(LogHas("ChangeBlipDisplay") && ctlArgs[18] == 2);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_params[3] = 0x12345;
    g_script.ProcessCommands300To399(396);
    CHECK(LogHas("ReportMissionAudioEvent"));
    CHECK(ctlArgs[3] == 0x2345);
    CHECK_F(ctlVec.z, 3.0f);
    log_.clear();
    g_script.ProcessCommands300To399(397);
    CHECK(ctlCollectN == 4 && ctlStoreN == 1);
    CHECK(log_.size() == 2);
    g_script.ProcessCommands300To399(398);
    CHECK(ctlCollectN == 1);

    // 400/401/417/427/429 delegation.
    Reset();
    g_params[0] = 55;
    g_script.ProcessCommands400To499(400);
    CHECK(LogHas("AddCarToCheck") && ctlArgs[2] == 55);
    g_script.ProcessCommands400To499(401);
    CHECK(LogHas("RemoveCarFromCheck"));
    g_script.ProcessCommands400To499(420);
    CHECK(LogHas("CharInAreaCheckCommand") && ctlArgs[17] == 420);
    g_script.ProcessCommands400To499(428);
    CHECK(LogHas("CarInAreaCheckCommand") && ctlArgs[17] == 428);
    g_script.ProcessCommands400To499(431);
    CHECK(LogHas("LocateCarCommand") && ctlArgs[17] == 431);

    // 434 give weapon: player slot byte, non-player path.
    Reset();
    ctlInt = 3;
    ctlIsPlayer = true;
    g_params[0] = PedHandle(1); g_params[1] = 30;
    g_params[2] = 100;
    Field<void*>(Ped(1), 0x540) = g_misc;
    g_script.ProcessCommands400To499(434);
    CHECK(ctlArgs[17] == 30 && ctlArgs[18] == 100 &&
          ctlArgs[19] == 1);
    CHECK(g_misc[0x2C] == 3);
    ctlIsPlayer = false;
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = g_misc;
    Field<int8>(Ped(1), 0x8DC) = 2;
    Field<int32>(Ped(1), 0x730 + 2 * 0x20) = 31;
    Field<int32>(g_misc, 0x0C) = 321;
    g_script.ProcessCommands400To499(434);
    CHECK(LogHas("SetCurrentWeapon"));
    CHECK(LogHas("GetWeaponInfo") && ctlArgs[18] == 1);
    CHECK(LogHas("RemoveWeaponModel") && ctlArgs[17] == 321);

    // 436 make player safe both branches.
    Reset();
    g_params[0] = 1; g_params[1] = 0;
    g_script.ProcessCommands400To499(436);
    CHECK(ctlPtr == CWorld::Players + 0x1D8);
    CHECK(ctlArgs[17] == 1);
    CHECK_F(ctlFloats[11], 10.0f);
    CCutsceneMgr::IntroTextIsActiveHack = 1;
    g_params[1] = 1;
    g_script.ProcessCommands400To499(436);
    CHECK(ctlArgs[17] == 0);
    CHECK(CCutsceneMgr::IntroTextIsActiveHack == 0);

    // 437/438/439 weather.
    Reset();
    g_params[0] = 5;
    g_script.ProcessCommands400To499(437);
    CHECK(LogHas("ForceWeather") && ctlArgs[17] == 5);
    g_script.ProcessCommands400To499(438);
    CHECK(LogHas("ForceWeatherNow"));
    log_.clear();
    ctlCollectN = 0;
    g_script.ProcessCommands400To499(439);
    CHECK(LogHas("ReleaseWeather") && ctlCollectN == 0);

    // 441 set current weapon by type, full scan, zero type.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = 30;
    Field<int32>(Ped(1), 0x730 + 4 * 0x20) = 30;
    Field<int32>(Ped(1), 0x730 + 9 * 0x20) = 30;
    g_script.ProcessCommands400To499(441);
    CHECK(ctlArgs[17] == 9); // last match wins, no break
    ctlIsPlayer = true;
    Field<void*>(Ped(1), 0x540) = g_misc;
    g_script.ProcessCommands400To499(441);
    CHECK(g_misc[0x2C] == 9);
    g_params[1] = 0;
    g_script.ProcessCommands400To499(441);
    CHECK(g_misc[0x2C] == 0);
    ctlIsPlayer = false;
    g_script.ProcessCommands400To499(441);
    CHECK(ctlArgs[17] == 0);

    // 443/444 object coords + vtable set-pos.
    Reset();
    g_params[0] = ObjHandle(1);
    Field<CVector>(Obj(1), 0x08) = CVector(7.0f, 8.0f, 9.0f);
    g_script.ProcessCommands400To499(443);
    CHECK_F(ParamF(0), 7.0f);
    CHECK_F(ParamF(2), 9.0f);
    CHECK(ctlStoreN == 3);
    static void* vtable[32];
    static float vcallArgs[3];
    static void* vcallSelf;
    static bool vcallFlag;
    struct VCall {
        static void SetPos(void* self, float x, float y, float z,
                           bool flag) {
            vcallSelf = self;
            vcallArgs[0] = x;
            vcallArgs[1] = y;
            vcallArgs[2] = z;
            vcallFlag = flag;
        }
    };
    vtable[0x78 / 8] = reinterpret_cast<void*>(&VCall::SetPos);
    Field<void*>(Obj(1), 0) = vtable;
    g_params[0] = ObjHandle(1);
    SetParamF(1, 1.0f); SetParamF(2, 2.0f); SetParamF(3, -101.0f);
    g_script.ProcessCommands400To499(444);
    CHECK(vcallSelf == Obj(1));
    CHECK_F(vcallArgs[2], ctlGroundZ);
    CHECK(!vcallFlag);
    CHECK(LogHas("ClearSpaceForMissionEntity"));
    CHECK_F(ctlVec.z, ctlGroundZ);
    g_params[0] = -1;
    log_.clear();
    g_script.ProcessCommands400To499(444);
    CHECK(!LogHas("ClearSpaceForMissionEntity"));

    // 445/448/449.
    Reset();
    CTimer::m_snTimeInMilliseconds = 123456;
    g_script.ProcessCommands400To499(445);
    CHECK(g_params[0] == 123456 && ctlStoreN == 1);
    Field<void*>(CWorld::Players, 0) = Ped(1);
    Field<void*>(Ped(1), 0x540) = g_misc;
    Field<void*>(g_misc, 0) = g_misc + 0x100;
    Field<int32>(g_misc + 0x100, 0x2C) = 777;
    g_params[0] = 0;
    g_script.ProcessCommands400To499(448);
    CHECK(g_params[0] == 777);
    ctlBool = true;
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands400To499(449);
    CHECK(ctlCompare == 1 && ctlPtr == Veh(1));

    // 450/451/452/453/455 cleanup + mission list.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands400To499(450);
    CHECK(LogHas("CleanUpThisPed"));
    CHECK(ctlArgs[0] == PedHandle(1) && ctlArgs[1] == 2);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands400To499(451);
    CHECK(LogHas("CleanUpThisVehicle") && ctlArgs[1] == 1);
    g_params[0] = ObjHandle(1);
    g_script.ProcessCommands400To499(452);
    CHECK(LogHas("CleanUpThisObject") && ctlArgs[1] == 3);
    g_script.IsThisAMissionScript = 0;
    log_.clear();
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands400To499(450);
    CHECK(!LogHas("RemoveEntityFromList"));
    g_script.ProcessCommands400To499(453);
    CHECK(LogHas("RemoveEntityFromList") && ctlArgs[1] == 2);
    g_params[0] = ObjHandle(1);
    g_script.ProcessCommands400To499(455);
    CHECK(ctlArgs[1] == 3);

    // 456 create ped in vehicle: civilian, emergency, cop.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = VehHandle(1); g_params[1] = 4; g_params[2] = 0;
    g_params[3] = 1;
    Field<uint64>(Ped(2), 0x584) = ~0ull;
    Field<uint8>(Veh(1), 0x569) = 2;
    g_script.ProcessCommands400To499(456);
    CHECK(ctlCollectN == 4 && ctlStoreN == 1);
    CHECK(LogHas("CCivilianPed"));
    CHECK(ctlArgs[19] == 1); // task field +0x38 set
    CHECK(LogIndex("TaskSetPedInAsPassenger") <
          LogIndex("~TaskSetPedInAsPassenger"));
    CHECK(CPopulation::ms_nTotalMissionPeds == 1);
    CHECK(g_params[0] == PedHandle(2));
    CHECK(ctlArgs[0] == PedHandle(2) && ctlArgs[1] == 2);
    CHECK(Field<uint64>(Ped(2), 0x584) ==
          0xFFFFFFFF7FFFDFFFull);
    log_.clear();
    g_params[0] = VehHandle(1); g_params[1] = 18; g_params[3] = -1;
    g_script.ProcessCommands400To499(456);
    CHECK(LogHas("CEmergencyPed"));
    CHECK(!LogHas("ComputeTargetDoor"));
    log_.clear();
    g_params[0] = VehHandle(1); g_params[1] = 6; g_params[3] = 0;
    g_script.ProcessCommands400To499(456);
    CHECK(LogHas("CCopPed"));
    CHECK(LogHas("ComputeTargetDoor"));

    // 483/484/485 messages.
    Reset();
    ctlLabel = "MSG1";
    g_params[0] = 11; g_params[1] = 5000; g_params[2] = 2;
    g_script.ProcessCommands400To499(483);
    CHECK(LogHas("AddBigMessageWithNumber"));
    CHECK(ctlArgs[8] == 5000 && ctlArgs[9] == 1 &&
          ctlArgs[10] == 11 && ctlArgs[11] == -1 &&
          ctlArgs[15] == -1);
    g_script.ProcessCommands400To499(484);
    CHECK(LogHas("AddMessageWithNumber"));
    CHECK(ctlLastLabel == "MSG1");
    CHECK(ctlArgs[9] == 2 && ctlArgs[16] == 0);
    CHECK(CTheScripts::bAddNextMessageToPreviousBriefs == 1);
    g_script.ProcessCommands400To499(485);
    CHECK(LogHas("AddMessageJumpQWithNumber"));
    CHECK(ctlArgs[16] == 1);

    // 487/488 roads off: min/max pairs, bool flag.
    Reset();
    SetParamF(0, 10.0f); SetParamF(1, 20.0f); SetParamF(2, 30.0f);
    SetParamF(3, 5.0f); SetParamF(4, 25.0f); SetParamF(5, 15.0f);
    g_script.ProcessCommands400To499(487);
    CHECK_F(ctlFloats[5], 5.0f);
    CHECK_F(ctlFloats[6], 10.0f);
    CHECK_F(ctlFloats[7], 20.0f);
    CHECK_F(ctlFloats[8], 25.0f);
    CHECK_F(ctlFloats[9], 15.0f);
    CHECK_F(ctlFloats[10], 30.0f);
    CHECK(ctlArgs[17] == 0 && ctlArgs[18] == 1 &&
          ctlArgs[19] == 0);
    g_script.ProcessCommands400To499(488);
    CHECK(ctlArgs[17] == 1 && ctlArgs[18] == 1);

    // 489/490/491/492/496/499.
    Reset();
    g_params[0] = VehHandle(1);
    Field<uint8>(Veh(1), 0x5E8) = 0xAB;
    Field<uint8>(Veh(1), 0x5EC) = 0xCD;
    g_script.ProcessCommands400To499(489);
    CHECK(g_params[0] == 0xAB && ctlStoreN == 1);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands400To499(490);
    CHECK(g_params[0] == 0xCD);
    SetParamF(0, 2.5f);
    g_script.ProcessCommands400To499(491);
    CHECK_F(CCarCtrl::CarDensityMultiplier, 2.5f);
    g_params[0] = VehHandle(1); g_params[1] = 1;
    Field<void*>(Veh(1), 0x4A8) = g_misc;
    Field<float>(g_misc, 0x04) = 2.0f;
    Field<float>(g_misc, 0x0C) = 3.0f;
    Field<float>(g_misc, 0x24) = 4.0f;
    g_script.ProcessCommands400To499(492);
    CHECK((Field<uint32>(Veh(1), 0x64) & 1) == 1);
    CHECK_F(Field<float>(Veh(1), 0xB0), 6.0f);
    CHECK_F(Field<float>(Veh(1), 0xB4), 15.0f);
    CHECK_F(Field<float>(Veh(1), 0xC4), 8.0f);
    g_params[1] = 0;
    g_script.ProcessCommands400To499(492);
    CHECK((Field<uint32>(Veh(1), 0x64) & 1) == 0);
    CHECK_F(Field<float>(Veh(1), 0xB0), 2.0f);
    CHECK_F(Field<float>(Veh(1), 0xC4), 4.0f);
    g_params[0] = 6;
    g_script.ProcessCommands400To499(496);
    CHECK(LogHas("SetMaximumWantedLevel") && ctlArgs[17] == 6);
    g_params[0] = VehHandle(1);
    Field<uint8>(Veh(1), 0xE9) = 2;
    Field<void*>(Veh(1), 0xF0) = Ped(1);
    Field<uint8>(Ped(1), 0x5A) = 5;
    Field<void*>(Veh(1), 0xF8) = Ped(2);
    Field<uint8>(Ped(2), 0x5A) = 2;
    g_script.ProcessCommands400To499(499);
    CHECK(ctlCompare == 0);
    Field<uint8>(Ped(2), 0x5A) = 0;
    g_script.ProcessCommands400To499(499);
    CHECK(ctlCompare == 1);

    if (failures == 0)
        std::printf("test_script2_free: all checks passed\n");
    return failures ? 1 : 0;
}
