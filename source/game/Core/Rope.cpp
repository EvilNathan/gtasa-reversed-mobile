// CRope — original in Core/Ropes.cpp. All 8 ledger CRope
// symbols reimplemented from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11):
// Update 0x4F7D1C, Render 0x4F93B8, Remove 0x4F9644,
// CreateHookObjectForRope 0x4F9BA8, UpdateWeightInRope
// 0x4F9C9C, DoControlsApply 0x4FA35C, ReleasePickedUpObject
// 0x4FA3CC, PickUpObject 0x4FA508. Layout/declarations are
// pinned from Ropes.h (CRopes batch). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Quirks kept (all TERAMATI):
// - Update returns early when the top node is >= 200 (XY)
//   from the camera, WITHOUT clearing bUpdatedThisFrame.
// - Node constraint always rescales to exactly one segment
//   (stretches short segments too; zero length divides by 0).
// - UpdateWeightInRope ignores its weight argument entirely;
//   aCoors[31] is set to pos before the taut/slack branch.
// - ReleasePickedUpObject dereferences the hook unchecked
//   and sets m_WinchDisabled = 60 even with nothing carried.
// - PickUpObject sets bNeverGoStatic but not bCarriedByRope;
//   the Update pickup search does the opposite first.
// - Object pickup mode 2/3 matrix rotation loop never
//   decrements its counter in the original (mode > 1 does
//   not terminate); reproduced literally, do not "fix".
// - Types 1..3 always pass DoControlsApply; type 6 only
//   with PlayerControlsCrane == 4.

#include "Rope.h"

#include <cmath>
#include <cstdlib>

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, TheCamera (partial)
#include "Physical.h" // CPhysical, CEntity, CTimer, CWorld (placeholder)

// --- Externals reached by asm label (header conflicts noted
// in Ropes.h/Physical.h; mangled names TERAMATI) ---
extern CBaseModelInfo* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern int16 MI_CRANE_MAGNET, MI_CRANE_HARNESS, MI_MINI_MAGNET,
    MI_WRECKING_BALL;
extern int16 MI_OBJECTFORMAGNOCRANE1, MI_OBJECTFORMAGNOCRANE2,
    MI_OBJECTFORMAGNOCRANE3, MI_OBJECTFORMAGNOCRANE4,
    MI_OBJECTFORMAGNOCRANE5, MI_OBJECTFORBUILDINGSITECRANE1,
    MI_QUARY_ROCK1, MI_QUARY_ROCK2, MI_QUARY_ROCK3,
    MI_DEAD_TIED_COP, MI_WONG_DISH, MI_KMB_ROCK, MI_KMB_PLANK,
    MI_KMB_BOMB;
extern uint16 RopeIndices[]; // 0x886370, 0,1,1,2,...,30,31

