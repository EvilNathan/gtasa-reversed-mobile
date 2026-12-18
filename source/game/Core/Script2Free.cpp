// Script2Free — see Script2Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script2.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector).
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Scripts/RunningScript.cpp; coordinator dedupe.
// Other external classes are likewise minimal declarations
// with exact signatures (mangling TERAMATI from PLT
// relocations); entity fields are reached by raw offset.
// Data globals use asm-labelled aliases or static-member
// declarations with the original mangled names (GOT
// relocations TERAMATI).
#include "Script2Free.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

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
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void Restore();
    void TakeControl(CEntity* entity, int16 a, int16 b, int32 c);
    void TakeControlNoEntity(const CVector& pos, int16 a, int32 b);
    void SetCamPositionForFixedMode(const CVector& pos,
                                    const CVector& target);
    void SetFadeColour(uint8 r, uint8 g, uint8 b);
    void Fade(float time, int16 direction);
    uint8 GetFading();
};
VALIDATE_SIZE(CCamera, 0xDB0);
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

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern CText ext_TheText asm("TheText");         // 0xCA0888
extern CCamera ext_TheCamera asm("TheCamera");   // 0xBBA8D0
extern CAudioEngine ext_AudioEngine asm("AudioEngine"); // 0xBB65F8
extern CPathFind ext_ThePaths asm("ThePaths");          // 0x9869C0

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
    int32 _pad14;
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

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

// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08). No null
// check, as in the original.
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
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
// Handle for a pool element: generation byte | index << 8.
int32 PoolHandle(PoolView* pool, const void* element, int32 stride) {
    int32 index = static_cast<int32>(
        (static_cast<const uint8*>(element) - pool->objects) / stride);
    return pool->flags[index] | (index << 8);
}
// Ground-Z fixup shared by the coordinate cases: only when
// z <= -100.0f (NaN z is kept — fcmp/b.gt quirk).
float GroundZ(float x, float y, float z) {
    if (z > -100.0f)
        return z;
    return CWorld::FindGroundZForCoord(x, y);
}
// Degree wrap exactly as inlined: one conditional +-360
// (NaN unchanged), no loop.
float WrapDeg(float angle) {
    if (angle < 0.0f)
        angle += 360.0f;
    if (angle > 360.0f)
        angle -= 360.0f;
    return angle;
}
float DegToRad(float angle) {
    return WrapDeg(angle) * 3.1415927f / 180.0f;
}
// Heading in degrees from an entity: atan2(-mat[0x10],
// mat[0x14]) when m_pMat exists, else the transform heading
// float at +0x14; converted and wrapped. No null check.
float HeadingDeg(void* entity) {
    float heading;
    void* mat = Field<void*>(entity, 0x18);
    if (mat)
        heading = std::atan2(-Field<float>(mat, 0x10),
                             Field<float>(mat, 0x14));
    else
        heading = Field<float>(entity, 0x14);
    return WrapDeg(heading * 180.0f / 3.1415927f);
}
// Ped sub-entity at +0x708 when the +0x585 bit0 flag is set
// and the pointer is non-null, else the ped itself.
void* PedSubEntity(void* ped) {
    if (Field<uint8>(ped, 0x585) & 1) {
        void* sub = Field<void*>(ped, 0x708);
        if (sub)
            return sub;
    }
    return ped;
}
// RwMatrix sync after a heading change (371/373/375 tails):
// when m_pRwObject (+0x20) exists, push the matrix (or the
// simple transform at +0x08) into its RwMatrix at +0x28.
void SyncRwMatrix(void* entity) {
    void* rwObject = Field<void*>(entity, 0x20);
    if (!rwObject)
        return;
    auto* rwMatrix = reinterpret_cast<RwMatrixTag*>(
        static_cast<uint8*>(Field<void*>(rwObject, 0x08)) + 0x20);
    void* mat = Field<void*>(entity, 0x18);
    if (mat)
        reinterpret_cast<CMatrix*>(mat)->UpdateRwMatrix(rwMatrix);
    else
        reinterpret_cast<CSimpleTransform*>(
            static_cast<uint8*>(entity) + 0x08)
            ->UpdateRwMatrix(rwMatrix);
}
// Set heading (radians) on an entity: matrix rotate when
// m_pMat exists, else transform heading float at +0x14; then
// the RwMatrix sync. 373/375 shape; 371 differs (extra field
// stores, sync only on the matrix path's tail — see there).
void SetHeadingRad(void* entity, float rad) {
    void* mat = Field<void*>(entity, 0x18);
    if (mat)
        reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(rad);
    else
        Field<float>(entity, 0x14) = rad;
    SyncRwMatrix(entity);
}

} // namespace

