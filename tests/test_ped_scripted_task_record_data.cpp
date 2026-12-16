// Host test for CPedScriptedTaskRecordData (reversed, not verified).
#include "../source/game/Peds/PedScriptedTaskRecordData.h"

#include <cstdio>
#include <cstring>
#include <new>

// Weak stubs (attribute in front, out-of-line) for the only
// external symbols this TU needs, both already reversed in
// Core/Entity.cpp: CEntity::RegisterReference and
// CEntity::CleanUpOldReference. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct Call {
    char kind; // 'R' register, 'C' clean up
    void* self;
    void* ref;
    // Record snapshot at call time (ref points at m_pPed, 0x18).
    int32 scriptCommand;
    void* event;
    void* task;
    void* ped;
    int32 status;
};
static Call calls[16];
static int callCount = 0;

static void Record(char kind, void* self, void** ref) {
    auto* base = reinterpret_cast<char*>(ref) - 0x18;
    Call& c = calls[callCount++];
    c.kind = kind;
    c.self = self;
    c.ref = ref;
    std::memcpy(&c.scriptCommand, base, 4);
    std::memcpy(&c.event, base + 0x8, sizeof(void*));
    std::memcpy(&c.task, base + 0x10, sizeof(void*));
    std::memcpy(&c.ped, base + 0x18, sizeof(void*));
    std::memcpy(&c.status, base + 0x20, 4);
}

extern "C" __attribute__((weak)) void stub_register_reference(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_register_reference(void* self,
                                                               void** ref) {
    Record('R', self, ref);
}

extern "C" __attribute__((weak)) void stub_clean_up_old_reference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_clean_up_old_reference(void* self,
                                                                   void** ref) {
    Record('C', self, ref);
}

// Fake objects: only their addresses are ever used.
alignas(16) static char pedA[16], pedB[16], eventBuf[16], taskBuf[16];
static CPed* const kPedA = reinterpret_cast<CPed*>(pedA);
static CPed* const kPedB = reinterpret_cast<CPed*>(pedB);
static CEventScriptCommand* const kEvent =
    reinterpret_cast<CEventScriptCommand*>(eventBuf);
static CTask* const kTask = reinterpret_cast<CTask*>(taskBuf);

static bool PaddingUntouched(const CPedScriptedTaskRecordData& r) {
    const auto* b = reinterpret_cast<const unsigned char*>(&r);
    for (int i = 4; i < 8; ++i)
        if (b[i] != 0xAA)
            return false;
    for (int i = 0x24; i < 0x28; ++i)
        if (b[i] != 0xAA)
            return false;
    return true;
}

int main() {
    // Ctor: vacant state, padding untouched.
    alignas(16) unsigned char buf[sizeof(CPedScriptedTaskRecordData)];
    std::memset(buf, 0xAA, sizeof(buf));
    auto* r = new (buf) CPedScriptedTaskRecordData();
    CHECK(r->m_iScriptCommand == -1);
    CHECK(r->m_pEvent == nullptr && r->m_pTask == nullptr);
    CHECK(r->m_pPed == nullptr);
    CHECK(r->m_iStatus == 3);
    CHECK(PaddingUntouched(*r));

    // Flush on a vacant record: no CleanUpOldReference call.
    callCount = 0;
    r->Flush();
    CHECK(callCount == 0);
    CHECK(r->m_iStatus == 3 && r->m_iScriptCommand == -1);

    // Set(event): registers the ped after resetting to vacant.
    callCount = 0;
    r->Set(kPedA, 0x70A, static_cast<const CEventScriptCommand*>(kEvent));
    CHECK(callCount == 1);
    CHECK(calls[0].kind == 'R' && calls[0].self == pedA);
    CHECK(calls[0].ref == &r->m_pPed);
    CHECK(calls[0].scriptCommand == -1 && calls[0].status == 3);
    CHECK(calls[0].event == nullptr && calls[0].task == nullptr);
    CHECK(calls[0].ped == pedA);
    CHECK(r->m_iScriptCommand == 0x70A);
    CHECK(r->m_pEvent == kEvent && r->m_pTask == nullptr);
    CHECK(r->m_pPed == kPedA && r->m_iStatus == 0);
    CHECK(PaddingUntouched(*r));

    // Set(task) over it: old ped cleaned up first (seeing the
    // old record), then the new ped registered.
    callCount = 0;
    r->Set(kPedB, 42, static_cast<const CTask*>(kTask));
    CHECK(callCount == 2);
    CHECK(calls[0].kind == 'C' && calls[0].self == pedA);
    CHECK(calls[0].ref == &r->m_pPed && calls[0].ped == pedA);
    CHECK(calls[0].scriptCommand == 0x70A && calls[0].status == 0);
    CHECK(calls[0].event == eventBuf);
    CHECK(calls[1].kind == 'R' && calls[1].self == pedB);
    CHECK(calls[1].scriptCommand == -1 && calls[1].status == 3);
    CHECK(r->m_iScriptCommand == 42);
    CHECK(r->m_pEvent == nullptr && r->m_pTask == kTask);
    CHECK(r->m_pPed == kPedB && r->m_iStatus == 1);

    // Group / attractor variants differ only in status.
    r->SetAsGroupTask(kPedA, 7, kTask);
    CHECK(r->m_iStatus == 4 && r->m_pTask == kTask && r->m_pPed == kPedA);
    CHECK(r->m_iScriptCommand == 7 && r->m_pEvent == nullptr);
    r->SetAsAttractorScriptTask(kPedB, 8, kTask);
    CHECK(r->m_iStatus == 5 && r->m_pTask == kTask && r->m_pPed == kPedB);
    CHECK(r->m_iScriptCommand == 8 && r->m_pEvent == nullptr);

    // AssociateWithEvent keeps m_pTask (quirk); AssociateWithTask
    // clears m_pEvent. Neither touches ped/command.
    r->AssociateWithEvent(kEvent);
    CHECK(r->m_pEvent == kEvent && r->m_pTask == kTask);
    CHECK(r->m_iStatus == 0 && r->m_pPed == kPedB);
    CHECK(r->m_iScriptCommand == 8);
    r->AssociateWithTask(kTask);
    CHECK(r->m_pEvent == nullptr && r->m_pTask == kTask);
    CHECK(r->m_iStatus == 1 && r->m_pPed == kPedB);

    // Flush with a ped: one cleanup, back to vacant, padding kept.
    callCount = 0;
    r->Flush();
    CHECK(callCount == 1);
    CHECK(calls[0].kind == 'C' && calls[0].self == pedB);
    CHECK(r->m_iScriptCommand == -1 && r->m_iStatus == 3);
    CHECK(r->m_pEvent == nullptr && r->m_pTask == nullptr);
    CHECK(r->m_pPed == nullptr);
    CHECK(PaddingUntouched(*r));

    // No null check on the new ped in Set (quirk): RegisterReference
    // is still called, with a null this. The stub tolerates it;
    // the real CEntity body would not.
    callCount = 0;
    r->Set(nullptr, 1, static_cast<const CTask*>(kTask));
    CHECK(callCount == 1);
    CHECK(calls[0].kind == 'R' && calls[0].self == nullptr);
    CHECK(r->m_pPed == nullptr && r->m_iStatus == 1);

    if (failures == 0)
        std::printf("test_ped_scripted_task_record_data: OK\n");
    return failures ? 1 : 0;
}
