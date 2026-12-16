#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// FxPrim_c — original decl Effects/fxPrim.h:145, bodies
// Effects/fxPrim.cpp:297/309/320 (DWARF). All 5 ledger
// FxPrim_c rows are reimplemented in FxPrim.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified): ctor C2 0x43EBD4,
// dtor D1/D2 0x43EBF4, D0 0x43EC0C, Enable 0x43EC10.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled
// uint8 here (same ABI/mangling `h`, not bool `b`).
//
// Layout (TERAMATI, DWARF byte_size 0x20): vptr 0x00,
// m_bpPtr 0x08 (FxPrimBP_c*), m_fxSysPtr 0x10 (FxSystem_c*),
// m_enabled 0x18 (bool8). 0x19..0x1F is tail padding with NO
// explicit pad member: the derived FxEmitter_c reuses it for
// m_particleCount (float) at 0x1C, which only reproduces
// without a pad array (with m_pad19[7] the derived member
// would land at 0x20 and the derived size would be 0x28).
//
// Everything is protected (TERAMATI, DWARF accessibility on
// every member and method): ctor (fxPrim.h:161), dtor (162),
// Init (165), Update (167), Reset (169), both AddParticle
// overloads (171/172), Enable (174), and the three data
// members (184/185/187). The dtor and all five virtuals are
// pure virtual (TERAMATI: DWARF virtuality + vtable_elem
// 0/2/3/4/5/6, and every slot of the weak vtable
// _ZTV8FxPrim_c at 0x82CB10 relocates to __cxa_pure_virtual;
// offset-to-top and typeinfo words are 0, i.e. no RTTI).
// Hence only the C2 ctor symbol exists (no C1) and D0 is a
// bare `brk #1` trap that can never be reached through the
// abstract vtable. The pure-virtual dtor still has the
// out-of-line body below, run from derived dtors.
//
// QUIRKS preserved (TERAMATI):
// - Ctor nulls m_bpPtr/m_fxSysPtr and sets m_enabled = 1;
//   the tail padding 0x19..0x1F is left untouched.
// - Dtor nulls m_bpPtr/m_fxSysPtr again but does NOT touch
//   m_enabled (or the tail padding).
// - Enable stores the raw byte: no bool normalisation, so
//   Enable(0xAB) leaves m_enabled == 0xAB.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxEmitter.h and Fx/FxSystem.h each define
// their own FxPrim_c WITH m_pad19[7] after m_enabled and
// with everything public (FxEmitter.h also spells the
// virtuals non-pure; FxSystem.h spells them pure);
// Fx/FxEmitter_c.h defines a third copy, public and
// non-pure but correctly without the pad. This header is
// the canonical layout/access/purity; at integration the
// three stand-ins must be deleted in favour of it. Known
// integration fallout (BELUM TERBUKTI how the original
// spelled it — no DW_TAG_friend in the class DIE): the
// protected ctor/abstract class breaks FxEmitter.cpp's
// placement-new of a bare FxPrim_c in CreateInstance (the
// original must have raw-allocated and swapped the vtable,
// INFERENSI), and protected m_enabled/Enable/m_bpPtr break
// the external accesses in FxSystem.cpp (prim->m_enabled,
// prim->Enable(...)) and FxEmitter_c.cpp (prim->m_bpPtr).

class FxPrimBP_c;
class FxSystem_c;
class FxPrtMult_c;

class FxPrim_c {
protected:
    FxPrimBP_c* m_bpPtr;    // 0x08
    FxSystem_c* m_fxSysPtr; // 0x10
    uint8 m_enabled;        // 0x18 (bool8)
    // 0x19..0x1F tail padding, reused by FxEmitter_c

    FxPrim_c();           // C2 0x43EBD4
    virtual ~FxPrim_c() = 0; // D1/D2 0x43EBF4, D0 0x43EC0C
    virtual uint8 Init(FxPrimBP_c* bp, FxSystem_c* system) = 0;
    virtual void Update(float currTime, float deltaTime) = 0;
    virtual void Reset() = 0;
    virtual void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                             FxPrtMult_c* mult, float b,
                             float c, uint8 d) = 0;
    virtual void AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                             float a, FxPrtMult_c* mult,
                             float b, float c, uint8 d) = 0;
    void Enable(uint8 enable); // 0x43EC10, non-virtual
};
VALIDATE_SIZE(FxPrim_c, 0x20);
// Protected members: validate through a derived shell.
struct FxPrimLayoutCheck : FxPrim_c {
    static void Check() {
        VALIDATE_OFFSET(FxPrimLayoutCheck, m_bpPtr, 0x8);
        VALIDATE_OFFSET(FxPrimLayoutCheck, m_fxSysPtr, 0x10);
        VALIDATE_OFFSET(FxPrimLayoutCheck, m_enabled, 0x18);
    }
};

#pragma GCC diagnostic pop
