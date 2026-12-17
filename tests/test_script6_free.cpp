// Host tests for Script6Free (Control/script6.cpp, 3
// functions: LoadMissionScript + the 1000/1100 opcode
// handlers; reversed, NOT device-verified). Stub practice
// follows tests/test_script_free.cpp / test_script12_free.cpp:
// strong typed stubs where the test drives behaviour, data
// symbols defined here with their original mangled names. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs:
// sprintf/strcmp/strncpy/sqrtf/fminf/fmaxf are the real ones.

#undef NDEBUG
#include "../source/game/Core/Script6Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

class CEntity; class CObject; class CPed; class CVehicle;
class CMatrix; class CPad; class CTask;
class CTaskUtilityLineUpPedWithCar;
struct RwMatrixTag;
enum eWeaponType : int32;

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

// ---- controllable stub state ----
static std::vector<int32> ctlParams;
static std::size_t ctlParamCursor;
static std::vector<int32> stored;
static int32 compareResult;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static int32 varSlot;
static int32 ctlVarArg;
static int32 ctlPeek;
static bool ctlBool;
static int32 ctlInt;
static float ctlFloat;
static CVector ctlVec;
static void* ctlPtr;
static char ctlText[64];
static float ctlArgs[8];
static int32 ctlIArgs[8];
alignas(16) static char ctlPadBuf[1024];
alignas(16) static char ctlTaskBuf[256];
static int32 ctlWheel[8];
static uint32 ctlEngine;
static bool ctlMenuValid;
static int32 ctlReadBytes;
static unsigned long long ctlFile;

class CTask;
class CTaskUtilityLineUpPedWithCar;
struct RwMatrixTag;
enum eWeaponType : int32;
class CVector2D {
public:
    float x, y;
};
VALIDATE_SIZE(CVector2D, 0x8);

CVector Multiply3x3(const CMatrix& mat, const CVector& vec);
CVector FindPlayerCoors(int32 player);
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY);

class CMatrix {
public:
    void SetRotate(float x, float y, float z);
    void UpdateRwMatrix(RwMatrixTag* rw) const;
};
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rw) const;
};
class CEntity {
public:
    void UpdateRwFrame();
};
class CWorld {
public:
    static void SetAllCarsCanBeDamaged(bool damaged);
    static void ClearPedsFromArea(float x1, float y1, float z1,
                                  float x2, float y2, float z2);
    static float FindGroundZForCoord(float x, float y);
    static void ExtinguishAllCarFiresInArea(CVector pos,
                                            float radius);
    static void Remove(CEntity* entity);
    static void Add(CEntity* entity);
};
class CMessages {
public:
    static void ClearSmallMessagesOnly();
};
class CPlayerPed {
public:
    bool CanPlayerStartMission();
    CPad* GetPadFromPlayer();
};
class CPlayerInfo {
public:
    void MakePlayerSafe(bool safe, float radius);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
    void SetDrunkInputDelay(int32 delay);
    void GetLeftAnalogue(CVector2D* out);
    void GetRightAnalogue(CVector2D* out);
    bool GetTarget(bool arg);
};
class CVehicle {
public:
    void ExtinguishCarFire();
    int32 GetVehicleAppearance() const;
};
class CAutomobile {
public:
    void TellHeliToGoToCoors(float x, float y, float z,
                             float a, float b);
};
class CDamageManager {
public:
    uint32 GetEngineStatus() const;
    uint32 GetWheelStatus(int32 wheel) const;
};
class CPedIntelligence {
public:
    void FlushImmediately(bool arg);
};
class CTaskManager {
public:
    CTask* FindActiveTaskByType(int32 type) const;
    CTask* GetSimplestActiveTask() const;
};
class CTaskSimpleCarSetPedInAsPassenger {
public:
    CTaskSimpleCarSetPedInAsPassenger(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* task);
    ~CTaskSimpleCarSetPedInAsPassenger();
    bool ProcessPed(CPed* ped);
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToEnterAsPassenger(
        const CVehicle& vehicle, int32 arg);
};
class CPed {
public:
    void DettachPedFromEntity();
    void AttachPedToEntity(CEntity* entity, CVector offset,
                           uint16 heading, float angle,
                           eWeaponType weapon);
    bool IsAlive() const;
    void EnablePedSpeech();
    void DisablePedSpeech(int16 arg);
    void ClearWeapons();
    void CreateDeadPedPickupCoors(float* x, float* y, float* z);
};
class CPedGroup;
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CPedGroupMembership {
public:
    bool IsLeader(const CPed* ped) const;
    int32 CountMembersExcludingLeader() const;
};
class CPedGeometryAnalyser {
public:
    static bool CanPedTargetPed(CPed& ped, CPed& target,
                                bool arg);
};
class CHID {
public:
    static int32 GetInputType();
};
class CLocalisation {
public:
    static bool GermanGame();
    static bool Metric();
};
class CAudioEngine {
public:
    void ClearMissionAudio(uint8 arg);
    void RetuneRadio(int8 station);
};
class CCamera {
public:
    void SetNearClipScript(float clip);
    void SetParametersForScriptInterpolation(float a, float b,
                                             uint32 time);
};
class CStats {
public:
    static void SetStatValue(uint16 stat, float value);
    static void RegisterFastestTime(int32 a, int32 b);
};
class CCredits {
public:
    static void Start();
    static void Stop();
};
class CRemote {
public:
    static void GivePlayerRemoteControlledCar(float x, float y,
                                              float z,
                                              float angle,
                                              uint16 model);
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32 index);
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* d);
};
class CText {
public:
    char* Get(const char* key);
};
class CTimer {
public:
    static void Suspend();
    static void Resume();
};
class CFileMgr {
public:
    static void ChangeDir(const char* dir);
    static void SetDir(const char* dir);
    static void SetDirMyDocuments();
    static unsigned long long OpenFile(const char* name,
                                       const char* mode);
    static int32 Seek(unsigned long long file, int32 offset,
                      int32 whence);
    static int32 ReadBytes(unsigned long long file, char* buf,
                           int32 size);
    static bool CloseFile(unsigned long long file);
};
class CGameLogic {
public:
    static void ClearSkip(bool arg);
};
class CMenuManager {
public:
    bool CheckMissionPackValidMenu();
};
class CTheScripts {
public:
    static void WipeLocalVariableMemoryForMissionScript();
    static CRunningScript* StartNewScript(uint8* pc);
};


