// WaterCreature_c — see WaterCreature.h for layout reuse,
// quirks and claim labels. Addresses are the locked arm64 target.

#include "WaterCreature.h"

#include <cmath>   // atan2f, sinf, cosf (LIBC in the original)
#include <cstdlib> // rand (rand@LIBC in the original)

#include "../Core/Camera.h"     // CCamera, TheCamera, CEntity
#include "../Core/General.h"    // CGeneral angle helpers
#include "../Core/WaterLevel.h" // CWaterLevel::GetWaterLevel

// Minimal shadows (see header conflict note): only the members
// this TU touches, at their original offsets, with the original
// mangled names. CObject is 0x1F8 (DWARF); the full layout lives
// in Objects/Object.h, which cannot be included here (its
// CPhysical stand-in collides with Core/Physical.h's, and
// Core/World.h's CPtrNode family collides with both). The
// deleting destructor is vtable slot 1 and SetIsStatic slot 5,
// as in the original calls.
class CObject : public CEntity {
public:
    float m_fPrevDistFromCam;  // 0x5C (in CEntity tail padding)
    uint32 m_LastCollisionTime; // 0x60
    uint32 m_nPhysicalFlags;   // 0x64, bit 1 = bDoGravity
    uint8 m_pad68[0x1A0 - 0x68];
    uint8 ObjectCreatedBy;     // 0x1A0
    uint8 m_pad1A1[0x1F8 - 0x1A1];

    static uint16 nNoTempObjects; // 0xC32714

    CObject(int32 modelIndex, bool createRwObject) noexcept; // 0x53BC64
    ~CObject() override;                                     // 0x53BDA0
    void SetIsStatic(bool isStatic) override;                // slot 5

    // Pool allocation (0x53C0C0); size argument ignored there.
    static void* operator new(std::size_t size) throw();
};
VALIDATE_SIZE(CObject, 0x1F8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CObject, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CObject, ObjectCreatedBy, 0x1A0);
#pragma GCC diagnostic pop

class CColPoint; // Collision/ColPrimitives.h, size 0x2C

class CWorld {
public:
    static void Add(CEntity* entity);    // 0x507518
    static void Remove(CEntity* entity); // 0x5073A0
    // Bool order INFERENSI (buildings first); the original passes
    // true then seven falses (TERAMATI).
    static bool ProcessLineOfSight(const CVector& start,
                                   const CVector& end,
                                   CColPoint& colPoint,
                                   CEntity*& entity, bool buildings,
                                   bool vehicles, bool peds,
                                   bool objects, bool dummies,
                                   bool seeThrough, bool shootThrough,
                                   bool extra); // 0x508C7C
};

// Only the pool's deal-with-no-memory byte (+0x19, TERAMATI) is
// touched; the CPool layout itself is Core/Pools.h's.
struct ObjectPoolShadow {
    uint8 m_pad[0x19];
    uint8 m_bDealWithNoMemory; // 0x19
};
class CPools {
public:
    static ObjectPoolShadow* ms_pObjectPool; // 0xBC3BD0
};

class CGame {
public:
    static int32 currArea; // 0xBC2418
};

// CPed is only reached for its CPlaceable position; a shadow
// return type avoids Ped.h. FindPlayerPed 0x4EFAE0.
CPlaceable* FindPlayerPedShadow(int32 player)
    asm("_Z13FindPlayerPedi");

// CObject ctor reached directly (see Init); bool = b in mangling.
void CObjectCtor(CObject* object, int32 modelIndex, bool createRwObject)
    asm("_ZN7CObjectC1Eib");

