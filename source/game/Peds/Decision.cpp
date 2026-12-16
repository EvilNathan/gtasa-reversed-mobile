// CDecision bodies — see Decision.h. Addresses are the locked
// arm64 build (SHA-256 12527bfd...c6af11); status reversed, not
// verified. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.

#include "Decision.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// ARM fcvtzu/fcvtzs semantics: truncate toward zero, saturate
// on overflow, NaN -> 0. Plain C++ float->int casts are UB
// outside the destination range, so clamp first.
uint32 TruncU32(float f) {
    if (!(f > 0.0f))
        return 0;
    if (f >= 4294967296.0f)
        return 0xFFFFFFFFu;
    return static_cast<uint32>(f);
}

int32 TruncI32(float f) {
    if (std::isnan(f))
        return 0;
    if (f >= 2147483648.0f)
        return 0x7FFFFFFF;
    if (f <= -2147483649.0f)
        return static_cast<int32>(0x80000000u);
    return static_cast<int32>(f);
}

} // namespace

// 0x5B93DC — identical body to SetDefault.
CDecision::CDecision() { SetDefault(); }

// 0x5B9408 — tasks -1, probs and bools zero.
void CDecision::SetDefault() {
    for (int32 i = 0; i < 6; ++i)
        m_tasks[i] = -1;
    std::memset(m_probs, 0, sizeof(m_probs) + sizeof(m_bools));
}

// 0x5B9434 — per row: denominator is (sum of the four probs,
// each truncated to uint32, wrapping) / 255 + 1 in integer
// arithmetic (magic multiply 0x80808081 >> 39, TERAMATI), then
// each stored prob is trunc(probs[i][j] / (float)denominator)
// as a byte (wraps, no clamp). So a row summing to 100 keeps
// its values, a row of four 100s halves to 50s. The 4th
// argument (float (*)[6]) is never read (quirk TERAMATI).
void CDecision::Set(int32* tasks, float (*probs)[4],
                    int32 (*bools)[2], float (* /*unused*/)[6]) {
    for (int32 i = 0; i < 6; ++i) {
        m_tasks[i] = tasks[i];
        uint32 sum = 0;
        for (int32 j = 0; j < 4; ++j)
            sum += TruncU32(probs[i][j]);
        const float denominator =
            static_cast<float>(sum / 255 + 1);
        for (int32 j = 0; j < 4; ++j)
            m_probs[i][j] = static_cast<uint8>(
                TruncI32(probs[i][j] / denominator));
        m_bools[i][0] = bools[i][0] != 0;
        m_bools[i][1] = bools[i][1] != 0;
    }
}

// 0x5B9508 — first slot that is fully empty (task -1 AND all
// probs and bools zero; a -1 task with a nonzero prob/bool is
// skipped, quirk TERAMATI) takes the new entry; no empty slot
// is a silent no-op. Probs are trunc(float) stored as bytes
// (300 -> 44, -5 -> 251; no clamp, TERAMATI).
void CDecision::Add(int32 task, float* probs, int32* bools) {
    for (int32 i = 0; i < 6; ++i) {
        if (m_tasks[i] != -1)
            continue;
        bool empty = true;
        for (int32 j = 0; j < 4; ++j)
            empty = empty && m_probs[i][j] == 0;
        empty = empty && !m_bools[i][0] && !m_bools[i][1];
        if (!empty)
            continue;
        m_tasks[i] = task;
        for (int32 j = 0; j < 4; ++j)
            m_probs[i][j] =
                static_cast<uint8>(TruncI32(probs[j]));
        m_bools[i][0] = bools[0] != 0;
        m_bools[i][1] = bools[1] != 0;
        return;
    }
}

// 0x5B96FC — memberwise copy of all 6 rows (byte-identical
// code to operator= apart from the return value).
void CDecision::From(const CDecision& src) {
    for (int32 i = 0; i < 6; ++i) {
        m_tasks[i] = src.m_tasks[i];
        for (int32 j = 0; j < 4; ++j)
            m_probs[i][j] = src.m_probs[i][j];
        m_bools[i][0] = src.m_bools[i][0];
        m_bools[i][1] = src.m_bools[i][1];
    }
}

// 0x5B9850 — candidates are rows whose m_probs[i][sourceType]
// is nonzero (sourceType unchecked, reads neighbouring bytes
// outside 0..3; quirk TERAMATI), whose task is none of
// excludeC/excludeB/-1/excludeA, and whose
// m_bools[i][inVehicle] is true. taskType is preset to 200 and
// facialTaskType always ends -1, overwriting the caller's
// presets. With no candidate that is the result. Otherwise
// cumulative probs over all 6 slots (padding slots are task
// 200, prob 0) are normalised by the total; if preferredTask
// is among the 6 slots (padding 200s included) and != -1 it is
// chosen deterministically — except preferredTask == 200,
// which falls through to the random pick (quirk TERAMATI).
// Random pick: r = rand() * 2^-31 (constant bytes at 0x70C0E0,
// TERAMATI), first slot with r <= cumulative wins; if none,
// taskType stays 200.
void CDecision::MakeDecision(int32 sourceType, bool inVehicle,
                             int32 excludeA, int32 excludeB,
                             int32 excludeC, int32 preferredTask,
                             int16& taskType,
                             int16& facialTaskType) const {
    int32 tasks[6];
    uint8 probs[6];
    for (int32 i = 0; i < 6; ++i) {
        tasks[i] = 200;
        probs[i] = 0;
    }
    int32 count = 0;
    const uint8* flatProbs =
        reinterpret_cast<const uint8*>(m_probs);
    for (int32 i = 0; i < 6; ++i) {
        const uint8 prob = flatProbs[i * 4 + sourceType];
        if (prob == 0)
            continue;
        const int32 task = m_tasks[i];
        if (task == excludeC || task == excludeB || task == -1 ||
            task == excludeA)
            continue;
        if (!m_bools[i][inVehicle ? 1 : 0])
            continue;
        tasks[count] = task;
        probs[count] = prob;
        ++count;
    }

    taskType = 200;
    if (count > 0) {
        float cumulative[6];
        float total = 0.0f;
        for (int32 i = 0; i < 6; ++i) {
            total += static_cast<float>(probs[i]);
            cumulative[i] = total;
        }
        const float invTotal = 1.0f / total;
        for (int32 i = 0; i < 6; ++i)
            cumulative[i] = invTotal * cumulative[i];

        bool preferred = false;
        if (preferredTask != -1) {
            for (int32 i = 0; i < 6; ++i) {
                if (tasks[i] == preferredTask) {
                    preferred = true;
                    break;
                }
            }
        }
        if (preferred &&
            (preferredTask & 0xFFFF) != 200) {
            taskType = static_cast<int16>(preferredTask);
        } else {
            const float r = static_cast<float>(std::rand()) *
                            (1.0f / 2147483648.0f);
            for (int32 i = 0; i < 6; ++i) {
                if (r <= cumulative[i]) {
                    taskType = static_cast<int16>(tasks[i]);
                    break;
                }
            }
        }
    }
    facialTaskType = -1;
}

// 0x5B9D54 — true when any task is not 200; a default (-1)
// decision therefore has a response (quirk TERAMATI).
bool CDecision::HasResponse() const {
    for (int32 i = 0; i < 6; ++i)
        if (m_tasks[i] != 200)
            return true;
    return false;
}

// 0x5BF870 — same memberwise copy as From, returns *this.
CDecision& CDecision::operator=(const CDecision& src) {
    From(src);
    return *this;
}
