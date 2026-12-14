#include "Cover.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses/constants TERAMATI from the
// arm64 disassembly unless marked otherwise. Foreign field
// offsets: CPlaceable m_transform +0x08, m_pMat +0x18 (matrix
// translation +0x30, zz +0x28); CEntity m_nModelIndex int16
// +0x32, m_nScanCode uint16 +0x48, m_iplIndex +0x4A, m_info
// (nType low 3 bits) +0x5A; CPhysical m_vecMoveSpeed +0x68;
// CVehicle flags byte +0x56E bit 2 (name BELUM TERBUKTI),
// m_baseVehicleType int32 +0x734; CBaseModelInfo m_num2dEffects
// uint8 +0x27, m_pColModel +0x30; CColModel box min +0x00, box
// max +0x0C, sphere centre +0x18, sphere radius +0x24;
// C2dEffect pos +0x00, type byte +0x0C, dir vector +0x10, usage
// byte +0x18 (cover-point effect, name INFERENSI); CPool storage
// +0x00, flag bytes +0x08 (bit 7 = free), size +0x10, vehicle
// stride 0xC68, object stride 0x220; CSector building list head
// +0x00, sector size 0x10, grid 120x120 of 50 units.
//
// Comparisons are written in the original branch form so NaN
// behaviour matches (e.g. a NaN speed does not prune a vehicle
// point, TERAMATI from b.ge/b.le/b.lt choices).

// Already reversed elsewhere (ledger status reversed).
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
bool ExtCanBeUsedToTakeCoverBehind(void* object)
    asm("_ZN7CObject26CanBeUsedToTakeCoverBehindEv");
CVector ExtGetBoundCentre(const void* entity)
    asm("_ZNK7CEntity14GetBoundCentreEv");