namespace {

constexpr float kPi = 3.1415927410125732f;     // .rodata 0x70C190
constexpr float kTwoPi = 6.2831854820251465f;  // .rodata 0x710AF4
constexpr float kRandScale = 1.0f / 2147483648.0f; // 0x70C0E0
constexpr float kRollScale = 1.0f / 65536.0f;      // 0x71354C

// CPlaceable position pattern inlined in the original
// (TERAMATI): matrix translation when allocated, else the
// simple transform.
CVector GetPlaceablePosition(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? CVector(placeable.m_pMat->tx, placeable.m_pMat->ty,
                         placeable.m_pMat->tz)
               : placeable.m_transform.m_translate;
}

void SetPlaceablePosition(CPlaceable& placeable, const CVector& pos) {
    if (placeable.m_pMat) {
        placeable.m_pMat->tx = pos.x;
        placeable.m_pMat->ty = pos.y;
        placeable.m_pMat->tz = pos.z;
    } else {
        placeable.m_transform.m_translate = pos;
    }
}

// Heading pattern inlined in the original (TERAMATI).
float GetPlaceableHeading(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? std::atan2(-placeable.m_pMat->xy,
                            placeable.m_pMat->yy)
               : placeable.m_transform.m_heading;
}

void SetPlaceableHeading(CPlaceable& placeable, float heading) {
    if (placeable.m_pMat)
        placeable.m_pMat->SetRotateZOnly(heading);
    else
        placeable.m_transform.m_heading = heading;
}

// Facing (matrix Y basis column, or heading-derived) inlined in
// the original (TERAMATI).
CVector GetPlaceableFacing(const CPlaceable& placeable) {
    if (placeable.m_pMat) {
        return CVector(placeable.m_pMat->xy, placeable.m_pMat->yy,
                       placeable.m_pMat->zy);
    }
    const float heading = placeable.m_transform.m_heading;
    return CVector(-std::sin(heading), std::cos(heading), 0.0f);
}

// RwMatrix refresh inlined in Init/Update (TERAMATI offsets:
// RwObject parent at +0x08, its matrix at +0x20; names
// INFERENSI).
void UpdateRwMatrix(CObject* object) {
    if (!object->m_pRwObject)
        return;
    uint8* frame = *reinterpret_cast<uint8**>(
        reinterpret_cast<uint8*>(object->m_pRwObject) + 0x08);
    RwMatrixTag* rwMatrix =
        reinterpret_cast<RwMatrixTag*>(frame + 0x20);
    if (object->m_pMat)
        object->m_pMat->UpdateRwMatrix(rwMatrix);
    else
        object->m_transform.UpdateRwMatrix(rwMatrix);
}

// (rand() & 0xFFFF) scaled to [0, range), truncated: the roll
// pattern in Update (TERAMATI).
int32 RandRoll(float range) {
    return static_cast<int32>((std::rand() & 0xFFFF) * kRollScale *
                              range);
}

} // namespace

// 0x6B70B8 (C1/C2): ListItem_c() + m_pObject = nullptr; every
// other member is left uninitialised. Provided through asm
// labels because WaterCreatureManager.h still default-defines
// the ctor/dtor inline (see WaterCreature.h).
void WaterCreature_c_ctor(WaterCreature_c* self)
    asm("_ZN15WaterCreature_cC2Ev");
// ListItem_c base ctor/dtor are the C2/D2 symbols in the
// original (0x43D7B8/0x43D7C0), not C1/D1.
void ListItem_c_ctor(ListItem_c* self) asm("_ZN10ListItem_cC2Ev");
void ListItem_c_dtor(ListItem_c* self) asm("_ZN10ListItem_cD2Ev");

void WaterCreature_c_ctor(WaterCreature_c* self) {
    ListItem_c_ctor(self);
    self->m_pObject = nullptr;
}
void WaterCreature_c_ctor_c1(WaterCreature_c* self)
    asm("_ZN15WaterCreature_cC1Ev")
        __attribute__((alias("_ZN15WaterCreature_cC2Ev")));

// 0x6B70DC (D1/D2): tail-call to ~ListItem_c().
void WaterCreature_c_dtor(WaterCreature_c* self)
    asm("_ZN15WaterCreature_cD2Ev");
void WaterCreature_c_dtor(WaterCreature_c* self) {
    ListItem_c_dtor(self);
}
void WaterCreature_c_dtor_d1(WaterCreature_c* self)
    asm("_ZN15WaterCreature_cD1Ev")
        __attribute__((alias("_ZN15WaterCreature_cD2Ev")));

