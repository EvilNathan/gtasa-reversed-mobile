// CTaskSimpleGangDriveBy — see TaskSimpleGangDriveBy.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x58AE28 (CreateTask), 0x5E7D04..0x5E9B80 (the rest) and
// 0x5EED04..0x5EF010 (Clone/GetTaskType/Serialize) of the
// locked target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x14
//     heading float, +0x18 matrix*, +0x20 clump, +0x32 model
//     index (int16), +0x5A type byte (& 7; 2 vehicle, 3 ped),
//     +0x540 player data*, +0x585 flag byte (bit0), +0x58C
//     flag word (uint64, bit52 set for non-players), +0x634
//     vehicle health float, +0x650 weapon-model ptr,
//     +0x678 CPedIK, +0x698 flag word (int32; bit0 firing,
//     bit2 cleared by AimGun), +0x6AC ped health float,
//     +0x708 vehicle*, weapon slots at +0x730 + slot*0x20
//     (type int32 at slot base, state int32 at +4; slot int8
//     at +0x8DC), +0x5C8 ptr (-> +0x18 bone id int32).
//   Player data (ped+0x540): +0x38 float (re-aim, zeroed by
//     FireGun), +0x48 flags (uint16, bit3 set). Player info
//     (GetPlayerInfoForThisPlayerPed): +0x18F byte.
//   CVehicle: +0x5A0/+0x5A8/+0x5B0/+0x5B8 passenger ptrs,
//     +0x68/+0x6C velocity x/y, +0x734/+0x738/+0x830 int32
//     (vehicle type/subtype/seat count, INFERENSI), +0x838
//     float, +0x9A4 byte.
//   CAnimBlendAssociation: +0x28 hierarchy* (-> +0x18 total
//     time), +0x30 blend amount, +0x34 blend delta, +0x38
//     current time, +0x40 float, +0x44 anim id (int16),
//     +0x46 flags (uint16; bit0 playing).
//   CWeaponInfo: +0x00 int32 (== 1 gates ProcessPed;
//     fire type, INFERENSI), +0x08 range float,
//     +0x0C model id (int32), +0x20 burst (int16), +0x24
//     muzzle CVector. CEvent: vtable slot 2 = type id,
//     +0x0D/+0x48 bytes (damage-event fields, INFERENSI).
//   CMatrix: right +0x00, up +0x10, at +0x20, pos +0x30.
//   TheCamera: +0x5F active cam byte, cam entries stride
//     0x228 (mode uint16 +0x186, vec +0x2E0, vec +0x2EC;
//     CCam at entry+0x178, INFERENSI).
//   CAnimManager statics: ms_aAnimAssocGroups is a pointer
//     to 0x20-stride groups (first qword = anim block*);
//     ms_aAnimBlocks is a 0x20-stride array (loaded byte
//     +0x10). Model info: ms_modelInfoPtrs[model]+0x30 is a
//     float array (col bounding box, INFERENSI).

#include "TaskSimpleGangDriveBy.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

float CTaskSimpleGangDriveBy::ANIM_LOOP_START = 0.2667f;
float CTaskSimpleGangDriveBy::ANIM_LOOP_END = 0.4333f;
float CTaskSimpleGangDriveBy::ANIM_LOOP_FIRE = 0.3f;

// C++ linkage (asm label still names the original symbol) so
// returning CVector by value stays warning-free.
CVector ExtMatrixTimesVector(const void* matrix,
                             const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) +
                                 offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

int32 WeaponSlotType(const void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, slot * 0x20 + 0x730);
}
int32 WeaponState(const void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, slot * 0x20 + 0x734);
}
void* WeaponObject(void* ped) {
    const int32 slot = At<int8>(ped, 0x8DC);
    return static_cast<char*>(ped) + slot * 0x20 + 0x730;
}

// rand()&0xffff scaled to [0,1) (TERAMATI constant bits
// 0x37800000 = 1/65536).
float RandFraction() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}

// Wrap an angle difference into [-pi, pi] (TERAMATI).
float WrapAngle(float diff) {
    if (diff > 3.1415927410125732f)
        diff += -6.2831854820251465f;
    else if (diff < -3.1415927410125732f)
        diff += 6.2831854820251465f;
    return diff;
}

