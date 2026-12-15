#pragma once

#include "../../core/Types.h"
#include "Vector.h" // CVector

// CRope + CRopes — originals in Core/Ropes.cpp (DWARF decl
// Core/Ropes.h:27 CRope, Core/Ropes.h:82 CRopes). All 11 ledger
// CRopes symbols are reimplemented in Ropes.cpp from the arm64
// disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11); gta-reversed PC was logic/name
// reference only. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI in Ropes.cpp.
//
// CRope's own 8 methods (Update 0x4F7D1C, Render 0x4F93B8,
// Remove 0x4F9644, CreateHookObjectForRope 0x4F9BA8,
// UpdateWeightInRope 0x4F9C9C, DoControlsApply 0x4FA35C,
// ReleasePickedUpObject 0x4FA3CC, PickUpObject 0x4FA508) are a
// separate ledger class, NOT implemented here; they are only
// declared so CRopes can call Update/Render/
// CreateHookObjectForRope with the original mangled names.
//
// CRopes is static-only (DWARF byte_size 1, no vtable):
// aRopes[8] @ 0xBD3E50, PlayerControlsCrane (Int32) @ 0xBD5850.
// A rope slot is active iff RopeType != 0 (TERAMATI in every
// CRopes loop; Init just zeroes the 8 RopeType bytes).
//
// DWARF also declares inline crane helpers with NO symbol in
// the locked build (GetPlayerToControlDockCrane /
// BuildingSiteCrane / QuarryCrane / LasVegasCrane,
// GetPlayerToNotControlAnyCranes, IsPlayerControllingACrane,
// Ropes.h:102-108). Their PlayerControlsCrane values are
// BELUM TERBUKTI from the CRopes bodies alone (DoControlsApply
// 0x4FA35C pairs RopeType 4/5/7/6 with PlayerControlsCrane
// 1/2/3/4, but which crane name maps to which value is not
// observed here), so they are not declared rather than guessed.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Heli.h and Vehicles/Vehicle.cpp carry minimal
//   CRopes (and Vehicle.cpp a minimal CRope) declarations;
//   replace them with this header. Vehicle.cpp's
//   RegisterRope/FindRope spellings use different parameter
//   types (int/unsigned int/CEntity*) and mangle differently
//   from the real symbols below.
// - Objects/Object.h carries its own CPhysical stand-in, so
//   Ropes.cpp cannot include it next to Core/Physical.h;
//   CObject stays forward-declared here and the hook object
//   is deleted through CEntity's virtual destructor (vtable
//   slot 1, TERAMATI in Shutdown).

// u_native in the original (arch64define.h): unsigned long
// long, NOT uint64_t — the mangled names carry 'y', not 'm'
// (TERAMATI ledger). Same alias as ModelInfo/BaseModelInfo.h.
using u_native = unsigned long long;

class CEntity;   // Core/Entity.h
class CPhysical; // Core/Physical.h
class CObject;   // Objects/Object.h

// CRope (Ropes.h:27, size 0x340, DWARF). No ctor/dtor symbol:
// aRopes is plain .bss storage (TERAMATI, nm 0xBD3E50).
class CRope {
public:
    CVector aCoors[32];            // 0x000
    CVector aSpeeds[32];           // 0x180
    u_native ID;                     // 0x300 (u_native)
    float GroundHeight;            // 0x308
    float m_RopeLength;            // 0x30C
    float m_SegmentLength;         // 0x310
    // 0x314..0x317 padding
    CPhysical* pConnectedTo;       // 0x318
    CObject* m_pWinchHookObject;   // 0x320
    CPhysical* m_pWinchCarriedObject; // 0x328
    float m_fWinchHeight;          // 0x330
    uint32 TimeToBeKeptAliveTill;  // 0x334
    uint8 FixedAtNode;             // 0x338
    uint8 RopeType;                // 0x339 (0 = inactive slot)
    uint8 m_WinchDisabled;         // 0x33A
    // Flag byte at 0x33B, bit order TERAMATI (DWARF bit_offset
    // 7/6/5 = LSB-first bits 0/1/2; RegisterRope sets bit 0,
    // clears bits 0..2 then inserts bSitOnGround at bit 2).
    uint8 bUpdatedThisFrame : 1;   // 0x33B bit 0
    uint8 bWeightInRope : 1;       // 0x33B bit 1
    uint8 bSitOnGround : 1;        // 0x33B bit 2
    // 0x33C..0x33F tail padding

