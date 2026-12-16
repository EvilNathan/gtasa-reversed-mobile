#pragma once

#include "../../core/Types.h"

// CLoadMonitor — Core/LoadMonitor.cpp in the original (DWARF decl
// LoadMonitor.h:54, size 0x2B0). All 9 ledger symbols (ctor/dtor
// aliases counted separately) reimplemented in LoadMonitor.cpp from
// the arm64 disassembly at 0x4D7314..0x4D7784 of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating): Core/World.cpp forward-declares
// `enum ELoadType : int32;` plus a minimal CLoadMonitor, and
// Game.cpp/Streaming.cpp/PedIntelligence.cpp/Weapon.cpp/
// TaskComplexKillPedOnFootArmed.cpp/TaskComplexKillCriminal.cpp/
// Control/MissionCleanup.cpp reach g_LoadMonitor by raw offset
// (+0x14 m_eProcLevel, +0x1C m_bEnableAmbientCrime, +0x44
// m_iCyclesThisFrame[eNumStreamingRequests]) through asm-labelled
// externs. Those offsets match the layout below (TERAMATI).

// DWARF LoadMonitor.h:22. eTopIndexUsedForProcessorUsage aliases
// eMoveSpeed (3): EndFrame divides only types 0..1 by
// CTimer::GetCyclesPerMillisecond() (TERAMATI 0x4D76CC).
enum ELoadType {
    ePedAI = 0,
    eCollision = 1,
    eNumStreamingRequests = 2,
    eMoveSpeed = 3,
    eNumLoadTypes = 4,
    eTopIndexUsedForProcessorUsage = 3,
};

// DWARF LoadMonitor.h:37.
enum EProcessingLevel {
    eProcLevelOk = 0,
    eProcLevelMed = 1,
    eProcLevelHigh = 2,
};

// DWARF LoadMonitor.h:43.
enum ELoadMonitorDisplay {
    eNone = 0,
    eCompact = 1,
    eCompactPlusGraph = 2,
};

class CLoadMonitor {
public:
    // Private in the original (DWARF); public here like CVector so
    // VALIDATE_OFFSET can name them. Layout/mangling unaffected.
    // No member initializers: the ctor only writes some fields
    // (see LoadMonitor.cpp) and the rest rely on the zero-filled
    // static g_LoadMonitor (TERAMATI partial init).
    uint32 m_bInFrame;              // 0x00
    uint32 m_bUseLoadMonitor;       // 0x04
    uint32 m_bForceProcLevel;       // 0x08
    ELoadMonitorDisplay m_DisplayType; // 0x0C
    uint32 m_VarConsoleDisplayType; // 0x10 (DWARF type UInt32)
    EProcessingLevel m_eProcLevel;        // 0x14
    EProcessingLevel m_eProcLevelToForce; // 0x18
    bool m_bEnableAmbientCrime;     // 0x1C (+3 padding)
    uint32 m_LastTime;              // 0x20
    uint32 m_NumFramesThisSec;      // 0x24
    uint32 m_FPS;                   // 0x28
    uint32 m_iStartTimes[eNumLoadTypes];          // 0x2C
    uint32 m_iCyclesThisFrame[eNumLoadTypes];     // 0x3C
    uint32 m_iMaxCycles[eNumLoadTypes];           // 0x4C
    float m_fSmoothedValues[eNumLoadTypes];       // 0x5C
    float m_fPeakLevels[eNumLoadTypes];           // 0x6C
    float m_fNormalizedPeakRangeValues[eNumLoadTypes]; // 0x7C
    float m_fAveragedCyclesThisSecond[eNumLoadTypes];  // 0x8C
    uint32 m_iCyclesHistory[eNumLoadTypes][8];    // 0x9C
    uint8 m_GraphPoints[eNumLoadTypes][100];      // 0x11C
    int32 m_iCurrentGraphIndex;     // 0x2AC (DWARF type int)

    CLoadMonitor();  // 0x4D7314
    ~CLoadMonitor(); // 0x4D7380 (single ret)