// 0x40D7C0, script2.cpp:90. Opcodes 311..399; 354/358/385/393
// are no-ops returning 0, the rest of the unimplemented ones
// and every out-of-range id return 0xFF.
int8 CRunningScript::ProcessCommands300To399(int32 commandId) {
    switch (commandId) {
    case 311: { // :326 vehicle model compare (unchecked)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        UpdateCompareFlag(
            P(1) == Field<int16>(vehicle, 0x32) ? 1 : 0);
        return 0;
    }
    case 331: { // :837 create car generator
        CollectParameters(12);
        // z quirk: +0.015 only when z > -100, else kept as-is
        // (no ground lookup in this case).
        float z = F(2) > -100.0f ? F(2) + 0.015f : F(2);
        P(0) = CTheCarGenerators::CreateCarGenerator(
            F(0), F(1), z, F(3), P(4), static_cast<int16>(P(5)),
            static_cast<int16>(P(6)), static_cast<uint8>(P(7)),
            static_cast<uint8>(P(8)), static_cast<uint8>(P(9)),
            static_cast<uint16>(P(10)),
            static_cast<uint16>(P(11)), 0, 1);
        StoreParameters(1);
        return 0;
    }
    case 332: { // :895 switch car generator on/off
        CollectParameters(2);
        void* generator =
            CTheCarGenerators::CarGeneratorArray +
            static_cast<uint16>(P(0)) * 0x20;
        if (P(1) == 0) {
            reinterpret_cast<CCarGenerator*>(generator)->SwitchOff();
        } else {
            reinterpret_cast<CCarGenerator*>(generator)->SwitchOn();
            if (P(1) < 101)
                Field<uint16>(generator, 0x1A) =
                    static_cast<uint16>(P(1));
        }
        return 0;
    }
    case 334: { // :949 add onscreen clock
        uint32 var = GetIndexOfGlobalVariable() & 0xFFFF;
        CollectParameters(1);
        CUserDisplay::OnscnTimer.AddClock(var, nullptr, P(0) != 0);
        return 0;
    }
    case 335: // :975 clear onscreen clock
        CUserDisplay::OnscnTimer.ClearClock(
            GetIndexOfGlobalVariable() & 0xFFFF);
        return 0;
    case 337: // :1011 clear onscreen counter
        CUserDisplay::OnscnTimer.ClearCounter(
            GetIndexOfGlobalVariable() & 0xFFFF);
        return 0;
    case 340: { // :1124 ped in named zone
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[16];
        ReadTextLabelFromScript(label, 8);
        char name[8] = {};
        std::strcpy(name, label);
        ped->IsPlayer(); // result discarded (TERAMATI)
        CVector pos = PosRef(PedSubEntity(ped));
        unsigned long long zoneName;
        std::memcpy(&zoneName, name, 8);
        UpdateCompareFlag(CTheZones::DoesPointLieWithinZoneWithGivenName(
                              &pos, zoneName,
                              static_cast<eZoneType>(0))
                              ? 1
                              : 0);
        return 0;
    }
    case 344: { // :1282 camera take control of vehicle
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(0));
        if (!vehicle)
            return 0;
        ext_TheCamera.TakeControl(
            reinterpret_cast<CEntity*>(vehicle),
            static_cast<int16>(P(1)), static_cast<int16>(P(2)), 1);
        return 0;
    }
    case 345: { // :1301 camera take control of ped (null if player)
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        if (!ped)
            return 0;
        ext_TheCamera.TakeControl(
            ped->IsPlayer() ? nullptr
                            : reinterpret_cast<CEntity*>(ped),
            static_cast<int16>(P(1)), static_cast<int16>(P(2)), 1);
        return 0;
    }
    case 346: // :1344 restore camera
        ext_TheCamera.Restore();
        return 0;
    case 347: { // :1351 pad shake
        CollectParameters(3);
        CPad::GetPad(P(0))->StartShake(
            static_cast<int16>(P(1)), static_cast<uint8>(P(2)), 0);
        return 0;
    }
    case 349: // :1409 set time scale (float bit pattern)
        CollectParameters(1);
        CTimer::ms_fTimeScale = F(0);
        return 0;
    case 351: { // :1445 fixed camera position
        CollectParameters(6);
        ext_TheCamera.SetCamPositionForFixedMode(
            CVector(F(0), F(1), F(2)), CVector(F(3), F(4), F(5)));
        return 0;
    }
    case 352: { // :1457 camera take control, no entity
        CollectParameters(4);
        ext_TheCamera.TakeControlNoEntity(
            CVector(F(0), F(1), GroundZ(F(0), F(1), F(2))),
            static_cast<int16>(P(3)), 1);
        return 0;
    }
    case 353: { // :1478 entity blip
        CollectParameters(3);
        // Peeked index converted and discarded (TERAMATI).
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CRadar::SetEntityBlip(static_cast<eBlipType>(1),
                                     P(0), P(1),
                                     static_cast<eBlipDisplay>(P(2)),
                                     ScriptName);
        StoreParameters(1);
        return 0;
    }
    case 356: // :1584 clear blip
        CollectParameters(1);
        CRadar::ClearBlip(P(0));
        return 0;
    case 357: // :1594 change blip colour
        CollectParameters(2);
        CRadar::ChangeBlipColour(P(0), static_cast<uint32>(P(1)));
        return 0;
    case 359: { // :1617 coord blip
        CollectParameters(5);
        float z = GroundZ(F(0), F(1), F(2));
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CRadar::SetCoordBlip(
            static_cast<eBlipType>(4), CVector(F(0), F(1), z),
            static_cast<uint32>(P(3)),
            static_cast<eBlipDisplay>(P(4)), ScriptName);
        StoreParameters(1);
        return 0;
    }
    case 360: // :1657 change blip scale
        CollectParameters(2);
        CRadar::ChangeBlipScale(P(0), P(1));
        return 0;
    case 361: // :1668 set fade colour
        CollectParameters(3);
        ext_TheCamera.SetFadeColour(static_cast<uint8>(P(0)),
                                    static_cast<uint8>(P(1)),
                                    static_cast<uint8>(P(2)));
        return 0;
    case 362: { // :1679 fade
        CollectParameters(2);
        ext_TheCamera.Fade(static_cast<float>(P(0)) / 1000.0f,
                           static_cast<int16>(P(1)));
        if (IsThisAMissionScript)
            CTheScripts::bScriptHasFadedOut = P(1) != 1 ? 1 : 0;
        return 0;
    }
    case 363: // :1706 is camera fading
        UpdateCompareFlag(ext_TheCamera.GetFading() ? 1 : 0);
        return 0;
    case 364: { // :1721 hospital restart point
        CollectParameters(5);
        CRestart::AddHospitalRestartPoint(
            CVector(F(0), F(1), GroundZ(F(0), F(1), F(2))), F(3),
            P(4));
        return 0;
    }
    case 365: { // :1744 police restart point
        CollectParameters(5);
        CRestart::AddPoliceRestartPoint(
            CVector(F(0), F(1), GroundZ(F(0), F(1), F(2))), F(3),
            P(4));
        return 0;
    }
    case 366: { // :1767 override next restart
        CollectParameters(4);
        CRestart::OverrideNextRestart(
            CVector(F(0), F(1), GroundZ(F(0), F(1), F(2))), F(3));
        return 0;
    }
    case 367: { // :1788 store shadow
        CollectParameters(10);
        CVector pos(F(1), F(2), F(3));
        float size = F(5);
        float a, b, c, d;
        if (F(4) != 0.0f) {
            float cosA = std::cos(F(4));
            float sinA = std::sin(F(4));
            a = -sinA * size;
            b = cosA * size;
            c = cosA * size;
            d = sinA * size;
        } else {
            a = -0.0f;
            b = size;
            c = size;
            d = 0.0f;
        }
        CShadows::StoreShadowToBeRendered(
            static_cast<uint8>(P(0)), &pos, a, b, c, d,
            static_cast<int16>(P(6)), static_cast<uint8>(P(7)),
            static_cast<uint8>(P(8)), static_cast<uint8>(P(9)));
        return 0;
    }
    case 370: { // :1894 get ped heading (unchecked)
        CollectParameters(1);
        SetF(0, HeadingDeg(PedSubEntity(PedAt(P(0)))));
        StoreParameters(1);
        return 0;
    }
    case 371: { // :1939 set ped heading (unchecked)
        CollectParameters(2);
        CPed* ped = PedAt(P(0));
        float rad = DegToRad(F(1));
        if ((Field<uint8>(ped, 0x585) & 1) &&
            Field<void*>(ped, 0x708))
            return 0;
        Field<float>(ped, 0x6C4) = rad;
        Field<float>(ped, 0x6C8) = rad;
        SetHeadingRad(ped, rad);
        return 0;
    }
    case 372: // :1986 get vehicle heading
        CollectParameters(1);
        SetF(0, HeadingDeg(GetVehicle(P(0))));
        StoreParameters(1);
        return 0;
    case 373: { // :2015 set vehicle heading
        CollectParameters(2);
        SetHeadingRad(GetVehicle(P(0)), DegToRad(F(1)));
        return 0;
    }
    case 374: // :2044 get object heading
        CollectParameters(1);
        SetF(0, HeadingDeg(GetObject(P(0))));
        StoreParameters(1);
        return 0;
    case 375: { // :2073 set object heading (remove/re-add)
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        CWorld::Remove(reinterpret_cast<CEntity*>(object));
        SetHeadingRad(object, DegToRad(F(1)));
        reinterpret_cast<CEntity*>(object)->UpdateRwFrame();
        CWorld::Add(reinterpret_cast<CEntity*>(object));
        return 0;
    }
    case 377: { // :2148 ped collided with object
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CObject* object = P(1) < 0 ? nullptr : GetObject(P(1));
        UpdateCompareFlag(
            reinterpret_cast<CPhysical*>(PedSubEntity(ped))
                    ->GetHasCollidedWith(
                        reinterpret_cast<CEntity*>(object))
                ? 1
                : 0);
        return 0;
    }
    case 379: { // :2212 set ped ammo
        CollectParameters(3);
        GetPed(P(0))->SetAmmo(static_cast<eWeaponType>(P(1)),
                              static_cast<uint32>(P(2)));
        return 0;
    }
    case 384: { // script.h:1543 set on-a-mission flag from PC
        uint16 flag;
        std::memcpy(&flag, PCPointer + 1, 2);
        PCPointer += 3;
        CTheScripts::OnAMissionFlag = flag;
        return 0;
    }
    case 388: { // :2372 ped field > int param (unchecked, scvtf)
        CollectParameters(2);
        UpdateCompareFlag(Field<float>(PedAt(P(0)), 0x6AC) >
                                  static_cast<float>(P(1))
                              ? 1
                              : 0);
        return 0;
    }
    case 389: { // :2397 vehicle field > int param (unchecked)
        CollectParameters(2);
        UpdateCompareFlag(Field<float>(VehicleAt(P(0)), 0x634) >
                                  static_cast<float>(P(1))
                              ? 1
                              : 0);
        return 0;
    }
    case 390: // :2422 entity blip, type 1, scale 3
    case 391: // :2456 entity blip, type 2, scale 3
    case 392: { // :2489 entity blip, type 3, scale 3
        CollectParameters(1);
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 type = commandId - 389;
        uint32 colour = type == 1 ? 0 : type == 2 ? 1 : 6;
        int32 blip = CRadar::SetEntityBlip(
            static_cast<eBlipType>(type), P(0), colour,
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::ChangeBlipScale(blip, 3);
        P(0) = blip;
        StoreParameters(1);
        return 0;
    }
    case 394: { // :2563 coord blip, scale 3
        CollectParameters(3);
        float z = GroundZ(F(0), F(1), F(2));
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 blip = CRadar::SetCoordBlip(
            static_cast<eBlipType>(4), CVector(F(0), F(1), z), 5,
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::ChangeBlipScale(blip, 3);
        P(0) = blip;
        StoreParameters(1);
        return 0;
    }
    case 395: // :2603 change blip display
        CollectParameters(2);
        CRadar::ChangeBlipDisplay(
            P(0), static_cast<eBlipDisplay>(P(1)));
        return 0;
    case 396: { // :2614 report mission audio event
        CollectParameters(4);
        CVector pos(F(0), F(1), F(2));
        ext_AudioEngine.ReportMissionAudioEvent(
            static_cast<uint16>(P(3)), pos);
        return 0;
    }
    case 397: // :2735 collect 4, store 1, nothing else (quirk)
        CollectParameters(4);
        StoreParameters(1);
        return 0;
    case 398: // :2787 collect 1, nothing else
        CollectParameters(1);
        return 0;
    case 399: // :2823 car upside down for a while
        CollectParameters(1);
        UpdateCompareFlag(
            CTheScripts::UpsideDownCars
                    .HasCarBeenUpsideDownForAWhile(P(0))
                ? 1
                : 0);
        return 0;
    case 354:
    case 358:
    case 385:
    case 393:
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x40E7B8, script2.cpp:2846. Opcodes 400..499; unimplemented
// ones and every out-of-range id return 0xFF (no no-op case).
int8 CRunningScript::ProcessCommands400To499(int32 commandId) {
    switch (commandId) {
    case 400: // :2884 add car to upside-down check
        CollectParameters(1);
        CTheScripts::UpsideDownCars.AddCarToCheck(P(0));
        return 0;
    case 401: // :2899 remove car from upside-down check
        CollectParameters(1);
        CTheScripts::UpsideDownCars.RemoveCarFromCheck(P(0));
        return 0;
    case 417: // :3073 char in area check (417..426)
    case 418:
    case 419:
    case 420:
    case 421:
    case 422:
    case 423:
    case 424:
    case 425:
    case 426:
        CharInAreaCheckCommand(commandId);
        return 0;
    case 427: // :3079 car in area check (427..428)
    case 428:
        CarInAreaCheckCommand(commandId);
        return 0;
    case 429: // :3089 locate car (429..432)
    case 430:
    case 431:
    case 432:
        LocateCarCommand(commandId);
        return 0;
    case 434: { // :3138 give ped weapon
        CollectParameters(3);
        CPed* ped = GetPed(P(0));
        int32 slot = ped->GiveWeapon(
            static_cast<eWeaponType>(P(1)),
            static_cast<uint32>(P(2)), true);
        if (ped->IsPlayer()) {
            Field<uint8>(Field<void*>(ped, 0x540), 0x2C) =
                static_cast<uint8>(slot);
            return 0;
        }
        ped->SetCurrentWeapon(slot);
        if ((Field<uint8>(ped, 0x585) & 1) &&
            Field<void*>(ped, 0x708)) {
            int32 index = Field<int8>(ped, 0x8DC);
            int32 weapon =
                Field<int32>(ped, 0x730 + index * 0x20);
            CWeaponInfo* info = CWeaponInfo::GetWeaponInfo(
                static_cast<eWeaponType>(weapon), 1);
            ped->RemoveWeaponModel(Field<int32>(info, 0x0C));
        }
        return 0;
    }
    case 436: { // :3202 make player safe
        CollectParameters(2);
        void* player = CWorld::Players +
                       static_cast<std::size_t>(P(0)) * 0x1D8;
        if (P(1) == 0) {
            reinterpret_cast<CPlayerInfo*>(player)->MakePlayerSafe(
                true, 10.0f);
        } else {
            if (CCutsceneMgr::IntroTextIsActiveHack)
                CCutsceneMgr::IntroTextIsActiveHack = 0;
            reinterpret_cast<CPlayerInfo*>(player)->MakePlayerSafe(
                false, 10.0f);
        }
        return 0;
    }
    case 437: // :3283 force weather
        CollectParameters(1);
        CWeather::ForceWeather(static_cast<int16>(P(0)));
        return 0;
    case 438: // :3292 force weather now
        CollectParameters(1);
        CWeather::ForceWeatherNow(static_cast<int16>(P(0)));
        return 0;
    case 439: // :3301 release weather
        CWeather::ReleaseWeather();
        return 0;
    case 441: { // :3346 set ped current weapon by type
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (P(1) == 0) {
            if (ped->IsPlayer())
                Field<uint8>(Field<void*>(ped, 0x540), 0x2C) = 0;
            else
                ped->SetCurrentWeapon(0);
            return 0;
        }
        // All 13 slots scanned, no break on match (TERAMATI).
        for (int32 i = 0; i < 13; i++) {
            if (Field<int32>(ped, 0x730 + i * 0x20) != P(1))
                continue;
            if (ped->IsPlayer())
                Field<uint8>(Field<void*>(ped, 0x540), 0x2C) =
                    static_cast<uint8>(i);
            else
                ped->SetCurrentWeapon(i);
        }
        return 0;
    }
    case 443: { // :3416 get object coordinates
        CollectParameters(1);
        CVector pos = PosRef(GetObject(P(0)));
        SetF(0, pos.x);
        SetF(1, pos.y);
        SetF(2, pos.z);
        StoreParameters(3);
        return 0;
    }
    case 444: { // :3436 set object coordinates
        CollectParameters(4);
        CObject* object = GetObject(P(0));
        if (!object)
            return 0;
        float z = GroundZ(F(1), F(2), F(3));
        // Virtual call through vtable +0x78 (TERAMATI).
        void* vtable = Field<void*>(object, 0);
        using SetPosFn = void (*)(void*, float, float, float, bool);
        reinterpret_cast<SetPosFn>(Field<void*>(vtable, 0x78))(
            object, F(1), F(2), z, false);
        CTheScripts::ClearSpaceForMissionEntity(
            CVector(F(1), F(2), z),
            reinterpret_cast<CEntity*>(object));
        return 0;
    }
    case 445: // Timer.h:76 get timer (inline)
        P(0) = static_cast<int32>(CTimer::m_snTimeInMilliseconds);
        StoreParameters(1);
        return 0;
    case 448: { // :3578 get player field
        CollectParameters(1);
        void* ped = Field<void*>(
            CWorld::Players +
                static_cast<std::size_t>(P(0)) * 0x1D8,
            0);
        void* sub = Field<void*>(ped, 0x540);
        void* inner = Field<void*>(sub, 0);
        P(0) = Field<int32>(inner, 0x2C);
        StoreParameters(1);
        return 0;
    }
    case 449: // :3595 is vehicle stopped
        CollectParameters(1);
        UpdateCompareFlag(
            CTheScripts::IsVehicleStopped(GetVehicle(P(0))) ? 1
                                                            : 0);
        return 0;
    case 450: { // :3618 clean up ped
        CollectParameters(1);
        CTheScripts::CleanUpThisPed(GetPed(P(0)));
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(P(0),
                                                             2);
        return 0;
    }
    case 451: { // :3650 clean up vehicle
        CollectParameters(1);
        CTheScripts::CleanUpThisVehicle(GetVehicle(P(0)));
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(P(0),
                                                             1);
        return 0;
    }
    case 452: { // :3681 clean up object
        CollectParameters(1);
        CTheScripts::CleanUpThisObject(GetObject(P(0)));
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(P(0),
                                                             3);
        return 0;
    }
    case 453: // :3711 remove ped from mission cleanup
        CollectParameters(1);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(P(0), 2);
        return 0;
    case 455: // :3747 remove object from mission cleanup
        CollectParameters(1);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(P(0), 3);
        return 0;
    case 456: { // :3765 create ped in vehicle as passenger
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        GetCorrectPedModelIndexForEmergencyServiceType(P(1), &P(2));
        CPed* ped;
        if (P(1) == 6) {
            void* mem = CPed::operator new(0x9C8);
            ped = new (mem) CCopPed(static_cast<eCopType>(P(2)));
        } else {
            void* mem = CPed::operator new(0x988);
            if ((P(1) | 1) == 0x13)
                ped = new (mem) CEmergencyPed(
                    static_cast<uint32>(P(1)),
                    static_cast<uint32>(P(2)));
            else
                ped = new (mem) CCivilianPed(
                    static_cast<ePedType>(P(1)),
                    static_cast<uint32>(P(2)));
        }
        ped->SetCharCreatedBy(2);
        uint64 flags = Field<uint64>(ped, 0x584);
        Field<uint64>(ped, 0x584) = flags & 0x7FFFFFFFFFFFFFFFull;
        if (Field<uint8>(vehicle, 0x569) & 2) {
            Field<uint64>(ped, 0x584) =
                flags & 0xFFFFFFFF7FFFDFFFull;
            Field<uint64>(ped, 0x58C) =
                Field<uint64>(ped, 0x58C);
        }
        int32 door = P(3) < 0
                         ? 0
                         : CCarEnterExit::
                               ComputeTargetDoorToEnterAsPassenger(
                                   *vehicle, P(3));
        {
            CTaskSimpleCarSetPedInAsPassenger task(vehicle, door,
                                                   nullptr);
            Field<uint8>(&task, 0x38) = 1;
            task.ProcessPed(ped);
        }
        CPopulation::ms_nTotalMissionPeds++;
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(P(0), 2);
        return 0;
    }
    case 483: { // :4430 big message with number
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(3);
        CMessages::AddBigMessageWithNumber(
            text, static_cast<uint32>(P(1)),
            static_cast<uint16>(P(2) + 0xFFFF), P(0), -1, -1, -1,
            -1, -1);
        return 0;
    }
    case 484: { // :4447 message with number
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(3);
        CMessages::AddMessageWithNumber(
            label, text, static_cast<uint32>(P(1)),
            static_cast<uint16>(P(2)), P(0), -1, -1, -1, -1, -1,
            CTheScripts::bAddNextMessageToPreviousBriefs != 0);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 485: { // :4465 message jump queue with number
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(3);
        CMessages::AddMessageJumpQWithNumber(
            text, static_cast<uint32>(P(1)),
            static_cast<uint16>(P(2)), P(0), -1, -1, -1, -1, -1,
            CTheScripts::bAddNextMessageToPreviousBriefs != 0);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 487: // :4504 switch roads off in area (a=false)
    case 488: { // :4549 switch roads off in area (a=true)
        CollectParameters(6);
        // fminnm/fmaxnm pairs; std::fmin/fmax share the NaN
        // semantics (NaN operand yields the other operand).
        ext_ThePaths.SwitchRoadsOffInArea(
            std::fmin(F(0), F(3)), std::fmax(F(0), F(3)),
            std::fmin(F(1), F(4)), std::fmax(F(1), F(4)),
            std::fmin(F(2), F(5)), std::fmax(F(2), F(5)),
            commandId == 488, true, false);
        return 0;
    }
    case 489: // :4595 vehicle byte field (unchecked)
        CollectParameters(1);
        P(0) = Field<uint8>(VehicleAt(P(0)), 0x5E8);
        StoreParameters(1);
        return 0;
    case 490: // :4611 vehicle byte field (unchecked)
        CollectParameters(1);
        P(0) = Field<uint8>(VehicleAt(P(0)), 0x5EC);
        StoreParameters(1);
        return 0;
    case 491: // :4627 set car density multiplier
        CollectParameters(1);
        CCarCtrl::CarDensityMultiplier = F(0);
        return 0;
    case 492: { // :4638 vehicle handling scale toggle
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (!vehicle)
            return 0;
        uint32 flags = Field<uint32>(vehicle, 0x64);
        void* info = Field<void*>(vehicle, 0x4A8);
        if (P(1) == 0) {
            Field<uint32>(vehicle, 0x64) = flags & ~1u;
            Field<int32>(vehicle, 0xB0) = Field<int32>(info, 0x04);
            Field<int32>(vehicle, 0xB4) = Field<int32>(info, 0x0C);
            Field<float>(vehicle, 0xC4) =
                Field<float>(info, 0x24);
        } else {
            Field<uint32>(vehicle, 0x64) = flags | 1u;
            Field<float>(vehicle, 0xB0) =
                Field<float>(info, 0x04) * 3.0f;
            Field<float>(vehicle, 0xB4) =
                Field<float>(info, 0x0C) * 5.0f;
            float v = Field<float>(info, 0x24);
            Field<float>(vehicle, 0xC4) = v + v;
        }
        return 0;
    }
    case 496: // :4742 set maximum wanted level
        CollectParameters(1);
        CWanted::SetMaximumWantedLevel(P(0));
        return 0;
    case 499: { // :4756 vehicle passengers check (unchecked)
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        int32 result = 1;
        uint32 count = Field<uint8>(vehicle, 0xE9);
        for (uint32 i = 0; i < count; i++) {
            void* passenger =
                Field<void*>(vehicle, 0xF0 + i * 8);
            if (!passenger)
                continue;
            uint32 kind =
                (static_cast<uint32>(
                     Field<uint8>(passenger, 0x5A)) &
                 7) -
                1;
            if ((kind & 0xFF) < 3)
                result = 0;
        }
        UpdateCompareFlag(static_cast<uint8>(result));
        return 0;
    }
    default:
        return static_cast<int8>(0xFF);
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script2free_anchor = 1; }