// Heading of the ped's vehicle (assumed non-null, TERAMATI).
float VehicleAngle(const void* vehicle) {
    const void* matrix = At<void* const>(vehicle, 0x18);
    if (matrix)
        return std::atan2(-At<float>(matrix, 0x10),
                          At<float>(matrix, 0x14));
    return At<float>(vehicle, 0x14);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPlayerInfo(void* ped)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
int8 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void ExtAddWeaponModel(void* ped, int32 model)
    asm("_ZN4CPed14AddWeaponModelEi");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtDoGunFlash(void* ped, int32 time, bool left)
    asm("_ZN4CPed10DoGunFlashEib");
void ExtGetBonePosition(void* ped, CVector& out, uint32 bone,
                        bool update)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int16 ExtPadGetWeapon(void* pad, void* ped, bool check)
    asm("_ZN4CPad9GetWeaponEP4CPedb");
bool ExtCanPedLeanOut(const void* vehicle, void* ped)
    asm("_ZNK8CVehicle13CanPedLeanOutEP4CPed");
void ExtSetWindowOpenFlag(void* vehicle, uint8 window)
    asm("_ZN8CVehicle17SetWindowOpenFlagEh");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void ExtWeaponFire(void* weapon, void* ped, CVector* dst,
                   CVector* src, void* target, CVector* coords,
                   CVector* extra)
    asm("_ZN7CWeapon4FireEP7CEntityP7CVectorS3_S1_S3_S3_");
void ExtWeaponUpdate(void* weapon, void* ped)
    asm("_ZN7CWeapon6UpdateEP4CPed");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void ExtNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
void* ExtGetAnimHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* ExtRpHAnimGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRwV3dTransformPoints(CVector* out, const CVector* in,
                             int32 count, const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetDeleteCallback(void* anim, AnimCallback cb,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void ExtSetCurrentTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
const char* ExtGetAnimBlockName(int32 group)
    asm("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtGetTwoPlayerAimVector(void* cam, CVector& out)
    asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector");
bool ExtIsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
void ExtSetNewPlayerWeaponMode(void* camera, int16 mode,
                               int16 a, int16 b)
    asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
void ExtFind3rdPersonCamTargetVector(void* camera, float dist,
                                     CVector pos, CVector& out1,
                                     CVector& out2)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
bool ExtGetIsLineOfSightClear(const CVector& from,
                              const CVector& to, bool a, bool b,
                              bool c, bool d, bool e, bool f,
                              bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void ExtPointGunInDirection(void* pedIk, float angle,
                            float pitch, bool flag, float blend)
    asm("_ZN6CPedIK19PointGunInDirectionEffbf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");

extern void* animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char theCamera[] asm("TheCamera");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* worldIgnoreEntity asm("_ZN6CWorld13pIgnoreEntityE");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

// Matrix of an entity, allocating it first if needed
// (TERAMATI inline pattern).
void* EntityMatrix(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    if (!matrix) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<char*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
        matrix = At<void*>(entity, 0x18);
    }
    return matrix;
}

// Target position: target matrix * coords, or coords alone
// when there is no target (TERAMATI).
CVector TargetPos(void* target, const CVector& coords) {
    if (!target)
        return coords;
    return ExtMatrixTimesVector(EntityMatrix(target), coords);
}

bool CoordsZero(const CVector& coords) {
    return coords.x == 0.0f && coords.y == 0.0f &&
           coords.z == 0.0f;
}

// Active camera entry + mode (TERAMATI).
char* CamEntry() {
    const uint8 active = At<uint8>(theCamera, 0x5F);
    return theCamera + active * 0x228;
}
uint16 CamMode() {
    return At<uint16>(CamEntry(), 0x186);
}

} // namespace

CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy(
    CEntity* target, const CVector* coords, float abortRange,
    int8 frequencyPercentage, int8 drivebyStyle, bool seatRHS)
    : m_bIsFinished(false),
      m_bAnimsReferenced(false),
      m_bSeatRHS(seatRHS),
      m_bInRangeToShoot(false),
      m_bInWeaponRange(false),
      m_bReachedAbortRange(false),
      m_bFromScriptCommand(false),
      m_nNextCommand(1),
      m_nLastCommand(0),
      m_nBurstShots(-1),
      m_nDrivebyStyle(drivebyStyle),
      m_nFrequencyPercentage(frequencyPercentage),
      m_nFakeShootDirn(-1),
      m_nAttackTimer(-1),
      m_nLOSCheckTime(0),
      m_bLOSBlocked(true),
      m_fAbortRange(abortRange),
      m_nRequiredAnim(static_cast<AnimationId>(0xBF)),
      m_nRequiredAnimGroup(static_cast<AssocGroupId>(0)),
      m_pAnim(nullptr),
      m_pWeaponInfo(nullptr),
      m_pTargetEntity(target),
      m_vecCoords(0.0f, 0.0f, 0.0f) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
    if (coords)
        m_vecCoords = *coords;
}

CTaskSimpleGangDriveBy::~CTaskSimpleGangDriveBy() {
    if (m_bAnimsReferenced) {
        void* block = At<void*>(
            static_cast<char*>(animAssocGroups) +
                m_nRequiredAnimGroup * 0x20,
            0);
        ExtRemoveAnimBlockRef(static_cast<int32>(
            (static_cast<char*>(block) - animBlocks) >> 5));
    }
    if (m_pAnim)
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

bool CTaskSimpleGangDriveBy::MakeAbortable(CPed* ped,
                                           int32 priority,
                                           const CEvent* event) {
    if (static_cast<uint32>(priority - 1) > 1) {
        m_nNextCommand = 6;
        return false;
    }
    if (event) {
        // Virtual GetEventType (vtable slot 2, TERAMATI).
        using GetType = int32 (*)(const CEvent*);
        const auto getType = reinterpret_cast<GetType>(
            At<void* const>(At<void* const>(event, 0), 0x10));
        if (getType(event) == 9 &&
            (At<uint8>(event, 0x48) == 0 ||
             At<uint8>(event, 0xD) == 0))
            return false;
    }
    m_nNextCommand = 7;
    if (ManageAnim(ped)) {
        m_nLastCommand = m_nNextCommand;
        if (priority == 2) {
            // m_pAnim assumed non-null here (quirk, TERAMATI).
            At<float>(m_pAnim, 0x34) = -1000.0f;
            if (void* playerData = At<void*>(ped, 0x540))
                At<uint16>(playerData, 0x48) |= 8;
        } else {
            if (!(At<uint16>(m_pAnim, 0x46) & 1))
                At<uint16>(m_pAnim, 0x46) |= 1;
            if (void* playerData = At<void*>(ped, 0x540))
                At<uint16>(playerData, 0x48) |= 8;
        }
    } else {
        if (void* playerData = At<void*>(ped, 0x540))
            At<uint16>(playerData, 0x48) |= 8;
    }
    if (ExtIsPlayer(ped))
        At<uint8>(ExtGetPlayerInfo(ped), 0x18F) = 1;
    if (m_pAnim) {
        if (!(At<uint8>(m_pAnim, 0x46) & 1)) {
            const float delta = At<float>(m_pAnim, 0x34);
            if (delta > 0.0f ||
                (delta == 0.0f && At<float>(m_pAnim, 0x30) > 0.0f))
                At<float>(m_pAnim, 0x34) = -8.0f;
        }
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    m_bIsFinished = true;
    return true;
}

bool CTaskSimpleGangDriveBy::ManageAnim(CPed* ped) {
    void* block = At<void*>(
        static_cast<char*>(animAssocGroups) +
            m_nRequiredAnimGroup * 0x20,
        0);
    if (!block)
        block = ExtGetAnimationBlock(
            ExtGetAnimBlockName(m_nRequiredAnimGroup));
    const int32 blockIndex = static_cast<int32>(
        (static_cast<char*>(block) - animBlocks) >> 5);
    if (At<uint8>(block, 0x10) != 1) {
        ExtRequestModel(blockIndex + 0x63E7, 8);
        return false;
    }
    if (!m_bAnimsReferenced) {
        ExtAddAnimBlockRef(blockIndex);
        m_bAnimsReferenced = true;
    }
    bool restarted = false;
    if (m_nRequiredAnim == 0xBF && !m_pAnim) {
        // Quirk (TERAMATI): w0 is never set on this path, so
        // the caller sees the anim block index as the bool.
        return blockIndex != 0;
    }
    if (m_pAnim) {
        if (At<int16>(m_pAnim, 0x44) == m_nRequiredAnim)
            goto checkBlend;
        if (static_cast<uint32>(m_nNextCommand - 1) > 2)
            goto checkBlend;
        if (m_nLastCommand > 3)
            goto checkBlend;
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        At<uint16>(m_pAnim, 0x46) &=
            static_cast<uint16>(~1u);
        restarted = true;
    } else {
        if (m_nAttackTimer > 0 || !m_bInWeaponRange)
            return false;
    }
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          m_nRequiredAnimGroup, m_nRequiredAnim,
                          4.0f));
    ExtSetDeleteCallback(m_pAnim, FinishAnimGangDriveByCB, this);
    if (m_nNextCommand == 3 && m_nBurstShots <= 1) {
        // m_pWeaponInfo assumed non-null (quirk, TERAMATI).
        const int32 burst = At<int16>(m_pWeaponInfo, 0x20);
        m_nBurstShots = static_cast<int8>(
            static_cast<int32>(RandFraction() *
                               static_cast<float>(burst - 2)) +
            2);
    }
    if (!restarted) {
        m_nLastCommand = m_nNextCommand;
        m_nNextCommand = 0;
    } else {
        ExtSetCurrentTime(m_pAnim, ANIM_LOOP_START);
        At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~1u);
        m_nNextCommand = 0;
        m_nLastCommand = 1;
        if (!ExtIsPlayer(ped)) {
            m_nAttackTimer = 100;
            if (!m_pAnim)
                return false;
            goto checkBlendAmount;
        }
    }
checkBlend:
    if (!m_pAnim)
        return false;
checkBlendAmount:
    if (At<float>(m_pAnim, 0x30) <= 0.8999999761581421f)
        return false;
    if (At<float>(m_pAnim, 0x34) < 0.0f)
        return false;
    return true;
}

void CTaskSimpleGangDriveBy::PlayerTarget(CPed* ped) {
    const uint16 mode = CamMode();
    if (mode == 0x37 || mode == 0x31) {
        m_bInRangeToShoot = true;
        m_bInWeaponRange = true;
        CVector vec = At<CVector>(CamEntry(), 0x2E0);
        if (mode == 0x31)
            ExtGetTwoPlayerAimVector(CamEntry() + 0x178, vec);
        const float angle = std::atan2(-vec.x, vec.y);
        const void* vehicle = At<void* const>(ped, 0x708);
        float diff = WrapAngle(angle - VehicleAngle(vehicle));
        diff += 0.7853981852531433f;
        if (diff < 0.0f)
            diff += 6.2831854820251465f;
        const int8 quadrant = static_cast<int8>(static_cast<int32>(
            diff / 1.5707963705062866f));
        if (static_cast<uint32>(quadrant) <= 3) {
            static const int32 kAnim[4][2] = {
                {0xE9, 0xED}, {0xE7, 0xEC},
                {0xEA, 0xEE}, {0xE8, 0xEB}};
            m_nRequiredAnim = static_cast<AnimationId>(
                kAnim[quadrant][m_bSeatRHS ? 1 : 0]);
        }
        if (!ExtIsCoopGameGoingOn())
            ExtSetNewPlayerWeaponMode(theCamera, 0x37, 0, 0);
    } else {
        m_bInRangeToShoot = false;
        m_bInWeaponRange = true;
        if (!ExtIsCoopGameGoingOn())
            ExtSetNewPlayerWeaponMode(theCamera, 0x37, 0, 0);
    }
    if (void* playerData = At<void*>(ped, 0x540))
        At<uint16>(playerData, 0x48) |= 8;
    if (ExtIsPlayer(ped))
        At<uint8>(ExtGetPlayerInfo(ped), 0x18F) = 0;
}

void CTaskSimpleGangDriveBy::LookForTarget(CPed* ped) {
    // m_pWeaponInfo assumed non-null (quirk, TERAMATI).
    const float weaponRange = At<float>(m_pWeaponInfo, 0x8);
    const CVector targetPos = TargetPos(m_pTargetEntity,
                                        m_vecCoords);
    const CVector& pedPos = EntityPos(ped);
    const CVector delta(targetPos.x - pedPos.x,
                        targetPos.y - pedPos.y,
                        targetPos.z - pedPos.z);
    const float dist = std::sqrt(delta.x * delta.x +
                                 delta.y * delta.y +
                                 delta.z * delta.z);
    const float angle = std::atan2(-delta.x, delta.y);
    const void* vehicle = At<void* const>(ped, 0x708);
    const float diff = WrapAngle(angle - VehicleAngle(vehicle));

    m_bInRangeToShoot = false;
    m_bInWeaponRange = dist < weaponRange;
    if (m_bReachedAbortRange) {
        if (dist > m_fAbortRange) {
            m_nNextCommand = 7;
            return;
        }
    } else if (dist < m_fAbortRange) {
        m_bReachedAbortRange = true;
    }
    if (m_pTargetEntity) {
        const int32 type = At<uint8>(m_pTargetEntity, 0x5A) & 7;
        if (type == 2) {
            if (At<float>(m_pTargetEntity, 0x634) <= 0.0f) {
                m_nNextCommand = 7;
                return;
            }
        } else if (type == 3) {
            if (At<float>(m_pTargetEntity, 0x6AC) <= 0.0f) {
                m_nNextCommand = 7;
                return;
            }
        }
    }
    CVector losTarget(pedPos.x + delta.x, pedPos.y + delta.y,
                      pedPos.z + delta.z);
    if (!LineOfSightClearForAttack(ped, losTarget)) {
        m_bInRangeToShoot = false;
        return;
    }

    // Fake shoot direction (local only; m_nFakeShootDirn is
    // never stored here, TERAMATI).
    int32 fake;
    const int8 style = m_nDrivebyStyle;
    if (static_cast<uint32>(style) <= 6 &&
        ((1u << style) & 0x63u) != 0) {
        // Styles 0, 1, 5, 6 map straight to a quadrant.
        fake = style == 0 ? 1 : style == 1 ? 3 : style == 5 ? 0 : 2;
    } else {
        float shifted = diff + 0.7853981852531433f;
        if (shifted < 0.0f)
            shifted += 6.2831854820251465f;
        const int32 quadrant = static_cast<int32>(
            shifted / 1.5707963705062866f);
        // Side flags from the raw angle (TERAMATI bounds).
        int32 sideA = 0; // w10 >> 24 in the original
        int32 sideB = 0; // w11 in the original
        if (diff > 0.2617993950843811f &&
            diff < 2.879793405532837f) {
            sideA = -1;
        } else if (diff > -2.879793405532837f &&
                   diff < -0.2617993950843811f) {
            sideA = 1;
        }
        if (diff < 1.3089969158172607f &&
            diff > -1.3089969158172607f) {
            sideB = -1;
        } else if (diff > 1.8325958251953125f &&
                   diff < -1.8325958251953125f) {
            sideB = 1; // unreachable, kept as read (TERAMATI)
        }
        const bool noAnimYet = m_nRequiredAnim == 0xBF;
        // Transform used when an anim is already required.
        const int32 turned = quadrant == 3   ? 0
                             : quadrant == 1 ? 0
                                             : quadrant + 1;
        switch (style) {
        case 2:
            fake = noAnimYet ? 1 : turned;
            break;
        case 3:
            fake = noAnimYet ? 3 : turned;
            break;
        case 4:
            fake = noAnimYet ? (sideA == 0 ? 4 : 0) : turned;
            break;
        case 7:
            if (noAnimYet)
                fake = sideB == 1 ? -1 : sideB == -1 ? 0 : 2;
            else
                fake = quadrant == 2 ? -1 : quadrant;
            break;
        case 8:
            fake = quadrant;
            break;
        default:
            fake = -1;
            break;
        }
    }
    fake = static_cast<int8>(fake);
    if (static_cast<uint32>(fake) > 3)
        return;
    static const int32 kAnim[4][2] = {
        {0xE9, 0xED}, {0xE7, 0xEC}, {0xEA, 0xEE}, {0xE8, 0xEB}};
    m_nRequiredAnim = static_cast<AnimationId>(
        kAnim[fake][m_bSeatRHS ? 1 : 0]);
    const bool inRange = dist < weaponRange;
    switch (fake) {
    case 0:
        if (diff <= 0.7853981852531433f && inRange &&
            diff >= -0.7853981852531433f)
            m_bInRangeToShoot = true;
        break;
    case 1:
        if (diff <= 2.356194496154785f && inRange &&
            diff >= 0.7853981852531433f)
            m_bInRangeToShoot = true;
        break;
    case 2:
        if (inRange)
            m_bInRangeToShoot = true;
        break;
    default: // 3
        if (diff <= -0.7853981852531433f && inRange &&
            diff >= -2.356194496154785f)
            m_bInRangeToShoot = true;
        break;
    }
}

bool CTaskSimpleGangDriveBy::ProcessPed(CPed* ped) {
    void* weaponInfo = ExtGetWeaponInfo(
        WeaponSlotType(ped), ExtGetWeaponSkill(ped));
    if (!weaponInfo || At<int32>(weaponInfo, 0) == 1) {
        void* vehicle = At<void*>(ped, 0x708);
        if (vehicle && !ExtCanPedLeanOut(vehicle, ped))
            return true;
        if (m_bIsFinished)
            return true;
    } else {
        return true;
    }

    if (m_nLOSCheckTime == 0) {
        m_nLOSCheckTime = timerMs + static_cast<uint32>(
            static_cast<int32>(RandFraction() * 1000.0f));
    }
    if (!m_pWeaponInfo) {
        m_pWeaponInfo = static_cast<CWeaponInfo*>(
            ExtGetWeaponInfo(WeaponSlotType(ped),
                             ExtGetWeaponSkill(ped)));
    }
    if (!(At<uint8>(ped, 0x585) & 1) ||
        !At<void*>(ped, 0x708) ||
        At<float>(ped, 0x6AC) < 1.0f) {
        // Virtual MakeAbortable (vtable slot 7, TERAMATI).
        MakeAbortable(ped, 1, nullptr);
        return true;
    }
    if (!ExtIsPlayer(ped))
        At<uint64>(ped, 0x58C) |= 0x10000000000000ull;

    if (m_nRequiredAnimGroup == 0) {
        void* vehicle = At<void*>(ped, 0x708);
        if (At<int32>(vehicle, 0x738) == 2) {
            m_nRequiredAnimGroup = static_cast<AssocGroupId>(0x4B);
            m_bSeatRHS = false;
        } else if (At<int32>(vehicle, 0x734) == 9) {
            int32 group = 0x49;
            if (At<int32>(vehicle, 0x830) == 2 &&
                At<void*>(vehicle, 0x5A0) == ped)
                group = 0x4A;
            m_nRequiredAnimGroup =
                static_cast<AssocGroupId>(group);
            m_bSeatRHS = false;
        } else {
            if (At<int32>(vehicle, 0x738) == 0) {
                if (At<void*>(vehicle, 0x5A8) == ped) {
                    m_bSeatRHS = true;
                    ExtSetWindowOpenFlag(vehicle, 8);
                } else if (At<void*>(vehicle, 0x5B0) == ped) {
                    m_bSeatRHS = false;
                    ExtSetWindowOpenFlag(vehicle, 0xB);
                } else if (At<void*>(vehicle, 0x5B8) == ped) {
                    m_bSeatRHS = true;
                    ExtSetWindowOpenFlag(vehicle, 9);
                }
            }
            m_nRequiredAnimGroup =
                static_cast<AssocGroupId>(0x48);
        }
        if (!ExtIsPlayer(ped) && !At<void*>(ped, 0x650)) {
            void* info = ExtGetWeaponInfo(WeaponSlotType(ped), 1);
            ExtAddWeaponModel(ped, At<int32>(info, 0xC));
        }
    }

    if (ExtIsPlayer(ped))
        PlayerTarget(ped);
    else
        LookForTarget(ped);

    if (m_nRequiredAnimGroup == 0x4A) {
        void* vehicle = At<void*>(ped, 0x708);
        if (At<int32>(vehicle, 0x734) == 9)
            At<uint8>(vehicle, 0x9A4) = 1;
    }

    int32 nextForFinish = m_nNextCommand;
    if (ManageAnim(ped)) {
        // m_pAnim assumed non-null from here (quirk, TERAMATI).
        uint16 flags = At<uint16>(m_pAnim, 0x46);
        if (flags & 1) {
            const float time = At<float>(m_pAnim, 0x38);
            if (time > ANIM_LOOP_FIRE &&
                time - At<float>(m_pAnim, 0x40) <=
                    ANIM_LOOP_FIRE &&
                (m_nLastCommand & ~1) == 2) {
                FireGun(ped);
                flags = At<uint16>(m_pAnim, 0x46);
            }
        }
        if (!(flags & 1) && m_nAttackTimer <= 0 &&
            (m_nNextCommand & ~1) == 2 &&
            (At<float>(m_pAnim, 0x38) <
                 At<float>(At<void*>(m_pAnim, 0x28), 0x18) ||
             At<float>(m_pAnim, 0x34) >= 0.0f)) {
            At<uint16>(m_pAnim, 0x46) |= 1;
            const int32 half = static_cast<int32>(
                static_cast<float>(
                    At<int16>(m_pWeaponInfo, 0x20)) *
                0.5f);
            m_nBurstShots = static_cast<int8>(
                static_cast<int32>(RandFraction() *
                                   static_cast<float>(half - 1)) +
                1);
            m_nLastCommand = m_nNextCommand;
            m_nNextCommand = 0;
        } else if (!(flags & 1) && m_nNextCommand == 7) {
            At<uint16>(m_pAnim, 0x46) |= 1;
            m_nLastCommand = m_nNextCommand;
            m_nNextCommand = 7;
        } else if (!(flags & 1) &&
                   m_nRequiredAnim != At<int16>(m_pAnim, 0x44)) {
            At<uint16>(m_pAnim, 0x46) |= 1;
        } else if (m_nLastCommand == 1 && (flags & 1) &&
                   m_nRequiredAnim == At<int16>(m_pAnim, 0x44)) {
            const float time = At<float>(m_pAnim, 0x38);
            if (time > ANIM_LOOP_START &&
                time - At<float>(m_pAnim, 0x40) <=
                    ANIM_LOOP_START) {
                At<uint16>(m_pAnim, 0x46) &=
                    static_cast<uint16>(~1u);
                ExtSetCurrentTime(m_pAnim, ANIM_LOOP_START);
            }
        }

        if (m_nRequiredAnim == At<int16>(m_pAnim, 0x44)) {
            const float time = At<float>(m_pAnim, 0x38);
            if (time > ANIM_LOOP_END &&
                time - At<float>(m_pAnim, 0x40) > ANIM_LOOP_END) {
                if (WeaponState(ped) == 2 &&
                    m_nNextCommand <= 2) {
                    m_nNextCommand = 2;
                    m_nAttackTimer = 2000;
                } else if ((m_nNextCommand & ~1) == 2 ||
                           (m_nLastCommand == 3 &&
                            m_nBurstShots >= 1)) {
                    if (!m_bInRangeToShoot)
                        goto loopEndNextOne;
                    ExtSetCurrentTime(m_pAnim, ANIM_LOOP_START);
                    At<uint16>(m_pAnim, 0x46) |= 1;
                    if (m_nNextCommand > m_nLastCommand)
                        m_nLastCommand = m_nNextCommand;
                    m_nNextCommand = 0;
                    m_nBurstShots = m_nLastCommand == 3
                                        ? static_cast<int8>(
                                              m_nBurstShots - 1)
                                        : 0;
                } else if (m_nNextCommand == 1) {
                loopEndNextOne:
                    if (m_nNextCommand == 1) {
                        ExtSetCurrentTime(m_pAnim,
                                          ANIM_LOOP_START);
                        At<uint16>(m_pAnim, 0x46) &=
                            static_cast<uint16>(~1u);
                        m_nNextCommand = 0;
                        m_nLastCommand = 1;
                        m_nAttackTimer = -1;
                    } else {
                        goto aimAndTimer;
                    }
                } else {
                    goto aimAndTimer;
                }
                if (m_nLastCommand == 0)
                    goto attackTimer;
                goto aimCheck;
            }
        }
    }

aimAndTimer:
    if (m_nLastCommand == 0 || m_nLastCommand > 3 || !m_pAnim)
        goto attackTimer;
aimCheck:
    if (m_nLastCommand > 3 || !m_pAnim)
        goto attackTimer;
    if (At<float>(m_pAnim, 0x30) > 0.5f ||
        (At<float>(m_pAnim, 0x34) > 0.0f &&
         !(At<uint8>(m_pAnim, 0x46) & 1))) {
        AimGun(ped);
        if (m_nAttackTimer < 0)
            goto resetAttackTimer;
        goto tickAttackTimer;
    }
attackTimer:
    if (m_nAttackTimer < 0) {
    resetAttackTimer:
        const int32 span =
            (100 - m_nFrequencyPercentage) * 100;
        m_nAttackTimer = static_cast<int16>(
            static_cast<int32>(RandFraction() *
                               static_cast<float>(span - 200)) +
            200);
    } else {
    tickAttackTimer:
        m_nAttackTimer = static_cast<int16>(
            (m_nAttackTimer & 0xFFFF) -
            static_cast<int32>(static_cast<uint32>(
                timerTimeStep / 50.0f * 1000.0f)));
    }

    nextForFinish = m_nNextCommand;
    if (ExtIsPlayer(ped)) {
        if (m_nNextCommand <= 3) {
            m_nAttackTimer = 0;
            void* pad = ExtGetPadFromPlayer(ped);
            nextForFinish =
                ExtPadGetWeapon(pad, ped, true) != 0 ? 2 : 1;
            m_nNextCommand = static_cast<int8>(nextForFinish);
        }
    } else if (m_nNextCommand == 0) {
        switch (m_nLastCommand) {
        case 1:
            if (m_nFrequencyPercentage == 0 &&
                m_bInWeaponRange) {
                nextForFinish = 1;
                m_nNextCommand = 1;
            } else if (m_bInRangeToShoot) {
                nextForFinish = 3;
                m_nNextCommand = 3;
            } else if (m_nAttackTimer > 0) {
                nextForFinish = 0;
            } else {
                m_nAttackTimer = static_cast<int16>(
                    static_cast<uint32>(timerTimeStep / 50.0f *
                                        1000.0f)
                    << 1);
                nextForFinish = 0;
            }
            break;
        case 6:
        case 7:
            nextForFinish = 7;
            m_nNextCommand = 7;
            break;
        default:
            if (m_bInWeaponRange) {
                nextForFinish = 1;
                m_nNextCommand = 1;
            } else {
                nextForFinish = m_nLastCommand;
            }
            break;
        }
    }

    if (m_nLastCommand != 4 && !m_pAnim &&
        (m_nLastCommand == 7 || (nextForFinish & 0xFF) == 7))
        m_bIsFinished = true;
    if (ExtIsPlayer(ped))
        ExtWeaponUpdate(WeaponObject(ped), ped);
    {
        const void* vehicle = At<void* const>(ped, 0x708);
        const float vx = At<float>(vehicle, 0x68);
        const float vy = At<float>(vehicle, 0x6C);
        const float speedSq = vy * vy + vx * vx;
        if (speedSq > 0.5f)
            ExtSay(ped, 31, 0, 1.0f, 0, 0, 0);
        else if (speedSq < 0.009999999776482582f)
            ExtSay(ped, 30, 0, 1.0f, 0, 0, 0);
    }
    return false;
}

void CTaskSimpleGangDriveBy::FireGun(CPed* ped) {
    // Muzzle offset from the weapon info, transformed by the
    // ped's bone matrix (m_pWeaponInfo assumed, TERAMATI).
    CVector src = At<CVector>(m_pWeaponInfo, 0x24);
    void* hierarchy = ExtGetAnimHierarchy(At<void*>(ped, 0x20));
    const int32 boneId =
        At<int32>(At<void*>(ped, 0x5C8), 0x18);
    const int32 index = ExtRpHAnimIDGetIndex(hierarchy, boneId);
    const char* matrices =
        static_cast<char*>(ExtRpHAnimGetMatrixArray(hierarchy));
    ExtRwV3dTransformPoints(&src, &src, 1,
                            matrices + index * 0x40);

    void* vehicle = At<void*>(ped, 0x708);
    const CVector& vehiclePos = EntityPos(vehicle);
    const CVector rel(src.x - vehiclePos.x, src.y - vehiclePos.y,
                      src.z - vehiclePos.z);
    void* modelInfo =
        modelInfoPtrs[At<int16>(vehicle, 0x32)];
    const float* bounds = At<float*>(modelInfo, 0x30);

    CVector dir;
    if (ExtIsPlayer(ped)) {
        const uint16 mode = CamMode();
        float dist;
        if (mode == 0x37) {
            dist = 20.0f;
        } else if (mode == 0x31) {
            const CVector camVec =
                At<CVector>(CamEntry(), 0x2EC);
            const CVector& pedPos = EntityPos(ped);
            const float dx = pedPos.x - camVec.x;
            const float dy = pedPos.y - camVec.y;
            const float dz = pedPos.z - camVec.z;
            dist = std::sqrt(dx * dx + dy * dy + dz * dz) +
                   20.0f;
        } else {
            return; // no shot in other cam modes (TERAMATI)
        }
        CVector out1, out2;
        ExtFind3rdPersonCamTargetVector(theCamera, dist, src,
                                        out1, out2);
        dir = CVector(out2.x - src.x, out2.y - src.y,
                      out2.z - src.z);
        At<float>(At<void*>(ped, 0x540), 0x38) = 0.0f;
    } else {
        const CVector targetPos =
            TargetPos(m_pTargetEntity, m_vecCoords);
        dir = CVector(targetPos.x - src.x, targetPos.y - src.y,
                      targetPos.z - src.z);
    }
    ExtNormalise(&dir);

    // Clip the shot start against the vehicle bounds plane
    // for the current pose (TERAMATI; axis/bound/offset per
    // branch, vehicle matrix assumed non-null).
    CVector clipped = src;
    const int32 animId =
        m_pAnim ? At<int16>(m_pAnim, 0x44) : -1;
    const void* matrix = At<void* const>(vehicle, 0x18);
    struct Plane {
        int32 axisOffset;
        int32 boundIndex;
        float epsilon;
        bool negative;
    };
    Plane plane;
    bool clip;
    if (animId == 0xE7 || animId == 0xEC ||
        m_nFakeShootDirn == 1) {
        plane = {0x00, 0, -0.20000000298023224f, true};
        clip = true;
    } else if (animId == 0xE8 || animId == 0xEB ||
               m_nFakeShootDirn == 3) {
        plane = {0x00, 3, 0.20000000298023224f, false};
        clip = true;
    } else if ((animId | 4) == 0xEE || m_nFakeShootDirn == 2) {
        plane = {0x10, 1, -0.20000000298023224f, true};
        clip = true;
    } else {
        plane = {0x10, 4, 0.20000000298023224f, false};
        clip = true;
    }
    if (clip) {
        const CVector& axis =
            At<CVector>(matrix, plane.axisOffset);
        const float dot = axis.x * dir.x + axis.y * dir.y +
                          axis.z * dir.z;
        const bool past = plane.negative
                              ? dot >= -0.10000000149011612f
                              : dot <= 0.10000000149011612f;
        if (!past) {
            const float axisRel = axis.x * rel.x +
                                  axis.y * rel.y +
                                  axis.z * rel.z;
            const float t =
                (bounds[plane.boundIndex] - axisRel +
                 plane.epsilon) /
                (plane.negative ? -dot : dot);
            clipped = CVector(src.x + dir.x * t,
                              src.y + dir.y * t,
                              src.z + dir.z * t);
        }
    }

    At<int32>(ped, 0x698) |= 1;
    CVector coords = m_vecCoords;
    CVector* coordsPtr = nullptr;
    void* target = m_pTargetEntity;
    if (!CoordsZero(m_vecCoords)) {
        if (target)
            coords = ExtMatrixTimesVector(
                EntityMatrix(target), coords);
        coordsPtr = &coords;
    }
    ExtWeaponFire(WeaponObject(ped), ped, &src, &src, target,
                  coordsPtr, &clipped);
    ExtDoGunFlash(ped, 250, false);
}

void CTaskSimpleGangDriveBy::AimGun(CPed* ped) {
    At<int32>(ped, 0x698) &= ~4;
    CVector targetVec(0.0f, 0.0f, 0.0f);
    if (ExtIsPlayer(ped)) {
        const uint16 mode = CamMode();
        float dist;
        if (mode == 0x31) {
            const CVector camVec =
                At<CVector>(CamEntry(), 0x2EC);
            const CVector& pedPos = EntityPos(ped);
            const float dx = pedPos.x - camVec.x;
            const float dy = pedPos.y - camVec.y;
            const float dz = pedPos.z - camVec.z;
            dist = std::sqrt(dx * dx + dy * dy + dz * dz) +
                   20.0f;
        } else if (mode == 0x37) {
            dist = 20.0f;
        } else {
            return;
        }
        const CVector& pedPos = EntityPos(ped);
        CVector out1;
        ExtFind3rdPersonCamTargetVector(
            theCamera, dist,
            CVector(pedPos.x, pedPos.y,
                    pedPos.z + 0.699999988079071f),
            out1, targetVec);
    } else if (m_pTargetEntity && CoordsZero(m_vecCoords)) {
        if ((At<uint8>(m_pTargetEntity, 0x5A) & 7) == 3)
            ExtGetBonePosition(m_pTargetEntity, targetVec, 3,
                               false);
        else
            targetVec = EntityPos(m_pTargetEntity);
    } else if (m_pTargetEntity) {
        targetVec = ExtMatrixTimesVector(
            EntityMatrix(m_pTargetEntity), m_vecCoords);
    } else if (!CoordsZero(m_vecCoords)) {
        targetVec = m_vecCoords;
    }

    CVector bonePos(0.0f, 0.0f, 0.0f);
    ExtGetBonePosition(ped, bonePos, 0x16, false);
    const CVector& pedPos = EntityPos(ped);
    float angle = ExtGetRadianAngleBetweenPoints(
        targetVec.x, targetVec.y, pedPos.x, pedPos.y);
    float pitch = 0.0f;
    void* vehicle = At<void*>(ped, 0x708);
    if (vehicle && At<int32>(vehicle, 0x734) == 9) {
        const float dx = bonePos.x - targetVec.x;
        const float dy = bonePos.y - targetVec.y;
        const float horiz = std::sqrt(dx * dx + dy * dy);
        const float basePitch = ExtGetRadianAngleBetweenPoints(
            targetVec.z, horiz, bonePos.z, 0.0f);
        const float vehAngle = VehicleAngle(vehicle);
        const float sinTerm = std::sin(angle - vehAngle);
        const float cosTerm = std::cos(angle - vehAngle);
        float upZ = At<float>(At<void*>(vehicle, 0x18), 0x18);
        if (upZ < -1.0f)
            upZ = -1.0f;
        else if (upZ > 1.0f)
            upZ = 1.0f;
        pitch = cosTerm * std::asin(upZ) +
                (sinTerm * At<float>(vehicle, 0x838) +
                 basePitch);
    }

    // m_pAnim assumed non-null (quirk, TERAMATI).
    const int32 animId = At<int16>(m_pAnim, 0x44);
    bool flag = false;
    if (animId == 0xE7 || animId == 0xEC) {
        pitch = -pitch;
        angle += -1.5707963705062866f;
        flag = true;
    } else if (animId == 0xE8 || animId == 0xEB) {
        angle += 1.5707963705062866f;
        flag = true;
    } else if (animId == 0xEA || animId == 0xEE) {
        pitch = -pitch;
        angle += -3.1415927410125732f;
    }
    ExtPointGunInDirection(reinterpret_cast<char*>(ped) + 0x678,
                           angle, pitch, flag, -1.0f);
}

bool CTaskSimpleGangDriveBy::LineOfSightClearForAttack(
    CPed* ped, CVector& coords) {
    if (timerMs > m_nLOSCheckTime) {
        uint32 now = timerMs;
        m_bLOSBlocked = false;
        if (m_pTargetEntity) {
            const CVector& pedPos = EntityPos(ped);
            const CVector from(pedPos.x, pedPos.y,
                               pedPos.z + 0.5f);
            worldIgnoreEntity = m_pTargetEntity;
            const bool clear = ExtGetIsLineOfSightClear(
                from, coords, true, false, false, false, false,
                true, false);
            if (!clear)
                m_bLOSBlocked = true;
            now = timerMs;
            worldIgnoreEntity = nullptr;
        }
        m_nLOSCheckTime =
            now +
            static_cast<uint32>(static_cast<int32>(
                RandFraction() * 500.0f)) +
            0x6D6;
    }
    return !m_bLOSBlocked;
}

void CTaskSimpleGangDriveBy::FinishAnimGangDriveByCB(
    CAnimBlendAssociation* anim, void* data) {
    auto* task = static_cast<CTaskSimpleGangDriveBy*>(data);
    if (task->m_pAnim == anim)
        task->m_pAnim = nullptr;
}

CTask* CTaskSimpleGangDriveBy::Clone() const {
    auto* task = new CTaskSimpleGangDriveBy(
        m_pTargetEntity, &m_vecCoords, m_fAbortRange,
        m_nFrequencyPercentage, m_nDrivebyStyle, m_bSeatRHS);
    task->m_bFromScriptCommand = m_bFromScriptCommand;
    return task;
}

int32 CTaskSimpleGangDriveBy::GetTaskType() const {
    return 1022;
}

namespace {

// Fenced save/load of one value (TERAMATI inline pattern:
// malloc copy on save, 2-byte fence discard on load).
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

} // namespace

void CTaskSimpleGangDriveBy::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1022) {
        ExtClassSerializeError(1022, GetTaskType());
        return;
    }
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        const int32 type =
            At<uint8>(m_pTargetEntity, 0x5A) & 0x7;
        SaveValue<int32>(type);
        // Other types save no reference (quirk, TERAMATI).
        if (type == 2)
            SaveValue<int32>(
                ExtGetPoolVehicleRef(m_pTargetEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGetPoolPedRef(m_pTargetEntity));
    }
    SaveValue<CVector>(m_vecCoords);
    SaveValue<float>(m_fAbortRange);
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_nFrequencyPercentage, 1);
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_nDrivebyStyle, 1);
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bSeatRHS, 1);
}

CTask* CTaskSimpleGangDriveBy::CreateTask() {
    const int32 type = LoadValue<int32>();
    CEntity* target = nullptr;
    if (type == 2 || type == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            target = static_cast<CEntity*>(
                type == 2 ? ExtPoolsGetVehicle(ref)
                          : ExtPoolsGetPed(ref));
        }
    }
    const CVector coords = LoadValue<CVector>();
    const float abortRange = LoadValue<float>();
    const int8 frequency = LoadValue<int8>();
    const int8 style = LoadValue<int8>();
    const bool seatRHS = LoadValue<bool>();
    return new CTaskSimpleGangDriveBy(target, &coords,
                                      abortRange, frequency,
                                      style, seatRHS);
}
