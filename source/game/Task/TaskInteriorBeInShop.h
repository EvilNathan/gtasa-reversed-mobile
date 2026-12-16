#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander (via
                               // TaskComplexFollowNodeRoute.h ->
                               // TaskAttack.h: CTaskComplex/CTask)

// CTaskInteriorBeInShop — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:142, size 0x50, public
// CTaskComplexWander). All 9 ledger symbols (C1=C2, D1=D2
// aliases; 7 unique addresses) reimplemented in
// TaskInteriorBeInShop.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x6410C0..0x641384 plus GetTaskType 0x64386C and
// GetWanderType 0x643874. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1404 (0x57C), wander type 5 (WANDER_TYPE_SHOP).
// The ped wanders the shop (move state 4, random dir 0..7,
// wander-sensibly, target radius 0.2) and ScanForStuff reacts
// to the closest interior info within 2.0 of the ped: type 8
// (INFERENSI: shelf/goods) mostly makes the ped look at it
// via the IK chain manager, type 9 (INFERENSI: window) mostly
// does nothing, and the remaining percent rolls post a
// CEventInteriorUseInfo to the ped's event group instead.
//
// Quirks kept (TERAMATI): Clone copies only the interior
// group — a fresh random dir is rolled, m_currInteriorInfo
// resets to nullptr and m_scanForStuff to 1; ScanForStuff
// returns without touching m_currInteriorInfo when scanning
// is off, when FindClosestInteriorInfo fails, or when the
// closest info is already m_currInteriorInfo; other info
// types only update m_currInteriorInfo; the type-9 event path
// clears m_scanForStuff, the type-8 event path does not; the
// percent roll is trunc((rand()&0xFFFF)*2^-16*100), so 0..99,
// compared >= 51 (type 8) / >= 81 (type 9); the event is
// built inline (interior +0x10, info +0x18, int +0x20 = 0,
// byte +0x24 = 0, pad 0x25..0x27 untouched; field names
// BELUM TERBUKTI) and added with bPersistent=false.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - The base is CTaskComplexWander, so this header includes
//   TaskComplexWander.h (which pulls in
//   TaskComplexFollowNodeRoute.h and TaskAttack.h).
//   InteriorGroup_c/Interior_c/InteriorInfo_t are only
//   forward-declared: their canonical header Core/Interior.h
//   cannot be included with TaskComplexFollowNodeRoute.h
//   (both define CNodeAddress, Interior.h vs Core/PathFind.h),
//   so the .cpp reaches InteriorInfo_t::type/pos by raw offset
//   (+0x00/+0x04, canonical layout in Core/Interior.h). CPed
//   is forward-declared via TaskAttack.h; ped+0x18 (matrix),
//   ped+0x08 (position) and ped+0x538 (intelligence, event
//   group at +0xC8) are reached by raw offset. Externals are
//   reached via asm labels with the original mangled names;
//   the inline-built event gets its vtable pointer from a
//   weak extern reference to the original vtable symbol, so
//   host tests link without stubbing it.
// - Core/Interior.cpp and tests/test_interior.cpp currently
//   carry local stand-ins of this class (ctor only, derived
//   from CTask), and tests/collision_stubs.cpp has a weak
//   inert stub of the ctor; switch them to this header /
//   drop the stub at dedupe.

class InteriorGroup_c;
class Interior_c;
struct InteriorInfo_t;

class CTaskInteriorBeInShop : public CTaskComplexWander {
public:
    InteriorGroup_c* m_pInteriorGroup;   // 0x38
    InteriorInfo_t* m_currInteriorInfo;  // 0x40
    uint8 m_scanForStuff;                // 0x48 bool8
    uint8 m_pad49[7];                    // 0x49, untouched

    explicit CTaskInteriorBeInShop(
        InteriorGroup_c* pInteriorGroup); // 0x6410C0 (C1/C2)
    ~CTaskInteriorBeInShop() override;    // 0x641138 / D0 0x64113C

    CTask* Clone() const override;         // 0x641160
    int32 GetTaskType() const override;    // 0x64386C, 1404
    int32 GetWanderType() const override;  // 0x643874, 5
    void ScanForStuff(CPed* ped) override; // 0x6411E8
};
VALIDATE_SIZE(CTaskInteriorBeInShop, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorBeInShop, m_pInteriorGroup, 0x38);
VALIDATE_OFFSET(CTaskInteriorBeInShop, m_currInteriorInfo, 0x40);
VALIDATE_OFFSET(CTaskInteriorBeInShop, m_scanForStuff, 0x48);
#pragma GCC diagnostic pop
