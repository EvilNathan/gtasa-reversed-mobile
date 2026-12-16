#pragma once

#include "Event.h" // canonical CEvent

// CInformFriendsEventQueue — original Event/Events.h:134 (DWARF
// byte_size 0x01, all-static), bodies in Event/Events.cpp at
// 0x4417B8..0x441AD8. All 8 ledger CInformFriendsEventQueue
// symbols are reimplemented in InformFriendsEventQueue.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares ms_iQueueSize (h:158, int), CountEvents
// (h:153) and CountTasks(SArray<CTask*>&) (h:154); none has a
// symbol in the target (inlined/dead, INFERENSI) and they are
// not declared here.
//
// CInformFriendsEvent (Events.h:114, byte_size 0x18) is declared
// here only because ms_informFriendsEvents holds it by value;
// its own 7 ledger bodies (0x441608..0x4417B8) belong to a
// separate reversal and are NOT defined here. The queue bodies
// inline its Flush/Set/Process logic in the target, so the
// .cpp reproduces that logic inline and never calls them.
// Integration conflict: when that class gets its own header,
// move this declaration there and include it. Local stand-ins
// elsewhere (Core/World.cpp Process-only, Scripts/TheScripts.cpp
// Init-only, asm-labelled externals in Core/Game.cpp and
// Events/EventEditableResponse.cpp, weak stubs in
// tests/collision_stubs.cpp) must give way to this header when
// integrating; not edited from here.

class CPed;

class CInformFriendsEvent {
public:
    // Private in the original (DWARF h:129-131, no public
    // accessibility); public here so VALIDATE_OFFSET and host
    // tests can name them. Access does not affect ABI.
    CPed* m_pPedToInform; // 0x00 (h:129)
    CEvent* m_pEvent;     // 0x08 (h:130)
    int32 m_informTime;   // 0x10 (h:131)
    // 0x14..0x17 tail padding

    CInformFriendsEvent();  // external, 0x441608
    ~CInformFriendsEvent(); // external, 0x441618
    void Process();         // external, 0x441710
    void Set(CPed* ped, CEvent* event,
             const int32 delay); // external, 0x4416B8
    void Flush();                // external, 0x441668
};

VALIDATE_SIZE(CInformFriendsEvent, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CInformFriendsEvent, m_pPedToInform, 0x0);
VALIDATE_OFFSET(CInformFriendsEvent, m_pEvent, 0x8);
VALIDATE_OFFSET(CInformFriendsEvent, m_informTime, 0x10);
#pragma GCC diagnostic pop

class CInformFriendsEventQueue {
public:
    // DWARF Events.h:138.
    enum {
        MAX_QUEUE_SIZE = 8,
        MIN_INFORM_TIME = 300,
        MAX_INFORM_TIME = 800,
    };

    static CInformFriendsEvent
        ms_informFriendsEvents[MAX_QUEUE_SIZE]; // 0xA064A0, h:159

    CInformFriendsEventQueue();  // 0x4417B8, empty ret
    ~CInformFriendsEventQueue(); // 0x4417BC, empty ret

    // 0x4417C0 / 0x441834. Byte-identical bodies: the element
    // Flush() inlined over all 8 entries (Init is not a plain
    // zeroing; it deletes queued events like Flush).
    static void Init();
    static void Flush();
    // 0x4418A8. False when the same ped already has an event
    // of the same type queued, or no entry has a null event.
    // On success the entry is stamped 300..799 ms ahead (see
    // .cpp; MAX_INFORM_TIME is never reached, quirk TERAMATI).
    static bool Add(CPed* ped, CEvent* event);
    // 0x4419DC. Element Process() inlined over all 8 entries:
    // expired entries move their event into the ped's event
    // group; entries with no ped still lose their event.
    static void Process();
};

VALIDATE_SIZE(CInformFriendsEventQueue, 0x1);
