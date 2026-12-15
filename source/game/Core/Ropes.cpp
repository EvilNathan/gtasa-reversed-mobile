// CRopes — original in Core/Ropes.cpp. All 11 ledger CRopes
// symbols reimplemented from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11):
// Init 0x4F7C0C, Update 0x4F7C54, Render 0x4F92F0,
// Shutdown 0x4F9564, RegisterRope 0x4F96D8,
// SetSpeedOfTopNode 0x4F9FC4, FindCoorsAlongRope 0x4FA0D4,
// IsCarriedByRope 0x4FA270, FindRope 0x4FA410,
// FindPickUpHeight 0x4FA340, CreateRopeForSwatPed 0x4FA678.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks kept (all TERAMATI):
// - RegisterRope returns 1/0, never the slot index; an
//   existing ID only resets nodes 0..FixedAtNode to the new
//   position (type/connected/time/lengths untouched) and
//   FixedAtNode is not clamped to 31.
// - New-rope node layout depends on RopeType: types 4..7
//   hang straight down (speeds of nodes 1..31 left as-is),
//   every other type zigzags in x around the top node with
//   speeds zeroed. RopeType is the truncated uint8 of the
//   type argument, reloaded after RegisterReference.
// - Shutdown skips slots with RopeType == 0 entirely (a hook
//   object left there is not removed/deleted), dereferences
//   the hook unchecked when a carried object is present, and
//   only then sets m_WinchDisabled = 60.
// - SetSpeedOfTopNode / FindCoorsAlongRope zero-extend their
//   uint32 id, so IDs >= 2^32 can never match there, while
//   FindRope/RegisterRope compare the full uint64.
// - FindCoorsAlongRope clamps the fraction to [0, 0.999],
//   lerps aCoors[i]..aCoors[i+1], but reports aSpeeds[i+1].
// - CreateRopeForSwatPed only fails (-1) on a negative
//   RegisterRope result, which never happens; a full table
//   still returns the would-be ID and advances the counter.

#include "Ropes.h"

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, CColModel
#include "Physical.h" // CPhysical, CEntity, CTimer, CWorld (placeholder
                      // declaration there; same mangled Remove)

// aRopes storage: the original is plain .bss with no dynamic
// initialiser (TERAMATI, nm 0xBD3E50), but a plain
// `CRope CRopes::aRopes[8];` definition makes clang emit a
// _GLOBAL__sub_I ctor loop because CVector has NSDMIs. Raw
// storage under the original mangled name reproduces the
// .bss symbol exactly; CRopes::aRopes (declared in Ropes.h)
// resolves to it.
alignas(CRope) unsigned char CRopes_aRopes_storage[sizeof(CRope) * 8]
    asm("_ZN6CRopes6aRopesE"); // 0xBD3E50

int32 CRopes::PlayerControlsCrane; // 0xBD5850

// CModelInfo::ms_modelInfoPtrs (0xB666E0) via its original
// mangled name: ModelInfo/ModelInfo.h cannot be included
// here (it pulls VehicleModelInfo.h, whose RwMatrixDestroy
// declaration conflicts with Maths/Matrix.h — the same
// reason Entity.cpp/Physical.cpp redeclare it minimally).
extern CBaseModelInfo* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {

// First active slot whose ID matches, or nullptr. The
// original unrolls this scan in RegisterRope/FindRope and
// (with a zero-extended id) in SetSpeedOfTopNode/
// FindCoorsAlongRope; order and predicate are TERAMATI.
CRope* FindActiveRope(u_native id) {
    for (CRope& rope : CRopes::aRopes) {
        if (rope.RopeType && rope.ID == id)
            return &rope;
    }
    return nullptr;
}

} // namespace

void CRopes::Init() {
    for (CRope& rope : aRopes)
        rope.RopeType = 0;
    PlayerControlsCrane = 0;
}

void CRopes::Update() {
    for (CRope& rope : aRopes) {
        if (rope.RopeType)
            rope.Update();
    }
}

void CRopes::Render() {
    for (CRope& rope : aRopes) {
        if (rope.RopeType)
            rope.Render();
    }
}

