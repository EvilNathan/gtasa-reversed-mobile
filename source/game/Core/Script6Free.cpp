// Script6Free — see Script6Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script6.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector). Other
// external classes are minimal declarations with exact
// signatures (mangling TERAMATI from PLT relocations); entity
// fields are reached by raw offset, noted where the meaning
// is known and left as offsets where it is not (BELUM
// TERBUKTI). Data globals use asm-labelled aliases with the
// original mangled names (GOT relocations TERAMATI).
#include "Script6Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

class CEntity;
class CObject;
class CPed;
class CVehicle;
class CMatrix;
class CPad;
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
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void SetNearClipScript(float clip);
    void SetParametersForScriptInterpolation(float a, float b,
                                             uint32 time);
};
VALIDATE_SIZE(CCamera, 0xDB0);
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

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern char ext_theCamera[] asm("TheCamera");
extern char ext_audioEngine[] asm("AudioEngine");
extern char ext_rsGlobal[] asm("RsGlobal"); // width +8, height +0xC
extern char ext_theText[] asm("TheText");
extern char ext_frontEndMenuManager[] asm("FrontEndMenuManager");
extern char ext_gString[] asm("gString");
extern int32 ext_missionReplaySetting asm("missionReplaySetting");
extern uint16 ext_miPickupRevenue asm("MI_PICKUP_REVENUE");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 ext_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern uint8 ext_useTextCommands
    asm("_ZN11CTheScripts15UseTextCommandsE");
extern int16 ext_numExclusiveMissionScripts
    asm("_ZN11CTheScripts31NumberOfExclusiveMissionScriptsE");
extern int32 ext_multiScriptArray[]
    asm("_ZN11CTheScripts16MultiScriptArrayE");
extern uint8 ext_bMissionPackGame asm("_ZN5CGame16bMissionPackGameE");
extern uint8 ext_scriptSpace[] asm("_ZN11CTheScripts11ScriptSpaceE");
extern uint8 ext_bAlreadyRunningAMissionScript
    asm("_ZN11CTheScripts29bAlreadyRunningAMissionScriptE");
extern uint8 ext_failCurrentMission
    asm("_ZN11CTheScripts18FailCurrentMissionE");
extern CRunningScript* ext_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
extern CRunningScript* ext_pIdleScripts
    asm("_ZN11CTheScripts12pIdleScriptsE");
