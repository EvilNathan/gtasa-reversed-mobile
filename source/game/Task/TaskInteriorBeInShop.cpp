#include "TaskInteriorBeInShop.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 position CVector (when no matrix), +0x18
//   matrix ptr, +0x538 intelligence ptr (event group +0xC8
//   inside it, canonical layout in Peds/PedIntelligence.h).
// - CMatrix: +0x30 position CVector.
// - InteriorInfo_t: +0x00 type int8, +0x04 pos (canonical
//   layout in Core/Interior.h).
// - CEventInteriorUseInfo (built inline, as in the original):
//   +0x10 interior, +0x18 info, +0x20 int32 = 0, +0x24
//   uint8 = 0 (field names BELUM TERBUKTI); pad bytes
//   0x25..0x27 untouched.

// Outside extern "C" and the anonymous namespace: CVector by
// value (asm label still pins the original mangled name).
uint8 ExtFindClosestInteriorInfo(void* group, int32 type,
                                 CVector pos, float maxDist,
                                 InteriorInfo_t** info,
                                 Interior_c** interior, float* dist)
    asm("_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorf"
        "PP14InteriorInfo_tPP10Interior_cPf");

namespace {

extern "C" {
// Argument names BELUM TERBUKTI; values TERAMATI at the call
// site (see ScanForStuff).
void ExtLookAt(void* manager, const char* name, void* ped,
               void* entity, int32 a, int32 b, void* pos,
               uint8 c, float d, int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
void ExtEventCtor(void* self) asm("_ZN6CEventC2Ev");
void ExtEventDtor(void* self) asm("_ZN6CEventD2Ev");
void* ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern char ikChainMan asm("g_ikChainMan");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtEventInteriorUseInfo[]
    asm("_ZTV21CEventInteriorUseInfo") __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// (rand() & 0xFFFF) * 2^-16, in [0,1) (TERAMATI constant
// 1.52587890625e-05f at 0x71354C). The ctor's inlined
// CGeneral::GetRandomNumberInRange truncates this scaled by
// 8 (fcvtzs with shift 3), giving a dir of 0..7; the
// ScanForStuff rolls scale by 100.0f (0x738F6C), giving
// 0..99. Multiplication order matches the original fmul
// sequence.
float RandFraction() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}
uint8 RandomDir() {
    return static_cast<uint8>(
        static_cast<int32>(RandFraction() * 8.0f));
}
int32 RandomPercent() {
    return static_cast<int32>(RandFraction() * 100.0f);
}

using Self = CTaskInteriorBeInShop;

} // namespace

// RandomDir() is evaluated before the base ctor runs, as in
// the original (rand() first, then CTaskComplexWander(4, dir,
// true, 0.2f)).
Self::CTaskInteriorBeInShop(InteriorGroup_c* pInteriorGroup)
    : CTaskComplexWander(4, RandomDir(), true, 0.2f),
      m_pInteriorGroup(pInteriorGroup), m_currInteriorInfo(nullptr),
      m_scanForStuff(1) {}

Self::~CTaskInteriorBeInShop() = default;

CTask* Self::Clone() const {
    // Only the group is copied; dir is re-rolled and
    // m_currInteriorInfo/m_scanForStuff reset (quirk, TERAMATI).
    return new Self(m_pInteriorGroup);
}

int32 Self::GetTaskType() const { return 1404; }

int32 Self::GetWanderType() const { return 5; }

void Self::ScanForStuff(CPed* ped) {
    if (!m_scanForStuff)
        return;
    const void* matrix = At<void*>(ped, 0x18);
    const CVector& pos = matrix
        ? At<const CVector>(const_cast<void*>(matrix), 0x30)
        : At<const CVector>(ped, 0x8);
    InteriorInfo_t* info = nullptr;
    Interior_c* interior = nullptr;
    float dist;
    if (!ExtFindClosestInteriorInfo(m_pInteriorGroup, -1, pos,
                                    2.0f, &info, &interior,
                                    &dist))
        return;
    if (info == m_currInteriorInfo)
        return;

    const uint8 type = At<uint8>(info, 0x0);
    bool postEvent = false;
    if (type == 9) {
        if (RandomPercent() >= 81) {
            m_scanForStuff = 0;
            postEvent = true;
        }
    } else if (type == 8) {
        if (RandomPercent() >= 51) {
            postEvent = true;
        } else {
            ExtLookAt(&ikChainMan, "TaskBeInShop", ped, nullptr,
                      3000, -1,
                      static_cast<uint8*>(static_cast<void*>(info)) +
                          0x4,
                      1, 0.25f, 500, 3, 0);
        }
    }
    if (postEvent) {
        // CEventInteriorUseInfo built inline exactly as in the
        // original; added to the ped intelligence's event
        // group (+0xC8) with bPersistent=false, then destroyed.
        alignas(8) char event[0x28];
        ExtEventCtor(event);
        At<void*>(event, 0x10) = interior;
        At<void*>(event, 0x18) = info;
        At<int32>(event, 0x20) = 0;
        At<uint8>(event, 0x24) = 0;
        At<const void*>(event, 0) = vtEventInteriorUseInfo + 0x10;
        void* intelligence = At<void*>(ped, 0x538);
        ExtEventGroupAdd(
            static_cast<uint8*>(intelligence) + 0xC8, event,
            false);
        ExtEventDtor(event);
    }
    m_currInteriorInfo = info;
}
