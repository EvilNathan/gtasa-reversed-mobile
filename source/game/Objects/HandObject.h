#pragma once

#include "Object.h" // CObject (canonical base, incl. CPhysical/CEntity)

// CHandObject — original in Objects/HandObject.cpp (DWARF decl
// Objects/HandObject.h:13, size 0x218). All 6 ledger CHandObject
// rows (ctor C1/C2 alias pair 0x53B414, ProcessControl 0x53B5A4,
// PreRender 0x53B614, Render 0x53B7A8, deleting dtor D0 0x53B804)
// are reimplemented in HandObject.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: public CObject at offset 0 (size 0x1F8), then
// m_pOwner/m_boneIndex/m_pTexture/m_firstFrame below; allocation
// inherits CObject::operator new/delete (pool stride 0x220 quirk,
// see Object.h; callers request 0x218). Virtual overrides:
// ProcessControl slot 11, PreRender slot 18, Render slot 19
// (DWARF vtable_elem_location + _ZTV11CHandObject @ 0x8302D0,
// size 0xD0 = 24 slots incl. slot 23
// CPhysical::ProcessEntityCollision, which the CPhysical
// stand-in in Object.h does not declare yet, so the vtable
// emitted from HandObject.cpp has 23 slots until Object.h
// switches to Core/Physical.h — same conflict as Projectile.h).
// The original has no CHandObject D1/D2 symbol: vtable slot 0
// points straight at CObject::~CObject (D2) and slot 1 at the
// CHandObject D0, which calls CObject::~CObject then
// CObject::operator delete. The declared destructor below makes
// the compiler emit D1/D2 as well (folded in the original);
// behaviour is identical. The original binary has no RTTI
// (_ZTI11CHandObject absent).
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - CPed is only forward-declared: Peds/Ped.h carries its own
//   CPhysical stand-in and cannot be included together with
//   Object.h. HandObject.cpp reaches the owner through the
//   CEntity/CPhysical layout (clump +0x20, flags +0x28, model
//   index +0x32, lighting +0x188 — all TERAMATI offsets).
// - Task/TaskSimplePlayHandSignalAnim.cpp still constructs this
//   class through an asm-label extern and raw offsets; point it
//   at this header when integrating.
// - CMirrors::TypeOfMirror, CModelInfo::ms_modelInfoPtrs and
//   RwEngineInstance are reached through asm-label externals in
//   HandObject.cpp (canonical headers Renderer/Mirrors.h and
//   ModelInfo/ModelInfo.h pull in conflicting stand-ins).

// The original binary carries no RTTI for this hierarchy; this
// keeps host builds linkable without stubbing typeinfo (GCC
// only, clang arm64 compile-check is unaffected). It must sit
// before the class definition to take effect.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-rtti")
#endif

class CPed; // Peds/Ped.h (see conflict note above)

class CHandObject : public CObject {
public:
    CPed* m_pOwner;       // 0x1F8
    int32 m_boneIndex;    // 0x200, RpHAnimIDGetIndex result
    // 0x204..0x207 padding
    RwTexture* m_pTexture; // 0x208
    Bool8 m_firstFrame;    // 0x210, DWARF bool8
    // 0x211..0x217 tail padding

    // isLeft selects hand bone id 33 vs 23 (TERAMATI constants;
    // which side each id is, is INFERENSI from the parameter).
    CHandObject(int32 modelIndex, CPed* owner, bool isLeft);
    // C1/C2 0x53B414
    ~CHandObject() override; // D0 0x53B804, D1/D2 folded (above)

    void ProcessControl() override; // slot 11, 0x53B5A4
    void PreRender() override;      // slot 18, 0x53B614
    void Render() override;         // slot 19, 0x53B7A8
};

VALIDATE_SIZE(CHandObject, 0x218);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CHandObject, m_pOwner, 0x1F8);
VALIDATE_OFFSET(CHandObject, m_boneIndex, 0x200);
VALIDATE_OFFSET(CHandObject, m_pTexture, 0x208);
VALIDATE_OFFSET(CHandObject, m_firstFrame, 0x210);
#pragma GCC diagnostic pop
