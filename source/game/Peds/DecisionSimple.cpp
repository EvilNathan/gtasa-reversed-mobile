// CDecisionSimple bodies — see DecisionSimple.h. Addresses are
// the locked arm64 build (SHA-256 12527bfd...c6af11); status
// reversed, not verified. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.

#include "DecisionSimple.h"

#include <cstdlib>

// 0x5B9BFC — m_iSize is stored first and re-read on every loop
// iteration (TERAMATI). For size >= 1 each task is copied and
// m_probs[i] becomes the running sum of the byte weights; the
// sums are then scaled by 1/total. Quirks: size > 6 overruns
// m_tasks/m_probs unchecked; size < 1 stores only m_iSize and
// leaves the arrays untouched (null pointers are then safe);
// all-zero weights give total 0, 1/0 = inf and 0 * inf = NaN in
// every used m_probs slot.
void CDecisionSimple::Set(int32* tasks, uint8* probs,
                          int32 size) {
    m_iSize = size;
    if (size < 1)
        return;
    float total = 0.0f;
    for (int32 i = 0; i < m_iSize; ++i) {
        m_tasks[i] = tasks[i];
        total += static_cast<float>(probs[i]);
        m_probs[i] = total;
    }
    if (m_iSize < 1)
        return;
    const float invTotal = 1.0f / total;
    for (int32 i = 0; i < m_iSize; ++i)
        m_probs[i] = invTotal * m_probs[i];
}

// 0x5B9DA8 — the original builds these exact local arrays on
// the stack and runs the Set logic inlined over them
// (TERAMATI): tasks all 200, weights {1,0,0,0,0,0}, size 6, so
// every cumulative prob ends at 1.0f.
void CDecisionSimple::SetDefault() {
    int32 tasks[6] = {200, 200, 200, 200, 200, 200};
    uint8 probs[6] = {1, 0, 0, 0, 0, 0};
    Set(tasks, probs, 6);
}

// 0x5B9C7C — taskType/index are preset to 200/-1, overwriting
// the caller's values. A preferredTask != -1 found among the
// first m_iSize tasks (first match) is stored truncated to
// int16 with its index; if that stored value, read back as
// uint16, is not 200 the function returns without consuming
// rand(). Otherwise (preferred -1, not found, or low 16 bits
// == 200 — quirks TERAMATI) rand() is always consumed, even
// when m_iSize < 1, and r = rand() * 2^-31 (constant bytes at
// 0x70C0E0, TERAMATI) picks the first slot with r <= m_probs[i]
// under ARM fcmp/b.le semantics, where a NaN prob also picks
// (hence !(r > prob) below). No slot picked leaves 200/-1,
// except a found preferredTask with low bits 200 keeps its
// index. m_iSize is loaded once per phase (TERAMATI).
void CDecisionSimple::MakeDecision(int32 preferredTask,
                                   int16& taskType,
                                   int32& index) const {
    taskType = 200;
    index = -1;
    if (preferredTask != -1) {
        const int32 size = m_iSize;
        for (int32 i = 0; i < size; ++i) {
            if (m_tasks[i] == preferredTask) {
                taskType = static_cast<int16>(preferredTask);
                index = i;
                break;
            }
        }
    }
    if (static_cast<uint16>(taskType) != 200)
        return;
    const float r = static_cast<float>(std::rand()) *
                    (1.0f / 2147483648.0f);
    const int32 size = m_iSize;
    for (int32 i = 0; i < size; ++i) {
        if (!(r > m_probs[i])) {
            taskType = static_cast<int16>(m_tasks[i]);
            index = i;
            return;
        }
    }
}
