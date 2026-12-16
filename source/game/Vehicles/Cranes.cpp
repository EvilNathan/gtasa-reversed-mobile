// CCranes — see Cranes.h for layout, quirks and claim labels.
// Addresses are the locked arm64 target. Every body below is the
// empty stub the locked build actually contains (TERAMATI);
// parameters are unnamed where the original ignores them.

#include "Cranes.h"

// 0x690878: ret (cranes.cpp:48)
void CCranes::InitCranes() {}

// 0x69087C: mov w0, wzr; ret (cranes.cpp:328)
bool CCranes::IsThisCarPickedUp(float, float, CVehicle*) {
    return false;
}

// 0x690884: ret (cranes.cpp:365)
void CCranes::UpdateCranes() {}

// 0x690888: mov w0, wzr; ret (cranes.cpp:1135)
bool CCranes::IsThisCarBeingCarriedByAnyCrane(CVehicle*) {
    return false;
}

// 0x690890: mov w0, wzr; ret (cranes.cpp:1163)
bool CCranes::IsThisCarBeingTargettedByAnyCrane(CVehicle*) {
    return false;
}

// 0x690898: ret (cranes.cpp:1186). Writes nothing; *size is left
// exactly as the caller set it (quirk, TERAMATI).
void CCranes::Save(uint8*, uint32*) {}