// ---- data-symbol storage (original mangled names) ----
int32 g_scriptParams[64] asm("ScriptParams");
alignas(16) char g_theCamera[8192] asm("TheCamera");
alignas(16) char g_audioEngine[4096] asm("AudioEngine");
alignas(16) char g_rsGlobal[256] asm("RsGlobal");
alignas(16) char g_theText[4096] asm("TheText");
alignas(16) char g_frontEnd[4096] asm("FrontEndMenuManager");
char g_gString[256] asm("gString");
int32 g_missionReplay asm("missionReplaySetting");
uint16 g_miRevenue asm("MI_PICKUP_REVENUE");
struct PoolViewT { uint8* objects; uint8* flags; };
static PoolViewT pedPool, vehiclePool, objectPool;
void* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &pedPool;
void* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &vehiclePool;
void* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &objectPool;
alignas(16) char g_players[8192] asm("_ZN6CWorld7PlayersE");
uint8 g_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
uint8 g_useTextCommands asm("_ZN11CTheScripts15UseTextCommandsE");
int16 g_numExclusive
    asm("_ZN11CTheScripts31NumberOfExclusiveMissionScriptsE");
int32 g_multiScriptArray[70000]
    asm("_ZN11CTheScripts16MultiScriptArrayE");
uint8 g_missionPack asm("_ZN5CGame16bMissionPackGameE");
alignas(16) uint8 g_scriptSpace[339000]
    asm("_ZN11CTheScripts11ScriptSpaceE");
uint8 g_alreadyRunning
    asm("_ZN11CTheScripts29bAlreadyRunningAMissionScriptE");
uint8 g_failMission asm("_ZN11CTheScripts18FailCurrentMissionE");
void* g_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
void* g_pIdleScripts asm("_ZN11CTheScripts12pIdleScriptsE");
uint16 g_numIntroLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
alignas(16) char g_introLines[65536]
    asm("_ZN11CTheScripts14IntroTextLinesE");
uint8 g_creditsGoing asm("_ZN8CCredits13bCreditsGoingE");
uint8 g_cheats[256] asm("_ZN6CCheat15m_aCheatsActiveE");
uint32 g_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint8 g_disableRemote asm("_ZN8CVehicle24bDisableRemoteDetonationE");
void* g_modelInfoPtrs[4096]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char g_pickUps[65536] asm("_ZN8CPickups8aPickUpsE");

