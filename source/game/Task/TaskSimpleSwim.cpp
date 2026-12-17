// CTaskSimpleSwim — see TaskSimpleSwim.h. Bodies
// reimplemented from the arm64 disassembly at 0x58B4A4
// (CreateTask), 0x655F5C..0x6588AC and 0x658A20..0x658C0C
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed/CEntity: +0x08 position (when no matrix), +0x14
//     heading, +0x18 matrix* (rows +0x00/+0x10/+0x20,
//     position +0x30), +0x20 clump, +0x30 uint16 frame
//     offset, +0x65 in-water byte, +0x68 move speed, +0x70
//     climb speed store, +0xB0 mass, +0x198 ped audio
//     entity, +0x538 intelligence*, +0x540 player data*
//     (move blend +0x20, +0x24 sprint-ish float, +0x58
//     breath, +0xAC effect height), +0x584 ped flags
//     (bit 8 = finish swim, bit 9 cleared each frame),
//     +0x591 flag byte (bit 5), +0x5A0 torso frame data*,
//     +0x61C/+0x620 swim force components, +0x630 motion
//     anim group, +0x634/+0x638 heading rates, +0x678 IK,
//     +0x6A4 move-state mirror, +0x6C4 current heading,
//     +0x6C8 desired heading, +0x8DC current weapon slot
//     (int8; weapon fx at slot*0x20+0x748).
//   CAnimBlendAssociation: +0x28 anim* (total time at its
//     +0x18), +0x30 blend amount, +0x34 blend delta, +0x38
//     current time, +0x3C speed, +0x44/+0x46 flag words.
//   CEvent: vtable slot 2 = type, slot 3 = priority
//     (INFERENSI), raw bytes +0x0D/+0x48. CEventDamage:
//     response at +0x40, byte +0x52. TheCamera: +0x5F active
//     cam, cams stride 0x228, front vector +0x2E0..+0x2E8,
//     +0x154 heading float (INFERENSI). MobileSettings::
//     settings +0x268 int32 toggle. g_fx: particle systems
//     at +0x10/+0x68.

#include "TaskSimpleSwim.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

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

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtFxKill(void* fx) asm("_ZN10FxSystem_c4KillEv");
void ExtFxPlay(void* fx) asm("_ZN10FxSystem_c4PlayEv");
void ExtFxPlayAndKill(void* fx) asm("_ZN10FxSystem_c11PlayAndKillEv");
void ExtFxCopyParentMatrix(void* fx)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");
void ExtFxSetMatrix(void* fx, void* matrix)
    asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
void ExtFxSetLocalParticles(void* fx, uint8 local)
    asm("_ZN10FxSystem_c17SetLocalParticlesEh");
void ExtFxAddParticle(void* fx, void* pos, void* dir, float a,
                      void* mult, float b, float c, float d,
                      uint8 e)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
void* ExtCreateFxSystem(void* manager, const char* name, void* pos,
                        void* matrix, uint8 parent)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
void ExtFxPrtMultCtor(void* self, float a, float b, float c,
                      float d, float e, float f, float g)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void ExtTriggerWaterSplash(void* fx, CVector& pos)
    asm("_ZN4Fx_c18TriggerWaterSplashER7CVector");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtRestoreHeadingRate(void* ped)
    asm("_ZN4CPed18RestoreHeadingRateEv");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
float ExtGetButtonSprintResults(void* ped, int32 type)
    asm("_ZN10CPlayerPed22GetButtonSprintResultsE11eSprintType");
float ExtControlButtonSprint(void* ped, int32 type)
    asm("_ZN10CPlayerPed19ControlButtonSprintE11eSprintType");
void ExtHandlePlayerBreath(void* ped, bool underwater, float mult)
    asm("_ZN10CPlayerPed18HandlePlayerBreathEbf");
void ExtHandleSprintEnergy(void* ped, bool a, float amount)
    asm("_ZN10CPlayerPed18HandleSprintEnergyEbf");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetBlendDeltas(void* clump, uint32 mask, float delta)
    asm("_Z30RpAnimBlendClumpSetBlendDeltasP7RpClumpjf");
void ExtAnimStart(void* assoc, float time)
    asm("_ZN21CAnimBlendAssociation5StartEf");
const char* ExtGetAnimBlockName(int32 group)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
bool ExtGetWaterLevel(float x, float y, float z, float* level,
                      bool a, CVector* vec)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
