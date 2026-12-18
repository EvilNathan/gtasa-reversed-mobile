// CEscalator — reimplemented from the arm64 disassembly of
// the locked target (SwitchOff 0x6CA8DC, Update 0x6CAAB4,
// AddThisOne 0x6CB2D0). Reversed, NOT verified. Quirks and
// integration conflicts are documented in Escalator.h;
// layout is canonical in Renderer/MovingThings.h.

#include "Escalator.h"

#include "../Objects/Object.h" // CObject/CPhysical/CEntity,
                              // CBaseModelInfo/CColModel,
                              // partial CCamera/TheCamera

// ---- externals (asm labels; see Escalator.h conflict note) --------
// CWorld::Add/Remove (reversed, Core/World.cpp).
extern void ext_worldAdd(CEntity* entity)
    asm("_ZN6CWorld3AddEP7CEntity"); // 0x507518
extern void ext_worldRemove(CEntity* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity"); // 0x5073A0
// CObject ctor / CMatrix::operator= / CEntity::UpdateRwFrame
// are called through asm labels, not member syntax: the
// original calls the ctor on a possibly-null allocation and
// operator= on a possibly-null m_pMat, and member-call syntax
// lets the optimiser assume `this` is non-null and delete
// the original null checks that follow.
extern void ext_objectCtor(CObject* object, int32 modelIndex,
                           bool createRwObject)
    asm("_ZN7CObjectC1Eib"); // 0x53BC64
extern void ext_matrixAssign(CMatrix* matrix,
                             const CMatrix& other)
    asm("_ZN7CMatrixaSERKS_"); // 0x5371B0
extern void ext_updateRwFrame(CObject* object)
    asm("_ZN7CEntity13UpdateRwFrameEv"); // 0x4CBAEC
// CPhysical::RemoveAndAdd (reversed, Core/Physical.cpp).
extern void ext_removeAndAdd(CObject* object)
    asm("_ZN9CPhysical12RemoveAndAddEv"); // 0x4E08D0
extern float ext_timeStep
    asm("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580
// CPools::ms_pObjectPool (0xBC3BD0): CPool layout m_aStorage
// +0x00, m_aFlags +0x08 (bit 7 = free), m_nSize +0x10.
extern void* ext_objectPool
    asm("_ZN6CPools14ms_pObjectPoolE");
// CModelInfo::ms_modelInfoPtrs[20000] (0xB666E0).
extern CBaseModelInfo* ext_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Model indices, read with ldrh (zero-extended) in the
// original, hence uint16 here.
extern uint16 ext_miEscalatorStep asm("MI_ESCALATORSTEP");   // 0x886290
extern uint16 ext_miEscalatorStep8 asm("MI_ESCALATORSTEP8"); // 0x886292
// Definisi storage pasangan ini (2 B .data tiap, symtab
// asli): inisial 0xFFFF TERAMATI dari byte .data asli
// (model index belum terdaftar). Sebelumnya hanya extern
// di semua TU sehingga rev_MI_ESCALATORSTEP adapter tidak
// ada dan referensi rev mengikat objek libGTASA.so asli.
uint16 MI_ESCALATORSTEP asm("MI_ESCALATORSTEP") = 0xFFFF;
uint16 MI_ESCALATORSTEP8 asm("MI_ESCALATORSTEP8") = 0xFFFF;

namespace {

// TheCamera position, inlined CPlaceable::GetPosition
// (INFERENSI name): m_pMat->t when a matrix is allocated
// (+0x18, t at +0x30), else m_transform.m_translate (+0x08).
CVector CameraPosition() {
    const char* camera = reinterpret_cast<const char*>(&TheCamera);
    const CMatrix* matrix =
        *reinterpret_cast<CMatrix* const*>(camera + 0x18);
    if (matrix)
        return CVector(matrix->tx, matrix->ty, matrix->tz);
    return *reinterpret_cast<const CVector*>(camera + 0x08);
}

float DistanceToSpriteCenter(const CEscalator& escalator) {
    CVector delta = CameraPosition();
    delta.x -= escalator.SpriteCenter.x;
    delta.y -= escalator.SpriteCenter.y;
    delta.z -= escalator.SpriteCenter.z;
    return __builtin_sqrtf(__builtin_fmaf(
        delta.z, delta.z,
        delta.x * delta.x + delta.y * delta.y));
}

// Inlined CPlaceable::SetPosition (INFERENSI name): writes
// through m_pMat when allocated (reloaded per component),
// else into m_transform.m_translate.
void SetStepPosition(CObject* step, const CVector& position) {
    if (step->m_pMat) {
        step->m_pMat->tx = position.x;
        step->m_pMat->ty = position.y;
        step->m_pMat->tz = position.z;
    } else {
        step->m_transform.m_translate = position;
    }
}

// One step creation, shared by the normal/bigger loops. The
// model index is read after operator new (TERAMATI order);
// the ctor runs even on a null allocation, and the slot is
// then reloaded (at check index, which the bigger loop
// recomputes from a fresh NumNormalStepsNeeded) before the
// null check that gates Add/ObjectCreatedBy.
template <typename CheckIndexOf>
void CreateStep(CEscalator& escalator, int32 storeIndex,
                CheckIndexOf checkIndexOf,
                const uint16& modelIndex) {
    void* memory = CObject::operator new(sizeof(CObject));
    ext_objectCtor(static_cast<CObject*>(memory), modelIndex,
                   true); // MI_*, createRwObject
    escalator.pSteps[storeIndex] =
        static_cast<CObject*>(memory);
    const int32 checkIndex = checkIndexOf();
    if (escalator.pSteps[checkIndex]) {
        SetStepPosition(escalator.pSteps[checkIndex],
                        escalator.Point2);
        ext_worldAdd(escalator.pSteps[checkIndex]);
        escalator.pSteps[checkIndex]->ObjectCreatedBy = 5;
    }
}

// One step-placement loop (normal / bigger1 / bigger2). The
// direction is recomputed and Normalise()d every iteration,
// before the null-slot check (TERAMATI). indexOf/countOf are
// re-read per iteration exactly where the original reloads
// the counts; positionOf(i, dir) gives the step position.
template <typename IndexOf, typename CountOf, typename PositionOf>
void PlaceSteps(CEscalator& escalator, const CVector& from,
                const CVector& to, int32 first, IndexOf indexOf,
                CountOf countOf, PositionOf positionOf) {
    for (int32 i = first; i < countOf(); i++) {
        CVector dir(to.x - from.x, to.y - from.y, to.z - from.z);
        dir.Normalise();
        CVector moveSpeed(dir.x * 0.016f, dir.y * 0.016f,
                          dir.z * 0.016f);
        if (escalator.bGoingDown) {
            moveSpeed.x = -moveSpeed.x;
            moveSpeed.y = -moveSpeed.y;
            moveSpeed.z = -moveSpeed.z;
        }
        const int32 index = indexOf(i);
        CObject* step = escalator.pSteps[index];
        if (!step)
            continue;
        const CVector position = positionOf(i, dir);
        // m_pMat is dereferenced unchecked here; the null
        // branch for UpdateRwMatrix below is therefore only
        // reachable if operator= or a reload nulls it.
        ext_matrixAssign(step->m_pMat, escalator.StepMatrix);
        escalator.pSteps[index]->m_pMat->tx = position.x;
        escalator.pSteps[index]->m_pMat->ty = position.y;
        escalator.pSteps[index]->m_pMat->tz = position.z;
        escalator.pSteps[index]->m_vecMoveSpeed = moveSpeed;
        step = escalator.pSteps[index];
        if (step->m_pRwObject) {
            // RwObject parent frame at +0x08, its matrix at
            // +0x20 (raw offsets, TERAMATI).
            char* parent = *reinterpret_cast<char**>(
                reinterpret_cast<char*>(step->m_pRwObject) + 0x08);
            RwMatrixTag* rwMatrix =
                reinterpret_cast<RwMatrixTag*>(parent + 0x20);
            // Volatile reload: operator= above may have
            // nulled m_pMat (the original reloads it too).
            CMatrix* matrix =
                *reinterpret_cast<CMatrix* volatile*>(
                    &step->m_pMat);
            if (matrix)
                matrix->UpdateRwMatrix(rwMatrix);
            else
                step->m_transform.UpdateRwMatrix(rwMatrix);
        }
        ext_updateRwFrame(escalator.pSteps[index]);
        ext_removeAndAdd(escalator.pSteps[index]);
    }
}

} // namespace

// 0x6CA8DC — active entries delete their steps (bound =
// normal + bigger1 + bigger2, re-read only after an actual
// delete; null slots keep the stale bound), then bActive is
// cleared. bUsed is NOT cleared here. deletingEscalator is
// set after CWorld::Remove and cleared before the slot is
// nulled; pSteps[i] is reloaded after Remove, so a Remove
// that nulls the slot suppresses the deleting destructor
// (vtable slot 1, Itanium D0; INFERENSI, call TERAMATI).
void CEscalator::SwitchOff() {
    if (!bActive)
        return;
    int32 normal = NumNormalStepsNeeded;
    int32 bigger1 = NumBiggerStepsNeeded1;
    int32 bigger2 = NumBiggerStepsNeeded2;
    if (bigger1 + normal + bigger2 >= 1) {
        for (int32 i = 0; i < bigger1 + normal + bigger2; i++) {
            CObject* step = pSteps[i];
            if (!step)
                continue; // counts stay stale (quirk)
            ext_worldRemove(step);
            deletingEscalator = true;
            step = pSteps[i]; // reloaded
            if (step) {
                using DeletingDtor = void (*)(CObject*);
                auto* vtable =
                    *reinterpret_cast<DeletingDtor**>(step);
                vtable[1](step);
            }
            deletingEscalator = false;
            pSteps[i] = nullptr;
            normal = NumNormalStepsNeeded;
            bigger1 = NumBiggerStepsNeeded1;
            bigger2 = NumBiggerStepsNeeded2;
        }
    }
    bActive = false;
}

// 0x6CB2D0 — register one escalator. bUsed is set first;
// points are stored with z lowered by the escalator-step
// model's collision box max z (m_pColModel->m_boxBound.
// m_vecMax.z, unchecked). Step counts come from the three
// segment lengths: normal = trunc(len23 / 0.4f + 1.0f),
// bigger = trunc(len / 3.2f) + 1 (the +1 placement differs,
// TERAMATI). StepMatrix is built from the normalised
// Point1-Point2 direction in xy only; its pads, m_pRwMat and
// m_owner are left stale, as are bActive, FractionPoint2/3,
// StepShift and pSteps. The owner is dereferenced unchecked
// for RegisterReference(&pOwnerEntity) at the end.
void CEscalator::AddThisOne(const CVector& point1,
                            const CVector& point2,
                            const CVector& point3,
                            const CVector& point4, bool goingDown,
                            CEntity* owner) {
    bUsed = true;
    Point1 = point1;
    Point2 = point2;
    Point3 = point3;
    Point4 = point4;

    const float zOffset =
        ext_modelInfoPtrs[ext_miEscalatorStep]
            ->m_pColModel->m_boxBound.m_vecMax.z;
    Point1.z -= zOffset;
    Point2.z -= zOffset;
    Point3.z -= zOffset;
    Point4.z -= zOffset;

    auto length = [](const CVector& a, const CVector& b) {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        const float dz = a.z - b.z;
        return __builtin_sqrtf(
            __builtin_fmaf(dz, dz, dx * dx + dy * dy));
    };
    const float length12 = length(Point1, Point2);
    const float length23 = length(Point2, Point3);
    const float length34 = length(Point3, Point4);
    NumNormalStepsNeeded =
        static_cast<int32>(length23 / 0.4f + 1.0f);
    NumBiggerStepsNeeded1 =
        static_cast<int32>(length12 / 3.2f) + 1;
    NumBiggerStepsNeeded2 =
        static_cast<int32>(length34 / 3.2f) + 1;

    CVector direction(point1.x - point2.x, point1.y - point2.y,
                      0.0f);
    direction.Normalise();
    StepMatrix.xx = direction.y;
    StepMatrix.yx = -direction.x;
    StepMatrix.zx = 0.0f;
    StepMatrix.xy = direction.x;
    StepMatrix.yy = direction.y;
    StepMatrix.zy = 0.0f;
    StepMatrix.xz = 0.0f;
    StepMatrix.yz = 0.0f;
    StepMatrix.zz = 1.0f;
    StepMatrix.tx = 0.0f;
    StepMatrix.ty = 0.0f;
    StepMatrix.tz = 0.0f;
    // pad1..pad4, m_pRwMat, m_owner: not written (quirk).

    bGoingDown = goingDown;
    SpriteCenter.x = (Point1.x + Point4.x) * 0.5f;
    SpriteCenter.y = (Point1.y + Point4.y) * 0.5f;
    SpriteCenter.z = (Point1.z + Point4.z) * 0.5f;
    SpriteSize = length(Point1, SpriteCenter);

    pOwnerEntity = owner;
    owner->RegisterReference(&pOwnerEntity);
}

// 0x6CAAB4 — activation, step movement, deactivation.
// Inactive: activate only when the camera is closer than
// SpriteSize + 20 (b.ge, so a NaN distance activates) and
// the object pool has more than totalSteps + 10 free slots
// (free = m_nSize - slots with flag bit 7 clear); creation
// then falls through into the movement code in the same
// call. Steps are created at Point2 with ObjectCreatedBy 5;
// normal steps use MI_ESCALATORSTEP, bigger steps (both
// segments, one loop) MI_ESCALATORSTEP8. Active: StepShift
// advances by ms_fTimeStep * 0.04f (sign by bGoingDown) and
// wraps via trunc-toward-zero (going down pre-adds 1.0f and
// stores the intermediate), steps are placed along their
// segment and given move speed dir * 0.016f (negated when
// going down), then the escalator switches itself off when
// the camera is farther than SpriteSize + 23 (b.le, so a
// NaN distance also switches off). FractionPoint2/3 are
// never touched.
void CEscalator::Update() {
    if (!bActive) {
        if (DistanceToSpriteCenter(*this) >= SpriteSize + 20.0f)
            return;
        // Free object-pool slots.
        const char* pool =
            reinterpret_cast<const char*>(ext_objectPool);
        const int32 poolSize =
            *reinterpret_cast<const int32*>(pool + 0x10);
        int32 occupied = 0;
        if (poolSize >= 1) {
            const uint8* flags =
                *reinterpret_cast<uint8* const*>(pool + 0x08);
            for (int32 i = 0; i < poolSize; i++)
                if (!(flags[i] >> 7))
                    occupied++;
        }
        const int32 freeSlots = poolSize - occupied;
        if (freeSlots <= NumNormalStepsNeeded +
                             NumBiggerStepsNeeded1 +
                             NumBiggerStepsNeeded2 + 10)
            return;

        bActive = true;
        StepShift = 0.0f;
        for (int32 i = 0; i < NumNormalStepsNeeded; i++)
            CreateStep(*this, i, [i] { return i; },
                       ext_miEscalatorStep);
        for (int32 j = 0;
             j < NumBiggerStepsNeeded1 + NumBiggerStepsNeeded2;
             j++) {
            const int32 storeIndex = NumNormalStepsNeeded + j;
            CreateStep(
                *this, storeIndex,
                [this, j] { return NumNormalStepsNeeded + j; },
                ext_miEscalatorStep8);
        }
        if (!bActive) // creation side effects may clear it
            return;
    }

    const float shiftDelta = ext_timeStep * 0.04f;
    float shift;
    if (bGoingDown) {
        StepShift -= shiftDelta;
        shift = StepShift + 1.0f;
    } else {
        shift = StepShift + shiftDelta;
    }
    StepShift = shift - static_cast<float>(static_cast<int32>(shift));

    // Normal steps: from Point3 back along Point2->Point3.
    PlaceSteps(
        *this, Point2, Point3, 0,
        [](int32 i) { return i; },
        [this] { return NumNormalStepsNeeded; },
        [this](int32 i, const CVector& dir) {
            const float along = __builtin_fmaf(
                static_cast<float>(i) - StepShift, 0.4f, 0.4f);
            return CVector(
                __builtin_fmaf(-dir.x, along, Point3.x),
                __builtin_fmaf(-dir.y, along, Point3.y),
                __builtin_fmaf(-dir.z, along, Point3.z));
        });
    // Bigger steps, segment 1: from Point1 along Point1->Point2,
    // j = 1..NumBiggerStepsNeeded1 at (8j - 4) * 0.4f + shift.
    PlaceSteps(
        *this, Point1, Point2, 1,
        [this](int32 j) { return NumNormalStepsNeeded + j - 1; },
        [this] { return NumBiggerStepsNeeded1 + 1; },
        [this](int32 j, const CVector& dir) {
            const float along = __builtin_fmaf(
                static_cast<float>(8 * j - 4), 0.4f,
                StepShift * 0.4f);
            return CVector(
                __builtin_fmaf(dir.x, along, Point1.x),
                __builtin_fmaf(dir.y, along, Point1.y),
                __builtin_fmaf(dir.z, along, Point1.z));
        });
    // Bigger steps, segment 2: from Point3 along Point3->Point4.
    // NumBiggerStepsNeeded1 in the index is the value read
    // before this loop (stale if placement side effects
    // change it), NumNormalStepsNeeded is re-read.
    const int32 bigger1 = NumBiggerStepsNeeded1;
    PlaceSteps(
        *this, Point3, Point4, 1,
        [this, bigger1](int32 j) {
            return NumNormalStepsNeeded + bigger1 + j - 1;
        },
        [this] { return NumBiggerStepsNeeded2 + 1; },
        [this](int32 j, const CVector& dir) {
            const float along = __builtin_fmaf(
                static_cast<float>(8 * j - 4), 0.4f,
                StepShift * 0.4f);
            return CVector(
                __builtin_fmaf(dir.x, along, Point3.x),
                __builtin_fmaf(dir.y, along, Point3.y),
                __builtin_fmaf(dir.z, along, Point3.z));
        });

    if (DistanceToSpriteCenter(*this) <= SpriteSize + 23.0f)
        return;
    SwitchOff(); // inlined in the original; same body
}
