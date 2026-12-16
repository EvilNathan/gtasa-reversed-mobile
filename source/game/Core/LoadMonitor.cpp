// CLoadMonitor — see LoadMonitor.h. Reversed from the arm64
// disassembly at 0x4D7314..0x4D7784; reversed, NOT verified.
#include "LoadMonitor.h"

#include <cmath>
#include <cstring>

#include "../Peds/Ped.h" // CPed (m_nPedFlags.bInVehicle, m_pMyVehicle)
#include "Timer.h"       // CTimer (already reversed)

// 0x4EFAE0, not yet reversed (ledger unmapped); declared here like
// in Core/Camera.cpp etc. Physical.h declares the same but cannot
// be included with Peds/Ped.h (duplicate CPhysical stand-in).
CPed* FindPlayerPed(int32 player);

CLoadMonitor g_LoadMonitor;

// 0x4D7314. Partial init (TERAMATI): m_bForceProcLevel,
// m_eProcLevelToForce, m_iStartTimes, m_iCyclesThisFrame,
// m_fSmoothedValues, m_fNormalizedPeakRangeValues, m_GraphPoints
// and m_iCurrentGraphIndex are NOT written and rely on the
// zero-filled static storage of g_LoadMonitor.
CLoadMonitor::CLoadMonitor() {
    m_eProcLevel = eProcLevelOk;
    m_bInFrame = 0;
    m_bUseLoadMonitor = 1;
    m_bEnableAmbientCrime = true;
    m_LastTime = CTimer::m_snTimeInMilliseconds;
    // memset(this + 0x8C, 0, 0x90): averaged + history (TERAMATI).
    std::memset(m_fAveragedCyclesThisSecond, 0,
                sizeof(m_fAveragedCyclesThisSecond) +
                    sizeof(m_iCyclesHistory));
    m_NumFramesThisSec = 0;
    m_FPS = 0;
    for (uint32& maxCycles : m_iMaxCycles)
        maxCycles = 0;
    m_DisplayType = eNone;
    m_VarConsoleDisplayType = 0;
    // Constant vector at libGTASA+0x7502B0 (TERAMATI .rodata).
    m_fPeakLevels[ePedAI] = 15.0f;
    m_fPeakLevels[eCollision] = 20.0f;
    m_fPeakLevels[eNumStreamingRequests] = 10.0f;
    m_fPeakLevels[eMoveSpeed] = 50.0f;
}

// 0x4D7380: single ret.
CLoadMonitor::~CLoadMonitor() = default;

// 0x4D7384. m_bUseLoadMonitor is not checked (TERAMATI), here or
// anywhere else in this file.
void CLoadMonitor::BeginFrame() {
    for (uint32& cycles : m_iCyclesThisFrame)
        cycles = 0;
    m_bInFrame = 1;
}

// 0x4D7398. No bounds or in-frame check (TERAMATI).
void CLoadMonitor::StartTimer(ELoadType type) {
    m_iStartTimes[type] = CTimer::GetCurrentTimeInCycles();
}

// 0x4D73C4. Accumulates; uint32 wrap on both ops (TERAMATI).
void CLoadMonitor::EndTimer(ELoadType type) {
    m_iCyclesThisFrame[type] +=
        CTimer::GetCurrentTimeInCycles() - m_iStartTimes[type];
}

// 0x4D7780: single ret. The graph/display members are never read
// by any reversed function in this file.
void CLoadMonitor::Render() {}

