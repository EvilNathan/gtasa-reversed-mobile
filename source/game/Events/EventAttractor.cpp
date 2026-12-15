// CEventAttractor reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x447B10..0x447F60
// and 0x44DCB4..0x44DCEC. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed calls the virtual GetEventType() up to three
//    times and compares it against 27 each time; the first
//    check (type 27 with a null m_pEntity) is redundant with
//    the IsEffectActive dereference that follows it.
//  - IsEffectActive (also inlined into AffectsPed in the
//    original) null-checks nothing: entity, its model info
//    and effect are all dereferenced, the 2d-effect count
//    byte is re-read every iteration, and the loop exits
//    early on the first match.
//  - AffectsPed's last path queues an IK look-at at the
//    effect position and then returns false anyway, so the
//    ped is never "affected" on that path; only m_forceUse
//    or the second percentage roll return true.
//  - CloneEditable goes through the plain constructor, so
//    the editable-response fields reset (task 200, facial
//    -1, witnessed-first-hand true, accumulated time 0)
//    instead of being copied; a full event pool makes
//    operator new return nullptr and the constructor then
//    writes through it.
//
// CPed/CEntity/C2dEffect and friends stay opaque; fields are
// reached by offset and functions called through asm-labelled
// externals, like the other reversed classes. Field-name
// comments are INFERENSI unless they are DWARF members of
// CEventAttractor.

#include "EventAttractor.h"

#include <cstdlib> // rand, as in the original (rand@LIBC)

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CBaseModelInfo__Get2dEffect(void*, int32)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi"); // 0x45B5DC
void* CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPedIntelligence__FindTaskByType(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi"); // 0x5BC444
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi"); // 0x4F0454
void* CPopulation__PedMICanBeCreatedAtThisAttractor(int32, char*)
    asm("_ZN11CPopulation32PedMICanBeCreatedAtThisAttractorEiPc"); // 0x5CF4DC
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
void* IKChainManager__IsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed"); // 0x5D3808
void IKChainManager__LookAt(void*, char*, void*, void*, int32,
                            int32, float*, uint8, float, int32,
                            int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih"); // 0x5D3884
void* CPlaceable__AllocateMatrix(void*)
    asm("_ZN10CPlaceable14AllocateMatrixEv"); // 0x4EBFD8
void* CSimpleTransform__UpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix"); // 0x4EBCA8

struct Vec3 {
    float x, y, z;
};
// CMatrix * CVector, returned in s0..s2 in the original.
Vec3 CMatrix__MulVec(const void*, const void*)
    asm("_ZmlRK7CMatrixRK7CVector"); // 0x53906C

// ---- External data ----
extern void* CModelInfo__ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern float CWeather__Rain asm("_ZN8CWeather4RainE"); // 0xD21720
extern char g_ikChainMan asm("g_ikChainMan");          // 0xC98340

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Bool results are tested on bit 0 (tbz) or the low byte
// (and #0xff) in the original, never normalised first.
bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}
bool lowByte(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 0xFF) != 0;
}

// (rand() & 0xFFFF) / 65536 * scale, truncated toward zero
// (fcvtzs). Constants TERAMATI from .rodata: 1/65536 at
// 0x71354C, 100.0f at 0x738F6C, 2000.0f at 0x74483C.
int32 RandScaled(float scale) {
    const float r = static_cast<float>(std::rand() & 0xFFFF);
    return static_cast<int32>(r * (1.0f / 65536.0f) * scale);
}

} // namespace

// 0x447B10 — base fields as inlined there: accumulated time
// 0, not persistent, witnessed first hand, task 200, facial
// -1 (all from the CEvent/CEventEditableResponse ctors).
CEventAttractor::CEventAttractor(C2dEffect* effect,
                                 CEntity* entity, uint8 forceUse)
    : m_pEffect(effect), m_pEntity(entity), m_forceUse(forceUse) {
    if (m_pEntity)
        ext::CEntity__RegisterReference(m_pEntity, &m_pEntity);
}

// D1/D2 0x447B50; D0 0x447B78 additionally runs the inlined
// CEvent::operator delete pool free, which the
// compiler-emitted deleting destructor does through the
// inherited operator delete.
CEventAttractor::~CEventAttractor() {
    if (m_pEntity)
        ext::CEntity__CleanUpOldReference(m_pEntity, &m_pEntity);
}

// 0x44DCB4
int32 CEventAttractor::GetEventType() const { return 27; }

// 0x44DCBC
int32 CEventAttractor::GetEventPriority() const { return 0; }

// 0x44DCC4
int32 CEventAttractor::GetLifeTime() const { return 0; }

