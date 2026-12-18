#include "Formation.h"

#include "../Core/Pools.h"
#include "../Maths/Maths.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Foreign
// field offsets: CPlaceable m_pMat +0x18 (matrix translation
// +0x30, zz +0x28), inline pos +0x08; CEntity m_nModelIndex
// int16 +0x32; CPed heading float +0x6C4 (exact field name
// BELUM TERBUKTI); CPhysical m_vecMoveSpeed +0x68; CVehicle
// base vehicle type int32 +0x734 (name INFERENSI, 0 = car);
// CBaseModelInfo m_pColModel +0x30; CColModel box min +0x00,
// box max +0x0C, sphere centre +0x18; CPool storage +0x00,
// flag bytes +0x08 (bit 7 = free), size +0x10, vehicle
// stride 0xC68, object stride 0x220.
//
// Comparisons are written in the original branch form so
// NaN behaviour matches (e.g. a NaN distance is taken as
// the new best in FindNearestAvailableDestination, whose
// original skips only on b.ge, TERAMATI).
//
// Already reversed elsewhere (ledger status reversed):
// CVector::Normalise and operator*(CMatrix, CVector) are
// called directly; CObject::CanBeUsedToTakeCoverBehind via
// the asm label below (its Bool8 result is tested by bit 0
// only in the original, TERAMATI). CModelInfo::
// ms_modelInfoPtrs is reached by asm label because
// ModelInfo/ModelInfo.h cannot be included with
// Core/Pools.h (documented conflict there).

uint8 ExtCanBeUsedToTakeCoverBehind(void* object)
    asm("_ZN7CObject26CanBeUsedToTakeCoverBehindEv");
extern void* gModelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

CPointList CFormation::m_Destinations;
CPedList CFormation::m_DestinationPeds;
CPedList CFormation::m_Peds;
int32 CFormation::m_aPedLinkToDestinations[8];
int32 CFormation::m_aFinalPedLinkToDestinations[8];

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