void ExtPedAudioEvent(void* audio, int32 event, float a, float b,
                      void* physical, uint8 c, int32 delay,
                      uint32 d)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void* ExtTestForClimb(void* ped, CVector& edge, float& heading,
                      uint8& surface, bool a)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetTaskSwim(const void* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void ExtVectorNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
int32 ExtPadWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int32 ExtPadWalkUpDown(void* pad) asm("_ZN4CPad16GetPedWalkUpDownEv");
bool ExtPadSwimJumpJustDown(void* pad)
    asm("_ZN4CPad16SwimJumpJustDownEv");
bool ExtPadDiveJustDown(void* pad) asm("_ZN4CPad12DiveJustDownEv");
bool ExtIsPlayerUse2PlayerControls(void* ped)
    asm("_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed");
bool ExtIsPlayerAllowedToGoInThisDirection(void* ped, CVector dir,
                                           float a)
    asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
float ExtGetAngleBetweenPoints(float x1, float y1, float x2,
                               float y2)
    asm("_ZN8CGeneral21GetAngleBetweenPointsEffff");
float ExtLimitAngle(float angle) asm("_ZN8CGeneral10LimitAngleEf");
int32 ExtGetInputType() asm("_ZN4CHID12GetInputTypeEv");
int32 ExtGetLookDirection(void* camera)
    asm("_ZN7CCamera16GetLookDirectionEv");
float ExtGetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void ExtUpdateStatsWhenSwimming(bool underwater, bool crawl)
    asm("_ZN6CStats23UpdateStatsWhenSwimmingEbb");
void ExtApplyMoveForce(void* ped, float x, float y, float z)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void ExtDamageCalcCtor(void* self, const void* entity, float a,
                       int32 weapon, int32 piece, bool b)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void ExtComputeDamageResponse(void* self, void* ped, void* response,
                              bool a)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtEventDamageCtor(void* self, void* entity, uint32 time,
                        int32 weapon, int32 piece, uint8 a, bool b,
                        bool c)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void ExtEventDamageDtor(void* self) asm("_ZN12CEventDamageD1Ev");
bool ExtEventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtRwMatrixCreate() asm("_Z14RwMatrixCreatev");
void ExtRwMatrixUpdate(void* matrix) asm("_Z14RwMatrixUpdateP11RwMatrixTag");
void ExtRwMatrixDestroy(void* matrix)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
void* ExtGetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* ExtGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRotateTorso(void* ik, void* frameData, void* orientation,
                    bool a)
    asm("_ZN6CPedIK11RotateTorsoEP18AnimBlendFrameDataR15LimbOrientationb");
void ExtMatrixCtor(void* self, void* rwMatrix, bool a)
    asm("_ZN7CMatrixC1EP11RwMatrixTagb");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
void ExtMatrixSetTranslate(void* self, float x, float y, float z)
    asm("_ZN7CMatrix12SetTranslateEfff");
void ExtMatrixRotateY(void* self, float angle)
    asm("_ZN7CMatrix7RotateYEf");
void ExtMatrixRotateX(void* self, float angle)
    asm("_ZN7CMatrix7RotateXEf");
void ExtMatrixMultiply(void* out, const void* a, const void* b)
    asm("_ZmlRK7CMatrixS1_");
void ExtMatrixAssign(void* self, const void* other)
    asm("_ZN7CMatrixaSERKS_");
void ExtMatrixUpdateRW(const void* self)
    asm("_ZNK7CMatrix8UpdateRWEv");
void ExtUpdateRwFrame(void* entity)
    asm("_ZN7CEntity13UpdateRwFrameEv");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 timerFrameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char theCamera[] asm("TheCamera");
extern char mobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern char gFx[] asm("g_fx");
extern void* gFxMan asm("g_fxMan");
extern char animAssocGroups[]
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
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

constexpr int32 kSwimGroup = 71;
constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

CVector& EntityPos(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
void* Clump(void* ped) { return At<void*>(ped, 0x20); }
void* PlayerData(void* ped) { return At<void*>(ped, 0x540); }
float& MoveBlend(void* ped) {
    return At<float>(PlayerData(ped), 0x20);
}
void* Assoc(void* ped, uint32 anim) {
    return ExtGetAssociation(Clump(ped), anim);
}
void* Blend(void* ped, int32 group, int32 anim, float delta) {
    return ExtBlendAnimation(Clump(ped), group, anim, delta);
}
float AssocTotal(void* assoc) {
    return At<float>(At<void*>(assoc, 0x28), 0x18);
}
int32 AnimBlockIndex(const void* block) {
    return static_cast<int32>(
        (static_cast<const char*>(block) - animBlocks) >> 5);
}
void* SwimAnimBlock() {
    void* block = At<void*>(animAssocGroups, kSwimGroup * 0x20);
    if (!block)
        block = ExtGetAnimationBlock(ExtGetAnimBlockName(kSwimGroup));
    return block;
}
float Dist2D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
void AudioEvent(void* ped, int32 event) {
    ExtPedAudioEvent(static_cast<char*>(ped) + 0x198, event, 0.0f,
                     1.0f, nullptr, 0, 0, 0);
}

} // namespace

float CTaskSimpleSwim::SWIM_BREAST_FORCE = 0.1f;
float CTaskSimpleSwim::SWIM_CRAWL_FORCE = 0.3f;
float CTaskSimpleSwim::SWIM_STOP_TIME = 15.0f;
float CTaskSimpleSwim::SWIM_DIVE_UNDER_ANGLE = -35.0f;
float CTaskSimpleSwim::SWIM_CRAWL_THRESHOLD = 5.0f;
float CTaskSimpleSwim::SWIM_CRAWL_TAPADD = 4.0f;
float CTaskSimpleSwim::SWIM_CRAWL_HOLDSUB = 0.7f;
float CTaskSimpleSwim::SWIM_CRAWL_RELEASESUB = 0.2f;
float CTaskSimpleSwim::SWIM_UWATER_THRESHOLD = 1.0f;
float CTaskSimpleSwim::SWIM_UWATER_TAPADD = 4.0f;
float CTaskSimpleSwim::SWIM_UWATER_HOLDSUB = 0.5f;
float CTaskSimpleSwim::SWIM_UWATER_RELEASESUB = 0.5f;

CTaskSimpleSwim::CTaskSimpleSwim(const CVector* targetPos,
                                 CPed* targetPed)
    : m_bAddedIdleAnim(false), m_bAnimsReferenced(false),
      m_nSwimState(0),
      m_nSwimAnim(static_cast<AnimationId>(191)),
      m_fControlSpeed(-1.0f), m_pTargetPed(targetPed),
      m_fDiveAngle(0.0f), m_fRollAngle(0.0f), m_fPitchTorso(0.0f),
      m_fRollTorso(0.0f), m_fDiveSurfaceSpeed(0.0f),
      m_nLastParticleTime(0), m_pClimbEnt(nullptr),
      fDistanceOffset(0.0f), m_fStopTimer(0.0f), m_nSwimTimer(0),
      m_pFxSys(nullptr), m_playedDiveSplash(0) {
    // m_vecEdge/m_fEdgeHeading/m_nEdgeSurfaceType deliberately
    // left indeterminate (quirk, TERAMATI).
    if (targetPos)
        m_vecTargetPos = *targetPos;
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTaskSimpleSwim::~CTaskSimpleSwim() {
    if (m_bAnimsReferenced)
        ExtRemoveAnimBlockRef(AnimBlockIndex(
            At<void*>(animAssocGroups, kSwimGroup * 0x20)));
    if (m_pClimbEnt)
        ExtCleanUpOldReference(
            m_pClimbEnt, reinterpret_cast<void**>(&m_pClimbEnt));
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

void CTaskSimpleSwim::DestroyFxSystem() {
    if (m_pFxSys) {
        ExtFxKill(m_pFxSys);
        m_pFxSys = nullptr;
    }
}

bool CTaskSimpleSwim::MakeAbortable(CPed* ped, int32 priority,
                                    const CEvent* event) {
    if (priority == 2) {
        Blend(ped, At<int32>(ped, 0x630), 3, 1000.0f);
        ExtSetMoveState(ped, 1);
        At<int32>(ped, 0x6A4) = 1;
        if (m_nSwimAnim != 191) {
            void* assoc = Assoc(ped, m_nSwimAnim);
            if (assoc)
                At<float>(assoc, 0x34) = -1000.0f;
        }
        ExtRestoreHeadingRate(ped);
        DestroyFxSystem();
        return true;
    }
    if (!event)
        return false;
    if (VCall<int32>(event, 3) > 70) {
        DestroyFxSystem();
        return true;
    }
    if (VCall<int32>(event, 2) != 9)
        return false;
    if (!At<uint8>(event, 0x48))
        return false;
    if (At<uint8>(event, 0x0D)) {
        DestroyFxSystem();
        return true;
    }
    return false;
}

bool CTaskSimpleSwim::ProcessPed(CPed* ped) {
    if (m_pClimbEnt) {
        Blend(ped, At<int32>(ped, 0x630), 3, 8.0f);
        ExtSetMoveState(ped, 1);
        At<int32>(ped, 0x6A4) = 1;
        DestroyFxSystem();
        return true;
    }
    if (m_fStopTimer > SWIM_STOP_TIME ||
        (At<uint64>(ped, 0x584) & 0x100)) {
        void* assoc = m_nSwimAnim == 191
                          ? nullptr
                          : Assoc(ped, m_nSwimAnim);
        At<int32>(ped, 0x6A4) = 1;
        ExtSetMoveState(ped, 1);
        if (assoc) {
            if (At<uint16>(assoc, 0x44) == 128)
                At<uint16>(assoc, 0x46) |= 8;
            else
                At<float>(assoc, 0x34) = -1.0f;
        }
        int32 animId = 3;
        if (m_nSwimAnim == 312) {
            At<int32>(ped, 0x6A4) = 6;
            ExtSetMoveState(ped, 6);
            animId = 1;
        } else if (m_nSwimAnim == 311) {
            At<int32>(ped, 0x6A4) = 4;
            ExtSetMoveState(ped, 4);
            animId = 0;
        }
        Blend(ped, At<int32>(ped, 0x630), animId, 4.0f);
        ExtRestoreHeadingRate(ped);
        DestroyFxSystem();
        return true;
    }
    At<uint64>(ped, 0x584) &= ~uint64(0x200);
    if (ExtIsPlayer(ped)) {
        if (m_nSwimTimer != 0 && m_nSwimState != 4) {
            ProcessControlAI(ped);
            const uint32 dec = static_cast<uint32>(
                timerTimeStep / 50.0f * 1000.0f);
            m_nSwimTimer =
                m_nSwimTimer > dec ? m_nSwimTimer - dec : 0;
            const float dist =
                Dist2D(m_vecTargetPos, EntityPos(ped));
            if (dist < 0.5f) {
                MoveBlend(ped) = 0.0f;
                Blend(ped, At<int32>(ped, 0x630), 3, 4.0f);
                ExtRestoreHeadingRate(ped);
                DestroyFxSystem();
                return true;
            }
            if (dist > 1.0f)
                MoveBlend(ped) = 1.0f;
        } else {
            ProcessControlInput(
                reinterpret_cast<CPlayerPed*>(ped));
            m_nSwimTimer = 0;
        }
        {
            if (m_nSwimState == 4) {
                float mult = 1.0f;
                if (void* assoc = Assoc(ped, 314))
                    mult = At<float>(assoc, 0x3C) *
                               At<float>(assoc, 0x30) +
                           1.0f;
                ExtHandlePlayerBreath(ped, true, mult);
            } else {
                ExtHandlePlayerBreath(ped, false, 1.0f);
            }
            if (m_bAddedIdleAnim && m_nSwimState != 4 &&
                At<float>(PlayerData(ped), 0x58) <
                    ExtGetFatAndMuscleModifier(8) * 0.5f)
                ExtSay(ped, 356, 0, 1.0f, 0, 0, 0);
            ExtSetMoveState(ped, 0);
        }
    } else {
        ProcessControlAI(ped);
        if (m_nSwimState == 4) {
            alignas(8) char calc[0x38];
            alignas(8) char event[0x60];
            ExtDamageCalcCtor(calc, nullptr, timerTimeStep, 53, 3,
                              false);
            ExtEventDamageCtor(
                event, nullptr, timerMs, 53, 3,
                static_cast<uint8>(
                    (At<uint64>(ped, 0x584) >> 8) & 1),
                false, false);
            if (ExtEventDamageAffectsPed(event, ped))
                ExtComputeDamageResponse(calc, ped, event + 0x40,
                                         true);
            else
                At<uint8>(event, 0x52) = 1;
            ExtEventGroupAdd(
                static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8,
                event, false);
            ExtEventDamageDtor(event);
            ExtDamageCalcDtor(calc);
        }
    }
    ProcessSwimAnims(ped);
    ProcessSwimmingResistance(ped);
    ProcessEffects(ped);
    return false;
}

void CTaskSimpleSwim::ProcessControlAI(CPed* ped) {
    m_nSwimState = 0;
    bool leaderCrawl = false;
    if (m_pTargetPed) {
        const CVector& targetPos = EntityPos(m_pTargetPed);
        const CVector& pos = EntityPos(ped);
        CVector dir{targetPos.x - pos.x, targetPos.y - pos.y,
                    targetPos.z - pos.z};
        ExtVectorNormalise(&dir);
        if (fDistanceOffset == 0.0f)
            fDistanceOffset =
                1.5f + static_cast<float>(std::rand() & 3) * 0.5f;
        m_vecTargetPos = {targetPos.x - fDistanceOffset * dir.x,
                          targetPos.y - fDistanceOffset * dir.y,
                          targetPos.z - fDistanceOffset * dir.z};
    }
    if (m_vecTargetPos.x != 0.0f || m_vecTargetPos.y != 0.0f ||
        m_vecTargetPos.z != 0.0f) {
        const CVector& pos = EntityPos(ped);
        At<float>(ped, 0x6C8) =
            std::atan2(-(m_vecTargetPos.x - pos.x),
                       m_vecTargetPos.y - pos.y);
        const float threshold = ExtIsPlayer(ped) ? 0.5f : 1.0f;
        if (Dist2D(m_vecTargetPos, pos) > threshold) {
            m_nSwimState = 1;
            bool leaderMatch = false;
            if (m_pTargetPed) {
                if (void* group = ExtGetPedsGroup(ped)) {
                    void* leader = ExtGetLeader(
                        static_cast<char*>(group) + 0x10);
                    leaderMatch = leader == m_pTargetPed;
                }
            }
            if (leaderMatch) {
                void* leaderTask = ExtGetTaskSwim(
                    At<void*>(m_pTargetPed, 0x538));
                // Original calls GetTaskSwim on the leader
                // first, then on the target ped (TERAMATI);
                // leader == target here, so one call differs
                // only in call count.
                if (leaderTask &&
                    At<int16>(ExtGetTaskSwim(
                                  At<void*>(m_pTargetPed, 0x538)),
                              0x12) == 2 &&
                    Dist2D(m_vecTargetPos, pos) > 5.0f)
                    m_nSwimState = 2;
                leaderCrawl = true;
            } else if (m_fControlSpeed > 1.0f) {
                if (Dist2D(m_vecTargetPos, pos) > 2.0f)
                    m_nSwimState = 2;
            }
        }
    }
    bool testClimb = false;
    if (m_pTargetPed && (At<uint8>(m_pTargetPed, 0x584) & 1) &&
        !(At<uint8>(m_pTargetPed, 0x65) & 1)) {
        testClimb = true;
    } else if ((At<uint8>(ped, 0x591) & 0x20) &&
               !(At<uint8>(m_pTargetPed, 0x65) & 1) &&
               Dist2D(m_vecTargetPos, EntityPos(ped)) < 1.0f) {
        // m_pTargetPed dereferenced unchecked here in the
        // original when the ped flag is set (quirk).
        testClimb = true;
    }
    if (testClimb &&
        ((timerFrameCounter + At<uint16>(ped, 0x30) + 124) &
         127) == 0) {
        if (ExtTestForClimb(ped, reinterpret_cast<CVector&>(m_vecEdge), m_fEdgeHeading,
                            m_nEdgeSurfaceType, true))
            m_nSwimState = 5;
    }
    m_fPitchTorso = 0.0f;
    m_fRollTorso = 0.0f;
    if (!leaderCrawl && !ExtIsPlayer(ped) &&
        m_fControlSpeed < 0.0f) {
        At<float>(ped, 0x634) *= 0.5f;
        At<float>(ped, 0x638) *= 0.5f;
    }
}

void CTaskSimpleSwim::ProcessControlInput(CPlayerPed* ped) {
    if (!m_bAddedIdleAnim || !m_bAnimsReferenced) {
        MoveBlend(ped) = 0.0f;
        return;
    }
    void* pad = ExtGetPadFromPlayer(ped);
    float walkX = static_cast<float>(
                      static_cast<int16>(ExtPadWalkLeftRight(pad))) *
                  0.0078125f;
    float walkY = static_cast<float>(
                      static_cast<int16>(ExtPadWalkUpDown(pad))) *
                  0.0078125f;
    float mag = std::sqrt(walkX * walkX + walkY * walkY);
    if (m_nSwimState <= 2) {
        if (ExtPadSwimJumpJustDown(pad)) {
            m_nSwimState = 5;
        } else if (ExtPadDiveJustDown(pad)) {
            m_nSwimState = 3;
            MoveBlend(ped) = 0.0f;
        }
    }
    const float timeStep = timerTimeStep;
    auto decayTail = [&]() {
        if (m_fRollAngle > 0.01f || m_fRollAngle < -0.01f)
            m_fRollAngle *= std::pow(0.95f, timeStep);
        else
            m_fRollAngle = 0.0f;
        float torsoFactor = 0.92f;
        if (m_nSwimState != 2 && m_nSwimState != 4) {
            if (m_fDiveAngle > 0.01f || m_fDiveAngle < -0.01f)
                m_fDiveAngle *= std::pow(0.95f, timeStep);
            else
                m_fDiveAngle = 0.0f;
            if (m_nSwimState == 5 || m_nSwimState == 3)
                torsoFactor = 0.95f;
        }
        if (m_fRollTorso <= 0.01f && m_fRollTorso >= -0.01f &&
            m_fPitchTorso <= 0.01f && m_fPitchTorso >= -0.01f) {
            m_fRollTorso = 0.0f;
            m_fPitchTorso = 0.0f;
        } else {
            const float factor = std::pow(torsoFactor, timeStep);
            m_fRollTorso *= factor;
            m_fPitchTorso *= factor;
        }
        if (m_nSwimState == 2)
            return;
        ExtHandleSprintEnergy(
            ped, false, m_nSwimState == 1 ? 0.5f : 1.0f);
    };
    auto wrapDesired = [&]() {
        float& desired = At<float>(ped, 0x6C8);
        if (desired > kPi)
            desired -= kTwoPi;
        else if (desired < -kPi)
            desired += kTwoPi;
    };
    auto approachMoveBlend = [&](float target) {
        float& blend = MoveBlend(ped);
        const float step = 0.07f * timeStep;
        blend = target - blend > step ? blend + step : target;
    };
    // Shared state dispatch after heading/roll updates for
    // states 0..2 (sprint button picks the state).
    auto surfaceDispatch = [&](float turn) {
        m_fRollTorso += turn * 0.08f * timeStep;
        if (m_nSwimState == 2) {
            m_fRollAngle += turn * 0.04f * timeStep;
            const float* matrix = At<float*>(ped, 0x18);
            const CVector& pos = EntityPos(ped);
            float waterA = 0.0f, waterB = 0.0f;
            if (ExtGetWaterLevel(pos.x + matrix[4],
                                 pos.y + matrix[5],
                                 pos.z + matrix[6], &waterA, true,
                                 nullptr) &&
                ExtGetWaterLevel(pos.x - matrix[4],
                                 pos.y - matrix[5],
                                 pos.z - matrix[6], &waterB, true,
                                 nullptr))
                m_fDiveAngle = std::atan2(waterB - waterA, 2.0f);
        } else if (m_nSwimState == 1) {
            m_fPitchTorso += std::fabs(turn) * 0.04f * timeStep;
        }
        if (ExtControlButtonSprint(ped, 2) >= 1.0f)
            m_nSwimState = 2;
        else
            m_nSwimState = MoveBlend(ped) > 0.5f ? 1 : 0;
        decayTail();
    };

    if (static_cast<uint16>(m_nSwimState) >= 3) {
        if (m_nSwimState == 3) {
            if (m_fDiveSurfaceSpeed > 0.0f)
                m_fDiveSurfaceSpeed = 0.0f;
            decayTail();
            return;
        }
        if (m_nSwimState != 4) {
            decayTail();
            return;
        }
        // Underwater (state 4).
        float turn;
        float pitchInput;
        if (ExtGetInputType() == 2) {
            const uint8 activeCam = At<uint8>(theCamera, 0x5F);
            const float* cam = reinterpret_cast<const float*>(
                theCamera + activeCam * 0x228 + 0x2E0);
            const bool lookBack = ExtGetLookDirection(theCamera) == 3;
            const float frontX = lookBack ? cam[0] : -cam[0];
            const float frontY = lookBack ? cam[1] : -cam[1];
            const float frontZ = lookBack ? cam[2] : 0.0f;
            const float desired = std::atan2(-frontX, frontY);
            At<float>(ped, 0x6C8) = desired;
            float diff = desired - At<float>(ped, 0x6C4);
            float wrapped = -diff;
            if (diff < -kPi)
                wrapped = -kTwoPi - diff;
            else if (diff > kPi)
                wrapped = kTwoPi - diff;
            turn = std::fmin(std::fmax(wrapped * 10.0f, -1.0f),
                             1.0f);
            m_fRollAngle += turn * 0.04f * timeStep;
            m_fRollTorso += turn * 0.08f * timeStep;
            pitchInput = std::fmin(
                std::fmax((std::asin(frontZ) - m_fDiveAngle) *
                              10.0f,
                          -1.0f),
                1.0f);
            if (m_fDiveSurfaceSpeed == 0.0f || pitchInput < 0.0f)
                m_fDiveAngle += pitchInput * 0.02f * timeStep;
        } else if (mag <= 0.0f) {
            // No stick input: only the dive clamp below runs.
            turn = walkX;
            pitchInput = 0.0f;
            goto diveClamp;
        } else {
            turn = walkX / mag;
            At<float>(ped, 0x6C8) += turn * -0.03f * timeStep;
            wrapDesired();
            m_fRollAngle += turn * 0.04f * timeStep;
            m_fRollTorso += turn * 0.08f * timeStep;
            pitchInput = walkY / mag;
            const bool setting = At<int32>(mobileSettings, 0x268) != 0;
            if (setting ? (pitchInput > 0.0f ||
                           m_fDiveSurfaceSpeed == 0.0f)
                        : (pitchInput < 0.0f ||
                           m_fDiveSurfaceSpeed == 0.0f))
                m_fDiveAngle += (setting ? pitchInput * 0.02f
                                         : pitchInput * -0.02f) *
                                timeStep;
        }
        {
            float roll2 = m_fRollAngle * 2.0f;
            float clamped = roll2 > 1.0f ? 1.0f : roll2;
            bool out = roll2 > 1.0f;
            const bool low = clamped < -1.0f;
            out = out || low;
            if (out)
                roll2 = low ? -1.0f : 1.0f;
            float value = std::fmin(
                std::fmax(pitchInput + roll2 * turn * -0.08f,
                          -1.0f),
                1.0f);
            m_fPitchTorso += value * -0.08f * timeStep;
        }
    diveClamp:
        m_fDiveAngle += timeStep * 0.001f;
        // Lower clamp never applies in the original (quirk).
        if (m_fDiveAngle > 1.3962634801864624f)
            m_fDiveAngle = 1.3962634801864624f;
        float& playerFloat = At<float>(PlayerData(ped), 0x24);
        if (playerFloat <= 0.0f)
            playerFloat = 0.1f;
        ExtControlButtonSprint(ped, 3);
        decayTail();
        return;
    }

    // States 0..2.
    bool twoPlayer = false;
    float turn = walkX;
    if (ExtIsPlayerUse2PlayerControls(ped)) {
        twoPlayer = true;
    } else if (mag > 0.0f) {
        float angle = ExtGetRadianAngleBetweenPoints(0.0f, 0.0f,
                                                     -walkX, walkY);
        angle -= At<float>(theCamera, 0x154);
        angle = ExtLimitRadianAngle(angle);
        const float sinA = std::sin(angle);
        const float cosA = std::cos(angle);
        const float heading = At<float>(ped, 0x6C4);
        if (angle > heading + kPi)
            angle -= kTwoPi;
        else if (angle < heading - kPi)
            angle += kTwoPi;
        float diff = std::fmin(std::fmax(angle - heading, -1.0f),
                               1.0f);
        At<float>(ped, 0x6C8) =
            heading + diff * 0.08f * timeStep;
        wrapDesired();
        turn = angle;
        if (ExtIsPlayerAllowedToGoInThisDirection(
                ped, CVector{sinA, cosA, 0.0f}, 0.0f)) {
            const float* matrix = At<float*>(ped, 0x18);
            turn = mag * (cosA * matrix[1] + sinA * matrix[0]);
            walkY = -mag * (cosA * matrix[5] + sinA * matrix[4]);
        } else {
            walkY = 0.0f;
            mag = 0.0f;
        }
    }
    if (ExtGetInputType() == 2) {
        const uint8 activeCam = At<uint8>(theCamera, 0x5F);
        const float* cam = reinterpret_cast<const float*>(
            theCamera + activeCam * 0x228 + 0x2E0);
        float desired = std::atan2(-cam[0], cam[1]);
        At<float>(ped, 0x6C8) = desired;
        if (ExtGetLookDirection(theCamera) != 3) {
            desired += kPi;
            if (desired > kPi)
                desired -= kTwoPi;
            At<float>(ped, 0x6C8) = desired;
        }
        approachMoveBlend(-walkY);
        float diff = desired - At<float>(ped, 0x6C4);
        float wrapped = -diff;
        if (diff < -kPi)
            wrapped = -kTwoPi - diff;
        else if (diff > kPi)
            wrapped = kTwoPi - diff;
        turn = std::fmin(std::fmax(wrapped * 10.0f, -1.0f), 1.0f);
        surfaceDispatch(turn);
        return;
    }
    if (mag > 0.0f) {
        if (!twoPlayer) {
            At<float>(ped, 0x6C8) += turn * -0.03f * timeStep;
            wrapDesired();
            float target;
            if (m_nSwimState != 0 && walkY <= 0.0f)
                target = mag;
            else
                target = std::fmax(mag - walkY, 0.0f);
            if (m_nSwimState == 0)
                target = std::fmax(-walkY, 0.0f);
            approachMoveBlend(target);
        } else {
            approachMoveBlend(mag);
        }
    } else if (MoveBlend(ped) > 0.0f) {
        MoveBlend(ped) =
            std::fmax(MoveBlend(ped) - 0.05f * timeStep, 0.0f);
    }
    surfaceDispatch(turn);
}

void CTaskSimpleSwim::ProcessSwimAnims(CPed* ped) {
    void* idleAssoc = Assoc(ped, 14);
    if (m_bAddedIdleAnim) {
        if (idleAssoc && At<float>(idleAssoc, 0x30) < 1.0f &&
            At<float>(idleAssoc, 0x34) > 0.0f)
            Blend(ped, 0, 14, 8.0f);
    } else {
        if (!idleAssoc)
            idleAssoc = Blend(ped, 0, 14, 8.0f);
        if (idleAssoc && At<float>(idleAssoc, 0x30) >= 1.0f)
            m_bAddedIdleAnim = true;
        ExtSetBlendDeltas(Clump(ped), 16, -8.0f);
        const int8 slot = At<int8>(ped, 0x8DC);
        void*& weaponFx =
            At<void*>(ped, slot * 0x20 + 0x748);
        if (weaponFx) {
            ExtFxKill(weaponFx);
            weaponFx = nullptr;
        }
        if (ExtIsPlayer(ped) && m_nSwimState == 0) {
            const CVector& pos = EntityPos(ped);
            float water = 0.0f;
            if (ExtGetWaterLevel(pos.x, pos.y, pos.z, &water,
                                 true, nullptr) &&
                pos.z < water - 2.0f)
                m_nSwimState = 4;
        }
    }
    if (!m_bAnimsReferenced) {
        void* block = SwimAnimBlock();
        if (At<uint8>(block, 0x10) != 1) {
            ExtRequestModel(AnimBlockIndex(block) + 0x63E7, 8);
            return;
        }
        ExtAddAnimBlockRef(AnimBlockIndex(block));
        m_bAnimsReferenced = true;
    }
    if (!m_bAddedIdleAnim)
        return;

    auto statsTail = [&]() {
        if (PlayerData(ped) &&
            (MoveBlend(ped) > 0.5f || m_nSwimState == 4))
            ExtUpdateStatsWhenSwimming(m_nSwimState == 4,
                                       m_nSwimState == 2);
    };
    auto blendSwim = [&](int32 anim, float delta) {
        Blend(ped, kSwimGroup, anim, delta);
        m_nSwimAnim = static_cast<AnimationId>(anim);
        statsTail();
    };

    switch (m_nSwimState) {
    case 0: {
        if (m_nSwimAnim == 14)
            break;
        const struct {
            int32 anim;
            float delta;
        } kills[] = {{311, -4.0f}, {312, -4.0f}, {313, -1.0f},
                     {314, -2.0f}, {315, -2.0f}, {316, -1.0f},
                     {128, -1.0f}};
        for (const auto& kill : kills) {
            if (void* assoc = Assoc(ped, kill.anim))
                At<float>(assoc, 0x34) = kill.delta;
        }
        m_nSwimAnim = static_cast<AnimationId>(14);
        break;
    }
    case 1: {
        if (m_nSwimAnim != 311) {
            blendSwim(311, 2.0f);
            return;
        }
        void* assoc = Assoc(ped, 311);
        if (!assoc) {
            m_nSwimState = 0;
            break;
        }
        if (ExtIsPlayer(ped)) {
            At<float>(assoc, 0x3C) = MoveBlend(ped);
        } else if (m_fControlSpeed > 0.0f &&
                   m_fControlSpeed <= 1.0f) {
            At<float>(assoc, 0x3C) = m_fControlSpeed;
        }
        break;
    }
    case 2: {
        if (m_nSwimAnim != 312) {
            blendSwim(312, 2.0f);
            return;
        }
        void* assoc = Assoc(ped, 312);
        if (!assoc) {
            m_nSwimState = 0;
            break;
        }
        if (PlayerData(ped)) {
            At<float>(assoc, 0x3C) = std::fmax(
                ExtGetButtonSprintResults(ped, 2), 1.0f);
        } else if (m_fControlSpeed > 1.0f) {
            At<float>(assoc, 0x3C) =
                std::fmin(m_fControlSpeed - 1.0f, 1.5f);
        }
        break;
    }
    case 3: {
        if (m_nSwimAnim != 313) {
            blendSwim(313, 8.0f);
            return;
        }
        void* assoc = Assoc(ped, 313);
        if (!assoc) {
            m_nSwimState = 0;
        } else if (At<float>(assoc, 0x38) == AssocTotal(assoc)) {
            m_nSwimState = 4;
        }
        break;
    }
    case 4: {
        if ((m_nSwimAnim & ~1) == 314 &&
            m_fDiveSurfaceSpeed >= 0.0f) {
            if (PlayerData(ped) &&
                ExtGetButtonSprintResults(ped, 3) >= 1.0f) {
                void* assoc = Assoc(ped, 314);
                if (!assoc || At<float>(assoc, 0x34) < 0.0f ||
                    At<float>(assoc, 0x30) == 0.0f)
                    assoc = Blend(ped, kSwimGroup, 314, 4.0f);
                if (At<float>(assoc, 0x38) == AssocTotal(assoc)) {
                    ExtAnimStart(assoc, 0.0f);
                    At<float>(assoc, 0x3C) = std::fmax(
                        ExtGetButtonSprintResults(ped, 3), 0.7f);
                }
                m_nSwimAnim = static_cast<AnimationId>(314);
                statsTail();
                return;
            }
            void* assoc = Assoc(ped, 315);
            if (!assoc || At<float>(assoc, 0x34) < 0.0f ||
                At<float>(assoc, 0x30) == 0.0f)
                blendSwim(315, 4.0f);
            else {
                m_nSwimAnim = static_cast<AnimationId>(315);
                statsTail();
            }
            return;
        }
        void* assoc = Assoc(ped, 314);
        if (!assoc) {
            Blend(ped, kSwimGroup, 314, 1000.0f);
            m_fDiveSurfaceSpeed =
                (m_nSwimAnim == 191 || m_nSwimAnim == 14) ? -2.0f
                                                          : -1.0f;
            m_nSwimAnim = static_cast<AnimationId>(314);
            break;
        }
        if (m_fDiveSurfaceSpeed >= 0.0f ||
            At<float>(assoc, 0x30) < 0.99f)
            break;
        m_fDiveAngle =
            m_fDiveSurfaceSpeed <= -2.0f
                ? 1.3962634801864624f
                : SWIM_DIVE_UNDER_ANGLE * kPi / 180.0f;
        m_fDiveSurfaceSpeed = 0.0f;
        break;
    }
    case 5: {
        if (m_nSwimAnim == 316) {
            void* assoc = Assoc(ped, 316);
            if (!assoc) {
                m_nSwimState = 0;
                break;
            }
            if (At<float>(assoc, 0x38) + At<float>(assoc, 0x40) <
                AssocTotal(assoc) * 0.25f)
                break;
            void* climbAssoc = Blend(ped, 0, 128, 8.0f);
            At<uint16>(climbAssoc, 0x46) |= 8;
            m_nSwimAnim = static_cast<AnimationId>(128);
            statsTail();
            return;
        }
        if (m_nSwimAnim == 128) {
            void* assoc = Assoc(ped, 128);
            if (!assoc) {
                m_nSwimState = 0;
                break;
            }
            const CVector& pos = EntityPos(ped);
            float water = 0.0f;
            if (!ExtGetWaterLevel(pos.x, pos.y, pos.z, &water,
                                  true, nullptr))
                break;
            if (water <= pos.z + 0.5f)
                break;
            m_nSwimState = 0;
            break;
        }
        Blend(ped, kSwimGroup, 316, 8.0f);
        m_nSwimAnim = static_cast<AnimationId>(316);
        At<float>(ped, 0x70) = 8.0f / At<float>(ped, 0xB0);
        m_pClimbEnt = reinterpret_cast<CEntity*>(ExtTestForClimb(
            ped, reinterpret_cast<CVector&>(m_vecEdge),
            m_fEdgeHeading, m_nEdgeSurfaceType,
            true));
        if (m_pClimbEnt)
            ExtRegisterReference(
                m_pClimbEnt,
                reinterpret_cast<void**>(&m_pClimbEnt));
        statsTail();
        return;
    }
    default:
        break;
    }
    statsTail();
}

void CTaskSimpleSwim::ProcessSwimmingResistance(CPed* ped) {
    const float timeStep = timerTimeStep;
    float resistance = -1.0f;
    CVector speed{0.0f, 0.0f, 0.0f};
    const float* matrix = At<float*>(ped, 0x18);
    const float forceA = At<float>(ped, 0x61C);
    const float forceB = At<float>(ped, 0x620);
    switch (m_nSwimState) {
    case 0:
    case 1:
    case 2: {
        const float ts = std::fmax(timeStep, 0.001f);
        void* assoc311 = Assoc(ped, 311);
        void* assoc312 = Assoc(ped, 312);
        float amount = 0.0f;
        float rest = 1.0f;
        if (assoc311) {
            amount = At<float>(assoc311, 0x30) * 0.4f;
            rest = 1.0f - At<float>(assoc311, 0x30);
        }
        if (assoc312) {
            rest -= At<float>(assoc312, 0x30);
            amount += At<float>(assoc312, 0x30) * 0.2f;
        }
        resistance = amount + std::fmax(rest, 0.0f) * 0.55f;
        speed = {(forceA * matrix[0] + forceB * matrix[4]) / ts,
                 (forceA * matrix[1] + forceB * matrix[5]) / ts,
                 (forceA * matrix[2] + forceB * matrix[6]) / ts};
        break;
    }
    case 3: {
        const float ts = std::fmax(timeStep, 0.001f);
        speed.x = (forceA * matrix[0] + forceB * matrix[4]) / ts;
        speed.y = (forceA * matrix[1] + forceB * matrix[5]) / ts;
        void* assoc = Assoc(ped, 313);
        if (assoc)
            speed.z = At<float>(assoc, 0x38) * -0.1f /
                      AssocTotal(assoc);
        else
            speed.z =
                (forceA * matrix[2] + forceB * matrix[6]) / ts;
        break;
    }
    case 4: {
        const float ts = std::fmax(timeStep, 0.001f);
        const float cosDive = std::cos(m_fDiveAngle);
        speed = {(forceA * matrix[0] +
                  forceB * cosDive * matrix[4]) /
                     ts,
                 (forceA * matrix[1] +
                  forceB * cosDive * matrix[5]) /
                     ts,
                 (forceA * matrix[2] +
                  forceB * cosDive * matrix[6]) /
                         ts +
                     forceB * std::sin(m_fDiveAngle) / ts +
                     0.0075f};
        break;
    }
    case 5: {
        void* assoc = Assoc(ped, 128);
        if (!assoc)
            assoc = Assoc(ped, 316);
        if (assoc && At<float>(assoc, 0x38) < AssocTotal(assoc) &&
            (At<float>(assoc, 0x30) >= 1.0f ||
             At<float>(assoc, 0x34) > 0.0f))
            ExtApplyMoveForce(ped, 0.0f, 0.0f,
                              At<float>(ped, 0xB0) * 0.0024f *
                                  timeStep);
        return;
    }
    default:
        break;
    }
    At<CVector>(ped, 0x68) = speed;
    CVector& pos = EntityPos(ped);
    float water = 0.0f;
    if (ExtGetWaterLevel(pos.x + timeStep * speed.x,
                         pos.y + timeStep * speed.y, pos.z,
                         &water, true, nullptr)) {
        if (m_nSwimState == 4 && m_fDiveSurfaceSpeed >= 0.0f) {
            if (water < pos.z + 0.65f &&
                m_fDiveAngle > 0.7853981852531433f) {
                m_nSwimState = 0;
                m_fDiveSurfaceSpeed = 0.0f;
            } else if (m_fDiveAngle < 0.0f) {
                if (water <
                    pos.z - std::sin(m_fDiveAngle) + 0.65f) {
                    m_fDiveSurfaceSpeed += 0.002f * timeStep;
                    if (m_fDiveSurfaceSpeed > 0.05f)
                        m_fDiveSurfaceSpeed = 0.05f;
                    m_fDiveAngle +=
                        m_fDiveSurfaceSpeed * timeStep;
                } else {
                    m_fDiveSurfaceSpeed =
                        m_fDiveSurfaceSpeed > 0.001f
                            ? m_fDiveSurfaceSpeed * 0.95f
                            : 0.0f;
                    m_fDiveAngle +=
                        m_fDiveSurfaceSpeed * timeStep;
                }
            } else if (water >= pos.z + 0.65f) {
                m_fDiveSurfaceSpeed =
                    m_fDiveSurfaceSpeed > 0.001f
                        ? m_fDiveSurfaceSpeed * 0.95f
                        : 0.0f;
                m_fDiveAngle += m_fDiveSurfaceSpeed * timeStep;
            } else {
                if (m_fDiveSurfaceSpeed > 0.025f)
                    m_fDiveSurfaceSpeed *= 0.95f;
                if (m_fDiveSurfaceSpeed < 0.025f)
                    m_fDiveSurfaceSpeed = std::fmin(
                        m_fDiveSurfaceSpeed + 0.002f * timeStep,
                        0.025f);
                m_fDiveAngle += m_fDiveSurfaceSpeed * timeStep;
                resistance =
                    0.2f + m_fDiveAngle / 0.7853981852531433f *
                               0.75f * 0.35f;
            }
        }
        if (resistance > 0.0f) {
            float delta = (water - (resistance + pos.z)) / timeStep;
            delta = std::fmax(-0.1f * timeStep,
                              std::fmin(0.1f * timeStep, delta));
            float adjust = delta - At<float>(ped, 0x70);
            adjust = std::fmax(-0.02f * timeStep,
                               std::fmin(0.02f * timeStep, adjust));
            At<float>(ped, 0x70) += adjust;
        }
    }
    if (pos.z < -69.0f) {
        pos.z = -69.0f;
        At<float>(ped, 0x70) =
            std::fmax(At<float>(ped, 0x70), 0.0f);
    }
}

void CTaskSimpleSwim::CreateFxSystem(CPed* ped,
                                     RwMatrixTag* matrix) {
    (void)ped;
    CVector zero{0.0f, 0.0f, 0.0f};
    m_pFxSys = reinterpret_cast<FxSystem_c*>(ExtCreateFxSystem(
        gFxMan, "water_ripples", &zero, matrix, 0));
    if (m_pFxSys) {
        ExtFxCopyParentMatrix(m_pFxSys);
        ExtFxPlay(m_pFxSys);
    }
}

void CTaskSimpleSwim::ProcessEffects(CPed* ped) {
    const CVector& pos = EntityPos(ped);
    CVector forward;
    if (const float* matrix = At<float*>(ped, 0x18)) {
        forward = {matrix[4], matrix[5], matrix[6]};
    } else {
        const float heading = At<float>(ped, 0x14);
        forward = {-std::sin(heading), std::cos(heading), 0.0f};
    }
    CVector effectPos{pos.x + forward.x * 0.4f,
                      pos.y + forward.y * 0.4f,
                      pos.z + forward.z * 0.4f};
    if (PlayerData(ped))
        effectPos.z = At<float>(PlayerData(ped), 0xAC);
    else
        effectPos.z += 0.5f;

    if (m_nSwimState == 0) {
        void* matrix = ExtRwMatrixCreate();
        At<CVector>(matrix, 0x30) = effectPos;
        ExtRwMatrixUpdate(matrix);
        if (!m_pFxSys)
            CreateFxSystem(ped,
                           reinterpret_cast<RwMatrixTag*>(matrix));
        if (m_pFxSys) {
            ExtFxSetMatrix(m_pFxSys, matrix);
            ExtFxSetLocalParticles(m_pFxSys, 1);
        }
        ExtRwMatrixDestroy(matrix);
    } else {
        DestroyFxSystem();
    }

    if (m_nSwimState == 3) {
        if (!m_playedDiveSplash) {
            ExtTriggerWaterSplash(gFx, effectPos);
            m_playedDiveSplash = 1;
            AudioEvent(ped, 75);
        }
        return;
    }
    m_playedDiveSplash = 0;
    if (m_nSwimState >= 1 && m_nSwimState <= 3) {
        if (static_cast<uint32>(timerMs - m_nLastParticleTime) >=
            101) {
            m_nLastParticleTime = static_cast<int32>(timerMs);
            const float* matrix = At<float*>(ped, 0x18);
            const float angle = ExtLimitAngle(
                ExtGetAngleBetweenPoints(matrix[4], matrix[5],
                                         0.0f, 0.0f));
            alignas(8) char mult[0x20];
            ExtFxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f, angle + 180.0f,
                             0.4f, 0.0f, 0.5f);
            CVector zero{0.0f, 0.0f, 0.0f};
            ExtFxAddParticle(At<void*>(gFx, 0x68), &effectPos,
                             &zero, 0.0f, mult, 1.2f,
                             angle + 180.0f, 0.6f, 0);
        }
        AudioEvent(ped, 76);
        if (m_nSwimState == 2) {
            void* hierarchy = ExtGetAnimHierarchy(Clump(ped));
            const int32 boneIds[] = {24, 34, 53, 43};
            for (int32 boneId : boneIds) {
                const int32 index =
                    ExtRpHAnimIDGetIndex(hierarchy, boneId);
                char* matrices = static_cast<char*>(
                    ExtGetMatrixArray(hierarchy));
                char* bone = matrices + index * 0x40;
                if (std::fabs(At<float>(bone, 0x38) - pos.z) <
                    0.05f) {
                    void* fx = ExtCreateFxSystem(
                        gFxMan, "water_swim", bone + 0x30, nullptr,
                        0);
                    if (fx) {
                        ExtFxPlayAndKill(fx);
                        AudioEvent(ped, 74);
                    }
                }
            }
        }
        return;
    }
    if (m_nSwimState == 4 &&
        static_cast<uint32>(timerMs - m_nLastParticleTime) >= 101) {
        m_nLastParticleTime = static_cast<int32>(timerMs);
        int32 chance = 5;
        if (ExtIsPlayer(ped))
            chance = static_cast<int32>(
                (100.0f - At<float>(PlayerData(ped), 0x58) /
                                  ExtGetFatAndMuscleModifier(8) *
                              100.0f) /
                3.0f);
        const int32 roll = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 100.0f);
        if (chance > roll) {
            void* hierarchy = ExtGetAnimHierarchy(Clump(ped));
            char* matrices =
                static_cast<char*>(ExtGetMatrixArray(hierarchy));
            CVector bubblePos = At<CVector>(matrices, 0xF0);
            alignas(8) static char fxMults[0x20];
            static const bool fxMultsInit = [&]() {
                ExtFxPrtMultCtor(fxMults, 1.0f, 1.0f, 1.0f, 0.25f,
                                 0.3f, 0.0f, 0.5f);
                return true;
            }();
            (void)fxMultsInit;
            CVector dir{0.0f, 0.0f, 2.0f};
            ExtFxAddParticle(At<void*>(gFx, 0x10), &bubblePos,
                             &dir, 0.0f, fxMults, 1.2f, -1.0f,
                             0.6f, 0);
        }
    }
}

void CTaskSimpleSwim::ApplyRollAndPitch(CPed* ped) {
    float orientation[2] = {m_fRollTorso, m_fPitchTorso};
    ExtRotateTorso(reinterpret_cast<char*>(ped) + 0x678,
                   At<void*>(ped, 0x5A0), orientation, false);
    void* rwMatrix = nullptr;
    if (void* clump = Clump(ped)) {
        void* frame = At<void*>(clump, 0x8);
        rwMatrix = static_cast<char*>(frame) + 0x20;
    }
    alignas(8) char matrix[0x50];
    alignas(8) char rotation[0x50];
    alignas(8) char result[0x50];
    ExtMatrixCtor(matrix, rwMatrix, false);
    std::memset(rotation + 0x40, 0, 12);
    ExtMatrixSetTranslate(rotation, 0.0f, 0.0f, 0.0f);
    ExtMatrixRotateY(rotation, m_fRollAngle);
    ExtMatrixRotateX(rotation, m_fDiveAngle);
    ExtMatrixMultiply(result, matrix, rotation);
    ExtMatrixAssign(matrix, result);
    ExtMatrixDtor(result);
    ExtMatrixUpdateRW(matrix);
    ExtUpdateRwFrame(ped);
    ExtMatrixDtor(rotation);
    ExtMatrixDtor(matrix);
}

CTask* CTaskSimpleSwim::Clone() const {
    return new CTaskSimpleSwim(&m_vecTargetPos, m_pTargetPed);
}

int32 CTaskSimpleSwim::GetTaskType() const { return 1304; }

void CTaskSimpleSwim::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1304) {
        ExtClassSerializeError(1304, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetPed ? ExtGetPedRef(m_pTargetPed) : -1);
    SaveValue<CVector>(m_vecTargetPos);
}

CTask* CTaskSimpleSwim::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CPed* targetPed =
        ref == -1 ? nullptr
                  : reinterpret_cast<CPed*>(ExtGetPed(ref));
    const CVector targetPos = LoadValue<CVector>();
    return new CTaskSimpleSwim(&targetPos, targetPed);
}
