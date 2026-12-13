// Host tests for CPedGroupIntelligence (reversed, NOT
// verified on device). Externals not yet reversed are stubbed
// here (strong only in this test); no already-reversed
// externals are used. No libc/std::/new/delete/vtable/
// typeinfo stubs: fake objects carry hand-built vtables.
#include "../source/game/Peds/PedGroupIntelligence.h"

#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- fake polymorphic object: vtable + fields at raw offsets ----
struct Fake {
    void** vptr;
    uint8 pad[0x80];
    Fake() : vptr(nullptr) { std::memset(pad, 0, sizeof(pad)); }
};
static void* taskSlots[20] = {};
static void* eventSlots[20] = {};
static void* allocSlots[20] = {};
static int deleteCount = 0;
static void vtDelete(Fake*) { deleteCount++; }

// task: type at +0x40 (past vtable array in this fake layout;
// the code under test only calls vtable slots)
static void* cloneResult = nullptr;
static int32 vtTaskType(Fake* t) { return at<int32>(t, 0x40); }
static void* vtClone(Fake*) { return cloneResult; }
static void initTask(Fake& t, int32 type) {
    taskSlots[1] = (void*)&vtDelete;   // +0x8
    taskSlots[2] = (void*)&vtClone;    // +0x10
    taskSlots[5] = (void*)&vtTaskType; // +0x28
    t.vptr = taskSlots;
    at<int32>(&t, 0x40) = type;
}

// event: type +0x40, inner ptr +0x18, source +0x48,
// affects/editable/canInterrupt bytes +0x50/+0x51/+0x52
static int32 vtEventType(Fake* e) { return at<int32>(e, 0x40); }
static bool vtAffects(Fake* e, void*) { return at<uint8>(e, 0x50); }
static bool vtEditable(Fake* e) { return at<uint8>(e, 0x51); }
static void* vtSource(Fake* e) { return at<void*>(e, 0x48); }
static bool vtCanInterrupt(Fake* e) { return at<uint8>(e, 0x52); }
static void initEvent(Fake& e, int32 type) {
    eventSlots[1] = (void*)&vtDelete;
    eventSlots[2] = (void*)&vtEventType;    // +0x10
    eventSlots[5] = (void*)&vtClone;        // +0x28
    eventSlots[7] = (void*)&vtAffects;      // +0x38
    eventSlots[10] = (void*)&vtEditable;    // +0x50
    eventSlots[11] = (void*)&vtSource;      // +0x58
    eventSlots[16] = (void*)&vtCanInterrupt;// +0x80
    e.vptr = eventSlots;
    at<int32>(&e, 0x40) = type;
    at<uint8>(&e, 0x50) = 1;
}

// allocator: slots 0 AllocateDefaultTasks, 2 AllocateTasks,
// 3 ProcessGroup (result byte +0x40)
static int allocDefaultCount = 0, allocTasksCount = 0, processGroupCount = 0;
static void vtAllocDefault(Fake*, void*, void*) { allocDefaultCount++; }
static void vtAllocTasks(Fake*, void*) { allocTasksCount++; }
static bool vtProcessGroup(Fake* a, void*) {
    processGroupCount++;
    return at<uint8>(a, 0x40);
}
static void initAllocator(Fake& a, bool processResult = true) {
    allocSlots[0] = (void*)&vtAllocDefault;
    allocSlots[1] = (void*)&vtDelete;
    allocSlots[2] = (void*)&vtAllocTasks;
    allocSlots[3] = (void*)&vtProcessGroup;
    a.vptr = allocSlots;
    at<uint8>(&a, 0x40) = processResult;
}