// ---- stub definitions ----
CVector Multiply3x3(const CMatrix&, const CVector& v) {
    Log("Multiply3x3");
    return CVector(v.x + ctlVec.x, v.y + ctlVec.y, v.z + ctlVec.z);
}
CVector FindPlayerCoors(int32 player) {
    Log("FindPlayerCoors");
    ctlIArgs[0] = player;
    return ctlVec;
}
void CorrectAspect(float& x, float& y, float& sx, float& sy) {
    Log("CorrectAspect");
    ctlArgs[0] = x; ctlArgs[1] = y; ctlArgs[2] = sx;
    ctlArgs[3] = sy;
    x *= 2.0f; y *= 3.0f;
}
void CMatrix::SetRotate(float x, float y, float z) {
    Log("SetRotate");
    ctlArgs[0] = x; ctlArgs[1] = y; ctlArgs[2] = z;
    // Mimic a rotation matrix whose translation is zeroed.
    std::memset(reinterpret_cast<char*>(this) + 0x30, 0, 12);
}
void CMatrix::UpdateRwMatrix(RwMatrixTag*) const {
    Log("MatrixUpdateRw");
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    Log("TransformUpdateRw");
}
void CEntity::UpdateRwFrame() { Log("UpdateRwFrame"); }
void CWorld::SetAllCarsCanBeDamaged(bool b) {
    Log(b ? "CarsDamaged1" : "CarsDamaged0");
}
void CWorld::ClearPedsFromArea(float a, float b, float c,
                               float d, float e, float f) {
    Log("ClearPeds");
    ctlArgs[0] = a; ctlArgs[1] = b; ctlArgs[2] = c;
    ctlArgs[3] = d; ctlArgs[4] = e; ctlArgs[5] = f;
}
float CWorld::FindGroundZForCoord(float, float) {
    Log("GroundZ");
    return ctlFloat;
}
void CWorld::ExtinguishAllCarFiresInArea(CVector, float r) {
    Log("ExtinguishArea");
    ctlArgs[0] = r;
}
void CWorld::Remove(CEntity*) { Log("WorldRemove"); }
void CWorld::Add(CEntity*) { Log("WorldAdd"); }
void CMessages::ClearSmallMessagesOnly() { Log("ClearSmall"); }
bool CPlayerPed::CanPlayerStartMission() {
    Log("CanStartMission");
    return ctlBool;
}
CPad* CPlayerPed::GetPadFromPlayer() {
    return reinterpret_cast<CPad*>(ctlPadBuf);
}
void CPlayerInfo::MakePlayerSafe(bool b, float r) {
    Log("MakePlayerSafe");
    ctlIArgs[0] = b;
    ctlArgs[0] = r;
}
CPad* CPad::GetPad(int32 pad) {
    Log("GetPad");
    ctlIArgs[1] = pad;
    return reinterpret_cast<CPad*>(ctlPadBuf);
}
void CPad::SetDrunkInputDelay(int32 d) {
    Log("DrunkDelay");
    ctlIArgs[0] = d;
}
void CPad::GetLeftAnalogue(CVector2D* out) {
    out->x = 1.9f; out->y = -2.9f;
}
void CPad::GetRightAnalogue(CVector2D* out) {
    out->x = 3.5f; out->y = 4.5f;
}
bool CPad::GetTarget(bool) { return ctlBool; }
void CVehicle::ExtinguishCarFire() { Log("ExtinguishCar"); }
int32 CVehicle::GetVehicleAppearance() const {
    Log("Appearance");
    return ctlInt;
}
void CAutomobile::TellHeliToGoToCoors(float a, float b, float c,
                                      float d, float e) {
    Log("TellHeli");
    ctlArgs[0] = a; ctlArgs[1] = b; ctlArgs[2] = c;
    ctlArgs[3] = d; ctlArgs[4] = e;
}
uint32 CDamageManager::GetEngineStatus() const {
    return ctlEngine;
}
uint32 CDamageManager::GetWheelStatus(int32 wheel) const {
    return static_cast<uint32>(ctlWheel[wheel & 7]);
}
void CPedIntelligence::FlushImmediately(bool) { Log("Flush"); }
CTask* CTaskManager::FindActiveTaskByType(int32 type) const {
    Log("FindTask");
    ctlIArgs[0] = type;
    return ctlInt == type
               ? reinterpret_cast<CTask*>(ctlTaskBuf)
               : nullptr;
}
CTask* CTaskManager::GetSimplestActiveTask() const {
    return ctlPtr ? reinterpret_cast<CTask*>(ctlPtr) : nullptr;
}
CTaskSimpleCarSetPedInAsPassenger::
    CTaskSimpleCarSetPedInAsPassenger(
        CVehicle*, int32 door, CTaskUtilityLineUpPedWithCar*) {
    Log("TaskCtor");
    ctlIArgs[0] = door;
}
CTaskSimpleCarSetPedInAsPassenger::
    ~CTaskSimpleCarSetPedInAsPassenger() {
    Log("TaskDtor");
}
bool CTaskSimpleCarSetPedInAsPassenger::ProcessPed(CPed*) {
    Log("TaskProcess");
    ctlIArgs[1] = reinterpret_cast<uint8*>(this)[0x38];
    return true;
}
int32 CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(
    const CVehicle&, int32 arg) {
    Log("ComputeDoor");
    return arg + 10;
}
void CPed::DettachPedFromEntity() { Log("Dettach"); }
void CPed::AttachPedToEntity(CEntity*, CVector off, uint16 h,
                             float angle, eWeaponType w) {
    Log("Attach");
    ctlArgs[0] = off.x; ctlArgs[1] = off.y; ctlArgs[2] = off.z;
    ctlArgs[3] = angle;
    ctlIArgs[0] = h; ctlIArgs[1] = w;
}
bool CPed::IsAlive() const { return ctlBool; }
void CPed::EnablePedSpeech() { Log("EnableSpeech"); }
void CPed::DisablePedSpeech(int16) { Log("DisableSpeech"); }
void CPed::ClearWeapons() { Log("ClearWeapons"); }
void CPed::CreateDeadPedPickupCoors(float* x, float* y,
                                    float* z) {
    *x = 1.0f; *y = 2.0f; *z = 3.0f;
}
CPedGroup* CPedGroups::GetPedsGroup(const CPed*) {
    return reinterpret_cast<CPedGroup*>(ctlPtr);
}
bool CPedGroupMembership::IsLeader(const CPed*) const {
    return ctlBool;
}
int32 CPedGroupMembership::CountMembersExcludingLeader() const {
    return ctlInt;
}
bool CPedGeometryAnalyser::CanPedTargetPed(CPed&, CPed&, bool) {
    return ctlBool;
}
int32 CHID::GetInputType() { return ctlInt; }
bool CLocalisation::GermanGame() { return ctlBool; }
bool CLocalisation::Metric() { return ctlBool; }
void CAudioEngine::ClearMissionAudio(uint8 a) {
    Log("ClearMissionAudio");
    ctlIArgs[0] = a;
}
void CAudioEngine::RetuneRadio(int8 s) {
    Log("RetuneRadio");
    ctlIArgs[0] = s;
}
void CCamera::SetNearClipScript(float c) {
    Log("NearClip");
    ctlArgs[0] = c;
}
void CCamera::SetParametersForScriptInterpolation(float a,
                                                  float b,
                                                  uint32 t) {
    Log("CamInterp");
    ctlArgs[0] = a; ctlArgs[1] = b; ctlIArgs[0] = (int32)t;
}
void CStats::SetStatValue(uint16 stat, float v) {
    Log("SetStat");
    ctlIArgs[0] = stat; ctlArgs[0] = v;
}
void CStats::RegisterFastestTime(int32 a, int32 b) {
    Log("FastestTime");
    ctlIArgs[0] = a; ctlIArgs[1] = b;
}
void CCredits::Start() { Log("CreditsStart"); }
void CCredits::Stop() { Log("CreditsStop"); }
void CRemote::GivePlayerRemoteControlledCar(float x, float y,
                                            float z, float a,
                                            uint16 model) {
    Log("RemoteCar");
    ctlArgs[0] = x; ctlArgs[1] = y; ctlArgs[2] = z;
    ctlArgs[3] = a; ctlIArgs[0] = model;
}
int32 CPickups::GetActualPickupIndex(int32 i) {
    Log("ActualPickup");
    ctlIArgs[2] = i;
    return i;
}
int32 CPickups::GenerateNewOne(CVector pos, uint32 model,
                               uint8 type, uint32 a, uint32 b,
                               bool, char*) {
    Log("GeneratePickup");
    ctlArgs[0] = pos.x; ctlArgs[1] = pos.y; ctlArgs[2] = pos.z;
    ctlIArgs[0] = (int32)model; ctlIArgs[1] = type;
    ctlIArgs[3] = (int32)a; ctlIArgs[4] = (int32)b;
    return 4242;
}
char* CText::Get(const char* key) {
    Log("TextGet");
    std::strncpy(ctlText, key, sizeof(ctlText) - 1);
    return ctlText;
}
void CTimer::Suspend() { Log("Suspend"); }
void CTimer::Resume() { Log("Resume"); }
void CFileMgr::ChangeDir(const char* d) {
    Log(std::string("ChangeDir:") + d);
}
void CFileMgr::SetDir(const char* d) {
    Log(std::string("SetDir:") + d);
}
void CFileMgr::SetDirMyDocuments() { Log("SetDirMyDocuments"); }
unsigned long long CFileMgr::OpenFile(const char* name,
                                      const char* mode) {
    Log(std::string("OpenFile:") + name + ":" + mode);
    return ctlFile;
}
int32 CFileMgr::Seek(unsigned long long, int32 off, int32) {
    Log("Seek");
    ctlIArgs[0] = off;
    return 0;
}
int32 CFileMgr::ReadBytes(unsigned long long, char*, int32 n) {
    Log("ReadBytes");
    ctlIArgs[1] = n;
    return ctlReadBytes;
}
bool CFileMgr::CloseFile(unsigned long long) {
    Log("CloseFile");
    return false;
}
void CGameLogic::ClearSkip(bool) { Log("ClearSkip"); }
bool CMenuManager::CheckMissionPackValidMenu() {
    Log("CheckPack");
    return ctlMenuValid;
}
void CTheScripts::WipeLocalVariableMemoryForMissionScript() {
    Log("WipeLocal");
}
static CRunningScript startedScript;
CRunningScript* CTheScripts::StartNewScript(uint8* pc) {
    Log("StartNewScript");
    ctlPtr = pc;
    return &startedScript;
}

