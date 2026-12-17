// See PlayerPedFree2.h. All addresses/offsets TERAMATI from
// the arm64 disassembly of the locked target unless marked
// otherwise. CWorld::ProcessLineOfSight is reached through an
// asm-labelled extern because Core/World.h cannot be included
// with Peds/Ped.h (duplicate CPtrNode/CPtrNodeDoubleLink);
// its signature is the canonical World.h one.

#include "PlayerPedFree2.h"

#include <cmath>

namespace {

extern "C" bool ExtProcessLineOfSight(
    const CVector& start, const CVector& end, CColPoint& colPoint,
    CEntity*& entity, bool buildings, bool vehicles, bool peds,
    bool objects, bool dummies, bool seeThrough, bool shootThrough,
    bool extra)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntitybbbbbbbb"); // 0x508C7C

// Ped endpoint is bone 4; anything else is the entity
// position. Type is m_info.nType (+0x5A low 3 bits, TERAMATI
// ldrb/and #7 at 0x5C45F8 and 0x5C4664).
CVector Endpoint(CEntity* entity) {
    if (entity->m_info.nType == 3) {
        RwV3d bone{};
        static_cast<CPed*>(entity)->GetBonePosition(bone, 4, false);
        return CVector(bone.x, bone.y, bone.z);
    }
    return entity->GetPosition();
}

} // namespace

VALIDATE_SIZE(CColPoint, 0x2C);
VALIDATE_SIZE(CVector, 0xC);
VALIDATE_SIZE(RwV3d, 0xC);

// 0x5C45D4
bool LOSBlockedBetweenPeds(CEntity* from, CEntity* to) {
    CVector start = Endpoint(from);
    // +0.35f (rodata 0x73ABA4) only here, only when ducking:
    // byte +0x587 bit 2 (0x5C4620..0x5C463C).
    if (from->m_info.nType == 3 &&
        static_cast<CPed*>(from)->m_nPedFlags.bIsDucking)
        start.z += 0.35f;
    const CVector end = Endpoint(to);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    const bool blocked = ExtProcessLineOfSight(
        start, end, colPoint, hit, true, false, false, true, false,
        false, false, true);
    return blocked && hit != to;
}

// 0x5C61B8. Fused multiply-adds mirror the original
// fnmsub/fmadd so the rounding matches bit for bit.
bool GetTouchDistance(bool, float tapX, float tapY, float size,
                      CVector head, CVector foot,
                      float* outDistance) {
    const float half = size * 0.5f;
    const float headX = head.x - half;
    if (headX >= tapX)
        return false;
    const float headY = head.y - half;
    if (headY >= tapY)
        return false;
    const float footX = foot.x + half;
    if (!(footX > tapX)) // b.le: also rejects NaN
        return false;
    if (!outDistance)
        return false;
    const float footY = foot.y + half;
    if (!(footY > tapY)) // b.le: also rejects NaN
        return false;
    const float dy = std::fma(-(headY + footY), 0.5f, tapY);
    const float dx = std::fma(-(headX + footX), 0.5f, tapX);
    const float dist2 = std::fma(dx, dx, dy * dy);
    const float midZ = (head.z + foot.z) * 0.5f;
    *outDistance = std::sqrt(std::fma(midZ, midZ, dist2));
    return true;
}