    // Declared only; separate ledger class (see header note).
    bool DoControlsApply();        // 0x4FA35C
    void Update();                 // 0x4F7D1C
    void Render();                 // 0x4F93B8
    void Remove();                 // 0x4F9644
    bool UpdateWeightInRope(CVector pos, float weight,
                            CVector* out); // 0x4F9C9C
    void CreateHookObjectForRope();        // 0x4F9BA8
    void ReleasePickedUpObject();          // 0x4FA3CC
    void PickUpObject(CEntity* entity);    // 0x4FA508
};

VALIDATE_SIZE(CRope, 0x340);
VALIDATE_OFFSET(CRope, aCoors, 0x000);
VALIDATE_OFFSET(CRope, aSpeeds, 0x180);
VALIDATE_OFFSET(CRope, ID, 0x300);
VALIDATE_OFFSET(CRope, GroundHeight, 0x308);
VALIDATE_OFFSET(CRope, m_RopeLength, 0x30C);
VALIDATE_OFFSET(CRope, m_SegmentLength, 0x310);
VALIDATE_OFFSET(CRope, pConnectedTo, 0x318);
VALIDATE_OFFSET(CRope, m_pWinchHookObject, 0x320);
VALIDATE_OFFSET(CRope, m_pWinchCarriedObject, 0x328);
VALIDATE_OFFSET(CRope, m_fWinchHeight, 0x330);
VALIDATE_OFFSET(CRope, TimeToBeKeptAliveTill, 0x334);
VALIDATE_OFFSET(CRope, FixedAtNode, 0x338);
VALIDATE_OFFSET(CRope, RopeType, 0x339);
VALIDATE_OFFSET(CRope, m_WinchDisabled, 0x33A);

// CRopes (Ropes.h:82, size 0x01, static-only, DWARF).
class CRopes {
public:
    static CRope aRopes[8];            // 0xBD3E50
    static int32 PlayerControlsCrane;  // 0xBD5850

    static void Init();     // 0x4F7C0C
    static void Update();   // 0x4F7C54
    static void Render();   // 0x4F92F0
    static void Shutdown(); // 0x4F9564
    // Parameter names INFERENSI from use (TERAMATI behaviour:
    // bSetTime gates TimeToBeKeptAliveTill = CTimer time +
    // time; fixedAtNode is stored verbatim; bSitOnGround goes
    // to the flag byte). Returns 1 on success (new or existing
    // rope), 0 when all 8 slots are active with other IDs —
    // never the slot index (TERAMATI quirk).
    static int32 RegisterRope(u_native id, uint32 type, CVector pos,
                              bool bSetTime, uint8 fixedAtNode,
                              bool bSitOnGround,
                              CPhysical* connectedTo, int32 time);
    // 0x4F96D8
    static void SetSpeedOfTopNode(uint32 id, CVector speed);
    // 0x4F9FC4; id is zero-extended before the ID compare
    // (TERAMATI), so it only matches IDs < 2^32.
    static bool FindCoorsAlongRope(uint32 id, float fraction,
                                   CVector* outCoors,
                                   CVector* outSpeed); // 0x4FA0D4
    static bool IsCarriedByRope(CPhysical* physical);  // 0x4FA270
    static int32 FindRope(u_native id);                  // 0x4FA410
    static float FindPickUpHeight(CEntity* entity);    // 0x4FA340
    // Returns the rope ID (100 + a wrapping counter), or -1
    // only if RegisterRope returned a negative value, which
    // it never does (TERAMATI quirk, 0x4FA678).
    static int32 CreateRopeForSwatPed(const CVector& pos);
};

VALIDATE_SIZE(CRopes, 0x1);