// 0x6B70E0
uint8 WaterCreature_c::Init(int32 id, CVector* pos,
                            WaterCreature_c* leader, float waterLevel,
                            float depth) {
    if (CObject::nNoTempObjects > 149)
        return 0;
    const WaterCreatureInfo_t& info =
        WaterCreatureManager_c::ms_waterCreatureInfos[id];
    const float minGrouping = info.minGrouping;
    const float maxGrouping = info.maxGrouping;
    const float minSpeed = info.minSpeed;
    float speedMax = info.maxSpeed;

    if (!leader) {
        const float lowA = (waterLevel - depth) + 2.0f;
        const float lowB = waterLevel + -50.0f;
        const float high = waterLevel - info.minDepth;
        const float low = std::fmax(lowA, lowB); // fmaxnm
        if (high < low)
            return 0;
        pos->z = (high - low) * (std::rand() * kRandScale) + low;
    }

    CPools::ms_pObjectPool->m_bDealWithNoMemory = 1;
    // Explicit operator new + ctor call, as in the original: the
    // ctor runs even when operator new returned nullptr, and
    // only afterwards is m_pObject checked (quirk).
    m_pObject = static_cast<CObject*>(
        CObject::operator new(sizeof(CObject)));
    CObjectCtor(m_pObject, *info.pModelIndex, false);
    CPools::ms_pObjectPool->m_bDealWithNoMemory = 0;
    if (!m_pObject)
        return 0;

    m_pObject->m_areaCode = static_cast<uint8>(CGame::currArea);
    m_pObject->SetIsStatic(true);
    m_pObject->m_nFlags.bUnderwater = 1;
    m_pObject->m_nPhysicalFlags &= ~2u; // bDoGravity = 0
    m_pObject->m_nFlags.bUsesCollision = 0;
    m_pObject->ObjectCreatedBy = 5;
    if (static_cast<uint32>(id - 3) <= 1) // jellyfish
        m_pObject->m_nFlags.bDrawLast = 1;

    m_id = static_cast<uint8>(id);
    m_pLeader = leader;
    m_delete = 0;

    if (leader) {
        const float a = std::rand() * kRandScale * 2.0f - 1.0f;
        const float b = std::rand() * kRandScale * 2.0f - 1.0f;
        const float c = std::rand() * kRandScale - 0.5f;
        const float dist = (maxGrouping - minGrouping) *
                               (std::rand() * kRandScale) +
                           minGrouping;
        const CVector newPos(a * dist + pos->x, b * dist + pos->y,
                             c * dist + pos->z);
        m_offsetPos = CVector(pos->x - newPos.x, pos->y - newPos.y,
                              pos->z - newPos.z);
        SetPlaceablePosition(*m_pObject, newPos);
        m_targetHeading =
            GetPlaceableHeading(*leader->m_pObject);
        speedMax = leader->m_speed;
    } else {
        m_offsetPos = CVector(0.0f, 0.0f, 0.0f);
        SetPlaceablePosition(*m_pObject, *pos);
        m_targetHeading = std::rand() * kRandScale * kTwoPi - kPi;
    }

    m_speedBurstMult = 0;
    m_speed = (speedMax - minSpeed) * (std::rand() * kRandScale) +
              minSpeed;
    m_processingCollision = 1;

    SetPlaceableHeading(*m_pObject, m_targetHeading);
    UpdateRwMatrix(m_pObject);
    m_pObject->UpdateRwFrame();
    CWorld::Add(m_pObject);
    ++CObject::nNoTempObjects;
    return 1;
}

// 0x6B7470
void WaterCreature_c::Exit() {
    g_waterCreatureMan.m_waterCreatureList.RemoveItem(this);
    g_waterCreatureMan.m_waterCreaturePool.AddItem(this);
    CWorld::Remove(m_pObject);
    if (m_pObject)
        delete m_pObject;
    m_pObject = nullptr;
    --CObject::nNoTempObjects;
}