    void BeginFrame(); // 0x4D7384
    void EndFrame();   // 0x4D7400
    void StartTimer(ELoadType type); // 0x4D7398
    void EndTimer(ELoadType type);   // 0x4D73C4
    void Render(); // 0x4D7780 (single ret)

    // No symbols in the original: inline in the header. Bodies are
    // INFERENSI from the DWARF decl lines 69-92, the member names,
    // and raw-offset callers (m_eProcLevel read at +0x14,
    // m_bEnableAmbientCrime written/read at +0x1C,
    // m_iCyclesThisFrame[eNumStreamingRequests] written at +0x44).
    // Whether ForceProcLevel also assigns m_eProcLevel immediately
    // is BELUM TERBUKTI; EndFrame applies the forced level at its
    // tail on every path (TERAMATI), so it is not assigned here.
    EProcessingLevel GetProcLevel() { return m_eProcLevel; }
    bool GetInUse() { return m_bUseLoadMonitor != 0; }
    void SetInUse(bool inUse) { m_bUseLoadMonitor = inUse; }
    bool IsForcingProcLevel() { return m_bForceProcLevel != 0; }
    void StopForcingProcLevel() { m_bForceProcLevel = 0; }
    void ForceProcLevel(EProcessingLevel level) {
        m_bForceProcLevel = 1;
        m_eProcLevelToForce = level;
    }
    bool IsAmbientCrimeEnabled() { return m_bEnableAmbientCrime; }
    void EnableAmbientCrime() { m_bEnableAmbientCrime = true; }
    void DisableAmbientCrime() { m_bEnableAmbientCrime = false; }
    void SetTimeForThisFrame(ELoadType type, uint32 time) {
        m_iCyclesThisFrame[type] = time;
    }
};

VALIDATE_SIZE(CLoadMonitor, 0x2B0);
VALIDATE_OFFSET(CLoadMonitor, m_bInFrame, 0x00);
VALIDATE_OFFSET(CLoadMonitor, m_bUseLoadMonitor, 0x04);
VALIDATE_OFFSET(CLoadMonitor, m_bForceProcLevel, 0x08);
VALIDATE_OFFSET(CLoadMonitor, m_DisplayType, 0x0C);
VALIDATE_OFFSET(CLoadMonitor, m_VarConsoleDisplayType, 0x10);
VALIDATE_OFFSET(CLoadMonitor, m_eProcLevel, 0x14);
VALIDATE_OFFSET(CLoadMonitor, m_eProcLevelToForce, 0x18);
VALIDATE_OFFSET(CLoadMonitor, m_bEnableAmbientCrime, 0x1C);
VALIDATE_OFFSET(CLoadMonitor, m_LastTime, 0x20);
VALIDATE_OFFSET(CLoadMonitor, m_NumFramesThisSec, 0x24);
VALIDATE_OFFSET(CLoadMonitor, m_FPS, 0x28);
VALIDATE_OFFSET(CLoadMonitor, m_iStartTimes, 0x2C);
VALIDATE_OFFSET(CLoadMonitor, m_iCyclesThisFrame, 0x3C);
VALIDATE_OFFSET(CLoadMonitor, m_iMaxCycles, 0x4C);
VALIDATE_OFFSET(CLoadMonitor, m_fSmoothedValues, 0x5C);
VALIDATE_OFFSET(CLoadMonitor, m_fPeakLevels, 0x6C);
VALIDATE_OFFSET(CLoadMonitor, m_fNormalizedPeakRangeValues, 0x7C);
VALIDATE_OFFSET(CLoadMonitor, m_fAveragedCyclesThisSecond, 0x8C);
VALIDATE_OFFSET(CLoadMonitor, m_iCyclesHistory, 0x9C);
VALIDATE_OFFSET(CLoadMonitor, m_GraphPoints, 0x11C);
VALIDATE_OFFSET(CLoadMonitor, m_iCurrentGraphIndex, 0x2AC);

// Original at libGTASA+0xBC24B0 (address from World.cpp/Game.cpp
// comments, INFERENSI here); constructed by _GLOBAL__sub_I at
// 0x234E94 (ledger, library scope, not counted in the 9).
extern CLoadMonitor g_LoadMonitor;
