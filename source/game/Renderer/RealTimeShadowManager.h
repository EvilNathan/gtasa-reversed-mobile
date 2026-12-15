#pragma once

#include "RealTimeShadow.h" // CRealTimeShadow, CShadowCamera, CPhysical fwd

// CRealTimeShadowManager — original in Renderer/RealTimeShadow.cpp
// (DWARF decl Renderer/RealTimeShadow.h:116, size 0x170). All 12
// ledger rows (10 unique symbols; C1/C2 and D1/D2 alias) are
// reimplemented in RealTimeShadowManager.cpp from the arm64
// disassembly of the locked target at 0x6DC990..0x6DD16C.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Physical.h and Buildings/Building.cpp carry a partial
//   CRealTimeShadowManager declaration (ReturnRealTimeShadow /
//   DoShadowThisFrame only) plus extern g_realTimeShadowMan;
//   this header is the full definition and can replace those.
// - RealTimeShadow.cpp reaches m_IPCameraMB/m_IPCameraGradient
//   of the global manager at raw offsets +0x150/+0x160; those
//   match the members below.
// - g_realTimeShadowMan itself is only declared here, not
//   defined: its definition is not one of this class's ledger
//   rows (BELUM TERBUKTI which TU defines it).
//
// Quirks preserved (TERAMATI):
// - Ctor memsets 0x141 bytes from m_pRealTimeShadows (slots +
//   m_updatingShadows), then zeroes both embedded cameras.
// - Init()/Exit() ignore every Create() result; Init() stores
//   each shadow before Create() and sets m_initialised even
//   if all creates failed. Exit() destroys MB before gradient
//   (dtor order is the reverse) and leaves m_updatingShadows.
// - CamDistComp() never returns -1 when both physicals exist:
//   closer-or-equal is 0/1 (DistSqA < DistSqB ? 0 : 1). Null
//   physicals sort last (-1/+1/0 as coded).
// - Update() qsorts only slots 1..39 (slot 0 excluded),
//   reassigns shadow cameras by raster width with unchecked
//   bucket counters (512-class->0.., other->4.., 16->12..),
//   gives the first 4 vehicle shadows the 512-class cameras
//   and everyone else the rest in order. Null slots/cameras
//   are dereferenced unchecked; a null camera leaves an
//   uninitialised stack entry that is later handed out.
// - Update() early-outs when MobileSettings quality == 0
//   without clearing m_usedThisFrame; fade only rises for
//   slots 0..11 with m_usedThisFrame, else falls by 10.
// - DoShadowThisFrame()/GetRealTimeShadow() pick the LAST
//   free slot in 1..39 (player-ped flag picks slot 0), ignore
//   SetShadowedObject()'s result, and write a uint16 1 over
//   m_usedThisFrame+m_fadeVal (fade reset to 0).
//   GetRealTimeShadow() ignores any existing shadow link.
// - ReturnRealTimeShadow() dereferences m_pPhysical unchecked
//   and does nothing at all when not initialised.
// - ReInit() dereferences both embedded cameras unchecked.

class CRealTimeShadowManager {
public:
    uint8 m_initialised;                    // 0x000 (bool8)
    uint8 m_pad001[0x8 - 0x1];              // 0x001
    CRealTimeShadow* m_pRealTimeShadows[40]; // 0x008
    bool m_updatingShadows;                 // 0x148
    uint8 m_pad149[0x150 - 0x149];          // 0x149
    CShadowCamera m_IPCameraMB;             // 0x150
    CShadowCamera m_IPCameraGradient;       // 0x160

    CRealTimeShadowManager();
    ~CRealTimeShadowManager();

    static int32 CamDistComp(const void* a, const void* b);
    void Init();
    void Exit();
    void Update();
    void ReInit();
    void DoShadowThisFrame(CPhysical* physical);
    CRealTimeShadow* GetRealTimeShadow(CPhysical* physical);
    void ReturnRealTimeShadow(CRealTimeShadow* shadow);
};
VALIDATE_SIZE(CRealTimeShadowManager, 0x170);
VALIDATE_OFFSET(CRealTimeShadowManager, m_initialised, 0x0);
VALIDATE_OFFSET(CRealTimeShadowManager, m_pRealTimeShadows, 0x8);
VALIDATE_OFFSET(CRealTimeShadowManager, m_updatingShadows, 0x148);
VALIDATE_OFFSET(CRealTimeShadowManager, m_IPCameraMB, 0x150);
VALIDATE_OFFSET(CRealTimeShadowManager, m_IPCameraGradient, 0x160);

extern CRealTimeShadowManager g_realTimeShadowMan; // 0xCEB040
