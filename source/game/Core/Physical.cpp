// CPhysical — reimplemented from the arm64 disassembly of the
// locked target build (Core/Physical.cpp, 0x4E044C..0x4EB2E0).
// Status: reversed, NOT yet verified on device. Quirks of the
// original are preserved and marked; derived-class fields are
// reached by raw offset (names BELUM TERBUKTI).

#include "Physical.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo

// Minimal redeclaration (see Physical.h note): only the static
// array is needed; ModelInfo.h cannot be included here yet.
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000]; // 0xB666E0
};

namespace {

// CVector arithmetic is inlined in the original; local helpers
// keep the transcription readable without new symbols.
CVector operator+(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector operator-(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
CVector operator-(const CVector& a) {
    return CVector(-a.x, -a.y, -a.z);
}
CVector operator*(const CVector& a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}
CVector operator/(const CVector& a, float s) {
    return CVector(a.x / s, a.y / s, a.z / s);
}
CVector& operator+=(CVector& a, const CVector& b) {
    a.x += b.x; a.y += b.y; a.z += b.z;
    return a;
}
CVector& operator-=(CVector& a, const CVector& b) {
    a.x -= b.x; a.y -= b.y; a.z -= b.z;
    return a;
}
CVector& operator*=(CVector& a, float s) {
    a.x *= s; a.y *= s; a.z *= s;
    return a;
}
float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
float MagSqr(const CVector& a) { return Dot(a, a); }
float Mag(const CVector& a) { return std::sqrt(MagSqr(a)); }
float Min(float a, float b) { return a < b ? a : b; }
float Max(float a, float b) { return a > b ? a : b; }

// Raw derived-class field access (offsets TERAMATI).
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

uint32& FlagsWord(CPhysical* p) { return At<uint32>(p, 0x64); }
uint32& EntityFlagsWord(CEntity* e) { return At<uint32>(e, 0x28); }

// Position accessors matching the original's inline pattern:
// matrix translation when allocated, else simple transform.
CVector GetPos(const CEntity* e) {
    return e->m_pMat ? CVector(e->m_pMat->tx, e->m_pMat->ty,
                               e->m_pMat->tz)
                     : e->m_transform.m_translate;
}
void SetPos(CEntity* e, const CVector& pos) {
    if (e->m_pMat) {
        e->m_pMat->tx = pos.x;
        e->m_pMat->ty = pos.y;
        e->m_pMat->tz = pos.z;
    } else {
        e->m_transform.m_translate = pos;
    }
}
CMatrix& EnsureMatrix(CEntity* e) {
    if (!e->m_pMat) {
        e->AllocateMatrix();
        e->m_transform.UpdateMatrix(e->m_pMat);
    }
    return *e->m_pMat;
}

// Virtual slot 50: CVector f(CVector*) on special-col-model
// vehicles; slot 54: float f() in the ghost path. Names BELUM
// TERBUKTI; called through the vtable as in the original.
CVector CallSlot50(CPhysical* p, CVector* point) {
    using Fn = CVector (*)(CPhysical*, CVector*);
    void** vtable = *reinterpret_cast<void***>(p);
    return reinterpret_cast<Fn>(vtable[50])(p, point);
}
float CallSlot54(CPhysical* p) {
    using Fn = float (*)(CPhysical*);
    void** vtable = *reinterpret_cast<void***>(p);
    return reinterpret_cast<Fn>(vtable[54])(p);
}

void ReportCollisionAudio(CEntity* a, CEntity* b, uint8 surfaceA,
                          uint8 surfaceB, CColPoint& col,
                          float volume) {
    AudioEngine.ReportCollision(a, b, surfaceA, surfaceB,
                                col.m_vecPosition,
                                &col.m_vecNormal, volume, 1.0f,
                                0, 0);
}

// Glass-model test shared by the static-object paths: model
// info virtual slot 2 returns a pointer whose flags at +0x2C
// satisfy ((flags & 0x7000) | 0x800) == 0x2800 (TERAMATI).
bool IsGlassModel(CEntity* entity) {
    CBaseModelInfo* info =
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex];
    using Fn = void* (*)(CBaseModelInfo*);
    void** vtable = *reinterpret_cast<void***>(info);
    void* atomic = reinterpret_cast<Fn>(vtable[2])(info);
    if (!atomic)
        return false;
    uint16 flags = At<uint16>(atomic, 0x2C);
    return ((flags & 0x7000) | 0x800) == 0x2800;
}

// Static-object break side effects (hydrant / parking meter /
// mark), shared by ApplyCollision/ApplySoftCollision.
void StaticObjectBreakEffects(CPhysical* other) {
    int16 model = other->m_nModelIndex;
    if (model == MI_FIRE_HYDRANT &&
        !(At<uint8>(other, 0x1A4) & 0x40)) {
        CVector pos = GetPos(other);
        g_fx.TriggerWaterHydrant(pos);
        At<uint32>(other, 0x1A4) |= 0x40;
        return;
    }
    if ((model == MI_PARKINGMETER || model == MI_PARKINGMETER2) &&
        !(At<uint8>(other, 0x1A4) & 0x40)) {
        CPickups::CreateSomeMoney(GetPos(other),
                                  std::rand() % 100);
        At<uint32>(other, 0x1A4) |= 0x40;
        return;
    }
    if (other->GetType() == 4 &&
        At<uint8>(At<void*>(other, 0x1C4), 0x1F) == 0)
        At<uint32>(other, 0x1A4) |= 0x40;
}

void PlayerBreakStat() {
    uint8* player = CWorld::Players +
                    CWorld::PlayerInFocus * 0x1D8;
    At<int32>(player, 0x17C) += 2;
    CStats::IncrementStat(125,
                          static_cast<float>(std::rand() % 30 + 30));
}

// Effective mass along the contact normal, as computed inline
// throughout: 1 / ((door ? 0 : 1/(mult*mass)) +
// |cross(rel-com, normal)|^2 / (mult*turnMass)).
float EffectiveMass(CPhysical* p, float mult, const CVector& rel,
                    const CVector& com, const CVector& normal,
                    bool door) {
    CVector cross = CrossProduct(rel - com, normal);
    float inv = MagSqr(cross) / (mult * p->m_fTurnMass);
    if (!door)
        inv += 1.0f / (mult * p->m_fMass);
    return 1.0f / inv;
}

} // namespace

// 0x4E044C. Quirk: m_LastCollisionTime, m_fElasticity,
// m_fBuoyancyConstant and the attach offsets are left
// uninitialised by the original (CVector's default ctor zeroes
// the offsets here; recorded deviation).
CPhysical::CPhysical() {
    m_listEntryInfo.m_pHead = nullptr;
    AllocateStaticMatrix();
    m_pMat->SetUnity();
    m_vecMoveSpeed = CVector();
    m_vecTurnSpeed = CVector();
    m_vecMoveFriction = CVector();
    m_vecTurnFriction = CVector();
    m_vecAverageMoveSpeed = CVector();
    m_vecAverageTurnSpeed = CVector();
    m_fMass = 1.0f;
    m_fTurnMass = 1.0f;
    m_fMassMultiplier = 1.0f;
    m_fAirResistance = 0.1f;
    std::memset(m_aCollisionRecordPtrs, 0,
                sizeof(m_aCollisionRecordPtrs));
    m_nNoOfStaticFrames = 0;
    m_nNoOfCollisionRecords = 0;
    m_LastMaterialToHaveBeenStandingOn = 0;
    m_pMovingListNode = nullptr;
    m_fDamageImpulseMagnitude = 0.0f;
    m_pDamageEntity = nullptr;
    m_vecDamageNormal = CVector();
    m_vecDamagePos = CVector();
    m_nDamagedPieceType = 0;
    FlagsWord(this) = 2; // bDoGravity only
    m_nFlags.bUsesCollision = 1;
    m_fPrevDistFromCam = 100.0f;
    m_vecCOM = CVector();
    m_fTrueDistanceTravelled = 0.0f;
    m_pAttachToEntity = nullptr;
    m_AttachQuat.imag = CVector();
    m_AttachQuat.real = 0.0f;
    m_pNOCollisionVehicle = nullptr;
    m_lightingFromCollision = 1.0f;
    m_lightingFromPointLights = 0.0f;
    m_pRealTimeShadow = nullptr;
}

// 0x4E051C (D1/D2), 0x4E0568 (D0).
CPhysical::~CPhysical() {
    if (m_pRealTimeShadow)
        g_realTimeShadowMan.ReturnRealTimeShadow(m_pRealTimeShadow);
    m_listEntryInfo.Flush();
}

// 0x4E05BC
CRect CPhysical::GetBoundRect() const {
    CVector centre = GetBoundCentre();
    float radius = CModelInfo::ms_modelInfoPtrs[m_nModelIndex]
                       ->m_pColModel->m_sphereBound.m_fRadius;
    return CRect(centre.x - radius, centre.y + radius,
                 centre.x + radius, centre.y - radius);
}

namespace {

CPtrNodeDoubleLink** SectorListHead(CRepeatSector* sector,
                                    int32 type) {
    switch (type) {
    case 2: return &sector->m_vehicles;
    case 3: return &sector->m_peds;
    case 4: return &sector->m_objects;
    default: return nullptr; // original dereferences it
    }
}

int32 SectorCoord(float v) {
    return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
}

void UnlinkPtrNode(CEntryInfoNode* entry) {
    CPtrNodeDoubleLink* node = entry->m_pPtrNode;
    if (node->m_pPrevious) {
        node->m_pPrevious->next = node->next;
    } else {
        *entry->m_ppListHead =
            static_cast<CPtrNodeDoubleLink*>(node->next);
    }
    if (node->next)
        static_cast<CPtrNodeDoubleLink*>(node->next)
            ->m_pPrevious = node->m_pPrevious;
}

} // namespace

// 0x4E0608
void CPhysical::Add() {
    if (m_nFlags.bIsBIGBuilding) {
        CEntity::Add();
        return;
    }
    CRect rect = GetBoundRect();
    int32 left = SectorCoord(rect.left);
    int32 right = SectorCoord(rect.right);
    int32 bottom = SectorCoord(rect.bottom);
    int32 top = SectorCoord(rect.top);
    if (static_cast<uint32>(left + 120) > 240 ||
        static_cast<uint32>(right + 120) > 240 ||
        static_cast<uint32>(bottom + 120) > 240 ||
        static_cast<uint32>(top + 120) > 240)
        return;
    for (int32 y = bottom; y <= top; ++y) {
        for (int32 x = left; x <= right; ++x) {
            CRepeatSector* sector =
                &CWorld::ms_aRepeatSectors[(x & 15) |
                                           ((y & 15) << 4)];
            CPtrNodeDoubleLink** head =
                SectorListHead(sector, GetType());
            CEntryInfoNode* entry = new CEntryInfoNode;
            CPtrNodeDoubleLink* node = new CPtrNodeDoubleLink;
            node->item = this;
            node->m_pPrevious = nullptr;
            node->next = *head;
            if (*head)
                (*head)->m_pPrevious = node;
            *head = node;
            entry->m_ppListHead = head;
            entry->m_pPtrNode = node;
            entry->m_pSector = sector;
            entry->m_pPrevious = nullptr;
            entry->m_pNext = m_listEntryInfo.m_pHead;
            if (m_listEntryInfo.m_pHead)
                m_listEntryInfo.m_pHead->m_pPrevious = entry;
            m_listEntryInfo.m_pHead = entry;
        }
    }
}

// 0x4E07EC
void CPhysical::Remove() {
    if (m_nFlags.bIsBIGBuilding) {
        CEntity::Remove();
        return;
    }
    CEntryInfoNode* entry = m_listEntryInfo.m_pHead;
    while (entry) {
        CEntryInfoNode* next = entry->m_pNext;
        UnlinkPtrNode(entry);
        delete entry->m_pPtrNode;
        if (entry->m_pPrevious)
            entry->m_pPrevious->m_pNext = entry->m_pNext;
        else
            m_listEntryInfo.m_pHead = entry->m_pNext;
        if (entry->m_pNext)
            entry->m_pNext->m_pPrevious = entry->m_pPrevious;
        delete entry;
        entry = next;
    }
}

// 0x4E08D0. No bounds check (quirk): reuses old entries in
// order for the new sectors, creates more when exhausted,
// deletes leftovers. A type other than 2/3/4 yields a null
// list head: dereferenced when an old entry exists, sector
// skipped when none does.
void CPhysical::RemoveAndAdd() {
    if (m_nFlags.bIsBIGBuilding) {
        CEntity::Remove();
        CEntity::Add();
        return;
    }
    CRect rect = GetBoundRect();
    int32 left = SectorCoord(rect.left);
    int32 right = SectorCoord(rect.right);
    int32 bottom = SectorCoord(rect.bottom);
    int32 top = SectorCoord(rect.top);
    CEntryInfoNode* entry = m_listEntryInfo.m_pHead;
    for (int32 y = bottom; y <= top; ++y) {
        for (int32 x = left; x <= right; ++x) {
            CRepeatSector* sector =
                &CWorld::ms_aRepeatSectors[(x & 15) |
                                           ((y & 15) << 4)];
            CPtrNodeDoubleLink** head =
                SectorListHead(sector, GetType());
            if (entry) {
                CEntryInfoNode* current = entry;
                entry = entry->m_pNext;
                UnlinkPtrNode(current);
                CPtrNodeDoubleLink* node = current->m_pPtrNode;
                node->m_pPrevious = nullptr;
                node->next = *head;
                if (*head)
                    (*head)->m_pPrevious = node;
                *head = node;
                current->m_ppListHead = head;
                current->m_pSector = sector;
            } else if (head) {
                // batch54 TERAMATI disasm orig 0x4E09F4/
                // 0x4E0A20: CPtrNodeDoubleLink dialokasi
                // + dilink dulu, CEntryInfoNode sesudah
                // (A/B batch53 logdiff alloc pertama
                // orig PtrNode(24) vs rev EntryInfo(40)).
                CPtrNodeDoubleLink* node =
                    new CPtrNodeDoubleLink;
                node->item = this;
                node->m_pPrevious = nullptr;
                node->next = *head;
                if (*head)
                    (*head)->m_pPrevious = node;
                *head = node;
                CEntryInfoNode* fresh = new CEntryInfoNode;
                fresh->m_ppListHead = head;
                fresh->m_pPtrNode = node;
                fresh->m_pSector = sector;
                fresh->m_pPrevious = nullptr;
                fresh->m_pNext = m_listEntryInfo.m_pHead;
                if (m_listEntryInfo.m_pHead)
                    m_listEntryInfo.m_pHead->m_pPrevious = fresh;
                m_listEntryInfo.m_pHead = fresh;
            }
        }
    }
    while (entry) {
        CEntryInfoNode* next = entry->m_pNext;
        UnlinkPtrNode(entry);
        delete entry->m_pPtrNode;
        if (entry->m_pPrevious)
            entry->m_pPrevious->m_pNext = entry->m_pNext;
        else
            m_listEntryInfo.m_pHead = entry->m_pNext;
        if (entry->m_pNext)
            entry->m_pNext->m_pPrevious = entry->m_pPrevious;
        delete entry;
        entry = next;
    }
}

// 0x4E0BBC
void CPhysical::AddToMovingList() {
    if (m_pMovingListNode)
        return;
    if (m_nFlags.bIsStaticWaitingForCollision)
        return;
    CPtrNodeDoubleLink* node = new CPtrNodeDoubleLink;
    node->item = this;
    node->m_pPrevious = nullptr;
    node->next = CWorld::ms_listMovingEntityPtrs;
    if (CWorld::ms_listMovingEntityPtrs)
        CWorld::ms_listMovingEntityPtrs->m_pPrevious = node;
    CWorld::ms_listMovingEntityPtrs = node;
    m_pMovingListNode = node;
}

// 0x4E0C18
void CPhysical::RemoveFromMovingList() {
    CPtrNodeDoubleLink* node = m_pMovingListNode;
    if (!node)
        return;
    if (node->m_pPrevious) {
        node->m_pPrevious->next = node->next;
    } else {
        CWorld::ms_listMovingEntityPtrs =
            static_cast<CPtrNodeDoubleLink*>(node->next);
    }
    if (node->next)
        static_cast<CPtrNodeDoubleLink*>(node->next)
            ->m_pPrevious = node->m_pPrevious;
    delete node;
    m_pMovingListNode = nullptr;
}

// 0x4E0C94. Quirk: RegisterReference is called even when
// entity is null; the pool-ball tail dereferences entity.
void CPhysical::SetDamagedPieceRecord(float impulse,
                                      CEntity* entity,
                                      CColPoint& colPoint,
                                      float scale) {
    if (m_fDamageImpulseMagnitude < impulse) {
        m_nDamagedPieceType = colPoint.m_dataA.m_nPieceType;
        m_fDamageImpulseMagnitude = impulse;
        if (m_pDamageEntity)
            CleanUpOldReference(&m_pDamageEntity);
        m_pDamageEntity = entity;
        entity->RegisterReference(&m_pDamageEntity);
        m_vecDamagePos = colPoint.m_vecPosition;
        m_vecDamageNormal = colPoint.m_vecNormal * scale;
    }
    if (GetType() == 4 &&
        colPoint.m_dataB.m_nSurfaceType == 0x41) {
        At<uint32>(this, 0x1A4) |= 0x80000;
    } else if (entity->GetType() == 4 &&
               colPoint.m_dataA.m_nSurfaceType == 0x41) {
        At<uint32>(entity, 0x1A4) |= 0x80000;
    }
    if (!m_nPhysicalFlags.bPoolBallPhysics)
        return;
    if (entity->m_nModelIndex != MI_POOL_CUE_BALL)
        return;
    if (GetType() != 4)
        return;
    uint8& state = At<uint8>(this, 0x1AC);
    state = (state == 0xFF) ? 0x35 : 0x32;
}

// 0x4E0DE0
void CPhysical::ApplyMoveForce(CVector force) {
    if (m_nPhysicalFlags.bDoorPhysics ||
        m_nPhysicalFlags.bHangingPhysics)
        return;
    if (m_nPhysicalFlags.bPoolBallPhysics)
        force.z = 0.0f;
    m_vecMoveSpeed += force * (1.0f / m_fMass);
}

// 0x4E2218
void CPhysical::ApplyFrictionMoveForce(CVector force) {
    if (m_nPhysicalFlags.bDoorPhysics ||
        m_nPhysicalFlags.bHangingPhysics)
        return;
    if (m_nPhysicalFlags.bPoolBallPhysics)
        force.z = 0.0f;
    m_vecMoveFriction += force * (1.0f / m_fMass);
}

namespace {
CVector ComWorld(CPhysical* p) {
    return p->m_nPhysicalFlags.bHangingPhysics
               ? CVector()
               : Multiply3x3(*p->m_pMat, p->m_vecCOM);
}
} // namespace

// 0x4E0E28
void CPhysical::ApplyTurnForce(CVector force, CVector point) {
    if (m_nPhysicalFlags.bPedPhysics)
        return;
    CVector com = ComWorld(this);
    if (m_nPhysicalFlags.bDoorPhysics) {
        point.z = 0.0f;
        force.z = 0.0f;
    }
    m_vecTurnSpeed +=
        CrossProduct(point - com, force) * (1.0f / m_fTurnMass);
}

// 0x4E2260. Hanging: effective turn mass grows with COM z.
void CPhysical::ApplyFrictionTurnForce(CVector force,
                                       CVector point) {
    if (m_nPhysicalFlags.bPedPhysics)
        return;
    float turnMass = m_fTurnMass;
    CVector com;
    if (m_nPhysicalFlags.bHangingPhysics) {
        turnMass += m_vecCOM.z * (m_fMass * 0.5f * m_vecCOM.z);
        com = CVector();
    } else {
        com = Multiply3x3(*m_pMat, m_vecCOM);
    }
    if (m_nPhysicalFlags.bDoorPhysics) {
        point.z = 0.0f;
        force.z = 0.0f;
    }
    m_vecTurnFriction +=
        CrossProduct(point - com, force) * (1.0f / turnMass);
}

// 0x4E0F00
void CPhysical::ApplyForce(CVector force, CVector point,
                           bool applyTurn) {
    if (!m_nPhysicalFlags.bDoorPhysics &&
        !m_nPhysicalFlags.bHangingPhysics) {
        CVector moveForce = force;
        if (m_nPhysicalFlags.bPoolBallPhysics)
            moveForce.z = 0.0f;
        m_vecMoveSpeed += moveForce * (1.0f / m_fMass);
    }
    if (m_nPhysicalFlags.bPedPhysics || !applyTurn)
        return;
    float turnMass = m_fTurnMass;
    CVector com;
    if (m_nPhysicalFlags.bHangingPhysics) {
        turnMass += m_vecCOM.z * (m_fMass * 0.5f * m_vecCOM.z);
        com = CVector();
    } else {
        com = Multiply3x3(*m_pMat, m_vecCOM);
    }
    if (m_nPhysicalFlags.bDoorPhysics) {
        point.z = 0.0f;
        force.z = 0.0f;
    }
    m_vecTurnSpeed +=
        CrossProduct(point - com, force) * (1.0f / turnMass);
}

// 0x4E2358
void CPhysical::ApplyFrictionForce(CVector force, CVector point) {
    ApplyFrictionMoveForce(force);
    ApplyFrictionTurnForce(force, point);
}

// 0x4E1038
CVector CPhysical::GetSpeed(CVector point) {
    CVector com = ComWorld(this);
    return m_vecMoveSpeed +
           CrossProduct(m_vecTurnSpeed + m_vecTurnFriction,
                        point - com) +
           m_vecMoveFriction;
}

// 0x4E1104. m_pMat is assumed allocated (original derefs it).
void CPhysical::ApplyMoveSpeed() {
    if (m_nPhysicalFlags.bDoorPhysics ||
        m_nPhysicalFlags.bCoorsFrozenByScript) {
        m_vecMoveSpeed = CVector();
        return;
    }
    float ts = CTimer::ms_fTimeStep;
    m_pMat->tx += ts * m_vecMoveSpeed.x;
    m_pMat->ty += ts * m_vecMoveSpeed.y;
    m_pMat->tz += ts * m_vecMoveSpeed.z;
}

// 0x4E116C
void CPhysical::ApplyTurnSpeed() {
    if (m_nPhysicalFlags.bCoorsFrozenByScript) {
        m_vecTurnSpeed = CVector();
        return;
    }
    CVector ang = m_vecTurnSpeed * CTimer::ms_fTimeStep;
    CVector right(m_pMat->xx, m_pMat->yx, m_pMat->zx);
    CVector up(m_pMat->xy, m_pMat->yy, m_pMat->zy);
    CVector at(m_pMat->xz, m_pMat->yz, m_pMat->zz);
    right += CrossProduct(ang, right);
    up += CrossProduct(ang, up);
    at += CrossProduct(ang, at);
    m_pMat->xx = right.x; m_pMat->yx = right.y; m_pMat->zx = right.z;
    m_pMat->xy = up.x;    m_pMat->yy = up.y;    m_pMat->zy = up.z;
    m_pMat->xz = at.x;    m_pMat->yz = at.y;    m_pMat->zz = at.z;
    if (!m_nPhysicalFlags.bDoorPhysics &&
        !m_nPhysicalFlags.bHangingPhysics) {
        CVector shift = CrossProduct(
            ang, Multiply3x3(*m_pMat, -m_vecCOM));
        m_pMat->tx += shift.x;
        m_pMat->ty += shift.y;
        m_pMat->tz += shift.z;
    }
}

// 0x4E1300. Sub-steps rewrite the global time step and restore
// it as max(ts, 1e-5) (quirk when ts < 1e-5).
void CPhysical::ApplySpeed() {
    float ts = CTimer::ms_fTimeStep;
    if (m_nPhysicalFlags.bPoolBallPhysics) {
        CVector pos = GetPos(this);
        bool bounced = false;
        float signX = 0.0f, signY = 0.0f, hitSpeed = 0.0f;
        float usedTime = 0.0f;
        if (m_nPhysicalFlags.bDoGravity) {
            float newZ = pos.z + ts * m_vecMoveSpeed.z;
            if (newZ < CWorld::SnookerTableMin.z) {
                SetPos(this, CVector(pos.x, pos.y,
                                     CWorld::SnookerTableMin.z));
                m_vecMoveSpeed = CVector();
            }
        } else {
            float tx = 1000.0f, ty = 1000.0f;
            if (m_vecMoveSpeed.x > 0.0f &&
                pos.x + ts * m_vecMoveSpeed.x >
                    CWorld::SnookerTableMax.x)
                tx = (CWorld::SnookerTableMax.x - pos.x) /
                     m_vecMoveSpeed.x;
            else if (m_vecMoveSpeed.x < 0.0f &&
                     pos.x + ts * m_vecMoveSpeed.x <
                         CWorld::SnookerTableMin.x)
                tx = (CWorld::SnookerTableMin.x - pos.x) /
                     m_vecMoveSpeed.x;
            if (m_vecMoveSpeed.y > 0.0f &&
                pos.y + ts * m_vecMoveSpeed.y >
                    CWorld::SnookerTableMax.y)
                ty = (CWorld::SnookerTableMax.y - pos.y) /
                     m_vecMoveSpeed.y;
            else if (m_vecMoveSpeed.y < 0.0f &&
                     pos.y + ts * m_vecMoveSpeed.y <
                         CWorld::SnookerTableMin.y)
                ty = (CWorld::SnookerTableMin.y - pos.y) /
                     m_vecMoveSpeed.y;
            float midX = (CWorld::SnookerTableMin.x +
                          CWorld::SnookerTableMax.x) * 0.5f;
            float midY = (CWorld::SnookerTableMin.y +
                          CWorld::SnookerTableMax.y) * 0.5f;
            if (tx < ts && tx < ty) {
                signX = m_vecMoveSpeed.x > 0.0f ? -1.0f : 1.0f;
                CTimer::ms_fTimeStep = Max(tx, 1e-5f);
                ApplyMoveSpeed();
                ApplyTurnSpeed();
                hitSpeed = std::fabs(m_vecMoveSpeed.x);
                usedTime = tx;
                bounced = true;
                if (pos.y > CWorld::SnookerTableMax.y - 0.06f ||
                    pos.y < CWorld::SnookerTableMin.y + 0.06f) {
                    m_nPhysicalFlags.bDoGravity = 1;
                    float clamped =
                        Max(-0.03f, Min(0.03f,
                                        ts * m_vecMoveSpeed.y));
                    m_vecMoveSpeed.y = clamped / ts;
                    signY = 0.0f;
                } else if ((CWorld::SnookerTableMax.y -
                            CWorld::SnookerTableMin.y) >
                               (CWorld::SnookerTableMax.x -
                                CWorld::SnookerTableMin.x) &&
                           (pos.y > midY + 0.06f ||
                            pos.y < midY - 0.06f)) {
                    m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
                    signY = 0.0f;
                } else if (pos.y <= midY + 0.06f &&
                           pos.y >= midY - 0.06f) {
                    float clamped =
                        Max(-0.03f, Min(0.03f,
                                        ts * m_vecMoveSpeed.y));
                    m_vecMoveSpeed.y = clamped / ts;
                } else {
                    m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
                }
                m_vecMoveSpeed.x = signX * hitSpeed;
            } else if (ty < ts) {
                signY = m_vecMoveSpeed.y > 0.0f ? -1.0f : 1.0f;
                CTimer::ms_fTimeStep = Max(ty, 1e-5f);
                ApplyMoveSpeed();
                ApplyTurnSpeed();
                hitSpeed = std::fabs(m_vecMoveSpeed.y);
                usedTime = ty;
                bounced = true;
                if (pos.x > CWorld::SnookerTableMax.x - 0.06f ||
                    pos.x < CWorld::SnookerTableMin.x + 0.06f) {
                    m_nPhysicalFlags.bDoGravity = 1;
                    float clamped =
                        Max(-0.03f, Min(0.03f,
                                        ts * m_vecMoveSpeed.x));
                    m_vecMoveSpeed.x = clamped / ts;
                    signX = 0.0f;
                } else if ((CWorld::SnookerTableMax.x -
                            CWorld::SnookerTableMin.x) >
                               (CWorld::SnookerTableMax.y -
                                CWorld::SnookerTableMin.y) &&
                           (pos.x > midX + 0.06f ||
                            pos.x < midX - 0.06f)) {
                    m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
                    signX = 0.0f;
                } else if (pos.x <= midX + 0.06f &&
                           pos.x >= midX - 0.06f) {
                    float clamped =
                        Max(-0.03f, Min(0.03f,
                                        ts * m_vecMoveSpeed.x));
                    m_vecMoveSpeed.x = clamped / ts;
                } else {
                    m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
                }
                m_vecMoveSpeed.y = signY * hitSpeed;
            }
        }
        if (bounced) {
            CTimer::ms_fTimeStep = Max(ts - usedTime, 1e-5f);
            if (hitSpeed > 0.0f) {
                float radius = GetColModel()
                                   .m_sphereBound.m_fRadius;
                CVector now = GetPos(this);
                CColPoint colPoint;
                colPoint.m_vecPosition =
                    CVector(now.x - signX * radius,
                            now.y - signY * radius, now.z);
                colPoint.m_vecNormal = CVector(signX, signY, 0.0f);
                ApplyFriction(hitSpeed * 10.0f, colPoint);
                if (GetType() == 4) {
                    AudioEngine.ReportMissionAudioEvent(
                        0x3F8, reinterpret_cast<CObject*>(this));
                    uint8& state = At<uint8>(this, 0x1AC);
                    state = (state == 0xFF) ? 0x36 : 0x32;
                }
            }
        }
        ApplyMoveSpeed();
        ApplyTurnSpeed();
        CTimer::ms_fTimeStep = Max(ts, 1e-5f);
        return;
    }
    if (m_nPhysicalFlags.bDoorPhysics && GetType() == 4 &&
        At<float>(this, 0x1BC) > -1000.0f) {
        float limit = At<float>(this, 0x1BC);
        auto heading = [this]() {
            return m_pMat ? std::atan2(-m_pMat->xy, m_pMat->yy)
                          : m_transform.m_heading;
        };
        float head = heading();
        // Wrap limit relative to heading within +-pi.
        while (limit - head > 3.1415927f)
            limit -= 6.2831855f;
        while (limit - head < -3.1415927f)
            limit += 6.2831855f;
        float tHit = -1000.0f;
        if (m_vecTurnSpeed.z > 0.0f &&
            head + ts * m_vecTurnSpeed.z > limit + 1.8849558f)
            tHit = (limit + 1.8849558f - head) / m_vecTurnSpeed.z;
        else if (m_vecTurnSpeed.z < 0.0f &&
                 head + ts * m_vecTurnSpeed.z <
                     limit - 1.8849558f)
            tHit = (limit - 1.8849558f - head) / m_vecTurnSpeed.z;
        if (tHit >= -ts) {
            CTimer::ms_fTimeStep = Max(tHit, 1e-5f);
            ApplyTurnSpeed();
            m_vecTurnSpeed.z *= -0.2f;
            CTimer::ms_fTimeStep = Max(ts - tHit, 1e-5f);
            m_nPhysicalFlags.bDoorHitEndStop = 1;
        }
        ApplyMoveSpeed();
        ApplyTurnSpeed();
        CTimer::ms_fTimeStep = Max(ts, 1e-5f);
        if (At<uint8>(this, 0x1A5) & 0x40) {
            float head2 = heading();
            float limit2 = At<float>(this, 0x1BC);
            while (limit2 - head2 > 3.1415927f)
                limit2 -= 6.2831855f;
            while (limit2 - head2 < -3.1415927f)
                limit2 += 6.2831855f;
            float diff1 = head - limit;
            if (std::fabs(diff1) < 0.001f)
                diff1 = 0.0f;
            float diff2 = head2 - limit2;
            if (std::fabs(diff2) < 0.001f)
                diff2 = 0.0f;
            if (diff1 * diff2 < 0.0f)
                m_vecTurnSpeed.z = 0.0f;
        }
        return;
    }
    ApplyMoveSpeed();
    ApplyTurnSpeed();
    CTimer::ms_fTimeStep = Max(ts, 1e-5f);
}

// 0x4E1A50
bool CPhysical::ApplyFriction(float adhesiveLimit,
                              CColPoint& colPoint) {
    if (m_nPhysicalFlags.bInfiniteMass)
        return false;
    CVector normal = colPoint.m_vecNormal;
    if (m_nPhysicalFlags.bPedPhysics) {
        CVector tang = m_vecMoveSpeed -
                       normal * Dot(m_vecMoveSpeed, normal);
        float mag = Mag(tang);
        if (mag <= 0.0f)
            return false;
        CVector dir = tang / mag;
        float impulse = Min(mag, CTimer::ms_fTimeStep / m_fMass *
                                     adhesiveLimit);
        m_vecMoveFriction.x -= dir.x * impulse;
        m_vecMoveFriction.y -= dir.y * impulse;
        m_vecMoveFriction.z += 0.0f;
        return true;
    }
    CVector rel = colPoint.m_vecPosition - GetPos(this);
    CVector speed = GetSpeed(rel);
    CVector tang = speed - normal * Dot(speed, normal);
    float mag = Mag(tang);
    if (mag <= 0.0f)
        return false;
    CVector dir = tang / mag;
    CVector r = rel - Multiply3x3(*m_pMat, m_vecCOM);
    CVector cross = CrossProduct(r, dir);
    float impulse = Min(mag / (1.0f / m_fMass +
                               MagSqr(cross) / m_fTurnMass),
                        adhesiveLimit);
    ApplyFrictionForce(-dir * impulse, rel);
    if (mag > 0.1f &&
        g_surfaceInfos.GetFrictionEffect(
            colPoint.m_dataB.m_nSurfaceType) != 0 &&
        (g_surfaceInfos.GetFrictionEffect(
             colPoint.m_dataA.m_nSurfaceType) == 1 ||
         GetType() == 2) &&
        !(GetType() == 2 && At<int32>(this, 0x738) == 10 &&
          At<void*>(this, 0x5A0) &&
          std::fabs(Dot(normal, CVector(m_pMat->xx, m_pMat->yx,
                                        m_pMat->zx))) < 0.8667f)) {
        CVector sparkDir = CrossProduct(normal, m_vecMoveSpeed);
        sparkDir.Normalise();
        CVector sparkVel = dir * (0.25f * mag);
        CVector sparkDir2 = dir + normal * 0.1f;
        for (int32 i = 0; i < 8; ++i) {
            float offset = static_cast<float>(std::rand()) *
                               4.6566129e-10f * 0.4f -
                           0.2f;
            CVector sparkPos =
                colPoint.m_vecPosition + sparkDir * offset;
            g_fx.AddSparks(sparkPos, sparkDir2, mag * 12.5f, 1,
                           sparkVel, 0, 0.1f, 1.0f);
        }
    }
    return true;
}

// 0x4E1E10
void CPhysical::UnsetIsInSafePosition() {
    m_vecMoveSpeed = -m_vecMoveSpeed;
    m_vecTurnSpeed = -m_vecTurnSpeed;
    ApplySpeed();
    m_vecMoveSpeed = -m_vecMoveSpeed;
    m_vecTurnSpeed = -m_vecTurnSpeed;
    m_nFlags.bIsInSafePosition = 0;
}

// 0x4E1E74
void CPhysical::ApplyGravity() {
    if ((FlagsWord(this) & 0x22) != 2)
        return;
    if (m_nPhysicalFlags.bHangingPhysics) {
        ApplyForce(CVector(0.0f, 0.0f,
                           CTimer::ms_fTimeStep * -0.008f *
                               m_fMass),
                   Multiply3x3(*m_pMat, m_vecCOM), true);
    } else if (m_nFlags.bUsesCollision) {
        m_vecMoveSpeed.z += CTimer::ms_fTimeStep * -0.008f;
    }
}

// 0x4E1F34
void CPhysical::ApplyFriction() {
    if (m_nPhysicalFlags.bPoolBallPhysics) {
        float radius = GetColModel().m_sphereBound.m_fRadius;
        CColPoint colPoint;
        colPoint.m_vecPosition =
            GetPos(this) - CVector(0.0f, 0.0f, radius);
        colPoint.m_vecNormal = CVector(0.0f, 0.0f, 1.0f);
        ApplyFriction(CTimer::ms_fTimeStep * 0.001f, colPoint);
        m_vecTurnSpeed.z *=
            std::pow(0.98f, CTimer::ms_fTimeStep);
    }
    m_vecMoveSpeed += m_vecMoveFriction;
    m_vecTurnSpeed += m_vecTurnFriction;
    m_vecMoveFriction = CVector();
    m_vecTurnFriction = CVector();
    if (GetType() == 2 && At<int32>(this, 0x734) == 9 &&
        GetStatus() == 4 && !m_nPhysicalFlags.bCarriedByRope &&
        std::fabs(m_pMat->zz) < 0.707f &&
        MagSqr(m_vecMoveSpeed) < 0.0025f &&
        MagSqr(m_vecTurnSpeed) < 0.0001f) {
        m_vecMoveSpeed *= std::pow(0.5f, CTimer::ms_fTimeStep);
    }
}

// 0x4E2104. Quirk: turn speed always scales by 0.99 in the
// second branch.
void CPhysical::ApplyAirResistance() {
    float ts = CTimer::ms_fTimeStep;
    if (m_fAirResistance > 0.1f && GetType() != 2) {
        float f = std::pow(m_fAirResistance, ts);
        m_vecMoveSpeed *= f;
        m_vecTurnSpeed *= f;
        return;
    }
    float s = m_fAirResistance * Mag(m_vecMoveSpeed);
    if (CCullZones::DoExtraAirResistanceForPlayer() &&
        GetType() == 2 &&
        (At<int32>(this, 0x738) == 9 ||
         At<int32>(this, 0x738) == 0))
        s *= CVehicle::m_fAirResistanceMult;
    m_vecMoveSpeed *= std::pow(1.0f - s, ts);
    m_vecTurnSpeed *= 0.99f;
}

namespace {
void ResetCollisionState(CPhysical* p) {
    p->m_nNoOfCollisionRecords = 0;
    p->m_nDamagedPieceType = 0;
    p->m_fDamageImpulseMagnitude = 0.0f;
    if (p->m_pDamageEntity) {
        p->CleanUpOldReference(&p->m_pDamageEntity);
        p->m_pDamageEntity = nullptr;
    }
}
} // namespace

// 0x4E2494
void CPhysical::ProcessControl() {
    if (GetType() != 3)
        m_nPhysicalFlags.bIsInWater = 0;
    EntityFlagsWord(this) &= ~0x1068u; // contacted/safe/postponed/wall
    if (GetStatus() == 2)
        return;
    m_nPhysicalFlags.bCollidedThisFrame = 0;
    m_nPhysicalFlags.bDoorHitEndStop = 0;
    ResetCollisionState(this);
    ApplyFriction();
    if (m_pAttachToEntity &&
        !m_nPhysicalFlags.bHangingPhysics)
        return;
    ApplyGravity();
    ApplyAirResistance();
}

// 0x4E25E0
void CPhysical::SkipPhysics() {
    if ((GetType() & 6) != 2)
        m_nPhysicalFlags.bIsInWater = 0;
    EntityFlagsWord(this) &= ~0x1068u;
    if (GetStatus() == 2)
        return;
    m_nPhysicalFlags.bCollidedThisFrame = 0;
    ResetCollisionState(this);
    m_vecMoveFriction = CVector();
    m_vecTurnFriction = CVector();
}

// 0x4E5438
void CPhysical::AddCollisionRecord(CEntity* entity) {
    m_nPhysicalFlags.bCollidedThisFrame = 1;
    m_LastCollisionTime = CTimer::m_snTimeInMilliseconds;
    if (GetType() == 2 && entity->GetType() == 2) {
        if (At<int16>(this, 0x59C) == -1)
            At<int16>(this, 0x59C) = 15000;
        if (At<int16>(entity, 0x59C) == -1)
            At<int16>(entity, 0x59C) = 15000;
    }
    if (!m_nPhysicalFlags.bUsesCollisionRecords)
        return;
    for (int32 i = 0; i < m_nNoOfCollisionRecords; ++i)
        if (m_aCollisionRecordPtrs[i] == entity)
            return;
    if (m_nNoOfCollisionRecords <= 5) {
        m_aCollisionRecordPtrs[m_nNoOfCollisionRecords] = entity;
        ++m_nNoOfCollisionRecords;
    }
}

// 0x4E54FC
bool CPhysical::GetHasCollidedWith(CEntity* entity) {
    if (!m_nPhysicalFlags.bUsesCollisionRecords)
        return false;
    for (int32 i = 0; i < m_nNoOfCollisionRecords; ++i)
        if (m_aCollisionRecordPtrs[i] == entity)
            return true;
    return false;
}

// 0x4E554C
bool CPhysical::GetHasCollidedWithAnyObject() {
    if (!m_nPhysicalFlags.bUsesCollisionRecords)
        return false;
    for (int32 i = 0; i < m_nNoOfCollisionRecords; ++i) {
        CEntity* entity = m_aCollisionRecordPtrs[i];
        if (entity && entity->GetType() == 4)
            return true;
    }
    return false;
}

// 0x4E9C78
void CPhysical::RemoveRefsToEntity(CEntity* entity) {
    for (int32 i = 0; i < m_nNoOfCollisionRecords; ++i) {
        if (m_aCollisionRecordPtrs[i] == entity) {
            for (int32 j = i; j + 1 < m_nNoOfCollisionRecords; ++j)
                m_aCollisionRecordPtrs[j] =
                    m_aCollisionRecordPtrs[j + 1];
            --m_nNoOfCollisionRecords;
            --i;
        }
    }
}

// 0x4E8DF4. Always returns true.
bool CPhysical::ApplySpringCollision(float strength,
                                     CVector& direction,
                                     CVector& point, float ratio,
                                     float bias, float& impulse) {
    float t = 1.0f - ratio;
    if (t <= 0.0f)
        return true;
    float force = Min(CTimer::ms_fTimeStep, 3.0f) * t *
                  (2.0f * m_fMass * 0.008f) * strength;
    impulse = force * bias;
    ApplyForce(-direction * impulse, point, true);
    return true;
}

// 0x4E8E7C. Mutates speed when it points along direction.
bool CPhysical::ApplySpringCollisionAlt(float strength,
                                        CVector& direction,
                                        CVector& point, float ratio,
                                        float bias, CVector& speed,
                                        float& impulse) {
    float t = 1.0f - ratio;
    if (t <= 0.0f)
        return true;
    if (Dot(direction, speed) > 0.0f)
        speed = -speed;
    impulse = Min(CTimer::ms_fTimeStep, 3.0f) * t *
              (2.0f * m_fMass * 0.008f) * strength * bias;
    if (m_nPhysicalFlags.bExtraHeavy)
        impulse *= 0.75f;
    ApplyForce(speed * impulse, point, true);
    return true;
}

// 0x4E8F4C
bool CPhysical::ApplySpringDampening(float dampening, float cap,
                                     CVector& direction,
                                     CVector& point,
                                     CVector& speed) {
    float dotDS = Dot(direction, speed);
    float vn = Dot(direction, GetSpeed(point));
    float damp = Min(CTimer::ms_fTimeStep, 3.0f) * dampening;
    if (!m_nPhysicalFlags.bExtraHeavy)
        damp *= 2.0f;
    damp = Max(-DAMPING_LIMIT_IN_FRAME,
               Min(DAMPING_LIMIT_IN_FRAME, damp));
    float x = dotDS * damp;
    float y = vn - x;
    float f;
    if (x < 0.0f)
        f = (y > 0.0f) ? (vn < 0.0f ? -vn : 0.0f) : -x;
    else
        f = (x > 0.0f && y < 0.0f) ? (vn > 0.0f ? -vn : 0.0f) : -x;
    CVector r = point - Multiply3x3(*m_pMat, m_vecCOM);
    CVector cross = CrossProduct(r, direction);
    float impulse = f / (1.0f / m_fMass +
                         MagSqr(cross) / m_fTurnMass);
    impulse = Min(impulse,
                  std::fabs(cap) * DAMPING_LIMIT_OF_SPRING_FORCE);
    ApplyForce(direction * impulse, point, true);
    return true;
}

// 0x4E9120. Second argument unused in the original.
bool CPhysical::ApplySpringDampeningOld(float dampening,
                                        float /*unused*/,
                                        CVector& direction,
                                        CVector& point,
                                        CVector& speed) {
    float vn = Dot(direction, GetSpeed(point));
    float avg = (Dot(direction, speed) + vn) * 0.5f;
    float ratio = Min(m_fTurnMass /
                          (m_fMass * 2.0f * (1.0f + MagSqr(point))),
                      1.0f);
    float force = Min(CTimer::ms_fTimeStep, 3.0f) * -0.53f *
                  m_fMass * avg * dampening;
    if (!m_nPhysicalFlags.bExtraHeavy)
        force *= 2.0f;
    float check = std::fabs(force / (vn * m_fMass));
    if (check > ratio)
        force *= ratio / check;
    ApplyForce(direction * force, point, true);
    return true;
}

// 0x4E9E10. Quirk: default col position is dir*radius - pos
// (sign TERAMATI from fmsub).
float CPhysical::ApplyScriptCollision(CVector direction,
                                      float elasticity,
                                      float friction,
                                      CVector* position) {
    CColPoint colPoint;
    colPoint.m_vecNormal = direction;
    if (position) {
        colPoint.m_vecPosition = *position;
    } else {
        float radius = GetColModel().m_sphereBound.m_fRadius;
        colPoint.m_vecPosition = direction * radius - GetPos(this);
    }
    float savedElasticity = m_fElasticity;
    m_fElasticity = elasticity;
    float impulse = 0.0f;
    bool hit = ApplyCollision(this, colPoint, impulse);
    if (friction > 0.0f && hit)
        ApplyFriction(friction, colPoint);
    m_fElasticity = savedElasticity;
    return impulse;
}

// 0x4EB144
float CPhysical::GetLightingFromCol(bool inside) const {
    float base = m_lightingFromCollision +
                 (CTimeCycle::GetAmbientRed_BeforeBrightness() +
                  CTimeCycle::GetAmbientGreen_BeforeBrightness() +
                  CTimeCycle::GetAmbientBlue_BeforeBrightness()) *
                     0.33333f;
    if (inside)
        return base;
    const float* colours =
        reinterpret_cast<const float*>(CTimeCycle::m_CurrentColours);
    float a = (colours[0x78 / 4] + colours[0x7C / 4] +
               colours[0x80 / 4]) /
              765.0f;
    float b = (colours[0x88 / 4] + colours[0x8C / 4] +
               colours[0x90 / 4]) /
              765.0f;
    float frac = TEST_ADD_AMBIENT_LIGHT_FRAC;
    return base * ((1.0f - frac) + frac * a) + frac * b;
}

// 0x4EB1EC
float CPhysical::GetLightingTotal() const {
    bool inside = m_areaCode != 0;
    if (!inside && GetType() == 3) {
        void* ptr = At<void*>(this, 0x540);
        if (ptr && (CGame::currArea != 0 ||
                    At<uint8>(ptr, 0xA2) != 0))
            inside = true;
    }
    return GetLightingFromCol(inside) + m_lightingFromPointLights;
}

// 0x4EB2E0. Weapon groups TERAMATI from the jump table;
// names BELUM TERBUKTI.
uint8 CPhysical::CanPhysicalBeDamaged(eWeaponType weapon,
                                      uint8* out) {
    if (out)
        *out = 0;
    int32 w = static_cast<int32>(weapon);
    // cmp w1, #0x36 / b.hi (TERAMATI 0x4EB2E8): the range
    // check is unsigned, so negative weapon ids also return
    // 1 instead of falling into the melee group.
    if (static_cast<uint32>(w) > 54)
        return 1;
    auto blocked = [this](uint32 flag) {
        return (FlagsWord(this) & flag) != 0;
    };
    if (w <= 15) // melee
        return blocked(1u << 21) ? 0 : 1;
    switch (w) {
    case 16: case 19: case 20: case 21: case 35: case 36:
    case 39: case 40: case 51: // explosions
        if (blocked(1u << 23))
            return 0;
        if (out)
            *out = 1;
        return 1;
    case 18:
        if (blocked((1u << 19) | (1u << 23)))
            return 0;
        if (out)
            *out = 1;
        return 1;
    case 37: // flames
        return blocked(1u << 19) ? 0 : 1;
    case 49: case 50: case 54: // collisions
        return blocked(1u << 20) ? 0 : 1;
    case 17: case 41: case 42: case 43: case 44: case 45:
    case 46: case 47: case 48: case 53:
        return 1;
    default: // 22..34, 38, 52: bullets
        if (blocked(1u << 18))
            return 0;
        if (out)
            *out = 1;
        return 1;
    }
}

// 0x4E5598
bool CPhysical::ApplyCollision(CEntity* entity, CColPoint& colPoint,
                               float& impulse) {
    CVector normal = colPoint.m_vecNormal;
    if (m_nPhysicalFlags.bPedPhysics) {
        float vn = Dot(m_vecMoveSpeed, normal);
        if (vn >= 0.0f)
            return false;
        impulse = -vn * m_fMass;
        if (!m_nPhysicalFlags.bDoorPhysics &&
            !m_nPhysicalFlags.bHangingPhysics) {
            // batch48 disasm 0x4E57AC: dv=normal*impulse,
            // speed=fmadd(dv,1/mass,speed) per komponen
            // (rev lama normal*(impulse/mass) eksak 0,
            // orig residual 0x32C00000 pada A/B).
            CVector dv = normal * impulse;
            if (m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            const float invMass = 1.0f / m_fMass;
            m_vecMoveSpeed.x =
                std::fma(dv.x, invMass, m_vecMoveSpeed.x);
            m_vecMoveSpeed.y =
                std::fma(dv.y, invMass, m_vecMoveSpeed.y);
            m_vecMoveSpeed.z =
                std::fma(dv.z, invMass, m_vecMoveSpeed.z);
        }
        ReportCollisionAudio(this, entity,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulse / m_fMass);
        return true;
    }
    CVector rel = colPoint.m_vecPosition - GetPos(this);
    CVector vel = GetSpeed(rel);
    float vn = Dot(vel, normal);
    if (vn >= 0.0f)
        return false;
    CVector com = ComWorld(this);
    float effMass = EffectiveMass(this, 1.0f, rel, com, normal,
                                  false);
    impulse = -vn * (1.0f + m_fElasticity) * effMass;
    if (!m_nPhysicalFlags.bInfiniteMass) {
        CVector force = normal * impulse;
        if (GetType() != 2 && normal.z < 0.7f)
            force.z *= 0.3f;
        ApplyForce(force, rel,
                   !CWorld::bNoMoreCollisionTorque ||
                       GetType() != 2);
    }
    ReportCollisionAudio(this, entity,
                         colPoint.m_dataA.m_nSurfaceType,
                         colPoint.m_dataB.m_nSurfaceType, colPoint,
                         impulse / effMass);
    return true;
}

// 0x4E7108
bool CPhysical::ApplyCollisionAlt(CEntity* entity,
                                  CColPoint& colPoint,
                                  float& impulse,
                                  CVector& moveAccum,
                                  CVector& turnAccum) {
    if (m_pAttachToEntity &&
        m_pAttachToEntity->GetType() >= 2 &&
        m_pAttachToEntity->GetType() <= 4 &&
        m_pAttachToEntity->GetType() != 3) {
        float dummy = 0.0f;
        ApplySoftCollision(entity, colPoint, dummy);
    }
    CVector normal = colPoint.m_vecNormal;
    if (m_nPhysicalFlags.bPedPhysics) {
        float vn = Dot(m_vecMoveSpeed, normal);
        if (vn >= 0.0f)
            return false;
        impulse = -vn * m_fMass;
        if (!m_nPhysicalFlags.bDoorPhysics &&
            !m_nPhysicalFlags.bHangingPhysics) {
            CVector dv = normal * (impulse / m_fMass);
            if (m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            m_vecMoveSpeed += dv;
        }
        // Audio volume register is uninitialised in the
        // original here (BELUM TERBUKTI); 1.0 recorded deviation.
        ReportCollisionAudio(this, entity,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulse / m_fMass);
        return true;
    }
    CVector rel = colPoint.m_vecPosition - GetPos(this);
    CVector vel = GetSpeed(rel);
    if (m_nPhysicalFlags.bUsingSpecialColModel &&
        GetType() == 2 &&
        colPoint.m_dataA.m_nSurfaceType == 0x41)
        vel += CallSlot50(this, &rel);
    float vn = Dot(vel, normal);
    if (vn >= 0.0f)
        return false;
    CVector com = ComWorld(this);
    float effMass = EffectiveMass(this, 1.0f, rel, com, normal,
                                  false);
    float grav = CTimer::ms_fTimeStep * 0.008f;
    float audioFactor = 1.0f;
    bool lowSpeed = false;
    if (GetType() == 4 && !m_nFlags.bHasContacted &&
        std::fabs(vel.x) < 1.3f * grav &&
        std::fabs(vel.y) < 1.3f * grav &&
        std::fabs(vel.z) < 2.6f * grav) {
        impulse = -0.98f * vn * effMass;
        audioFactor = 0.0f;
        lowSpeed = true;
    } else if (GetType() == 2 && !m_nPhysicalFlags.bIsInWater) {
        float limit;
        int32 subtype = At<int32>(this, 0x734);
        if (subtype == 5)
            limit = 1.5f * grav;
        else if (subtype == 9 && GetStatus() == 2)
            limit = 1.7f * grav;
        else if (m_pMat->zz < -0.3f)
            limit = 1.4f * grav;
        else
            limit = -1.0f;
        if (limit > 0.0f && std::fabs(vel.x) < limit &&
            std::fabs(vel.y) < limit &&
            std::fabs(vel.z) < 2.0f * limit) {
            impulse = -0.95f * vn * effMass;
            audioFactor = 0.0f;
            lowSpeed = true;
        }
    }
    if (!lowSpeed) {
        float elasticity = m_fElasticity;
        if (GetType() == 2 && At<int32>(this, 0x734) == 5 &&
            colPoint.m_dataB.m_nSurfaceType != 0x2B &&
            normal.z >= 0.5f)
            elasticity *= 2.0f;
        impulse = -(elasticity * vn + vn) * effMass;
    }
    CVector force = normal * impulse;
    if (FlagsWord(this) & 0xE0) {
        ApplyForce(force, rel, true);
    } else {
        // batch59 TERAMATI A/B batch58: moveAccum/turnAccum
        // 1ulp di bawah hasil division (-20/100 orig
        // 0xBE4CCCCC = -20*(1/100f), rev division
        // 0xBE4CCCCD; turn -60/200 & 40/200 pola sama).
        // Orig reciprocal-multiply, bukan division.
        CVector dv = force * (1.0f / m_fMass);
        if (GetType() == 2) {
            bool damp = m_nFlags.bHasHitWall &&
                        MagSqr(m_vecMoveSpeed) <= 0.1f &&
                        entity->GetType() != 1 &&
                        !(entity->GetType() >= 2 &&
                          entity->GetType() <= 4 &&
                          static_cast<CPhysical*>(entity)
                              ->m_nPhysicalFlags.bInfiniteMass);
            if (!damp)
                dv *= 1.2f;
            force *= 0.8f;
        }
        moveAccum += dv;
        turnAccum += CrossProduct(
                         rel - Multiply3x3(*m_pMat, m_vecCOM),
                         force) *
                     (1.0f / m_fTurnMass);
    }
    AudioEngine.ReportCollision(
        this, entity, colPoint.m_dataA.m_nSurfaceType,
        colPoint.m_dataB.m_nSurfaceType, colPoint.m_vecPosition,
        &colPoint.m_vecNormal, impulse / effMass, audioFactor, 0,
        0);
    return true;
}

// 0x4E76FC
bool CPhysical::ApplySoftCollision(CEntity* entity,
                                   CColPoint& colPoint,
                                   float& impulse) {
    // batch52 TERAMATI disasm 0x4E7740: bPedPhysics
    // memanggil ApplyCollision lalu JATUH LANJUT ke
    // badan soft di 0x4E7744 (tanpa return); hasil
    // akhir ditentukan badan soft. Rev lama return.
    if (m_nPhysicalFlags.bPedPhysics)
        ApplyCollision(entity, colPoint, impulse);
    CVector normal = colPoint.m_vecNormal;
    CVector rel = colPoint.m_vecPosition - GetPos(this);
    CVector vel = GetSpeed(rel);
    float speedMult = SOFTCOL_SPEED_MULT;
    // batch52 TERAMATI disasm 0x4E77B0/0x4E78BC:
    // subtype dibaca dari +0x738 (m_vehicleType),
    // bukan +0x734 (m_baseVehicleType).
    if (GetType() == 2 && At<int32>(this, 0x738) == 1) {
        CVector at(m_pMat->xz, m_pMat->yz, m_pMat->zz);
        float d = Dot(normal, at);
        if (d < -0.9f)
            return false;
        if (d < 0.0f) {
            normal -= at * d;
            normal.Normalise();
        } else if (d > 0.5f) {
            speedMult = SOFTCOL_SPEED_MULT2;
        }
    }
    float vn = Dot(vel, normal);
    CVector com = ComWorld(this);
    float effMass = EffectiveMass(this, 1.0f, rel, com, normal,
                                  false);
    if (GetType() == 2 && At<int32>(this, 0x738) == 0 &&
        colPoint.m_dataA.m_nPieceType >= 13 &&
        colPoint.m_dataA.m_nPieceType <= 16) {
        impulse = CTimer::ms_fTimeStep * effMass *
                  colPoint.m_fDepth * SOFTCOL_DEPTH_MULT * 0.008f;
        if (vn < 0.0f) {
            // batch49 TERAMATI disasm 0x4E7924 fmsub:
            // impulse = depth - eff*vn*mult (positif),
            // rev lama terbalik tanda.
            impulse = impulse -
                      effMass * vn * SOFTCOL_CARLINE_SPEED_MULT;
            CVector right(m_pMat->xx, m_pMat->yx, m_pMat->zx);
            normal -= right * (Dot(normal, right) * 0.9f);
        }
        if (impulse == 0.0f)
            return false;
        ApplyForce(normal * impulse, rel, true);
        impulse = std::fabs(impulse);
        return true;
    }
    impulse = CTimer::ms_fTimeStep * 0.008f * effMass *
              SOFTCOL_DEPTH_MULT *
              Min(colPoint.m_fDepth, SOFTCOL_DEPTH_MIN);
    if (vn >= 0.0f) {
        impulse = 0.0f;
        return false;
    }
    // batch49 TERAMATI disasm 0x4E79D0 fmsub:
    // impulse = depth - eff*speedMult*vn.
    impulse = impulse - effMass * speedMult * vn;
    if (impulse == 0.0f)
        return false;
    ApplyForce(normal * impulse, rel, true);
    impulse = std::fabs(impulse);
    return true;
}

namespace {
// bIsInSafePosition unwind used before applying force to the
// other body: negate speeds, integrate, negate back, clear.
void SafePositionTrick(CPhysical* p) {
    if (!p->m_nFlags.bIsInSafePosition)
        return;
    p->m_vecMoveSpeed = -p->m_vecMoveSpeed;
    p->m_vecTurnSpeed = -p->m_vecTurnSpeed;
    p->ApplySpeed();
    p->m_vecMoveSpeed = -p->m_vecMoveSpeed;
    p->m_vecTurnSpeed = -p->m_vecTurnSpeed;
    p->m_nFlags.bIsInSafePosition = 0;
}

void AddToMovingListRaw(CPhysical* p) {
    CPtrNodeDoubleLink* node = new CPtrNodeDoubleLink;
    node->item = p;
    node->m_pPrevious = nullptr;
    node->next = CWorld::ms_listMovingEntityPtrs;
    if (CWorld::ms_listMovingEntityPtrs)
        CWorld::ms_listMovingEntityPtrs->m_pPrevious = node;
    CWorld::ms_listMovingEntityPtrs = node;
    p->m_pMovingListNode = node;
}

// Impulse pair from target normal velocity, shared formula:
// impulseA = effA*((vnA-t)*e - t - vnA), hasHitWall replaces
// the bracket with (t - vnA); impulseB mirrored.
void ImpulsePair(float effA, float effB, float vnA, float vnB,
                 float target, float elasticity, bool hitWallA,
                 bool hitWallB, float& impulseA, float& impulseB) {
    float deltaA = hitWallA
                       ? target - vnA
                       : (vnA - target) * elasticity - target - vnA;
    float deltaB = hitWallB
                       ? target - vnB
                       : (vnB - target) * elasticity - target - vnB;
    impulseA = effA * deltaA;
    impulseB = -effB * deltaB;
}
} // namespace

// 0x4E583C
bool CPhysical::ApplyCollision(CPhysical* other, CColPoint& colPoint,
                               float& impulseA, float& impulseB) {
    float multA, multB;
    bool linkA = false; // other ped linked to this (+0x6D8)
    bool linkB = false; // this ped linked to other
    if (other->m_nPhysicalFlags.bPedPhysics &&
        !m_nPhysicalFlags.bDoorPhysics) {
        multA = 10.0f;
        linkA = other->GetType() == 3 &&
                At<void*>(other, 0x6D8) == this;
    } else {
        multA = m_nPhysicalFlags.bExtraHeavy ? 2.0f : 1.0f;
    }
    if (m_nPhysicalFlags.bPedPhysics) {
        if (GetType() == 3 &&
            static_cast<CPed*>(this)->IsPlayer() &&
            other->GetType() == 2 &&
            (other->GetStatus() == 2 || m_nFlags.bHasHitWall)) {
            multB = 1.0f / (1.0f + Max(other->m_fMass - 2000.0f,
                                        0.0f) *
                                        0.0002f);
        } else {
            multB = other->m_nPhysicalFlags.bDoorPhysics ? 1.0f
                                                         : 10.0f;
        }
        if (GetType() == 3 && At<void*>(this, 0x6D8) == other) {
            linkB = true;
            multB = 10.0f;
        }
    } else if (GetType() == 2 && At<void*>(this, 0x640)) {
        multB = (At<float>(At<void*>(this, 0x640), 0xB0) +
                 m_fMass) /
                m_fMass;
    } else {
        multB = other->m_nPhysicalFlags.bExtraHeavy ? 2.0f : 1.0f;
    }
    bool immovable = false;
    if ((FlagsWord(other) & 0xC) == 4) {
        linkB = false;
        immovable = true;
    } else if (!other->m_nPhysicalFlags.bHangingPhysics &&
               other->m_pAttachToEntity) {
        linkB = false;
        immovable = true;
    }
    CVector comA = ComWorld(this);
    CVector comB = ComWorld(other);
    if ((GetType() == 2 && other->GetType() == 4 &&
         (At<uint8>(other, 0x1A5) & 1)) ||
        (other->GetType() == 2 && GetType() == 4 &&
         (At<uint8>(this, 0x1A5) & 1)))
        colPoint.m_vecNormal.z = 0.0f;
    CVector normal = colPoint.m_vecNormal;

    if (!immovable &&
        (EntityFlagsWord(other) & 0x40004)) {
        // Static-other pre-pass; falls through to the two-body
        // path when the other body stops being static.
        if (m_nPhysicalFlags.bPedPhysics) {
            float vn = Dot(m_vecMoveSpeed, normal);
            if (vn < 0.0f) {
                if (other->GetType() == 4) {
                    impulseA = impulseB = -vn * m_fMass;
                    if (!other->m_nPhysicalFlags.bInfiniteMass) {
                        float limit = At<float>(
                            At<void*>(other, 0x1C4), 0x14);
                        if (limit < 9999.0f && impulseA > limit) {
                            if (IsGlassModel(other)) {
                                CGlass::WindowRespondsToCollision(
                                    other, impulseA, m_vecMoveSpeed,
                                    colPoint.m_vecPosition, false);
                                return false;
                            }
                            if (IsGlassModel(other))
                                CGlass::
                                    WindowRespondsToSoftCollision(
                                        other, impulseA);
                            return ApplyCollision(
                                static_cast<CEntity*>(other),
                                colPoint, impulseA);
                        }
                    }
                    return ApplyCollision(
                        static_cast<CEntity*>(other), colPoint,
                        impulseA);
                }
                if (!other->m_nPhysicalFlags.bInfiniteMass) {
                    other->SetIsStatic(false);
                    PlayerBreakStat();
                    return false;
                }
            }
        } else {
            CVector relA = colPoint.m_vecPosition - GetPos(this);
            CVector velA = GetSpeed(relA);
            if (m_nPhysicalFlags.bUsingSpecialColModel &&
                GetType() == 2 &&
                colPoint.m_dataA.m_nSurfaceType == 0x41)
                velA += CallSlot50(this, &relA);
            float vn = Dot(velA, normal);
            if (vn < 0.0f) {
                if (other->GetType() != 4) {
                    if (!other->m_nPhysicalFlags.bInfiniteMass) {
                        other->SetIsStatic(false);
                        PlayerBreakStat();
                        return false;
                    }
                } else {
                    float effA = EffectiveMass(this, 1.0f, relA,
                                               comA, normal,
                                               false);
                    float vnAdj = vn;
                    if (!m_nFlags.bHasHitWall)
                        vnAdj = vn * (1.0f + m_fElasticity);
                    impulseA = impulseB = -effA * vnAdj;
                    float factor =
                        (GetType() == 2 &&
                         At<int32>(this, 0x734) == 9)
                            ? 3.0f
                            : 1.0f;
                    if (At<uint8>(other, 0x1A8) &&
                        factor * impulseA > 20.0f) {
                        static_cast<CObject*>(other)->ObjectDamage(
                            impulseA, &colPoint.m_vecPosition,
                            &colPoint.m_vecNormal, this,
                            static_cast<eWeaponType>(55));
                        if (other->m_nFlags.bUsesCollision)
                            goto glassCheck;
                        if (!m_nPhysicalFlags.bInfiniteMass) {
                            float denom = 2.0f * At<float>(
                                At<void*>(other, 0x1C4), 0x18);
                            ApplyForce(normal * impulseA / denom,
                                       relA, true);
                        }
                        ReportCollisionAudio(
                            this, other,
                            colPoint.m_dataA.m_nSurfaceType,
                            colPoint.m_dataB.m_nSurfaceType,
                            colPoint,
                            impulseA / effA * 2.0f *
                                At<float>(At<void*>(other, 0x1C4),
                                          0x18));
                        return false;
                    }
                glassCheck:
                    if (!other->m_nPhysicalFlags.bInfiniteMass) {
                        float limit = At<float>(
                            At<void*>(other, 0x1C4), 0x14);
                        if (limit < 9999.0f &&
                            (impulseA > limit ||
                             ((~EntityFlagsWord(this)) & 0x1010) ==
                                 0)) {
                            if (IsGlassModel(other)) {
                                CGlass::WindowRespondsToCollision(
                                    other, impulseA, m_vecMoveSpeed,
                                    colPoint.m_vecPosition, false);
                                StaticObjectBreakEffects(other);
                                if (!m_nPhysicalFlags
                                         .bInfiniteMass &&
                                    At<float>(At<void*>(other,
                                                         0x1C4),
                                              0x14) > 200.0f)
                                    ApplyForce(normal * 0.2f *
                                                   impulseA,
                                               relA, true);
                                goto checkStatic;
                            }
                            other->SetIsStatic(false);
                            StaticObjectBreakEffects(other);
                            if (!m_nPhysicalFlags.bInfiniteMass &&
                                At<float>(At<void*>(other, 0x1C4),
                                          0x14) > 200.0f)
                                ApplyForce(normal * 0.2f * impulseA,
                                           relA, true);
                            goto checkStatic;
                        }
                    }
                    if (other->GetType() == 4 && IsGlassModel(other))
                        CGlass::WindowRespondsToSoftCollision(
                            other, impulseA);
                    return ApplyCollision(
                        static_cast<CEntity*>(other), colPoint,
                        impulseA);
                }
            }
        }
    checkStatic:
        if (EntityFlagsWord(other) & 0x40004)
            return false;
        if (!other->m_nPhysicalFlags.bInfiniteMass &&
            !other->m_pMovingListNode &&
            !other->m_nFlags.bIsStaticWaitingForCollision)
            AddToMovingListRaw(other);
    }

    float elasticity =
        (m_fElasticity + other->m_fElasticity) * 0.5f;
    if (m_nPhysicalFlags.bPedPhysics &&
        other->m_nPhysicalFlags.bPedPhysics) {
        float vnA = Dot(m_vecMoveSpeed, normal);
        float vnB = Dot(other->m_vecMoveSpeed, normal);
        float target;
        bool both = false;
        if ((FlagsWord(this) & 0x2004) == 0) {
            if ((FlagsWord(other) & 0x2004) == 0) {
                if (At<uint8>(this, 0x58F) & 0x80) {
                    target = (other->m_fMass * vnB +
                              4.0f * m_fMass * vnA) /
                             (4.0f * m_fMass + other->m_fMass);
                    both = true;
                } else {
                    target = Min(vnB, 0.0f);
                }
            } else {
                target = vnB;
            }
        } else {
            target = vnB;
            both = true;
        }
        if (vnA - target >= 0.0f)
            return false;
        float deltaA = m_nFlags.bHasHitWall
                           ? target - vnA
                           : (vnA - target) * elasticity - target -
                                 vnA;
        impulseA = m_fMass * deltaA;
        if ((FlagsWord(this) & 0x2004) == 0 &&
            (FlagsWord(this) & 0x60) == 0) {
            CVector dv = normal * (impulseA / m_fMass);
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            m_vecMoveSpeed += dv;
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / m_fMass);
        if (both) {
            float deltaB = other->m_nFlags.bHasHitWall
                               ? target - vnB
                               : (vnB - target) * elasticity -
                                     target - vnB;
            impulseB = -other->m_fMass * deltaB;
            if ((FlagsWord(other) & 0x2004) == 0) {
                SafePositionTrick(other);
                if ((FlagsWord(other) & 0x60) == 0) {
                    CVector dv = normal *
                                 (other->m_fMass * deltaB /
                                  other->m_fMass);
                    if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                        dv.z = 0.0f;
                    other->m_vecMoveSpeed += dv;
                }
            }
            ReportCollisionAudio(other, this,
                                 colPoint.m_dataB.m_nSurfaceType,
                                 colPoint.m_dataA.m_nSurfaceType,
                                 colPoint,
                                 impulseB / other->m_fMass);
        }
        return true;
    }

    CVector relA = colPoint.m_vecPosition - GetPos(this);
    CVector relB = colPoint.m_vecPosition - GetPos(other);
    if (m_nPhysicalFlags.bPedPhysics) {
        CVector velB = other->GetSpeed(relB);
        if (other->m_nPhysicalFlags.bUsingSpecialColModel &&
            other->GetType() == 2 &&
            colPoint.m_dataB.m_nSurfaceType == 0x41) {
            CVector extra = CallSlot50(other, &relB);
            velB += extra;
            comA.x += extra.z; // quirk TERAMATI
        }
        float vnA = Dot(m_vecMoveSpeed, normal);
        float vnB = Dot(velB, normal);
        float effB = EffectiveMass(
            other, multB, relB, comB, normal,
            other->m_nPhysicalFlags.bDoorPhysics);
        float effA = multA * m_fMass;
        // Quirk: immovable target reads 1/effB in the original.
        float target = immovable
                           ? 1.0f / effB
                           : (vnB * effB + effA * vnA) /
                                 (effA + effB);
        if (vnA - target >= 0.0f)
            return false;
        ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                    m_nFlags.bHasHitWall,
                    other->m_nFlags.bHasHitWall, impulseA,
                    impulseB);
        if ((FlagsWord(this) & 0x64) == 0) {
            CVector force = normal * (impulseA / multA);
            if (linkB) {
                force.x *= 2.0f;
                force.y *= 2.0f;
            }
            force.z = Max(force.z, 0.0f);
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                force.z = 0.0f;
            m_vecMoveSpeed += force / m_fMass;
        }
        if (!linkB && !other->m_nPhysicalFlags.bInfiniteMass) {
            CVector forceB =
                normal * (-impulseB / multB);
            SafePositionTrick(other);
            other->ApplyForce(forceB, relB, true);
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / effA);
        ReportCollisionAudio(other, this,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint, impulseB / effB);
        return true;
    }
    if (other->m_nPhysicalFlags.bPedPhysics) {
        CVector velA = GetSpeed(relA);
        if (m_nPhysicalFlags.bUsingSpecialColModel &&
            GetType() == 2 &&
            colPoint.m_dataA.m_nSurfaceType == 0x41)
            velA += CallSlot50(this, &relA);
        float vnA = Dot(velA, normal);
        float vnB = Dot(other->m_vecMoveSpeed, normal);
        float effA = EffectiveMass(
            this, multA, relA, comA, normal,
            m_nPhysicalFlags.bDoorPhysics);
        float effB = multB * other->m_fMass;
        float target = (vnA * effA + vnB * effB) / (effA + effB);
        if (vnA - target >= 0.0f)
            return false;
        ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                    m_nFlags.bHasHitWall,
                    other->m_nFlags.bHasHitWall, impulseA,
                    impulseB);
        if (!linkA && !m_nPhysicalFlags.bInfiniteMass) {
            CVector force = normal * (impulseA / multA);
            force.z = Max(force.z, 0.0f);
            ApplyForce(force, relA, true);
        }
        if (!other->m_nPhysicalFlags.bInfiniteMass) {
            CVector forceB = normal * (-impulseB / multB);
            if (forceB.z < 0.0f && std::fabs(vnA) < 1.035f) {
                forceB.z = 0.0f;
                forceB.x *= 0.5f;
                forceB.y *= 0.5f;
            }
            if (linkA) {
                forceB.x *= 2.0f;
                forceB.y *= 2.0f;
            }
            SafePositionTrick(other);
            if ((FlagsWord(other) & 0x60) == 0) {
                CVector dv = forceB / other->m_fMass;
                if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                    dv.z = 0.0f;
                other->m_vecMoveSpeed += dv;
            }
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / effA);
        ReportCollisionAudio(other, this,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint, impulseB / effB);
        return true;
    }

    // Two-body main path.
    CVector velA = GetSpeed(relA);
    if (m_nPhysicalFlags.bUsingSpecialColModel &&
        GetType() == 2 &&
        colPoint.m_dataA.m_nSurfaceType == 0x41)
        velA += CallSlot50(this, &relA);
    CVector velB = other->GetSpeed(relB);
    if (other->m_nPhysicalFlags.bUsingSpecialColModel &&
        other->GetType() == 2 &&
        colPoint.m_dataB.m_nSurfaceType == 0x41)
        velB += CallSlot50(other, &relB);
    float vnA = Dot(velA, normal);
    float vnB = Dot(velB, normal);
    float effA = EffectiveMass(this, multA, relA, comA, normal,
                               m_nPhysicalFlags.bDoorPhysics);
    float effB = EffectiveMass(other, multB, relB, comB, normal,
                               other->m_nPhysicalFlags
                                   .bDoorPhysics);
    float target = (vnA * effA + vnB * effB) / (effA + effB);
    if (vnA - target >= 0.0f)
        return false;
    ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                m_nFlags.bHasHitWall, other->m_nFlags.bHasHitWall,
                impulseA, impulseB);
    CVector forceA = normal * (impulseA / multA);
    if (GetType() == 2 && !m_nFlags.bHasHitWall &&
        !m_nPhysicalFlags.bInfiniteMass) {
        if (normal.z < 0.7f)
            forceA.z *= 0.3f;
        if (At<uint8>(this, 0x5A) <= 7)
            relA *= 0.8f;
        if (CWorld::bNoMoreCollisionTorque)
            ApplyFrictionForce(forceA * -0.3f, relA);
    }
    CVector forceB = normal * (-impulseB / multB);
    if (other->GetType() == 2 && !other->m_nFlags.bHasHitWall &&
        !other->m_nPhysicalFlags.bInfiniteMass) {
        if (normal.z > -0.7f)
            forceB.z *= 0.3f;
        if (At<uint8>(other, 0x5A) <= 7)
            relB *= 0.8f;
        if (CWorld::bNoMoreCollisionTorque)
            other->ApplyFrictionForce(forceB * -0.3f, relB);
    }
    if (CCheat::m_aCheatsActive[0x3E]) {
        if (FindPlayerVehicle(-1, false) == this &&
            other->GetType() == 2 &&
            At<uint8>(other, 0x610) != 2)
            other->m_nPhysicalFlags.bDoGravity = 0;
        if (FindPlayerVehicle(-1, false) == other &&
            GetType() == 2 && At<uint8>(this, 0x610) != 2)
            m_nPhysicalFlags.bDoGravity = 0;
    }
    if (!m_nPhysicalFlags.bInfiniteMass)
        ApplyForce(forceA, relA, true);
    if (!other->m_nPhysicalFlags.bInfiniteMass) {
        SafePositionTrick(other);
        other->ApplyForce(forceB, relB, true);
    }
    ReportCollisionAudio(this, other,
                         colPoint.m_dataA.m_nSurfaceType,
                         colPoint.m_dataB.m_nSurfaceType, colPoint,
                         impulseA / effA);
    ReportCollisionAudio(other, this,
                         colPoint.m_dataB.m_nSurfaceType,
                         colPoint.m_dataA.m_nSurfaceType, colPoint,
                         impulseB / effB);
    return true;
}