// ---- external stubs (strong, test only) ----
static int pairFlushCount = 0;
extern "C" void stubPairFlush(void* pair) __asm__("_ZN12CPedTaskPair5FlushEv");
extern "C" void stubPairFlush(void* pair) {
    pairFlushCount++;
    auto* p = static_cast<CPedTaskPair*>(pair);
    if (p->m_pTask)
        deleteCount++; // pretend task deleted
    p->m_pPed = nullptr;
    p->m_pTask = nullptr;
    p->m_iSlot = -1;
    p->m_matchID = -1;
    p->m_bUsedTask = false;
}
static Fake playerPed, wantedObj;
extern "C" void* stubFindPlayerPed(int32) __asm__("_Z13FindPlayerPedi");
extern "C" void* stubFindPlayerPed(int32) { return &playerPed; }
extern "C" void* stubFindPlayerWanted(int32) __asm__("_Z16FindPlayerWantedi");
extern "C" void* stubFindPlayerWanted(int32) { return &wantedObj; }
static void* pedsGroupResult = nullptr;
extern "C" void* stubGetPedsGroup(const void*)
    __asm__("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" void* stubGetPedsGroup(const void*) { return pedsGroupResult; }
static void* handlerResult = nullptr;
static int handlerCount = 0;
extern "C" void* stubHandler(const void*, void*)
    __asm__("_ZN18CGroupEventHandler25ComputeEventResponseTasksERK16CEventGroupEventP9CPedGroup");
extern "C" void* stubHandler(const void*, void*) {
    handlerCount++;
    return handlerResult;
}
static bool basePriorityResult = true;
extern "C" bool stubBasePriority(const void*, const void*)
    __asm__("_ZNK16CEventGroupEvent35BaseEventTakesPriorityOverBaseEventERKS_");
extern "C" bool stubBasePriority(const void*, const void*) {
    return basePriorityResult;
}
static int computeRespTypeCount = 0;
extern "C" void stubComputeRespType(void*, void*)
    __asm__("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup");
extern "C" void stubComputeRespType(void*, void*) { computeRespTypeCount++; }
static bool willRespondResult = true;
extern "C" bool stubWillRespond(const void*)
    __asm__("_ZNK22CEventEditableResponse11WillRespondEv");
extern "C" bool stubWillRespond(const void*) { return willRespondResult; }

// allocator singletons: fake objects carrying the real names
extern "C" Fake allocFollowAny __asm__("_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE");
extern "C" Fake allocFollowLim __asm__("_ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE");
extern "C" Fake allocStandStill __asm__("_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE");
extern "C" Fake allocChat __asm__("_ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE");
extern "C" Fake allocSitCar __asm__("_ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE");
extern "C" Fake allocRandom __asm__("_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE");
Fake allocFollowAny, allocFollowLim, allocStandStill, allocChat,
    allocSitCar, allocRandom;

static Fake groupObj;
static CPed** members() { return &at<CPed*>(&groupObj, 0x18); }
static Fake pedA, pedB;

static void setupGroup() {
    groupObj = Fake();
    members()[0] = (CPed*)&pedA;
    members()[1] = (CPed*)&pedB;
}

int main() {
    initAllocator(allocFollowAny); initAllocator(allocFollowLim);
    initAllocator(allocStandStill); initAllocator(allocChat);
    initAllocator(allocSitCar); initAllocator(allocRandom);
    setupGroup();

    // ctor: quirk — group/current/highest untouched
    alignas(8) static uint8 buf[sizeof(CPedGroupIntelligence)];
    std::memset(buf, 0xAB, sizeof(buf));
    auto* gi = new (buf) CPedGroupIntelligence();
    CHECK(at<void*>(gi, 0) == (void*)(uintptr_t)0xABABABABABABABABull);
    CHECK(at<void*>(gi, 8) == (void*)(uintptr_t)0xABABABABABABABABull);
    CHECK(gi->m_iDecisionMaker == -1 && gi->m_iSequenceTaskID == -1);
    CHECK(gi->m_pPrimaryTaskAllocator == nullptr);
    CHECK((void*)gi->m_pDefaultTaskAllocator == (void*)&allocStandStill);
    CHECK(gi->m_pedTaskPairs[3].m_iSlot == -1);
    gi->m_pPedGroup = (CPedGroup*)&groupObj;
    gi->m_pCurrentEvent = nullptr;
    gi->m_pHighestPriorityEvent = nullptr;

    // SetTask / GetTask / slot, same-type keep, force replace
    gi->m_pedTaskPairs[0].m_pPed = (CPed*)&pedA;
    Fake task1, task2, cloned;
    initTask(task1, 10); initTask(task2, 10); initTask(cloned, 10);
    cloneResult = &cloned;
    gi->SetTask((CPed*)&pedA, *(CTask*)&task1, gi->m_pedTaskPairs, 3, false);
    CHECK(gi->GetTask((CPed*)&pedA, gi->m_pedTaskPairs) == (CTask*)&cloned);
    CHECK(gi->GetTaskSlot((CPed*)&pedA, gi->m_pedTaskPairs) == 3);
    deleteCount = 0;
    Fake cloned2; initTask(cloned2, 10); cloneResult = &cloned2;
    gi->SetTask((CPed*)&pedA, *(CTask*)&task2, gi->m_pedTaskPairs, 4, false);
    CHECK(gi->m_pedTaskPairs[0].m_pTask == (CTask*)&cloned); // kept
    gi->SetTask((CPed*)&pedA, *(CTask*)&task2, gi->m_pedTaskPairs, 4, true);
    CHECK(gi->m_pedTaskPairs[0].m_pTask == (CTask*)&cloned2);
    CHECK(deleteCount == 1); // old deleted
    CHECK(gi->GetTask((CPed*)&pedB, gi->m_pedTaskPairs) == nullptr);
    CHECK(gi->GetTaskSlot((CPed*)&pedB, gi->m_pedTaskPairs) == -1);

    // GetTaskMain priority: script > primary > default
    gi->m_scriptCommandPedTaskPairs[0].m_pPed = (CPed*)&pedA;
    gi->m_defaultPedTaskPairs[0].m_pPed = (CPed*)&pedA;
    Fake defTask; initTask(defTask, 1);
    gi->m_defaultPedTaskPairs[0].m_pTask = (CTask*)&defTask;
    CHECK(gi->GetTaskMain((CPed*)&pedA) == (CTask*)&cloned2);
    Fake scriptTask; initTask(scriptTask, 2);
    gi->m_scriptCommandPedTaskPairs[0].m_pTask = (CTask*)&scriptTask;
    CHECK(gi->GetTaskMain((CPed*)&pedA) == (CTask*)&scriptTask);
    CHECK(gi->IsGroupResponding());

    // ReportFinishedTask: script match true; secondary quirk false
    deleteCount = 0;
    CHECK(gi->ReportFinishedTask((CPed*)&pedA, *(CTask*)&scriptTask));
    CHECK(gi->m_scriptCommandPedTaskPairs[0].m_pTask == nullptr);
    gi->m_secondaryPedTaskPairs[0].m_pPed = (CPed*)&pedA;
    Fake secTask; initTask(secTask, 7);
    gi->m_secondaryPedTaskPairs[0].m_pTask = (CTask*)&secTask;
    gi->m_pedTaskPairs[0].m_pTask = nullptr;
    CHECK(!gi->ReportFinishedTask((CPed*)&pedA, *(CTask*)&secTask));
    CHECK(gi->m_secondaryPedTaskPairs[0].m_pTask == nullptr);

    // AddEvent: type gate, member-source gate, clone to highest
    Fake ev, inner, evClone;
    initEvent(ev, 47); initEvent(inner, 5); initEvent(evClone, 47);
    at<void*>(&ev, 0x18) = &inner;
    at<void*>(&evClone, 0x18) = &inner;
    cloneResult = &evClone;
    CHECK(gi->AddEvent(*(CEvent*)&ev));
    CHECK(gi->m_pHighestPriorityEvent == (CEventGroupEvent*)&evClone);
    at<void*>(&inner, 0x48) = &pedA;      // source is member
    at<uint8>(&pedA, 0x5A) = 3;           // ped entity
    CHECK(!gi->AddEvent(*(CEvent*)&ev));
    at<void*>(&inner, 0x48) = nullptr;
    at<int32>(&ev, 0x40) = 46;
    CHECK(!gi->AddEvent(*(CEvent*)&ev));
    at<int32>(&ev, 0x40) = 47;
    at<uint8>(&inner, 0x51) = 1;          // editable response
    willRespondResult = false;
    CHECK(!gi->AddEvent(*(CEvent*)&ev));
    CHECK(computeRespTypeCount == 1);
    willRespondResult = true;
    basePriorityResult = false;
    CHECK(!gi->AddEvent(*(CEvent*)&ev));
    basePriorityResult = true;
    at<uint8>(&inner, 0x51) = 0;

    // IsCurrentEventValid quirk
    Fake curEv, curInner;
    initEvent(curEv, 47); initEvent(curInner, 71);
    at<void*>(&curEv, 0x18) = &curInner;
    at<void*>(&curInner, 0x48) = &pedA;
    gi->m_pCurrentEvent = (CEventGroupEvent*)&curEv;
    CHECK(!gi->IsCurrentEventValid());
    at<int32>(&curInner, 0x40) = 70;
    CHECK(gi->IsCurrentEventValid());

    // SetDefaultTaskAllocatorType table + out of range
    allocDefaultCount = 0;
    gi->SetDefaultTaskAllocatorType(3);
    CHECK((void*)gi->m_pDefaultTaskAllocator == (void*)&allocChat);
    CHECK(allocDefaultCount == 1);
    gi->SetDefaultTaskAllocatorType(6);
    CHECK(gi->m_pDefaultTaskAllocator == nullptr);
    gi->SetDefaultTaskAllocatorType(-1);
    CHECK(gi->m_pDefaultTaskAllocator == nullptr);

    // ProcessIgnorePlayerGroup: wanted bit + player is member[7]
    at<uint8>(&wantedObj, 0x1E) = 4;
    members()[7] = (CPed*)&playerPed;
    Fake respAlloc; initAllocator(respAlloc);
    gi->m_pEventResponseTaskAllocator = (CTaskAllocator*)&respAlloc;
    deleteCount = 0;
    gi->ProcessIgnorePlayerGroup();
    CHECK(gi->m_pCurrentEvent == nullptr);
    CHECK(gi->m_pEventResponseTaskAllocator == nullptr);
    CHECK(deleteCount == 2);
    members()[7] = nullptr;
    at<uint8>(&wantedObj, 0x1E) = 0;

    // Process: membership sync + promote highest, handler alloc
    setupGroup();
    gi->m_pHighestPriorityEvent = (CEventGroupEvent*)&evClone;
    at<void*>(&evClone, 0x18) = &inner;
    Fake handlerAlloc; initAllocator(handlerAlloc);
    handlerResult = &handlerAlloc;
    handlerCount = 0;
    gi->Process();
    CHECK(gi->m_pedTaskPairs[0].m_pPed == (CPed*)&pedA);
    CHECK(gi->m_pCurrentEvent == (CEventGroupEvent*)&evClone);
    CHECK(gi->m_pHighestPriorityEvent == nullptr);
    CHECK(gi->m_pEventResponseTaskAllocator == (CTaskAllocator*)&handlerAlloc);
    CHECK(handlerCount == 1);

    // Flush: 32 pair flushes, events/allocators deleted, def kept
    gi->m_pDefaultTaskAllocator =
        (const CPedGroupDefaultTaskAllocator*)&allocChat;
    pairFlushCount = 0; deleteCount = 0;
    gi->Flush();
    CHECK(pairFlushCount == 32);
    CHECK(gi->m_pCurrentEvent == nullptr);
    CHECK(gi->m_pEventResponseTaskAllocator == nullptr);
    CHECK((void*)gi->m_pDefaultTaskAllocator == (void*)&allocChat);
    CHECK(gi->m_iDecisionMaker == -1);

    // ComputeScriptCommandTasks: member order remap
    setupGroup();
    gi->m_scriptCommandPedTaskPairs[0].m_pPed = (CPed*)&pedB;
    Fake st; initTask(st, 9);
    gi->m_scriptCommandPedTaskPairs[0].m_pTask = (CTask*)&st;
    gi->ComputeScriptCommandTasks();
    CHECK(gi->m_scriptCommandPedTaskPairs[0].m_pPed == (CPed*)&pedA);
    CHECK(gi->m_scriptCommandPedTaskPairs[0].m_pTask == nullptr);
    CHECK(gi->m_scriptCommandPedTaskPairs[1].m_pPed == (CPed*)&pedB);
    CHECK(gi->m_scriptCommandPedTaskPairs[1].m_pTask == (CTask*)&st);

    gi->~CPedGroupIntelligence();
    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
