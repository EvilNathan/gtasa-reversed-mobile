#pragma once

#include "BugstarInterface.h"

// CBugstarPC — Bugstar/BugstarPC.cpp in the original (DWARF
// BugstarPC.h:8, byte_size 0xE8, same as the base: no own members).
// All 3 ledger symbols reimplemented in BugstarPC.cpp from the
// arm64 disassembly at 0x49E744..0x49E900. Status: reversed, NOT
// yet verified on device.
//
// Vtable _ZTV10CBugstarPC @ 0x82F948, address point +0x10
// (relocations TERAMATI): slot 0 CBugstarInterface D2 (inherited),
// slot 1 CBugstarPC D0 0x49E8DC, slot 2 Init 0x49E744, slot 3
// CBugstarInterface::Term (inherited), slot 4 ReadConfigData
// 0x49E758, slot 5 CBugstarInterface::ParseParameterLine
// (inherited).
//
// The ctor (DWARF BugstarPC.h:11) has no ledger symbol, so it was
// inline in the original; INFERENSI it only forwards the network
// pointer to the base, like the base ctor stores it.
class CBugstarPC : public CBugstarInterface {
public:
    CBugstarPC(CBugstarNetwork* network)
        : CBugstarInterface(network) {}
    // No dtor declared (INFERENSI from the symbol set): the
    // implicit one emits only the weak D0 at 0x49E8DC (base D2,
    // then operator delete); D1/D2 fold into the base D2, which
    // is what vtable slot 0 points at.
    void Init() override;           // slot 2
    void ReadConfigData() override; // slot 4
};

VALIDATE_SIZE(CBugstarPC, 0xE8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBugstarPC, m_network, 0x08);
VALIDATE_OFFSET(CBugstarPC, m_port, 0x10);
VALIDATE_OFFSET(CBugstarPC, m_socket, 0x14);
VALIDATE_OFFSET(CBugstarPC, m_method, 0x18);
VALIDATE_OFFSET(CBugstarPC, m_user_name, 0x22);
VALIDATE_OFFSET(CBugstarPC, m_target_name, 0x62);
VALIDATE_OFFSET(CBugstarPC, m_target_ip, 0xA2);
#pragma GCC diagnostic pop
