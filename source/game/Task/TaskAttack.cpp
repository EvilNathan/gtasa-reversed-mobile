// CTaskSimpleFight — see TaskAttack.h. Bodies reimplemented
// from the arm64 disassembly at 0x55EF0C (LoadMeleeData),
// 0x561BF4/0x561CA4 (GetHitLevel/GetHitSound),
// 0x5D9A38..0x5DCECC (the rest) and 0x5EDD2C/0x5EDDD8
// (Clone/GetTaskType) of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x18 matrix*,
//     +0x20 clump, +0x28 flags (uint64), +0x32 model index
//     (int16), +0x5A type byte (& 7; 3 = ped), +0x64 physical
//     flags (int32), +0x68 velocity, +0x188 float (blood amount
//     source), +0x198 ped audio entity, +0x470 weapon audio
//     entity, +0x538 ped intelligence*, +0x540 player data*,
//     +0x550 move state (int32), +0x587 flag byte (bit 2),
//     +0x630 anim group (int32), +0x6A4 int32, +0x6AC float
//     (health-like), +0x6C4 heading, +0x6C8 desired heading,
//     +0x6D8 entity*, +0x708 ptr, +0x728 ptr (-> +0x28 float),
//     weapon slots at +0x730 + slot*0x20 (slot int8 at +0x8DC,
//     weapon type int32 at slot base), +0x8F0 last strike pos,
//     +0x8FD/+0x8FE bytes (combo/flags sources).
//   Player data (ped+0x540): +0x18 ptr, +0x20 float, +0x48
//     flag byte (bit 1).
//   CAnimBlendAssociation: +0x28 hierarchy* (-> +0x18 total
//     time), +0x30 blend amount, +0x34 blend delta, +0x38
//     current time, +0x3C speed, +0x44 anim id (uint16),
//     +0x46 flags (uint16; bit 0 playing).
//   CMatrix: right +0x00, up +0x10, at +0x20, pos +0x30.
//   CWeaponInfo: +0x6E combo byte. CAnimBlock: +0x10 loaded
//     byte, stride 0x20. CAnimBlendAssocGroup: first ptr is the
//     block*, stride 0x20. Model info: +0x24 bound radius,
//     +0x30 col model*.

#include "TaskAttack.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// C++ linkage (asm labels still name the original symbols) so
// returning CVector by value stays warning-free.
CVector ExtGetBoundCentre(const void* entity)
    asm("_ZNK7CEntity14GetBoundCentreEv");
