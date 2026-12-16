#pragma once

#include "Event.h" // canonical CEvent / CPed / CEntity decls

// CEventSource — original Event/EventSources.h:4 (DWARF,
// byte_size 0x01, no data members, no vtable). The class's
// only symbol in the locked arm64 build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified; nm finds exactly one
// CEventSource symbol) is ComputeEventSourceType at
// 0x450048, reimplemented in EventSource.cpp from the
// disassembly. Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// The DWARF-declared ctor (EventSources.h:8) has no symbol
// in this build; it is declared to match DWARF and left
// undefined here, its body BELUM TERBUKTI. Whether the
// original header declares further members between :8 and
// :20 is likewise BELUM TERBUKTI (no symbols either way).
//
// Integration conflicts (do not edit those files from here):
// EventEditableResponse.cpp and
// tests/test_event_editable_response.cpp reach
// ComputeEventSourceType through their own asm-labelled
// external, and tests/collision_stubs.cpp carries a weak
// stub for it; replace/drop those in favour of this header
// when integrating.

class CEventSource {
public:
    CEventSource(); // DWARF EventSources.h:8, no symbol

    // 0x450048, static (x0 = event, x1 = ped; no this).
    // Classifies the event's source entity relative to ped:
    //   0  no source entity, or source is not a ped, or a
    //      ped that is neither threat, friend nor player
    //   1  source ped IsPlayer (only reached if not 2/3)
    //   2  ped's intelligence IsFriendlyWith(source)
    //   3  ped's intelligence IsThreatenedBy(source)
    // The numeric mapping and check order (threat, then
    // friend, then player) are TERAMATI; any original enum
    // names for these values are BELUM TERBUKTI.
    static int32 ComputeEventSourceType(const CEvent& event,
                                        const CPed& ped);
};

VALIDATE_SIZE(CEventSource, 0x1);