// 0x44DCCC — plain re-construction, see quirk note above.
CEvent* CEventAttractor::CloneEditable() const {
    return new CEventAttractor(m_pEffect, m_pEntity, m_forceUse);
}

// 0x447C00. INFERENSI field names: entity +0x32 is the model
// index, model info +0x27 its 2d-effect count, effect +0x0C
// its type (3 = attractor).
bool CEventAttractor::IsEffectActive(const CEntity* entity,
                                     const C2dEffect* effect) {
    void* modelInfo =
        ext::CModelInfo__ms_modelInfoPtrs[field<int16>(entity, 0x32)];
    int32 active = 0;
    if (field<uint8>(modelInfo, 0x27) != 0) {
        for (int32 i = 0;;) {
            const void* candidate =
                ext::CBaseModelInfo__Get2dEffect(modelInfo, i);
            const int32 match =
                (field<uint8>(effect, 0x0C) == 3 &&
                 candidate == effect)
                    ? 1
                    : 0;
            active |= match;
            if (match == 1)
                break; // early exit (quirk TERAMATI)
            ++i;
            if (!(i < field<uint8>(modelInfo, 0x27)))
                break;
        }
    }
    return (active & 1) != 0;
}

// 0x447C88. INFERENSI field names: ped +0x538 intelligence
// (its +0x08 the task manager), ped +0x720 ped type (6 =
// player), ped +0x32 model index, wanted +0x2C a wanted
// level/count, effect +0x34 attractor subtype, +0x35/+0x36
// percentage chances, +0x38 a name string, entity +0x18 its
// matrix and +0x08 its simple transform; the effect itself
// is passed where a CVector position is expected, so its
// position sits at +0x00.
bool CEventAttractor::AffectsPed(CPed* ped) const {
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    // Virtual slot 2, called again below (quirk TERAMATI).
    if (GetEventType() == 27 && !m_pEntity)
        return false;
    if (GetEventType() == 27 &&
        !IsEffectActive(m_pEntity, m_pEffect))
        return false;

    const void* intelligence = field<const void*>(ped, 0x538);
    if (ext::CPedIntelligence__FindTaskByType(intelligence, 1215))
        return false;

    if (field<int32>(ped, 0x720) == 6 && GetEventType() == 27) {
        const void* wanted = ext::FindPlayerWanted(-1);
        if (field<int32>(wanted, 0x2C) != 0)
            return false;
        if (field<uint8>(m_pEffect, 0x34) != 5)
            return false;
        if (!bit0(ext::CPopulation__PedMICanBeCreatedAtThisAttractor(
                field<int16>(ped, 0x32),
                const_cast<char*>(
                    static_cast<const char*>(
                        static_cast<const void*>(m_pEffect))) +
                    0x38)))
            return false;
    }

    const void* task = ext::CTaskManager__GetActiveTask(
        static_cast<const char*>(intelligence) + 0x08);
    if (task && !m_forceUse) {
        // Virtual slot 5 of the task (INFERENSI GetTaskType).
        using GetTaskTypeFn = int32 (*)(const void*);
        const GetTaskTypeFn getTaskType =
            field<GetTaskTypeFn>(field<const void*>(task, 0), 0x28);
        if (getTaskType(task) == 233)
            return false;
    }

    // 0.2f TERAMATI from .rodata 0x7109C0; NaN rain proceeds,
    // as fcmp/b.lt does in the original.
    if (field<uint8>(m_pEffect, 0x34) == 4 &&
        ext::CWeather__Rain < 0.2f)
        return false;

    if (m_forceUse)
        return true;

    if (RandScaled(100.0f) >= field<uint8>(m_pEffect, 0x35))
        return false;
    if (RandScaled(100.0f) >= field<uint8>(m_pEffect, 0x36))
        return true;

    if (lowByte(ext::IKChainManager__IsLooking(&ext::g_ikChainMan,
                                               ped)))
        return false;

    const int32 duration = RandScaled(2000.0f) + 2000;
    void* entity = m_pEntity;
    void* matrix = field<void*>(entity, 0x18);
    if (!matrix) {
        ext::CPlaceable__AllocateMatrix(entity);
        matrix = field<void*>(entity, 0x18);
        ext::CSimpleTransform__UpdateMatrix(
            static_cast<const char*>(entity) + 0x08, matrix);
        matrix = field<void*>(entity, 0x18);
    }
    ext::Vec3 pos = ext::CMatrix__MulVec(matrix, m_pEffect);
    ext::IKChainManager__LookAt(
        &ext::g_ikChainMan, const_cast<char*>("CEventAttractor"),
        ped, nullptr, duration, -1, &pos.x, 0, 0.25f, 500, 3, 0);
    return false; // look-at queued, still false (quirk TERAMATI)
}
