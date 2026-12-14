// CTaskSimplePlayerOnFoot — see TaskSimplePlayerOnFoot.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x652E90..0x655F5C and 0x658910..0x658A20 of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed/CEntity: +0x08 position (when no matrix), +0x14
//     heading (no matrix), +0x18 matrix* (rows +0x00/+0x10/
//     +0x20, position +0x30), +0x20 clump, +0x58 entity info
//     (byte +0x5A low 3 bits: 2 vehicle, 3 ped), +0x64
//     physical flags, +0xEA surface type byte, +0x150
//     attached-to entity*, +0x470 weapon audio entity,
//     +0x538 intelligence* (task manager at +0x08, event
//     group at +0xC8), +0x540 player data* (fight movement
//     +0x18/+0x1C, move blend ratio +0x20, sprint energy
//     +0x24, chosen weapon +0x2C, attack counter +0x38,
//     flags +0x48, aim angle +0x68, +0xA0/+0xA1 bytes,
//     +0xB0/+0xB8 target timer), +0x54C ped type/state,
//     +0x550 ped state, +0x584 ped flags (bytes: +0x585
//     bit1, +0x587 bit2 ducking, +0x58E bit4), +0x630 motion
//     anim group, +0x698 flags, +0x6A4 move state, +0x6C8
//     desired heading, +0x6D8 entity*, +0x720 crosshair id,
//     +0x730 weapon slots (stride 0x20: type +0x00, state
//     +0x04, ammo/time +0x10), +0x8DC current weapon slot
//     (int8), +0x8DE byte, +0x8E0 lock-on target*, +0x8E8
//     second target*, +0x900 entity*, +0x92C timer,
//     +0x988 entity* (touch target, INFERENSI).
//   CEvent: vtable slot 2 = type, slot 3 = priority
//     (INFERENSI); +0x0D/+0x2D bit1/+0x48 bytes, +0x24 int.
//   CWeaponInfo: +0x00 type, +0x18 flags, +0x19 flags byte
//     (bit1), +0x1C anim group. CAnimBlendAssociation:
//     +0x28 hierarchy*, +0x30 blend amount, +0x34 blend
//     delta, +0x46 flags uint16. CAnimBlock (stride 0x20): +0x10
//     loaded byte, +0x14 first anim index, +0x18 count.
//     CPad: +0x2A uint16, +0x110 DisablePlayerControls,
//     +0x134 LastTimeTouched. TheCamera: +0x43 byte, +0x5F
//     active cam, cams stride 0x228 (mode uint16 at
//     cam+0x186, front at cam+0x2E0/+0x2E4), +0x154 heading
//     float (INFERENSI). CPlayerInfo stride 0x1D8, first
//     field ped*. MobileSettings::settings +0x588 int.

#include "TaskSimplePlayerOnFoot.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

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

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