void ExtCleanUpOldReference(void* entity, void** slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtRegisterReference(void* entity, void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtClearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
void* ExtGet2dEffect(void* modelInfo, int32 index)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
CVector ExtMultiply3x3(const void* matrix, const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
CVector ExtMatrixMulVec(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector ExtCrossProduct(const CVector& a, const CVector& b)
    asm("_Z12CrossProductRK7CVectorS1_");

// Not yet reversed (ledger status unmapped).
void ExtPtrListFlush(void* list)
    asm("_ZN18CPtrListDoubleLink5FlushEv");
CVector ExtFindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");
void* ExtFindPlayerVehicle(int32 player, bool)
    asm("_Z17FindPlayerVehicleib");
bool ExtIsMemberOfList(void* list, void* item)
    asm("_ZN8CPtrList14IsMemberOfListEPv");
void* ExtNodeNew(std::size_t size)
    asm("_ZN18CPtrNodeDoubleLinknwEm");
void ExtNodeDelete(void* node)
    asm("_ZN18CPtrNodeDoubleLinkdlEPv");
void ExtPointListEmpty(void* list) asm("_ZN10CPointList5EmptyEv");
void ExtFindCoverPointsBehindBox(void* list, CVector threatPos,
                                 void* matrix,
                                 const CVector* sphereCentre,
                                 const CVector* boxMin,
                                 const CVector* boxMax, float)
    asm("_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList"
        "7CVectorP7CMatrixPKS2_S6_S6_f");

// Globals (addresses TERAMATI from nm).
extern uint32 gFrameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern void* gVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern void* gObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern uint8 gSectors[] asm("_ZN6CWorld11ms_aSectorsE");
extern uint16 gCurrentScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE");
extern void* gModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

constexpr float kTwoPi = 6.2831854820251465f;   // 0x40C90FDB
constexpr float kDirScale = 0.02454369328916073f; // 0x3CC90FDB

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

// CPlaceable::GetMatrix() inlined in the original.
void* EnsureMatrix(void* entity) {
    if (!At<void*>(entity, 0x18)) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<uint8*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
    }
    return At<void*>(entity, 0x18);
}

float Dist2D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
float Dist3D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void* ColModelOf(const void* entity) {
    void* modelInfo = gModelInfoPtrs[At<int16>(entity, 0x32)];
    return At<void*>(modelInfo, 0x30);
}
float BoundRadiusOf(const void* entity) {
    return At<float>(ColModelOf(entity), 0x24);
}

// Free a point the way the original does inline: type zeroed,
// count decremented, entity/peds left stale.
void FreePoint(CCoverPoint& point) {
    point.m_Type = 0;
    --CCover::m_NumPoints;
}
void FreePointForEntity(CCoverPoint& point, CEntity* entity) {
    if (entity)
        ExtCleanUpOldReference(
            entity, reinterpret_cast<void**>(&point.m_pEntity));
    point.m_Type = 0;
    point.m_pEntity = nullptr;
    --CCover::m_NumPoints;
}

struct ListNode {
    void* item;     // 0x00
    ListNode* next; // 0x08
    ListNode* prev; // 0x10 (double-link nodes only)
};

} // namespace

CCoverPoint CCover::m_aPoints[100];
int32 CCover::m_NumPoints;
CPtrListDoubleLink CCover::m_ListOfProcessedBuildings;
bool CCover::bRenderCoverPoints;
int32 CCover::LastTimeRecorded;
int32 CCover::SlowestTimeRecorded;

void CCover::Init() { // 0x5D55CC
    m_NumPoints = 0;
    ExtPtrListFlush(&m_ListOfProcessedBuildings);
    for (CCoverPoint& point : m_aPoints)
        point.m_Type = 0;
}

void CCover::Update() { // 0x5D5610
    for (CCoverPoint& point : m_aPoints) {
        bool remove = false;
        if (point.m_Type == 1) {
            void* entity = point.m_pEntity;
            if (!entity) {
                remove = true;
            } else {
                const void* matrix = EnsureMatrix(entity);
                if (At<float>(matrix, 0x28) < 0.9f)
                    remove = true;
            }
        } else if (point.m_Type == 3) {
            remove = point.m_pEntity == nullptr;
        } else if (point.m_Type == 2) {
            void* entity = point.m_pEntity;
            if (!entity) {
                remove = true;
            } else {
                const CVector& speed = At<CVector>(entity, 0x68);
                const float mag = std::sqrt(speed.x * speed.x +
                                            speed.y * speed.y +
                                            speed.z * speed.z);
                if (mag > 0.01f)
                    remove = true;
            }
        }
        if (remove)
            FreePoint(point);
    }

    const uint32 frame = gFrameCounter;
    if ((frame & 0x1F) == 26) {
        // Vehicle pool, newest slot first.
        void* pool = gVehiclePool;
        const int32 size = At<int32>(pool, 0x10);
        for (int32 i = size - 1; i >= 0; --i) {
            if (At<int8*>(pool, 0x8)[i] < 0)
                continue;
            uint8* vehicle = At<uint8*>(pool, 0x0) +
                             static_cast<std::size_t>(i) * 0xC68;
            if (!vehicle)
                continue;
            if (At<int32>(vehicle, 0x734) != 0)
                continue;
            const CVector& speed = At<CVector>(vehicle, 0x68);
            const float mag = std::sqrt(speed.x * speed.x +
                                        speed.y * speed.y +
                                        speed.z * speed.z);
            if (mag >= 0.005f)
                continue;
            if (!(At<uint8>(vehicle, 0x56E) & 0x4))
                continue;
            const CVector player = ExtFindPlayerCoors(-1);
            if (Dist2D(player, EntityPos(vehicle)) >= 25.0f)
                continue;
            AddCoverPoint(2, reinterpret_cast<CEntity*>(vehicle),
                          nullptr, 0, 0xFF);
        }
        return;
    }
    if ((frame & 0x1F) == 28) {
        // Object pool, newest slot first.
        void* pool = gObjectPool;
        const int32 size = At<int32>(pool, 0x10);
        for (int32 i = size - 1; i >= 0; --i) {
            if (At<int8*>(pool, 0x8)[i] < 0)
                continue;
            uint8* object = At<uint8*>(pool, 0x0) +
                            static_cast<std::size_t>(i) * 0x220;
            if (!object)
                continue;
            // No null check on the matrix in the original.
            const void* matrix = At<void*>(object, 0x18);
            if (At<float>(matrix, 0x28) <= 0.95f)
                continue;
            if (!ExtCanBeUsedToTakeCoverBehind(object))
                continue;
            const CVector player = ExtFindPlayerCoors(-1);
            if (Dist2D(player, EntityPos(object)) >= 25.0f)
                continue;
            AddCoverPoint(1, reinterpret_cast<CEntity*>(object),
                          nullptr, 0, 0xFF);
        }
        return;
    }
    if ((frame & 7) != 5)
        return;

    // Drop processed buildings that are now far away, with
    // their cover points.
    ListNode* node = static_cast<ListNode*>(
        m_ListOfProcessedBuildings.m_pHead);
    while (node) {
        CEntity* building = static_cast<CEntity*>(node->item);
        ListNode* next = node->next;
        const CVector centre = ExtGetBoundCentre(building);
        const CVector player = ExtFindPlayerCoors(-1);
        if (!(Dist3D(player, centre) <
              BoundRadiusOf(building) + 30.0f)) {
            for (CCoverPoint& point : m_aPoints) {
                if (point.m_Type != 0 &&
                    point.m_pEntity == building)
                    FreePointForEntity(point, building);
            }
            if (m_ListOfProcessedBuildings.m_pHead == node)
                m_ListOfProcessedBuildings.m_pHead = node->next;
            if (node->prev)
                node->prev->next = node->next;
            if (node->next)
                node->next->prev = node->prev;
            ExtNodeDelete(node);
        }
        node = next;
    }

    if (ExtFindPlayerVehicle(-1, false))
        return;

    // Four separate calls in the original (TERAMATI).
    const float playerX = ExtFindPlayerCoors(-1).x;
    const float yMinus = ExtFindPlayerCoors(-1).y - 30.0f;
    const float xPlus = ExtFindPlayerCoors(-1).x + 30.0f;
    const float yPlus = ExtFindPlayerCoors(-1).y + 30.0f;

    auto sectorLo = [](float v) {
        const int32 i = static_cast<int32>(v / 50.0f + 60.0f);
        return i < 0 ? 0 : i;
    };
    auto sectorHi = [](float v) {
        const int32 i = static_cast<int32>(v / 50.0f + 60.0f);
        return i < 119 ? i : 119;
    };
    const int32 xStart = sectorLo(playerX - 30.0f);
    const int32 xEnd = sectorHi(xPlus);
    const int32 yStart = sectorLo(yMinus);
    const int32 yEnd = sectorHi(yPlus);

    uint16 scanCode = gCurrentScanCode;
    if (scanCode == 0xFFFF) {
        ExtClearScanCodes();
        scanCode = 1;
    } else {
        ++scanCode;
    }
    gCurrentScanCode = scanCode;

    for (int32 sy = yStart; sy <= yEnd; ++sy) {
        for (int32 sx = xStart; sx <= xEnd; ++sx) {
            const int32 cx = sx < 119 ? sx : 119;
            const int32 cy = sy < 119 ? sy : 119;
            uint8* sector = gSectors + (cy * 120 + cx) * 0x10;
            ListNode* sectorNode = At<ListNode*>(sector, 0x0);
            while (sectorNode) {
                CEntity* building =
                    static_cast<CEntity*>(sectorNode->item);
                ListNode* next = sectorNode->next;
                if (At<uint16>(building, 0x48) != scanCode) {
                    At<uint16>(building, 0x48) = scanCode;
                    const CVector centre =
                        ExtGetBoundCentre(building);
                    const CVector player = ExtFindPlayerCoors(-1);
                    if (!(Dist3D(player, centre) >=
                          BoundRadiusOf(building) + 30.0f) &&
                        !ExtIsMemberOfList(
                            &m_ListOfProcessedBuildings, building)) {
                        FindCoverPointsForThisBuilding(
                            reinterpret_cast<CBuilding*>(building));
                        ListNode* added = static_cast<ListNode*>(
                            ExtNodeNew(0x18));
                        added->item = building;
                        added->next = static_cast<ListNode*>(
                            m_ListOfProcessedBuildings.m_pHead);
                        added->prev = nullptr;
                        if (added->next)
                            added->next->prev = added;
                        m_ListOfProcessedBuildings.m_pHead = added;
                    }
                }
                sectorNode = next;
            }
        }
    }
}

void CCover::AddCoverPoint(int32 type, CEntity* entity,
                           CVector* coors, int8 usage,
                           uint8 dir) { // 0x5D5C44
    const int32 numAtEntry = m_NumPoints;
    if (numAtEntry > 99)
        return;
    for (CCoverPoint& point : m_aPoints) {
        if (point.m_Type == type) {
            if (type == 3) {
                // No null check on coors in the original.
                if (coors->x == point.m_Coors.x &&
                    coors->y == point.m_Coors.y &&
                    coors->z == point.m_Coors.z)
                    return;
            } else if (type == 1 || type == 2) {
                if (point.m_pEntity == entity)
                    return;
            }
        }
        if (point.m_Type == 0)
            continue;
        // With neither coors nor entity the original compares
        // against uninitialised registers (TERAMATI); zero here.
        CVector newPos;
        if (coors)
            newPos = *coors;
        else if (entity)
            newPos = EntityPos(entity);
        const float dist = Dist3D(point.m_Coors, newPos);
        if (dist < 0.8f)
            return;
        if (dist >= 2.0f)
            continue;
        const int32 diff = (point.m_CoverDirection - dir) & 0xFF;
        if (static_cast<uint32>(diff - 0x20) > 0xBF)
            return;
    }
    CCoverPoint* slot = nullptr;
    for (CCoverPoint& point : m_aPoints) {
        if (point.m_Type == 0) {
            slot = &point;
            break;
        }
    }
    // The original scans unbounded and writes past the array
    // when m_NumPoints lies; bounded here (deviation, noted).
    if (!slot)
        return;
    slot->m_Type = static_cast<int8>(type);
    slot->m_CoverDirection = dir;
    slot->m_Usage = usage;
    slot->m_pPedsUsingThisCover[0] = nullptr;
    slot->m_pPedsUsingThisCover[1] = nullptr;
    slot->m_pEntity = entity;
    m_NumPoints = numAtEntry + 1;
    if (entity &&
        !((At<uint8>(entity, 0x5A) & 7) == 1 &&
          At<uint8>(entity, 0x4A) == 0)) {
        ExtRegisterReference(
            entity, reinterpret_cast<void**>(&slot->m_pEntity));
    }
    if (coors)
        slot->m_Coors = *coors;
}

bool CCover::ShouldThisBuildingHaveItsCoverPointsCreated(
    CBuilding* building) { // 0x5D5DF4
    const CVector centre = ExtGetBoundCentre(building);
    const CVector player = ExtFindPlayerCoors(-1);
    return Dist3D(player, centre) <
           BoundRadiusOf(building) + 30.0f;
}

void CCover::RemoveCoverPointsForThisEntity(
    CEntity* entity) { // 0x5D5E7C
    for (CCoverPoint& point : m_aPoints) {
        if (point.m_Type != 0 && point.m_pEntity == entity)
            FreePointForEntity(point, entity);
    }
}

void CCover::FindCoverPointsForThisBuilding(
    CBuilding* building) { // 0x5D5F04
    void* modelInfo = gModelInfoPtrs[At<int16>(building, 0x32)];
    const uint8 count = At<uint8>(modelInfo, 0x27);
    for (int32 i = 0; i < count; ++i) {
        void* effect = ExtGet2dEffect(modelInfo, i);
        if (At<uint8>(effect, 0xC) != 9)
            continue;
        CVector dirVec = At<CVector>(effect, 0x10);
        dirVec.z = 0.0f;
        void* matrix = EnsureMatrix(building);
        const CVector rotated = ExtMultiply3x3(matrix, dirVec);
        float angle = std::atan2(-rotated.x, rotated.y);
        if (!(angle > 0.0f))
            angle += kTwoPi;
        const uint8 dir = static_cast<uint8>(
            static_cast<int32>(angle * 255.0f / kTwoPi));
        // GetMatrix again, as in the original.
        matrix = EnsureMatrix(building);
        CVector pos =
            ExtMatrixMulVec(matrix, At<CVector>(effect, 0x0));
        AddCoverPoint(3, reinterpret_cast<CEntity*>(building),
                      &pos, static_cast<int8>(At<uint8>(effect, 0x18)),
                      dir);
    }
}

uint8 CCover::FindDirFromVector(CVector vec) { // 0x5D603C
    float angle = std::atan2(-vec.x, vec.y);
    if (!(angle > 0.0f))
        angle += kTwoPi;
    return static_cast<uint8>(
        static_cast<int32>(angle * 255.0f / kTwoPi));
}

CVector CCover::FindVectorFromFirstToMissingVertex(
    CColTriangle* triangle, int32* pair,
    CVector* vertices) { // 0x5D607C
    const int32* index = reinterpret_cast<const int32*>(triangle);
    int32 missing = index[0];
    if (missing == pair[0] || missing == pair[1]) {
        missing = index[1];
        if (missing == pair[0] || missing == pair[1])
            missing = index[2];
    }
    const CVector& from = vertices[pair[0]];
    const CVector& to = vertices[missing];
    return CVector(to.x - from.x, to.y - from.y, to.z - from.z);
}

float CCover::CalculateHorizontalSize(
    CColTriangle* triangle, CVector* vertices) { // 0x5D60E0
    const int32* index = reinterpret_cast<const int32*>(triangle);
    const CVector& a = vertices[index[0]];
    const CVector& b = vertices[index[1]];
    const CVector& c = vertices[index[2]];
    const float dx = std::fmax(std::fmax(a.x, b.x), c.x) -
                     std::fmin(std::fmin(a.x, b.x), c.x);
    const float dy = std::fmax(std::fmax(a.y, b.y), c.y) -
                     std::fmin(std::fmin(a.y, b.y), c.y);
    return std::sqrt(dx * dx + dy * dy);
}

void CCover::Find2HighestPoints(CColTriangle* triangle,
                                CVector* vertices, int32& out1,
                                int32& out2) { // 0x5D613C
    // Branch tree transcribed as-is (tie behaviour included).
    const int32* index = reinterpret_cast<const int32*>(triangle);
    const float z0 = vertices[index[0]].z;
    const float z1 = vertices[index[1]].z;
    const float z2 = vertices[index[2]].z;
    if (z0 < z1 && z0 < z2) {
        out1 = index[1];
        out2 = index[2];
        return;
    }
    if (z1 >= z0 || z1 >= z2) {
        out1 = index[0];
        out2 = index[1];
        return;
    }
    out1 = index[0];
    out2 = index[2];
}

bool CCover::DoLineCheckWithinObject(
    CColTriangle* triangles, int32 count, CVector* vertices,
    CVector* normals, CVector start, CVector end) { // 0x5D61C4
    for (int32 i = 0; i < count; ++i) {
        const int32* index =
            reinterpret_cast<const int32*>(triangles) + i * 4;
        const CVector& v0 = vertices[index[0]];
        const CVector& v1 = vertices[index[1]];
        const CVector& v2 = vertices[index[2]];
        const CVector& normal = normals[i];
        auto dot = [](const CVector& a, const CVector& b) {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        };
        const CVector startRel(start.x - v0.x, start.y - v0.y,
                               start.z - v0.z);
        const CVector endRel(end.x - v0.x, end.y - v0.y,
                             end.z - v0.z);
        const float dStart = dot(startRel, normal);
        const float dEnd = dot(endRel, normal);
        if (dStart * dEnd >= 0.0f)
            continue;
        const float t = std::fabs(dStart) /
                        (std::fabs(dStart) + std::fabs(dEnd));
        const float u = 1.0f - t;
        const CVector hit(end.x * t + start.x * u,
                          end.y * t + start.y * u,
                          end.z * t + start.z * u);
        auto edgeDot = [&](const CVector& from,
                           const CVector& to) {
            const CVector a(hit.x - from.x, hit.y - from.y,
                            hit.z - from.z);
            const CVector b(to.x - from.x, to.y - from.y,
                            to.z - from.z);
            return dot(ExtCrossProduct(a, b), normal);
        };
        const float d1 = edgeDot(v0, v1);
        if (d1 * edgeDot(v1, v2) <= 0.0f)
            continue;
        if (d1 * edgeDot(v2, v0) > 0.0f)
            return true;
    }
    return false;
}

CCoverPoint* CCover::FindAndReserveCoverPoint(
    CPed* ped, CVector& threatPos, bool checkThreat) { // 0x5D6474
    float bestDist = 99999.8984375f; // 0x47C34FF3
    int32 bestIndex = -1;
    // Stale across iterations for unknown types, as in the
    // original registers; zero on the first (deviation, noted).
    CVector coverPos;
    for (int32 i = 0; i < 100; ++i) {
        CCoverPoint& point = m_aPoints[i];
        const int32 type = point.m_Type;
        if (type >= 1 && type <= 3 && !point.m_pEntity) {
            FreePoint(point);
            continue;
        }
        if (type == 0)
            continue;
        if (type == 2) {
            // CanAccomodateAnotherPed inlined, quirk included.
            if (point.m_pPedsUsingThisCover[0] &&
                !point.m_pPedsUsingThisCover[1])
                continue;
        } else if (point.m_pPedsUsingThisCover[0]) {
            continue;
        }
        if (type == 1 || type == 2)
            coverPos = EntityPos(point.m_pEntity);
        else if (type == 3)
            coverPos = point.m_Coors;
        if (type == 3) {
            const float angle = point.m_CoverDirection * kDirScale;
            const float s = std::sin(angle);
            const float c = std::cos(angle);
            const float dot = s * (threatPos.x - coverPos.x) -
                              c * (threatPos.y - coverPos.y);
            if (dot <= 0.0f)
                continue;
        }
        const CVector& pedPos = EntityPos(ped);
        if (std::fabs(pedPos.z - coverPos.z) >= 4.0f)
            continue;
        const float dist = Dist2D(pedPos, coverPos);
        if (dist >= 15.0f)
            continue;
        if (checkThreat) {
            if (dist < bestDist &&
                Dist2D(coverPos, threatPos) <
                    Dist2D(pedPos, threatPos) + 4.0f) {
                bestDist = dist;
                bestIndex = i;
            }
        } else if (dist < bestDist) {
            bestDist = dist;
            bestIndex = i;
        }
    }
    if (bestIndex < 0)
        return nullptr;
    CCoverPoint& point = m_aPoints[bestIndex];
    // ReserveCoverPointForPed inlined.
    for (CPed*& slot : point.m_pPedsUsingThisCover) {
        if (slot == ped)
            return &point;
        if (!slot) {
            slot = ped;
            ExtRegisterReference(
                ped, reinterpret_cast<void**>(&slot));
            return &point;
        }
    }
    return &point;
}

void CCover::RemoveCoverPointIfEntityLost(
    CCoverPoint* point) { // 0x5D6734
    const int32 type = point->m_Type;
    if (type >= 1 && type <= 3 && !point->m_pEntity)
        FreePoint(*point);
}

CVector CCover::FindVectorFromDir(uint8 dir) { // 0x5D67B4
    const float angle = dir * kDirScale;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return CVector(-s, c, 0.0f);
}

bool CCover::FindCoordinatesCoverPoint(
    CCoverPoint* point, CPed* ped, CVector& threatPos,
    CVector& out) { // 0x5D6840
    if (point->m_pPedsUsingThisCover[0] != ped &&
        point->m_pPedsUsingThisCover[1] != ped)
        return false;
    if (point->m_Type == 3) {
        out = point->m_Coors;
        return true;
    }
    if (point->m_Type == 2) {
        void* entity = point->m_pEntity;
        if (!entity)
            return false;
        // CPointList layout (DWARF, size 0x13C): count, points,
        // claimed flags. The original calls Empty() on raw
        // stack; zero-init here is unobservable past Empty().
        struct PointListLayout {
            int32 m_nPoints;
            CVector m_aPoints[24];
            bool m_aPointHasBeenClaimed[24];
        };
        static_assert(sizeof(PointListLayout) == 0x13C,
                      "CPointList size mismatch");
        PointListLayout list{};
        ExtPointListEmpty(&list);
        void* colModel = ColModelOf(entity);
        ExtFindCoverPointsBehindBox(
            &list, threatPos, At<void*>(entity, 0x18),
            &At<CVector>(colModel, 0x18),
            &At<CVector>(colModel, 0x0),
            &At<CVector>(colModel, 0xC), 1000000.0f);
        if (list.m_nPoints != 2)
            return false;
        const CVector& pedPos = EntityPos(ped);
        const float d0 = Dist2D(list.m_aPoints[0], pedPos);
        const float d1 = Dist2D(list.m_aPoints[1], pedPos);
        out = d0 < d1 ? list.m_aPoints[0] : list.m_aPoints[1];
        return true;
    }
    if (point->m_Type == 1) {
        void* entity = point->m_pEntity;
        if (!entity)
            return false;
        const CVector entityPos = EntityPos(entity);
        CVector dir(threatPos.x - entityPos.x,
                    threatPos.y - entityPos.y, 0.0f);
        void* colModel = ColModelOf(entity);
        const CVector& boxMax = At<CVector>(colModel, 0xC);
        const float radius =
            std::fmax(boxMax.x, boxMax.y) + 0.4f;
        dir.Normalise();
        out = CVector(entityPos.x - radius * dir.x,
                      entityPos.y - radius * dir.y,
                      entityPos.z - radius * dir.z);
        return true;
    }
    return false;
}

bool CCover::DoesCoverPointStillProvideCover(
    CCoverPoint* point, CVector threatPos) { // 0x5D6A5C
    if (!point)
        return false;
    const int32 type = point->m_Type;
    if (type >= 1 && type <= 3 && !point->m_pEntity) {
        FreePoint(*point);
        return false;
    }
    if (type == 0)
        return false;
    if (type == 3) {
        const float angle = point->m_CoverDirection * kDirScale;
        const float s = std::sin(angle);
        const float c = std::cos(angle);
        const float dot =
            s * (threatPos.x - point->m_Coors.x) -
            c * (threatPos.y - point->m_Coors.y);
        return dot > 0.0f;
    }
    return true;
}