// CRunningScript members used by the handlers.
void CRunningScript::CollectParameters(int16 count) {
    Log("Collect");
    for (int32 i = 0; i < count; i++)
        g_scriptParams[i] =
            ctlParamCursor < ctlParams.size()
                ? ctlParams[ctlParamCursor++]
                : 0;
}
void CRunningScript::StoreParameters(int16 count) {
    Log("Store");
    for (int32 i = 0; i < count; i++)
        stored.push_back(g_scriptParams[i]);
}
void CRunningScript::UpdateCompareFlag(uint8 result) {
    compareResult = result;
}
void CRunningScript::ReadTextLabelFromScript(char* out,
                                             uint8 length) {
    Log("ReadLabel");
    std::string label = ctlLabelCursor < ctlLabels.size()
                            ? ctlLabels[ctlLabelCursor++]
                            : "";
    std::strncpy(out, label.c_str(), length);
    out[length] = '\0';
}
int32* CRunningScript::GetPointerToScriptVariable(uint8 arg) {
    ctlVarArg = arg;
    return &varSlot;
}
int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {
    return ctlPeek;
}
void CRunningScript::LocateCharObjectCommand(int32 id) {
    Log("LocateCharObject");
    ctlIArgs[0] = id;
}
void CRunningScript::RemoveScriptFromList(CRunningScript**) {
    Log("RemoveFromList");
}
void CRunningScript::AddScriptToList(CRunningScript**) {
    Log("AddToList");
}
void CRunningScript::ShutdownThisScript() { Log("Shutdown"); }