namespace {

// Asm-labelled external declarations. They depend on the local
// types declared in this block (RwRenderState, RwPrimitiveType,
// RxObjSpace3DVertex), so unlike other TUs they cannot move to
// namespace scope; GCC still warns "declared 'static' but never
// defined" for anonymous-namespace declarations even though
// every one has a call site below.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
bool IsSphereVisible(void* camera, const CVector& centre,
                     float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
void DefinedState() asm("_Z12DefinedStatev");
enum RwRenderState : int32;
enum RwPrimitiveType : int32;
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");

// RxObjSpace3DVertex (DWARF size 0x24; same layout as
// Renderer/Mirrors.h, redeclared to avoid its header chain).
struct RxObjSpace3DVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, never written here
    uint32 colour;  // 0x18
    float u, v;     // 0x1C, 0x20
};
VALIDATE_SIZE(RxObjSpace3DVertex, 0x24);
extern RxObjSpace3DVertex TempVertexBuffer[] // 0xCFE6F8
    asm("TempVertexBuffer");
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 count, void* matrix,
                                    uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                   uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");

void* ObjectNew(std::size_t size) asm("_ZN7CObjectnwEm");
void ObjectCtor(void* self, int32 modelIndex, bool createRwObject)
    asm("_ZN7CObjectC1Eib");
float FindGroundZ(float x, float y, float z, bool* found,
                  CEntity** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
void* GetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
int16 GetCarGunUpDown(void* pad, bool a, void* automobile,
                      float b, bool c)
    asm("_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb");
int16 CraneReleaseJustDown(void* pad)
    asm("_ZN4CPad20CraneReleaseJustDownEv");
bool IsTouched(int32 widget, void* coords, int32 a)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
void ReportMissionAudioEvent(void* engine, uint16 event,
                             CPhysical* physical, float a, float b)
    asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff");
bool PedIsPlayer(void* ped) asm("_ZNK4CPed8IsPlayerEv");
#pragma GCC diagnostic pop
extern uint8 bEnableCraneRaise
    asm("_ZN11CTheScripts17bEnableCraneRaiseE");
extern uint8 bEnableCraneLower
    asm("_ZN11CTheScripts17bEnableCraneLowerE");
extern uint8 bEnableCraneRelease
    asm("_ZN11CTheScripts19bEnableCraneReleaseE");

// CPool<T,U> head (Templates/Pool.h, TERAMATI offsets):
// storage 0x00, flag bytes 0x08 (bit 7 = free), size 0x10.
struct PoolHead {
    uint8* storage;
    int8* flags;
    int32 size;
};
extern PoolHead* ms_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolHead* ms_pVehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolHead* ms_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE");

CVector Add(CVector a, CVector b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector Sub(CVector a, CVector b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
CVector Mul(CVector a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}
float Length(CVector a) {
    return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}
// CPlaceable position pattern (matrix translation, else
// simple transform), TERAMATI at every use below.
CVector PosOf(const CPlaceable* placeable) {
    return placeable->m_pMat
               ? CVector(placeable->m_pMat->tx,
                         placeable->m_pMat->ty,
                         placeable->m_pMat->tz)
               : placeable->m_transform.m_translate;
}
void SetPos(CPlaceable* placeable, CVector pos) {
    if (placeable->m_pMat) {
        placeable->m_pMat->tx = pos.x;
        placeable->m_pMat->ty = pos.y;
        placeable->m_pMat->tz = pos.z;
    } else {
        placeable->m_transform.m_translate = pos;
    }
}
// Col model bounding-box max z; no null checks (TERAMATI).
float ColMaxZ(const CEntity* entity) {
    return ms_modelInfoPtrs[entity->m_nModelIndex]
        ->m_pColModel->m_boxBound.m_vecMax.z;
}
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

} // namespace

bool CRope::DoControlsApply() {
    const int32 crane = CRopes::PlayerControlsCrane;
    return (RopeType == 4 && crane == 1) ||
           (RopeType == 5 && crane == 2) ||
           (RopeType == 7 && crane == 3) ||
           (RopeType == 6 && crane == 4) ||
           static_cast<uint32>(RopeType - 1) < 3;
}

void CRope::ReleasePickedUpObject() {
    if (m_pWinchCarriedObject) {
        m_pWinchCarriedObject->m_nPhysicalFlags.bNeverGoStatic = 0;
        m_pWinchCarriedObject->m_nPhysicalFlags.bCarriedByRope = 0;
        m_pWinchCarriedObject = nullptr;
    }
    // Hook dereferenced unchecked (TERAMATI quirk).
    static_cast<CEntity*>(m_pWinchHookObject)
        ->m_nFlags.bUsesCollision = 1;
    m_WinchDisabled = 60;
}

void CRope::Remove() {
    RopeType = 0;
    if (m_pWinchCarriedObject)
        ReleasePickedUpObject();
    if (m_pWinchHookObject) {
        CWorld::Remove(
            static_cast<CEntity*>(m_pWinchHookObject));
        if (m_pWinchHookObject)
            delete static_cast<CEntity*>(m_pWinchHookObject);
        m_pWinchHookObject = nullptr;
    }
}

void CRope::CreateHookObjectForRope() {
    if (m_pWinchHookObject)
        return;
    int16 model;
    switch (RopeType) {
    case 1: model = MI_CRANE_MAGNET; break;
    case 2: model = MI_CRANE_HARNESS; break;
    case 3: model = MI_MINI_MAGNET; break;
    case 4: model = MI_CRANE_MAGNET; break;
    case 5: model = MI_WRECKING_BALL; break;
    case 6: model = MI_CRANE_MAGNET; break;
    case 7: model = MI_CRANE_MAGNET; break;
    default: return;
    }
    void* memory = ObjectNew(0x1F8); // sizeof(CObject)
    ObjectCtor(memory, model, true);
    m_pWinchHookObject = static_cast<CObject*>(memory);
    static_cast<CEntity*>(m_pWinchHookObject)
        ->RegisterReference(reinterpret_cast<CEntity**>(
            &m_pWinchHookObject));
    SetPos(static_cast<CPlaceable*>(
               static_cast<CEntity*>(m_pWinchHookObject)),
           aCoors[31]);
    At<uint8>(m_pWinchHookObject, 0x1A0) = 5; // ObjectCreatedBy
    static_cast<CEntity*>(m_pWinchHookObject)->SetIsStatic(false);
    reinterpret_cast<CPhysical*>(m_pWinchHookObject)
        ->m_nPhysicalFlags.bNeverGoStatic = 1;
    CWorld::Add(static_cast<CEntity*>(m_pWinchHookObject));
    m_pWinchCarriedObject = nullptr;
    m_WinchDisabled = 0;
}

void CRope::PickUpObject(CEntity* entity) {
    if (static_cast<CEntity*>(m_pWinchCarriedObject) == entity)
        return;
    if (m_pWinchCarriedObject)
        ReleasePickedUpObject();
    m_pWinchCarriedObject =
        reinterpret_cast<CPhysical*>(entity);
    entity->RegisterReference(
        reinterpret_cast<CEntity**>(&m_pWinchCarriedObject));
    // Carried matrix dereferenced unchecked (TERAMATI).
    CVector hookPos =
        *entity->m_pMat * CVector(0.0f, 0.0f, ColMaxZ(entity));
    SetPos(static_cast<CPlaceable*>(
               static_cast<CEntity*>(m_pWinchHookObject)),
           hookPos);
    static_cast<CEntity*>(m_pWinchHookObject)
        ->m_nFlags.bUsesCollision = 0;
    m_pWinchCarriedObject->m_nPhysicalFlags.bNeverGoStatic = 1;
    if (entity->GetType() == 4) { // object
        if (entity->m_nFlags.bIsStatic ||
            entity->m_nFlags.bIsStaticWaitingForCollision) {
            entity->SetIsStatic(false);
            m_pWinchCarriedObject->AddToMovingList();
            m_pWinchCarriedObject->m_nNoOfStaticFrames = 0;
        }
    } else if (entity->GetType() == 2 && // vehicle
               entity->GetStatus() == 2) {
        entity->SetStatus(3);
    }
}

bool CRope::UpdateWeightInRope(CVector pos, float weight,
                               CVector* out) {
    (void)weight; // never read by the original (TERAMATI)
    const uint8 fixed = FixedAtNode;
    const CVector anchor = aCoors[fixed];
    const float maxDist =
        m_SegmentLength * static_cast<float>(31 - fixed);
    CVector delta = Sub(pos, anchor);
    aCoors[31] = pos;
    const float dist = Length(delta);
    if (dist >= maxDist) {
        *out = Add(anchor, Mul(delta, maxDist / dist));
        if (fixed <= 30) {
            for (int32 node = fixed + 1; node <= 31; ++node) {
                delta.Normalise();
                delta = Mul(delta, m_SegmentLength);
                aCoors[node] =
                    Add(anchor, Mul(delta, static_cast<float>(
                                               node - fixed)));
            }
        }
        return true;
    }
    for (int32 iter = 0; iter < 6; ++iter) {
        if (static_cast<uint32>(FixedAtNode + 1) > 30)
            continue;
        // Backward: pull node-1 toward node, from the end;
        // stops at the first unstretched segment.
        for (int32 node = 31;
             node > static_cast<int32>(FixedAtNode) + 1; --node) {
            const CVector prev = aCoors[node - 1];
            const CVector cur = aCoors[node];
            const float d = Length(Sub(cur, prev));
            if (d <= m_SegmentLength)
                break;
            const CVector pulled =
                Add(cur, Mul(Sub(prev, cur), m_SegmentLength / d));
            aCoors[node - 1] = pulled;
            aSpeeds[node - 1] =
                Mul(Sub(pulled, prev),
                    1.0f / CTimer::ms_fTimeStep);
        }
        // Forward: push node+1 out to one segment.
        for (int32 node = FixedAtNode; node < 30; ++node) {
            const CVector diff =
                Sub(aCoors[node + 1], aCoors[node]);
            const float d = Length(diff);
            if (d > m_SegmentLength)
                aCoors[node + 1] = Add(
                    aCoors[node], Mul(diff, m_SegmentLength / d));
        }
    }
    if (static_cast<uint32>(FixedAtNode + 1) <= 30) {
        CVector cur = aCoors[31];
        for (int32 node = 31;
             node > static_cast<int32>(FixedAtNode) + 1; --node) {
            const CVector prev = aCoors[node - 1];
            const float d = Length(Sub(cur, prev));
            if (d <= m_SegmentLength)
                break;
            cur = Add(cur, Mul(Sub(prev, cur),
                               m_SegmentLength / d));
            aCoors[node - 1] = cur;
        }
    }
    return false;
}

void CRope::Render() {
    if (!IsSphereVisible(&TheCamera, aCoors[16], 20.0f))
        return;
    const CVector cam =
        PosOf(reinterpret_cast<const CPlaceable*>(&TheCamera));
    const float dx = cam.x - aCoors[0].x;
    const float dy = cam.y - aCoors[0].y;
    if (std::sqrt(dx * dx + dy * dy) >= 120.0f)
        return;
    DefinedState();
    for (int32 i = 0; i < 32; ++i) {
        TempVertexBuffer[i].colour = 0x80000000u;
        TempVertexBuffer[i].pos = aCoors[i];
    }
    RwRenderStateSet(static_cast<RwRenderState>(8),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(5));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(6));
    RwRenderStateSet(static_cast<RwRenderState>(9),
                     reinterpret_cast<void*>(2));
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    if (RwIm3DTransform(TempVertexBuffer, 32, nullptr, 0)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(1), RopeIndices, 62);
        RwIm3DEnd();
    }
    if (RopeType != 6)
        return;
    // Extra line from the top node to a fixed world point
    // (TERAMATI constants; which crane anchor this is in
    // world terms is INFERENSI).
    TempVertexBuffer[0].colour = 0x80000000u;
    TempVertexBuffer[0].pos = aCoors[0];
    TempVertexBuffer[1].pos =
        CVector(709.32f, 916.2f, 53.0f);
    TempVertexBuffer[1].colour = 0x80000000u;
    if (RwIm3DTransform(TempVertexBuffer, 2, nullptr, 0)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(1), RopeIndices, 2);
        RwIm3DEnd();
    }
}

