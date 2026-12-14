#include "NetworkPC.h"

// CNetworkPC bodies from the arm64 disassembly at
// 0x5392F8..0x53936C (locked target, see docs/TARGET.md). Every
// operation is a constant-return stub in the original; argument
// names are not in DWARF, so parameters stay unnamed.

bool CNetworkPC::sm_network_up;  // BSS @ 0xC31CEC, starts false

// 0x5392F8: store vtable address point at [this], nothing else.
// In particular sm_network_up is NOT reset here (quirk).
CNetworkPC::CNetworkPC() {}

// 0x53930C: bare ret (D1/D2); D0 tail-jumps operator delete.
CNetworkPC::~CNetworkPC() {}

// 0x539314: sm_network_up = up & 1 (strb of the masked bool).
void CNetworkPC::SetNetworkUp(bool up) { sm_network_up = up; }

// 0x539328: return the sm_network_up byte (ldrb).
bool CNetworkPC::IsNetworkUp() { return sm_network_up; }

// 0x539338: return true; does not set sm_network_up (quirk).
bool CNetworkPC::InitNetwork() { return true; }

// 0x539348: return true; does not clear sm_network_up (quirk).
bool CNetworkPC::ShutdownNetwork() { return true; }

// 0x539340: return 0.
int CNetworkPC::_CheckError() { return 0; }

// 0x539350: return 0 (no connection is ever made).
unsigned int CNetworkPC::Connect(unsigned int, char*) { return 0; }

// 0x539358: return 1.
unsigned int CNetworkPC::Disconnect(int) { return 1; }

// 0x539360: return 0 (no bytes sent, buffer untouched).
int CNetworkPC::SendBytes(int, void*, unsigned long) { return 0; }

// 0x539368: return 0 (no bytes received, buffer untouched).
int CNetworkPC::RecvBytes(int, void*, unsigned long) { return 0; }