void* Intelligence(void* ped) { return At<void*>(ped, 0x538); }
void* TaskMgr(void* ped) {
    return static_cast<char*>(Intelligence(ped)) + 8;
}
void* PlayerData(void* ped) { return At<void*>(ped, 0x540); }
int32 WeaponType(void* ped) {
    return At<int32>(ped, 0x730 + At<int8>(ped, 0x8DC) * 0x20);
}
void* WeaponPtr(void* ped) {
    return static_cast<char*>(ped) + 0x730 +
           At<int8>(ped, 0x8DC) * 0x20;
}
const float* Pos(const void* ent) {
    void* matrix = At<void*>(ent, 0x18);
    return matrix ? &At<float>(matrix, 0x30)
                  : &At<float>(ent, 0x8);
}
int32 EntityType(const void* ent) {
    return At<uint8>(ent, 0x5A) & 7;
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskSimpleDtor(void* self) asm("_ZN11CTaskSimpleD2Ev");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAnimation(void* group, uint32 anim)
    asm("_ZN20CAnimBlendAssocGroup12GetAnimationEj");
void* ExtGetTaskSecondary(const void* mgr, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTask(void* mgr, void* task, int32 slot, bool flag)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void ExtSetTaskSecondary(void* mgr, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* ExtFindTaskByType(const void* mgr, int32 slot, int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
void* ExtFindActiveTaskByType(const void* mgr, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtGetActiveTask(const void* mgr)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* ExtGetTaskFighting(const void* intel)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* ExtGetTaskUseGun(const void* intel)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* ExtGetTaskHold(const void* intel, bool flag)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
void* ExtGetTaskThrow(const void* intel)
    asm("_ZNK16CPedIntelligence12GetTaskThrowEv");
void* ExtGetTaskDuck(const void* intel, bool flag)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
bool ExtTestForStealthKill(void* intel, void* ped, bool flag)
    asm("_ZN16CPedIntelligence18TestForStealthKillEP4CPedb");
void ExtSetTaskDuckSecondary(void* intel, uint16 length)
    asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");
void ExtClearTaskDuckSecondary(void* intel)
    asm("_ZN16CPedIntelligence22ClearTaskDuckSecondaryEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
int32 ExtGetWeaponSkill(void* ped) asm("_ZN4CPed14GetWeaponSkillEv");
void ExtSetWeaponLockOnTarget(void* ped, void* ent)
    asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
bool ExtWeaponIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
bool ExtWeaponFire(void* weapon, void* ped, const float* a,
                   const float* b, void* c, void* d, void* e)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
void ExtClearPlayerWeaponMode(void* camera)
    asm("_ZN7CCamera21ClearPlayerWeaponModeEv");
bool ExtUsing1stPerson(void* camera)
    asm("_ZN7CCamera24Using1stPersonWeaponModeEv");
bool ExtIsTargetingActive(void* camera)
    asm("_ZN7CCamera17IsTargetingActiveEv");
bool ExtIsTargetingActivePed(void* camera, void* ped)
    asm("_ZN7CCamera17IsTargetingActiveEP10CPlayerPed");
void ExtSetNewPlayerWeaponMode(void* camera, int16 a, int16 b,
                               int16 c)
    asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
void ExtUpdateAimingCoors(void* camera, const float* pos)
    asm("_ZN7CCamera17UpdateAimingCoorsERK7CVector");
void ExtClearCrossHair(int32 id)
    asm("_ZN14CWeaponEffects14ClearCrossHairEi");
int32 ExtGetInputType() asm("_ZN4CHID12GetInputTypeEv");
bool ExtHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool ExtIsLockOnMode() asm("_ZN14MobileSettings12IsLockOnModeEv");
bool ExtIsCoop() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
bool ExtUse2PlayerControls(void* ped)
    asm("_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed");
bool ExtAllowedDirection(void* ped, float x, float y, float z,
                         float angle)
    asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
float ExtGetRadianAngle(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
bool ExtCantSprintOn(void* infos, uint32 surface)
    asm("_ZN14SurfaceInfos_c12CantSprintOnEj");
float ExtGetStatValue(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtSetModelIsDeletable(int32 model)
    asm("_ZN10CStreaming19SetModelIsDeletableEi");
void* ExtGetFirstAssociation(void* clump)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump");
void* ExtGetNextAssociation(void* anim)
    asm("_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
bool ExtKickingWhenDown() asm("_ZN13CLocalisation15KickingWhenDownEv");
void ExtCheckHandsUp(void* player, void* ped)
    asm("_Z26CheckForTargetToPutHandsUpP10CPlayerPedP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

// CPad
int32 ExtPadWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int32 ExtPadWalkUpDown(void* pad) asm("_ZN4CPad16GetPedWalkUpDownEv");
bool ExtPadGetTarget(void* pad, bool flag)
    asm("_ZN4CPad9GetTargetEb");
bool ExtPadGetSprint(void* pad, int32 arg)
    asm("_ZN4CPad9GetSprintEi");
bool ExtPadGetBlock(void* pad) asm("_ZN4CPad8GetBlockEv");
bool ExtPadGetDuck(void* pad) asm("_ZN4CPad7GetDuckEv");
bool ExtPadGetWeapon(void* pad, void* ped, bool flag)
    asm("_ZN4CPad9GetWeaponEP4CPedb");
bool ExtPadWeaponJustDown(void* pad, void* ped, bool a, bool b)
    asm("_ZN4CPad14WeaponJustDownEP4CPedbb");
bool ExtPadMeleeAttackJustDown(void* pad)
    asm("_ZN4CPad19MeleeAttackJustDownEv");
bool ExtPadGetMeleeAttack(void* pad) asm("_ZN4CPad14GetMeleeAttackEv");
bool ExtPadDuckJustDown(void* pad, void* ped)
    asm("_ZN4CPad12DuckJustDownEP4CPed");
bool ExtPadJumpJustDown(void* pad) asm("_ZN4CPad12JumpJustDownEv");
bool ExtPadExitVehicleJustDown(void* pad, bool a, void* vehicle,
                               bool b, const float* pos)
    asm("_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector");
bool ExtPadGetEnterTargeting(void* pad)
    asm("_ZN4CPad17GetEnterTargetingEv");
bool ExtPadWeaponUsesTargeting(void* pad)
    asm("_ZN4CPad25WeaponUsesTargetingButtonEv");
float ExtPadAimWeaponLeftRight(void* pad, void* ped, bool* flag)
    asm("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
bool ExtPadShiftLeft(void* pad)
    asm("_ZN4CPad23ShiftTargetLeftJustDownEv");
bool ExtPadShiftRight(void* pad)
    asm("_ZN4CPad24ShiftTargetRightJustDownEv");

// CPlayerPed
void ExtClearWeaponTarget(void* ped)
    asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void ExtClear3rdPersonMouseTarget(void* ped)
    asm("_ZN10CPlayerPed25Clear3rdPersonMouseTargetEv");
void ExtCompute3rdPersonMouseTarget(void* ped, bool flag)
    asm("_ZN10CPlayerPed27Compute3rdPersonMouseTargetEb");
float ExtControlButtonSprint(void* ped, int32 type)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
bool ExtDoesTargetHaveToBeBroken(void* ped, void* ent, void* weapon)
    asm("_ZN10CPlayerPed24DoesTargetHaveToBeBrokenEP7CEntityP7CWeapon");
void ExtFindNextWeaponLockOnTarget(void* ped, void* ent, bool flag)
    asm("_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb");
void ExtFindWeaponLockOnTarget(void* ped)
    asm("_ZN10CPlayerPed22FindWeaponLockOnTargetEv");
void ExtHandleMeleeTargeting(void* ped)
    asm("_ZN10CPlayerPed20HandleMeleeTargetingEv");
bool ExtPedCanBeTargettedVehicleWise(void* ped)
    asm("_ZN10CPlayerPed28PedCanBeTargettedVehicleWiseEP4CPed");
void ExtPlayerHasJustAttacked(void* ped)
    asm("_ZN10CPlayerPed28PlayerHasJustAttackedSomeoneEv");
void ExtSetRealMoveAnim(void* ped)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");

// Tasks constructed / controlled
void ExtFightCtor(void* self, void* target, int32 command,
                  uint32 idlePeriod)
    asm("_ZN16CTaskSimpleFightC2EP7CEntityij");
bool ExtControlFight(void* self, void* target, int8 command)
    asm("_ZN16CTaskSimpleFight12ControlFightEP7CEntitya");
void ExtUseGunCtor(void* self, void* target, float x, float y,
                   float z, int8 command, int16 a, uint8 b)
    asm("_ZN17CTaskSimpleUseGunC2EP7CEntity7CVectorash");
void ExtControlGun(void* self, void* ped, void* target,
                   int8 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
void ExtControlGunMove(void* self, float* move)
    asm("_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D");
void ExtPlayerPassiveControlGun(void* self)
    asm("_ZN17CTaskSimpleUseGun23PlayerPassiveControlGunEv");
void ExtAbortIK(void* self, void* ped)
    asm("_ZN17CTaskSimpleUseGun7AbortIKEP4CPed");
bool ExtRequirePistolWhip(void* ped, void* ent)
    asm("_ZN17CTaskSimpleUseGun17RequirePistolWhipEP4CPedP7CEntity");
bool ExtCanPedDuck(void* ped) asm("_ZN15CTaskSimpleDuck10CanPedDuckEP4CPed");
void ExtControlDuckMove(void* self, float x, float y)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
void* ExtTestForClimb(void* ped, float* edge, float* heading,
                      uint8* surface, bool flag)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
void ExtJumpCtor(void* self, int32 type)
    asm("_ZN16CTaskComplexJumpC2Ei");
void ExtGogglesCtor(void* self) asm("_ZN22CTaskComplexUseGogglesC2Ev");
void ExtStealthKillCtor(void* self, bool flag, void* ped,
                        int32 group)
    asm("_ZN22CTaskSimpleStealthKillC2EbP4CPed12AssocGroupId");
void ExtThrowCtor(void* self, void* target, float x, float y,
                  float z)
    asm("_ZN26CTaskSimpleThrowProjectileC2EP7CEntity7CVector");
void ExtControlThrow(void* self, bool flag, void* target,
                     float* pos)
    asm("_ZN26CTaskSimpleThrowProjectile12ControlThrowEbP7CEntityP7CVector");

// Stealth-kill damage event chain
void ExtDamageCalcCtor(void* self, const void* ent, float damage,
                       int32 weapon, int32 piece, bool flag)
    asm("_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD2Ev");
void ExtComputeDamageResponse(void* self, void* ped, void* response,
                              bool flag)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtEventDamageCtor(void* self, void* ent, uint32 time,
                        int32 weapon, int32 piece, uint8 a, bool b,
                        bool c)
    asm("_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void ExtEventDamageDtor(void* self) asm("_ZN12CEventDamageD2Ev");
bool ExtEventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtReportCrime(int32 crime, void* ent, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void ExtAddAudioEvent(void* audio, int32 event)
    asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");

// IK look-at
bool ExtIKIsLooking(void* man, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void* ExtIKGetLookAtEntity(void* man, void* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtIKAbortLookAt(void* man, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtIKLookAt(void* man, const char* name, void* ped, void* ent,
                 int32 a, int32 b, void* pos, uint8 c, float d,
                 int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
struct Vec3 {
    float x, y, z;
};
Vec3 ExtMatrixMultiplyVec(const void* matrix, const float* vec)
    asm("_ZmlRK7CMatrixRK7CVector");

// Globals
extern uint8 g_useDataFence asm("UseDataFence");
extern char g_theCamera[] asm("TheCamera");
extern uint32 g_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char g_players[] asm("_ZN6CWorld7PlayersE");
extern void* g_animBlocks asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern void* g_animations asm("_ZN12CAnimManager14ms_aAnimationsE");
extern void* g_animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern int32 g_drawCrossHair asm("_ZN11CTheScripts14bDrawCrossHairE");
extern char g_surfaceInfos[] asm("g_surfaceInfos");
extern char g_mobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern int32 g_playerControlsCrane
    asm("_ZN6CRopes19PlayerControlsCraneE");
extern int32 g_currArea asm("_ZN5CGame8currAreaE");
extern char g_ikChainMan[] asm("g_ikChainMan");
extern float g_extinguisherAimAngle
    asm("_ZN7CWeapon24ms_fExtinguisherAimAngleE");
} // extern "C"

template <typename T>
void SaveValue(T value) {
    if (g_useDataFence)
        ExtAddDataFence();
    void* buffer = std::malloc(sizeof(T));
    *static_cast<T*>(buffer) = value;
    ExtSaveData(buffer, static_cast<int32>(sizeof(T)));
    std::free(buffer);
}

// Secondary task in slot 0, fetched fresh each time exactly
// like the original (it re-calls GetTaskSecondary instead of
// caching, TERAMATI throughout).
void* Secondary0(void* ped) {
    return ExtGetTaskSecondary(TaskMgr(ped), 0);
}
void ControlGunSecondary(void* ped, int8 command) {
    ExtControlGun(Secondary0(ped), ped, At<void*>(ped, 0x8E0),
                  command);
}
void* NewUseGunTask(void* ped, int8 command) {
    void* task = ExtTaskNew(0x58);
    ExtUseGunCtor(task, At<void*>(ped, 0x8E0), 0.0f, 0.0f, 0.0f,
                  command, 1, 0);
    return task;
}
} // namespace

float CTaskSimplePlayerOnFoot::FIGHTER_HEADING_CHANGE_RATE = -0.05f;
float CTaskSimplePlayerOnFoot::DUCK_HEADING_CHANGE_RATE = 0.05f;
float CTaskSimplePlayerOnFoot::SPRINT_THRESHOLD = 5.0f;
float CTaskSimplePlayerOnFoot::SPRINT_MAX = 11.0f;
float CTaskSimplePlayerOnFoot::SPRINT_TAPADD = 4.0f;
float CTaskSimplePlayerOnFoot::SPRINT_HOLDSUB = 0.7f;
float CTaskSimplePlayerOnFoot::SPRINT_RELEASESUB = 0.2f;

CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot() {
    // Base ctor + vtable store are compiler-emitted; the fields
    // at 0x10..0x2F are never written (quirk).
    m_nPlayerIdlesAnimBlock = ExtGetAnimBlockIndex("playidles");
    m_fControlSprint = 0.0f;
    m_lastLookAtEntity = nullptr;
    m_nLastFrameProcessed = g_frameCounter;
    m_nFightIdleMoveCount = 0;
}

CTaskSimplePlayerOnFoot::~CTaskSimplePlayerOnFoot() {}

CTask* CTaskSimplePlayerOnFoot::Clone() const {
    void* task = CTask::operator new(sizeof(*this));
    return ::new (task) CTaskSimplePlayerOnFoot();
}

int32 CTaskSimplePlayerOnFoot::GetTaskType() const {
    return 0;
}

void CTaskSimplePlayerOnFoot::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 0)
        ExtClassSerializeError(0, GetTaskType());
}

bool CTaskSimplePlayerOnFoot::MakeAbortable(CPed* pedPtr,
                                            int32 priority,
                                            const CEvent* event) {
    void* ped = pedPtr;
    if (priority == 1) {
        if (!Secondary0(ped))
            goto clear_target;
        if (event) {
            // CEvent vtable slot 3 (priority), slot 2 (type).
            if (VCall<int32>(event, 3) < 61)
                return false;
            if (VCall<int32>(event, 2) == 9) {
                void* secondary = Secondary0(ped);
                if (VCall<int32>(secondary, 5) != 1018 &&
                    !(At<uint8>(event, 0x2D) & 2))
                    goto clear_target;
                VCall<bool>(Secondary0(ped), 7, ped, 1, event);
                goto clear_target;
            }
        }
        if (!Secondary0(ped))
            goto clear_target;
        if (!VCall<bool>(Secondary0(ped), 7, ped, 1, event))
            return false;
        goto clear_target;
    }
    if (priority != 2)
        return false;
    At<int32>(PlayerData(ped), 0x20) = 0;
    ExtBlendAnimation(At<void*>(ped, 0x20),
                      At<int32>(ped, 0x630), 3, 1000.0f);
clear_target:
    if (!At<void*>(ped, 0x8E0)) {
        if (At<uint8>(PlayerData(ped), 0x48) & 8)
            goto check_event;
        if (!ExtUsing1stPerson(g_theCamera) || !event)
            return true;
    } else if (!event) {
        return true;
    }
check_event:
    if (VCall<int32>(event, 2) != 9 &&
        VCall<int32>(event, 2) != 66)
        return true;
    if (VCall<int32>(event, 2) == 9) {
        if ((!At<uint8>(event, 0x48) ||
             !At<uint8>(event, 0x0D)) &&
            !At<void*>(ped, 0x150) &&
            !(At<uint8>(event, 0x2D) & 2)) {
            int32 weapon = At<int32>(event, 0x24);
            if (weapon < 48 || weapon == 52)
                return true;
        }
    }
    ExtClearPlayerWeaponMode(g_theCamera);
    ExtClearCrossHair(At<int32>(ped, 0x720));
    ExtSetWeaponLockOnTarget(ped, nullptr);
    return true;
}

bool CTaskSimplePlayerOnFoot::ProcessPed(CPed* pedPtr) {
    void* ped = pedPtr;
    if (ExtGetPadFromPlayer(ped)) {
        bool fighter = At<int32>(ped, 0x550) > 3;
        if (WeaponType(ped) == 9 &&
            ExtGetTaskFighting(Intelligence(ped))) {
            fighter = At<int32>(ped, 0x550) > 3;
            void* fight = ExtGetTaskFighting(Intelligence(ped));
            fighter = fighter || At<int8>(fight, 0x39) == 4;
        }
        ExtSetMoveState(ped, 1);
        if (At<uint8>(ped, 0x587) & 4) {
            PlayerControlDucked(
                reinterpret_cast<CPlayerPed*>(ped));
        } else if (!(fighter ||
                     !ExtGetTaskFighting(Intelligence(ped)))) {
            PlayerControlFighter(
                reinterpret_cast<CPlayerPed*>(ped));
        } else if (ExtGetTaskUseGun(Intelligence(ped)) &&
                   At<void*>(ExtGetTaskUseGun(Intelligence(ped)),
                             0x48) &&
                   !(At<uint8>(
                         At<void*>(
                             ExtGetTaskUseGun(Intelligence(ped)),
                             0x48),
                         0x18) &
                     2)) {
            // Original passes the UseGun task as `this` here
            // (TERAMATI); PlayerControlZeldaWeapon never reads
            // `this`, so calling on `this` is equivalent.
            PlayerControlZeldaWeapon(
                reinterpret_cast<CPlayerPed*>(ped));
        } else {
            PlayerControlZelda(
                reinterpret_cast<CPlayerPed*>(ped), false);
        }
        ProcessPlayerWeapon(reinterpret_cast<CPlayerPed*>(ped));
    }
    m_nLastFrameProcessed = g_frameCounter;
    return false;
}

void CTaskSimplePlayerOnFoot::PlayIdleAnimations(
    CPlayerPed* pedPtr) {
    void* ped = pedPtr;
    void* pad = ExtGetPadFromPlayer(ped);
    static int32 timeLastIdlePlayed = 0;
    static int32 lastIdlePlayed = -1;
    // Two-player: both CPlayerInfo slots (stride 0x1D8) have
    // a ped.
    if (At<void*>(g_players, 0) && At<void*>(g_players, 0x1D8))
        return;
    uint32 now;
    uint32 last;
    if (At<uint8>(g_theCamera, 0x43) ||
        (At<uint64>(ped, 0x584) & 0x4000000) ||
        (At<uint64>(ped, 0x58C) & 0x200000000ULL) ||
        ExtGetTaskHold(Intelligence(ped), false) ||
        At<uint16>(pad, 0x110) || At<int32>(ped, 0x550) > 1 ||
        static_cast<uint32>(At<int32>(ped, 0x630) - 0x36) > 2) {
        now = g_timeMs;
        last = now;
        At<uint32>(pad, 0x134) = now;
    } else {
        now = g_timeMs;
        last = At<uint32>(pad, 0x134);
    }
    int32 elapsed = static_cast<int32>(now - last);
    int32 block = m_nPlayerIdlesAnimBlock;
    char* animBlock =
        static_cast<char*>(g_animBlocks) + block * 0x20;
    if (elapsed < 0x2711) {
        if (!At<uint8>(animBlock, 0x10))
            goto reset_timer;
        ExtSetModelIsDeletable(block + 0x63E7);
        for (void* anim =
                 ExtGetFirstAssociation(At<void*>(ped, 0x20));
             anim; anim = ExtGetNextAssociation(anim)) {
            if (At<uint8>(anim, 0x47) & 2)
                At<float>(anim, 0x34) = -0.5f;
        }
    reset_timer:
        timeLastIdlePlayed = 0;
        return;
    }
    ExtRequestModel(block + 0x63E7, 2);
    if (!At<uint8>(animBlock, 0x10))
        return;
    for (void* anim = ExtGetFirstAssociation(At<void*>(ped, 0x20));
         anim; anim = ExtGetNextAssociation(anim)) {
        int32 index = static_cast<int32>(
            (static_cast<char*>(At<void*>(anim, 0x28)) -
             static_cast<char*>(g_animations)) /
            0x28);
        if (At<int32>(animBlock, 0x14) <= index &&
            index < At<int32>(animBlock, 0x14) +
                        At<int32>(animBlock, 0x18))
            return;
    }
    if (At<uint8>(ped, 0x584) & 0xC)
        return;
    if (elapsed - timeLastIdlePlayed < 0x4E21)
        return;
    int32 idle;
    do {
        idle = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 4.0f);
    } while (idle == lastIdlePlayed);
    // aIdleAnims (0x760D68): {anim, group} pairs, TERAMATI.
    static const int32 aIdleAnims[4][2] = {
        {261, 49}, {262, 49}, {263, 49}, {264, 49}};
    void* anim = ExtBlendAnimation(At<void*>(ped, 0x20),
                                   aIdleAnims[idle][1],
                                   aIdleAnims[idle][0], 8.0f);
    At<uint16>(anim, 0x46) |= 0x200;
    timeLastIdlePlayed = elapsed;
    lastIdlePlayed = idle;
    if (ExtGetStatValue(0x12F) == 0.0f)
        return;
    if (g_timeMs < 0x124F81)
        return;
    ExtSay(ped, 0x150, 0, 0.2f, 0, 0, 0);
}

void CTaskSimplePlayerOnFoot::PlayerControlFighter(
    CPlayerPed* pedPtr) {
    void* ped = pedPtr;
    void* fight = ExtGetTaskFighting(Intelligence(ped));
    if (!fight)
        return;
    int32 weaponInfoType =
        At<int32>(ExtGetWeaponInfo(WeaponType(ped), 1), 0);
    void* pad = ExtGetPadFromPlayer(ped);
    float lr = static_cast<float>(
        static_cast<int16>(ExtPadWalkLeftRight(pad)));
    float ud = static_cast<float>(
        static_cast<int16>(ExtPadWalkUpDown(pad)));
    float x = lr * 0.0078125f;
    float y = ud * 0.0078125f;
    float mag = 0.0f;
    bool targeted = At<void*>(ped, 0x8E0) != nullptr;
    if (ExtUse2PlayerControls(ped)) {
        mag = std::sqrt(x * x + y * y);
        if (mag > 0.0f) {
            float angle = ExtLimitRadianAngle(
                ExtGetRadianAngle(0.0f, 0.0f, -x, y) -
                At<float>(g_theCamera, 0x154));
            float sinA = std::sin(angle);
            float cosA = std::cos(angle);
            x = 0.0f;
            y = 0.0f;
            if (ExtAllowedDirection(ped, -sinA, cosA, 0.0f,
                                    0.0f)) {
                float* m = &At<float>(At<void*>(ped, 0x18), 0);
                float dotX = cosA * m[1] + m[0] * -sinA;
                float dotY = cosA * m[5] + m[4] * -sinA;
                x = mag * dotX;
                y = -mag * dotY;
            }
        }
    } else if (targeted ||
               (ExtGetInputType() == 2 &&
                ExtPadGetTarget(pad, false))) {
        mag = std::sqrt(x * x + y * y);
        if (mag > 0.0f) {
            float capped = std::fmin(mag, 1.0f);
            float angle = ExtLimitRadianAngle(
                ExtGetRadianAngle(0.0f, 0.0f, -x, y) -
                At<float>(g_theCamera, 0x154));
            float sinA = std::sin(angle);
            float cosA = std::cos(angle);
            float* m = &At<float>(At<void*>(ped, 0x18), 0);
            float dotX = m[0] * sinA - cosA * m[1];
            float dotY = m[4] * sinA - cosA * m[5];
            x = capped * dotX;
            y = -capped * dotY;
        }
    }
    float rate = g_timeStep * 0.07f;
    if (targeted ||
        (ExtGetInputType() == 2 && ExtPadGetTarget(pad, false))) {
        void* data = PlayerData(ped);
        float curY = At<float>(data, 0x1C);
        float diffY = y - curY;
        At<float>(data, 0x1C) =
            std::fabs(diffY) > rate
                ? curY + (diffY > 0.0f ? rate : -rate)
                : y;
        float curX = At<float>(data, 0x18);
        float diffX = x - curX;
        At<float>(data, 0x18) =
            std::fabs(diffX) > rate
                ? curX + (diffX > 0.0f ? rate : -rate)
                : x;
        bool farFromTarget = false;
        if (At<void*>(ped, 0x8E0)) {
            const float* tp = Pos(At<void*>(ped, 0x8E0));
            const float* pp = Pos(ped);
            float dx = tp[0] - pp[0];
            float dy = tp[1] - pp[1];
            float dz = tp[2] - pp[2];
            farFromTarget = dx * dx + dy * dy + dz * dz > 16.0f;
        }
        if (!farFromTarget || At<int8>(fight, 0x3B) >= 11) {
            bool sprint = ExtPadGetSprint(pad, 0);
            if (weaponInfoType == 0 && !sprint) {
                float fy = At<float>(data, 0x1C);
                float fx = At<float>(data, 0x18);
                int8 command;
                if (fy == 0.0f || std::fabs(fy) <= std::fabs(fx)) {
                    if (fx == 0.0f)
                        return;
                    command = fx > 0.0f ? 6 : 4;
                } else {
                    command = fy >= 0.0f ? 5 : 3;
                }
                ExtControlFight(fight, nullptr, command);
                return;
            }
        }
        // Sprint / attack command.
        if (ExtPadGetSprint(pad, 0)) {
            ExtControlFight(fight, nullptr, 17);
        } else if (y < -0.5f) {
            ExtControlFight(fight, nullptr, 16);
        } else if (ExtPadGetBlock(pad)) {
            void* data = PlayerData(ped);
            float fy = At<float>(data, 0x1C);
            float fx = At<float>(data, 0x18);
            int8 command;
            if (fy == 0.0f || std::fabs(fy) <= std::fabs(fx)) {
                if (fx == 0.0f)
                    return;
                command = fx > 0.0f ? 6 : 4;
            } else {
                command = fy >= 0.0f ? 5 : 3;
            }
            ExtControlFight(fight, nullptr, command);
        } else {
            ExtControlFight(fight, nullptr, 15);
        }
        return;
    }
    // No target: heading from the stick, idle counter, then
    // sprint/duck/directional commands.
    float angle = ExtGetRadianAngle(0.0f, 0.0f, -lr, ud);
    float capped = std::fmin(std::sqrt(x * x + y * y), 1.0f);
    if (capped == 0.0f) {
        At<float>(PlayerData(ped), 0x18) = 0.0f;
        At<float>(PlayerData(ped), 0x1C) = 0.0f;
    } else if (y <= 0.0f) {
        void* data = PlayerData(ped);
        float cur = At<float>(data, 0x1C);
        float diff = -capped - cur;
        At<float>(data, 0x1C) =
            std::fabs(diff) > rate
                ? cur + (diff > 0.0f ? rate : -rate)
                : -capped;
        At<float>(data, 0x18) = 0.0f;
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
            angle - At<float>(g_theCamera, 0x154));
    }
    if (y > 0.0f || At<void*>(ped, 0x8E0) ||
        At<int8>(fight, 0x3B) > 10) {
        m_nFightIdleMoveCount = 0;
    } else if (capped == 0.0f) {
        m_nFightIdleMoveCount += static_cast<uint32>(
            g_timeStep / 50.0f * 1000.0f);
    }
    // capped != 0 and no reset condition: counter unchanged.
    if (!ExtPadGetSprint(pad, 0)) {
        bool duck = ExtPadGetDuck(pad);
        if (y <= 0.0f && weaponInfoType == 0 && !duck &&
            m_nFightIdleMoveCount <= 1999) {
            void* data = PlayerData(ped);
            float fy = At<float>(data, 0x1C);
            float fx = At<float>(data, 0x18);
            int8 command;
            if (fy == 0.0f || std::fabs(fy) <= std::fabs(fx)) {
                if (fx == 0.0f)
                    return;
                command = fx > 0.0f ? 6 : 4;
            } else {
                command = fy >= 0.0f ? 5 : 3;
            }
            ExtControlFight(fight, nullptr, command);
            return;
        }
    }
    ExtPadGetSprint(pad, 0); // result discarded (TERAMATI)
    int8 command = capped > 0.5f ? 16 : 15;
    if (ExtCanPedDuck(ped) && ExtPadDuckJustDown(pad, ped)) {
        ExtSetTaskDuckSecondary(Intelligence(ped), 0);
        command = 18;
    }
    ExtControlFight(fight, nullptr, command);
}

void CTaskSimplePlayerOnFoot::PlayerControlZeldaWeapon(
    CPlayerPed* pedPtr) {
    void* ped = pedPtr;
    void* useGun = ExtGetTaskUseGun(Intelligence(ped));
    if (!useGun || At<void*>(ped, 0x150))
        return;
    void* pad = ExtGetPadFromPlayer(ped);
    float move[2] = {0.0f, 0.0f};
    float x = 0.0f;
    float y = 0.0f;
    bool readStick = true;
    if (At<uint8>(At<void*>(useGun, 0x48), 0x18) & 4) {
        if (!ExtUse2PlayerControls(ped)) {
            // 1st-person or not, the stick is not read; the
            // move vector stays zero (TERAMATI).
            ExtUsing1stPerson(g_theCamera);
            readStick = false;
        }
    }
    if (readStick) {
        float lr = static_cast<float>(
            static_cast<int16>(ExtPadWalkLeftRight(pad)));
        float ud = static_cast<float>(
            static_cast<int16>(ExtPadWalkUpDown(pad)));
        move[0] = lr;
        move[1] = ud;
        x = lr * 0.0078125f;
        y = ud * 0.0078125f;
        move[0] = x;
        move[1] = y;
    }
    if (ExtUse2PlayerControls(ped)) {
        float mag = std::sqrt(x * x + y * y);
        if (mag > 0.0f) {
            float angle = ExtLimitRadianAngle(
                ExtGetRadianAngle(0.0f, 0.0f, -x, y) -
                At<float>(g_theCamera, 0x154));
            float sinA = std::sin(angle);
            float cosA = std::cos(angle);
            x = 0.0f;
            y = -sinA;
            if (At<void*>(ped, 0x8E0)) {
                float scale =
                    ExtAllowedDirection(ped, y, cosA, 0.0f, 0.0f)
                        ? mag
                        : 0.0f;
                float* m = &At<float>(At<void*>(ped, 0x18), 0);
                move[0] = scale * (m[0] * y + cosA * m[1]);
                y = -scale * (m[4] * y + cosA * m[5]);
                move[1] = y;
            } else {
                At<float>(ped, 0x6C8) = angle;
                float scale =
                    ExtAllowedDirection(ped, y, cosA, 0.0f, 0.0f)
                        ? mag
                        : 0.0f;
                move[0] = 0.0f;
                y = -scale;
                move[1] = y;
            }
        }
        if (At<void*>(ped, 0x8E0)) {
            const float* tp = Pos(At<void*>(ped, 0x8E0));
            const float* pp = Pos(ped);
            At<float>(ped, 0x6C8) =
                std::atan2(-(tp[0] - pp[0]), tp[1] - pp[1]);
        }
    }
    float mag = std::sqrt(x * x + y * y);
    if (mag > 1.0f) {
        move[0] = x / mag;
        move[1] = y / mag;
    }
    ExtControlGunMove(useGun, move);
    if (ExtCanPedDuck(ped) && ExtPadDuckJustDown(pad, ped))
        ExtSetTaskDuckSecondary(Intelligence(ped), 0);
}

void CTaskSimplePlayerOnFoot::PlayerControlDucked(
    CPlayerPed* pedPtr) {
    void* ped = pedPtr;
    void* duck = ExtGetTaskSecondary(TaskMgr(ped), 1);
    if (!duck)
        return;
    void* pad = ExtGetPadFromPlayer(ped);
    float x = static_cast<float>(
                  static_cast<int16>(ExtPadWalkLeftRight(pad))) *
              0.0078125f;
    float y = static_cast<float>(
                  static_cast<int16>(ExtPadWalkUpDown(pad))) *
              0.0078125f;
    float mag = 0.0f;
    if (!At<void*>(ped, 0x150))
        mag = std::fmin(std::sqrt(x * x + y * y), 1.0f);
    if (At<uint8>(duck, 0x28) || At<uint8>(duck, 0x29))
        return;
    float zero[3] = {0.0f, 0.0f, 0.0f};
    if (ExtPadDuckJustDown(pad, ped) || ExtPadJumpJustDown(pad) ||
        ExtPadExitVehicleJustDown(pad, false, nullptr, true,
                                  zero) ||
        !ExtCanPedDuck(ped)) {
        ExtClearTaskDuckSecondary(Intelligence(ped));
        void* useGun = ExtGetTaskUseGun(Intelligence(ped));
        if (useGun &&
            !(At<uint8>(At<void*>(useGun, 0x48), 0x18) & 2)) {
            if (mag > 0.5f) {
                void* anim = ExtBlendAnimation(
                    At<void*>(ped, 0x20), 0, 0x32, 4.0f);
                At<uint16>(anim, 0x46) |= 1;
                At<float>(PlayerData(ped), 0x20) = 1.0f;
                float move[2] = {1.0f, 0.0f};
                ExtControlGunMove(
                    ExtGetTaskUseGun(Intelligence(ped)), move);
            }
            return;
        }
        bool sprint = ExtPadGetSprint(pad, 0);
        int32 moveState;
        void* anim;
        if (mag > 0.5f && sprint) {
            anim = ExtBlendAnimation(At<void*>(ped, 0x20),
                                     At<int32>(ped, 0x630), 1,
                                     4.0f);
            moveState = 6;
        } else if (mag > 0.5f) {
            anim = ExtBlendAnimation(At<void*>(ped, 0x20),
                                     At<int32>(ped, 0x630), 0,
                                     4.0f);
            moveState = 4;
        } else {
            return;
        }
        At<uint16>(anim, 0x46) |= 1;
        At<float>(PlayerData(ped), 0x20) = 1.5f;
        At<int32>(ped, 0x6A4) = moveState;
        ExtSetMoveState(ped, moveState);
        return;
    }
    if (At<void*>(ped, 0x8E0) || ExtPadGetTarget(pad, false) ||
        (At<uint8>(PlayerData(ped), 0x48) & 8) ||
        ExtPadGetSprint(pad, 0)) {
        if (!ExtWeaponIsTypeMelee(WeaponPtr(ped))) {
            // Melee-weapon duck movement (0x65585C).
            if (ExtUse2PlayerControls(ped)) {
                float angle = ExtLimitRadianAngle(
                    ExtGetRadianAngle(0.0f, 0.0f, -x, y) -
                    At<float>(g_theCamera, 0x154));
                float sinA = std::sin(angle);
                float cosA = std::cos(angle);
                float scale =
                    ExtAllowedDirection(ped, -sinA, cosA, 0.0f,
                                        0.0f)
                        ? mag
                        : 0.0f;
                float* m = &At<float>(At<void*>(ped, 0x18), 0);
                float dotX = m[0] * sinA - cosA * m[1];
                float dotY = m[4] * sinA - cosA * m[5];
                float heading = angle;
                if (At<void*>(ped, 0x8E0)) {
                    const float* tp = Pos(At<void*>(ped, 0x8E0));
                    const float* pp = Pos(ped);
                    heading = std::atan2(-(tp[0] - pp[0]),
                                         tp[1] - pp[1]);
                }
                At<float>(ped, 0x6C8) = heading;
                ExtControlDuckMove(duck, scale * dotX,
                                   -scale * dotY);
            } else {
                ExtControlDuckMove(duck, x, y);
            }
            At<float>(PlayerData(ped), 0x20) = 0.0f;
            return;
        }
    }
    if (mag > 0.0f) {
        float angle = ExtLimitRadianAngle(
            ExtGetRadianAngle(0.0f, 0.0f, -x, y) -
            At<float>(g_theCamera, 0x154));
        At<float>(ped, 0x6C8) = angle;
        if (!ExtAllowedDirection(ped, -std::sin(angle),
                                 std::cos(angle), 0.0f, 0.0f))
            mag = 0.0f;
    }
    At<float>(PlayerData(ped), 0x20) = mag;
    ExtControlDuckMove(duck, 0.0f, -mag);
}

void CTaskSimplePlayerOnFoot::PlayerControlZelda(
    CPlayerPed* pedPtr, bool flag) {
    void* ped = pedPtr;
    At<uint64>(PlayerData(ped), 0x18) = 0;
    void* pad = ExtGetPadFromPlayer(ped);
    float lr = 0.0f;
    float ud = 0.0f;
    float mag = 0.0f;
    if (!At<void*>(ped, 0x150)) {
        lr = static_cast<float>(
            static_cast<int16>(ExtPadWalkLeftRight(pad)));
        ud = static_cast<float>(
            static_cast<int16>(ExtPadWalkUpDown(pad)));
        mag = std::sqrt(lr * lr + ud * ud) / 60.0f;
    }
    if (At<uint16>(pad, 0x2A) && mag > 1.0f)
        mag = 1.0f;
    if (mag > 0.0f) {
        float angle = ExtLimitRadianAngle(
            ExtGetRadianAngle(0.0f, 0.0f, -lr, ud) -
            At<float>(g_theCamera, 0x154));
        At<float>(ped, 0x6C8) = angle;
        if (ExtAllowedDirection(ped, -std::sin(angle),
                                std::cos(angle), 0.0f, 0.0f)) {
            float rate = g_timeStep * 0.07f;
            float cur = At<float>(PlayerData(ped), 0x20);
            float diff = mag - cur;
            At<float>(PlayerData(ped), 0x20) =
                diff > rate ? cur + rate
                : diff < -rate ? cur - rate
                               : mag;
        } else {
            At<float>(PlayerData(ped), 0x20) = 0.0f;
        }
    } else {
        At<float>(PlayerData(ped), 0x20) = 0.0f;
    }
    void* weaponInfo = ExtGetWeaponInfo(WeaponType(ped), 1);
    bool skipSprint = (At<uint8>(weaponInfo, 0x19) & 2) != 0;
    if (!skipSprint && At<void*>(ped, 0x6D8) &&
        (At<int32>(At<void*>(ped, 0x6D8), 0x64) & 0xC) == 4)
        skipSprint = true;
    if (!skipSprint) {
        void* hold = ExtGetTaskHold(Intelligence(ped), false);
        if (hold && At<void*>(ExtGetTaskHold(Intelligence(ped),
                                             false),
                              0x50))
            skipSprint = true;
    }
    if (!skipSprint) {
        if (At<uint8>(PlayerData(ped), 0xA0)) {
            if (ExtPadGetSprint(pad, 0))
                ExtSetMoveState(ped, 6);
        } else if (!ExtCantSprintOn(g_surfaceInfos,
                                    At<uint8>(ped, 0xEA))) {
            char* group = static_cast<char*>(g_animAssocGroups) +
                          At<int32>(ped, 0x630) * 0x20;
            void* anim1 = ExtGetAnimation(group, 1);
            void* anim2 = ExtGetAnimation(group, 2);
            if (At<void*>(anim1, 0x18) == At<void*>(anim2, 0x18)) {
                if (ExtPadGetSprint(pad, 0))
                    ExtSetMoveState(ped, 6);
            } else if (ExtControlButtonSprint(ped, 0) >= 1.0f) {
                ExtSetMoveState(ped, 7);
            }
        } else if (ExtPadGetSprint(pad, 0)) {
            ExtSetMoveState(ped, 6);
        }
    }
    ExtSetRealMoveAnim(ped);
    ExtGetAssociation(At<void*>(ped, 0x20), 11);
    ExtGetAssociation(At<void*>(ped, 0x20), 12);
    if (ExtCanPedDuck(ped) && !flag &&
        ExtPadDuckJustDown(pad, ped))
        ExtSetTaskDuckSecondary(Intelligence(ped), 0);
    if (!flag && !(At<uint8>(ped, 0x585) & 2) &&
        !(At<uint8>(ExtGetWeaponInfo(WeaponType(ped), 1), 0x19) &
          2) &&
        ExtPadJumpJustDown(pad) && !ExtPadGetTarget(pad, false) &&
        !At<void*>(ped, 0x150)) {
        uint16 camMode = At<uint16>(
            g_theCamera + At<uint8>(g_theCamera, 0x5F) * 0x228,
            0x186);
        bool allowedMode =
            camMode <= 0x33 &&
            ((1ULL << camMode) & 0x0008600418000180ULL) != 0;
        if (!allowedMode) {
            ExtClearWeaponTarget(ped);
            void* active = ExtGetActiveTask(TaskMgr(ped));
            if (!active || VCall<int32>(active, 5) != 0xD3) {
                void* task = ExtTaskNew(0x20);
                ExtJumpCtor(task, 0);
                ExtSetTask(TaskMgr(ped), task, 3, false);
            }
        }
    }
    void* found = ExtFindTaskByType(TaskMgr(ped), 3, 0x640);
    bool hasTask = found && VCall<int32>(found, 5) == 0x640;
    if (g_currArea == 0 && ExtPadGetSprint(pad, 0) && !hasTask &&
        At<int32>(g_mobileSettings, 0x588) != 0) {
        m_pClimbEnt = static_cast<CEntity*>(ExtTestForClimb(
            ped, &m_vecEdge.x, &m_fEdgeHeading,
            &m_nEdgeSurfaceType, true));
        if (m_pClimbEnt) {
            float heading;
            if (At<void*>(ped, 0x18)) {
                float* m = &At<float>(At<void*>(ped, 0x18), 0);
                heading = std::atan2(-m[4], m[5]);
            } else {
                heading = At<float>(ped, 0x14);
            }
            if (heading > m_fEdgeHeading - 0.75f &&
                heading < m_fEdgeHeading + 0.75f) {
                void* task = ExtTaskNew(0x20);
                ExtJumpCtor(task, 0);
                ExtSetTask(TaskMgr(ped), task, 3, false);
            }
        }
    }
    PlayIdleAnimations(pedPtr);
    At<int32>(ped, 0x698) |= 8;
}

void CTaskSimplePlayerOnFoot::ProcessPlayerWeapon(
    CPlayerPed* pedPtr) {
    void* ped = pedPtr;
    if (g_drawCrossHair == 2)
        return;
    void* pad = ExtGetPadFromPlayer(ped);
    int32 weaponType = WeaponType(ped);
    void* weaponInfo =
        ExtGetWeaponInfo(weaponType, ExtGetWeaponSkill(ped));
    void* lockOn = At<void*>(ped, 0x8E0);
    void* second = At<void*>(ped, 0x8E8);
    void* targetPed = nullptr;
    void* targetVehicle = nullptr;
    void* targetVehicle2 = nullptr;
    if (lockOn && EntityType(lockOn) == 3)
        targetPed = lockOn;
    if (second && EntityType(second) == 3)
        targetPed = second;
    if (lockOn && EntityType(lockOn) == 2)
        targetVehicle = lockOn;
    if (second && EntityType(second) == 2)
        targetVehicle = second;
    targetVehicle2 = targetVehicle;
    int32 command = 0;
    void* anim = nullptr;
    bool hasTargetPed = false;

    if ((At<uint8>(PlayerData(ped), 0x48) & 4) && !lockOn) {
        ExtClearPlayerWeaponMode(g_theCamera);
        ExtClearCrossHair(At<int32>(ped, 0x720));
    }
    At<uint8>(ped, 0x8DE) =
        (At<int32>(weaponInfo, 0x18) & 1) ? 0x5F : 0x64;
    if (ExtPadWeaponJustDown(pad, ped, true, false)) {
        if (!targetPed &&
            !(ExtGetInputType() == 2 && At<void*>(ped, 0x988)))
            goto check_attacked;
        ExtPlayerHasJustAttacked(ped);
        if (!At<void*>(ped, 0x900) &&
            (weaponType == 0x21 ||
             (At<int32>(weaponInfo, 0x18) & 4))) {
            if (!ExtUsing1stPerson(g_theCamera))
                goto enter_targeting;
            goto first_person;
        }
        goto check_weapon36;
    }
check_attacked:
    if (!At<void*>(ped, 0x900) &&
        (weaponType == 0x21 || (At<int32>(weaponInfo, 0x18) & 4))) {
        if (!ExtUsing1stPerson(g_theCamera))
            goto enter_targeting;
    first_person:
        if (ExtUsing1stPerson(g_theCamera))
            goto check_weapon36;
        // Original passes TheCamera as `this` here (TERAMATI);
        // WeaponUsesTargetingButton does not read it
        // (INFERENSI), so pad is equivalent.
        if (!ExtPadWeaponUsesTargeting(pad))
            goto check_weapon36;
        if (ExtGetTaskUseGun(Intelligence(ped)))
            ExtPlayerPassiveControlGun(
                ExtGetTaskUseGun(Intelligence(ped)));
        At<uint16>(PlayerData(ped), 0x48) &=
            static_cast<uint16>(~4);
        return;
    }
check_weapon36:
    if (weaponType == 0x24 && !ExtPadGetTarget(pad, false)) {
        At<int32>(PlayerData(ped), 0xB0) = 0;
        At<uint64>(PlayerData(ped), 0xB8) = 0;
    }
    switch (At<int32>(weaponInfo, 0)) {
    case 5: {
        if (!ExtPadWeaponJustDown(pad, ped, false, true))
            goto after_weapon;
        int32 type = WeaponType(ped);
        if (static_cast<uint32>(type - 0x2C) < 2) {
            if (At<void*>(Intelligence(ped), 0x20))
                goto after_weapon;
            void* task = ExtTaskNew(0x18);
            ExtGogglesCtor(task);
            ExtSetTask(TaskMgr(ped), task, 3, false);
            At<uint8>(PlayerData(ped), 0xA1) = 1;
            goto after_weapon;
        }
        if (type == 0x28) {
            const float* pos = Pos(ped);
            ExtWeaponFire(WeaponPtr(ped), ped, pos, pos, nullptr,
                          nullptr, nullptr);
        }
        goto after_weapon;
    }
    case 0: {
        if (!targetPed) {
            if (!ExtPadGetTarget(pad, false) && !Secondary0(ped))
                goto no_secondary_melee;
            if (ExtGetInputType() == 2) {
                targetPed = At<void*>(ped, 0x988);
                if (!targetPed) {
                    hasTargetPed = false;
                    goto stealth_anim;
                }
            } else {
                hasTargetPed = false;
                targetPed = nullptr;
                goto stealth_anim;
            }
        }
        hasTargetPed = targetPed != nullptr;
        if (At<float>(PlayerData(ped), 0x20) >= 1.9f ||
            At<int32>(ped, 0x550) == 7 || Secondary0(ped) ||
            !At<int32>(weaponInfo, 0x1C))
            goto stealth_anim;
        {
            char* group = static_cast<char*>(g_animAssocGroups) +
                          At<int32>(weaponInfo, 0x1C) * 0x20;
            void* block = At<void*>(group, 0);
            if (!block || !At<uint8>(block, 0x10))
                goto stealth_anim;
        }
        if (!ExtTestForStealthKill(Intelligence(ped), targetPed,
                                   false))
            goto stealth_anim;
        if (At<uint8>(ped, 0x587) & 4)
            goto duck_stealth;
        anim = nullptr;
        goto stealth_melee;
    }
    default:
        break;
    }
    if (At<int32>(ped, 0x550) != 7 &&
        At<uint8>(PlayerData(ped), 0x2C) ==
            At<uint8>(ped, 0x8DC) &&
        ExtPadGetWeapon(pad, ped, true)) {
        switch (At<int32>(weaponInfo, 0)) {
        case 1:
        case 3:
            if (!ExtRequirePistolWhip(ped, At<void*>(ped, 0x8E0)))
                goto pistol_whip_check;
            command = 5;
            goto control_or_create_gun;
        case 2: {
            int32 type = WeaponType(ped);
            if (static_cast<uint32>(type - 0x23) > 1)
                goto throw_create;
            command =
                At<int32>(WeaponPtr(ped), 0x4) != 2 ? 2 : 1;
            if (!Secondary0(ped))
                goto create_gun;
            if (VCall<int32>(Secondary0(ped), 5) != 0x3F9)
                goto abort_secondary;
            if (ExtGetTaskUseGun(Intelligence(ped)))
                ControlGunSecondary(
                    ped, static_cast<int8>(command));
            goto after_weapon;
        }
        case 4: {
            uint16 camMode = At<uint16>(
                g_theCamera + At<uint8>(g_theCamera, 0x5F) * 0x228,
                0x186);
            if (camMode != 0x2E)
                goto after_weapon;
            if (g_timeMs <=
                static_cast<uint32>(At<int32>(WeaponPtr(ped),
                                              0x10)))
                goto after_weapon;
            float vec[3] = {0.0f, 0.0f, 0.6f};
            Vec3 out = ExtMatrixMultiplyVec(
                At<void*>(ped, 0x18), vec);
            float firePos[3] = {out.x, out.y, out.z};
            ExtWeaponFire(WeaponPtr(ped), ped, firePos, firePos,
                          nullptr, nullptr, nullptr);
            goto after_weapon;
        }
        default:
            goto after_weapon;
        }
    }
    if (ExtGetTaskThrow(Intelligence(ped)))
        ExtControlThrow(Secondary0(ped), true, nullptr, nullptr);
    goto after_weapon;

pistol_whip_check:
    if (At<int32>(WeaponPtr(ped), 0x4) == 2) {
        if (!ExtPadGetTarget(pad, false) &&
            !At<void*>(ped, 0x8E0) &&
            !(At<uint8>(PlayerData(ped), 0x48) & 8))
            goto after_weapon;
        command = 1;
    } else {
        command = 2;
    }
control_or_create_gun:
    if (Secondary0(ped)) {
        if (VCall<int32>(Secondary0(ped), 5) == 0x3F9) {
            if (ExtGetTaskUseGun(Intelligence(ped)))
                ControlGunSecondary(
                    ped, static_cast<int8>(command));
        } else {
            VCall<bool>(Secondary0(ped), 7, ped, 1, nullptr);
        }
    } else {
        void* task =
            NewUseGunTask(ped, static_cast<int8>(command));
        ExtSetTaskSecondary(TaskMgr(ped), task, 0);
        At<float>(PlayerData(ped), 0x38) = 0.0f;
    }
    if (!ExtPadGetTarget(pad, false) && WeaponType(ped) == 0x2A)
        At<float>(PlayerData(ped), 0x68) =
            -g_extinguisherAimAngle;
    goto after_weapon;

create_gun: {
    void* task = NewUseGunTask(ped, static_cast<int8>(command));
    ExtSetTaskSecondary(TaskMgr(ped), task, 0);
    goto after_weapon;
}
abort_secondary:
    VCall<bool>(Secondary0(ped), 7, ped, 1, nullptr);
    goto after_weapon;

throw_create:
    if (!Secondary0(ped) &&
        ExtPadWeaponJustDown(pad, ped, true, true)) {
        void* task = ExtTaskNew(0x38);
        ExtThrowCtor(task, nullptr, 0.0f, 0.0f, 0.0f);
        ExtSetTaskSecondary(TaskMgr(ped), task, 0);
        goto after_weapon;
    }
    if (Secondary0(ped) &&
        VCall<int32>(Secondary0(ped), 5) != 0x3FA)
        goto abort_secondary;
    if (ExtGetTaskThrow(Intelligence(ped))) {
        void* throwTask = Secondary0(ped);
        bool justDown = ExtPadWeaponJustDown(pad, ped, true, true);
        ExtControlThrow(throwTask, !justDown, nullptr, nullptr);
    }
    goto after_weapon;

stealth_anim:
    anim = ExtGetAssociation(At<void*>(ped, 0x20), 0x15B);
    if (anim)
        At<float>(anim, 0x30) = -2.0f;
stealth_melee: {
    int32 melee = ExtPadMeleeAttackJustDown(pad) & 0xFF;
    if (anim && melee && At<float>(anim, 0x30) > 0.5f &&
        hasTargetPed &&
        ExtTestForStealthKill(Intelligence(ped), targetPed,
                              true)) {
        void* task = ExtTaskNew(0x38);
        ExtStealthKillCtor(task, true, targetPed,
                           At<int32>(weaponInfo, 0x1C));
        ExtSetTask(TaskMgr(ped), task, 3, false);
        alignas(8) char calc[0x50];
        alignas(8) char event[0x50];
        ExtDamageCalcCtor(calc, ped, 0.0f, WeaponType(ped), 3,
                          false);
        ExtEventDamageCtor(
            event, ped, g_timeMs, WeaponType(ped), 3, 0, false,
            (At<uint64>(targetPed, 0x584) >> 8) & 1);
        if (ExtEventDamageAffectsPed(event, targetPed)) {
            ExtComputeDamageResponse(calc, targetPed,
                                     event + 0x40, false);
            ExtEventGroupAdd(
                static_cast<char*>(Intelligence(targetPed)) +
                    0xC8,
                event, false);
            ExtReportCrime(0x12, targetPed, ped);
            ExtAddAudioEvent(
                static_cast<char*>(ped) + 0x470, 0x9C);
        }
        ExtClearWeaponTarget(ped);
        ExtEventDamageDtor(event);
        ExtDamageCalcDtor(calc);
        goto after_weapon;
    }
    if (melee == 1) {
        command = 11;
    } else if (melee == 2) {
        void* info = ExtGetWeaponInfo(WeaponType(ped), 1);
        command = (At<uint8>(info, 0x19) & 2) ? 11 : 12;
    } else if (ExtPadGetBlock(pad)) {
        command = 2;
    } else {
        bool attack = ExtPadGetMeleeAttack(pad);
        if (weaponType != 9 || !attack || !Secondary0(ped))
            goto fight_idle;
        command = 11;
    }
    goto fight_control;
}

no_secondary_melee: {
    void* active = ExtFindActiveTaskByType(TaskMgr(ped), 0x133);
    command = 0;
    if (!ExtUsing1stPerson(g_theCamera) && !active &&
        !g_playerControlsCrane) {
        if (ExtPadMeleeAttackJustDown(pad) & 0xFF)
            command = ExtHIDIsPressed(0x24, nullptr) ? 12 : 11;
    }
    if (ExtPadGetBlock(pad))
        command = 2;
    anim = ExtGetAssociation(At<void*>(ped, 0x20), 0x15B);
    if (anim)
        At<float>(anim, 0x30) = -2.0f;
    targetPed = nullptr;
    if (command & 0xFF)
        goto fight_control;
    goto fight_idle;
}

fight_control:
    if (Secondary0(ped)) {
        if (ExtGetTaskFighting(Intelligence(ped)))
            ExtControlFight(Secondary0(ped),
                            At<void*>(ped, 0x8E0),
                            static_cast<int8>(command));
    } else {
        void* task = ExtTaskNew(0x40);
        ExtFightCtor(task, At<void*>(ped, 0x8E0),
                     static_cast<int8>(command), 2000);
        ExtSetTaskSecondary(TaskMgr(ped), task, 0);
    }
    goto after_weapon;

fight_idle:
    if (ExtGetTaskFighting(Intelligence(ped))) {
        void* fight = Secondary0(ped);
        if (At<int32>(ped, 0x550) == 1 &&
            ExtPadGetSprint(pad, 0)) {
            ExtControlFight(fight, At<void*>(ped, 0x8E0), 15);
        } else if (At<uint8>(PlayerData(ped), 0x2C) ==
                   At<uint8>(ped, 0x8DC)) {
            ExtControlFight(fight, At<void*>(ped, 0x8E0), 0);
        } else {
            ExtControlFight(fight, At<void*>(ped, 0x8E0), 1);
        }
    }
    goto after_weapon;

duck_stealth:
    if (!ExtGetTaskDuck(Intelligence(ped), true))
        goto duck_blend;
    {
        void* duck = ExtGetTaskDuck(Intelligence(ped), true);
        if (At<float>(duck, 0x2C) == 0.0f &&
            At<float>(duck, 0x30) == 0.0f) {
            if (At<void*>(duck, 0x18) &&
                At<float>(At<void*>(duck, 0x18), 0x30) >= 1.0f &&
                !At<uint8>(duck, 0x29) &&
                At<int16>(duck, 0x16) < 1)
                goto duck_blend;
            anim = ExtGetFirstAssociation(At<void*>(ped, 0x20));
            goto stealth_melee;
        }
        anim = ExtGetFirstAssociation(At<void*>(ped, 0x20));
        goto stealth_melee;
    }
duck_blend:
    anim = ExtBlendAnimation(At<void*>(ped, 0x20),
                             At<int32>(weaponInfo, 0x1C), 0x15B,
                             8.0f);
    goto stealth_melee;

enter_targeting:
    if (!ExtPadGetEnterTargeting(pad)) {
        if (!ExtPadGetTarget(pad, false))
            goto first_person;
        if (m_nLastFrameProcessed >= g_frameCounter - 1)
            goto first_person;
    }
    switch (weaponType) {
    case 0x22:
        ExtSetNewPlayerWeaponMode(g_theCamera, 7, 0, 0);
        break;
    case 0x23:
        ExtSetNewPlayerWeaponMode(g_theCamera, 8, 0, 0);
        break;
    case 0x24:
        At<uint64>(PlayerData(ped), 0xB8) = 0;
        At<uint32>(PlayerData(ped), 0xB0) = g_timeMs;
        ExtSetNewPlayerWeaponMode(g_theCamera, 0x33, 0, 0);
        break;
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
        ExtSetNewPlayerWeaponMode(g_theCamera, 0x22, 0, 0);
        break;
    case 0x2B:
        ExtSetNewPlayerWeaponMode(g_theCamera, 0x2E, 0, 0);
        break;
    default:
        goto check_weapon36;
    }
    ExtSetPedState(ped, 12);
    return;

after_weapon:
    if (At<int32>(WeaponPtr(ped), 0x4) == 2 &&
        (At<uint8>(weaponInfo, 0x19) & 0x10)) {
        if (!ExtGetTaskUseGun(Intelligence(ped)))
            goto duck_gun_anim;
        ControlGunSecondary(ped, 4);
    }
melee_check:
    if (!At<void*>(ped, 0x8E0) &&
        ExtHIDIsPressed(0x24, nullptr))
        ExtHandleMeleeTargeting(ped);
    if (At<void*>(ped, 0x900) &&
        (weaponType == 0x21 ||
         (At<int32>(weaponInfo, 0x18) & 4)))
        goto chosen_weapon;
    if (At<uint8>(PlayerData(ped), 0x2C) !=
            At<uint8>(ped, 0x8DC) ||
        At<int32>(ped, 0x550) == 7 ||
        At<int32>(weaponInfo, 0) == 2 || weaponType > 0x2D ||
        !((1ULL << weaponType) & 0x310000000000ULL))
        goto targeting;
    goto chosen_weapon;
chosen_weapon:
    if (At<uint8>(PlayerData(ped), 0x2C) ==
            At<uint8>(ped, 0x8DC) &&
        At<int32>(ped, 0x550) != 7 &&
        ExtUsing1stPerson(g_theCamera) &&
        (ExtIsTargetingActive(g_theCamera) ||
         At<void*>(ped, 0x150))) {
        if (!Secondary0(ped)) {
            void* task = NewUseGunTask(ped, 1);
            ExtSetTaskSecondary(TaskMgr(ped), task, 0);
        } else if (ExtGetTaskUseGun(Intelligence(ped))) {
            ControlGunSecondary(ped, 1);
        }
        goto look_at;
    }
    if (!At<void*>(ped, 0x8E0) &&
        !(At<uint8>(PlayerData(ped), 0x48) & 8)) {
        goto use_gun_passive;
    }
    if (ExtGetTaskFighting(Intelligence(ped))) {
        void* fight = ExtGetTaskFighting(Intelligence(ped));
        int8 fightCommand =
            At<float>(PlayerData(ped), 0x1C) < -0.5f ? 16 : 15;
        ExtControlFight(fight, nullptr, fightCommand);
    }
use_gun_passive:
    if (ExtGetTaskUseGun(Intelligence(ped))) {
        if (ExtPadGetWeapon(pad, ped, false)) {
            ExtPlayerPassiveControlGun(
                ExtGetTaskUseGun(Intelligence(ped)));
            if (At<uint8>(weaponInfo, 0x18) & 2)
                goto abort_ik;
            goto cam_heading;
        }
        int32 ud;
        int32 lr;
        bool passive;
        lr = 0;
        passive = false;
        ud = static_cast<int16>(ExtPadWalkUpDown(pad));
        if (ud <= 50) {
            ud = static_cast<int16>(ExtPadWalkUpDown(pad));
            if (ud >= -50) {
                lr = static_cast<int16>(ExtPadWalkLeftRight(pad));
                if (lr <= 50) {
                    lr = static_cast<int16>(
                        ExtPadWalkLeftRight(pad));
                    passive = lr > -51;
                }
            }
        }
        if (passive) {
            ExtPlayerPassiveControlGun(
                ExtGetTaskUseGun(Intelligence(ped)));
            if (At<uint8>(weaponInfo, 0x18) & 2)
                goto abort_ik;
        } else {
            ControlGunSecondary(ped, 7);
            if (!(At<uint8>(weaponInfo, 0x18) & 2))
                goto cam_heading;
            goto abort_ik;
        }
    cam_heading: {
        uint16 camMode = At<uint16>(
            g_theCamera + At<uint8>(g_theCamera, 0x5F) * 0x228,
            0x186);
        if (camMode == 4) {
            char* cam = g_theCamera +
                        At<uint8>(g_theCamera, 0x5F) * 0x228;
            At<float>(ped, 0x6C8) =
                std::atan2(-At<float>(cam, 0x2E0),
                           At<float>(cam, 0x2E4));
        }
    }
    abort_ik:
        if (At<void*>(ped, 0x8E0) ||
            (At<uint8>(PlayerData(ped), 0x48) & 8))
            ExtAbortIK(ExtGetTaskUseGun(Intelligence(ped)), ped);
    }
    if (At<void*>(ped, 0x8E0))
        ExtClearWeaponTarget(ped);
    ExtClear3rdPersonMouseTarget(ped);
    At<uint16>(PlayerData(ped), 0x48) &=
        static_cast<uint16>(~8);
    goto look_at;

duck_gun_anim:
    if (At<uint8>(ped, 0x587) & 4) {
        if ((At<int32>(weaponInfo, 0x18) & 0x3000) ==
            0x3000) {
            // fallthrough to blend below via duck check
        } else {
            goto after_weapon_resume;
        }
        void* duck = ExtGetTaskDuck(Intelligence(ped), true);
        if (!duck)
            goto after_weapon_resume;
        duck = ExtGetTaskDuck(Intelligence(ped), true);
        if (At<float>(duck, 0x2C) != 0.0f ||
            At<float>(duck, 0x30) != 0.0f ||
            !At<void*>(duck, 0x18) ||
            At<float>(At<void*>(duck, 0x18), 0x30) < 1.0f ||
            At<uint8>(duck, 0x29) || At<int16>(duck, 0x16) > 0)
            goto after_weapon_resume;
        int32 animId = (At<int32>(weaponInfo, 0x18) & 0x2000)
                           ? ((At<int32>(weaponInfo, 0x18) &
                               0x1000)
                                  ? 0xE3
                                  : 0)
                           : 0;
        if (ExtGetAssociation(At<void*>(ped, 0x20), animId))
            goto after_weapon_resume;
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          At<int32>(weaponInfo, 0x1C), animId,
                          4.0f);
        goto after_weapon_resume;
    }
    {
        int32 animId =
            (At<int32>(weaponInfo, 0x18) & 0x1000) ? 0xE2 : 0;
        if (ExtGetAssociation(At<void*>(ped, 0x20), animId))
            goto after_weapon_resume;
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          At<int32>(weaponInfo, 0x1C), animId,
                          4.0f);
    }
after_weapon_resume:
    goto melee_check;

targeting:
    if (ExtUsing1stPerson(g_theCamera))
        goto chosen_weapon;
    if (!ExtIsTargetingActivePed(g_theCamera, ped)) {
        if (weaponType != 4 && At<int32>(weaponInfo, 0) == 0)
            goto chosen_weapon;
        if (!ExtPadGetEnterTargeting(pad))
            goto chosen_weapon;
    }
    ExtCheckHandsUp(ped, targetPed);
    if (targetPed &&
        ExtDoesTargetHaveToBeBroken(ped, targetPed,
                                    WeaponPtr(ped)))
        goto break_target;
    if (targetVehicle2 &&
        ExtDoesTargetHaveToBeBroken(ped, targetVehicle,
                                    WeaponPtr(ped)))
        goto break_target;
    if (At<uint8>(ped, 0x584) & 0x40)
        goto lock_on_shift;
    {
        void* info = ExtGetWeaponInfo(WeaponType(ped),
                                      ExtGetWeaponSkill(ped));
        if (At<uint8>(info, 0x18) & 1)
            goto lock_on_shift;
    }
break_target:
    ExtClearWeaponTarget(ped);
    ExtFindWeaponLockOnTarget(ped);
lock_on_shift:
    if (weaponType > 0x26 ||
        !((1ULL << weaponType) & 0x6200000000ULL)) {
        if (ExtIsLockOnMode()) {
            if (targetVehicle2 || targetPed)
                goto aim_shift;
            goto find_lock_on;
        }
        ExtGetInputType();
        if (targetVehicle2 || targetPed)
            goto aim_shift;
        if (ExtGetInputType() != 1)
            goto aim_shift;
    find_lock_on:
        ExtFindWeaponLockOnTarget(ped);
        goto aim_shift;
    }
aim_shift:
    if ((At<uint16>(PlayerData(ped), 0x48) & 8) &&
        (At<int32>(weaponInfo, 0x18) & 1)) {
        if (!targetVehicle2 && !targetPed &&
            (weaponType | 4) != 0x25) {
            if (ExtPadGetEnterTargeting(pad) == 1 ||
                m_nLastFrameProcessed < g_frameCounter - 1) {
                ExtFindWeaponLockOnTarget(ped);
                At<uint16>(PlayerData(ped), 0x48) |= 8;
                if (At<void*>(ped, 0x8E0))
                    goto aiming_mode;
                goto weapon_mode_check;
            }
            goto after_shift;
        }
        float aim = ExtPadAimWeaponLeftRight(pad, ped, nullptr);
        if (std::fabs(aim) > 100.0f && !ExtIsCoop())
            goto shift_targets;
        if (!targetVehicle2 && !targetPed)
            goto clear_and_find;
        if (!targetPed)
            goto shift_targets;
        if (!ExtPedCanBeTargettedVehicleWise(targetPed))
            goto clear_and_find;
        {
            bool kicking;
            int32 state;
            kicking = ExtKickingWhenDown();
            state = At<int32>(targetPed, 0x54C) & ~1;
            if (!kicking && state == 0x36)
                goto clear_and_find;
            if (state != 0x36)
                goto shift_targets;
            if (g_timeMs - At<uint32>(targetPed, 0x92C) < 0x12D)
                goto shift_targets;
        }
    clear_and_find:
        ExtClearWeaponTarget(ped);
        ExtFindWeaponLockOnTarget(ped);
        goto shift_targets;
    }
    // Not (have-target-selected && weapon flag): shift keys
    // (non-touch input only), then 3rd-person mouse target.
    if ((At<uint16>(PlayerData(ped), 0x48) & 8) &&
        (At<int32>(weaponInfo, 0x18) & 1) &&
        ExtGetInputType() != 2) {
        if (ExtPadShiftLeft(pad) || ExtPadShiftRight(pad)) {
            void* current = At<void*>(ped, 0x8E0);
            bool left = ExtPadShiftLeft(pad);
            if (!current) {
                ExtFindNextWeaponLockOnTarget(ped, nullptr, left);
                goto after_shift;
            }
            if (left)
                goto shift_left;
            goto shift_right;
        }
    }
    if ((At<uint8>(weaponInfo, 0x18) & 8) &&
        !At<void*>(ped, 0x8E0) &&
        !(At<uint16>(PlayerData(ped), 0x48) & 8)) {
        At<uint16>(PlayerData(ped), 0x48) |= 8;
        if (At<void*>(ped, 0x8E0))
            goto aiming_mode;
        goto weapon_mode_check;
    }
    if (ExtGetInputType() != 2)
        goto after_shift;
    if (!(At<uint8>(PlayerData(ped), 0x48) & 8))
        goto after_shift;
    ExtCompute3rdPersonMouseTarget(
        ped, At<int32>(weaponInfo, 0) != 0);
    if (At<void*>(ped, 0x8E0))
        goto aiming_mode;
    goto weapon_mode_check;
shift_targets:
    if (At<void*>(ped, 0x8E0)) {
        if (ExtPadShiftLeft(pad)) {
        shift_left:
            ExtFindNextWeaponLockOnTarget(
                ped, At<void*>(ped, 0x8E0), true);
        }
    shift_right:
        if (ExtPadShiftRight(pad)) {
            ExtFindNextWeaponLockOnTarget(
                ped, At<void*>(ped, 0x8E0), false);
            if (At<void*>(ped, 0x8E0))
                goto aiming_mode;
            goto weapon_mode_check;
        }
        goto after_shift;
    }
    goto weapon_mode_check;
weapon_mode_check:
    if (At<int32>(weaponInfo, 0) <= 5 &&
        ((1 << At<int32>(weaponInfo, 0)) & 0x25))
        goto look_at;
    goto aiming_mode;
after_shift:
    if (!At<void*>(ped, 0x8E0))
        goto weapon_mode_check;
aiming_mode:
    if (At<int32>(weaponInfo, 0) != 0 ||
        (At<uint8>(ped, 0x587) & 4))
        At<uint16>(PlayerData(ped), 0x48) &=
            static_cast<uint16>(~8);
    ExtSetNewPlayerWeaponMode(g_theCamera, 0x35, 0, 0);
    if (At<void*>(ped, 0x8E0)) {
        ExtUpdateAimingCoors(g_theCamera,
                             Pos(At<void*>(ped, 0x8E0)));
    } else {
        float* m = &At<float>(At<void*>(ped, 0x18), 0);
        float vec[3] = {m[4], m[5], m[6]};
        float angle = At<float>(PlayerData(ped), 0x68);
        vec[2] = (std::sin(angle) + vec[2]) * 5.0f;
        const float* pos = Pos(ped);
        vec[0] = vec[0] * 5.0f + pos[0];
        vec[1] = vec[1] * 5.0f + pos[1];
        vec[2] = pos[2] + vec[2];
        ExtUpdateAimingCoors(g_theCamera, vec);
    }
    goto chosen_weapon_secondary;
chosen_weapon_secondary:
    if (!Secondary0(ped)) {
        void* task = NewUseGunTask(ped, 1);
        ExtSetTaskSecondary(TaskMgr(ped), task, 0);
    } else if (ExtGetTaskUseGun(Intelligence(ped))) {
        ControlGunSecondary(ped, 1);
    }
look_at: {
    // m_bHaveTargetSelected from the lock-on pointer's low
    // bit (bitfield insert, TERAMATI): an aligned target
    // pointer always clears it (quirk).
    uint16 flags = At<uint16>(PlayerData(ped), 0x48);
    uint16 bit = static_cast<uint16>(
        reinterpret_cast<uintptr_t>(At<void*>(ped, 0x8E0)) & 1);
    At<uint16>(PlayerData(ped), 0x48) = static_cast<uint16>(
        (flags & ~4) | (bit << 2));
    void* target = At<void*>(ped, 0x8E0);
    bool look = false;
    if (target) {
        bool dead = false;
        if (EntityType(target) == 3) {
            if (At<uint8>(target, 0x58E) & 0x10)
                dead = true;
            else
                dead = At<int32>(target, 0x54C) == 0x37;
        }
        if (At<int32>(weaponInfo, 0) == 0 &&
            (dead || !ExtGetTaskFighting(Intelligence(ped)))) {
            look = true;
        } else if (!(At<uint8>(ped, 0x587) & 4) &&
                   (At<uint8>(weaponInfo, 0x18) & 2)) {
            look = true;
        }
    }
    if (look) {
        const float* tp = Pos(target);
        const float* pp = Pos(ped);
        float dx = tp[0] - pp[0];
        float dy = tp[1] - pp[1];
        float dz = tp[2] - pp[2];
        float forward[3];
        if (At<void*>(ped, 0x18)) {
            float* m = &At<float>(At<void*>(ped, 0x18), 0);
            forward[0] = m[4];
            forward[1] = m[5];
            forward[2] = m[6];
        } else {
            float heading = At<float>(ped, 0x14);
            forward[0] = -std::sin(heading);
            forward[1] = std::cos(heading);
            forward[2] = 0.0f;
        }
        float dot = dx * forward[0] + dy * forward[1] +
                    dz * forward[2];
        if (dot > 0.0f) {
            if (!ExtIKIsLooking(g_ikChainMan, ped) ||
                ExtIKGetLookAtEntity(g_ikChainMan, ped) !=
                    target) {
                int32 priority = EntityType(target) == 3 ? -5 : 0;
                alignas(8) char stackArgs[16] = {};
                At<int32>(stackArgs, 0) = 500;
                At<int32>(stackArgs, 8) = 3;
                ExtIKLookAt(g_ikChainMan, "ProcPlyrWeapon", ped,
                            target, 0x98967F, priority, nullptr,
                            0, 0.25f, 500, 3, 0);
            }
            m_lastLookAtEntity =
                static_cast<CEntity*>(target);
            return;
        }
    }
    if (m_lastLookAtEntity && ExtIKIsLooking(g_ikChainMan, ped) &&
        ExtIKGetLookAtEntity(g_ikChainMan, ped) ==
            m_lastLookAtEntity)
        ExtIKAbortLookAt(g_ikChainMan, ped, 250);
    m_lastLookAtEntity = static_cast<CEntity*>(target);
}
}
