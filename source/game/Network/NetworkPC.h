#pragma once

#include "../../core/Types.h"

// CNetworkPC — Network/NetworkPC.cpp in the original (DWARF
// NetworkPC.h:9, byte_size 0x8). All 14 ledger symbols
// reimplemented in NetworkPC.cpp from the arm64 disassembly at
// 0x5392F8..0x53936C. Status: reversed, NOT yet verified on device.
//
// This is a stub network backend (TERAMATI): the ctor only stores
// the vtable pointer (0x5392F8, _ZTV10CNetworkPC @ 0x8301C8,
// address point +0x10; typeinfo slot has no relocation, i.e. null —
// RTTI off in the original), the dtor is a bare ret (D0 tail-jumps
// operator delete via PLT 0x2209A0), and every operation returns a
// constant without touching its arguments. The only state is the
// static sm_network_up byte (BSS @ 0xC31CEC), written by
// SetNetworkUp and read by IsNetworkUp; neither the ctor nor
// InitNetwork/ShutdownNetwork touches it (quirk, preserved).
//
// CBugstarNetwork (DWARF Bugstar/BugstarInterface.h:75, byte_size
// 0x8, _vptr at 0x0) is declared here because it has no ledger
// symbols of its own: its ctor/dtor are inline in the original
// header (INFERENSI: DWARF decl lines 78/79, no linkage name, no
// symbols in the binary) and the four operations are pure virtual
// (vtable_elem_location 2..5, matching the CNetworkPC vtable
// relocations at 0x8301D8..0x830200). Move this declaration to a
// Bugstar header when CBugstarInterface is reversed; layout and
// mangling are unaffected.
class CBugstarNetwork {
public:
    CBugstarNetwork() {}
    virtual ~CBugstarNetwork() {}

    virtual unsigned int Connect(unsigned int, char*) = 0;          // slot 2
    virtual unsigned int Disconnect(int) = 0;                       // slot 3
    virtual int SendBytes(int, void*, unsigned long) = 0;          // slot 4
    virtual int RecvBytes(int, void*, unsigned long) = 0;          // slot 5
};

class CNetworkPC : public CBugstarNetwork {
public:
    CNetworkPC();            // NetworkPC.h:12
    ~CNetworkPC() override;  // NetworkPC.h:13, vtable slot 0/1

    unsigned int Connect(unsigned int, char*) override;             // :16
    unsigned int Disconnect(int) override;                          // :17
    int SendBytes(int, void*, unsigned long) override;             // :18
    int RecvBytes(int, void*, unsigned long) override;             // :19

    static void SetNetworkUp(bool up);   // :22
    static bool IsNetworkUp();           // :23
    static bool InitNetwork();           // :25
    static bool ShutdownNetwork();       // :26
    int _CheckError();                   // :28 (non-static, TERAMATI
                                         // artificial this in DWARF)

    static bool sm_network_up;           // :29, libGTASA+0xC31CEC
};

// No data member exists to VALIDATE_OFFSET (only the vptr at 0x0,
// DWARF _vptr$CBugstarNetwork); pin the sizes and the vtable slot
// offsets from the address point instead (relocations TERAMATI).
VALIDATE_SIZE(CBugstarNetwork, 0x8);
VALIDATE_SIZE(CNetworkPC, 0x8);

struct CNetworkPCVTable {
    void* dtor_complete;   // slot 0, 0x53930C
    void* dtor_deleting;   // slot 1, 0x539310
    void* connect;         // slot 2, 0x539350
    void* disconnect;      // slot 3, 0x539358
    void* send_bytes;      // slot 4, 0x539360
    void* recv_bytes;      // slot 5, 0x539368
};
VALIDATE_SIZE(CNetworkPCVTable, 0x30);
VALIDATE_OFFSET(CNetworkPCVTable, dtor_complete, 0x0);
VALIDATE_OFFSET(CNetworkPCVTable, dtor_deleting, 0x8);
VALIDATE_OFFSET(CNetworkPCVTable, connect, 0x10);
VALIDATE_OFFSET(CNetworkPCVTable, disconnect, 0x18);
VALIDATE_OFFSET(CNetworkPCVTable, send_bytes, 0x20);
VALIDATE_OFFSET(CNetworkPCVTable, recv_bytes, 0x28);
