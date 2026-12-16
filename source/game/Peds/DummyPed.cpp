// CDummyPed reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. The only externals are the CDummy base ctor/dtor
// and its inherited pool operator delete (Core/Dummy.cpp,
// already reversed).

#include "DummyPed.h"

// 0x59491C (C1/C2): CDummy::CDummy() (PLT call, TERAMATI),
// then the vptr store — nothing else. Quirk (TERAMATI):
// m_nPedType (+0x5C) and m_nPedOccupation (+0x60) are NOT
// initialised; they keep whatever the storage held until
// SetPedType/SetPedOccupation runs. A defaulted ctor over
// the CDummy base reproduces this exactly (the members have
// no initialisers in DummyPed.h).
CDummyPed::CDummyPed() = default;

// 0x59494C (D1/D2): a bare tail-branch to CDummy::~CDummy
// (D2); the deleting destructor D0 0x594950 runs the same
// base dtor and then tail-calls the inherited
// CDummy::operator delete (pool free). A defaulted
// destructor reproduces both.
CDummyPed::~CDummyPed() = default;