static int32 FBits(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static float BitsF(int32 i) {
    float f;
    std::memcpy(&f, &i, 4);
    return f;
}
template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static void Reset() {
    log_.clear();
    ctlParams.clear();
    ctlParamCursor = 0;
    ctlLabels.clear();
    ctlLabelCursor = 0;
    stored.clear();
    compareResult = -99;
    ctlBool = false;
    ctlInt = 0;
    ctlFloat = 0.0f;
    ctlVec = CVector(0, 0, 0);
    ctlPtr = nullptr;
    ctlFile = 7;
    ctlReadBytes = 7560;
    ctlMenuValid = false;
    std::memset(ctlArgs, 0, sizeof(ctlArgs));
    std::memset(ctlIArgs, 0, sizeof(ctlIArgs));
    std::memset(g_scriptParams, 0, sizeof(g_scriptParams));
}

alignas(16) static uint8 pedObjects[4 * 0x9C8];
alignas(16) static uint8 vehicleObjects[4 * 0xC68];
alignas(16) static uint8 objectObjects[4 * 0x220];
static uint8 pedFlags[4], vehicleFlags[4], objectFlags[4];
static uint8* Ped(int32 i) { return pedObjects + i * 0x9C8; }
static uint8* Veh(int32 i) { return vehicleObjects + i * 0xC68; }
static uint8* Obj(int32 i) { return objectObjects + i * 0x220; }
static int32 Handle(int32 i, int32 gen) { return (i << 8) | gen; }

extern "C" int wave_br_script6free_anchor;
int main() {
    if (wave_br_script6free_anchor != 1) return 99;
    pedPool = {pedObjects, pedFlags};
    vehiclePool = {vehicleObjects, vehicleFlags};
    objectPool = {objectObjects, objectFlags};
    for (int i = 0; i < 4; i++)
        pedFlags[i] = vehicleFlags[i] = objectFlags[i] =
            static_cast<uint8>(0x10 + i);
    CRunningScript script{};
    auto run1000 = [&](int32 id) {
        return script.ProcessCommands1000To1099(id);
    };
    auto run1100 = [&](int32 id) {
        return script.ProcessCommands1100To1199(id);
    };

    // Dispatch contract.
    Reset();
    CHECK(run1000(999) == -1);
    CHECK(run1000(1100) == -1);
    CHECK(run1000(1001) == -1);
    CHECK(run1000(1000) == 0);
    CHECK(run1000(1088) == 0);
    CHECK(log_.empty());
    CHECK(run1100(1100) == -1);
    CHECK(run1100(1200) == -1);
    CHECK(run1100(1102) == -1);
    CHECK(run1100(1101) == 0);
    CHECK(run1100(1185) == 0);
    CHECK(log_.empty());

    // LoadMissionScript: plain, exclusive remap, early return,
    // mission-pack skip.
    Reset();
    g_numExclusive = 0;
    g_missionPack = 0;
    g_multiScriptArray[3] = 1234;
    LoadMissionScript(3);
    CHECK(LogHas("Suspend") && LogHas("Resume"));
    CHECK(LogHas("OpenFile:data\\script\\mainV1.scm:rb"));
    CHECK(ctlIArgs[0] == 1234 && ctlIArgs[1] == 0x1D88);
    CHECK(startedScript.IsThisAMissionScript == 1);
    CHECK(startedScript.ThisMustBeTheOnlyMissionRunning == 1);
    CHECK(startedScript.BaseAddressOfThisScript ==
          g_scriptSpace + 0x41EB0);
    CHECK(g_alreadyRunning == 1);
    Reset();
    g_numExclusive = 1;
    g_multiScriptArray[0xFFFF - 2] = 55;
    LoadMissionScript(2);
    CHECK(ctlIArgs[0] == 55);
    Reset();
    LoadMissionScript(-4);
    CHECK(log_.empty());
    Reset();
    g_numExclusive = 0;
    g_missionPack = 1;
    LoadMissionScript(0);
    CHECK(!LogHas("OpenFile"));
    CHECK(LogHas("Suspend") && LogHas("Resume"));
    g_missionPack = 0;

    // 1003/1005/1006/1007/1008
    Reset();
    CHECK(run1000(1003) == 0 && LogHas("ClearSmall"));
    Reset();
    ctlParams = {Handle(1, 0), 1};
    At<uint8>(Veh(1), 0xA84) = 0xF7;
    run1000(1005);
    CHECK(At<uint8>(Veh(1), 0xA84) == 0xFF);
    Reset();
    ctlParams = {Handle(1, 0), 0};
    run1000(1005);
    CHECK(At<uint8>(Veh(1), 0xA84) == 0xF7);
    Reset();
    ctlParams = {0};
    ctlBool = true;
    At<void*>(g_players, 0) = Ped(0);
    run1000(1006);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {0};
    std::memset(ctlPadBuf, 0, sizeof(ctlPadBuf));
    run1000(1007);
    CHECK(At<uint16>(ctlPadBuf, 0x110) == 0x80);
    CHECK(ctlArgs[0] == 10000.0f && g_cutsceneProcessing == 1);
    Reset();
    ctlParams = {5};
    run1000(1008);
    CHECK(g_useTextCommands == 2);
    Reset();
    ctlParams = {0};
    run1000(1008);
    CHECK(g_useTextCommands == 1);

    // 1011/1012/1013
    Reset();
    ctlParams = {Handle(2, 0)};
    At<uint8>(Veh(2), 0x574) = 9;
    At<uint8>(Veh(2), 0x575) = 8;
    run1000(1011);
    CHECK(stored.size() == 2 && stored[0] == 9 && stored[1] == 8);
    Reset();
    ctlParams = {0};
    ctlVec = CVector(1, 2, 3);
    run1000(1012);
    CHECK(LogHas("CarsDamaged0") && LogHas("ExtinguishArea"));
    CHECK(ctlIArgs[0] == -1 && ctlArgs[0] == 4000.0f);
    Reset();
    ctlParams = {1};
    run1000(1012);
    CHECK(LogHas("CarsDamaged1"));
    Reset();
    ctlParams = {Handle(1, 0x11), 0};
    At<uint64>(Veh(1), 0x568) = ~0ULL;
    run1000(1013);
    CHECK(LogHas("ExtinguishCar"));
    CHECK((At<uint64>(Veh(1), 0x568) & 0x200000) == 0);
    Reset();
    ctlParams = {Handle(1, 0x11), 1};
    At<uint64>(Veh(1), 0x568) = 0;
    run1000(1013);
    CHECK(At<uint64>(Veh(1), 0x568) == 0x200000);

    // 1021/1022/1024
    Reset();
    ctlParams = {2, 77};
    run1000(1021);
    CHECK(ctlIArgs[1] == 2 && ctlIArgs[0] == 77);
    Reset();
    ctlParams = {Handle(1, 0), 0x12345};
    At<uint64>(Ped(1), 0x584) = 0;
    run1000(1022);
    CHECK(At<uint16>(Ped(1), 0x932) == 0x2345);
    CHECK(At<uint64>(Ped(1), 0x584) == 0x2000000000000ULL);
    Reset();
    alignas(16) static uint8 matBuf[256];
    std::memset(matBuf, 0, sizeof(matBuf));
    At<void*>(Obj(1), 0x18) = matBuf;
    At<CVector>(matBuf, 0x30) = CVector(10, 20, 30);
    ctlVec = CVector(1, 1, 1);
    ctlParams = {Handle(1, 0x11), FBits(1), FBits(2), FBits(3)};
    run1000(1024);
    CHECK(stored.size() == 3);
    CHECK_F(BitsF(stored[0]), 12.0f);
    CHECK_F(BitsF(stored[1]), 23.0f);
    CHECK_F(BitsF(stored[2]), 34.0f);

    // 1036/1037/1044/1048
    Reset();
    ctlBool = true;
    run1000(1036);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {3};
    run1000(1037);
    CHECK(ctlIArgs[0] == 2);
    Reset();
    ctlParams = {1, 9};
    run1000(1044);
    CHECK(At<uint8>(g_players + 0x1D8, 0x18E) == 1);
    Reset();
    ctlParams = {Handle(0, 0), 1};
    At<uint64>(Obj(0), 0x28) = 0;
    run1000(1048);
    CHECK(At<uint64>(Obj(0), 0x28) == 0x4000);

    // 1047 opcode mission load, plain + pack retry success.
    Reset();
    g_numExclusive = 0;
    g_missionPack = 0;
    g_multiScriptArray[1] = 42;
    g_missionReplay = 9;
    ctlParams = {1};
    run1000(1047);
    CHECK(LogHas("OpenFile:data\\script\\mainV1.scm:rb"));
    CHECK(g_missionReplay == 0);
    Reset();
    g_missionPack = 2;
    ctlMenuValid = true;
    ctlParams = {1};
    run1000(1047);
    CHECK(LogHas("CheckPack") && LogHas("SetDirMyDocuments"));
    CHECK(LogHas("OpenFile:MPACK//MPACK2//SCR.SCM:rb"));
    CHECK(g_missionReplay == 0);
    g_missionPack = 0;
    Reset();
    g_numExclusive = 1;
    ctlParams = {-4};
    run1000(1047);
    CHECK(!LogHas("Suspend"));
    g_numExclusive = 0;

    // 1050/1053/1054/1059/1060/1061
    Reset();
    std::memset(Ped(1), 0, 0x9C8);
    At<int32>(Ped(1), 0x730) = 7;
    At<int32>(Ped(1), 0x73C) = 70;
    At<int32>(Ped(1), 0x8B0) = 7;
    At<int32>(Ped(1), 0x8BC) = 99;
    ctlParams = {Handle(1, 0x11), 7};
    run1000(1050);
    CHECK(stored.size() == 1 && stored[0] == 99);
    Reset();
    ctlParams = {FBits(0.5f)};
    run1000(1053);
    CHECK_F(ctlArgs[0], 0.5f);
    Reset();
    ctlParams = {-1};
    run1000(1054);
    CHECK(!LogHas("RetuneRadio"));
    Reset();
    ctlParams = {11};
    run1000(1054);
    CHECK(ctlIArgs[0] == 13 && g_scriptParams[0] == 12);
    Reset();
    ctlParams = {Handle(1, 0x11), 5};
    At<int32>(Veh(1), 0x734) = 0;
    run1000(1059);
    CHECK(At<int32>(Veh(1), 0xABC) == 5);
    Reset();
    ctlParams = {Handle(1, 0x11), 6};
    At<int32>(Veh(1), 0x734) = 3;
    run1000(1059);
    CHECK(At<int32>(Veh(1), 0x984) == 6);
    Reset();
    ctlBool = false;
    run1000(1060);
    CHECK(compareResult == 0);
    Reset();
    ctlParams = {FBits(3.0f)};
    run1000(1061);
    CHECK_F(BitsF(stored[0]), 10.0f);

    // 1064/1067/1068/1069/1070
    Reset();
    ctlParams = {Handle(1, 0), 1};
    std::memset(Veh(1) + 0x50B, 0, 2);
    run1000(1064);
    uint16 unaligned;
    std::memcpy(&unaligned, Veh(1) + 0x50B, 2);
    CHECK(unaligned == 4);
    Reset();
    ctlParams = {FBits(5), FBits(1), FBits(9),
                 FBits(2), FBits(7), FBits(3)};
    run1000(1067);
    CHECK(ctlArgs[0] == 2 && ctlArgs[1] == 1 && ctlArgs[2] == 3);
    CHECK(ctlArgs[3] == 5 && ctlArgs[4] == 7 && ctlArgs[5] == 9);
    Reset();
    ctlParams = {30};
    run1000(1068);
    CHECK(ctlIArgs[0] == 0x94 && ctlArgs[0] == 30.0f);
    Reset();
    ctlParams = {30};
    run1000(1069);
    CHECK(stored[0] == 99); // 30/0.3f truncates
    Reset();
    ctlParams = {4, 5};
    run1000(1070);
    CHECK(ctlIArgs[0] == 4 && ctlIArgs[1] == 5);

    // 1072/1073/1074/1075
    Reset();
    alignas(16) static uint8 intelBuf[1024];
    std::memset(intelBuf, 0, sizeof(intelBuf));
    At<void*>(Ped(1), 0x538) = intelBuf;
    ctlParams = {Handle(1, 0x11), Handle(2, 0x12), 3};
    run1000(1072);
    CHECK(LogHas("ComputeDoor") && LogHas("Flush"));
    CHECK(LogHas("TaskCtor") && LogHas("TaskProcess"));
    CHECK(ctlIArgs[0] == 13 && ctlIArgs[1] == 1);
    Reset();
    ctlParams = {Handle(1, 0x11), Handle(2, 0x12), -1};
    run1000(1072);
    CHECK(!LogHas("ComputeDoor") && ctlIArgs[0] == 0);
    Reset();
    At<uint8>(Veh(1), 0x5EC) = 2;
    At<void*>(Veh(1), 0x5A8) = nullptr;
    At<void*>(Veh(1), 0x5B0) = Ped(2);
    ctlParams = {Handle(1, 0), 0};
    run1000(1073);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {Handle(1, 0), 2};
    run1000(1073);
    CHECK(compareResult == 0);
    Reset();
    ctlParams = {Handle(1, 0), 1};
    run1000(1074);
    CHECK(stored[0] == Handle(2, 0x12));
    Reset();
    ctlParams = {Handle(1, 0), 1};
    At<uint64>(Ped(1), 0x584) = 0;
    run1000(1075);
    CHECK(At<uint64>(Ped(1), 0x584) == 0x40000000000ULL);

    // 1076-1078/1084/1089/1093/1094
    Reset();
    run1000(1076);
    run1000(1077);
    CHECK(LogHas("CreditsStart") && LogHas("CreditsStop"));
    g_creditsGoing = 0;
    run1000(1078);
    CHECK(compareResult == 1);
    g_creditsGoing = 2;
    run1000(1078);
    CHECK(compareResult == 3); // eor quirk
    Reset();
    ctlParams = {1};
    run1000(1084);
    CHECK(At<uint8>(g_theCamera, 0x2B) == 0);
    Reset();
    ctlParams = {0};
    run1000(1084);
    CHECK(At<uint8>(g_theCamera, 0x2B) == 1);
    Reset();
    At<int16>(Veh(3), 0x32) = -7;
    ctlParams = {Handle(3, 0)};
    run1000(1089);
    CHECK(stored[0] == -7);
    Reset();
    std::memset(g_cheats, 0, sizeof(g_cheats));
    run1000(1093);
    CHECK(compareResult == 0);
    g_cheats[0x29] = 1;
    run1000(1093);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {Handle(1, 0), 0};
    At<uint64>(Ped(1), 0x584) = 0;
    run1000(1094);
    CHECK(At<uint64>(Ped(1), 0x584) == 0x100000000000ULL);
    Reset();
    ctlParams = {Handle(1, 0), 1};
    run1000(1094);
    CHECK(At<uint64>(Ped(1), 0x584) == 0);

    // 1096/1097/1099 task checks via fake vtable.
    static void* vtable[16];
    static int32 taskType;
    vtable[5] = reinterpret_cast<void*>(
        +[](void*) -> int32 { return taskType; });
    At<void*>(ctlTaskBuf, 0) = vtable;
    Reset();
    At<uint8>(Ped(1), 0x585) = 1;
    At<void*>(Ped(1), 0x708) = Veh(2);
    At<void*>(Ped(1), 0x538) = intelBuf;
    ctlPtr = ctlTaskBuf;
    taskType = 0x2C5;
    ctlParams = {Handle(1, 0x11), Handle(2, 0x12)};
    run1000(1096);
    CHECK(compareResult == 1);
    Reset();
    ctlPtr = ctlTaskBuf;
    taskType = 0x3FE;
    ctlParams = {Handle(1, 0)};
    run1000(1097);
    CHECK(compareResult == 1);
    Reset();
    ctlPtr = ctlTaskBuf;
    taskType = 1;
    ctlParams = {Handle(1, 0)};
    run1000(1097);
    CHECK(compareResult == 0);
    Reset();
    At<uint8>(Ped(1), 0x585) = 0;
    ctlInt = 0x2BD;
    ctlParams = {Handle(1, 0)};
    run1000(1099);
    CHECK(compareResult == 0);
    Reset();
    ctlInt = -1;
    ctlParams = {Handle(1, 0)};
    run1000(1099);
    CHECK(compareResult == 1);

    // ---- 1100 range ----
    // 1107 rotate object with matrix / without.
    Reset();
    std::memset(matBuf, 0, sizeof(matBuf));
    At<CVector>(matBuf, 0x30) = CVector(1, 2, 3);
    At<void*>(Obj(1), 0x18) = matBuf;
    At<void*>(Obj(1), 0x20) = nullptr;
    ctlParams = {Handle(1, 0x11), FBits(180), FBits(90),
                 FBits(0)};
    run1100(1107);
    CHECK(LogHas("WorldRemove") && LogHas("WorldAdd"));
    CHECK_F(ctlArgs[0], 3.1415927f);
    CHECK_F(ctlArgs[1], 1.57079635f);
    CHECK_F(At<CVector>(matBuf, 0x30).x, 1.0f);
    Reset();
    At<void*>(Obj(1), 0x18) = nullptr;
    ctlParams = {Handle(1, 0x11), FBits(0), FBits(0),
                 FBits(180)};
    run1100(1107);
    CHECK_F(At<float>(Obj(1), 0x14), 3.1415927f);
    // 1108/1123 camera fields
    Reset();
    At<int32>(g_theCamera, 0x73C) = 11;
    At<int32>(g_theCamera, 0x740) = 22;
    At<int32>(g_theCamera, 0x744) = 33;
    run1100(1108);
    CHECK(stored.size() == 3 && stored[2] == 33);
    Reset();
    At<float>(g_theCamera, 0x73C) = 1;
    At<float>(g_theCamera, 0x730) = 2;
    At<float>(g_theCamera, 0x740) = 4;
    At<float>(g_theCamera, 0x734) = 8;
    At<float>(g_theCamera, 0x744) = 16;
    At<float>(g_theCamera, 0x738) = 32;
    run1100(1123);
    CHECK_F(BitsF(stored[0]), 3.0f);
    CHECK_F(BitsF(stored[2]), 48.0f);

    // 1111/1112 targeting
    Reset();
    At<void*>(g_players, 0) = Ped(0);
    At<void*>(Ped(0), 0x8E0) = Ped(1);
    At<uint8>(Ped(1), 0x5A) = 3;
    ctlInt = 1; // not HID type 2
    ctlParams = {0, Handle(1, 0x11)};
    run1100(1111);
    CHECK(compareResult == 1);
    Reset();
    ctlInt = 2;
    ctlBool = true;
    At<void*>(Ped(0), 0x988) = nullptr;
    ctlParams = {0, -1}; // ped nullptr, aimed nullptr: quirk
    run1100(1111);
    CHECK(compareResult == 1);
    Reset();
    At<void*>(Ped(0), 0x8E0) = Obj(1);
    At<uint8>(Obj(1), 0x5A) = 4;
    ctlParams = {0, Handle(1, 0x11)};
    run1100(1112);
    CHECK(compareResult == 1);

    // 1113 shutdown by name (lowercased label)
    Reset();
    static CRunningScript scriptA, scriptB;
    std::memset(&scriptA, 0, sizeof(scriptA));
    std::memset(&scriptB, 0, sizeof(scriptB));
    std::strcpy(scriptA.ScriptName, "mission");
    std::strcpy(scriptB.ScriptName, "other");
    scriptA.pNext = &scriptB;
    g_pActiveScripts = &scriptA;
    ctlLabels = {"MISSION"};
    run1100(1113);
    CHECK(LogHas("RemoveFromList") && LogHas("Shutdown"));
    Reset();
    ctlLabels = {"nomatch"};
    run1100(1113);
    CHECK(!LogHas("Shutdown"));

    // 1114/1115 intro text, 1116, 1120
    Reset();
    g_numIntroLines = 0;
    At<int32>(g_rsGlobal, 8) = 1280;
    At<int32>(g_rsGlobal, 0xC) = 896;
    ctlLabels = {"KEY"};
    ctlParams = {FBits(320), FBits(224), 77};
    run1100(1114);
    CHECK(g_numIntroLines == 1);
    CHECK_F(At<float>(g_introLines, 0x2C), 320.0f);
    CHECK_F(At<float>(g_introLines, 0x30), 336.0f);
    CHECK(std::strncmp(g_introLines + 0x34, "KEY", 3) == 0);
    CHECK(At<int32>(g_introLines, 0x3C) == 77);
    CHECK(At<int32>(g_introLines, 0x40) == -1);
    Reset();
    ctlLabels = {"KEY2"};
    ctlParams = {FBits(0), FBits(0), 1, 2};
    run1100(1115);
    CHECK(g_numIntroLines == 2);
    CHECK(At<int32>(g_introLines + 0x44, 0x40) == 2);
    Reset();
    g_numIntroLines = 0x60;
    run1100(1114);
    CHECK(log_.empty());
    g_numIntroLines = 0;
    run1100(1116);
    CHECK(g_failMission == 2);
    Reset();
    ctlParams = {FBits(30), 500};
    run1100(1120);
    CHECK_F(ctlArgs[1], 70.0f);
    CHECK(ctlIArgs[0] == 500);

    // 1124/1125/1126/1127/1128
    Reset();
    ctlParams = {Handle(1, 0x11), Handle(2, 0x12), FBits(1),
                 FBits(2), FBits(3), 9, FBits(180), 4};
    run1100(1124);
    CHECK(LogHas("Attach") && ctlIArgs[0] == 9 &&
          ctlIArgs[1] == 4);
    CHECK_F(ctlArgs[3], 3.1415927f);
    Reset();
    At<void*>(Ped(1), 0x150) = Veh(1);
    ctlParams = {Handle(1, 0x11)};
    run1100(1125);
    CHECK(LogHas("Dettach"));
    Reset();
    ctlParams = {Handle(1, 0), 1};
    std::memset(Veh(1) + 0x50B, 0, 2);
    run1100(1126);
    std::memcpy(&unaligned, Veh(1) + 0x50B, 2);
    CHECK(unaligned == 8);
    Reset();
    ctlParams = {Handle(1, 0x11)};
    At<uint8>(Ped(1), 0x93C) = 0;
    run1100(1127);
    CHECK(At<uint8>(Ped(1), 0x93C) == 0xFF);
    Reset();
    ctlParams = {-5};
    run1100(1127); // invalid: early return, no crash
    Reset();
    ctlParams = {Handle(1, 0x11)};
    At<uint8>(Veh(1), 0x694) = 0;
    run1100(1128);
    CHECK(At<uint8>(Veh(1), 0x694) == 0xFF);

    // 1132/1133/1134/1136/1137
    Reset();
    At<void*>(Veh(1), 0x5A0) = Ped(3);
    ctlParams = {Handle(1, 0)};
    run1100(1132);
    CHECK(stored[0] == Handle(3, 0x13));
    Reset();
    At<void*>(Veh(1), 0x5A0) = nullptr;
    ctlParams = {Handle(1, 0)};
    run1100(1132);
    CHECK(stored[0] == -1);
    Reset();
    alignas(16) static uint8 groupBuf[256];
    ctlPtr = groupBuf;
    ctlBool = true;
    ctlInt = 0x105;
    ctlParams = {Handle(1, 0x11)};
    run1100(1133);
    CHECK(stored[0] == 5);
    Reset();
    ctlParams = {999, FBits(1), FBits(2), FBits(-200),
                 FBits(180), 411};
    ctlFloat = 12.0f;
    run1100(1134);
    CHECK(LogHas("GroundZ") && LogHas("RemoteCar"));
    CHECK_F(ctlArgs[2], 12.0f);
    CHECK(ctlIArgs[0] == 411);
    Reset();
    At<int8>(Ped(1), 0x8DC) = 1;
    At<int32>(Ped(1), 0x750) = 1234;
    ctlParams = {Handle(1, 0)};
    run1100(1136);
    CHECK(stored[0] == 1234);
    Reset();
    run1100(1140);
    CHECK(LogHas("LocateCharObject") && ctlIArgs[0] == 1140);

    // 1143/1146/1152/1156/1157/1160/1161
    Reset();
    g_timerMs = 1000;
    ctlParams = {Handle(1, 0), 300, 50};
    run1100(1143);
    CHECK(At<uint8>(Veh(1), 0x4EB) == 44);
    CHECK(At<int32>(Veh(1), 0x4EC) == 1050);
    Reset();
    At<uint8>(Ped(1), 0x585) = 1;
    At<void*>(Ped(1), 0x708) = Veh(1);
    ctlInt = 2;
    ctlParams = {Handle(1, 0)};
    run1100(1146);
    CHECK(compareResult == 1);
    Reset();
    std::memset(intelBuf, 0, sizeof(intelBuf));
    At<void*>(Ped(1), 0x538) = intelBuf;
    At<void*>(intelBuf, 0x228) = Ped(2);
    ctlBool = true; // IsAlive + CanTarget both read ctlBool:
    ctlParams = {Handle(1, 0x11), 0};
    run1100(1152);
    CHECK(compareResult == 0); // alive -> skipped
    Reset();
    At<void*>(g_players, 0xE0) = Veh(2);
    ctlParams = {0};
    run1100(1156);
    CHECK(stored[0] == Handle(2, 0x12));
    Reset();
    run1100(1157);
    CHECK(compareResult == 1);
    Reset();
    g_modelInfoPtrs[5] = Ped(0);
    ctlParams = {5};
    run1100(1160);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {Handle(1, 0x11), 0};
    run1100(1161);
    CHECK(LogHas("EnableSpeech"));
    Reset();
    ctlParams = {Handle(1, 0x11), 1};
    run1100(1161);
    CHECK(LogHas("DisableSpeech"));

    // 1162/1163/1164/1167/1169
    Reset();
    ctlParams = {0};
    run1100(1162);
    CHECK(g_disableRemote == 1);
    Reset();
    ctlParams = {Handle(1, 0), 0x12345};
    run1100(1163);
    CHECK(At<uint16>(Veh(1), 0x59E) == 0x2345);
    Reset();
    std::memset(g_pickUps, 0, sizeof(g_pickUps));
    char* entry = g_pickUps + 0x14;
    At<int16>(entry, 0) = 80;  // 10.0
    At<int16>(entry, 2) = 160; // 20.0
    At<int16>(entry, 4) = 240; // 30.0
    At<uint8>(entry, 0xC) = 1;
    ctlParams = {FBits(10.2f), FBits(20), FBits(30)};
    run1100(1164);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {FBits(11), FBits(20), FBits(30)};
    run1100(1164);
    CHECK(compareResult == 0);
    Reset();
    ctlParams = {Handle(1, 0x11)};
    run1100(1167);
    CHECK(LogHas("ClearWeapons"));
    Reset();
    std::memset(Ped(1) + 0x730, 0, 0x200);
    At<int32>(Ped(1), 0x8B0) = 38;
    ctlParams = {Handle(1, 0x11), 38};
    run1100(1169);
    CHECK(compareResult == 1);

    // 1172/1173/1174
    Reset();
    ctlParams = {0};
    run1100(1172);
    CHECK(stored.size() == 4 && stored[0] == 1 &&
          stored[1] == -2 && stored[2] == 3 && stored[3] == 4);
    Reset();
    At<void*>(Veh(1), 0x5F8) = nullptr;
    At<int32>(Veh(1), 0x734) = 0;
    ctlEngine = 0xE1;
    At<float>(Veh(1), 0x634) = 1000.0f;
    ctlParams = {Handle(1, 0)};
    run1100(1173);
    CHECK(compareResult == 1);
    Reset();
    ctlEngine = 0;
    At<float>(Veh(1), 0x634) = 249.0f;
    ctlParams = {Handle(1, 0)};
    run1100(1173);
    CHECK(compareResult == 1);
    Reset();
    At<int32>(Veh(1), 0x734) = 9;
    At<uint8>(Veh(1), 0x84C) = 0;
    At<uint8>(Veh(1), 0x84D) = 1;
    ctlParams = {Handle(1, 0x11), 4};
    run1100(1174);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {Handle(1, 0x11), 3};
    run1100(1174);
    CHECK(compareResult == 1); // remapped to index 1
    CHECK(g_scriptParams[1] == 1);
    Reset();
    At<int32>(Veh(1), 0x734) = 1;
    std::memset(ctlWheel, 0, sizeof(ctlWheel));
    ctlWheel[2] = 1;
    ctlParams = {Handle(1, 0x11), 4};
    run1100(1174);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {Handle(1, 0x11), 1};
    run1100(1174);
    CHECK(compareResult == 0);

    // 1186/1187/1188/1189/1190
    Reset();
    ctlParams = {Handle(1, 0x11), FBits(1), FBits(2), FBits(3),
                 FBits(4), FBits(5)};
    run1100(1186);
    CHECK(LogHas("TellHeli") && ctlArgs[4] == 5.0f);
    Reset();
    varSlot = 42;
    ctlParams = {42};
    run1100(1187);
    CHECK(ctlVarArg == 2 && compareResult == 1);
    Reset();
    ctlParams = {41};
    run1100(1188);
    CHECK(ctlVarArg == 1 && compareResult == 0);
    Reset();
    ctlParams = {Handle(1, 0x11)};
    run1100(1189);
    CHECK(stored.size() == 3);
    CHECK_F(BitsF(stored[1]), 2.0f);
    Reset();
    g_miRevenue = 123;
    ctlPeek = 9;
    ctlFloat = 10.0f;
    ctlParams = {FBits(1), FBits(2), FBits(-200), 7, 8};
    run1100(1190);
    CHECK(LogHas("ActualPickup") && ctlIArgs[2] == 9);
    CHECK_F(ctlArgs[2], 10.5f);
    CHECK(ctlIArgs[0] == 123 && ctlIArgs[1] == 0x10);
    CHECK(stored[0] == 4242);

    // 1191/1193/1195/1197/1198/1199
    Reset();
    At<uint8>(Ped(1), 0x585) = 1;
    At<void*>(Ped(1), 0x708) = Veh(1);
    ctlInt = 4;
    ctlParams = {Handle(1, 0)};
    run1100(1191);
    CHECK(compareResult == 1);
    Reset();
    ctlInt = 3;
    ctlParams = {Handle(1, 0)};
    run1100(1193);
    CHECK(compareResult == 1);
    Reset();
    ctlInt = 5;
    ctlParams = {Handle(1, 0)};
    run1100(1195);
    CHECK(compareResult == 1);
    Reset();
    At<uint32>(Ped(1), 0x64) = 0x100;
    ctlParams = {Handle(1, 0x11)};
    run1100(1197);
    CHECK(compareResult == 1);
    Reset();
    ctlParams = {-1};
    run1100(1197);
    CHECK(compareResult == 0);
    Reset();
    ctlParams = {55};
    run1100(1198);
    CHECK(ctlVarArg == 2 && varSlot == 55);
    Reset();
    ctlParams = {66};
    run1100(1199);
    CHECK(ctlVarArg == 1 && varSlot == 66);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures != 0;
}
