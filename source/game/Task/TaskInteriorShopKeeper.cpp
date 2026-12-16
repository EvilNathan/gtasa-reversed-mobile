#include "TaskInteriorShopKeeper.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - InteriorInfo_t: +0x01 beingUsed (uint8 write; canonical
//   layout in Core/Interior.h).
// The CTaskInteriorUseInfo subtask is constructed inline
// exactly as in the original (base ctor call, field stores,
// weak vtable reference, pad bytes 0x2D..0x2F untouched,
// duration always 0); its own ctor at 0x6419F4 stores the
// same fields (cross-checked in TaskInteriorUseInfo.cpp).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
uint8 ExtFindInteriorInfo(void* group, int32 type, void** info,
                          void** interior)
    asm("_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_t"
        "PP10Interior_c");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool loop)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtUseInfo[] asm("_ZTV20CTaskInteriorUseInfo")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskInteriorShopKeeper;

CTask* MakeUseInfo(const Self& self, uint8 doInstantly) {
    void* task = ExtTaskNew(0x30);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0x18) = self.m_pInteriorInfo;
    At<void*>(task, 0x20) = self.m_pInterior;
    At<int32>(task, 0x28) = 0; // duration, always 0 (TERAMATI)
    At<uint8>(task, 0x2C) = doInstantly;
    At<const void*>(task, 0) = vtUseInfo + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskInteriorShopKeeper(InteriorGroup_c* group,
                              uint8 isSetup)
    : m_startServeAnim(0), m_pInteriorGroup(group),
      m_isSetup(isSetup), m_pInteriorInfo(nullptr),
      m_pInterior(nullptr) {}

Self::~CTaskInteriorShopKeeper() {
    if (m_pInteriorInfo)
        At<uint8>(m_pInteriorInfo, 0x1) = 0; // beingUsed
}

CTask* Self::Clone() const {
    // m_startServeAnim is reset by the ctor, not copied
    // (quirk, TERAMATI); both interior pointers are copied.
    Self* clone = new Self(m_pInteriorGroup, m_isSetup);
    clone->m_pInteriorInfo = m_pInteriorInfo;
    clone->m_pInterior = m_pInterior;
    return clone;
}

int32 Self::GetTaskType() const { return 1405; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No search, no beingUsed write, null info passed through
    // (quirk, TERAMATI).
    return MakeUseInfo(*this, 0);
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    if (!m_pInteriorInfo)
        ExtFindInteriorInfo(
            m_pInteriorGroup, 10,
            reinterpret_cast<void**>(&m_pInteriorInfo),
            reinterpret_cast<void**>(&m_pInterior));
    // Return value ignored and no null check: a failed search
    // dereferences null here (quirk, TERAMATI).
    At<uint8>(m_pInteriorInfo, 0x1) = 1; // beingUsed
    uint8 doInstantly;
    if (m_isSetup) {
        doInstantly = 0;
    } else {
        m_isSetup = 1;
        doInstantly = 1;
    }
    return MakeUseInfo(*this, doInstantly);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    if (m_startServeAnim) {
        m_startServeAnim = 0;
        void* task = ExtTaskNew(0x30);
        // Group 86 / anim 327 / blend 4.0 / no loop (TERAMATI;
        // ANIM_INT_SHOP_PED / ANIM_INT_SHOP_SERVE names from
        // Animation/AnimManager.h, INFERENSI).
        ExtRunAnimCtor(task, 86, 327, 4.0f, false);
        return static_cast<CTask*>(task);
    }
    return m_pSubTask;
}
