#pragma once

#include <cstddef>

#include "Pools.h" // CPool<T,U> + CPools pool statics (canonical)

// CPtrNodeSingleLink — original in Core/PtrList.h:35 (DWARF,
// byte_size 0x10), publicly inheriting CPtrNode (PtrList.h:18,
// byte_size 0x10, inheritance at +0x00; DWARF TERAMATI). Both
// ledger symbols are reimplemented in PtrNodeSingleLink.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting): operator new 0x4F27F0 (128 bytes), operator
// delete 0x4F2870 (60 bytes). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The DWARF also declares a ctor CPtrNodeSingleLink(void*)
// (PtrList.h:38) and Add(CPtrListSingleLink&) (PtrList.h:43),
// but neither has an out-of-line symbol in the locked build
// (nm TERAMATI; ledger lists only the two operators), so they
// were inlined everywhere and are not declared here
// (INFERENSI; their exact bodies are BELUM TERBUKTI).
//
// Members are protected in the original (DWARF); public here
// like the existing copies in World.h/QuadTree.h so callers
// can reach them without a friend list (layout unchanged).
// No vtable (TERAMATI: no virtuals in DWARF).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/World.h defines its own CPtrNode + CPtrNodeSingleLink
//   (layout-only, operators noted external) and Core/QuadTree.h
//   a flat CPtrNodeSingleLink (m_pNext typed
//   CPtrNodeSingleLink* instead of CPtrNode*); neither header
//   can be included together with this one. This header is the
//   full class and should replace those copies.
// - Core/Entity.cpp, Core/QuadTree.cpp, tests/collision_stubs
//   and tests/test_quad_tree_node.cpp reach the two operators
//   through asm-label externals / strong stubs; the real
//   definitions now exist here, so the strong test stubs will
//   collide at link time when this file joins gtarev and must
//   be dropped or made weak by the integrator.

// CPtrNode (PtrList.h:18, size 0x10, DWARF).
class CPtrNode {
public:
    void* m_pVoid;     // 0x00
    CPtrNode* m_pNext; // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);
VALIDATE_OFFSET(CPtrNode, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNode, m_pNext, 0x8);

class CPtrNodeSingleLink : public CPtrNode {
public:
    // 0x4F27F0. Pool allocation from
    // CPools::ms_pPtrNodeSingleLinkPool (0xBC3BA0, GOT
    // relocation TERAMATI); the size argument is ignored and
    // a full pool returns nullptr (TERAMATI), hence noexcept.
    static void* operator new(std::size_t size) noexcept;
    // 0x4F2870. Returns the slot to the same pool; no null or
    // range check (TERAMATI).
    static void operator delete(void* ptr);
};
VALIDATE_SIZE(CPtrNodeSingleLink, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPtrNodeSingleLink, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNodeSingleLink, m_pNext, 0x8);
#pragma GCC diagnostic pop