// Link arrays are indexed past their 8 entries by several
// original loops (TERAMATI); go through raw bytes so the
// access reads/writes the adjacent memory as the original
// does instead of inviting bounds-based optimisation.
int32& LinkAt(int32* base, int32 index) {
    return *reinterpret_cast<int32*>(
        reinterpret_cast<uint8*>(base) + index * 4);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

void* ColModelOf(const void* entity) {
    const int16 modelIndex = At<int16>(entity, 0x32);
    void* modelInfo = gModelInfoPtrs[modelIndex];
    return At<void*>(modelInfo, 0x30);
}

// CPointList::Empty inlined at every formation.cpp call
// site (formation.cpp:228/231): count and claimed flags
// zeroed, points left stale.
void EmptyPointList(CPointList& list) {
    list.m_nPoints = 0;
    std::memset(list.m_aPointHasBeenClaimed, 0,
                sizeof(list.m_aPointHasBeenClaimed));
}

// CPointList::AddPoint inlined (formation.cpp:243/245):
// silently dropped once 24 points are stored. Returns
// whether the point was stored (one caller re-reads its
// loop bound only then, TERAMATI).
bool AddPoint(CPointList& list, const CVector& point) {
    if (list.m_nPoints > 23)
        return false;
    list.m_aPoints[list.m_nPoints] = point;
    ++list.m_nPoints;
    return true;
}

float Magnitude(float dx, float dy, float dz) {
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
float Dist2D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Point slot read/written by raw offset: Distribute-
// Destinations indexes its local list by ped index even
// past the 24-point cap, reading the claimed bytes (and
// beyond) as floats (quirk TERAMATI).
CVector RawPoint(const CPointList& list, int32 index) {
    const float* slot = reinterpret_cast<const float*>(
        reinterpret_cast<const uint8*>(&list) + 4 + index * 12);
    return CVector(slot[0], slot[1], slot[2]);
}
void SetRawPoint(CPointList& list, int32 index,
                 const CVector& point) {
    float* slot = reinterpret_cast<float*>(
        reinterpret_cast<uint8*>(&list) + 4 + index * 12);
    slot[0] = point.x;
    slot[1] = point.y;
    slot[2] = point.z;
}

constexpr float kPi = 3.1415927410125732f;       // 0x40490FDB
constexpr float kTwoPi = 6.2831854820251465f;    // 0x40C90FDB
constexpr float kHalfPi = 1.5707963705062866f;   // 0x3FC90FDB
constexpr float kNoDestination = 10000000.0f;    // 0x4B189680
constexpr float kBestTotalInit = 999999.875f;    // rodata
                                                 // 0x739174

} // namespace

void CFormation::GenerateGatherDestinations(CPedList* pedList,
                                            CPed* leader) {
    EmptyPointList(m_Destinations);
    int32 count = pedList->m_nMembers;
    // Read before the count check: a null leader faults
    // even when there is nothing to generate (TERAMATI).
    const float heading = At<float>(leader, 0x6C4);
    float radius;
    if (static_cast<uint32>(count - 1) < 4) {
        static const float kRadii[4] = {1.25f, 1.5f, 1.75f,
                                        2.125f}; // 0x760FE8
        radius = kRadii[count - 1];
    } else if (count <= 0) {
        return;
    } else {
        radius = 2.5f;
    }
    for (int32 i = 0; i < count; ++i) {
        float angle;
        if (count < 2) {
            angle = heading + kHalfPi;
        } else {
            const float fraction =
                static_cast<float>(i) /
                static_cast<float>(count);
            angle = kPi / static_cast<float>(count) +
                    (heading - fraction * kTwoPi);
        }
        const CVector& pos = EntityPos(leader);
        const CVector point(
            pos.x + radius * ::sinf(angle),
            pos.y + radius * ::cosf(angle), pos.z + 0.0f);
        // The loop bound is re-read only when a point was
        // actually stored (TERAMATI).
        if (AddPoint(m_Destinations, point))
            count = pedList->m_nMembers;
    }
}

void CFormation::GenerateGatherDestinations_AroundCar(
    CPedList* pedList, CVehicle* vehicle) {
    void* colModel = ColModelOf(vehicle);
    const float halfWidth = At<float>(colModel, 0xC) + 1.5f;
    const float length =
        At<float>(colModel, 0x10) - At<float>(colModel, 0x4);
    void* matrix = At<void*>(vehicle, 0x18);
    CVector right = At<CVector>(matrix, 0x0);
    right.Normalise();
    matrix = At<void*>(vehicle, 0x18);
    CVector forward = At<CVector>(matrix, 0x10);
    forward.Normalise();

    EmptyPointList(m_Destinations);
    const int32 count = pedList->m_nMembers;
    const int32 half1 = count / 2;
    const int32 half2 = count - half1;
    if (count > 1) {
        for (int32 i = 0; i < half1; ++i) {
            const CVector& pos = EntityPos(vehicle);
            CVector point(pos.x - halfWidth * right.x,
                          pos.y - halfWidth * right.y,
                          pos.z - halfWidth * right.z);
            if (count >= 2) {
                const float factor =
                    0.5f - static_cast<float>(i) /
                               static_cast<float>(half1);
                point.x += factor * (length * forward.x);
                point.y += factor * (length * forward.y);
                point.z += factor * (length * forward.z);
            }
            AddPoint(m_Destinations, point);
        }
    }
    if (half2 >= 1) {
        for (int32 i = 0; i < half2; ++i) {
            const CVector& pos = EntityPos(vehicle);
            const float factor =
                0.5f - static_cast<float>(i) /
                           static_cast<float>(half2);
            const CVector point(
                pos.x + halfWidth * right.x +
                    factor * (length * forward.x),
                pos.y + halfWidth * right.y +
                    factor * (length * forward.y),
                pos.z + halfWidth * right.z +
                    factor * (length * forward.z));
            AddPoint(m_Destinations, point);
        }
    }
}

int32 CFormation::FindNearestAvailableDestination(CVector pos,
                                                  float& dist) {
    int32 best = -1;
    float bestDist = kNoDestination;
    const int32 count = m_Destinations.m_nPoints;
    if (count >= 1) {
        const uint8* claimed = reinterpret_cast<const uint8*>(
            m_Destinations.m_aPointHasBeenClaimed);
        for (int32 i = 0; i < count; ++i) {
            if (claimed[i] != 0)
                continue;
            const CVector& point = m_Destinations.m_aPoints[i];
            const float d = Magnitude(point.x - pos.x,
                                      point.y - pos.y,
                                      point.z - pos.z);
            if (!(d >= bestDist)) {
                best = i;
                bestDist = d;
            }
        }
    }
    // Added, not assigned (quirk TERAMATI): callers pass a
    // running total, or 0 for a plain distance.
    dist += bestDist;
    return best;
}

void CFormation::DistributeDestinations(CPedList* pedList) {
    // RawPoint/SetRawPoint index past the 24-point cap by ped
    // index (quirk); pad so i <= 31 stays inside the allocation.
    struct PaddedPointList { CPointList list; float pad[18]; };
    PaddedPointList pedPositionsBuf{};
    CPointList& pedPositions = pedPositionsBuf.list;
    EmptyPointList(pedPositions);
    std::memcpy(&m_Peds, pedList, sizeof(CPedList));
    const int32 nPeds = m_Peds.m_nMembers;
    if (nPeds == 0)
        return;
    const int32 nDest = m_Destinations.m_nPoints;

    CVector sumDest(0.0f, 0.0f, 0.0f);
    if (nDest >= 1) {
        for (int32 i = 0; i < nDest; ++i) {
            const CVector& point = m_Destinations.m_aPoints[i];
            sumDest.x += point.x;
            sumDest.y += point.y;
            sumDest.z += point.z;
        }
    }
    const float invDest = 1.0f / static_cast<float>(nDest);

    CVector sumPed(0.0f, 0.0f, 0.0f);
    if (nPeds >= 1) {
        for (int32 i = 0; i < nPeds; ++i) {
            AddPoint(pedPositions,
                     EntityPos(m_Peds.m_aMembers[i]));
            // Slot i is summed even when AddPoint dropped
            // it past the cap (quirk TERAMATI).
            const CVector slot = RawPoint(pedPositions, i);
            sumPed.x += slot.x;
            sumPed.y += slot.y;
            sumPed.z += slot.z;
        }
    }
    const CVector avgDest(sumDest.x * invDest,
                          sumDest.y * invDest,
                          sumDest.z * invDest);

    float sumDestDist = 0.0f;
    if (nDest >= 1) {
        for (int32 i = 0; i < nDest; ++i) {
            const CVector& point = m_Destinations.m_aPoints[i];
            sumDestDist += Magnitude(point.x - avgDest.x,
                                     point.y - avgDest.y,
                                     point.z - avgDest.z);
        }
    }
    if (nPeds < 1)
        return;
    const float avgDestDist =
        sumDestDist / static_cast<float>(nDest);
    const float invPeds = 1.0f / static_cast<float>(nPeds);
    const CVector avgPed(sumPed.x * invPeds,
                         sumPed.y * invPeds,
                         sumPed.z * invPeds);

    float sumPedDist = 0.0f;
    for (int32 i = 0; i < nPeds; ++i) {
        const CVector slot = RawPoint(pedPositions, i);
        sumPedDist += Magnitude(slot.x - avgPed.x,
                                slot.y - avgPed.y,
                                slot.z - avgPed.z);
    }
    const float avgPedDist =
        sumPedDist / static_cast<float>(nPeds);
    const float scale = std::fmax(avgDestDist, 1.0f) /
                        std::fmax(avgPedDist, 1.0f);
    for (int32 i = 0; i < nPeds; ++i) {
        const CVector slot = RawPoint(pedPositions, i);
        SetRawPoint(pedPositions, i,
                    CVector(scale * (slot.x - avgPed.x) +
                                avgDest.x,
                            scale * (slot.y - avgPed.y) +
                                avgDest.y,
                            scale * (slot.z - avgPed.z) +
                                avgDest.z));
    }

    // The outer loop repeats the identical greedy pass
    // nPeds times; only the first can improve on the
    // initial best total (quirk TERAMATI — no rotation of
    // the starting ped is applied anywhere).
    float bestTotal = kBestTotalInit;
    for (int32 outer = 0; outer < nPeds; ++outer) {
        // Only links 0..6 are reset; link 7 keeps its
        // previous value (quirk TERAMATI).
        for (int32 i = 0; i < 7; ++i)
            m_aPedLinkToDestinations[i] = -1;
        std::memset(m_Destinations.m_aPointHasBeenClaimed, 0,
                    sizeof(m_Destinations
                               .m_aPointHasBeenClaimed));
        float total = 0.0f;
        for (int32 i = 0; i < nPeds; ++i) {
            // FindNearestAvailableDestination inlined.
            const CVector pos = RawPoint(pedPositions, i);
            int32 best = -1;
            float bestDist = kNoDestination;
            if (nDest >= 1) {
                const uint8* claimed =
                    reinterpret_cast<const uint8*>(
                        m_Destinations.m_aPointHasBeenClaimed);
                for (int32 d = 0; d < nDest; ++d) {
                    if (claimed[d] != 0)
                        continue;
                    const CVector& point =
                        m_Destinations.m_aPoints[d];
                    const float dist =
                        Magnitude(point.x - pos.x,
                                  point.y - pos.y,
                                  point.z - pos.z);
                    if (!(dist >= bestDist)) {
                        best = d;
                        bestDist = dist;
                    }
                }
            }
            total += bestDist;
            LinkAt(m_aPedLinkToDestinations, i) = best;
            // Claimed unconditionally: with best == -1 this
            // writes 1 over the last byte of
            // m_aPoints[23].z (quirk TERAMATI).
            reinterpret_cast<uint8*>(&m_Destinations)[0x124 +
                                                      best] = 1;
        }
        if (!(total >= bestTotal)) {
            std::memcpy(m_aFinalPedLinkToDestinations,
                        m_aPedLinkToDestinations,
                        static_cast<std::size_t>(nPeds) * 4);
            bestTotal = total;
        }
    }
}

void CFormation::DistributeDestinations_CoverPoints(
    CPedList* pedList, CVector threatPos) {
    std::memcpy(&m_Peds, pedList, sizeof(CPedList));
    const int32 nPeds = m_Peds.m_nMembers;
    if (nPeds == 0)
        return;
    for (int32 i = 0; i < 8; ++i)
        m_aFinalPedLinkToDestinations[i] = -1;
    const int32 nDest = m_Destinations.m_nPoints;
    if (nDest < 1)
        return;
    for (int32 d = 0; d < nDest; ++d) {
        const CVector& dest = m_Destinations.m_aPoints[d];
        const float distDestThreat = Dist2D(dest, threatPos);
        float bestScore = 0.4f;
        int32 bestPed = -1;
        if (nPeds >= 1) {
            for (int32 j = 0; j < nPeds; ++j) {
                if (LinkAt(m_aFinalPedLinkToDestinations, j) >= 0)
                    continue;
                const CVector& pedPos =
                    EntityPos(m_Peds.m_aMembers[j]);
                const float distPedThreat =
                    Dist2D(pedPos, threatPos);
                if (distDestThreat > distPedThreat + 1.0f)
                    continue;
                const float distPedDest = Dist2D(pedPos, dest);
                const float score =
                    1.0f - ((distDestThreat + distPedDest) -
                            distPedThreat) /
                               distPedThreat;
                if (score > bestScore) {
                    bestScore = std::fmax(score, bestScore);
                    bestPed = j;
                }
            }
        }
        if (bestPed >= 0)
            LinkAt(m_aFinalPedLinkToDestinations, bestPed) = d;
    }
}

void CFormation::DistributeDestinations_PedsToAttack(
    CPedList* pedList) {
    std::memcpy(&m_Peds, pedList, sizeof(CPedList));
    if (m_Peds.m_nMembers == 0)
        return;
    for (int32 i = 0; i < 8; ++i)
        m_aFinalPedLinkToDestinations[i] = -1;
    const int32 nTargets = m_DestinationPeds.m_nMembers;
    int32 nPeds = pedList->m_nMembers;
    // fcvtps (round toward +inf) of the float quotient,
    // saturating like the instruction (TERAMATI).
    const float quotient = static_cast<float>(nPeds) /
                           static_cast<float>(nTargets);
    int32 perTarget;
    if (std::isnan(quotient))
        perTarget = 0;
    else if (quotient >=
             static_cast<float>(
                 std::numeric_limits<int32>::max()))
        perTarget = std::numeric_limits<int32>::max();
    else if (quotient <=
             static_cast<float>(
                 std::numeric_limits<int32>::min()))
        perTarget = std::numeric_limits<int32>::min();
    else
        perTarget = static_cast<int32>(std::ceil(quotient));
    if (perTarget <= 2)
        perTarget = 2;
    // 30 slots on the original stack; more targets write
    // past it (TERAMATI, not reproduced safely here).
    int32 counts[30];
    if (nTargets >= 1) {
        for (int32 i = 0; i < nTargets; ++i)
            counts[i] = perTarget;
    }
    if (nPeds < 1)
        return;
    for (int32 iter = 0; iter < nPeds; ++iter) {
        float bestDist = kBestTotalInit;
        // The original leaves bestPed/bestTarget in
        // uninitialised registers when no pair qualifies
        // and still writes through them (TERAMATI); that
        // case is undefined there, so it is guarded here
        // (BELUM TERBUKTI what a device build would do).
        int32 bestPed = -1;
        int32 bestTarget = -1;
        for (int32 j = 0; j < nPeds; ++j) {
            if (LinkAt(m_aFinalPedLinkToDestinations, j) >= 0 ||
                nTargets < 1)
                continue;
            for (int32 k = 0; k < nTargets; ++k) {
                if (counts[k] < 1)
                    continue;
                const CVector& pedPos =
                    EntityPos(pedList->m_aMembers[j]);
                const CVector& targetPos =
                    EntityPos(m_DestinationPeds.m_aMembers[k]);
                const float dist = Dist2D(pedPos, targetPos);
                if (dist < bestDist) {
                    bestDist = std::fmin(dist, bestDist);
                    bestPed = j;
                    bestTarget = k;
                }
            }
        }
        if (bestPed >= 0) {
            LinkAt(m_aFinalPedLinkToDestinations, bestPed) =
                bestTarget;
            counts[bestTarget] -= 1;
        }
        nPeds = pedList->m_nMembers;
    }
}

void CFormation::ReturnTargetPedForPed(CPed* ped, CPed** out) {
    const int32 count = m_Peds.m_nMembers;
    if (count < 1)
        return;
    for (int32 i = 0; i < count; ++i) {
        if (m_Peds.m_aMembers[i] != ped)
            continue;
        const int32 link =
            LinkAt(m_aFinalPedLinkToDestinations, i);
        if (link < 0)
            continue;
        *out = m_DestinationPeds.m_aMembers[link];
        return;
    }
}

bool CFormation::ReturnDestinationForPed(CPed* ped,
                                         CVector& out) {
    // Fixed 24 entries regardless of m_Peds.m_nMembers,
    // reading final links past the 8-entry array when a
    // late slot matches (quirk TERAMATI).
    for (int32 i = 0; i < 24; ++i) {
        if (m_Peds.m_aMembers[i] != ped)
            continue;
        const int32 link =
            LinkAt(m_aFinalPedLinkToDestinations, i);
        if (link < 0)
            continue;
        out = m_Destinations.m_aPoints[link];
        return true;
    }
    return false;
}

void CFormation::FindCoverPoints(CVector threatPos,
                                 float radius) {
    EmptyPointList(m_Destinations);

    CVehiclePool* vehiclePool = CPools::ms_pVehiclePool;
    const int32 nVehicles = vehiclePool->m_nSize;
    if (nVehicles != 0) {
        uint8* storage =
            reinterpret_cast<uint8*>(vehiclePool->m_aStorage);
        const uint8* flags = vehiclePool->m_aFlags;
        for (int32 remaining = nVehicles, i = nVehicles - 1;
             remaining != 0; --remaining, --i) {
            if (static_cast<int8>(flags[i]) < 0)
                continue;
            uint8* vehicle = storage + i * 0xC68;
            if (vehicle == nullptr)
                continue;
            if (At<int32>(vehicle, 0x734) != 0)
                continue;
            const CVector& speed = At<CVector>(vehicle, 0x68);
            if (Magnitude(speed.x, speed.y, speed.z) >= 0.005f)
                continue;
            void* colModel = ColModelOf(vehicle);
            if (At<float>(colModel, 0x14) >= 1.5f)
                continue;
            CPointList local{};
            EmptyPointList(local);
            FindCoverPointsBehindBox(
                &local, threatPos,
                At<CMatrix*>(vehicle, 0x18),
                &At<CVector>(colModel, 0x18),
                &At<CVector>(colModel, 0x0),
                &At<CVector>(colModel, 0xC), radius);
            if (local.m_nPoints >= 1) {
                for (int32 p = 0; p < local.m_nPoints; ++p)
                    AddPoint(m_Destinations, local.m_aPoints[p]);
            }
        }
    }

    CObjectPool* objectPool = CPools::ms_pObjectPool;
    const int32 nObjects = objectPool->m_nSize;
    if (nObjects != 0) {
        uint8* storage =
            reinterpret_cast<uint8*>(objectPool->m_aStorage);
        const uint8* flags = objectPool->m_aFlags;
        for (int32 remaining = nObjects, i = nObjects - 1;
             remaining != 0; --remaining, --i) {
            if (static_cast<int8>(flags[i]) < 0)
                continue;
            uint8* object = storage + i * 0x220;
            if (object == nullptr)
                continue;
            // Matrix dereferenced with no null check.
            void* matrix = At<void*>(object, 0x18);
            if (At<float>(matrix, 0x28) <= 0.95f)
                continue;
            if ((ExtCanBeUsedToTakeCoverBehind(object) & 1) == 0)
                continue;
            const CVector& pos = EntityPos(object);
            if (Dist2D(pos, threatPos) >= radius)
                continue;
            CVector dir(pos.x - threatPos.x,
                        pos.y - threatPos.y,
                        pos.z - threatPos.z);
            dir.Normalise();
            AddPoint(m_Destinations,
                     CVector(pos.x + dir.x, pos.y + dir.y,
                             pos.z + dir.z));
        }
    }
}

void CFormation::FindCoverPointsBehindBox(
    CPointList* list, CVector threatPos, CMatrix* matrix,
    const CVector* sphereCentre, const CVector* boxMin,
    const CVector* boxMax, float radius) {
    (void)sphereCentre; // never read (TERAMATI)
    if (std::fabs(threatPos.z - matrix->tz) >= 7.0f)
        return;
    const CVector corners[4] = {
        *matrix * CVector(boxMin->x, boxMin->y, 0.0f),
        *matrix * CVector(boxMin->x, boxMax->y, 0.0f),
        *matrix * CVector(boxMax->x, boxMax->y, 0.0f),
        *matrix * CVector(boxMax->x, boxMin->y, 0.0f),
    };
    float dist[4];
    for (int32 i = 0; i < 4; ++i)
        dist[i] = Dist2D(corners[i], threatPos);
    // Nearest corner, ties keep the earlier index.
    const bool oneNearer = dist[1] < dist[0];
    const float min01 = oneNearer ? dist[1] : dist[0];
    const int32 idx01 = oneNearer ? 1 : 0;
    const int32 idx012 = dist[2] < min01 ? 2 : idx01;
    const float min012 = std::fmin(dist[2], min01);
    const int32 nearest = dist[3] < min012 ? 3 : idx012;
    const CVector& opposite = corners[(nearest + 2) & 3];

    for (int32 i = 0; i < 4; ++i) {
        if (i == nearest || ((i + 2) & 3) == nearest)
            continue;
        if (list->m_nPoints > 23)
            continue;
        if (dist[i] >= radius)
            continue;
        CVector dir1(opposite.x - corners[i].x,
                     opposite.y - corners[i].y, 0.0f);
        dir1.Normalise();
        const CVector point(corners[i].x + dir1.x,
                            corners[i].y + dir1.y,
                            corners[i].z + dir1.z);
        CVector dir2(point.x - threatPos.x,
                     point.y - threatPos.y, 0.0f);
        dir2.Normalise();
        AddPoint(*list, CVector(point.x + 0.75f * dir2.x,
                               point.y + 0.75f * dir2.y,
                               point.z + 0.75f * dir2.z));
    }
}