extern uint16 ext_numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char ext_introTextLines[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // stride 0x44
extern uint8 ext_bCreditsGoing asm("_ZN8CCredits13bCreditsGoingE");
extern uint8 ext_cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern uint32 ext_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 ext_bDisableRemoteDetonation
    asm("_ZN8CVehicle24bDisableRemoteDetonationE");
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_aPickUps[] asm("_ZN8CPickups8aPickUpsE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}
void SetF(int32 i, float f) { std::memcpy(&ScriptParams[i], &f, 4); }

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& Field(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Checked pool lookup exactly as inlined in the original:
// negative handle or generation mismatch -> nullptr (no bounds
// check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original: index only.
template <typename T>
T* PoolAt(PoolView* pool, int32 handle, int32 stride) {
    uint32 index = static_cast<uint32>(handle) >> 8;
    return reinterpret_cast<T*>(pool->objects +
                                static_cast<std::size_t>(index) *
                                    stride);
}
CPed* GetPed(int32 handle) {
    return PoolGet<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* GetVehicle(int32 handle) {
    return PoolGet<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* GetObject(int32 handle) {
    return PoolGet<CObject>(ext_objectPool, handle, 0x220);
}
CPed* PedAt(int32 handle) {
    return PoolAt<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* VehicleAt(int32 handle) {
    return PoolAt<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* ObjectAt(int32 handle) {
    return PoolAt<CObject>(ext_objectPool, handle, 0x220);
}
// Handle for a pool element pointer (pool.h:386): index from
// the byte distance / stride (magic-number division in the
// original, plain division here — same result for in-pool
// pointers, BELUM TERBUKTI for wild ones), generation byte in
// the low 8 bits.
int32 PoolHandle(PoolView* pool, const void* element,
                 int32 stride) {
    std::ptrdiff_t index =
        (static_cast<const uint8*>(element) - pool->objects) /
        stride;
    return pool->flags[index] |
           (static_cast<int32>(index) << 8);
}
// CWorld::Players[index] (stride 0x1D8).
char* PlayerInfo(int32 index) {
    return ext_players + static_cast<std::size_t>(index) * 0x1D8;
}
// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08).
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}
// Bit set/clear in a 64-bit flag word at base+off, as the
// original's and/orr/csel sequences.
void SetBit64(void* base, std::size_t off, uint64 bit, bool on) {
    uint64& word = Field<uint64>(base, off);
    word = on ? (word | bit) : (word & ~bit);
}
// Shared tail of 1096/1097: compare flag from the ped's
// simplest active task type (vtable +0x28, called twice).
void CompareSimplestTask(CRunningScript* script, CPed* ped) {
    void* intel = Field<void*>(ped, 0x538);
    CTask* task = reinterpret_cast<CTaskManager*>(
                      static_cast<uint8*>(intel) + 8)
                      ->GetSimplestActiveTask();
    if (!task) {
        script->UpdateCompareFlag(0);
        return;
    }
    using Fn = int32 (*)(void*);
    auto typeOf = [](CTask* t) {
        void* vtable = Field<void*>(t, 0);
        return reinterpret_cast<Fn>(Field<void*>(vtable, 0x28))(t);
    };
    if (typeOf(task) == 0x2C5 || typeOf(task) == 0x3FE)
        script->UpdateCompareFlag(1);
    else
        script->UpdateCompareFlag(0);
}
// 1114/1115 shared body; `second` selects the trailing
// CollectParameters count and the +0x40 field (1: -1, 2: P(1)).
void IntroTextLine(CRunningScript* script, int32 second) {
    if (ext_numIntroTextLines > 0x5F)
        return;
    script->CollectParameters(2);
    char label[16];
    script->ReadTextLabelFromScript(label, 8);
    // Return value discarded in the original (quirk, TERAMATI).
    reinterpret_cast<CText*>(ext_theText)->Get(label);
    float x = F(0);
    float y = F(1);
    float sizeX = 1.0f;
    float sizeY = 1.0f;
    CorrectAspect(x, y, sizeX, sizeY);
    char* line = ext_introTextLines +
                 static_cast<std::size_t>(ext_numIntroTextLines) *
                     0x44;
    Field<float>(line, 0x2C) =
        x / (static_cast<float>(Field<int32>(ext_rsGlobal, 8)) /
             640.0f);
    Field<float>(line, 0x30) =
        y / (static_cast<float>(Field<int32>(ext_rsGlobal, 0xC)) /
             448.0f);
    script->CollectParameters(static_cast<int16>(second));
    line = ext_introTextLines +
           static_cast<std::size_t>(ext_numIntroTextLines) * 0x44;
    std::strncpy(line + 0x34, label, 8);
    Field<int32>(line, 0x3C) = P(0);
    Field<int32>(line, 0x40) = second == 1 ? -1 : P(1);
    ext_numIntroTextLines++;
}
// 1146/1191/1193/1195: ped in a vehicle whose appearance
// equals `appearance`. 1146 additionally null-checks the
// vehicle; the others call on it unchecked (quirk kept).
void CompareVehicleAppearance(CRunningScript* script,
                              int32 appearance,
                              bool nullCheck) {
    script->CollectParameters(1);
    CPed* ped = PedAt(P(0));
    if (!(Field<uint8>(ped, 0x585) & 1)) {
        script->UpdateCompareFlag(0);
        return;
    }
    CVehicle* vehicle = Field<CVehicle*>(ped, 0x708);
    if (nullCheck && !vehicle) {
        script->UpdateCompareFlag(0);
        return;
    }
    script->UpdateCompareFlag(
        vehicle->GetVehicleAppearance() == appearance);
}

} // namespace

// 0x41A5BC, script6.cpp:95. See header for quirks. String
// literals TERAMATI from .rodata: "\" (0x7371F0), ""
// (0x756FFD), "data\script\mainV1.scm" (0x74330C), "rb"
// (0x73E378).
void LoadMissionScript(int32 index) {
    if (ext_numExclusiveMissionScripts >= 1) {
        if (index < -3)
            return;
        index = 0xFFFF - index;
    }
    CTimer::Suspend();
    const int32 offset = ext_multiScriptArray[index];
    CFileMgr::ChangeDir("\\");
    CFileMgr::SetDir("");
    if (!ext_bMissionPackGame) {
        const unsigned long long file =
            CFileMgr::OpenFile("data\\script\\mainV1.scm", "rb");
        CFileMgr::Seek(file, offset, 0);
        uint8* missionSpace = ext_scriptSpace + 0x41EB0;
        CFileMgr::ReadBytes(file,
                            reinterpret_cast<char*>(missionSpace),
                            0x1D88);
        CFileMgr::CloseFile(file);
        CTheScripts::WipeLocalVariableMemoryForMissionScript();
        CRunningScript* script =
            CTheScripts::StartNewScript(missionSpace);
        script->BaseAddressOfThisScript = missionSpace;
        script->IsThisAMissionScript = 1;
        script->ThisMustBeTheOnlyMissionRunning = 1;
        ext_bAlreadyRunningAMissionScript = 1;
        CGameLogic::ClearSkip(false);
    }
    CTimer::Resume();
}

// 0x41A780, script6.cpp:279. Opcodes 1000..1099; no-case
// opcodes returning 0 untouched: 1000, 1002, 1033, 1035, 1046,
// 1071, 1086, 1087, 1088. All other no-case opcodes (and
// out-of-range ids) return 0xFF untouched.
int8 CRunningScript::ProcessCommands1000To1099(int32 commandId) {
    switch (commandId) {
    case 1000:
    case 1002:
    case 1033:
    case 1035:
    case 1046:
    case 1071:
    case 1086:
    case 1087:
    case 1088:
        return 0;
    case 1003: // :496
        CMessages::ClearSmallMessagesOnly();
        return 0;
    case 1005: { // :518 vehicle byte +0xA84 bit3
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& byte = Field<uint8>(vehicle, 0xA84);
        byte = P(1) != 0 ? (byte | 0x08) : (byte & 0xF7);
        return 0;
    }
    case 1006: { // :542
        CollectParameters(1);
        CPlayerPed* ped = Field<CPlayerPed*>(PlayerInfo(P(0)), 0);
        UpdateCompareFlag(ped->CanPlayerStartMission() & 1);
        return 0;
    }
    case 1007: { // :577 start cutscene-ish player setup
        CollectParameters(1);
        char* player = PlayerInfo(P(0));
        CPad* pad = CPad::GetPad(P(0));
        Field<uint16>(pad, 0x110) |= 0x80;
        reinterpret_cast<CPlayerInfo*>(player)->MakePlayerSafe(
            true, 10000.0f);
        ext_cutsceneProcessing = 1;
        return 0;
    }
    case 1008: // :597 quirk: stores 2 for true, 1 for false
        CollectParameters(1);
        ext_useTextCommands = P(0) != 0 ? 2 : 1;
        return 0;
    case 1011: { // :653 vehicle bytes +0x574/+0x575
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        P(0) = Field<uint8>(vehicle, 0x574);
        P(1) = Field<uint8>(vehicle, 0x575);
        StoreParameters(2);
        return 0;
    }
    case 1012: // :672
        CollectParameters(1);
        if (P(0) != 0) {
            CWorld::SetAllCarsCanBeDamaged(true);
        } else {
            CWorld::SetAllCarsCanBeDamaged(false);
            CWorld::ExtinguishAllCarFiresInArea(
                FindPlayerCoors(-1), 4000.0f);
        }
        return 0;
    case 1013: { // :691 vehicle fire flag +0x568 bit21
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (P(1) == 0) {
            vehicle->ExtinguishCarFire();
            SetBit64(vehicle, 0x568, 0x200000, false);
        } else {
            SetBit64(vehicle, 0x568, 0x200000, true);
        }
        return 0;
    }
    case 1021: // :885
        CollectParameters(2);
        CPad::GetPad(P(0))->SetDrunkInputDelay(P(1));
        return 0;
    case 1022: { // :915 ped u16 +0x932, flag word +0x584 bit45
        CollectParameters(2);
        CPed* ped = PedAt(P(0));
        Field<uint16>(ped, 0x932) = static_cast<uint16>(P(1));
        SetBit64(ped, 0x584, 0x2000000000000ULL, true);
        return 0;
    }
    case 1024:   // :973 object offset to world
    case 1031: { // :1073 vehicle offset to world
        CollectParameters(4);
        void* entity = commandId == 1024
                           ? static_cast<void*>(GetObject(P(0)))
                           : static_cast<void*>(GetVehicle(P(0)));
        CVector offset(F(1), F(2), F(3));
        CVector result = Multiply3x3(
            *Field<CMatrix*>(entity, 0x18), offset);
        const CVector& pos = PosRef(entity);
        SetF(0, pos.x + result.x);
        SetF(1, result.y + pos.y);
        SetF(2, result.z + pos.z);
        StoreParameters(3);
        return 0;
    }
    case 1036: // :1158
        UpdateCompareFlag(CLocalisation::GermanGame() & 1);
        return 0;
    case 1037: // :1170
        CollectParameters(1);
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->ClearMissionAudio(static_cast<uint8>(P(0) - 1));
        return 0;
    case 1044: // :1313 player byte +0x18E
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x18E) = P(1) != 0;
        return 0;
    case 1047: { // :1399 load mission script (opcode form)
        CollectParameters(1);
        if (ext_numExclusiveMissionScripts >= 1) {
            if (P(0) < -3)
                return 0;
            P(0) = 0xFFFF - P(0);
        }
        CTimer::Suspend();
        const int32 offset = ext_multiScriptArray[P(0)];
        CFileMgr::ChangeDir("\\");
        uint8* missionSpace = ext_scriptSpace + 0x41EB0;
        if (ext_bMissionPackGame) {
            // Retry loop (TERAMATI): until the menu check
            // passes, the file opens, and at least 1 byte is
            // read. The pack number is the raw
            // bMissionPackGame byte.
            for (;;) {
                if (!reinterpret_cast<CMenuManager*>(
                         ext_frontEndMenuManager)
                         ->CheckMissionPackValidMenu())
                    break;
                CFileMgr::SetDirMyDocuments();
                std::sprintf(ext_gString,
                             "MPACK//MPACK%d//SCR.SCM",
                             ext_bMissionPackGame);
                const unsigned long long file =
                    CFileMgr::OpenFile(ext_gString, "rb");
                if (!file)
                    continue;
                CFileMgr::Seek(file, offset, 0);
                const int32 read = CFileMgr::ReadBytes(
                    file,
                    reinterpret_cast<char*>(missionSpace),
                    0x1D88);
                CFileMgr::CloseFile(file);
                if (read < 1)
                    continue;
                CTheScripts::
                    WipeLocalVariableMemoryForMissionScript();
                CRunningScript* script =
                    CTheScripts::StartNewScript(missionSpace);
                script->BaseAddressOfThisScript = missionSpace;
                script->IsThisAMissionScript = 1;
                script->ThisMustBeTheOnlyMissionRunning = 1;
                ext_bAlreadyRunningAMissionScript = 1;
                CGameLogic::ClearSkip(false);
                break;
            }
        }
        CFileMgr::SetDir("");
        if (!ext_bMissionPackGame) {
            const unsigned long long file = CFileMgr::OpenFile(
                "data\\script\\mainV1.scm", "rb");
            CFileMgr::Seek(file, offset, 0);
            CFileMgr::ReadBytes(
                file, reinterpret_cast<char*>(missionSpace),
                0x1D88);
            CFileMgr::CloseFile(file);
            CTheScripts::WipeLocalVariableMemoryForMissionScript();
            CRunningScript* script =
                CTheScripts::StartNewScript(missionSpace);
            script->BaseAddressOfThisScript = missionSpace;
            script->IsThisAMissionScript = 1;
            script->ThisMustBeTheOnlyMissionRunning = 1;
            ext_bAlreadyRunningAMissionScript = 1;
            CGameLogic::ClearSkip(false);
        }
        CTimer::Resume();
        ext_missionReplaySetting = 0;
        return 0;
    }
    case 1048: { // :1574 object flag word +0x28 bit14
        CollectParameters(2);
        CObject* object = ObjectAt(P(0));
        SetBit64(object, 0x28, 0x4000, P(1) != 0);
        return 0;
    }
    case 1050: { // :1625 ped weapon-slot value lookup
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        const int32 wanted = P(1);
        P(0) = 0;
        // 13 slots, stride 0x20 from +0x730, key +0, value
        // +0xC; later matches overwrite earlier ones.
        for (int32 i = 0; i < 13; i++) {
            char* slot = reinterpret_cast<char*>(ped) + 0x730 +
                         i * 0x20;
            if (Field<int32>(slot, 0) == wanted)
                P(0) = Field<int32>(slot, 0xC);
        }
        StoreParameters(1);
        return 0;
    }
    case 1053: // :1713
        CollectParameters(1);
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->SetNearClipScript(F(0));
        return 0;
    case 1054: // :1724 radio station (11 remapped to 12)
        CollectParameters(1);
        if (P(0) == -1)
            return 0;
        if (P(0) == 11)
            P(0) = 12;
        reinterpret_cast<CAudioEngine*>(ext_audioEngine)
            ->RetuneRadio(static_cast<int8>(P(0) + 1));
        return 0;
    case 1059: { // :1822 vehicle int +0x734 selects field
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (Field<int32>(vehicle, 0x734) == 0)
            Field<int32>(vehicle, 0xABC) = P(1);
        else
            Field<int32>(vehicle, 0x984) = P(1);
        return 0;
    }
    case 1060: // :1851
        UpdateCompareFlag(CLocalisation::Metric() ? 1 : 0);
        return 0;
    case 1061: // :1867
        CollectParameters(1);
        SetF(0, F(0) / 0.3f);
        StoreParameters(1);
        return 0;
    case 1064: { // :1978 vehicle u16 +0x50B (unaligned) bit2
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        char* at = reinterpret_cast<char*>(vehicle) + 0x50B;
        uint16 value;
        std::memcpy(&value, at, 2);
        value = P(1) != 0 ? (value | 0x04) : (value & 0xFFFB);
        std::memcpy(at, &value, 2);
        return 0;
    }
    case 1067: // :2051
        CollectParameters(6);
        CWorld::ClearPedsFromArea(
            std::fmin(F(0), F(3)), std::fmin(F(1), F(4)),
            std::fmin(F(2), F(5)), std::fmax(F(0), F(3)),
            std::fmax(F(1), F(4)), std::fmax(F(2), F(5)));
        return 0;
    case 1068: // :2092 int parameter converted with scvtf
        CollectParameters(1);
        CStats::SetStatValue(0x94, static_cast<float>(P(0)));
        return 0;
    case 1069: // :2111
        CollectParameters(1);
        P(0) = static_cast<int32>(static_cast<float>(P(0)) /
                                  0.3f);
        StoreParameters(1);
        return 0;
    case 1070: // :2129
        CollectParameters(2);
        CStats::RegisterFastestTime(P(0), P(1));
        return 0;
    case 1072: { // :2155 warp ped into vehicle as passenger
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        int32 door = 0;
        if (P(2) >= 0)
            door = CCarEnterExit::
                ComputeTargetDoorToEnterAsPassenger(*vehicle,
                                                    P(2));
        Field<CPedIntelligence*>(ped, 0x538)
            ->FlushImmediately(false);
        alignas(16) char taskBuf[0x40];
        auto* task = new (taskBuf)
            CTaskSimpleCarSetPedInAsPassenger(vehicle, door,
                                              nullptr);
        taskBuf[0x38] = 1; // quirk overwrite (TERAMATI)
        task->ProcessPed(ped);
        task->~CTaskSimpleCarSetPedInAsPassenger();
        return 0;
    }
    case 1073: { // :2199 passenger slot empty?
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        if (P(1) >= Field<uint8>(vehicle, 0x5EC))
            UpdateCompareFlag(0);
        else
            UpdateCompareFlag(
                Field<void*>(vehicle,
                             0x5A8 +
                                 static_cast<std::size_t>(P(1)) *
                                     8) == nullptr);
        return 0;
    }
    case 1074: { // :2225 passenger slot ped handle
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        void* passenger = Field<void*>(
            vehicle,
            0x5A8 + static_cast<std::size_t>(P(1)) * 8);
        P(0) = PoolHandle(ext_pedPool, passenger, 0x9C8);
        StoreParameters(1);
        return 0;
    }
    case 1075: { // :2254 ped flag word +0x584 bit42
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 0x40000000000ULL,
                 P(1) != 0);
        return 0;
    }
    case 1076: // :2277
        CCredits::Start();
        return 0;
    case 1077: // :2284
        CCredits::Stop();
        return 0;
    case 1078: // :2293
        UpdateCompareFlag(ext_bCreditsGoing ^ 1);
        return 0;
    case 1084: // :2388 camera byte +0x2B (inverted)
        CollectParameters(1);
        Field<uint8>(ext_theCamera, 0x2B) = P(0) != 0 ? 0 : 1;
        return 0;
    case 1089: { // :2503 vehicle model index +0x32
        CollectParameters(1);
        P(0) = Field<int16>(VehicleAt(P(0)), 0x32);
        StoreParameters(1);
        return 0;
    }
    case 1093: // :2605 any of three cheat flags
        UpdateCompareFlag((ext_cheatsActive[0x23] |
                           ext_cheatsActive[0x29] |
                           ext_cheatsActive[0x2A]) != 0);
        return 0;
    case 1094: { // :2620 ped flag word +0x584 bit44, inverted
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 0x100000000000ULL,
                 P(1) == 0);
        return 0;
    }
    case 1096: { // :2667 ped in specific vehicle + task type
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        if (!(Field<uint8>(ped, 0x585) & 1) ||
            Field<CVehicle*>(ped, 0x708) != vehicle) {
            UpdateCompareFlag(0);
            return 0;
        }
        CompareSimplestTask(this, ped);
        return 0;
    }
    case 1097: { // :2728 ped in any vehicle + task type
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        if (!(Field<uint8>(ped, 0x585) & 1)) {
            UpdateCompareFlag(0);
            return 0;
        }
        CompareSimplestTask(this, ped);
        return 0;
    }
    case 1099: { // :2799 ped on foot, no enter/exit-car task
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        if (Field<uint8>(ped, 0x585) & 1) {
            UpdateCompareFlag(0);
            return 0;
        }
        void* intel = Field<void*>(ped, 0x538);
        auto* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intel) + 8);
        if (taskManager->FindActiveTaskByType(0x2BC) ||
            taskManager->FindActiveTaskByType(0x2BD))
            UpdateCompareFlag(0);
        else
            UpdateCompareFlag(1);
        return 0;
    }
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x41B730, script6.cpp:2851. Opcodes 1101..1199 (1100 is
// out of range); no-case opcodes returning 0 untouched: 1101,
// 1104, 1105, 1117, 1129, 1153, 1154, 1171, 1180, 1182, 1183,
// 1185. All other no-case opcodes (and out-of-range ids)
// return 0xFF untouched. 1137..1142 tail into
// LocateCharObjectCommand with the opcode still in w1.
int8 CRunningScript::ProcessCommands1100To1199(int32 commandId) {
    switch (commandId) {
    case 1101:
    case 1104:
    case 1105:
    case 1117:
    case 1129:
    case 1153:
    case 1154:
    case 1171:
    case 1180:
    case 1182:
    case 1183:
    case 1185:
        return 0;
    case 1107: { // :3203 rotate object, degrees to radians
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        const float pi = 3.1415927f;
        const float rx = F(1) * pi / 180.0f;
        const float ry = F(2) * pi / 180.0f;
        const float rz = F(3) * pi / 180.0f;
        CWorld::Remove(reinterpret_cast<CEntity*>(object));
        void* mat = Field<void*>(object, 0x18);
        if (mat) {
            const CVector saved = Field<CVector>(mat, 0x30);
            reinterpret_cast<CMatrix*>(mat)->SetRotate(rx, ry,
                                                       rz);
            CVector& pos = Field<CVector>(
                Field<void*>(object, 0x18), 0x30);
            pos.x = saved.x + pos.x;
            pos.y = saved.y + pos.y;
            pos.z = saved.z + pos.z;
        } else {
            Field<float>(object, 0x14) = rz;
        }
        void* rwObject = Field<void*>(object, 0x20);
        if (rwObject) {
            void* rw = Field<void*>(rwObject, 0x8);
            auto* rwMatrix = reinterpret_cast<RwMatrixTag*>(
                static_cast<uint8*>(rw) + 0x20);
            void* mat2 = Field<void*>(object, 0x18);
            if (mat2)
                reinterpret_cast<CMatrix*>(mat2)
                    ->UpdateRwMatrix(rwMatrix);
            else
                reinterpret_cast<CSimpleTransform*>(
                    static_cast<uint8*>(
                        static_cast<void*>(object)) +
                    0x8)
                    ->UpdateRwMatrix(rwMatrix);
        }
        reinterpret_cast<CEntity*>(object)->UpdateRwFrame();
        CWorld::Add(reinterpret_cast<CEntity*>(object));
        return 0;
    }
    case 1108: // :3227 camera fields +0x73C..+0x744
        P(0) = Field<int32>(ext_theCamera, 0x73C);
        P(1) = Field<int32>(ext_theCamera, 0x740);
        P(2) = Field<int32>(ext_theCamera, 0x744);
        StoreParameters(3);
        return 0;
    case 1111: { // :3277 player targeting ped?
        CollectParameters(2);
        CPed* ped = GetPed(P(1));
        char* player = PlayerInfo(P(0));
        void* target =
            Field<void*>(Field<void*>(player, 0), 0x8E0);
        int32 result = 0;
        if (target && (Field<uint8>(target, 0x5A) & 7) == 3)
            result = target == ped;
        if (CHID::GetInputType() == 2 &&
            Field<CPlayerPed*>(player, 0)
                ->GetPadFromPlayer()
                ->GetTarget(false)) {
            void* aimed =
                Field<void*>(Field<void*>(player, 0), 0x988);
            // Quirk (TERAMATI ccmp/csinc): increments only
            // when both are nullptr.
            if (aimed == ped && aimed == nullptr)
                result++;
        }
        UpdateCompareFlag(static_cast<uint8>(result));
        return 0;
    }
    case 1112: { // :3321 player targeting object?
        CollectParameters(2);
        CObject* object = GetObject(P(1));
        void* target = Field<void*>(
            Field<void*>(PlayerInfo(P(0)), 0), 0x8E0);
        if (!target || (Field<uint8>(target, 0x5A) & 7) != 4)
            UpdateCompareFlag(0);
        else
            UpdateCompareFlag(target == object);
        return 0;
    }
    case 1113: { // :3357 shut down scripts by name
        char label[16];
        ReadTextLabelFromScript(label, 8);
        for (int32 i = 0; i < 8; i++)
            if (label[i] >= 'A' && label[i] <= 'Z')
                label[i] += 0x20;
        CRunningScript* script = ext_pActiveScripts;
        while (script) {
            CRunningScript* next = script->pNext;
            if (std::strcmp(script->ScriptName, label) == 0) {
                script->RemoveScriptFromList(&ext_pActiveScripts);
                script->AddScriptToList(&ext_pIdleScripts);
                script->ShutdownThisScript();
            }
            script = next;
        }
        return 0;
    }
    case 1114: // :3404 intro text line, one trailing param
        IntroTextLine(this, 1);
        return 0;
    case 1115: // :3445 intro text line, two trailing params
        IntroTextLine(this, 2);
        return 0;
    case 1116: // :3485
        ext_failCurrentMission = 2;
        return 0;
    case 1120: // :3690
        CollectParameters(2);
        reinterpret_cast<CCamera*>(ext_theCamera)
            ->SetParametersForScriptInterpolation(
                F(0), 100.0f - F(0),
                static_cast<uint32>(P(1)));
        return 0;
    case 1123: // :3785 camera field pairs summed
        SetF(0, Field<float>(ext_theCamera, 0x73C) +
                    Field<float>(ext_theCamera, 0x730));
        SetF(1, Field<float>(ext_theCamera, 0x740) +
                    Field<float>(ext_theCamera, 0x734));
        SetF(2, Field<float>(ext_theCamera, 0x744) +
                    Field<float>(ext_theCamera, 0x738));
        StoreParameters(3);
        return 0;
    case 1124: { // :3802 attach ped to vehicle
        CollectParameters(8);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        ped->AttachPedToEntity(
            reinterpret_cast<CEntity*>(vehicle),
            CVector(F(2), F(3), F(4)),
            static_cast<uint16>(P(5)),
            F(6) * 3.1415927f / 180.0f,
            static_cast<eWeaponType>(P(7)));
        return 0;
    }
    case 1125: { // :3835
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (ped && Field<void*>(ped, 0x150))
            ped->DettachPedFromEntity();
        return 0;
    }
    case 1126: { // :3857 vehicle u16 +0x50B (unaligned) bit3
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        char* at = reinterpret_cast<char*>(vehicle) + 0x50B;
        uint16 value;
        std::memcpy(&value, at, 2);
        value = P(1) != 0 ? (value | 0x08) : (value & 0xFFF7);
        std::memcpy(at, &value, 2);
        return 0;
    }
    case 1127: { // :3880 ped byte +0x93C; invalid handle
                 // returns before the null check (TERAMATI)
        CollectParameters(1);
        if (P(0) < 0 ||
            ext_pedPool->flags[static_cast<uint32>(P(0)) >> 8] !=
                (P(0) & 0xFF))
            return 0;
        CPed* ped = PedAt(P(0));
        if (ped)
            Field<uint8>(ped, 0x93C) = 0xFF;
        return 0;
    }
    case 1128: { // :3902 vehicle byte +0x694, same shape
        CollectParameters(1);
        if (P(0) < 0 ||
            ext_vehiclePool
                    ->flags[static_cast<uint32>(P(0)) >> 8] !=
                (P(0) & 0xFF))
            return 0;
        CVehicle* vehicle = VehicleAt(P(0));
        if (vehicle)
            Field<uint8>(vehicle, 0x694) = 0xFF;
        return 0;
    }
    case 1132: { // :4125 driver ped handle or -1
        CollectParameters(1);
        void* driver = Field<void*>(VehicleAt(P(0)), 0x5A0);
        P(0) = driver ? PoolHandle(ext_pedPool, driver, 0x9C8)
                      : -1;
        StoreParameters(1);
        return 0;
    }
    case 1133: { // :4149 group members excluding leader
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        int32 count = 0;
        CPedGroup* group = CPedGroups::GetPedsGroup(ped);
        if (group) {
            auto* membership =
                reinterpret_cast<CPedGroupMembership*>(
                    reinterpret_cast<uint8*>(group) + 0x10);
            if (membership->IsLeader(ped))
                count = membership
                            ->CountMembersExcludingLeader() &
                        0xFF;
        }
        P(0) = count;
        StoreParameters(1);
        return 0;
    }
    case 1134: { // :4189 remote-controlled car; P(0) unused
        CollectParameters(6);
        float z = F(3);
        if (!(z > -100.0f))
            z = CWorld::FindGroundZForCoord(F(1), F(2));
        CRemote::GivePlayerRemoteControlledCar(
            F(1), F(2), z, F(4) * 3.1415927f / 180.0f,
            static_cast<uint16>(P(5)));
        return 0;
    }
    case 1136: { // :4236 current weapon slot value
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        int32 index = Field<int8>(ped, 0x8DC);
        P(0) = Field<int32>(ped, 0x730 +
                                     static_cast<std::size_t>(
                                         index) *
                                         0x20);
        StoreParameters(1);
        return 0;
    }
    case 1137:
    case 1138:
    case 1139:
    case 1140:
    case 1141:
    case 1142: // :4259
        LocateCharObjectCommand(commandId);
        return 0;
    case 1143: { // :4283 vehicle byte +0x4EB, expiry +0x4EC
        CollectParameters(3);
        CVehicle* vehicle = VehicleAt(P(0));
        Field<uint8>(vehicle, 0x4EB) = static_cast<uint8>(P(1));
        Field<int32>(vehicle, 0x4EC) =
            P(2) + static_cast<int32>(ext_timerMs);
        return 0;
    }
    case 1146: // :4345 appearance 2, vehicle null-checked
        CompareVehicleAppearance(this, 2, true);
        return 0;
    case 1152: { // :4453 any targetable dead ped in list
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        void* intel = Field<void*>(ped, 0x538);
        bool found = false;
        for (int32 i = 0; i < 16; i++) {
            CPed* other = Field<CPed*>(
                intel, 0x228 + static_cast<std::size_t>(i) * 8);
            if (other && !other->IsAlive() &&
                CPedGeometryAnalyser::CanPedTargetPed(*ped,
                                                      *other,
                                                      true)) {
                found = true;
                break;
            }
        }
        UpdateCompareFlag(found);
        return 0;
    }
    case 1156: { // :4544 player vehicle handle or -1
        CollectParameters(1);
        void* vehicle = Field<void*>(PlayerInfo(P(0)), 0xE0);
        P(0) = vehicle
                   ? PoolHandle(ext_vehiclePool, vehicle, 0xC68)
                   : -1;
        StoreParameters(1);
        return 0;
    }
    case 1157: // jump table straight to compare-true
        UpdateCompareFlag(1);
        return 0;
    case 1160: // :4628 model info loaded?
        CollectParameters(1);
        UpdateCompareFlag(ext_modelInfoPtrs[P(0)] != nullptr);
        return 0;
    case 1161: { // :4650 ped speech on/off
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (P(1) != 0) {
            if (ped)
                ped->DisablePedSpeech(0);
        } else if (ped) {
            ped->EnablePedSpeech();
        }
        return 0;
    }
    case 1163: { // :4701 vehicle u16 +0x59E
        CollectParameters(2);
        Field<uint16>(VehicleAt(P(0)), 0x59E) =
            static_cast<uint16>(P(1));
        return 0;
    }
    case 1162: // :4683 remote detonation disable (inverted)
        CollectParameters(1);
        ext_bDisableRemoteDetonation = P(0) == 0;
        return 0;
    case 1164: { // :4720 pickup within 0.5 of a point
        CollectParameters(3);
        bool found = false;
        // 620 entries, stride 0x24 from aPickUps+0x14; int16
        // coords at +0/+2/+4 scaled by 0.125, active byte
        // +0xC. NaN distance fails the < test (TERAMATI).
        for (int32 i = 0; i < 0x26C; i++) {
            char* entry = ext_aPickUps + 0x14 + i * 0x24;
            if (Field<uint8>(entry, 0xC) == 0)
                continue;
            const float dx =
                F(0) - Field<int16>(entry, 0) * 0.125f;
            const float dy =
                F(1) - Field<int16>(entry, 2) * 0.125f;
            const float dz =
                F(2) - Field<int16>(entry, 4) * 0.125f;
            const float dist = std::sqrt(std::fmaf(
                dz, dz, std::fmaf(dx, dx, dy * dy)));
            if (dist < 0.5f) {
                found = true;
                break;
            }
        }
        UpdateCompareFlag(found);
        return 0;
    }
    case 1167: { // :4841
        CollectParameters(1);
        GetPed(P(0))->ClearWeapons();
        return 0;
    }
    case 1169: { // :4884 ped has weapon type in any slot
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        bool found = false;
        for (int32 i = 0; i < 13; i++) {
            if (Field<int32>(ped, 0x730 +
                                      static_cast<std::size_t>(
                                          i) *
                                          0x20) == P(1)) {
                found = true;
                break;
            }
        }
        UpdateCompareFlag(found);
        return 0;
    }
    case 1172: { // :4962 analogue sticks as ints
        CollectParameters(1);
        CPad* pad = CPad::GetPad(P(0));
        CVector2D stick{0.0f, 0.0f};
        pad->GetLeftAnalogue(&stick);
        P(0) = static_cast<int32>(stick.x);
        P(1) = static_cast<int32>(stick.y);
        // Buffer not re-zeroed before the right stick
        // (TERAMATI); values overwritten by the call in
        // practice (BELUM TERBUKTI).
        pad->GetRightAnalogue(&stick);
        P(2) = static_cast<int32>(stick.x);
        P(3) = static_cast<int32>(stick.y);
        StoreParameters(4);
        return 0;
    }
    case 1173: { // :4988 vehicle damaged?
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        bool damaged = Field<void*>(vehicle, 0x5F8) != nullptr;
        if (Field<int32>(vehicle, 0x734) == 0) {
            auto* damage = reinterpret_cast<CDamageManager*>(
                reinterpret_cast<uint8*>(vehicle) + 0x758);
            damaged = damaged ||
                      damage->GetEngineStatus() > 0xE0;
        }
        damaged = damaged || Field<float>(vehicle, 0x634) < 250.0f;
        UpdateCompareFlag(damaged);
        return 0;
    }
    case 1174: { // :5027 vehicle wheel/door status
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        const int32 type = Field<int32>(vehicle, 0x734);
        if (type == 9 && P(1) == 4) {
            UpdateCompareFlag(
                Field<uint8>(vehicle, 0x84C) == 1 ||
                Field<uint8>(vehicle, 0x84D) == 1);
            return 0;
        }
        if (type == 9) {
            // P(1) 2/3 remapped to 0/1 and stored back
            // (TERAMATI); other values index raw.
            if (P(1) == 2)
                P(1) = 0;
            else if (P(1) == 3)
                P(1) = 1;
            UpdateCompareFlag(
                Field<uint8>(vehicle,
                             0x84C +
                                 static_cast<std::size_t>(P(1))) ==
                1);
            return 0;
        }
        auto* damage = reinterpret_cast<CDamageManager*>(
            reinterpret_cast<uint8*>(vehicle) + 0x758);
        if (P(1) == 4) {
            bool any = false;
            for (int32 wheel = 0; wheel < 4; wheel++)
                any = any || damage->GetWheelStatus(wheel) == 1;
            UpdateCompareFlag(any);
        } else {
            UpdateCompareFlag(damage->GetWheelStatus(P(1)) == 1);
        }
        return 0;
    }
    case 1186: { // :5352 heli go to coords
        CollectParameters(6);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CAutomobile*>(vehicle)
            ->TellHeliToGoToCoors(F(1), F(2), F(3), F(4), F(5));
        return 0;
    }
    case 1187:   // :5380 script variable (arg 2) equals param
    case 1188: { // :5391 script variable (arg 1) equals param
        int32* var = GetPointerToScriptVariable(
            commandId == 1187 ? 2 : 1);
        CollectParameters(1);
        UpdateCompareFlag(*var == P(0));
        return 0;
    }
    case 1189: { // :5402 dead ped pickup coords
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        float x, y, z;
        ped->CreateDeadPedPickupCoors(&x, &y, &z);
        SetF(0, x);
        SetF(1, y);
        SetF(2, z);
        StoreParameters(3);
        return 0;
    }
    case 1190: { // :5423 revenue pickup
        CollectParameters(5);
        float z = F(2);
        if (!(z > -100.0f))
            z = CWorld::FindGroundZForCoord(F(0), F(1)) + 0.5f;
        // Result discarded in the original (quirk, TERAMATI);
        // the peek itself still advances nothing.
        CPickups::GetActualPickupIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CPickups::GenerateNewOne(
            CVector(F(0), F(1), z), ext_miPickupRevenue, 0x10,
            static_cast<uint32>(P(3)),
            static_cast<uint32>(P(4)), false, nullptr);
        StoreParameters(1);
        return 0;
    }
    case 1191: // :5462 appearance 4, unchecked vehicle
        CompareVehicleAppearance(this, 4, false);
        return 0;
    case 1193: // :5517 appearance 3
        CompareVehicleAppearance(this, 3, false);
        return 0;
    case 1195: // :5573 appearance 5
        CompareVehicleAppearance(this, 5, false);
        return 0;
    case 1197: { // :5628 ped int +0x64 bit8; invalid handle
                 // compares false (TERAMATI)
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (!ped) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag((Field<uint32>(ped, 0x64) >> 8) & 1);
        return 0;
    }
    case 1198:   // :5653 store param to script variable (arg 2)
    case 1199: { // :5663 store param to script variable (arg 1)
        int32* var = GetPointerToScriptVariable(
            commandId == 1198 ? 2 : 1);
        CollectParameters(1);
        *var = P(0);
        return 0;
    }
    default:
        return static_cast<int8>(0xFF);
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script6free_anchor = 1; }
