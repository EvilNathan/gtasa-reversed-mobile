#pragma once

#include "Event.h" // canonical CEvent

// CInformGroupEventQueue — original Event/Events.h:189 (DWARF
// byte_size 0x01, all-static), bodies in Event/Events.cpp at
// 0x441D38..0x442208. All 8 ledger CInformGroupEventQueue
// symbols are reimplemented in InformGroupEventQueue.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares ms_iQueueSize (h:211, int), CountEvents
// (h:206) and CountTasks(SArray<CTask*>&) (h:207); none has a
// symbol in the target (inlined/dead, INFERENSI) and they are
// not declared here. MAX_QUEUE_SIZE = 8 (h:193).
//
// CInformGroupEvent (Events.h:168, byte_size 0x20) is declared
// here only because ms_informGroupEvents holds it by value;
// its own 7 ledger bodies (0x441AD8..0x441D38) belong to a
// separate reversal and are NOT defined here — only Process()
// is called. Integration conflict: when that class gets its
// own header, move this declaration there and include it.
// Local stand-ins elsewhere (Core/World.cpp,
// Scripts/TheScripts.cpp, asm-labelled externals in
// Core/Game.cpp and Events/EventEditableResponse.cpp, weak
// stubs in tests/collision_stubs.cpp) must give way to this
// header when integrating; not edited from here.

class CPed;
class CPedGroup;

class CInformGroupEvent {
public:
    // Private in the original (DWARF h:183-186, no public
    // accessibility); public here so VALIDATE_OFFSET and host
    // tests can name them. Access does not affect ABI.
    CPed* m_pPedWhoInformed;        // 0x00 (h:183)
    CPedGroup* m_pPedWhoInformedGroup; // 0x08 (h:184)
    CEvent* m_pEvent;               // 0x10 (h:185)
    int32 m_informTime;             // 0x18 (h:186)

    CInformGroupEvent();  // external, 0x441AD8
    ~CInformGroupEvent(); // external, 0x441AEC
    void Process();       // external, 0x441BE8
    void Set(CPed* ped, CPedGroup* group, CEvent* event,
             const int32 delay); // external, 0x441B8C
    void Flush();                // external, 0x441B3C
};

VALIDATE_SIZE(CInformGroupEvent, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CInformGroupEvent, m_pPedWhoInformed, 0x0);
VALIDATE_OFFSET(CInformGroupEvent, m_pPedWhoInformedGroup, 0x8);
VALIDATE_OFFSET(CInformGroupEvent, m_pEvent, 0x10);
VALIDATE_OFFSET(CInformGroupEvent, m_informTime, 0x18);
#pragma GCC diagnostic pop

class CInformGroupEventQueue {
public:
    enum { MAX_QUEUE_SIZE = 8 }; // DWARF Events.h:193

    static CInformGroupEvent
        ms_informGroupEvents[MAX_QUEUE_SIZE]; // 0xA06560, h:212

    CInformGroupEventQueue();  // 0x441D38, empty ret
    ~CInformGroupEventQueue(); // 0x441D3C, empty ret

    // 0x441D40 / 0x441DB4. Byte-identical bodies: Flush()
    // inlined over all 8 entries. The group pointer is NOT
    // cleared (quirk TERAMATI, inherited from
    // CInformGroupEvent::Flush).
    static void Init();
    static void Flush();
    // 0x441E28. False when the same ped already has an event
    // of the same type queued, or no entry has a null event.
    // Types 36/37 get a response-task computation and may be
    // delayed 5000 ms; see .cpp.
    static bool Add(CPed* ped, CPedGroup* group, CEvent* event);
    // 0x4421AC. Process() on each entry, unrolled 0..7.
    static void Process();
};

VALIDATE_SIZE(CInformGroupEventQueue, 0x1);
