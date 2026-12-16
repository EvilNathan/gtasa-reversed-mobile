#include "Bridge.h"

// CBridge — see Bridge.h. Status: reversed, NOT verified.
// Every body below is the whole original function (TERAMATI
// disassembly of the locked build): the bridge system is
// stubbed out, so nothing here reads or writes the statics.

// Statics: .bss in the original (TERAMATI symbol table,
// 0x9767C8..0x9767FC), hence zero-initialised here too.
uint32 CBridge::TimeOfBridgeBecomingOperational;
int32 CBridge::State;
int32 CBridge::OldState;
float CBridge::OldLift;
CEntity* CBridge::pLiftPart;
CEntity* CBridge::pLiftRoad;
CEntity* CBridge::pWeight;
float CBridge::DefaultZLiftPart;
float CBridge::DefaultZLiftRoad;
float CBridge::DefaultZLiftWeight;

// 0x3A6BA8: bare `ret` — does not reset State/statics (quirk
// kept: callers cannot rely on Init clearing anything).
void CBridge::Init() {}

// 0x3A6BAC: bare `ret`.
void CBridge::Update() {}

// 0x3A6BB0: mov w0, wzr; ret — always false, whatever State is.
bool CBridge::ShouldLightsBeFlashing() { return false; }

// 0x3A6BB8: bare `ret` — pLiftPart/pLiftRoad/pWeight and the
// DefaultZ* statics are never populated by this build.
void CBridge::FindBridgeEntities() {}

// 0x3A6BBC: mov w0, wzr; ret — always false for every model.
bool CBridge::ThisIsABridgeObjectMovingUp(uint32 modelIndex) {
    (void)modelIndex;
    return false;
}