void CRopes::Shutdown() {
    for (CRope& rope : aRopes) {
        if (!rope.RopeType)
            continue;
        rope.RopeType = 0;
        if (rope.m_pWinchCarriedObject) {
            // Same flag clearing as CRope::ReleasePickedUpObject
            // (0x4FA3CC), inlined here by the original compiler.
            rope.m_pWinchCarriedObject->m_nPhysicalFlags
                .bNeverGoStatic = 0;
            rope.m_pWinchCarriedObject->m_nPhysicalFlags
                .bCarriedByRope = 0;
            // Hook dereferenced unchecked (TERAMATI quirk).
            rope.m_pWinchHookObject->m_nFlags.bUsesCollision = 1;
            rope.m_pWinchCarriedObject = nullptr;
            rope.m_WinchDisabled = 60;
        }
        if (rope.m_pWinchHookObject) {
            CWorld::Remove(rope.m_pWinchHookObject);
            // Reloaded after Remove by the original; deleting
            // through CEntity calls vtable slot 1 (the
            // deleting destructor, TERAMATI at 0x4F960C).
            if (rope.m_pWinchHookObject)
                delete static_cast<CEntity*>(
                    rope.m_pWinchHookObject);
            rope.m_pWinchHookObject = nullptr;
        }
    }
}

int32 CRopes::RegisterRope(u_native id, uint32 type, CVector pos,
                           bool bSetTime, uint8 fixedAtNode,
                           bool bSitOnGround,
                           CPhysical* connectedTo, int32 time) {
    if (CRope* existing = FindActiveRope(id)) {
        existing->aCoors[0] = pos;
        existing->aSpeeds[0] = CVector(0.0f, 0.0f, 0.0f);
        existing->FixedAtNode = fixedAtNode;
        existing->bUpdatedThisFrame = 1;
        // Nodes 0..FixedAtNode collapse onto pos, speeds
        // zeroed; FixedAtNode is not clamped (TERAMATI).
        for (int32 node = 0;; ++node) {
            existing->aCoors[node] = pos;
            existing->aSpeeds[node] = CVector(0.0f, 0.0f, 0.0f);
            if (!(node < existing->FixedAtNode))
                break;
        }
        existing->CreateHookObjectForRope();
        return 1;
    }

    CRope* slot = nullptr;
    for (CRope& rope : aRopes) {
        if (!rope.RopeType) {
            slot = &rope;
            break;
        }
    }
    if (!slot)
        return 0;
    CRope& rope = *slot;

    rope.ID = id;
    rope.aCoors[0] = pos;
    rope.aSpeeds[0] = CVector(0.0f, 0.0f, 0.0f);
    rope.FixedAtNode = fixedAtNode;
    rope.bUpdatedThisFrame = 1;
    rope.bWeightInRope = 0;
    rope.bSitOnGround = bSitOnGround ? 1 : 0;
    rope.GroundHeight = 0.0f;
    rope.m_pWinchHookObject = nullptr;
    rope.m_pWinchCarriedObject = nullptr;
    // Vehicle-connected ropes start with a higher winch
    // (entity type 2 = vehicle, TERAMATI compare at 0x4F99C0;
    // the type name is INFERENSI from Entity.h).
    rope.m_fWinchHeight =
        (connectedTo && connectedTo->GetType() == 2) ? 0.9f : 0.5f;
    rope.m_WinchDisabled = 0;
    rope.pConnectedTo = connectedTo;
    rope.RopeType = static_cast<uint8>(type);
    if (connectedTo) {
        connectedTo->RegisterReference(
            reinterpret_cast<CEntity**>(&rope.pConnectedTo));
    }
    rope.TimeToBeKeptAliveTill =
        bSetTime ? CTimer::m_snTimeInMilliseconds +
                       static_cast<uint32>(time)
                 : 0;

    // Lengths by (truncated, reloaded) RopeType; segment is
    // length/31 in every branch (TERAMATI rodata constants
    // 2.1935484 / 0.32258065 / 1.6129032 / 0.6451613).
    const uint8 ropeType = rope.RopeType;
    float ropeLength;
    if (ropeType >= 5 && ropeType <= 8)
        ropeLength = 68.0f;
    else if (ropeType == 3)
        ropeLength = 10.0f;
    else if (ropeType == 4)
        ropeLength = 50.0f;
    else
        ropeLength = 20.0f;
    rope.m_RopeLength = ropeLength;
    rope.m_SegmentLength = ropeLength / 31.0f;
    const float segment = rope.m_SegmentLength;

    if ((ropeType & 0xFC) == 4) {
        // Types 4..7: hang straight down from the top node,
        // iteratively subtracting the segment (TERAMATI);
        // speeds of nodes 1..31 are left untouched.
        float z = pos.z;
        for (int32 node = 1; node < 32; ++node) {
            z -= segment;
            rope.aCoors[node] = CVector(pos.x, pos.y, z);
        }
    } else {
        // Every other type: zigzag in x (top.x + segment,
        // top.x, top.x + segment, ...), y/z copied down,
        // speeds zeroed (TERAMATI).
        float x = pos.x;
        for (int32 node = 1; node < 32; ++node) {
            x += (node & 1) ? segment : -segment;
            rope.aCoors[node] = CVector(x, pos.y, pos.z);
            rope.aSpeeds[node] = CVector(0.0f, 0.0f, 0.0f);
        }
    }

    rope.CreateHookObjectForRope();
    return 1;
}