CVector ExtMatrixTimesVector(const void* matrix,
                             const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

namespace {

// --- raw-offset accessors --------------------------------------
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

// Entity position: matrix pos when a matrix exists, else the
// simple-transform position (TERAMATI everywhere below).
const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
void EnsureMatrix(void* entity); // defined with the externals

CVector VecSub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
CVector VecScale(const CVector& a, float scale) {
    return CVector(a.x * scale, a.y * scale, a.z * scale);
}

int32 WeaponType(const void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, slot * 0x20 + 0x730);
}

// Combo data for m_nComboSet, indexed combo-4 with no clamp
// (quirk: combo < 4 reads before m_aComboData).
tMeleeComboSet& ComboData(int32 comboSet) {
    return CTaskSimpleFight::m_aComboData[comboSet - 4];
}

// --- externals (asm labels, original mangled names) ------------
using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtGetBonePosition(void* ped, CVector& out, uint32 bone,
                        bool update)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
bool ExtPadGetTarget(void* pad, bool a) asm("_ZN4CPad9GetTargetEb");
int32 ExtGetInputType() asm("_ZN4CHID12GetInputTypeEv");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void* ExtAddAnimation(void* clump, int32 group, int32 anim)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
const char* ExtGetAnimBlockName(int32 group)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
const char* ExtGetAnimGroupName(int32 group)
    asm("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
float ExtGetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void ExtBreakGlassPhysically(CVector pos, float radius)
    asm("_ZN6CGlass20BreakGlassPhysicallyE7CVectorf");
void ExtFindObjectsInRange(const CVector& pos, float radius,
                           bool a, int16* count, int16 max,
                           void** entities, bool b, bool c, bool d,
                           bool e, bool f)
    asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
void ExtMatrixCopyCtor(void* self, const void* other)
    asm("_ZN7CMatrixC1ERKS_");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
void ExtSetTranslateOnly(void* matrix, float x, float y, float z)
    asm("_ZN7CMatrix16SetTranslateOnlyEfff");
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void* ExtAnimatePedColModelSkinnedWorld(void* modelInfo,
                                        void* clump)
    asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump");
int32 ExtProcessColModels(const void* matrixA, void* colModelA,
                          const void* matrixB, void* colModelB,
                          void* colPoints, void* colPoints2,
                          float* a, bool b)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
void ExtColSphereSet(void* sphere, float radius,
                     const CVector& centre, uint8 surface,
                     uint8 piece, uint8 lighting)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
void* ExtGetTaskDuck(const void* intelligence, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* ExtGetTaskFighting(const void* intelligence)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* ExtGetActiveTask(const void* manager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* ExtGetSimplestActiveTask(const void* manager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void ExtPedAudioEvent(void* audio, int32 event, float a, float b,
                      void* physical, uint8 c, int32 delay,
                      uint32 d)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void ExtWeaponAudioEvent(void* audio, int32 event)
    asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
int32 ExtComputePedShotSide(const void* ped, const CVector& pos)
    asm("_ZN20CPedGeometryAnalyser18ComputePedShotSideERK4CPedRK7CVector");
bool ExtGenerateDamageEvent(void* ped, void* entity, int32 weapon,
                            int32 damage, int32 piece, int32 side)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
void ExtReportCrime(int32 crime, void* entity, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void ExtAddPunchImpact(void* fx, CVector& pos, CVector& dir,
                       int32 a)
    asm("_ZN4Fx_c14AddPunchImpactER7CVectorS1_i");
void ExtAddBlood(void* fx, CVector& pos, CVector& dir, int32 a,
                 float b)
    asm("_ZN4Fx_c8AddBloodER7CVectorS1_if");
void ExtAddSparks(void* fx, CVector& pos, CVector& dir, float a,
                  int32 b, CVector c, uint8 d, float e, float f)
    asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff");
void ExtObjectDamage(void* object, float damage, CVector* pos,
                     CVector* dir, void* entity, int32 weapon)
    asm("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType");
void ExtAddToMovingList(void* physical)
    asm("_ZN9CPhysical15AddToMovingListEv");
void ExtApplyForce(void* physical, CVector force, CVector point,
                   bool a)
    asm("_ZN9CPhysical10ApplyForceE7CVectorS0_b");
bool ExtKickingWhenDown() asm("_ZN13CLocalisation15KickingWhenDownEv");
void ExtVectorNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD1Ev");
void ExtEventVehicleDamageCtor(void* self, void* vehicle,
                               void* entity, int32 weapon)
    asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
void ExtEventVehicleDamageDtor(void* self)
    asm("_ZN19CEventVehicleDamageD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
uint64 ExtOpenFile(const char* path, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void ExtCloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
char* ExtLoadLine(uint64 file) asm("_ZN11CFileLoader8LoadLineEy");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* ExtRpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");

// Globals (original symbols).
extern float ExtTimerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ExtTimerMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* ExtAnimAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern char ExtAnimBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern int32 ExtNumAnimAssocDefinitions
    asm("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
extern void** ExtModelInfoPtrs
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ExtTempColPts[] asm("_ZN6CWorld13m_aTempColPtsE");
extern int32 ExtChainCountLimit asm("CHAIN_COUNT_LIMIT");
extern char ExtTheCamera[] asm("TheCamera");
extern char ExtFx[] asm("g_fx");
extern void* ExtEventSoundQuietVTable[]
    asm("_ZTV16CEventSoundQuiet");
extern void* ExtEventVehicleDamageWeaponVTable[]
    asm("_ZTV25CEventVehicleDamageWeapon");
} // extern "C"

// AE_DOUBLE_HIT_DELAYS_MS (file-local in the original, TERAMATI
// values at 0x75EEC8; only indices 0..2 are ever read).
const int32 kDoubleHitDelaysMs[3] = {300, 400, 500};

void EnsureMatrix(void* entity) {
    if (!At<void*>(entity, 0x18)) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(reinterpret_cast<char*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
    }
}

// Anim-block reference bookkeeping shared by the ctor/dtor path,
// ProcessPed and GetAvailableComboSet (inlined in the original
// at each site; the block pointer is assocGroups[group] with a
// name lookup fallback, TERAMATI).
void* AnimBlockForGroup(int32 group) {
    void* block = At<void*>(ExtAnimAssocGroups, group * 0x20);
    if (!block)
        block = ExtGetAnimationBlock(ExtGetAnimBlockName(group));
    return block;
}
int32 AnimBlockIndex(const void* block) {
    return static_cast<int32>(
        (static_cast<const char*>(block) - ExtAnimBlocks) >> 5);
}

// Strike damage shared by GetStrikeDamage/FightHitPed/
// FightHitCar/FightHitObj (inlined in the original): combo
// damage scaled by player stats / weapon type. The 50.0 and
// ped+0x728->+0x28 branches are TERAMATI; what they name is
// BELUM TERBUKTI.
float StrikeDamage(int32 comboSet, int32 move, void* ped) {
    float damage = static_cast<float>(
        ComboData(comboSet).aDamage[move]);
    if (ExtIsPlayer(ped)) {
        void* playerData = At<void*>(ped, 0x540);
        if (At<uint8>(playerData, 0x48) & 2)
            return 50.0f;
        return ExtGetFatAndMuscleModifier(4) * damage;
    }
    const int32 weapon = WeaponType(ped);
    if (weapon == 0) {
        void* ptr = At<void*>(ped, 0x728);
        return At<float>(ptr, 0x28) * damage;
    }
    if (weapon == 1)
        damage *= 1.5f;
    return damage;
}

// Double-hit audio shared by ProcessPed/FightHitPed (inlined in
// the original): a second alt-hit event for combo 5, moves 0..2.
void DoubleHitAudio(void* ped, int32 comboSet, int32 move,
                    const int32* sounds, float volume) {
    if (comboSet == 5 && static_cast<uint32>(move) <= 2) {
        ExtPedAudioEvent(reinterpret_cast<char*>(ped) + 0x198,
                         sounds[move], volume, 1.0f, ped, 0,
                         kDoubleHitDelaysMs[move], 0);
    }
}

// CEventSoundQuiet on the stack, added to the global group
// (inlined in FightStrike/FightHitPed; field writes TERAMATI:
// vtable, source entity at +0x18 with a registered reference,
// the packed constants at +0x20, time/position filled only when
// the +0x24 word is -1 — which the constant makes it, quirk
// kept as written).
void AddSoundQuietEvent(void* entity, uint64 packed) {
    alignas(8) char event[0x38];
    ExtEventEditableResponseCtor(event);
    At<void*>(event, 0) = ExtEventSoundQuietVTable + 2;
    At<void*>(event, 0x18) = entity;
    At<uint64>(event, 0x20) = packed;
    At<int32>(event, 0x28) = 0;
    if (entity)
        ExtRegisterReference(entity,
                             reinterpret_cast<void**>(event + 0x18));
    if (At<int32>(event, 0x24) == -1) {
        void* source = At<void*>(event, 0x18);
        At<uint32>(event, 0x24) = ExtTimerMilliseconds;
        At<CVector>(event, 0x28) = EntityPos(source);
    }
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
    void* source = At<void*>(event, 0x18);
    At<void*>(event, 0) = ExtEventSoundQuietVTable + 2;
    if (source)
        ExtCleanUpOldReference(
            source, reinterpret_cast<void**>(event + 0x18));
    ExtEventEditableResponseDtor(event);
}

} // namespace

// --- statics ----------------------------------------------------
tMeleeComboSet CTaskSimpleFight::m_aComboData[13];
CVector CTaskSimpleFight::m_aHitOffset[7];
CColModel CTaskSimpleFight::m_sStrikeColModel;
CCollisionData CTaskSimpleFight::m_sStrikeColData;
CColSphere CTaskSimpleFight::m_sStrikeSpheres[1];

// --- ctor / dtor / clone ---------------------------------------
// 0x5D9A38. m_bIsFinished=false, m_bIsInControl=true (one
// 0x0100 halfword), required group 0x21, combo/move -1,
// next=command, last=0.
CTaskSimpleFight::CTaskSimpleFight(CEntity* target, int32 command,
                                   uint32 idlePeriod)
    : m_bIsFinished(false),
      m_bIsInControl(true),
      m_bAnimsReferenced(false),
      m_pad13(0),
      m_nRequiredAnimGroup(static_cast<AssocGroupId>(0x21)),
      m_nIdlePeriod(0),
      m_nIdleCounter(0),
      m_nContinueStrike(0),
      m_nChainCounter(0),
      m_pad1E{0, 0},
      m_pTargetEntity(target),
      m_pAnim(nullptr),
      m_pIdleAnim(nullptr),
      m_nComboSet(-1),
      m_nCurrentMove(-1),
      m_nNextCommand(static_cast<int8>(command)),
      m_nLastCommand(0),
      m_pad3C{0, 0, 0, 0} {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    m_nIdlePeriod = static_cast<uint16>(
        (idlePeriod >> 5) < 0x753 ? idlePeriod : 0xEA60);
}

// 0x5D9AD4. Anim callbacks are reset to the default, not
// deleted; the anim-block reference is dropped only when the
// required group is not 0x21 (TERAMATI).
CTaskSimpleFight::~CTaskSimpleFight() {
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    if (m_pAnim)
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    if (m_pIdleAnim)
        ExtSetDeleteCallback(m_pIdleAnim, ExtDefaultAnimCB, nullptr);
    if (m_bAnimsReferenced &&
        m_nRequiredAnimGroup != static_cast<AssocGroupId>(0x21)) {
        void* block = At<void*>(ExtAnimAssocGroups,
                                m_nRequiredAnimGroup * 0x20);
        ExtRemoveAnimBlockRef(AnimBlockIndex(block));
        m_bAnimsReferenced = false;
    }
}

// 0x5EDD2C. Clone passes the last command as the new next
// command and the idle period through the ctor clamp (quirk).
CTask* CTaskSimpleFight::Clone() const {
    return new CTaskSimpleFight(m_pTargetEntity, m_nLastCommand,
                                m_nIdlePeriod);
}

int32 CTaskSimpleFight::GetTaskType() const { return 1016; }

// 0x5DB9A0
bool CTaskSimpleFight::ControlFight(CEntity* target,
                                    int8 command) {
    m_bIsInControl = true;
    if (m_pTargetEntity != target) {
        if (m_pTargetEntity)
            ExtCleanUpOldReference(
                m_pTargetEntity,
                reinterpret_cast<void**>(&m_pTargetEntity));
        m_pTargetEntity = target;
        if (m_pTargetEntity)
            ExtRegisterReference(
                m_pTargetEntity,
                reinterpret_cast<void**>(&m_pTargetEntity));
    }
    if (m_nNextCommand < command)
        m_nNextCommand = command;
    return true;
}

// 0x5DBA18
float CTaskSimpleFight::GetRange() const {
    const int32 combo = m_nComboSet < 4 ? 4 : m_nComboSet;
    return ComboData(combo).fGroupRange;
}

// 0x5DA888. data is the owning task (INFERENSI from the call
// sites, TERAMATI offsets).
void CTaskSimpleFight::FinishMeleeAnimCB(
    CAnimBlendAssociation* anim, void* data) {
    auto* task = static_cast<CTaskSimpleFight*>(data);
    if (task->m_pAnim == anim)
        task->m_pAnim = nullptr;
    else if (task->m_pIdleAnim == anim)
        task->m_pIdleAnim = nullptr;
    if (At<uint16>(anim, 0x44) == 0x2F)
        task->m_bIsFinished = true;
    if (!task->m_pIdleAnim) {
        const uint32 last = static_cast<uint8>(task->m_nLastCommand);
        if (last <= 0x11 && (1u << last) & 0x38002u)
            task->m_bIsFinished = true;
    }
}

// --- melee data -------------------------------------------------
// 0x561BF4. First-letter switch (B=3, G=1, L=2, else strcmp
// HL=4 / LL=5 / GL=6 / other=7; TERAMATI table).
uint8 CTaskSimpleFight::GetHitLevel(const char* name) {
    if (std::strcmp(name, "HL") == 0)
        return 4;
    if (std::strcmp(name, "LL") == 0)
        return 5;
    if (std::strcmp(name, "GL") == 0)
        return 6;
    switch (name[0]) {
    case 'B': return 3;
    case 'G': return 1;
    case 'L': return 2;
    default: return 7;
    }
}

// 0x561CA4
int16 CTaskSimpleFight::GetHitSound(int32 index) {
    switch (index) {
    case 1: return 0x3E;
    case 2: return 0x3D;
    case 3: return 0x3F;
    case 4: return 0x40;
    case 5: return 0x41;
    case 6: return 0x42;
    case 7: return 0x43;
    case 8: return 0x44;
    default: return 0x3E;
    }
}

// 0x5DCDD4. Unknown names fall back to MCOMBO_UNARMED_1.
eMeleeCombo CTaskSimpleFight::GetComboType(char* name) {
    if (std::strcmp(name, "UNARMED") == 0)
        return MCOMBO_UNARMED_1;
    if (std::strcmp(name, "BBALLBAT") == 0)
        return MCOMBO_BBALLBAT;
    if (std::strcmp(name, "KNIFE") == 0)
        return MCOMBO_KNIFE;
    if (std::strcmp(name, "GOLFCLUB") == 0)
        return MCOMBO_GOLFCLUB;
    if (std::strcmp(name, "SWORD") == 0)
        return MCOMBO_SWORD;
    if (std::strcmp(name, "CHAINSAW") == 0)
        return MCOMBO_CHAINSAW;
    if (std::strcmp(name, "DILDO") == 0)
        return MCOMBO_DILDO;
    if (std::strcmp(name, "FLOWERS") == 0)
        return MCOMBO_FLOWERS;
    return MCOMBO_UNARMED_1;
}

// 0x55EF0C. Defaults first (TERAMATI constants), then
// DATA\melee.dat. Line grammar by position inside a combo
// (TERAMATI switch on the line counter): 0 anim group name,
// 1 range, 2..6 the five moves, 7 block loop, 8 flags; a
// START_LEVELS section fills m_aHitOffset. Times are scaled by
// 1/30 (0.033333335f). The combo index only advances on
// END_COMBO when a combo was open (quirk).
void CTaskSimpleFight::LoadMeleeData() {
    for (auto& combo : m_aComboData) {
        combo.nAnimGroup = 0x21;
        combo.fGroupRange = 100.0f;
        for (int32 i = 0; i < 5; ++i) {
            combo.aFireTime[i] = 100.0f;
            combo.aComboTime[i] = 100.0f;
            combo.aRadius[i] = 1.0f;
            combo.aHitLevel[i] = 7;
            combo.aDamage[i] = 0;
            combo.aHitSound[i] = 0;
            combo.aAltHitSound[i] = 0;
        }
        combo.aHitLevel[0] = 7;
        combo.aHitLevel[1] = 7;
        combo.aHitLevel[2] = 7;
        combo.aGroundLoopStart = 1.0f;
        combo.aBlockLoopStart = 0.0f;
        combo.aBlockLoopEnd = 100.0f;
        combo.nFlags = 0;
    }
    // Hit offsets (TERAMATI qword constants): alternating
    // (0,0.75,0) / (0.75,0,0) with z 0.75 on the even entries.
    m_aHitOffset[0] = CVector(0.0f, 0.75f, 0.75f);
    m_aHitOffset[1] = CVector(0.75f, 0.0f, 0.0f);
    m_aHitOffset[2] = CVector(0.0f, 0.75f, 0.75f);
    m_aHitOffset[3] = CVector(0.75f, 0.0f, 0.0f);
    m_aHitOffset[4] = CVector(0.0f, 0.75f, 0.75f);
    m_aHitOffset[5] = CVector(0.75f, 0.0f, 0.0f);
    m_aHitOffset[6] = CVector(0.0f, 0.0f, 0.0f);

    const uint64 file = ExtOpenFile("DATA\\melee.dat", "rb");
    char* line = ExtLoadLine(file);
    if (!line) {
        ExtCloseFile(file);
        return;
    }
    const float timeScale = 0.03333333507180214f; // 1/30
    bool inCombo = false;
    bool inLevels = false;
    int32 comboIndex = 0; // advances on END_COMBO (see above)
    int32 lineIndex = 0;
    char name[64];
    char word[64];
    while (line) {
        if (line[0] == '#' || line[0] == '\0') {
            line = ExtLoadLine(file);
            continue;
        }
        if (std::strncmp(line, "END_MELEE_DATA", 14) == 0)
            break;
        if (!inCombo && !inLevels) {
            if (std::strncmp(line, "START_COMBO", 11) == 0) {
                inCombo = true;
                lineIndex = 0;
            } else {
                inLevels = std::strncmp(line, "START_LEVELS",
                                        12) == 0;
                lineIndex = 0;
            }
        } else if (std::strncmp(line, "END_COMBO", 9) == 0) {
            if (inCombo)
                ++comboIndex;
            inCombo = false;
            inLevels = false;
            lineIndex = 0;
        } else if (inLevels) {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            std::sscanf(line, "%s %f %f %f", name, &x, &y, &z);
            m_aHitOffset[lineIndex] = CVector(x, y, z);
            ++lineIndex;
            inLevels = true;
        } else if (lineIndex <= 8) {
            tMeleeComboSet& combo = m_aComboData[comboIndex];
            switch (lineIndex) {
            case 0: { // anim group name
                std::sscanf(line, "%s %s", name, word);
                for (int32 i = 0;
                     i < ExtNumAnimAssocDefinitions; ++i) {
                    if (std::strcmp(word,
                                    ExtGetAnimGroupName(i)) == 0) {
                        combo.nAnimGroup = i;
                        break;
                    }
                }
                break;
            }
            case 1: { // range
                float range = 0.0f;
                std::sscanf(line, "%s %f", name, &range);
                combo.fGroupRange = range;
                break;
            }
            case 7: { // block loop start/end
                float start = 0.0f, end = 0.0f;
                std::sscanf(line, "%s %f %f", name, &start, &end);
                combo.aBlockLoopStart = start * timeScale;
                combo.aBlockLoopEnd = end * timeScale;
                break;
            }
            case 8: { // flags (hex)
                int32 flags = 0;
                std::sscanf(line, "%s %x", name, &flags);
                combo.nFlags = static_cast<uint16>(flags);
                break;
            }
            default: { // moves 2..6 -> move index lineIndex-2
                float fire = 0.0f, comboTime = 0.0f;
                float radius = 0.0f, ground = 0.0f;
                int32 damage = 0, hitSound = 0, altSound = 0;
                // The original zeroes the ground-loop float
                // before sscanf (TERAMATI); the rest keep
                // whatever was on the stack if unparsed.
                std::sscanf(line, "%s %f %f %f %s %d %d %d %f",
                            name, &fire, &comboTime, &radius,
                            word, &damage, &hitSound, &altSound,
                            &ground);
                const int32 move = lineIndex - 2;
                combo.aFireTime[move] = fire * timeScale;
                combo.aComboTime[move] = comboTime * timeScale;
                combo.aRadius[move] = radius;
                combo.aHitLevel[move] = GetHitLevel(word);
                combo.aDamage[move] =
                    static_cast<uint8>(damage);
                combo.aHitSound[move] =
                    (hitSound - 1 <= 8) ? hitSound + 0x3C : 0x3E;
                combo.aAltHitSound[move] =
                    (altSound - 1 <= 8) ? altSound + 0x3C : 0x3E;
                if (ground > 0.0f)
                    combo.aGroundLoopStart = ground * timeScale;
                break;
            }
            }
            ++lineIndex;
        } else {
            ++lineIndex;
        }
        line = ExtLoadLine(file);
    }
    ExtCloseFile(file);
}

// 0x5D9BA8. Only priorities 1/2 abort; otherwise the task is
// steered to command 1 and reports false. Events of type < 0x20
// and type 0x3C also block the abort (TERAMATI; the type is
// fetched twice on the >= 0x20 path — virtual slot +0x18).
bool CTaskSimpleFight::MakeAbortable(CPed* ped, int32 priority,
                                     const CEvent* event) {
    if (priority != 1 && priority != 2) {
        m_nNextCommand = 1;
        return false;
    }
    if (event) {
        using GetEventType = int32 (*)(const void*);
        auto getType = reinterpret_cast<GetEventType>(
            At<void* const>(At<void* const>(event, 0), 0x18));
        if (getType(event) < 0x20)
            return false;
        if (getType(event) == 0x3C)
            return false;
    }
    if (m_pAnim) {
        if (priority == 2)
            At<float>(m_pAnim, 0x34) = -1000.0f;
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    if (m_pIdleAnim) {
        ExtSetDeleteCallback(m_pIdleAnim, ExtDefaultAnimCB, nullptr);
        if (At<float>(m_pIdleAnim, 0x30) > 0.0f &&
            At<float>(m_pIdleAnim, 0x34) >= 0.0f) {
            ExtBlendAnimation(At<void*>(ped, 0x20),
                              At<int32>(ped, 0x630), 3,
                              priority == 2 ? 1000.0f : 16.0f);
        }
        m_pIdleAnim = nullptr;
    }
    if (ped && ExtIsPlayer(ped)) {
        void* playerData = At<void*>(ped, 0x540);
        At<void*>(playerData, 0x18) = nullptr;
        SetPlayerMoveAnim(reinterpret_cast<CPlayerPed*>(ped));
    }
    m_bIsFinished = true;
    return true;
}

// 0x5D9CEC. Directional move anims 0x29..0x2C blended from the
// player-data move vector at +0x18 (two floats, TERAMATI).
void CTaskSimpleFight::SetPlayerMoveAnim(CPlayerPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    void* anim29 = ExtRpAnimBlendClumpGetAssociation(clump, 0x29);
    void* anim2A = ExtRpAnimBlendClumpGetAssociation(clump, 0x2A);
    void* anim2B = ExtRpAnimBlendClumpGetAssociation(clump, 0x2B);
    void* anim2C = ExtRpAnimBlendClumpGetAssociation(clump, 0x2C);
    void* playerData = At<void*>(ped, 0x540);
    const float s1 = At<float>(playerData, 0x18);
    const float s0 = At<float>(playerData, 0x1C);
    if ((m_nNextCommand == 0 && m_nComboSet == 0) ||
        std::sqrt(s1 * s1 + s0 * s0) < 0.1f) {
        void* anims[4] = {anim29, anim2A, anim2B, anim2C};
        for (void* anim : anims)
            if (anim)
                At<float>(anim, 0x34) = -0.5f;
        m_nComboSet = 0;
        m_nNextCommand = 0;
        m_nCurrentMove = 0;
        return;
    }
    const float denom = std::fabs(s1) + std::fabs(s0);
    const float s9 = s1 / denom;
    const float s8 = s0 / denom;
    auto ensure = [&](void*& anim, int32 id) {
        if (!anim)
            anim = ExtAddAnimation(clump, 0, id);
    };
    if (s9 > 0.0f) {
        if (anim2A)
            At<float>(anim2A, 0x30) = 0.0f;
        ensure(anim2C, 0x2C);
        At<float>(anim2C, 0x30) = -s9;
    } else if (s9 < 0.0f) {
        if (anim2C)
            At<float>(anim2C, 0x30) = 0.0f;
        ensure(anim2A, 0x2A);
        At<float>(anim2A, 0x30) = -s9;
    }
    if (s8 < 0.0f) {
        if (anim2B)
            At<float>(anim2B, 0x30) = 0.0f;
        ensure(anim29, 0x29);
        At<float>(anim29, 0x30) = -s8;
    } else if (s8 > 0.0f) {
        if (anim29)
            At<float>(anim29, 0x30) = 0.0f;
        ensure(anim2B, 0x2B);
        At<float>(anim2B, 0x30) = s8;
    }
    m_nLastCommand = m_nNextCommand;
    m_nComboSet = 1;
    m_nNextCommand = 0;
}

// 0x5DA664. Resolves which combo set the ped can use for a
// command, referencing the anim block when needed; returns 4
// (unarmed) while a block streams in, 0 when no combo applies.
int8 CTaskSimpleFight::GetAvailableComboSet(CPed* ped,
                                            int8 command) {
    if (command < 0) {
        if (m_nRequiredAnimGroup != static_cast<AssocGroupId>(0x21) &&
            !m_bAnimsReferenced) {
            void* block = AnimBlockForGroup(m_nRequiredAnimGroup);
            if (At<uint8>(block, 0x10)) {
                ExtAddAnimBlockRef(AnimBlockIndex(block));
                m_bAnimsReferenced = true;
            }
        }
        return 0;
    }
    const uint32 cmd = static_cast<uint8>(command);
    if (!(((cmd | 2) & 0xFF) == 2 || (cmd - 11) <= 3))
        return 0;
    void* weaponInfo = ExtGetWeaponInfo(WeaponType(ped), 1);
    int32 combo;
    if (command == 12) {
        combo = At<uint8>(ped, 0x8FD);
    } else {
        combo = At<uint8>(weaponInfo, 0x6E);
        if (combo == 4 && (command == 0 || command == 2))
            combo = At<uint8>(ped, 0x8FD);
        else if (command == 0 &&
                 !(ComboData(combo).nFlags & 0x0400))
            return 4;
    }
    const int32 group = ComboData(combo).nAnimGroup;
    if (group == 0x21)
        return static_cast<int8>(combo);
    if (group == m_nRequiredAnimGroup && m_bAnimsReferenced)
        return static_cast<int8>(combo);
    if (group != m_nRequiredAnimGroup && m_bAnimsReferenced) {
        void* old = At<void*>(ExtAnimAssocGroups,
                              m_nRequiredAnimGroup * 0x20);
        ExtRemoveAnimBlockRef(AnimBlockIndex(old));
        m_bAnimsReferenced = false;
    }
    m_nRequiredAnimGroup = static_cast<AssocGroupId>(group);
    void* block = AnimBlockForGroup(group);
    if (At<uint8>(block, 0x10)) {
        ExtAddAnimBlockRef(AnimBlockIndex(block));
        m_bAnimsReferenced = true;
        return static_cast<int8>(combo);
    }
    ExtRequestModel(group + 0x63E7, 8);
    if (static_cast<uint32>(static_cast<uint8>(m_nNextCommand)) -
            11 <=
        3)
        m_nNextCommand = 11;
    return 4;
}

// 0x5DA8F4. Switches on m_nNextCommand (TERAMATI jump table);
// move is the attack move for commands 11..14 only.
void CTaskSimpleFight::StartAnim(CPed* ped, int32 move) {
    if (move < 0) {
        m_nNextCommand = 0;
        return;
    }
    if (m_pAnim) {
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    const int32 command = m_nNextCommand;
    void* clump = At<void*>(ped, 0x20);
    void* playerData = At<void*>(ped, 0x540);
    if (static_cast<uint32>(static_cast<uint8>(command)) <= 0x12) {
        if (command == 0) {
            // Idle.
            m_nComboSet = 0;
            m_nCurrentMove = 0;
            m_nContinueStrike = 0;
            if (At<int32>(ped, 0x550) >= 4 && ExtIsPlayer(ped)) {
                m_bIsFinished = true;
            } else {
                m_nComboSet = GetAvailableComboSet(ped, 0);
                const int32 group =
                    ComboData(m_nComboSet).nAnimGroup;
                if (!m_pIdleAnim) {
                    m_pIdleAnim = static_cast<CAnimBlendAssociation*>(
                        ExtBlendAnimation(clump, group, 0xDF, 4.0f));
                    ExtSetFinishCallback(m_pIdleAnim,
                                         FinishMeleeAnimCB, this);
                } else if (At<float>(m_pIdleAnim, 0x30) < 1.0f &&
                           At<float>(m_pIdleAnim, 0x34) <= 0.0f) {
                    m_pIdleAnim = static_cast<CAnimBlendAssociation*>(
                        ExtBlendAnimation(clump, group, 0xDF, 4.0f));
                }
                if (ExtIsPlayer(ped)) {
                    At<void*>(playerData, 0x18) = nullptr;
                    SetPlayerMoveAnim(
                        reinterpret_cast<CPlayerPed*>(ped));
                }
                m_nComboSet = 0;
            }
        } else if (command == 2) {
            // Block.
            m_nCurrentMove = 0;
            m_nContinueStrike = 0;
            if (!(ComboData(m_nComboSet).nFlags & 0x0200))
                m_nComboSet = 4;
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump,
                                  ComboData(m_nComboSet).nAnimGroup,
                                  0xDE, 8.0f));
            ExtSetFinishCallback(m_pAnim, FinishMeleeAnimCB, this);
        } else if (command >= 3 && command <= 10) {
            // Directional moves (non-player only).
            if (!ExtIsPlayer(ped)) {
                m_nContinueStrike = 0;
                m_nComboSet = 1;
                int32 animId;
                if (command <= 6) {
                    m_nCurrentMove = static_cast<int8>(command - 3);
                    animId = command - 3 + 0x29;
                } else if (command == 7) {
                    m_nCurrentMove = 0;
                    animId = 0x2D;
                } else if (command == 8) {
                    m_nCurrentMove = 2;
                    animId = 0x2B;
                } else if (command == 9) {
                    m_nCurrentMove = 2;
                    animId = 0x2E;
                } else {
                    m_nCurrentMove = 2;
                    animId = 0x2B;
                }
                m_pAnim = static_cast<CAnimBlendAssociation*>(
                    ExtBlendAnimation(clump, 0, animId, 8.0f));
                if (command == 3) {
                    ExtSetFinishCallback(m_pAnim,
                                         FinishMeleeAnimCB, this);
                    At<uint16>(m_pAnim, 0x46) |= 4;
                } else {
                    At<uint16>(m_pAnim, 0x46) &=
                        static_cast<uint16>(~2);
                    At<uint16>(m_pAnim, 0x46) &=
                        static_cast<uint16>(~0x20);
                    At<uint16>(m_pAnim, 0x46) |= 8;
                    ExtSetFinishCallback(m_pAnim,
                                         FinishMeleeAnimCB, this);
                }
            }
        } else if (command >= 11 && command <= 14) {
            // Attack.
            m_nCurrentMove = static_cast<int8>(move);
            m_nContinueStrike = 1;
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump,
                                  ComboData(m_nComboSet).nAnimGroup,
                                  move + 0xD6, 8.0f));
            ExtSetFinishCallback(m_pAnim, FinishMeleeAnimCB, this);
            if (move == 3 && At<float>(m_pAnim, 0x38) != 0.0f)
                ExtSetCurrentTime(
                    m_pAnim, ComboData(m_nComboSet).aGroundLoopStart);
            if (playerData) {
                At<float>(m_pAnim, 0x3C) =
                    ExtGetFatAndMuscleModifier(3);
                if (move <= 3)
                    ExtSetMoveState(ped, 1);
            }
        } else {
            // Commands 1, 15..18: move-state anims, not stored.
            const int32 pedGroup = At<int32>(ped, 0x630);
            if (playerData) {
                At<void*>(playerData, 0x18) = nullptr;
                SetPlayerMoveAnim(
                    reinterpret_cast<CPlayerPed*>(ped));
                if (command == 15)
                    ExtBlendAnimation(clump, pedGroup, 3, 4.0f);
                else if (command == 16) {
                    At<float>(playerData, 0x20) = 1.0f;
                    ExtBlendAnimation(clump, pedGroup, 0, 8.0f);
                } else if (command == 17) {
                    At<float>(playerData, 0x20) = 2.0f;
                    ExtBlendAnimation(clump, pedGroup, 1, 8.0f);
                } else if (command == 18) {
                    if ((At<uint8>(ped, 0x587) & 4) &&
                        ExtGetTaskDuck(At<void*>(ped, 0x538), true))
                        ExtBlendAnimation(clump, 0, 0x37, 4.0f);
                    else
                        ExtBlendAnimation(clump, pedGroup, 3, 2.0f);
                } else
                    ExtBlendAnimation(clump, pedGroup, 3, 2.0f);
            } else {
                if (command == 16) {
                    ExtSetMoveState(ped, 4);
                    At<int32>(ped, 0x6A4) = At<int32>(ped, 0x550);
                    ExtBlendAnimation(clump, pedGroup, 0, 8.0f);
                } else if (command == 17) {
                    ExtSetMoveState(ped, 6);
                    At<int32>(ped, 0x6A4) = At<int32>(ped, 0x550);
                    ExtBlendAnimation(clump, pedGroup, 1, 8.0f);
                } else {
                    ExtSetMoveState(ped, 1);
                    At<int32>(ped, 0x6A4) = At<int32>(ped, 0x550);
                    if (command == 15)
                        ExtBlendAnimation(clump, pedGroup, 3, 4.0f);
                    else if (command == 18) {
                        if ((At<uint8>(ped, 0x587) & 4) &&
                            ExtGetTaskDuck(At<void*>(ped, 0x538),
                                           true))
                            ExtBlendAnimation(clump, 0, 0x37, 4.0f);
                        else
                            ExtBlendAnimation(clump, pedGroup, 3,
                                              2.0f);
                    } else
                        ExtBlendAnimation(clump, pedGroup, 3, 2.0f);
                }
            }
            if (m_pIdleAnim)
                At<uint16>(m_pIdleAnim, 0x46) &=
                    static_cast<uint16>(~1);
            else
                m_bIsFinished = true;
            // Quirk: last command becomes 16 for this whole
            // command group (TERAMATI).
            m_nNextCommand = 16;
        }
    }
    m_nLastCommand = m_nNextCommand;
    m_nNextCommand = 0;
}

// Combo flags for ChooseAttackPlayer/AI: low byte/word of
// nFlags, masked by ped+0x8FE for combos 5..7 (TERAMATI).
namespace {
int32 ComboFlags(int32 comboSet, void* ped) {
    if (comboSet < 4)
        return 0;
    int32 flags = ComboData(comboSet).nFlags;
    if (comboSet >= 5 && comboSet <= 7)
        flags &= At<uint8>(ped, 0x8FE);
    return flags;
}

// Face the closest living nearby ped (inlined at every
// ChooseAttackPlayer exit without a target; TERAMATI).
void FaceClosestNearbyPed(void* ped) {
    const CVector& pos = EntityPos(ped);
    const float heading = At<float>(ped, 0x6C4);
    float bestDiff = 1000.0f;
    float bestAngle = -1000.0f;
    void* intelligence = At<void*>(ped, 0x538);
    for (int32 i = 0; i < 16; ++i) {
        void* other = At<void*>(intelligence, 0x228 + i * 8);
        if (!other || !ExtIsAlive(other))
            continue;
        const CVector& otherPos = EntityPos(other);
        const float dx = otherPos.x - pos.x;
        const float dy = otherPos.y - pos.y;
        const float dz = otherPos.z - pos.z;
        if (dx * dx + dy * dy + dz * dz >= 4.0f)
            continue;
        const float angle = std::atan2(-dx, dy);
        float diff = angle - heading;
        if (diff > 3.1415927f)
            diff -= 6.2831855f;
        else if (diff < -3.1415927f)
            diff += 6.2831855f;
        if (std::fabs(diff) < bestDiff) {
            bestDiff = std::fabs(diff);
            bestAngle = angle;
        }
    }
    if (bestAngle > -10.0f)
        At<float>(ped, 0x6C8) = bestAngle;
}
} // namespace

// 0x5DAE0C
int16 CTaskSimpleFight::ChooseAttackPlayer(CPed* ped) {
    const int32 flags = ComboFlags(m_nComboSet, ped);
    const bool attackCommand =
        static_cast<uint32>(static_cast<uint8>(m_nNextCommand)) -
                11 <=
            3 &&
        m_nComboSet >= 4;
    int32 result = attackCommand ? -1 : 1;
    if (result != -1) {
        if (m_pAnim && (m_nCurrentMove == 3 || m_nCurrentMove == 4)) {
            if (At<int32>(ped, 0x550) >= 5) {
                result = 4;
                if (!(flags & 8))
                    m_nComboSet = 4;
            } else if (!FindTargetOnGround(ped)) {
                result = 0;
                m_nChainCounter = 0;
            } else if (m_nNextCommand != m_nLastCommand) {
                return -1;
            } else if (flags & 4) {
                if (m_pTargetEntity &&
                    (At<uint8>(m_pTargetEntity, 0x5A) & 7) == 3 &&
                    (At<uint8>(m_pTargetEntity, 0x587) & 4))
                    m_nComboSet = 4;
                result = 3;
            } else {
                m_nComboSet = 4;
                result = 3;
            }
        } else {
            ExtSetMoveState(ped, 1);
            result = (flags & 2) ? 2 : (flags & 1);
            if (FindTargetOnGround(ped)) {
                result = -1;
            } else if (m_nNextCommand != m_nLastCommand &&
                       m_nChainCounter > ExtChainCountLimit) {
                ++m_nChainCounter;
                const int32 v =
                    m_nNextCommand - m_nLastCommand + m_nCurrentMove;
                const int32 candidate =
                    (v & 1) ? 0 : ((v & 2) ? 1 : 2);
                result = static_cast<uint16>(candidate) >
                                 static_cast<uint16>(result)
                             ? 0
                             : candidate;
            } else {
                result = static_cast<uint16>(m_nCurrentMove) >=
                                 static_cast<uint16>(result)
                             ? -1
                             : m_nCurrentMove;
            }
        }
    }
    if (!m_pTargetEntity)
        FaceClosestNearbyPed(ped);
    return static_cast<int16>(result);
}

// 0x5DB154. rand() scaled by 1/2^31 (TERAMATI constant).
int16 CTaskSimpleFight::ChooseAttackAI(CPed* ped) {
    const int32 flags = ComboFlags(m_nComboSet, ped) & 0xFF;
    const float r = static_cast<float>(std::rand()) *
                    4.656612873077393e-10f;
    if (r > 0.8f && (flags & 2)) {
        bool fallThrough = false;
        if ((flags & 0x40) && m_pTargetEntity &&
            (At<uint8>(m_pTargetEntity, 0x5A) & 7) == 3) {
            void* playerData = At<void*>(m_pTargetEntity, 0x540);
            if (playerData &&
                At<int32>(At<void*>(playerData, 0), 0x2C) >= 1 &&
                At<float>(m_pTargetEntity, 0x6AC) > 20.0f)
                fallThrough = true;
        }
        if (!fallThrough)
            return 2;
    } else if ((flags & 4) && FindTargetOnGround(ped)) {
        return 3;
    }
    return static_cast<int16>(flags & (r > 0.5f ? -1 : 0));
}

// 0x5DBA44. True when this (blocking) task absorbs the hit:
// block anim still playing and the attacker is in front
// (dot >= 0.3), with combo-specific exceptions (TERAMATI).
bool CTaskSimpleFight::BeHitWhileBlocking(CPed* ped,
                                          CPed* attacker,
                                          int8 comboSet,
                                          int8 move) {
    if (m_nLastCommand != 2 || !m_pAnim)
        return false;
    if (At<uint16>(m_pAnim, 0x46) & 1)
        return false;
    void* hierarchy = At<void*>(m_pAnim, 0x28);
    if (At<float>(m_pAnim, 0x38) >= At<float>(hierarchy, 0x18))
        return false;
    const CVector diff = VecSub(EntityPos(attacker), EntityPos(ped));
    EnsureMatrix(ped);
    const CVector& up = At<CVector>(At<void*>(ped, 0x18), 0x10);
    const float dot = diff.x * up.x + diff.y * up.y + diff.z * up.z;
    bool blocked;
    if (comboSet == 7) {
        if (move == 1)
            return false;
        blocked = dot >= 0.3f;
    } else if (comboSet == 9) {
        if (dot < 0.3f)
            return false;
        blocked = m_nComboSet >= 8 && m_nComboSet <= 12;
    } else if (comboSet == 8 || comboSet == 10 || comboSet == 11 ||
               comboSet == 12) {
        if (m_nComboSet == 9)
            return false;
        blocked = dot >= 0.3f;
    } else {
        blocked = dot >= 0.3f;
    }
    if (blocked)
        At<uint16>(m_pAnim, 0x46) |= 1;
    return blocked;
}

// 0x5DBB90
float CTaskSimpleFight::GetStrikeDamage(CPed* ped) {
    return StrikeDamage(m_nComboSet, m_nCurrentMove, ped);
}

// 0x5DC8AC. (Re)builds the shared strike sphere + bounds.
void CTaskSimpleFight::FightSetUpCol(float radius) {
    if (!m_sStrikeColModel.m_pColData) {
        m_sStrikeColModel.m_pColData = &m_sStrikeColData;
        m_sStrikeColData.m_nNoOfSpheres = 1;
        m_sStrikeColData.m_pSphereArray = m_sStrikeSpheres;
    }
    ExtColSphereSet(&m_sStrikeColData.m_pSphereArray[0], radius,
                    CVector(0.0f, 0.0f, 0.0f), 0, 0, 0xFF);
    At<CVector>(&m_sStrikeColModel, 0x0) =
        CVector(-radius, -radius, -radius);
    At<CVector>(&m_sStrikeColModel, 0xC) =
        CVector(radius, radius, radius);
    At<int32>(&m_sStrikeColModel, 0x18) = 0;
    At<uint64>(&m_sStrikeColModel, 0x1C) = 0;
    At<float>(&m_sStrikeColModel, 0x24) = radius;
}

// 0x5DC954. Is there a downed target in kick range in front?
// Range base is m_aHitOffset[1].y (byte 0x1C, TERAMATI) plus
// the move-3 radius; no combo clamp (quirk).
bool CTaskSimpleFight::FindTargetOnGround(CPed* ped) {
    if (!ExtKickingWhenDown())
        return false;
    const float base = At<float>(m_aHitOffset, 0x1C) +
                       ComboData(m_nComboSet).aRadius[3];
    const float rangeSide = base + 0.2f;
    float rangeFront = base + 0.4f;
    const CVector& pos = EntityPos(ped);
    if (m_pTargetEntity) {
        if ((At<uint8>(m_pTargetEntity, 0x5A) & 7) != 3)
            return m_pTargetEntity == At<void*>(ped, 0x6D8);
        void* target = m_pTargetEntity;
        CVector bonePos;
        ExtGetBonePosition(target, bonePos, 3, false);
        if (ExtIsAlive(target) && bonePos.z >= pos.z - 0.2f &&
            (At<uint8>(target, 0x587) & 4))
            rangeFront -= 0.4f;
        void* intelligence = At<void*>(target, 0x538);
        void* task = ExtGetSimplestActiveTask(
            reinterpret_cast<char*>(intelligence) + 8);
        if (task) {
            using GetTaskType = int32 (*)(const void*);
            auto getType = reinterpret_cast<GetTaskType>(
                At<void* const>(At<void* const>(task, 0), 0x28));
            if (getType(task) == 0xCF) {
                void* anim = At<void*>(task, 0x28);
                if (anim && At<float>(anim, 0x38) <
                                At<float>(At<void*>(anim, 0x28),
                                          0x18))
                    return false;
            }
        }
        EnsureMatrix(target);
        const CVector diff = VecSub(EntityPos(target), pos);
        const void* matrix = At<void*>(target, 0x18);
        const CVector& up = At<CVector>(matrix, 0x10);
        const CVector& right = At<CVector>(matrix, 0x0);
        if (std::fabs(diff.x * up.x + diff.y * up.y +
                      diff.z * up.z) >= rangeFront)
            return false;
        if (std::fabs(diff.x * right.x + diff.y * right.y +
                      diff.z * right.z) >= rangeSide)
            return false;
        return true;
    }
    if (!ExtIsPlayer(ped))
        return false;
    void* intelligence = At<void*>(ped, 0x538);
    void* best = nullptr;
    float bestAngle = 0.0f;
    float bestDiff = 0.0f;
    for (int32 i = 0; i < 16; ++i) {
        void* other = At<void*>(intelligence, 0x228 + i * 8);
        if (!other)
            continue;
        CVector bonePos;
        ExtGetBonePosition(other, bonePos, 3, false);
        if (At<int32>(other, 0x54C) != 55 &&
            bonePos.z >= pos.z - 0.2f)
            continue;
        const CVector diff = VecSub(EntityPos(other), pos);
        const void* matrix = At<void*>(other, 0x18);
        const CVector& up = At<CVector>(matrix, 0x10);
        const CVector& right = At<CVector>(matrix, 0x0);
        if (std::fabs(diff.x * up.x + diff.y * up.y +
                      diff.z * up.z) >= rangeFront)
            continue;
        if (std::fabs(diff.x * right.x + diff.y * right.y +
                      diff.z * right.z) >= rangeSide)
            continue;
        const float angle = std::atan2(-diff.x, diff.y);
        float diffAngle = angle - At<float>(ped, 0x6C4);
        if (diffAngle > 3.1415927f)
            diffAngle -= 6.2831855f;
        else if (diffAngle < -3.1415927f)
            diffAngle += 6.2831855f;
        const float absDiff = std::fabs(diffAngle);
        if (absDiff >= 1.04719758f)
            continue;
        bool take;
        if (!best)
            take = true;
        else if (At<float>(best, 0x6AC) > 0.0f)
            take = absDiff < bestDiff;
        else
            take = absDiff < bestDiff ||
                   At<float>(other, 0x6AC) > 0.0f;
        if (take) {
            best = other;
            bestAngle = angle;
            bestDiff = absDiff;
        }
    }
    if (best) {
        At<float>(ped, 0x6C8) = bestAngle;
        return true;
    }
    void* entity = At<void*>(ped, 0x6D8);
    return entity && (At<uint8>(entity, 0x5A) & 7) == 2 &&
           At<int32>(entity, 0x734) == 0;
}

// 0x5DBC40. Applies strike damage to a ped (blocked hits only
// play the alt sound); returns the victim when damage landed.
CPed* CTaskSimpleFight::FightHitPed(CPed* ped, CPed* attacker,
                                    CVector& pos, CVector& hitPos,
                                    int16 piece) {
    (void)hitPos;
    if (ExtIsPlayer(ped)) {
        void* intelligence = At<void*>(ped, 0x538);
        void* task = ExtGetActiveTask(
            reinterpret_cast<char*>(intelligence) + 8);
        if (task) {
            using GetTaskType = int32 (*)(const void*);
            auto getType = reinterpret_cast<GetTaskType>(
                At<void* const>(At<void* const>(task, 0), 0x28));
            if (getType(task) == 0xCD)
                return nullptr;
        }
    }
    void* fighting = ExtGetTaskFighting(At<void*>(ped, 0x538));
    if (fighting) {
        auto* task = static_cast<CTaskSimpleFight*>(fighting);
        if (task->BeHitWhileBlocking(ped, attacker, m_nComboSet,
                                     m_nCurrentMove)) {
            const int32* alt = ComboData(m_nComboSet).aAltHitSound;
            ExtPedAudioEvent(reinterpret_cast<char*>(ped) + 0x198,
                             alt[m_nCurrentMove], -9.0f, 1.0f, ped,
                             0, 0, 0);
            DoubleHitAudio(ped, m_nComboSet, m_nCurrentMove, alt,
                           -9.0f);
            return nullptr;
        }
    }
    ExtGetWeaponInfo(WeaponType(attacker), 1); // result unused
    const float damage = StrikeDamage(m_nComboSet, m_nCurrentMove,
                                      attacker);
    m_nContinueStrike = -1;
    const int32 weapon = WeaponType(attacker);
    const int32 shotSide =
        ExtComputePedShotSide(ped, EntityPos(attacker));
    const bool damageApplied = ExtGenerateDamageEvent(
        ped, attacker, weapon, static_cast<int32>(damage), piece,
        shotSide);
    if (ExtIsPlayer(attacker) && damageApplied)
        ExtFindPlayerPed(-1); // result unused (quirk)
    if (weapon == 9)
        ExtWeaponAudioEvent(reinterpret_cast<char*>(attacker) + 0x470,
                            0x9B);
    const tMeleeComboSet& combo = ComboData(m_nComboSet);
    void* audio = reinterpret_cast<char*>(ped) + 0x198;
    if (shotSide != 0) {
        ExtPedAudioEvent(audio, combo.aAltHitSound[m_nCurrentMove],
                         -9.0f, 1.0f, ped, 0, 0, 0);
        DoubleHitAudio(ped, m_nComboSet, m_nCurrentMove,
                       combo.aAltHitSound, -9.0f);
    } else if (m_nComboSet == 7 && m_nCurrentMove == 1) {
        ExtPedAudioEvent(audio, combo.aHitSound[1], -9.0f, 1.0f,
                         ped, 0, 400, 0);
        ExtPedAudioEvent(
            audio, combo.aHitSound[m_nCurrentMove], -9.0f, 1.0f,
            ped, 0,
            static_cast<int32>(static_cast<uint32>(
                static_cast<float>(kDoubleHitDelaysMs[1]) * 2.8f)),
            0);
    } else {
        ExtPedAudioEvent(audio, combo.aHitSound[m_nCurrentMove],
                         -9.0f, 1.0f, ped, 0, 0, 0);
        DoubleHitAudio(ped, m_nComboSet, m_nCurrentMove,
                       combo.aHitSound, -9.0f);
    }
    if (ExtIsPlayer(attacker))
        ExtSay(attacker, 0x59, 0, 1.0f, 0, 0, 0);
    AddSoundQuietEvent(attacker, 0xFFFFFFFF42DC0000ull);
    int32 chance;
    if (m_nComboSet >= 8 && m_nComboSet <= 12)
        chance = 100;
    else if (m_nComboSet == 4 && m_nCurrentMove == 4)
        chance = -1;
    else
        chance = static_cast<int32>(100.0f -
                                    At<float>(ped, 0x6AC));
    const int32 roll = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 100.0f);
    if (chance > roll) {
        CVector direction = VecSub(EntityPos(ped), EntityPos(attacker));
        ExtVectorNormalise(&direction);
        int32 amount = 8;
        if (!ExtIsAlive(ped)) {
            direction = CVector(0.0f, 0.0f, 2.0f);
        } else if (m_nComboSet >= 8 && m_nComboSet <= 12) {
            direction = VecScale(direction, 1.5f);
            amount = 16;
        }
        CVector bloodPos = pos;
        ExtAddBlood(ExtFx, bloodPos, direction, amount,
                    At<float>(ped, 0x188));
    }
    return damageApplied ? ped : nullptr;
}

// 0x5DC2E8
void CTaskSimpleFight::FightHitCar(CPed* ped, CVehicle* vehicle,
                                   CVector& pos, CVector& hitPos,
                                   int16 piece, uint8 surface) {
    const float damage = StrikeDamage(m_nComboSet, m_nCurrentMove,
                                      ped);
    const int32 weapon = WeaponType(ped);
    if (weapon == 9) {
        void* hierarchy =
            ExtGetAnimHierarchyFromSkinClump(At<void*>(ped, 0x20));
        char* matrices = reinterpret_cast<char*>(
            ExtRpHAnimHierarchyGetMatrixArray(hierarchy));
        const int32 index = ExtRpHAnimIDGetIndex(hierarchy, 24);
        CVector bonePos = At<CVector>(matrices + index * 0x40, 0x30);
        ExtAddSparks(ExtFx, pos, bonePos, 5.0f, 32,
                     CVector(0.0f, 0.0f, 0.0f), 1, 0.3f, 1.0f);
    }
    const float healthBefore = At<float>(vehicle, 0x634);
    using VehicleDamage = void (*)(void*, int32, void*, CVector&,
                                   CVector&, int32, float);
    auto vehicleDamage = reinterpret_cast<VehicleDamage>(
        At<void* const>(At<void* const>(vehicle, 0), 0x1C8));
    void* factorPtr = At<void*>(vehicle, 0x4A8);
    const float factor = damage * (At<float>(factorPtr, 4) *
                                   (weapon == 9 ? 0.00075f : 0.01f));
    vehicleDamage(vehicle, piece, ped, pos, hitPos, weapon, factor);
    ExtReportCrime(0x15, vehicle, ped);
    auto notifyOccupant = [&](void* occupant) {
        if (!occupant)
            return;
        alignas(8) char event[0x40];
        ExtEventVehicleDamageCtor(event, vehicle, ped, 5);
        At<void*>(event, 0) =
            ExtEventVehicleDamageWeaponVTable + 2;
        void* intelligence = At<void*>(occupant, 0x538);
        ExtEventGroupAdd(reinterpret_cast<char*>(intelligence) + 0xC8,
                         event, false);
        ExtEventVehicleDamageDtor(event);
    };
    notifyOccupant(At<void*>(vehicle, 0x5A0));
    const int32 passengers = At<uint8>(vehicle, 0x5EC);
    for (int32 i = 0; i < passengers; ++i)
        notifyOccupant(At<void*>(vehicle, 0x5A8 + i * 8));
    if (At<float>(vehicle, 0x634) < healthBefore) {
        At<uint8>(vehicle, 0x694) = static_cast<uint8>(weapon);
        At<void*>(vehicle, 0x698) = ped;
        if (ped)
            ExtRegisterReference(
                ped, reinterpret_cast<void**>(
                         reinterpret_cast<char*>(vehicle) + 0x698));
    }
    if (ped) {
        if (weapon == 9)
            ExtWeaponAudioEvent(reinterpret_cast<char*>(ped) + 0x470,
                                0x9B);
        ExtPedAudioEvent(
            reinterpret_cast<char*>(ped) + 0x198,
            ComboData(m_nComboSet).aHitSound[m_nCurrentMove], -9.0f,
            1.0f, ped, surface, 0, 0);
    }
    ExtAddPunchImpact(ExtFx, pos, hitPos, 4);
}

// 0x5DC648. piece is unused (TERAMATI).
void CTaskSimpleFight::FightHitObj(CPed* ped, CObject* object,
                                   CVector& pos, CVector& hitPos,
                                   int16 piece, uint8 surface) {
    (void)piece;
    CVector normal = hitPos;
    const float damage = StrikeDamage(m_nComboSet, m_nCurrentMove,
                                      ped);
    const int32 weapon = WeaponType(ped);
    if (At<uint8>(object, 0x1A8) < 0xC8 &&
        !(At<uint8>(object, 0x64) & 4) &&
        At<float>(At<void*>(object, 0x1C4), 0x18) < 99.9f) {
        bool skipForce = false;
        if (At<uint64>(object, 0x28) & 0x40004ull) {
            if (At<float>(At<void*>(object, 0x1C4), 0x14) <= 0.0f) {
                using SetStatic = void (*)(void*, bool);
                auto setStatic = reinterpret_cast<SetStatic>(
                    At<void* const>(At<void* const>(object, 0),
                                    0x28));
                setStatic(object, false);
                ExtAddToMovingList(object);
            }
            skipForce = (At<uint64>(object, 0x28) & 0x40004ull) != 0;
        }
        if (!skipForce) {
            const float factor =
                (At<uint8>(object, 0x64) & 0x80) ? -0.1f : -0.5f;
            ExtApplyForce(object, VecScale(normal, factor),
                          VecSub(pos, EntityPos(object)), true);
        }
    }
    ExtObjectDamage(object, damage * 10.0f, &normal, &pos, ped,
                    weapon);
    if (weapon == 9)
        ExtWeaponAudioEvent(reinterpret_cast<char*>(ped) + 0x470, 0x9B);
    ExtPedAudioEvent(
        reinterpret_cast<char*>(ped) + 0x198,
        ComboData(m_nComboSet).aHitSound[m_nCurrentMove], -9.0f,
        1.0f, ped, surface, 0, 0);
    ExtAddPunchImpact(ExtFx, pos, normal, 4);
}

// 0x5DB274. Sweeps nearby peds (16), vehicles (16) and, for
// the player, objects in range against the strike sphere at
// pos; pos is mutated by the ground-hit extension (quirk) and
// stored to ped+0x8F0. Always returns 0 (TERAMATI). The entity
// loop bound is count+31, so the last object is never tested
// (quirk). The final FindObjectsInRange bool is BELUM
// TERBUKTI (stack slot not visibly initialised); false used.
uint8 CTaskSimpleFight::FightStrike(CPed* ped, CVector& pos) {
    ExtGetWeaponInfo(WeaponType(ped), 1); // result unused
    const tMeleeComboSet& combo = ComboData(m_nComboSet);
    const float radius = combo.aRadius[m_nCurrentMove];
    const bool isPlayer = ExtIsPlayer(ped);
    if (isPlayer && WeaponType(ped) != 0)
        ExtBreakGlassPhysically(pos, radius);
    int16 objectCount = 0;
    void* objects[16] = {};
    if (isPlayer)
        ExtFindObjectsInRange(pos, 5.0f, true, &objectCount, 16,
                              objects, false, false, true, false,
                              false);
    FightSetUpCol(radius);
    alignas(8) char strikeMatrix[0x48];
    EnsureMatrix(ped);
    ExtMatrixCopyCtor(strikeMatrix, At<void*>(ped, 0x18));
    ExtSetTranslateOnly(strikeMatrix, pos.x, pos.y, pos.z);
    void* intelligence = At<void*>(ped, 0x538);
    const int32 hitLevel = combo.aHitLevel[m_nCurrentMove];
    void* hitPed = nullptr;
    bool sphereHit = false;
    for (int32 i = 0; i < objectCount + 31; ++i) {
        void* entity;
        int32 kind; // 0 ped, 1 vehicle, 2 object
        if (i < 16) {
            entity = At<void*>(intelligence, 0x228 + i * 8);
            kind = 0;
        } else if (i < 32) {
            entity = At<void*>(intelligence, 0x110 + i * 8);
            kind = 1;
        } else {
            entity = objects[i - 32];
            kind = 2;
        }
        if (!entity || entity == ped)
            continue;
        if (kind == 2 && !(At<uint64>(entity, 0x28) & 1))
            continue;
        void* modelInfo =
            ExtModelInfoPtrs[At<int16>(entity, 0x32)];
        float range = radius + At<float>(modelInfo, 0x24);
        if (kind == 0 && hitLevel > 3)
            range += radius * 0.5f;
        const CVector centre = ExtGetBoundCentre(entity);
        const float dx = centre.x - pos.x;
        const float dy = centre.y - pos.y;
        const float dz = centre.z - pos.z;
        const float distSq = kind == 0
                                 ? dx * dx + dy * dy
                                 : dx * dx + dy * dy + dz * dz;
        if (distSq >= range * range)
            continue;
        if (kind == 0) {
            ExtAnimatePedColModelSkinnedWorld(modelInfo,
                                              At<void*>(entity, 0x20));
            void* colData = At<void*>(modelInfo, 0x30);
            if (!colData)
                continue;
            const int32 sphereCount = At<int16>(colData, 0);
            char* spheres = At<char*>(colData, 8);
            for (int32 pass = 0; pass < 2; ++pass) {
                bool hit = false;
                for (int32 s = 0; s < sphereCount; ++s) {
                    char* sphere = spheres + s * 0x14;
                    const CVector& sphereCentre =
                        At<CVector>(sphere, 0x4);
                    const float sx = sphereCentre.x - pos.x;
                    const float sy = sphereCentre.y - pos.y;
                    const float sz = sphereCentre.z - pos.z;
                    const float reach =
                        At<float>(sphere, 0) + radius;
                    if (sx * sx + sy * sy + sz * sz <
                        reach * reach) {
                        CVector centreCopy = sphereCentre;
                        void* result = FightHitPed(
                            static_cast<CPed*>(entity), ped, pos,
                            centreCopy, 3);
                        sphereHit = true;
                        if (result && !hitPed)
                            hitPed = result;
                        hit = true;
                        break;
                    }
                }
                if (hit || hitLevel < 4)
                    break;
                // Ground extension: also runs after the second
                // pass (quirk).
                const CVector& up =
                    At<CVector>(At<void*>(ped, 0x18), 0x10);
                pos.x += up.x * 1.5f * radius;
                pos.y += up.y * 1.5f * radius;
                pos.z += up.z * 1.5f * radius;
                ExtSetTranslateOnly(strikeMatrix, pos.x, pos.y,
                                    pos.z);
            }
        } else {
            EnsureMatrix(entity);
            void* colModel = ExtGetColModel(entity);
            if (ExtProcessColModels(strikeMatrix,
                                    &m_sStrikeColModel,
                                    At<void*>(entity, 0x18),
                                    colModel, ExtTempColPts,
                                    nullptr, nullptr, false) >= 1) {
                CVector& colPos = At<CVector>(ExtTempColPts, 0x10);
                const int16 piece =
                    static_cast<int8>(ExtTempColPts[0x24]);
                const uint8 surface =
                    static_cast<uint8>(ExtTempColPts[0x23]);
                if (kind == 1)
                    FightHitCar(ped,
                                static_cast<CVehicle*>(entity), pos,
                                colPos, piece, surface);
                else
                    // Piece arg is garbage in the original and
                    // unused by FightHitObj; 0 passed (BELUM
                    // TERBUKTI value, no observable effect).
                    FightHitObj(ped,
                                static_cast<CObject*>(entity), pos,
                                colPos, 0, surface);
            }
        }
    }
    ExtMatrixDtor(strikeMatrix);
    if (!sphereHit && isPlayer)
        AddSoundQuietEvent(ped, 0xFFFFFFFF42200000ull);
    if (m_nComboSet == 7 && m_nCurrentMove == 1 && m_pAnim &&
        (!hitPed ||
         !ExtRpAnimBlendClumpGetAssociation(At<void*>(hitPed, 0x20),
                                            0xDC))) {
        At<float>(m_pAnim, 0x34) = -1.0f;
        At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~1);
        At<uint16>(m_pAnim, 0x46) |= 4;
    }
    At<CVector>(ped, 0x8F0) = pos;
    return 0;
}

// 0x5D9EBC. Returns true only when finished; otherwise drives
// idle/attack anims, fires FightStrike at the fire time, and
// faces the target (or camera) before returning false.
bool CTaskSimpleFight::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        if (m_pIdleAnim) {
            ExtSetDeleteCallback(m_pIdleAnim, ExtDefaultAnimCB,
                                 nullptr);
            if (At<float>(m_pIdleAnim, 0x30) > 0.0f &&
                At<float>(m_pIdleAnim, 0x34) >= 0.0f)
                ExtBlendAnimation(At<void*>(ped, 0x20),
                                  At<int32>(ped, 0x630), 3, 8.0f);
            m_pIdleAnim = nullptr;
        }
        return true;
    }
    if (m_nComboSet != 0 && m_bIsInControl) {
        m_nIdleCounter = 0;
    } else {
        m_nIdleCounter = static_cast<uint16>(
            m_nIdleCounter +
            static_cast<uint32>(ExtTimerTimeStep / 50.0f * 1000.0f));
        if (!m_bIsInControl) {
            if (m_nNextCommand < 1)
                return false;
            if (m_pAnim && At<uint16>(m_pAnim, 0x44) == 0x2F)
                return false;
        }
    }
    if (!m_pIdleAnim) {
        const uint32 last = static_cast<uint8>(m_nLastCommand);
        if (last <= 0x11 && (1u << last) & 0x38002u) {
            m_bIsFinished = true;
        } else if (!m_pAnim &&
                   !(At<int32>(ped, 0x550) >= 5 &&
                     !ExtIsPlayer(ped))) {
            m_nComboSet = GetAvailableComboSet(ped, 0);
            m_pIdleAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(
                    At<void*>(ped, 0x20),
                    ComboData(m_nComboSet).nAnimGroup, 0xDF, 4.0f));
            ExtSetFinishCallback(m_pIdleAnim, FinishMeleeAnimCB,
                                 this);
            ExtSetMoveState(ped, 1);
            At<int32>(ped, 0x6A4) = 1;
            m_nComboSet = 0;
            m_nLastCommand = 0;
        }
    }
    if (m_nRequiredAnimGroup != static_cast<AssocGroupId>(0x21) &&
        !m_bAnimsReferenced) {
        void* block = AnimBlockForGroup(m_nRequiredAnimGroup);
        if (At<uint8>(block, 0x10)) {
            ExtAddAnimBlockRef(AnimBlockIndex(block));
            m_bAnimsReferenced = true;
        }
    }
    if (m_pAnim) {
        if (WeaponType(ped) == 9)
            ExtWeaponAudioEvent(reinterpret_cast<char*>(ped) + 0x470,
                                0x9A);
        ExtFindPlayerPed(-1); // result unused (quirk)
        const float currentTime = At<float>(m_pAnim, 0x38);
        const float totalTime =
            At<float>(At<void*>(m_pAnim, 0x28), 0x18);
        bool chooseNext = false;
        if (m_nComboSet <= 3) {
            if (m_nLastCommand == 3 &&
                At<float>(m_pAnim, 0x34) > -4.0f)
                At<float>(m_pAnim, 0x34) = -1.0f;
            else if ((m_nLastCommand == 8 || m_nLastCommand == 10) &&
                     currentTime / totalTime > 0.4f)
                chooseNext = true;
        } else if (m_nLastCommand == 2) {
            if (m_nNextCommand == 2) {
                const tMeleeComboSet& combo = ComboData(m_nComboSet);
                const float nextTime =
                    currentTime + ExtTimerTimeStep;
                if ((currentTime < combo.aBlockLoopStart &&
                     nextTime >= combo.aBlockLoopStart) ||
                    (currentTime < combo.aBlockLoopEnd &&
                     nextTime >= combo.aBlockLoopEnd)) {
                    At<uint16>(m_pAnim, 0x46) &=
                        static_cast<uint16>(~1);
                    ExtSetCurrentTime(m_pAnim,
                                      combo.aBlockLoopStart);
                }
            }
        } else if (At<float>(m_pAnim, 0x30) > 0.9f &&
                   At<float>(m_pAnim, 0x34) >= 0.0f) {
            const tMeleeComboSet& combo = ComboData(m_nComboSet);
            const float prevTime = currentTime - ExtTimerTimeStep;
            const float fireTime = combo.aFireTime[m_nCurrentMove];
            if (prevTime < fireTime && currentTime >= fireTime) {
                ExtPedAudioEvent(
                    reinterpret_cast<char*>(ped) + 0x198,
                    combo.aHitSound[m_nCurrentMove], -9.0f, 1.0f,
                    ped, 0, 0, 0);
                DoubleHitAudio(ped, m_nComboSet, m_nCurrentMove,
                               combo.aHitSound, -9.0f);
                if (static_cast<uint32>(
                        static_cast<uint8>(m_nNextCommand)) -
                        11 <=
                    3)
                    m_nNextCommand = 0;
                const int32 hitLevel =
                    combo.aHitLevel[m_nCurrentMove];
                if (hitLevel != 7) {
                    EnsureMatrix(ped);
                    CVector hitPos = ExtMatrixTimesVector(
                        At<void*>(ped, 0x18),
                        m_aHitOffset[hitLevel]);
                    if (m_nCurrentMove == 4) {
                        const CVector& velocity =
                            At<CVector>(ped, 0x68);
                        hitPos.x += velocity.x * ExtTimerTimeStep;
                        hitPos.y += velocity.y * ExtTimerTimeStep;
                        hitPos.z += velocity.z * ExtTimerTimeStep;
                    }
                    FightStrike(ped, hitPos);
                }
            } else if (prevTime <
                           combo.aComboTime[m_nCurrentMove] &&
                       currentTime >=
                           combo.aComboTime[m_nCurrentMove]) {
                chooseNext = true;
            }
        }
        if (chooseNext) {
            const int16 move = ExtIsPlayer(ped)
                                   ? ChooseAttackPlayer(ped)
                                   : ChooseAttackAI(ped);
            StartAnim(ped, move);
        }
    } else {
        const bool isPlayer = ExtIsPlayer(ped);
        if (isPlayer && m_nIdleCounter > m_nIdlePeriod &&
            m_nNextCommand == 0 && m_nComboSet == 0)
            m_nNextCommand = 1;
        if (!((m_nNextCommand == 0 && m_nComboSet == 0) ||
              m_nLastCommand == 16)) {
            m_nComboSet = GetAvailableComboSet(ped, m_nNextCommand);
            if (isPlayer && m_nNextCommand >= 3 &&
                m_nNextCommand <= 6) {
                SetPlayerMoveAnim(
                    reinterpret_cast<CPlayerPed*>(ped));
            } else {
                const int16 move = isPlayer
                                       ? ChooseAttackPlayer(ped)
                                       : ChooseAttackAI(ped);
                StartAnim(ped, move);
            }
        }
    }
    // Facing.
    if (m_pTargetEntity) {
        const CVector& pos = EntityPos(ped);
        const CVector& targetPos = EntityPos(m_pTargetEntity);
        At<float>(ped, 0x6C8) =
            std::atan2(-(targetPos.x - pos.x), targetPos.y - pos.y);
    } else if (ExtIsPlayer(ped) && ExtGetInputType() == 2) {
        void* pad = ExtGetPadFromPlayer(ped);
        if (pad && ExtPadGetTarget(pad, true))
            At<float>(ped, 0x6C8) =
                std::atan2(-At<float>(ExtTheCamera, 0x2E0),
                           At<float>(ExtTheCamera, 0x2E4));
    }
    m_bIsInControl = false;
    return false;
}
