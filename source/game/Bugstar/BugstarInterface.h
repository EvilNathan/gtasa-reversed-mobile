#pragma once

#include "../../core/Types.h"

class CBugstarNetwork;

// CBugstarInterface — Bugstar/BugstarInterface.cpp in the original
// (DWARF bugstarinterface.h:108, byte_size 0xE8). All 11 ledger
// symbols reimplemented in BugstarInterface.cpp from the arm64
// disassembly at 0x49DB7C..0x49E744. Status: reversed, NOT yet
// verified on device.
//
// Abstract (TERAMATI): ReadConfigData is pure virtual, so the
// deleting destructor D0 at 0x49DB94 is a bare `brk #1` trap — the
// dynamic type can never be exactly CBugstarInterface — while
// D1/D2 at 0x49DB90 are a bare ret. Vtable _ZTV17CBugstarInterface
// @ 0x82F908, address point +0x10: slot 0 dtor-complete (D2
// relocation), slot 1 dtor-deleting (D0), slot 2 Init, slot 3
// Term, slot 4 ReadConfigData (pure, no relocation in the base
// vtable), slot 5 ParseParameterLine (relocations TERAMATI).
//
// CBugstarNetwork is only forward-declared here; its canonical
// declaration currently lives in Network/NetworkPC.h (that header
// notes it should move to a Bugstar header once this class is
// reversed — not done here, layout/mangling unaffected).
//
// Members and SendData/RecvData/Init/Term/ReadConfigData/
// ParseParameterLine are protected in the original (DWARF); public
// here like CBug so VALIDATE_OFFSET and host tests can name them.
class CBugstarInterface {
public:
    // _vptr at 0x00 (DWARF _vptr$CBugstarInterface).
    CBugstarNetwork* m_network; // 0x08, bugstarinterface.h:127
    unsigned int m_port;        // 0x10, :128
    unsigned int m_socket;      // 0x14, :129
    char m_method[10];          // 0x18, :130
    char m_user_name[64];       // 0x22, :131
    char m_target_name[64];     // 0x62, :132
    char m_target_ip[64];       // 0xA2, :133
    // 0xE2: tail padding to the DWARF size 0xE8.

    // :111. TERAMATI: stores only the vptr and m_network; m_port,
    // m_socket and the char arrays are left uninitialized.
    CBugstarInterface(CBugstarNetwork* network);
    virtual ~CBugstarInterface(); // :112, vtable slot 0/1

    int SendMsg(unsigned int msg_id, void* data,
                unsigned int data_size); // :113
    void CreateBug(float x, float y, float z, char* grid, char* owner,
                   void* screen, unsigned int screen_size); // :114

    virtual void Init();               // :118, slot 2, empty
    virtual void Term();               // :119, slot 3, empty
    virtual void ReadConfigData() = 0; // :120, slot 4, pure
    virtual void ParseParameterLine(char* param); // :121, slot 5

    void SendData(void* data, unsigned int size);   // :123
    void RecvData(void** data, unsigned int* size);  // :124
};

VALIDATE_SIZE(CBugstarInterface, 0xE8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBugstarInterface, m_network, 0x08);
VALIDATE_OFFSET(CBugstarInterface, m_port, 0x10);
VALIDATE_OFFSET(CBugstarInterface, m_socket, 0x14);
VALIDATE_OFFSET(CBugstarInterface, m_method, 0x18);
VALIDATE_OFFSET(CBugstarInterface, m_user_name, 0x22);
VALIDATE_OFFSET(CBugstarInterface, m_target_name, 0x62);
VALIDATE_OFFSET(CBugstarInterface, m_target_ip, 0xA2);
#pragma GCC diagnostic pop