// 0x4E7A5C. Mirrors ApplyCollision(CPhysical*) with soft
// multiplier rules and no cheat/trailer handling.
bool CPhysical::ApplySoftCollision(CPhysical* other,
                                   CColPoint& colPoint,
                                   float& impulseA, float& impulseB) {
    float multA, multB;
    bool linkA = false, linkB = false;
    if (other->m_nPhysicalFlags.bPedPhysics &&
        (FlagsWord(this) & 0x60) == 0) {
        multA = 10.0f;
        linkA = At<void*>(other, 0x6D8) == this;
    } else {
        multA = m_nPhysicalFlags.bExtraHeavy ? 2.0f : 1.0f;
    }
    if (m_nPhysicalFlags.bPedPhysics &&
        (FlagsWord(other) & 0x60) == 0) {
        multB = 10.0f;
        if (GetType() == 3 &&
            static_cast<CPed*>(this)->IsPlayer() &&
            other->GetType() == 2 &&
            (other->GetStatus() == 2 || m_nFlags.bHasHitWall))
            multB = 1.0f / (1.0f + Max(other->m_fMass - 2000.0f,
                                        0.0f) *
                                        0.0002f);
        linkB = GetType() == 3 &&
                At<void*>(this, 0x6D8) == other;
    } else {
        multB = other->m_nPhysicalFlags.bExtraHeavy ? 2.0f : 1.0f;
    }
    bool immovable = (FlagsWord(other) & 0xC) == 4;
    CVector comA = ComWorld(this);
    CVector comB = ComWorld(other);
    CVector normal = colPoint.m_vecNormal;

    if (immovable && (EntityFlagsWord(other) & 0x40004)) {
        if (m_nPhysicalFlags.bPedPhysics)
            return ApplySoftCollision(
                static_cast<CEntity*>(other), colPoint, impulseA);
        CVector relA = colPoint.m_vecPosition - GetPos(this);
        CVector velA = GetSpeed(relA);
        float vn = Dot(velA, normal);
        if (vn < 0.0f) {
            if (other->GetType() != 4) {
                if (!other->m_nPhysicalFlags.bInfiniteMass) {
                    other->SetIsStatic(false);
                    PlayerBreakStat();
                }
            } else {
                float effA = EffectiveMass(this, 1.0f, relA, comA,
                                           normal, false);
                float vnAdj = vn;
                if (!m_nFlags.bHasHitWall)
                    vnAdj = vn * (1.0f + m_fElasticity);
                impulseA = impulseB = -effA * vnAdj;
                if (At<uint8>(other, 0x1A8) && impulseA > 20.0f) {
                    static_cast<CObject*>(other)->ObjectDamage(
                        impulseA, &colPoint.m_vecPosition,
                        &colPoint.m_vecNormal, this,
                        static_cast<eWeaponType>(55));
                    if (!other->m_nFlags.bUsesCollision) {
                        if (!m_nPhysicalFlags.bInfiniteMass)
                            ApplyForce(normal * 0.2f * impulseA,
                                       relA, true);
                        ReportCollisionAudio(
                            this, other,
                            colPoint.m_dataA.m_nSurfaceType,
                            colPoint.m_dataB.m_nSurfaceType,
                            colPoint, 0.2f * impulseA / effA);
                        return false;
                    }
                }
                float limit =
                    At<float>(At<void*>(other, 0x1C4), 0x14);
                if ((impulseA > limit ||
                     m_nFlags.bHasContacted) &&
                    !other->m_nPhysicalFlags.bInfiniteMass) {
                    if (IsGlassModel(other)) {
                        CGlass::WindowRespondsToCollision(
                            other, impulseA, m_vecMoveSpeed,
                            colPoint.m_vecPosition, false);
                        StaticObjectBreakEffects(other);
                        goto checkStatic;
                    }
                    other->SetIsStatic(false);
                    StaticObjectBreakEffects(other);
                    goto checkStatic;
                }
                if (other->GetType() == 4 && IsGlassModel(other))
                    CGlass::WindowRespondsToSoftCollision(other,
                                                          impulseA);
                if (!m_nPhysicalFlags.bInfiniteMass) {
                    CVector force = normal * impulseA;
                    if (GetType() == 2 && normal.z < 0.7f)
                        force.z *= 0.3f;
                    ApplyForce(force, relA,
                               !CWorld::bNoMoreCollisionTorque ||
                                   GetType() != 2);
                }
                ReportCollisionAudio(
                    this, other, colPoint.m_dataA.m_nSurfaceType,
                    colPoint.m_dataB.m_nSurfaceType, colPoint,
                    impulseA / effA);
                return true;
            }
        }
    checkStatic:
        if (EntityFlagsWord(other) & 0x40004)
            return false;
        if (!other->m_nPhysicalFlags.bInfiniteMass &&
            !other->m_pMovingListNode &&
            !other->m_nFlags.bIsStaticWaitingForCollision)
            AddToMovingListRaw(other);
    }

    float elasticity =
        (m_fElasticity + other->m_fElasticity) * 0.5f;
    CVector relA = colPoint.m_vecPosition - GetPos(this);
    CVector relB = colPoint.m_vecPosition - GetPos(other);
    if (m_nPhysicalFlags.bPedPhysics &&
        other->m_nPhysicalFlags.bPedPhysics) {
        float vnA = Dot(m_vecMoveSpeed, normal);
        float vnB = Dot(other->m_vecMoveSpeed, normal);
        float target;
        bool both;
        if (At<int32>(this, 0x54C) == 11) {
            target = (other->m_fMass * vnB +
                      2.0f * m_fMass * vnA) /
                     (2.0f * m_fMass + other->m_fMass);
            both = true;
        } else {
            target = Min(vnB, 0.0f);
            both = false;
        }
        if (vnA - target >= 0.0f)
            return false;
        float deltaA = m_nFlags.bHasHitWall
                           ? target - vnA
                           : (vnA - target) * elasticity - target -
                                 vnA;
        impulseA = m_fMass * deltaA;
        if ((FlagsWord(this) & 0x64) == 0) {
            CVector dv = normal * (impulseA / m_fMass);
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            m_vecMoveSpeed += dv;
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / m_fMass);
        if (both && vnB - target < 0.0f) {
            float deltaB = other->m_nFlags.bHasHitWall
                               ? target - vnB
                               : (vnB - target) * elasticity -
                                     target - vnB;
            impulseB = -other->m_fMass * deltaB;
            if ((FlagsWord(other) & 0x64) == 0) {
                CVector dv = normal * deltaB;
                if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                    dv.z = 0.0f;
                other->m_vecMoveSpeed += dv;
            }
            ReportCollisionAudio(other, this,
                                 colPoint.m_dataB.m_nSurfaceType,
                                 colPoint.m_dataA.m_nSurfaceType,
                                 colPoint,
                                 impulseB / other->m_fMass);
        }
        return true;
    }
    if (m_nPhysicalFlags.bPedPhysics) {
        CVector velB = other->GetSpeed(relB);
        if (other->m_nPhysicalFlags.bUsingSpecialColModel &&
            other->GetType() == 2 &&
            colPoint.m_dataB.m_nSurfaceType == 0x41)
            velB += CallSlot50(other, &relB);
        float vnA = Dot(m_vecMoveSpeed, normal);
        float vnB = Dot(velB, normal);
        float effB = EffectiveMass(
            other, multB, relB, comB, normal,
            other->m_nPhysicalFlags.bDoorPhysics);
        float effA = multA * m_fMass;
        float target = immovable
                           ? vnB
                           : (vnB * effB + effA * vnA) /
                                 (effA + effB);
        if (vnA - target >= 0.0f)
            return false;
        ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                    m_nFlags.bHasHitWall,
                    other->m_nFlags.bHasHitWall, impulseA,
                    impulseB);
        if ((FlagsWord(this) & 0x64) == 0) {
            CVector force = normal * (impulseA / multA);
            if (linkB && linkA) {
                force.x *= 2.0f;
                force.y *= 2.0f;
            }
            force.z = Max(force.z, 0.0f);
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                force.z = 0.0f;
            m_vecMoveSpeed += force / m_fMass;
        }
        if (!(linkB && linkA) &&
            !other->m_nPhysicalFlags.bInfiniteMass) {
            CVector forceB = normal * (-impulseB / multB);
            other->ApplyForce(forceB, relB, true);
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / effA);
        ReportCollisionAudio(other, this,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint, impulseB / effB);
        return true;
    }
    if (other->m_nPhysicalFlags.bPedPhysics) {
        CVector velA = GetSpeed(relA);
        if (m_nPhysicalFlags.bUsingSpecialColModel &&
            GetType() == 2 &&
            colPoint.m_dataA.m_nSurfaceType == 0x41)
            velA += CallSlot50(this, &relA);
        float vnA = Dot(velA, normal);
        float vnB = Dot(other->m_vecMoveSpeed, normal);
        float effA = EffectiveMass(
            this, multA, relA, comA, normal,
            m_nPhysicalFlags.bDoorPhysics);
        float effB = multB * other->m_fMass;
        float target = (vnA * effA + vnB * effB) / (effA + effB);
        if (vnA - target >= 0.0f)
            return false;
        ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                    m_nFlags.bHasHitWall,
                    other->m_nFlags.bHasHitWall, impulseA,
                    impulseB);
        if (!linkA && !m_nPhysicalFlags.bInfiniteMass) {
            CVector force = normal * (impulseA / multA);
            force.z = Max(force.z, 0.0f);
            ApplyForce(force, relA, true);
        }
        if (!other->m_nPhysicalFlags.bInfiniteMass &&
            (FlagsWord(other) & 0x60) == 0) {
            CVector forceB = normal * (-impulseB / multB);
            if (forceB.z < 0.0f && std::fabs(vnA) < 1.035f) {
                forceB.z = 0.0f;
                forceB.x *= 0.5f;
                forceB.y *= 0.5f;
            }
            if (linkA) {
                forceB.x *= 2.0f;
                forceB.y *= 2.0f;
            }
            CVector dv = forceB / other->m_fMass;
            if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            other->m_vecMoveSpeed += dv;
        }
        ReportCollisionAudio(this, other,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint, impulseA / effA);
        ReportCollisionAudio(other, this,
                             colPoint.m_dataB.m_nSurfaceType,
                             colPoint.m_dataA.m_nSurfaceType,
                             colPoint, impulseB / effB);
        return true;
    }

    CVector velA = GetSpeed(relA);
    if (m_nPhysicalFlags.bUsingSpecialColModel &&
        GetType() == 2 &&
        colPoint.m_dataA.m_nSurfaceType == 0x41)
        velA += CallSlot50(this, &relA);
    CVector velB = other->GetSpeed(relB);
    if (other->m_nPhysicalFlags.bUsingSpecialColModel &&
        other->GetType() == 2 &&
        colPoint.m_dataB.m_nSurfaceType == 0x41)
        velB += CallSlot50(other, &relB);
    float vnA = Dot(velA, normal);
    float vnB = Dot(velB, normal);
    float effA = EffectiveMass(this, multA, relA, comA, normal,
                               m_nPhysicalFlags.bDoorPhysics);
    float effB = EffectiveMass(other, multB, relB, comB, normal,
                               other->m_nPhysicalFlags
                                   .bDoorPhysics);
    float target = (vnA * effA + vnB * effB) / (effA + effB);
    if (vnA - target >= 0.0f)
        return false;
    ImpulsePair(effA, effB, vnA, vnB, target, elasticity,
                m_nFlags.bHasHitWall, other->m_nFlags.bHasHitWall,
                impulseA, impulseB);
    CVector forceA = normal * (impulseA / multA);
    if (GetType() == 2 && !m_nFlags.bHasHitWall) {
        if (normal.z < 0.7f)
            forceA.z *= 0.3f;
        if (At<uint8>(this, 0x5A) <= 7)
            relA *= 0.8f;
        if (CWorld::bNoMoreCollisionTorque)
            ApplyFrictionForce(forceA * -0.3f, relA);
    }
    CVector forceB = normal * (-impulseB / multB);
    if (other->GetType() == 2 && !other->m_nFlags.bHasHitWall) {
        if (normal.z > -0.7f)
            forceB.z *= 0.3f;
        if (At<uint8>(other, 0x5A) <= 7)
            relB *= 0.8f;
        if (CWorld::bNoMoreCollisionTorque)
            other->ApplyFrictionForce(forceB * -0.3f, relB);
    }
    if (!m_nPhysicalFlags.bInfiniteMass)
        ApplyForce(forceA, relA, true);
    if (!other->m_nPhysicalFlags.bInfiniteMass) {
        SafePositionTrick(other);
        other->ApplyForce(forceB, relB, true);
    }
    ReportCollisionAudio(this, other,
                         colPoint.m_dataA.m_nSurfaceType,
                         colPoint.m_dataB.m_nSurfaceType, colPoint,
                         impulseA / effA);
    ReportCollisionAudio(other, this,
                         colPoint.m_dataB.m_nSurfaceType,
                         colPoint.m_dataA.m_nSurfaceType, colPoint,
                         impulseB / effB);
    return true;
}