// 0x4D7400.
void CLoadMonitor::EndFrame() {
    // Player move speed into m_iCyclesThisFrame[eMoveSpeed]:
    // |(x, y, z) * 50| truncated to uint32 (fcvtzu, TERAMATI).
    // The vehicle's speed is used only when bInVehicle (byte
    // CPed+0x585 bit 0) is set AND m_pMyVehicle is non-null;
    // otherwise the ped's own m_vecMoveSpeed (CPhysical+0x68).
    // A null ped leaves the slot untouched (whatever
    // SetTimeForThisFrame put there survives).
    if (CPed* ped = FindPlayerPed(-1)) {
        CPhysical* physical = ped;
        if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle)
            physical = reinterpret_cast<CPhysical*>(ped->m_pMyVehicle);
        const CVector& speed = physical->m_vecMoveSpeed;
        const float x = speed.x * 50.0f;
        const float y = speed.y * 50.0f;
        const float z = speed.z * 50.0f;
        m_iCyclesThisFrame[eMoveSpeed] =
            static_cast<uint32>(std::sqrt(x * x + y * y + z * z));
    }

    for (int32 i = 0; i < eNumLoadTypes; i++) {
        if (m_iCyclesThisFrame[i] > m_iMaxCycles[i])
            m_iMaxCycles[i] = m_iCyclesThisFrame[i];
        m_fAveragedCyclesThisSecond[i] +=
            static_cast<float>(m_iCyclesThisFrame[i]);
    }

    const uint32 now = CTimer::m_snTimeInMilliseconds;
    const uint32 elapsed = now - m_LastTime;
    if (elapsed > 2000) {
        // Long stall: resync the second window, keep FPS and the
        // accumulated averages/maxima (TERAMATI 0x4D7540).
        m_LastTime = now;
        m_NumFramesThisSec = 0;
    } else if (elapsed <= 999) {
        m_NumFramesThisSec++;
    } else {
        // Second rollover (1000..2000 ms). Note m_NumFramesThisSec
        // is not incremented for this frame, and a zero count is
        // clamped to 1 for the division after m_FPS already took
        // the 0 (TERAMATI 0x4D7568).
        m_FPS = m_NumFramesThisSec;
        m_LastTime = now;
        if (m_NumFramesThisSec == 0)
            m_NumFramesThisSec = 1;
        const float invFrames =
            1.0f / static_cast<float>(m_NumFramesThisSec);

        float perFrame[eNumLoadTypes];
        for (int32 i = 0; i < eNumLoadTypes; i++) {
            perFrame[i] = invFrames * m_fAveragedCyclesThisSecond[i];
            for (int32 j = 7; j > 0; j--)
                m_iCyclesHistory[i][j] = m_iCyclesHistory[i][j - 1];
            m_iCyclesHistory[i][0] = static_cast<uint32>(perFrame[i]);
        }
        // Dead store in the original (0x4D7604): averaged[3] takes
        // the per-frame value, then all four are zeroed below.
        m_fAveragedCyclesThisSecond[eMoveSpeed] = perFrame[eMoveSpeed];
        m_NumFramesThisSec = 0;
        for (float& averaged : m_fAveragedCyclesThisSecond)
            averaged = 0.0f;
        m_eProcLevel = eProcLevelOk;

        for (int32 i = 0; i < eNumLoadTypes; i++) {
            float smoothed;
            if (m_iMaxCycles[i] == 0) {
                smoothed = 0.0f;
            } else {
                float sum = 0.0f;
                for (uint32 history : m_iCyclesHistory[i])
                    sum += static_cast<float>(history);
                smoothed = std::fmin(sum * 0.125f,
                                     static_cast<float>(m_iMaxCycles[i]));
            }
            m_fSmoothedValues[i] = smoothed;
            // Only the two cycle-timed types are converted to ms;
            // eNumStreamingRequests/eMoveSpeed compare raw counts
            // against their peaks (TERAMATI 0x4D76CC, i & ~1 != 2).
            // GetCyclesPerMillisecond is called per type, even
            // when m_iMaxCycles[i] == 0.
            if (i < eNumStreamingRequests)
                smoothed /= static_cast<float>(
                    CTimer::GetCyclesPerMillisecond());
            const float ratio = smoothed / m_fPeakLevels[i];
            // Thresholds are the .rodata floats 0.66666/0.33333
            // (libGTASA+0x7502C0/+0x73AB14, TERAMATI); strict >.
            if (ratio > 0.66666f) {
                if (m_eProcLevel <= eProcLevelMed)
                    m_eProcLevel = eProcLevelHigh;
            } else if (ratio > 0.33333f) {
                if (m_eProcLevel <= eProcLevelOk)
                    m_eProcLevel = eProcLevelMed;
            }
            m_fNormalizedPeakRangeValues[i] = ratio;
            // Quirk (TERAMATI 0x4D7728): divides by m_iMaxCycles
            // unconditionally, so a never-timed type ends with
            // m_fSmoothedValues[i] = 0/0 = NaN.
            m_fSmoothedValues[i] =
                m_fSmoothedValues[i] /
                static_cast<float>(m_iMaxCycles[i]);
        }
    }

    // Forced level wins on every path, including mid-second and
    // after a stall (TERAMATI 0x4D7750). m_bInFrame is never
    // cleared here (TERAMATI).
    if (m_bForceProcLevel)
        m_eProcLevel = m_eProcLevelToForce;
}