// 0x6B74E8
void WaterCreature_c::Update(float dt) {
    const WaterCreatureInfo_t& info =
        WaterCreatureManager_c::ms_waterCreatureInfos[m_id];

    if (m_pLeader) {
        const CVector leaderPos =
            GetPlaceablePosition(*m_pLeader->m_pObject);
        const CVector ownPos = GetPlaceablePosition(*m_pObject);
        CVector delta(leaderPos.x + m_offsetPos.x - ownPos.x,
                      leaderPos.y + m_offsetPos.y - ownPos.y,
                      leaderPos.z + m_offsetPos.z - ownPos.z);
        const float mag = delta.NormaliseAndMag();
        if (mag > 0.0f) {
            const float angle = CGeneral::LimitRadianAngle(
                CGeneral::GetRadianAngleBetweenPoints(delta.x,
                                                      delta.y,
                                                      0.0f, 0.0f));
            SetPlaceableHeading(*m_pObject, angle);
        }
        if (RandRoll(100.0f) < 5) {
            m_speed = (m_pLeader->m_speed - info.minSpeed) *
                          (std::rand() * kRandScale) +
                      info.minSpeed;
        }
        float speed = m_pLeader->m_speedBurstMult > 0
                          ? m_pLeader->m_speedBurst
                          : m_speed;
        if (mag > 2.0f)
            speed = (mag - 2.0f) * 1.1f * speed;
        const float maxStep = std::fmax(mag - 0.01f, 0.0f);
        const float step = std::fmin(speed * dt, maxStep);
        const CVector facing = GetPlaceableFacing(*m_pObject);
        SetPlaceablePosition(
            *m_pObject,
            CVector(step * facing.x + ownPos.x,
                    step * facing.y + ownPos.y,
                    step * facing.z + ownPos.z));
        if (mag > info.maxGrouping * 5.0f)
            m_pLeader = nullptr;
    } else {
        const float maxTurnAngle = info.maxTurnAngle;
        const float collCheckDist = info.collCheckDist;
        bool turned = false;
        if (!m_processingCollision && !m_speedBurstMult &&
            std::rand() * kRandScale < info.turnFreq) {
            m_targetHeading =
                std::rand() * kRandScale * kTwoPi - kPi;
            turned = true;
        }
        const CVector ownPos = GetPlaceablePosition(*m_pObject);
        const int32 roll = RandRoll(100.0f); // consumed always
        if (collCheckDist > 0.0f &&
            (turned || roll < 10 || m_processingCollision)) {
            const CVector facing = GetPlaceableFacing(*m_pObject);
            const CVector end(
                collCheckDist * facing.x + ownPos.x,
                collCheckDist * facing.y + ownPos.y,
                collCheckDist * facing.z + ownPos.z);
            // CColPoint is 0x2C; only the normal (+0x10) is read.
            alignas(16) uint8 colPointBuf[0x2C];
            CEntity* hitEntity = nullptr;
            const bool hit = CWorld::ProcessLineOfSight(
                ownPos, end,
                *reinterpret_cast<CColPoint*>(colPointBuf),
                hitEntity, true, false, false, false, false, false,
                false, false);
            if (hit) {
                const float* normal = reinterpret_cast<const float*>(
                    colPointBuf + 0x10);
                m_targetHeading = CGeneral::LimitRadianAngle(
                    CGeneral::GetRadianAngleBetweenPoints(
                        normal[0], normal[1], 0.0f, 0.0f));
            }
            m_processingCollision = hit ? 1 : 0;
        }

        float heading = GetPlaceableHeading(*m_pObject);
        if (heading + kPi < m_targetHeading)
            m_targetHeading += -kTwoPi;
        else if (heading - kPi > m_targetHeading)
            m_targetHeading += kTwoPi;
        const float diff = m_targetHeading - heading;
        if (std::fabs(diff) > maxTurnAngle)
            heading += diff < 0.0f ? -maxTurnAngle : maxTurnAngle;
        SetPlaceableHeading(*m_pObject, heading);

        if (m_processingCollision) {
            if (!m_speedBurstMult && RandRoll(1000.0f) <= 7) {
                m_speedBurstMult =
                    static_cast<int8>(RandRoll(10.0f) + 5);
                m_speedBurstTime = 0;
                m_speedBurstLength =
                    static_cast<uint16>(RandRoll(1500.0f) + 1000);
            }
        } else {
            const CVector playerPos =
                GetPlaceablePosition(*FindPlayerPedShadow(0));
            CVector delta(ownPos.x - playerPos.x,
                          ownPos.y - playerPos.y,
                          ownPos.z - playerPos.z);
            if (delta.NormaliseAndMag() < 5.0f) {
                m_speedBurstMult =
                    static_cast<int8>(RandRoll(15.0f) + 35);
                m_speedBurstTime = 0;
                m_speedBurstLength =
                    static_cast<uint16>(RandRoll(2500.0f) + 2000);
                m_targetHeading = CGeneral::LimitRadianAngle(
                    CGeneral::GetRadianAngleBetweenPoints(
                        delta.x, delta.y, 0.0f, 0.0f));
                if (m_id <= 2)
                    SetPlaceableHeading(*m_pObject, m_targetHeading);
            }
        }

        float speed = m_speed;
        if (m_speedBurstMult >= 1) {
            m_speedBurstTime = static_cast<uint16>(
                m_speedBurstTime +
                static_cast<int32>(dt * 1000.0f));
            float ratio =
                1.0f - static_cast<float>(m_speedBurstTime) /
                           static_cast<float>(m_speedBurstLength);
            ratio = std::fmax(ratio, 0.0f);
            speed = m_speed +
                    m_speed * (m_speedBurstMult * 0.1f) * ratio;
            m_speedBurst = speed;
            if (m_speedBurstTime >= m_speedBurstLength)
                m_speedBurstMult = 0;
        }
        const CVector facing = GetPlaceableFacing(*m_pObject);
        const float step = speed * dt;
        SetPlaceablePosition(
            *m_pObject,
            CVector(step * facing.x + ownPos.x,
                    step * facing.y + ownPos.y,
                    step * facing.z + ownPos.z));
    }

    if (static_cast<uint32>(m_id - 3) < 2) { // jellyfish
        const CVector pos = GetPlaceablePosition(*m_pObject);
        float level = 0.0f;
        if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level,
                                       true, nullptr)) {
            SetPlaceablePosition(
                *m_pObject,
                CVector(pos.x, pos.y, level + -0.2f));
        }
    }

    UpdateRwMatrix(m_pObject);
    m_pObject->UpdateRwFrame();
    CWorld::Remove(m_pObject);
    CWorld::Add(m_pObject);

    const CVector pos = GetPlaceablePosition(*m_pObject);
    const CVector camPos = GetPlaceablePosition(TheCamera);
    const float dx = pos.x - camPos.x;
    const float dy = pos.y - camPos.y;
    const float dz = pos.z - camPos.z;
    if (dx * dx + dy * dy + dz * dz > 3600.0f)
        g_waterCreatureMan.TryToExitGroup(this);
}