// 0x4E9248
bool CPhysical::ApplyFriction(CPhysical* other, float adhesiveLimit,
                              CColPoint& colPoint) {
    CVector normal = colPoint.m_vecNormal;
    float ts = CTimer::ms_fTimeStep;
    if (m_nPhysicalFlags.bPedPhysics &&
        other->m_nPhysicalFlags.bPedPhysics) {
        CVector tangA = m_vecMoveSpeed -
                        normal * Dot(m_vecMoveSpeed, normal);
        CVector tangB = other->m_vecMoveSpeed -
                        normal * Dot(other->m_vecMoveSpeed, normal);
        float magA = Mag(tangA), magB = Mag(tangB);
        float target = (m_fMass * magA + other->m_fMass * magB) /
                       (m_fMass + other->m_fMass);
        if (magA - target <= 0.0f)
            return false;
        CVector dir = tangA / magA;
        if ((FlagsWord(this) & 0x60) == 0) {
            float imp = Max(m_fMass * (target - magA),
                            -ts * adhesiveLimit);
            CVector dv = dir * imp / m_fMass;
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            m_vecMoveFriction += dv;
        }
        if ((FlagsWord(other) & 0x60) == 0) {
            float imp = other->m_fMass * (target - magB);
            CVector dv = dir * imp / other->m_fMass;
            if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            other->m_vecMoveFriction += dv;
        }
        return true;
    }
    if (m_nPhysicalFlags.bPedPhysics) {
        if (other->GetType() == 2)
            return false;
        CVector relB = colPoint.m_vecPosition - GetPos(other);
        CVector velB = other->GetSpeed(relB);
        CVector tangA = m_vecMoveSpeed -
                        normal * Dot(m_vecMoveSpeed, normal);
        CVector tangB = velB - normal * Dot(velB, normal);
        float magA = Mag(tangA), magB = Mag(tangB);
        CVector dirB = tangB / magB;
        float effB = EffectiveMass(other, 1.0f, relB,
                                   ComWorld(other), normal, false);
        float target = (magB * effB + magA * m_fMass) /
                       (m_fMass + effB);
        if (magA - target <= 0.0f)
            return false;
        if ((FlagsWord(this) & 0x60) == 0) {
            float imp = Max(m_fMass * (target - magA),
                            -ts * adhesiveLimit);
            CVector dv = dirB * imp / m_fMass;
            if (!m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            m_vecMoveFriction += dv;
        }
        if (!other->m_nPhysicalFlags.bInfiniteMass) {
            float imp = Min(effB * (target - magB),
                            ts * adhesiveLimit);
            other->ApplyFrictionForce(dirB * imp, relB);
        }
        return true;
    }
    if (other->m_nPhysicalFlags.bPedPhysics) {
        if (GetType() == 2)
            return false;
        CVector relA = colPoint.m_vecPosition - GetPos(this);
        CVector velA = GetSpeed(relA);
        CVector tangA = velA - normal * Dot(velA, normal);
        CVector tangB = other->m_vecMoveSpeed -
                        normal * Dot(other->m_vecMoveSpeed, normal);
        float magA = Mag(tangA), magB = Mag(tangB);
        CVector dirA = tangA / magA;
        float effA = EffectiveMass(this, 1.0f, relA, ComWorld(this),
                                   normal, false);
        float target = (magA * effA + magB * other->m_fMass) /
                       (other->m_fMass + effA);
        if (magA - target <= 0.0f)
            return false;
        if (!m_nPhysicalFlags.bInfiniteMass) {
            float imp = Max(effA * (target - magA),
                            -ts * adhesiveLimit);
            ApplyFrictionForce(dirA * imp, relA);
        }
        if ((FlagsWord(other) & 0x60) == 0) {
            float imp = Min(other->m_fMass * (target - magB),
                            ts * adhesiveLimit);
            CVector dv = dirA * imp / other->m_fMass;
            if (!other->m_nPhysicalFlags.bPoolBallPhysics)
                dv.z = 0.0f;
            other->m_vecMoveFriction += dv;
        }
        return true;
    }
    CVector relA = colPoint.m_vecPosition - GetPos(this);
    CVector relB = colPoint.m_vecPosition - GetPos(other);
    CVector velA = GetSpeed(relA);
    CVector velB = other->GetSpeed(relB);
    float vnA = Dot(velA, normal);
    CVector tangA = -(velA - normal * vnA);
    CVector tangB = -(velB - normal * Dot(velB, normal));
    float magA = Mag(tangA), magB = Mag(tangB);
    float argEff = std::fabs(vnA) < 0.1414f
                       ? adhesiveLimit * 0.05f
                       : adhesiveLimit;
    CVector dirA = tangA / magA;
    float effA = EffectiveMass(this, 1.0f, relA, ComWorld(this),
                               normal, false);
    float effB = EffectiveMass(other, 1.0f, relB, ComWorld(other),
                               normal, false);
    float target = (magA * effA + magB * effB) / (effA + effB);
    if (magA - target <= 0.0f)
        return false;
    if (!m_nPhysicalFlags.bInfiniteMass) {
        float imp = Max(effA * (target - magA), -argEff);
        ApplyFrictionForce(dirA * imp, relA);
    }
    if (other->m_nPhysicalFlags.bInfiniteMass)
        return true;
    float imp = Min(effB * (target - magB), argEff);
    other->ApplyFrictionForce(dirA * imp, relB);
    return true;
}

// 0x4E9A48
int32 CPhysical::ProcessEntityCollision(CEntity* entity,
                                        CColPoint* colPoints) {
    CMatrix& otherMatrix = EnsureMatrix(entity);
    int32 count = CCollision::ProcessColModels(
        *m_pMat,
        *CModelInfo::ms_modelInfoPtrs[m_nModelIndex]->m_pColModel,
        otherMatrix, entity->GetColModel(), colPoints, nullptr,
        nullptr, false);
    if (count >= 1) {
        AddCollisionRecord(entity);
        if (entity->GetType() != 1)
            static_cast<CPhysical*>(entity)->AddCollisionRecord(
                this);
        if (entity->GetType() == 1 ||
            (EntityFlagsWord(entity) & 0x40004))
            m_nFlags.bHasHitWall = 1;
    }
    return count;
}

namespace {
void NextScanCode() {
    if (++CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    }
}
} // namespace

// 0x4E2DB0
bool CPhysical::CheckCollision_SimpleCar() {
    m_nFlags.bCollisionProcessed = 0;
    NextScanCode();
    for (CEntryInfoNode* entry = m_listEntryInfo.m_pHead; entry;
         entry = entry->m_pNext)
        if (ProcessCollisionSectorList_SimpleCar(entry->m_pSector))
            return true;
    return false;
}

// 0x4E2E30
bool CPhysical::CheckCollision() {
    m_nFlags.bCollisionProcessed = 0;
    if (GetType() == 3 && !m_pAttachToEntity &&
        (FlagsWord(this) & 0x19000) == 0) {
        At<uint64>(this, 0x6D8) = 0;
        uint64& word = At<uint64>(this, 0x584);
        if (word & 1) {
            word &= ~1ull;
            word |= 2;
        }
        if (static_cast<CPed*>(this)->IsPlayer()) {
            void* task = At<CPedIntelligence*>(this, 0x538)
                             ->GetTaskClimb();
            if (task) {
                uint8 state = At<uint8>(task, 0x16);
                if (state < 8 && ((0x2E >> state) & 1))
                    m_nPhysicalFlags.bSkipLineCol = 1;
            }
        }
    }
    NextScanCode();
    CRect rect = GetBoundRect();
    int32 left = SectorCoord(rect.left);
    int32 right = SectorCoord(rect.right);
    int32 bottom = SectorCoord(rect.bottom);
    int32 top = SectorCoord(rect.top);
    for (int32 y = bottom; y <= top; ++y)
        for (int32 x = left; x <= right; ++x)
            if (ProcessCollisionSectorList(x, y))
                return true;
    return false;
}

namespace {
// Shared point loop for physical-vs-physical sector handling:
// soft points (piece type 13..16) vs hard ApplyCollision with
// friction. Returns soft count via reference.
struct SectorPointLoop {
    CPhysical* self;
    CPhysical* other;
    CColPoint* points;
    int32 count;
    float impulseA;
    float impulseB;
    float maxImpulseA;
    float maxImpulseB;
    int32 softCount;
    bool b4;
    bool pieceRange17; // one-contacted variants widen A to 17
    bool allowSoft = true;

    void Run(bool withFriction) {
        for (int32 i = 0; i < count; ++i) {
            CColPoint& point = points[i];
            bool softA = point.m_dataA.m_nPieceType >= 13 &&
                         point.m_dataA.m_nPieceType <=
                             (pieceRange17 ? 17 : 16);
            bool softB = point.m_dataB.m_nPieceType >= 13 &&
                         point.m_dataB.m_nPieceType <= 16;
            if (allowSoft && (b4 || softA)) {
                ++softCount;
                if (self->ApplySoftCollision(other, point,
                                             impulseA,
                                             impulseB)) {
                    self->SetDamagedPieceRecord(impulseA, other,
                                                point, 1.0f);
                    if (softB)
                        other->SetDamagedPieceRecord(
                            impulseB, self, point, -1.0f);
                    maxImpulseA = Max(maxImpulseA, impulseA);
                    maxImpulseB = Max(maxImpulseB, impulseB);
                }
                continue;
            }
            if (!self->ApplyCollision(other, point, impulseA,
                                      impulseB))
                continue;
            self->SetDamagedPieceRecord(impulseA, other, point,
                                        1.0f);
            other->SetDamagedPieceRecord(impulseB, self, point,
                                         -1.0f);
            maxImpulseA = Max(maxImpulseA, impulseA);
            maxImpulseB = Max(maxImpulseB, impulseB);
            if (!withFriction)
                continue;
            float f = g_surfaceInfos.GetAdhesiveLimit(point) /
                      static_cast<float>(count);
            if (self->GetType() == 2 && other->GetType() == 2 &&
                (MagSqr(self->m_vecMoveSpeed) > 0.02f ||
                 MagSqr(self->m_vecTurnSpeed) > 0.01f))
                f *= PHYSICAL_CARCAR_FRICTION_MULT * impulseA;
            bool contacted;
            if (EntityFlagsWord(other) & 0x40004)
                contacted = self->ApplyFriction(f, point);
            else
                contacted = self->ApplyFriction(other, f, point);
            if (contacted) {
                self->m_nFlags.bHasContacted = 1;
                other->m_nFlags.bHasContacted = 1;
            }
        }
    }
};

// One-contacted wrapper: save/clear the contacted side's
// friction, restore afterwards if contact was not re-made.
void RunWithContactedSide(SectorPointLoop& loop,
                          CPhysical* contactedSide) {
    CVector savedMove = contactedSide->m_vecMoveFriction;
    CVector savedTurn = contactedSide->m_vecTurnFriction;
    contactedSide->m_vecMoveFriction = CVector();
    contactedSide->m_vecTurnFriction = CVector();
    contactedSide->m_nFlags.bHasContacted = 0;
    loop.Run(true);
    if (!contactedSide->m_nFlags.bHasContacted) {
        contactedSide->m_nFlags.bHasContacted = 1;
        contactedSide->m_vecMoveFriction = savedMove;
        contactedSide->m_vecTurnFriction = savedTurn;
    }
}
} // namespace

// 0x4E44C0
bool CPhysical::ProcessCollisionSectorList_SimpleCar(
    CRepeatSector* sector) {
    static CColPoint aColPoints[32]; // 0xBC3280
    float impulseA = -4.0f, impulseB = -4.0f;
    if (!m_nFlags.bUsesCollision)
        return false;
    CVector centre = GetBoundCentre();
    float radius = CModelInfo::ms_modelInfoPtrs[m_nModelIndex]
                       ->m_pColModel->m_sphereBound.m_fRadius;
    CPtrNodeDoubleLink* lists[2] = {sector->m_objects,
                                    sector->m_vehicles};
    for (int32 list = 0; list < 2; ++list) {
        for (CPtrNodeDoubleLink* node = lists[list]; node;
             node = static_cast<CPtrNodeDoubleLink*>(node->next)) {
            CPhysical* other =
                static_cast<CPhysical*>(node->item);
            if (other->GetType() == 4 &&
                (At<uint8>(other, 0x1A5) & 1)) {
                EnsureMatrix(other);
                if (other->m_pMat->zz < 0.66f)
                    continue;
            }
            if (other == this ||
                other->m_nScanCode ==
                    CWorld::ms_nCurrentScanCode ||
                !other->m_nFlags.bUsesCollision ||
                !other->GetIsTouching(centre, radius))
                continue;
            other->m_nScanCode = CWorld::ms_nCurrentScanCode;
            int32 count =
                ProcessEntityCollision(other, aColPoints);
            if (count <= 0)
                continue;
            SectorPointLoop loop{this, other, aColPoints, count,
                                 impulseA, impulseB, -4.0f, -4.0f,
                                 0, false, false, false};
            bool selfContacted = m_nFlags.bHasContacted;
            bool otherContacted = other->m_nFlags.bHasContacted;
            if (!selfContacted && !otherContacted)
                loop.Run(true);
            else if (selfContacted && !otherContacted)
                RunWithContactedSide(loop, this);
            else if (!selfContacted && otherContacted)
                RunWithContactedSide(loop, other);
            else
                loop.Run(false);
            impulseA = loop.impulseA;
            impulseB = loop.impulseB;
            if (other->GetStatus() == 2) {
                other->SetStatus(3);
                if (other->GetType() == 2)
                    CCarCtrl::SwitchVehicleToRealPhysics(
                        static_cast<CVehicle*>(other));
            }
            return true;
        }
    }
    return false;
}

// 0x4E2FD0
bool CPhysical::ProcessCollisionSectorList(int32 x, int32 y) {
    static CColPoint aColPoints[32]; // 0xBC2CF8
    float impulseA = -4.0f, impulseB = -4.0f;
    bool result = false;
    CVector centre = GetBoundCentre();
    float radius = CModelInfo::ms_modelInfoPtrs[m_nModelIndex]
                       ->m_pColModel->m_sphereBound.m_fRadius;
    CRepeatSector* repeatSector =
        &CWorld::ms_aRepeatSectors[(x & 15) | ((y & 15) << 4)];
    int32 sectorX = x < -119 ? -119 : (x > 119 ? 119 : x);
    int32 sectorY = y < -119 ? -119 : (y > 119 ? 119 : y);
    CSector* sector =
        &CWorld::ms_aSectors[sectorY * 120 + sectorX];
    // List order TERAMATI: buildings, vehicles, objects, peds.
    CPtrNodeDoubleLink* lists[4] = {sector->m_buildings,
                                    repeatSector->m_vehicles,
                                    repeatSector->m_objects,
                                    repeatSector->m_peds};
    for (int32 list = 0; list < 4; ++list) {
        for (CPtrNodeDoubleLink* node = lists[list]; node;
             node = static_cast<CPtrNodeDoubleLink*>(node->next)) {
            CEntity* otherEntity =
                static_cast<CEntity*>(node->item);
            if (otherEntity == this ||
                !otherEntity->m_nFlags.bUsesCollision ||
                otherEntity->m_nScanCode ==
                    CWorld::ms_nCurrentScanCode)
                continue;
            if (!otherEntity->GetIsTouching(centre, radius)) {
                if (GetType() >= 2 && GetType() <= 4 &&
                    m_pNOCollisionVehicle == otherEntity &&
                    m_pAttachToEntity != otherEntity)
                    m_pNOCollisionVehicle = nullptr;
                if (otherEntity->GetType() >= 2 &&
                    otherEntity->GetType() <= 4) {
                    CPhysical* other =
                        static_cast<CPhysical*>(otherEntity);
                    if (other->m_pNOCollisionVehicle == this &&
                        other->m_pAttachToEntity != this)
                        other->m_pNOCollisionVehicle = nullptr;
                }
                continue;
            }
            bool b1 = false, b2 = false, b3 = false, b4 = false;
            m_nPhysicalFlags.bSkipLineCol = 0;
            CPhysical* other =
                static_cast<CPhysical*>(otherEntity);
            if (otherEntity->GetType() == 1) {
                if (m_nPhysicalFlags.bHangingPhysics &&
                    m_nFlags.bHasHitWall)
                    b4 = true;
                if (m_nPhysicalFlags.bInfiniteMass &&
                    GetType() == 2 &&
                    At<int32>(this, 0x734) == 6)
                    b1 = true;
                else if (m_pAttachToEntity &&
                         m_pAttachToEntity->GetType() >= 2 &&
                         m_pAttachToEntity->GetType() <= 4 &&
                         static_cast<CPhysical*>(m_pAttachToEntity)
                             ->m_nPhysicalFlags.bInfiniteMass)
                    b1 = true;
                else if (m_pNOCollisionVehicle == otherEntity)
                    b1 = true;
                else if ((FlagsWord(this) & 0x82) == 0x80)
                    b1 = true;
                else if (m_nPhysicalFlags.bFlyer &&
                         GetStatus() != 0 &&
                         otherEntity->DoesNotCollideWithFlyers())
                    b1 = true;
            } else {
                SpecialEntityPreCollisionStuff(other, false, b1,
                                               b2, b3, b4);
            }
            if (!m_nFlags.bUsesCollision || b1 || b2)
                continue;
            bool staticPath = otherEntity->GetType() == 1 ||
                              other->m_nPhysicalFlags
                                  .bInfiniteMassFixed ||
                              b3;
            otherEntity->m_nScanCode =
                CWorld::ms_nCurrentScanCode;
            int32 count =
                ProcessEntityCollision(otherEntity, aColPoints);
            if (count < 1) {
                if (count >= 1)
                    continue;
                if (m_pNOCollisionVehicle == otherEntity &&
                    FindPlayerPed(-1) ==
                        reinterpret_cast<CPed*>(this))
                    m_pNOCollisionVehicle = nullptr;
                continue;
            }
            if (m_nPhysicalFlags.bForceHitReturnFalse && !b4)
                return true;
            if (staticPath) {
                int32 altCount = 0;
                float maxImpulseA = -4.0f;
                CVector accumMove, accumTurn;
                for (int32 i = 0; i < count; ++i) {
                    CColPoint& point = aColPoints[i];
                    bool soft = b4 ||
                                (point.m_dataA.m_nPieceType >= 13 &&
                                 point.m_dataA.m_nPieceType <= 16);
                    if (soft) {
                        float softImpulse = impulseA;
                        if (ApplySoftCollision(otherEntity, point,
                                               softImpulse) &&
                            !(point.m_dataA.m_nSurfaceType == 60 &&
                              point.m_dataB.m_nSurfaceType == 60)) {
                            if (ApplyFriction(
                                    g_surfaceInfos.GetAdhesiveLimit(
                                        point),
                                    point))
                                m_nFlags.bHasContacted = 1;
                        }
                        impulseA = softImpulse;
                        continue;
                    }
                    if (!ApplyCollisionAlt(otherEntity, point,
                                           impulseA, accumMove,
                                           accumTurn))
                        continue;
                    ++altCount;
                    maxImpulseA = Max(maxImpulseA, impulseA);
                    bool skipRecord =
                        GetType() == 2 &&
                        At<int32>(this, 0x734) == 5 &&
                        point.m_dataB.m_nSurfaceType == 0x2B;
                    if (!skipRecord)
                        SetDamagedPieceRecord(impulseA, otherEntity,
                                              point, 1.0f);
                    float base = skipRecord ? 0.0f : impulseA;
                    float f;
                    if (m_nModelIndex == 0x1B9) {
                        f = 0.2f * base;
                    } else if (GetType() == 2 &&
                               At<int32>(this, 0x734) == 5) {
                        int32 adhesion =
                            g_surfaceInfos.GetAdhesionGroup(
                                point.m_dataB.m_nSurfaceType);
                        if (point.m_vecNormal.z > 0.6f &&
                            adhesion != 3 && adhesion != 4)
                            f = base;
                        else if (adhesion == 3 || adhesion == 4)
                            f = base * 0.3f;
                        else
                            f = base;
                    } else if (GetType() == 2 &&
                               At<int32>(this, 0x738) == 6) {
                        f = base;
                    } else if (GetStatus() == 5) {
                        f = base * 0.3f;
                    } else if (m_pMat->zz > 0.3f &&
                               MagSqr(m_vecMoveSpeed) <
                                   PHYSICAL_CAR_FRICTION_SPEED_LIMSQR &&
                               MagSqr(m_vecTurnSpeed) <
                                   PHYSICAL_CAR_FRICTION_TURN_LIMSQR) {
                        f = 0.0f;
                    } else if (GetStatus() == 4) {
                        f = PHYSICAL_CAR_FRICTION_MULT * impulseA /
                            m_fMass;
                    } else if (Dot(point.m_vecNormal,
                                   CVector(m_pMat->xz, m_pMat->yz,
                                           m_pMat->zz)) < 0.707f) {
                        f = base;
                    } else {
                        f = PHYSICAL_CAR_FRICTION_MULT * impulseA /
                            m_fMass;
                    }
                    if (GetType() == 2 &&
                        At<int32>(this, 0x738) == 6)
                        f *= 2.0f;
                    if (ApplyFriction(f, point))
                        m_nFlags.bHasContacted = 1;
                }
                if (altCount > 0) {
                    float inv = 1.0f / static_cast<float>(altCount);
                    m_vecMoveSpeed += accumMove * inv;
                    m_vecTurnSpeed += accumTurn * inv;
                    if (!CWorld::bNoMoreCollisionTorque &&
                        At<uint8>(this, 0x5A) == 2 &&
                        std::fabs(m_vecMoveSpeed.x) > 0.2f &&
                        std::fabs(m_vecMoveSpeed.y) > 0.2f &&
                        !m_nPhysicalFlags.bDoorPhysics) {
                        m_vecTurnFriction +=
                            accumTurn * (inv * -0.3f);
                        m_vecMoveFriction.x +=
                            accumMove.x * inv * -0.3f;
                        m_vecMoveFriction.y +=
                            accumMove.y * inv * -0.3f;
                    }
                }
                if (otherEntity->GetType() == 4 &&
                    maxImpulseA > 20.0f &&
                    At<uint8>(other, 0x1A8) != 0)
                    static_cast<CObject*>(other)->ObjectDamage(
                        maxImpulseA, &aColPoints[0].m_vecPosition,
                        &aColPoints[0].m_vecNormal, this,
                        static_cast<eWeaponType>(55));
                if (CWorld::bSecondShift) {
                    result = true;
                    continue;
                }
                if (count > altCount)
                    return true;
                continue;
            }
            // Physical-vs-physical path.
            SectorPointLoop loop{this, other, aColPoints, count,
                                 impulseA, impulseB, -4.0f, -4.0f,
                                 0, b4, false, true};
            bool selfContacted = m_nFlags.bHasContacted;
            bool otherContacted = other->m_nFlags.bHasContacted;
            if (!selfContacted && !otherContacted)
                loop.Run(true);
            else if (selfContacted && !otherContacted) {
                loop.pieceRange17 = true;
                RunWithContactedSide(loop, this);
            } else if (!selfContacted && otherContacted) {
                loop.pieceRange17 = true;
                RunWithContactedSide(loop, other);
            } else {
                loop.Run(false);
            }
            impulseA = loop.impulseA;
            impulseB = loop.impulseB;
            float maxImpulseA = loop.maxImpulseA;
            float maxImpulseB = loop.maxImpulseB;
            if (other->GetType() == 3 && GetType() == 2) {
                CPed* ped = static_cast<CPed*>(other);
                if (ped->IsPlayer()) {
                    if (m_nFlags.bHasHitWall &&
                        MagSqr(m_vecMoveSpeed) > 0.0025f)
                        ped->KillPedWithCar(
                            static_cast<CVehicle*>(this),
                            maxImpulseB, false);
                } else {
                    ped->KillPedWithCar(
                        static_cast<CVehicle*>(this), maxImpulseB,
                        false);
                }
            }
            if (GetType() == 3 && other->GetType() == 2 &&
                At<int32>(other, 0x738) == 6) {
                if (Dot(other->m_vecMoveSpeed, m_vecDamageNormal) >
                    0.2f) {
                    static_cast<CPed*>(this)->KillPedWithCar(
                        static_cast<CVehicle*>(other),
                        2.0f * maxImpulseA, false);
                } else if ((At<uint8>(this, 0x58E) & 0x10) &&
                           MagSqr(other->m_vecMoveSpeed) >
                               0.0005f) {
                    static_cast<CPed*>(this)->KillPedWithCar(
                        static_cast<CVehicle*>(other),
                        2.0f * maxImpulseA, false);
                }
            }
            auto objectDamageCheck = [](CPhysical* object,
                                         CPhysical* vehicle,
                                         float maxImpulse) {
                if (object->GetType() != 4 ||
                    !object->m_nFlags.bUsesCollision ||
                    vehicle->GetType() != 2)
                    return;
                if (maxImpulse > 20.0f &&
                    At<uint8>(object, 0x1A8) != 0)
                    static_cast<CObject*>(object)->ObjectDamage(
                        maxImpulse, &aColPoints[0].m_vecPosition,
                        &aColPoints[0].m_vecNormal, vehicle,
                        static_cast<eWeaponType>(50));
                if (At<uint8>(object, 0x1A8) >= 20) {
                    CColModel& colModel = object->GetColModel();
                    CVector size = colModel.m_boxBound.m_vecMax -
                                   colModel.m_boxBound.m_vecMin;
                    CVector v = EnsureMatrix(object) * size;
                    if (GetPos(vehicle).z <= v.z) {
                        CMatrix inv = Invert(EnsureMatrix(vehicle));
                        CVector v2 = inv * v;
                        if (v2.z < 0.0f)
                            static_cast<CObject*>(object)
                                ->ObjectDamage(
                                    maxImpulse,
                                    &aColPoints[0].m_vecPosition,
                                    &aColPoints[0].m_vecNormal,
                                    vehicle,
                                    static_cast<eWeaponType>(50));
                    } else {
                        static_cast<CObject*>(object)->ObjectDamage(
                            maxImpulse, &aColPoints[0].m_vecPosition,
                            &aColPoints[0].m_vecNormal, vehicle,
                            static_cast<eWeaponType>(50));
                    }
                }
            };
            objectDamageCheck(other, this, maxImpulseA);
            objectDamageCheck(this, other, maxImpulseA);
            if (other->GetStatus() == 2) {
                other->SetStatus(3);
                if (other->GetType() == 2)
                    CCarCtrl::SwitchVehicleToRealPhysics(
                        static_cast<CVehicle*>(other));
            }
            if (CWorld::bSecondShift) {
                result = true;
                continue;
            }
            if (count > loop.softCount)
                return true;
        }
    }
    return result;
}

// 0x4E4D90. Quirk: b3/b4 are initialised once, not per entity.
bool CPhysical::ProcessShiftSectorList(int32 x, int32 y) {
    CColPoint aColPoints[32];
    bool b3 = false, b4 = false;
    int32 count = 0;
    CVector normalSum;
    float maxDepth = 0.0f;
    CVector centre = GetBoundCentre();
    float radius = CModelInfo::ms_modelInfoPtrs[m_nModelIndex]
                       ->m_pColModel->m_sphereBound.m_fRadius;
    CRepeatSector* repeatSector =
        &CWorld::ms_aRepeatSectors[(x & 15) | ((y & 15) << 4)];
    int32 sectorX = x < -119 ? -119 : (x > 119 ? 119 : x);
    int32 sectorY = y < -119 ? -119 : (y > 119 ? 119 : y);
    CSector* sector =
        &CWorld::ms_aSectors[sectorY * 120 + sectorX];
    // List order TERAMATI: objects, peds, vehicles, buildings.
    CPtrNodeDoubleLink* lists[4] = {repeatSector->m_objects,
                                    repeatSector->m_peds,
                                    repeatSector->m_vehicles,
                                    sector->m_buildings};
    for (int32 list = 0; list < 4; ++list) {
        for (CPtrNodeDoubleLink* node = lists[list]; node;
             node = static_cast<CPtrNodeDoubleLink*>(node->next)) {
            CEntity* otherEntity =
                static_cast<CEntity*>(node->item);
            CPhysical* other =
                static_cast<CPhysical*>(otherEntity);
            bool eligible =
                otherEntity->GetType() == 1 ||
                (otherEntity->GetType() == 4 &&
                 other->m_nPhysicalFlags.bInfiniteMass) ||
                (GetType() == 3 && otherEntity->GetType() == 4 &&
                 (EntityFlagsWord(otherEntity) & 0x40004) &&
                 !(At<uint8>(other, 0x1A4) & 0x40));
            if (otherEntity == this ||
                otherEntity->m_nScanCode ==
                    CWorld::ms_nCurrentScanCode ||
                !otherEntity->m_nFlags.bUsesCollision)
                continue;
            // batch58 TERAMATI disasm orig 0x4E5060-0x4E5074:
            // lanjut bila eligible OR !bHasHitWall
            // (orr w8,eligible,!hitWall; cmp #1). Rev lama
            // XNOR: hanya lanjut non-eligible+hitWall,
            // sehingga batch57 ProcessShift other tipe2
            // dilewati rev (orig VIRT@128
            // SpecialEntityPreCollisionStuff + scanCode
            // F2=7, rev tidak keduanya).
            if (!eligible && m_nFlags.bHasHitWall)
                continue;
            if (!otherEntity->GetIsTouching(centre, radius))
                continue;
            bool b1 = false, b2 = false;
            if (otherEntity->GetType() == 1) {
                if (m_nPhysicalFlags.bInfiniteMass &&
                    GetType() == 2 &&
                    At<int32>(this, 0x734) == 6)
                    b1 = true;
                else if (m_pAttachToEntity &&
                         m_pAttachToEntity->GetType() >= 2 &&
                         m_pAttachToEntity->GetType() <= 4 &&
                         static_cast<CPhysical*>(m_pAttachToEntity)
                             ->m_nPhysicalFlags.bInfiniteMass)
                    b1 = true;
                else if (m_pNOCollisionVehicle == otherEntity)
                    b1 = true;
                else if ((FlagsWord(this) & 0x82) == 0x80)
                    b1 = true;
                else if (m_nPhysicalFlags.bFlyer &&
                         GetStatus() != 0 &&
                         otherEntity->DoesNotCollideWithFlyers())
                    b1 = true;
            } else {
                SpecialEntityPreCollisionStuff(other, true, b1, b2,
                                               b3, b4);
            }
            if (GetType() == 3)
                m_nPhysicalFlags.bSkipLineCol = 1;
            if (b1 || b2)
                continue;
            otherEntity->m_nScanCode =
                CWorld::ms_nCurrentScanCode;
            int32 n = ProcessEntityCollision(otherEntity,
                                             aColPoints);
            for (int32 i = 0; i < n; ++i) {
                CColPoint& point = aColPoints[i];
                if (point.m_fDepth <= 0.0f ||
                    (point.m_dataB.m_nPieceType >= 13 &&
                     point.m_dataB.m_nPieceType <= 17))
                    continue;
                ++count;
                if (GetType() == 3 &&
                    otherEntity->GetType() == 4 &&
                    other->m_nPhysicalFlags.bDoorPhysics &&
                    std::fabs(point.m_vecNormal.z) > 0.1f)
                    continue;
                float nz = point.m_vecNormal.z;
                if (GetType() == 2 && otherEntity->GetType() == 3 &&
                    nz < 0.0f)
                    nz = 0.0f;
                normalSum += CVector(point.m_vecNormal.x,
                                     point.m_vecNormal.y, nz);
                maxDepth = Max(maxDepth, point.m_fDepth);
            }
        }
    }
    if (count == 0)
        return false;
    if (Mag(normalSum) > 1.0f)
        normalSum.Normalise();
    CVector shift;
    if (normalSum.z < -0.5f) {
        shift = normalSum * (maxDepth * 0.75f);
    } else if (GetType() == 3) {
        float d = Min(Max(1.5f * maxDepth, 0.005f), 0.3f);
        shift = normalSum * d;
    } else {
        shift = normalSum * (maxDepth * 1.5f);
    }
    SetPos(this, GetPos(this) + shift);
    if (GetType() == 2) {
        float f = CTimer::ms_fTimeStep * 0.008f;
        m_vecMoveSpeed += CVector(normalSum.x * f, normalSum.y * f,
                                  Max(normalSum.z, 0.0f) * f);
    }
    return true;
}

// 0x4E2668
void CPhysical::ProcessCollision() {
    m_fTrueDistanceTravelled = 0.0f;
    m_nPhysicalFlags.bSkipLineCol = 0;
    m_nPhysicalFlags.bHalfSpeedCollision = 0;
    if (m_nPhysicalFlags.bDontProcessCollisionOurSelves ||
        !m_nFlags.bUsesCollision) {
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        RemoveAndAdd();
        return;
    }
    if (GetStatus() == 12) {
        // Ghost car: disk heights sampled into derived arrays.
        // Disk stride 0x20 / thickness at +0x10 TERAMATI (raw).
        bool subtypeNonZero = At<int32>(this, 0x738) != 0;
        CColPoint* colPoints = reinterpret_cast<CColPoint*>(
            static_cast<char*>(static_cast<void*>(this)) +
            (subtypeNonZero ? 0x850 : 0x940));
        float* ratios = reinterpret_cast<float*>(
            static_cast<char*>(static_cast<void*>(this)) +
            (subtypeNonZero ? 0x900 : 0x9F0));
        CVector* relOffsets = reinterpret_cast<CVector*>(
            static_cast<char*>(static_cast<void*>(this)) +
            (subtypeNonZero ? 0x9D0 : 0xB28));
        if (subtypeNonZero) {
            std::memset(static_cast<char*>(static_cast<void*>(this)) +
                            0x9B0,
                        0, 0x20);
        } else {
            std::memset(static_cast<char*>(static_cast<void*>(this)) +
                            0xB08,
                        0, 0x20);
        }
        CCollisionData* data = GetColModel().m_pColData;
        int32 diskCount = data->m_useDisksNotLines
                              ? 0
                              : data->m_nNoOfDisks;
        const char* disks =
            reinterpret_cast<const char*>(data->m_pDiskArray);
        for (int32 i = 0; i < diskCount; ++i) {
            const CVector& centre =
                *reinterpret_cast<const CVector*>(disks + i * 0x20);
            const CVector& thickness =
                *reinterpret_cast<const CVector*>(disks + i * 0x20 +
                                                  0x10);
            CVector p1 = *m_pMat * centre;
            CVector p2 = *m_pMat * thickness;
            CColPoint& point = colPoints[i];
            point.m_dataA.m_nSurfaceType = 60;
            point.m_vecNormal = CVector(0.0f, 0.0f, 1.0f);
            point.m_dataB.m_nSurfaceType = 1;
            point.m_fDepth = 0.0f;
            float h = CCarCtrl::FindGhostRoadHeight(
                static_cast<CVehicle*>(this));
            CVector pos;
            if (h > p1.z) {
                ratios[i] = 0.0f;
                pos = p1;
            } else if (h <= p2.z) {
                ratios[i] = 1.0f;
                pos = p2;
            } else {
                ratios[i] = (p1.z - h) / (p1.z - p2.z);
                pos = p1 + (p2 - p1) * ratios[i];
            }
            point.m_vecPosition = pos;
            relOffsets[i] = pos - GetPos(this);
        }
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        m_vecTurnSpeed.y = 0.0f;
        m_vecMoveSpeed.z = 0.0f;
        m_vecTurnSpeed.z = 0.0f;
        m_pMat->ForceUpVector(CVector(0.0f, 0.0f, 1.0f));
        SetPos(this,
               CVector(GetPos(this).x, GetPos(this).y,
                       CCarCtrl::FindGhostRoadHeight(
                           static_cast<CVehicle*>(this)) +
                           CallSlot54(this)));
        ApplySpeed();
        m_pMat->Reorthogonalise();
        RemoveAndAdd();
        At<uint64>(this, 0x568) |= 0x1000000;
        return;
    }
    if (GetStatus() == 2) {
        bool hit = CheckCollision_SimpleCar();
        if (hit && GetStatus() == 2) {
            SetStatus(3);
            if (GetType() == 2)
                CCarCtrl::SwitchVehicleToRealPhysics(
                    static_cast<CVehicle*>(this));
        }
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        RemoveAndAdd();
        return;
    }
    float savedElasticity = m_fElasticity;
    CVector savedMoveSpeed = m_vecMoveSpeed;
    CMatrix savedMatrix = *m_pMat;
    CVector savedPos = GetPos(this);
    bool b1 = false, b2 = false;
    uint8 steps = SpecialEntityCalcCollisionSteps(b1, b2);
    float ts = CTimer::ms_fTimeStep;
    auto finish = [this, &savedPos, savedElasticity]() {
        if (GetType() == 2)
            At<uint64>(this, 0x568) |= 0x1000000;
        m_nPhysicalFlags.bTrainForceCol = 0;
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        m_fTrueDistanceTravelled = Mag(GetPos(this) - savedPos);
        m_nPhysicalFlags.bSkipLineCol = 0;
        m_fElasticity = savedElasticity;
        RemoveAndAdd();
    };
    if (b1) {
        ApplySpeed();
        m_pMat->Reorthogonalise();
        m_nPhysicalFlags.bSkipLineCol = 0;
        m_nPhysicalFlags.bHalfSpeedCollision = 0;
        m_nPhysicalFlags.bForceHitReturnFalse = 1;
        bool savedUsesCollision = m_nFlags.bUsesCollision;
        m_nFlags.bUsesCollision = 0;
        bool hit = CheckCollision();
        m_nFlags.bUsesCollision = savedUsesCollision;
        m_nPhysicalFlags.bForceHitReturnFalse = 0;
        if (!hit) {
            finish();
            return;
        }
        *m_pMat = savedMatrix;
        m_vecMoveSpeed = savedMoveSpeed;
        if (GetType() == 2 && (At<uint8>(this, 0x568) & 1))
            m_fElasticity *= HIGHSPEED_ELASTICITY_MULT_COPCAR;
    }
    for (int32 i = 1; i < steps; ++i) {
        CTimer::ms_fTimeStep =
            Max(ts / static_cast<float>(steps) *
                    static_cast<float>(i),
                1e-5f);
        ApplySpeed();
        if (CheckCollision()) {
            if (GetType() == 3 && m_vecMoveSpeed.z == 0.0f &&
                (At<uint64>(this, 0x584) & 3) == 1)
                savedMatrix.tz = GetPos(this).z;
            *m_pMat = savedMatrix;
            CTimer::ms_fTimeStep = Max(ts, 1e-5f);
            if (GetType() == 2) {
                int32 subtype = At<int32>(this, 0x734);
                if (subtype == 0 || subtype == 9) {
                    float* ratios = reinterpret_cast<float*>(
                        static_cast<char*>(
                            static_cast<void*>(this)) +
                        0x900);
                    for (int32 j = 0; j < 4; ++j)
                        ratios[j] = 1.0f;
                } else if (subtype == 11) {
                    float* ratios = reinterpret_cast<float*>(
                        static_cast<char*>(
                            static_cast<void*>(this)) +
                        0x9F0);
                    for (int32 j = 0; j < 4; ++j)
                        ratios[j] = 1.0f;
                    ratios[2] = 1.0f;
                }
            }
            continue;
        }
        if (GetType() == 3 && m_vecMoveSpeed.z == 0.0f &&
            (At<uint64>(this, 0x584) & 3) == 1)
            savedMatrix.tz = GetPos(this).z;
        *m_pMat = savedMatrix;
        CTimer::ms_fTimeStep = Max(ts, 1e-5f);
        m_fElasticity = savedElasticity;
        return;
    }
    ApplySpeed();
    m_pMat->Reorthogonalise();
    m_nPhysicalFlags.bSkipLineCol = 0;
    m_nPhysicalFlags.bHalfSpeedCollision = 0;
    bool allZero = m_vecMoveSpeed.x == 0.0f &&
                   m_vecMoveSpeed.y == 0.0f &&
                   m_vecMoveSpeed.z == 0.0f &&
                   m_vecTurnSpeed.x == 0.0f &&
                   m_vecTurnSpeed.y == 0.0f &&
                   m_vecTurnSpeed.z == 0.0f;
    if (allZero && !m_nPhysicalFlags.bTrainForceCol &&
        GetStatus() >= 1) {
        bool proceed = false;
        if (GetType() == 3) {
            if (static_cast<CPed*>(this)->IsPlayer())
                proceed = true;
            else if ((At<uint64>(this, 0x58C) & 0x8000) ||
                     !(At<uint32>(this, 0x584) & 1))
                proceed = true;
        } else if (GetType() == 2 &&
                   (At<uint8>(this, 0x56C) & 2)) {
            proceed = true;
        }
        if (!proceed) {
            if (GetType() == 3)
                At<uint64>(this, 0x584) |= 1;
            finish();
            return;
        }
    }
    if (GetType() == 2)
        At<uint64>(this, 0x568) |= 0x1000000;
    if (CheckCollision()) {
        *m_pMat = savedMatrix;
        m_fElasticity = savedElasticity;
        return;
    }
    finish();
}

// 0x4E4A34
void CPhysical::ProcessShift() {
    CRect rect = GetBoundRect();
    m_fTrueDistanceTravelled = 0.0f;
    if (GetStatus() == 2 || (FlagsWord(this) & 0xE0)) {
        if (FlagsWord(this) & 0xE0)
            m_vecTurnSpeed = CVector();
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        RemoveAndAdd();
        return;
    }
    bool damp = false;
    if (m_nFlags.bHasHitWall) {
        if (GetType() == 3) {
            void* task = At<void*>(this, 0x6D8);
            if (task && (At<uint32>(task, 0x64) & 4) &&
                !(At<uint32>(task, 0x64) & 8))
                damp = true;
        }
        if (CWorld::bSecondShift)
            damp = true;
    }
    if (damp) {
        float f = std::pow(PHYSICAL_SHIFT_SPEED_DAMP,
                           CTimer::ms_fTimeStep);
        m_vecMoveSpeed *= f;
        m_vecTurnSpeed *= f;
    }
    CMatrix saved = *m_pMat;
    CVector savedPos = GetPos(this);
    ApplySpeed();
    m_pMat->Reorthogonalise();
    NextScanCode();
    if (GetType() == 2)
        m_nPhysicalFlags.bHalfSpeedCollision = 1;
    int32 left = SectorCoord(rect.left);
    int32 right = SectorCoord(rect.right);
    int32 bottom = SectorCoord(rect.bottom);
    int32 top = SectorCoord(rect.top);
    bool any = false;
    if (bottom <= top) {
        for (int32 y = bottom; y <= top; ++y)
            for (int32 x = left; x <= right; ++x)
                any = ProcessShiftSectorList(x, y) || any;
    }
    m_nPhysicalFlags.bHalfSpeedCollision = 0;
    auto finish = [this, &savedPos]() {
        m_nFlags.bIsStuck = 0;
        m_nFlags.bIsInSafePosition = 1;
        m_fTrueDistanceTravelled = Mag(GetPos(this) - savedPos);
        RemoveAndAdd();
    };
    if (!any && GetType() != 2) {
        finish();
        return;
    }
    NextScanCode();
    bool flag = false;
    for (int32 y = bottom; y <= top; ++y) {
        for (int32 x = left; x <= right; ++x) {
            if (ProcessCollisionSectorList(x, y)) {
                if (!CWorld::bSecondShift) {
                    *m_pMat = saved;
                    return;
                }
                flag = true;
            }
        }
    }
    if (flag) {
        *m_pMat = saved;
        return;
    }
    finish();
}

// 0x4E532C
bool CPhysical::TestCollision(bool applySpeed) {
    CMatrix saved = *m_pMat;
    bool savedUsesCollision = m_nFlags.bUsesCollision;
    m_nFlags.bUsesCollision = 0;
    FlagsWord(this) |= 0x11000;
    bool pedBit = false;
    if (GetType() == 3 && (At<uint64>(this, 0x58C) & 0x8000)) {
        At<uint64>(this, 0x58C) &= ~0x8000ull;
        pedBit = true;
    }
    if (applySpeed)
        ApplySpeed();
    bool result = CheckCollision();
    m_nFlags.bUsesCollision = savedUsesCollision;
    FlagsWord(this) &= ~0x11000u;
    *m_pMat = saved;
    if (pedBit)
        At<uint64>(this, 0x58C) |= 0x8000;
    return result;
}

namespace {
void AttachMassLogic(CPhysical* self, CEntity* entity) {
    if (self->m_nPhysicalFlags.bInfiniteMass) {
        self->m_nPhysicalFlags.bInfiniteMassFixed = 0;
    } else if (entity->GetType() >= 2 && entity->GetType() <= 4 &&
               static_cast<CPhysical*>(entity)
                   ->m_nPhysicalFlags.bInfiniteMass &&
               !self->m_nPhysicalFlags.bHangingPhysics &&
               self->GetType() == 4) {
        self->m_nPhysicalFlags.bInfiniteMass = 1;
        self->m_fMass = 99999.0f;
        self->m_fTurnMass = 99999.0f;
    }
}
} // namespace

// 0x4E9F00. Quirk: old attach reference is not cleaned up.
CEntity* CPhysical::AttachEntityToEntity(CEntity* entity,
                                         CVector posnOffset,
                                         CVector tiltOffset) {
    if (!entity)
        return nullptr;
    m_pAttachToEntity = entity;
    entity->RegisterReference(&m_pAttachToEntity);
    m_vecAttachPosnOffset = posnOffset;
    m_vecAttachTiltOffset =
        m_nPhysicalFlags.bHangingPhysics ? GetPos(this)
                                         : tiltOffset;
    m_AttachQuat.imag = CVector();
    m_AttachQuat.real = 0.0f;
    m_pNOCollisionVehicle = entity;
    AttachMassLogic(this, entity);
    PositionAttachedEntity();
    return entity;
}

// 0x4EAB18
CEntity* CPhysical::AttachEntityToEntity(CEntity* entity,
                                         CVector* posnOffset,
                                         RtQuat* quat) {
    if (!entity)
        return nullptr;
    m_pAttachToEntity = entity;
    entity->RegisterReference(&m_pAttachToEntity);
    CMatrix mat = EnsureMatrix(entity);
    if (GetType() == 4 && entity->m_nModelIndex == 530 &&
        At<void*>(entity, 0x8A0))
        mat.UpdateMatrix(RwFrameGetLTM(
            At<RwFrame*>(entity, 0x8A0)));
    if (posnOffset) {
        m_vecAttachPosnOffset = *posnOffset;
    } else {
        CVector diff = GetPos(this) -
                       CVector(mat.tx, mat.ty, mat.tz);
        m_vecAttachPosnOffset = CVector(
            Dot(diff, CVector(mat.xx, mat.yx, mat.zx)),
            Dot(diff, CVector(mat.xy, mat.yy, mat.zy)),
            Dot(diff, CVector(mat.xz, mat.yz, mat.zz)));
    }
    if (quat) {
        m_AttachQuat = *quat;
    } else {
        CMatrix inv = Invert(mat);
        CMatrix rel = inv * *m_pMat;
        RwMatrixTag rwTmp;
        rel.CopyToRwMatrix(&rwTmp);
        RtQuatConvertFromMatrix(&m_AttachQuat, &rwTmp);
    }
    AttachMassLogic(this, entity);
    if (m_nPhysicalFlags.bHangingPhysics)
        m_vecAttachTiltOffset = GetPos(this);
    m_pNOCollisionVehicle = entity;
    PositionAttachedEntity();
    return entity;
}

// 0x4EA028
void CPhysical::PositionAttachedEntity() {
    CEntity* attach = m_pAttachToEntity;
    if (!attach)
        return;
    CMatrix matAttach = EnsureMatrix(attach);
    if (attach->GetType() == 2 &&
        At<int32>(attach, 0x734) == 9) {
        static_cast<CBike*>(attach)->CalculateLeanMatrix();
        matAttach = At<CMatrix>(attach, 0x7B0);
    } else if (GetType() == 4 && attach->m_nModelIndex == 530 &&
               At<void*>(attach, 0x8A0)) {
        matAttach.UpdateMatrix(RwFrameGetLTM(
            At<RwFrame*>(attach, 0x8A0)));
    }
    CMatrix result;
    if (MagSqr(m_AttachQuat.imag) != 0.0f) {
        float x = m_AttachQuat.imag.x, y = m_AttachQuat.imag.y,
              z = m_AttachQuat.imag.z, w = m_AttachQuat.real;
        float k = 2.0f / (x * x + y * y + z * z + w * w);
        float xx = x * x * k, yy = y * y * k, zz = z * z * k;
        float xy = x * y * k, xz = x * z * k, yz = y * z * k;
        float wx = w * x * k, wy = w * y * k, wz = w * z * k;
        RwMatrixTag rw;
        rw.right.x = 1.0f - (yy + zz);
        rw.right.y = xy + wz;
        rw.right.z = xz - wy;
        rw.up.x = xy - wz;
        rw.up.y = 1.0f - (xx + zz);
        rw.up.z = yz + wx;
        rw.at.x = xz + wy;
        rw.at.y = yz - wx;
        rw.at.z = 1.0f - (xx + yy);
        rw.pos = RwV3d();
        rw.flags = 2;
        CMatrix tmp;
        tmp.UpdateMatrix(&rw);
        result = matAttach * tmp;
        CVector t = matAttach * m_vecAttachPosnOffset;
        result.SetTranslateOnly(t.x, t.y, t.z);
    } else if (m_nPhysicalFlags.bHangingPhysics) {
        result = *m_pMat;
    } else {
        CMatrix tmp;
        tmp.ResetOrientation();
        tmp.Rotate(m_vecAttachTiltOffset.x,
                   m_vecAttachTiltOffset.y,
                   m_vecAttachTiltOffset.z);
        result = matAttach * tmp;
        CVector t = CVector(matAttach.tx, matAttach.ty,
                            matAttach.tz) +
                    Multiply3x3(matAttach, m_vecAttachPosnOffset);
        result.tx = t.x;
        result.ty = t.y;
        result.tz = t.z;
    }
    SetMatrix(result);
    if (GetType() == 4) {
        if (EntityFlagsWord(this) & 0x40004)
            SetIsStatic(false);
        m_nNoOfStaticFrames = 0;
        m_nPhysicalFlags.bNeverGoStatic = 1;
    }
    bool trailer = attach->GetType() == 2 &&
                   (GetType() == 4 || GetType() == 2);
    if (!trailer) {
        if (m_nModelIndex == 363 && attach->GetType() == 4 &&
            !attach->m_nFlags.bUsesCollision) {
            SetIsStatic(false);
            m_nNoOfStaticFrames = 0;
            m_nPhysicalFlags.bNeverGoStatic = 0;
            if (m_nPhysicalFlags.bInfiniteMass) {
                m_vecMoveSpeed = CVector();
                m_vecTurnSpeed = CVector();
                m_nPhysicalFlags.bInfiniteMassFixed = 1;
            } else if (attach->GetType() == 2) {
                // TERAMATI 0x4EA324: copy gated on type 2
                // (unreachable here, attach is type 4).
                CPhysical* other =
                    static_cast<CPhysical*>(attach);
                m_vecMoveSpeed = other->m_vecMoveSpeed;
                m_vecTurnSpeed = other->m_vecTurnSpeed;
            }
            m_pAttachToEntity = nullptr;
            m_vecAttachPosnOffset = CVector();
            m_AttachQuat.imag = CVector();
            m_AttachQuat.real = 0.0f;
            m_pNOCollisionVehicle = nullptr;
            if (GetType() == 4)
                m_fElasticity =
                    At<float>(At<void*>(this, 0x1C4), 0xC);
            m_nFlags.bUsesCollision = 1;
            return;
        }
        goto speedSync;
    }
    {
        CPhysical* other = static_cast<CPhysical*>(attach);
        bool detach = false;
        if (attach->m_nModelIndex == 530) {
            if (At<uint16>(attach, 0xA88) == 0 &&
                At<uint16>(attach, 0xA8A) != 0)
                detach = true;
            else if (m_fDamageImpulseMagnitude > m_fMass * 0.1f &&
                     m_pDamageEntity &&
                     m_pDamageEntity->GetType() == 1)
                detach = true;
        } else if (attach->m_nModelIndex == 406) {
            if (At<uint16>(attach, 0xA88) != 0 &&
                At<uint16>(attach, 0xA88) !=
                    At<uint16>(attach, 0xA8A))
                detach = true;
            else if (m_fDamageImpulseMagnitude > 0.0f &&
                     m_pDamageEntity &&
                     m_pDamageEntity->GetType() == 1)
                detach = true;
        }
        if (!detach &&
            (attach->m_nModelIndex == 530 ||
             attach->m_nModelIndex == 406)) {
            if (other->m_fDamageImpulseMagnitude > 0.0f &&
                matAttach.zz < 0.1f)
                detach = true;
            else if (other->m_fDamageImpulseMagnitude > 1.0f &&
                     matAttach.zy > 0.87f)
                detach = true;
            else if (other->m_fDamageImpulseMagnitude > 500.0f &&
                     Dot(other->m_vecDamageNormal,
                         CVector(matAttach.xz, matAttach.yz,
                                 matAttach.zz)) < 0.7f &&
                     MagSqr(other->m_vecMoveSpeed) < 0.09f)
                detach = true;
        }
        if (detach) {
            SetIsStatic(false);
            m_nNoOfStaticFrames = 0;
            m_nPhysicalFlags.bNeverGoStatic = 0;
            if (m_nPhysicalFlags.bInfiniteMass) {
                m_vecMoveSpeed = CVector();
                m_vecTurnSpeed = CVector();
                m_nPhysicalFlags.bInfiniteMassFixed = 1;
            } else if (attach->GetType() == 2) {
                m_vecMoveSpeed = other->m_vecMoveSpeed;
                m_vecTurnSpeed = other->m_vecTurnSpeed;
            }
            m_pAttachToEntity = nullptr;
            m_vecAttachPosnOffset = CVector();
            m_AttachQuat.imag = CVector();
            m_AttachQuat.real = 0.0f;
            m_pNOCollisionVehicle = nullptr;
            if (GetType() == 4)
                m_fElasticity =
                    At<float>(At<void*>(this, 0x1C4), 0xC);
            if (m_nPhysicalFlags.bInfiniteMass)
                return;
            float r = static_cast<float>(std::rand()) *
                          4.6566129e-10f * 2.0f -
                      1.0f;
            EnsureMatrix(attach);
            EnsureMatrix(attach); // quirk: twice in original
            if (!m_nPhysicalFlags.bDoorPhysics &&
                !m_nPhysicalFlags.bHangingPhysics) {
                CVector vec = (CVector(matAttach.xx, matAttach.yx,
                                       matAttach.zx) +
                               CVector(matAttach.xy, matAttach.yy,
                                       matAttach.zy)) *
                              r;
                if (m_nPhysicalFlags.bPoolBallPhysics)
                    vec.z = 0.0f;
                m_vecMoveSpeed +=
                    vec * (m_fMass * 0.01f) / m_fMass;
            }
            if (At<uint16>(attach, 0xA88) >
                    At<uint16>(attach, 0xA8A) &&
                !m_nPhysicalFlags.bDoorPhysics &&
                !m_nPhysicalFlags.bHangingPhysics) {
                CVector vec = CVector(matAttach.xz, matAttach.yz,
                                      matAttach.zz);
                if (m_nPhysicalFlags.bPoolBallPhysics)
                    vec.z = 0.0f;
                m_vecMoveSpeed +=
                    vec * (m_fMass * 0.02f) / m_fMass;
            }
            return;
        }
        if (attach->m_nModelIndex != 530 &&
            attach->m_nModelIndex != 406 && GetType() == 2) {
            CMatrix& attachMat = EnsureMatrix(attach);
            if (std::fabs(attachMat.zx) > 0.707f ||
                std::fabs(attachMat.zy) > 0.707f) {
                DettachEntityFromEntity(0.0f, 0.0f, 1.0f, false);
                return;
            }
        }
    }
speedSync:
    if (!m_nPhysicalFlags.bHangingPhysics) {
        if (attach->GetType() == 4 || attach->GetType() == 2) {
            CPhysical* other = static_cast<CPhysical*>(attach);
            m_vecMoveSpeed =
                other->GetSpeed(GetPos(this) - GetPos(attach));
            m_vecTurnSpeed = other->m_vecTurnSpeed;
        }
        return;
    }
    {
        CVector diff = GetPos(this) - m_vecAttachTiltOffset;
        m_vecAttachTiltOffset = GetPos(this);
        float mag = Mag(diff);
        if (mag * mag > 4.0f)
            diff *= 2.0f / mag;
        CVector vel = diff / Max(CTimer::ms_fTimeStep, 1.0f);
        CVector delta = vel - m_vecMoveSpeed;
        m_vecMoveSpeed = vel;
        CVector force = delta * -m_fMass;
        CVector comW = Multiply3x3(*m_pMat, m_vecCOM);
        ApplyForce(force, comW, true);
        if ((attach->GetType() == 4 || attach->GetType() == 2) &&
            attach->m_nFlags.bUsesCollision) {
            CPhysical* other = static_cast<CPhysical*>(attach);
            if (!other->m_nPhysicalFlags.bInfiniteMass)
                other->ApplyForce(
                    -force, comW + GetPos(this) - GetPos(attach),
                    true);
        }
        auto headingOf = [](CEntity* e) {
            return e->m_pMat
                       ? std::atan2(-e->m_pMat->xy, e->m_pMat->yy)
                       : e->m_transform.m_heading;
        };
        float d = headingOf(attach) - headingOf(this);
        while (d > 3.1415927f)
            d -= 6.2831855f;
        while (d < -3.1415927f)
            d += 6.2831855f;
        d = Max(-0.5f, Min(0.5f, d));
        m_vecTurnSpeed.z += d * m_fMass * 1e-5f;
    }
}

// 0x4EAD74. Quirk: when ProcessColModels finds contact and
// pNOCollisionVehicle was not the attach entity, the disk
// count is not restored.
void CPhysical::DettachEntityFromEntity(float x, float y, float z,
                                        bool turn) {
    CEntity* attach = m_pAttachToEntity;
    if (attach && GetType() == 2 && attach->GetType() == 2) {
        CColModel& colModel = GetColModel();
        CCollisionData* data = colModel.m_pColData;
        if (data) {
            int8 savedDisks = data->m_nNoOfDisks;
            data->m_nNoOfDisks = 0;
            CMatrix& attachMat = EnsureMatrix(attach);
            int32 n = CCollision::ProcessColModels(
                *m_pMat, colModel, attachMat, attach->GetColModel(),
                CWorld::m_aTempColPts, nullptr, nullptr, false);
            if (n != 0) {
                m_pNOCollisionVehicle = attach;
                data->m_nNoOfDisks = savedDisks;
            } else if (m_pNOCollisionVehicle == attach) {
                m_pNOCollisionVehicle = nullptr;
            } else {
                data->m_nNoOfDisks = savedDisks;
            }
        } else if (m_pNOCollisionVehicle == attach) {
            m_pNOCollisionVehicle = nullptr;
        }
    } else {
        m_pNOCollisionVehicle = attach;
    }
    CMatrix tmp;
    tmp.ResetOrientation();
    tmp.RotateZ(y);
    tmp.RotateX(x);
    CMatrix& attachMat = EnsureMatrix(attach);
    // batch54 TERAMATI disasm orig 0x4EAEB0/0x4EAEC0/
    // 0x4EAECC: mat = attachMat; mat = mat * tmp
    // (operator= sebelum operator*), bukan copy-init
    // (A/B batch53 logdiff@4 orig operator=, rev -).
    CMatrix mat;
    mat = attachMat;
    mat = mat * tmp;
    CVector up(mat.xy, mat.yy, mat.zy);
    CWorld::Remove(this);
    SetIsStatic(false);
    m_nPhysicalFlags.bNeverGoStatic = 0;
    CWorld::Add(this);
    if (m_nPhysicalFlags.bInfiniteMass) {
        if (GetType() == 4 &&
            At<float>(At<void*>(this, 0x1C4), 0) < 99998.0f) {
            m_nPhysicalFlags.bInfiniteMass = 0;
            m_fMass = At<float>(At<void*>(this, 0x1C4), 0);
            m_fTurnMass = At<float>(At<void*>(this, 0x1C4), 4);
        } else {
            m_vecMoveSpeed = CVector();
            m_vecTurnSpeed = CVector();
            turn = false;
            m_nPhysicalFlags.bInfiniteMassFixed = 1;
        }
    }
    CVector impulseVec = up * z;
    if (!m_nPhysicalFlags.bInfiniteMass && attach &&
        attach->GetType() >= 2 && attach->GetType() <= 4) {
        m_vecMoveSpeed =
            static_cast<CPhysical*>(attach)->m_vecMoveSpeed +
            impulseVec;
    }
    // batch58 TERAMATI disasm orig 0x4EAFE0: ApplyTurnForce
    // hanya digerbang `turn` (yang sudah dibersihkan di
    // jalur infinite-mass-fixed di atas), bukan
    // bInfiniteMass/tipe attach. Rev lama menaruhnya di
    // dalam blok moveSpeed: batch57 dettach attach tipe1
    // orig memanggil ApplyTurnForce (log Multiply3x3 dari
    // dalamnya + moveSpeed.z berubah), rev tidak.
    if (turn)
        ApplyTurnForce(impulseVec, impulseVec * 0.5f);
    m_pAttachToEntity = nullptr;
    m_vecAttachPosnOffset = CVector();
    m_AttachQuat.imag = CVector();
    m_AttachQuat.real = 0.0f;
}

// 0x4EB070. Flag cleared is bit25 bNeverGoStatic (and
// 0xFDFFFFFF), not bCarriedByRope bit31 -- same correction
// at the PositionAttachedEntity set/clear sites above
// (orr 0x2000000 / and 0xFDFFFFFF, TERAMATI). Speeds are
// copied only from a type-2 attach entity (cmp #2 at
// 0x4EB0A8..0x4EB0B8; r11 entity attach diff @106
// orig=00 rev=40 was the unguarded copy from a type-1).
void CPhysical::DettachAutoAttachedEntity() {
    SetIsStatic(false);
    m_nNoOfStaticFrames = 0;
    m_nPhysicalFlags.bNeverGoStatic = 0;
    if (m_nPhysicalFlags.bInfiniteMass) {
        m_vecMoveSpeed = CVector();
        m_vecTurnSpeed = CVector();
        m_nPhysicalFlags.bInfiniteMassFixed = 1;
    } else if (m_pAttachToEntity->GetType() == 2) {
        CPhysical* other =
            static_cast<CPhysical*>(m_pAttachToEntity);
        m_vecMoveSpeed = other->m_vecMoveSpeed;
        m_vecTurnSpeed = other->m_vecTurnSpeed;
    }
    m_AttachQuat.real = 0.0f;
    m_pNOCollisionVehicle = nullptr;
    m_pAttachToEntity = nullptr;
    m_vecAttachPosnOffset = CVector();
    m_AttachQuat.imag = CVector();
    if (GetType() == 4)
        m_fElasticity = At<float>(At<void*>(this, 0x1C4), 0xC);
}

// 0x4E9D08
void CPhysical::PlacePhysicalRelativeToOtherPhysical(
    CPhysical* source, CPhysical* placed, CVector offset) {
    CVector pos = *source->m_pMat * offset +
                  source->m_vecMoveSpeed *
                      (CTimer::ms_fTimeStep * 0.9f);
    CWorld::Remove(placed);
    *placed->m_pMat = *source->m_pMat;
    SetPos(placed, pos);
    placed->m_vecMoveSpeed = source->m_vecMoveSpeed;
    if (placed->m_pRwObject) {
        RwMatrixTag* rwMat = reinterpret_cast<RwMatrixTag*>(
            At<char*>(placed->m_pRwObject, 8) + 0x20);
        if (placed->m_pMat)
            placed->m_pMat->UpdateRwMatrix(rwMat);
        else
            placed->m_transform.UpdateRwMatrix(rwMat);
        placed->UpdateRwFrame();
    }
    CWorld::Add(placed);
}