void CRopes::SetSpeedOfTopNode(uint32 id, CVector speed) {
    if (CRope* rope = FindActiveRope(id))
        rope->aSpeeds[0] = speed;
}

bool CRopes::FindCoorsAlongRope(uint32 id, float fraction,
                                CVector* outCoors,
                                CVector* outSpeed) {
    CRope* rope = FindActiveRope(id);
    if (!rope)
        return false;
    // fmaxnm/fminnm clamp: NaN fraction becomes 0 (TERAMATI
    // instruction choice at 0x4FA1DC).
    float clamped = fraction > 0.0f ? fraction : 0.0f;
    if (clamped > 0.999f)
        clamped = 0.999f;
    const float scaled = clamped * 31.0f;
    const int32 index = static_cast<int32>(scaled);
    const float t = scaled - static_cast<float>(index);
    const CVector& a = rope->aCoors[index];
    const CVector& b = rope->aCoors[index + 1];
    const float rest = 1.0f - t;
    *outCoors = CVector(rest * a.x + t * b.x,
                        rest * a.y + t * b.y,
                        rest * a.z + t * b.z);
    if (outSpeed)
        *outSpeed = rope->aSpeeds[index + 1];
    return true;
}

bool CRopes::IsCarriedByRope(CPhysical* physical) {
    if (!physical)
        return false;
    for (CRope& rope : aRopes) {
        if (rope.RopeType &&
            rope.m_pWinchCarriedObject == physical)
            return true;
    }
    return false;
}

int32 CRopes::FindRope(u_native id) {
    for (int32 i = 0; i < 8; ++i) {
        if (aRopes[i].RopeType && aRopes[i].ID == id)
            return i;
    }
    return -1;
}

float CRopes::FindPickUpHeight(CEntity* entity) {
    // Model index is the int16 at entity+0x32, sign-extended
    // (TERAMATI ldrsh); result is the col model's bounding
    // box max z (colModel+0x14). No null checks anywhere.
    return ms_modelInfoPtrs[entity->m_nModelIndex]
        ->m_pColModel->m_boxBound.m_vecMax.z;
}

int32 CRopes::CreateRopeForSwatPed(const CVector& pos) {
    // Function-local counter in .bss @ 0xBD5854 (TERAMATI nm
    // _ZZN6CRopes20CreateRopeForSwatPedERK7CVectorE7RopeNum);
    // wraps at 256, IDs are 100 + counter.
    static int32 RopeNum;
    const int32 id = RopeNum + 100;
    if (RegisterRope(static_cast<u_native>(
                         static_cast<int64>(id)),
                     8, pos, true, 0, false, nullptr, 4000) < 0)
        return -1;
    RopeNum = (RopeNum + 1) & 0xFF;
    return id;
}