namespace {

// Crane raise/lower delta (types 4..7): touch widget wins
// over the pad axis (TERAMATI order at 0x4F8170/0x4F828C).
float CraneDelta(bool raise, float timeStep) {
    if (IsTouched(raise ? 0x2C : 0x2D, nullptr, 1))
        return timeStep * 0.00255f;
    const int16 axis =
        At<int16>(GetPad(0), raise ? 0x1C : 0x20);
    return timeStep * static_cast<float>(axis) * 0.00001f;
}

bool IsMagnoCraneObjectModel(int16 model) {
    return model == MI_OBJECTFORMAGNOCRANE1 ||
           model == MI_OBJECTFORMAGNOCRANE2 ||
           model == MI_OBJECTFORMAGNOCRANE3 ||
           model == MI_OBJECTFORMAGNOCRANE5;
}

} // namespace

void CRope::Update() {
    const float timeStep = CTimer::ms_fTimeStep;
    const float damp = std::pow(0.8f, timeStep);
    const CVector cam =
        PosOf(reinterpret_cast<const CPlaceable*>(&TheCamera));
    const float camDx = cam.x - aCoors[0].x;
    const float camDy = cam.y - aCoors[0].y;
    if (std::sqrt(camDx * camDx + camDy * camDy) >= 200.0f)
        return; // bUpdatedThisFrame left set (TERAMATI quirk)

    if (!bUpdatedThisFrame &&
        CTimer::m_snTimeInMilliseconds > TimeToBeKeptAliveTill) {
        aSpeeds[0].z += timeStep * -0.0015f;
        aCoors[0] = Add(aCoors[0], Mul(aSpeeds[0], timeStep));
    }
    if (bSitOnGround && (CTimer::m_FrameCounter & 7) == 2)
        GroundHeight = FindGroundZ(aCoors[0].x, aCoors[0].y,
                                   aCoors[0].z, nullptr, nullptr);
    if (bSitOnGround && m_pWinchCarriedObject &&
        (m_pWinchCarriedObject->GetType() == 2 ||
         IsMagnoCraneObjectModel(
             m_pWinchCarriedObject->m_nModelIndex))) {
        GroundHeight =
            PosOf(static_cast<const CPlaceable*>(
                      static_cast<const CEntity*>(
                          m_pWinchHookObject)))
                    .z -
                0.5f;
    }

    if (FixedAtNode <= 30) {
        // batch59 TERAMATI A/B batch58 firerope #5: orig
        // 2 rand lebih banyak dari rev (63 vs 61 log) =
        // satu node ekstra (rand x+y per node); aCoors
        // 32 node, loop orig inklusif sampai node 30
        // (update aCoors[31]).
        for (int32 node = FixedAtNode; node <= 30; ++node) {
            const CVector oldNext = aCoors[node + 1];
            aSpeeds[node + 1].x +=
                static_cast<float>((std::rand() & 0xF) - 8) *
                0.001f;
            aSpeeds[node + 1].y +=
                static_cast<float>((std::rand() & 0xF) - 8) *
                0.001f;
            aSpeeds[node + 1] =
                Add(Mul(aSpeeds[node + 1], damp),
                    Mul(aSpeeds[node], 1.0f - damp));
            aCoors[node + 1].z += timeStep * -0.15f;
            if (bSitOnGround)
                aCoors[node + 1].z =
                    std::fmax(aCoors[node + 1].z,
                              GroundHeight + 0.3f);
            const CVector diff =
                Sub(aCoors[node + 1], aCoors[node]);
            aCoors[node + 1] = Add(
                aCoors[node],
                Mul(diff, m_SegmentLength / Length(diff)));
            aSpeeds[node + 1] =
                Mul(Sub(aCoors[node + 1], oldNext),
                    1.0f / timeStep);
        }
    }

    if (RopeType < 1 || RopeType > 7)
        goto tail;
    if (DoControlsApply()) {
        if (RopeType <= 3) {
            int32 gun = GetCarGunUpDown(GetPad(0), false, nullptr,
                                        2500.0f, false);
            if (FindPlayerVehicle(-1, false) &&
                At<int32>(FindPlayerVehicle(-1, false), 0x738) ==
                    3) {
                if (IsTouched(0x2E, nullptr, 1))
                    gun = -128;
                if (IsTouched(0x2F, nullptr, 1))
                    gun = 128;
            }
            const int16 input = static_cast<int16>(gun);
            if ((input < 0 && bEnableCraneRaise) ||
                (input >= 1 && bEnableCraneLower))
                m_fWinchHeight += timeStep *
                                  static_cast<float>(input) *
                                  -0.00001f;
            m_fWinchHeight = std::fmin(m_fWinchHeight, 0.84f);
        } else {
            if (bEnableCraneRaise) {
                const float delta = CraneDelta(true, timeStep);
                if (delta > 0.0f &&
                    m_fWinchHeight + delta < 0.9f)
                    ReportMissionAudioEvent(
                        &AudioEngine, 0x68, pConnectedTo, 0.0f,
                        1.0f);
                m_fWinchHeight += delta;
            }
            if (bEnableCraneLower) {
                const float delta = CraneDelta(false, timeStep);
                if (delta > 0.0f &&
                    m_fWinchHeight - delta > 0.01f)
                    ReportMissionAudioEvent(
                        &AudioEngine, 0x68, pConnectedTo, 0.0f,
                        1.0f);
                m_fWinchHeight -= delta;
            }
        }
    }
    m_fWinchHeight =
        std::fmin(std::fmax(m_fWinchHeight, 0.01f), 0.9f);

    {
        CPhysical* weightObject;
        float weight;
        if (m_pWinchCarriedObject) {
            weight = m_pWinchCarriedObject->m_nModelIndex == 428
                         ? 0.14125f
                         : 0.06f + m_pWinchCarriedObject->m_fMass *
                                       0.0001083333f;
            weight = std::fmin(weight, 0.5f);
            m_pWinchCarriedObject->m_nNoOfStaticFrames = 0;
            weightObject = m_pWinchCarriedObject;
        } else {
            // Hook dereferenced before the (dead) null check
            // in the original (TERAMATI).
            static_cast<CEntity*>(m_pWinchHookObject)
                ->m_nFlags.bUsesCollision = 1;
            weightObject =
                reinterpret_cast<CPhysical*>(m_pWinchHookObject);
            weight = 0.06f;
        }
        CVector out;
        if (UpdateWeightInRope(PosOf(weightObject), weight,
                               &out)) {
            SetPos(weightObject, out);
            // pConnectedTo dereferenced unchecked (TERAMATI).
            const CVector baseSpeed =
                (RopeType & 0xFC) == 4
                    ? CVector(0.0f, 0.0f, 0.0f)
                    : pConnectedTo->GetSpeed(
                          Sub(aCoors[0], PosOf(pConnectedTo)));
            CVector relSpeed =
                Sub(weightObject->m_vecMoveSpeed, baseSpeed);
            CVector dir = Sub(PosOf(weightObject), aCoors[0]);
            dir.Normalise();
            const float dot = relSpeed.x * dir.x +
                              relSpeed.y * dir.y +
                              relSpeed.z * dir.z;
            if (dot > 0.0f)
                relSpeed = Sub(relSpeed, Mul(dir, dot));
            const CVector diff =
                Sub(Add(baseSpeed, relSpeed),
                    weightObject->m_vecMoveSpeed);
            weightObject->m_vecMoveSpeed = Add(
                weightObject->m_vecMoveSpeed,
                Mul(diff, 1.0f - weight));
            pConnectedTo->m_vecMoveSpeed = Sub(
                pConnectedTo->m_vecMoveSpeed, Mul(diff, weight));
            if (m_pWinchCarriedObject) {
                CMatrix oldMatrix = *weightObject->m_pMat;
                weightObject->m_pMat->ForceUpVector(
                    Mul(dir, -1.0f));
                CMatrix newMatrix = *weightObject->m_pMat;
                float* mat = &weightObject->m_pMat->xx;
                const float* oldM = &oldMatrix.xx;
                const float* newM = &newMatrix.xx;
                for (int32 i = 0; i < 3; ++i)
                    for (int32 j = 0; j < 3; ++j)
                        mat[i * 4 + j] =
                            oldM[i * 4 + j] * 0.9f +
                            newM[i * 4 + j] * 0.1f;
            } else {
                weightObject->m_pMat->ForceUpVector(
                    Mul(dir, -1.0f));
            }
        }
        if (m_pWinchCarriedObject) {
            CEntity* hook =
                static_cast<CEntity*>(m_pWinchHookObject);
            *hook->m_pMat = *m_pWinchCarriedObject->m_pMat;
            reinterpret_cast<CPhysical*>(hook)->m_vecMoveSpeed =
                m_pWinchCarriedObject->m_vecMoveSpeed;
            SetPos(hook,
                   *m_pWinchCarriedObject->m_pMat *
                       CVector(0.0f, 0.0f,
                               ColMaxZ(m_pWinchCarriedObject)));
        }
    }

    if (m_pWinchCarriedObject) {
        const int32 crane = CRopes::PlayerControlsCrane;
        if (((RopeType == 4 && crane == 1) ||
             (RopeType == 5 && crane == 2) ||
             (RopeType == 7 && crane == 3)) &&
            bEnableCraneRelease &&
            (CraneReleaseJustDown(GetPad(0)) & 0xFFFF))
            ReleasePickedUpObject();
        if (m_pWinchCarriedObject) {
            if (m_pWinchCarriedObject->m_nPhysicalFlags
                    .bRenderScorched) {
                ReleasePickedUpObject();
            } else if (m_pWinchCarriedObject->GetType() == 2 &&
                       At<int32>(m_pWinchCarriedObject, 0x738) ==
                           9 &&
                       At<void*>(m_pWinchCarriedObject, 0x5A0)) {
                ReleasePickedUpObject();
            }
        }
        goto tail;
    }
    if (m_WinchDisabled) {
        --m_WinchDisabled;
        goto tail;
    }

    {
        // Pickup search (TERAMATI category split by type):
        // 1 vehicle+building-site object, 2 ped, 3 vehicle
        // model 564 + wong/kmb object, 4 vehicle + magnocrane
        // object, 5 none, 6 vehicle + quarry/dead-cop object,
        // 7 building-site object. Pools scanned in reverse.
        const CVector end = aCoors[31];
        CPhysical* found = nullptr;
        CVector foundPoint;
        int32 foundMode = 0;
        enum { NONE, PED, VEHICLE, OBJECT } foundKind = NONE;

        if (RopeType == 2) {
            PoolHead* pool = ms_pPedPool;
            int32 remaining = pool->size;
            for (int32 i = remaining - 1; remaining != 0;
                 --i, --remaining) {
                if (pool->flags[i] < 0)
                    continue;
                uint8* ped = pool->storage + i * 0x9C8;
                if (At<int32>(ped, 0x54C) == 0x37 ||
                    PedIsPlayer(ped) ||
                    (At<uint8>(ped, 0x585) & 1))
                    continue;
                const CVector pos =
                    PosOf(reinterpret_cast<CPlaceable*>(ped));
                if (Length(Sub(pos, end)) < 2.5f) {
                    found = reinterpret_cast<CPhysical*>(ped);
                    foundKind = PED;
                    break;
                }
            }
        }
        if (!found && RopeType != 2 && RopeType != 5 &&
            RopeType != 7) {
            PoolHead* pool = ms_pVehiclePool;
            int32 remaining = pool->size;
            for (int32 i = remaining - 1; remaining != 0;
                 --i, --remaining) {
                if (pool->flags[i] < 0)
                    continue;
                uint8* vehicle = pool->storage + i * 0xC68;
                const int32 vehicleType = At<int32>(vehicle, 0x738);
                if (vehicleType >= 2 &&
                    !(vehicleType == 9 &&
                      !At<void*>(vehicle, 0x5A0))) {
                    const int16 model = At<int16>(vehicle, 0x32);
                    if (model != 539 && model != 473)
                        continue;
                }
                if ((At<uint8>(vehicle, 0x67) & 0x20) ||
                    !(At<uint8>(vehicle, 0x56D) & 0x10))
                    continue;
                if (RopeType == 3 &&
                    At<uint16>(vehicle, 0x32) != 564)
                    continue;
                if (At<uint8>(vehicle, 0x61A) & 0x60)
                    continue;
                CEntity* entity =
                    reinterpret_cast<CEntity*>(vehicle);
                const CVector point =
                    *entity->m_pMat *
                    CVector(0.0f, 0.0f, ColMaxZ(entity));
                if (Length(Sub(point, end)) < 2.5f) {
                    found = reinterpret_cast<CPhysical*>(vehicle);
                    foundPoint = point;
                    foundKind = VEHICLE;
                    break;
                }
            }
        }
        if (!found && RopeType != 2 && RopeType != 5) {
            PoolHead* pool = ms_pObjectPool;
            int32 remaining = pool->size;
            for (int32 i = remaining - 1; remaining != 0;
                 --i, --remaining) {
                if (pool->flags[i] < 0)
                    continue;
                uint8* object = pool->storage + i * 0x220;
                if (!(At<uint8>(object, 0x1A6) & 4))
                    continue;
                const int16 model = At<int16>(object, 0x32);
                bool candidate = false;
                if (RopeType == 4)
                    candidate =
                        IsMagnoCraneObjectModel(model) ||
                        model == MI_OBJECTFORMAGNOCRANE4;
                else if (RopeType == 1 || RopeType == 7)
                    candidate =
                        model == MI_OBJECTFORBUILDINGSITECRANE1;
                else if (RopeType == 6)
                    candidate =
                        (model == MI_QUARY_ROCK1 ||
                         model == MI_QUARY_ROCK2 ||
                         model == MI_QUARY_ROCK3 ||
                         model == MI_DEAD_TIED_COP) &&
                        !At<void*>(object, 0x150);
                else if (RopeType == 3)
                    candidate = model == MI_WONG_DISH ||
                                model == MI_KMB_ROCK ||
                                model == MI_KMB_PLANK ||
                                model == MI_KMB_BOMB;
                if (!candidate)
                    continue;
                CEntity* entity =
                    reinterpret_cast<CEntity*>(object);
                const float maxZ = ColMaxZ(entity);
                CVector point = *entity->m_pMat *
                                CVector(0.0f, 0.0f, maxZ);
                int32 mode = 0;
                if (IsMagnoCraneObjectModel(model)) {
                    // Highest of the four side points wins.
                    const CVector sides[3] = {
                        *entity->m_pMat *
                            CVector(0.0f, 0.0f, -maxZ),
                        *entity->m_pMat *
                            CVector(maxZ, 0.0f, 0.0f),
                        *entity->m_pMat *
                            CVector(-maxZ, 0.0f, 0.0f)};
                    const int32 modes[3] = {2, 3, 1};
                    for (int32 s = 0; s < 3; ++s) {
                        if (sides[s].z > point.z) {
                            point = sides[s];
                            mode = modes[s];
                        }
                    }
                }
                if (Length(Sub(point, end)) < 2.5f) {
                    found = reinterpret_cast<CPhysical*>(object);
                    foundPoint = point;
                    foundMode = mode;
                    foundKind = OBJECT;
                    break;
                }
            }
        }

        if (found) {
            m_pWinchCarriedObject = found;
            found->RegisterReference(reinterpret_cast<CEntity**>(
                &m_pWinchCarriedObject));
            found->m_nPhysicalFlags.bCarriedByRope = 1;
            if (foundKind == VEHICLE && found->GetStatus() == 2)
                found->SetStatus(3);
            CEntity* hook =
                static_cast<CEntity*>(m_pWinchHookObject);
            const CVector hookPos =
                *found->m_pMat *
                CVector(0.0f, 0.0f, ColMaxZ(found));
            SetPos(hook, hookPos);
            hook->m_nFlags.bUsesCollision = 0;
            if (foundKind == OBJECT) {
                if (found->m_nFlags.bIsStatic ||
                    found->m_nFlags
                        .bIsStaticWaitingForCollision) {
                    found->SetIsStatic(false);
                    found->AddToMovingList();
                }
                found->m_nPhysicalFlags.bNeverGoStatic = 1;
            }
            const float drop = end.z - (foundKind == PED
                                            ? hookPos.z
                                            : foundPoint.z);
            if (drop > 0.0f)
                m_fWinchHeight = std::fmax(
                    m_fWinchHeight - drop / m_RopeLength -
                        m_SegmentLength / m_RopeLength,
                    0.01f);
            if (foundKind == OBJECT && foundMode >= 1) {
                // Original loop counter never decrements:
                // mode > 1 does not terminate (TERAMATI).
                for (int32 mode = foundMode; mode >= 1;) {
                    CMatrix& mat = *found->m_pMat;
                    const CVector right(mat.xx, mat.yx, mat.zx);
                    mat.xx = mat.xz;
                    mat.yx = mat.yz;
                    mat.zx = mat.zz;
                    mat.xz = -right.x;
                    mat.yz = -right.y;
                    mat.zz = -right.z;
                    if (mode == 1)
                        break;
                }
            }
        }
    }

tail:
    if (!bUpdatedThisFrame && aCoors[0].z < -50.0f)
        Remove();
    bUpdatedThisFrame = 0;
}
