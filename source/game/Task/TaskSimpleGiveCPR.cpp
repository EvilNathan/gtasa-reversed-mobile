// CTaskSimpleGiveCPR — see TaskSimpleGiveCPR.h. Bodies
// reimplemented from the arm64 disassembly at 0x584998
// (CreateTask), 0x621E98..0x62226C and 0x6247E8..0x62495C
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CAccident: +0x00 m_pInjuredPed, +0x08 m_bBeingDealtWith,
//     +0x09 m_bHealed (DWARF Core/Accident.h, size 0x10).
//   CPed: +0x20 clump, +0x538 intelligence* (event group at
//     +0xC8 inside it), +0x585 ped-flag byte (bit 7 tested on
//     the injured ped; name BELUM TERBUKTI), +0x6AC health.
//   CAnimBlendAssociation: +0x34 blend delta.
//   CEvent: vtable slot 2 is GetEventType. CEventRevived is
//     0x10 bytes (DWARF Event/Events.h:1091).

#include "TaskSimpleGiveCPR.h"

#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <new>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void ExtEventRevivedCtor(void* event) asm("_ZN13CEventRevivedC1Ev");
void ExtEventRevivedDtor(void* event) asm("_ZN13CEventRevivedD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");

extern uint8 useDataFence asm("UseDataFence");
extern char gInterestingEvents[] asm("g_InterestingEvents");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// The 0x10 bitfield byte is only ever read-modify-written in
// the original, so its upper bits survive every write here.
uint8& FlagsByte(const CTaskSimpleGiveCPR* task) {
    return At<uint8>(const_cast<CTaskSimpleGiveCPR*>(task), 0x10);
}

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

CTaskSimpleGiveCPR::CTaskSimpleGiveCPR(CAccident* accident)
    : m_pAccident(accident), m_pAnim(nullptr) {
    // m_nMedicInitialHealth deliberately not initialised
    // (quirk, TERAMATI); ProcessPed stores it on first call.
    FlagsByte(this) = (FlagsByte(this) & 0xFC) | 0x01;
}

CTaskSimpleGiveCPR::~CTaskSimpleGiveCPR() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

CTask* CTaskSimpleGiveCPR::Clone() const {
    return new CTaskSimpleGiveCPR(m_pAccident);
}

int32 CTaskSimpleGiveCPR::GetTaskType() const { return 102; }

bool CTaskSimpleGiveCPR::ProcessPed(CPed* ped) {
    uint8 flags = FlagsByte(this);
    if (flags & 0x01) {
        const float health = At<float>(ped, 0x6AC);
        flags &= 0xFE;
        FlagsByte(this) = flags;
        m_nMedicInitialHealth = health;
    }
    if (flags & 0x02) {
        ReviveDeadPed(ped);
        return true;
    }
    if (!m_pAnim)
        StartAnim(ped);
    return false;
}

void CTaskSimpleGiveCPR::ReviveDeadPed(CPed* /*ped*/) const {
    // No null check on m_pAccident (quirk, TERAMATI).
    CPed* injured = At<CPed*>(m_pAccident, 0x00);
    if (!injured)
        return;
    At<uint8>(m_pAccident, 0x09) = 1; // m_bHealed
    if (At<uint8>(injured, 0x585) & 0x80)
        return;
    ExtInterestingEventsAdd(gInterestingEvents, 11, injured);
    alignas(8) char event[0x10];
    ExtEventRevivedCtor(event);
    ExtEventGroupAdd(
        static_cast<char*>(At<void*>(injured, 0x538)) + 0xC8,
        event, false);
    ExtEventRevivedDtor(event);
}

void CTaskSimpleGiveCPR::StartAnim(CPed* ped) {
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), 46, 260, 4.0f));
    // No null check on m_pAnim in the original (quirk kept).
    ExtSetFinishCallback(m_pAnim, FinishGiveCPRAnimCB, this);
}

void CTaskSimpleGiveCPR::FinishGiveCPRAnimCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    auto* task = static_cast<CTaskSimpleGiveCPR*>(data);
    task->m_pAnim = nullptr;
    FlagsByte(task) |= 0x02;
}

bool CTaskSimpleGiveCPR::MakeAbortable(CPed* ped, int32 priority,
                                       const CEvent* event) {
    if (priority != 2) {
        // Event dereferenced without a null check, and
        // GetEventType re-called per comparison (quirks,
        // TERAMATI). Event type names BELUM TERBUKTI.
        for (int32 type : {10, 52, 58, 66, 64, 41, 73}) {
            if (VCall<int32>(event, 2) == type)
                goto abort;
        }
        const float health = At<float>(ped, 0x6AC);
        if (VCall<int32>(event, 2) == 9) {
            // !(health > x) rather than health <= x: the
            // original fcmp + b.le also aborts on NaN health
            // (TERAMATI).
            if (!(health > 10.0f))
                goto abort;
            if (m_nMedicInitialHealth - health >= 40.0f)
                goto abort;
        }
        if (!(health > 0.0f))
            goto abort;
        return false;
    }
abort:
    if (m_pAnim) {
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        At<float>(m_pAnim, 0x34) = -1000.0f;
        m_pAnim = nullptr;
    }
    return true;
}

void CTaskSimpleGiveCPR::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 102) {
        ExtClassSerializeError(102, GetTaskType());
        return;
    }
    // No null check on m_pAccident (quirk, TERAMATI).
    CPed* injured = At<CPed*>(m_pAccident, 0x00);
    SaveValue<int32>(injured ? ExtGetPedRef(injured) : -1);
}

CTask* CTaskSimpleGiveCPR::CreateTask() {
    const int32 pedRef = LoadValue<int32>();
    CPed* injured =
        pedRef == -1 ? nullptr : static_cast<CPed*>(ExtGetPed(pedRef));
    // Allocation order TERAMATI: task first, then the accident
    // (global operator new, both bools zeroed by one 16-bit
    // store, padding after them untouched).
    void* taskMem = CTask::operator new(sizeof(CTaskSimpleGiveCPR));
    void* accidentMem = ::operator new(0x10);
    At<CPed*>(accidentMem, 0x00) = injured;
    At<uint16>(accidentMem, 0x08) = 0;
    return ::new (taskMem) CTaskSimpleGiveCPR(
        static_cast<CAccident*>(accidentMem));
}
