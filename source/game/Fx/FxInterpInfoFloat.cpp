#include "FxInterpInfoFloat.h"

#include <cstdio>

#include "FxManager.h" // g_fxMan.m_fxMemPool (reversed)

// FxInterpInfoFloat_c — see FxInterpInfoFloat.h. Reimplemented
// from the arm64 disassembly at 0x43CE58..0x43D224 (fxInterp.cpp)
// and 0x55AD7C (fxLoad.cpp) of the locked target. Status:
// reversed, NOT verified on device.

// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");

namespace {
// Key times are stored as uint16 time * 256 (TERAMATI: the
// 0.00390625f constant at 0x740AE4 in both GetVal bodies).
constexpr float kTimeScale = 0.00390625f; // 1/256
} // namespace

// 0x43CE58: base ctor zeroes m_looped/m_times; m_keys nulled.
// m_numKeys/m_numAttribs are left uninitialised (TERAMATI).
FxInterpInfoFloat_c::FxInterpInfoFloat_c() : m_keys(nullptr) {}

// 0x43CE50 (D1/D2): empty; m_times/m_keys are pool memory and
// are not freed. D0 (0x43CE74) tail-calls operator delete.
FxInterpInfoFloat_c::~FxInterpInfoFloat_c() {}

// 0x43CE78
void FxInterpInfoFloat_c::GetVal(float* values, float time) {
    if (m_numKeys == 1) {
        for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
            values[attrib] = m_keys[attrib][0];
        return;
    }
    if (m_looped) {
        const float lastTime = m_times[m_numKeys - 1] * kTimeScale;
        time -= static_cast<int32>(time / lastTime) * lastTime;
    }
    if (m_numKeys > 1) {
        for (int32 key = 1; key < m_numKeys; ++key) {
            const float keyTime = m_times[key] * kTimeScale;
            // fcmp + b.lt in the original: NaN time enters
            // interpolation (values become NaN), so the test
            // is !(time >= keyTime), not time < keyTime.
            if (!(time >= keyTime)) {
                const float prevTime = m_times[key - 1] * kTimeScale;
                const float ratio =
                    (time - prevTime) / (keyTime - prevTime);
                for (int32 attrib = 0; attrib < m_numAttribs; ++attrib) {
                    const float prev = m_keys[attrib][key - 1];
                    values[attrib] =
                        prev + ratio * (m_keys[attrib][key] - prev);
                }
                return;
            }
        }
    }
    // Past the end (also m_numKeys <= 0: negative index, quirk).
    for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
        values[attrib] = m_keys[attrib][m_numKeys - 1];
}

// 0x43CFEC: trapezoid integral over [time - delta, time].
float FxInterpInfoFloat_c::GetVal(int32 attrib, float time, float delta) {
    if (m_numKeys == 1)
        return m_keys[attrib][0] * delta;

    float prevTime = time - delta;
    int32 key = 0;
    for (; key < m_numKeys; ++key) {
        if (!(prevTime >= m_times[key] * kTimeScale)) // b.lt: NaN breaks
            break;
    }
    if (key == m_numKeys) // also m_numKeys == 0: index -1, quirk
        return m_keys[attrib][m_numKeys - 1] * delta;
    if (key > m_numKeys) // m_numKeys < 0
        return 0.0f;

    float prevVal;
    if (key >= 1) {
        const float segPrev = m_times[key - 1] * kTimeScale;
        const float segEnd = m_times[key] * kTimeScale;
        const float prev = m_keys[attrib][key - 1];
        prevVal = prev + (prevTime - segPrev) / (segEnd - segPrev) *
                             (m_keys[attrib][key] - prev);
    } else {
        prevVal = m_keys[attrib][0];
    }

    float acc = 0.0f;
    for (; key < m_numKeys; ++key) {
        const float keyTime = m_times[key] * kTimeScale;
        if (keyTime == time) {
            const float mid =
                prevVal + 0.5f * (m_keys[attrib][key] - prevVal);
            acc += (keyTime - prevTime) * mid;
            return acc;
        }
        if (keyTime > time) {
            // key == 0 reads m_times[-1]/m_keys[attrib][-1] (quirk).
            const float segPrev = m_times[key - 1] * kTimeScale;
            const float prev = m_keys[attrib][key - 1];
            const float endVal =
                prev + (time - segPrev) / (keyTime - segPrev) *
                           (m_keys[attrib][key] - prev);
            const float mid = prevVal + 0.5f * (endVal - prevVal);
            acc += (time - prevTime) * mid;
            return acc;
        }
        // keyTime < time (or NaN, as in the original): full segment.
        const float mid =
            prevVal + 0.5f * (m_keys[attrib][key] - prevVal);
        acc += (keyTime - prevTime) * mid;
        prevVal = m_keys[attrib][key];
        prevTime = keyTime;
    }
    if (key != m_numKeys)
        return acc;
    // Final segment: width is prevTime - lastTime (0 in practice).
    const float mid =
        prevVal + 0.5f * (m_keys[attrib][m_numKeys - 1] - prevVal);
    acc += (prevTime - m_times[m_numKeys - 1] * kTimeScale) * mid;
    return acc;
}

// 0x55AD7C: caller presets m_numAttribs and the m_keys array.
void FxInterpInfoFloat_c::Load(unsigned long long file) {
    char line[0x100];
    char word[0x80];
    int32 tmp;
    float value;
    for (int32 attrib = 0; attrib < m_numAttribs; ++attrib) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s", word);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s", word);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %d", word, &tmp);
        m_looped = static_cast<uint8>(tmp);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %d", word, &tmp);
        m_numKeys = static_cast<int8>(tmp);
        if (attrib == 0) {
            m_times = reinterpret_cast<uint16*>(
                g_fxMan.m_fxMemPool.GetMem(m_numKeys * 2, 2));
        }
        m_keys[attrib] = reinterpret_cast<float*>(
            g_fxMan.m_fxMemPool.GetMem(
                static_cast<uint8>(m_numKeys) * 4, 4));
        for (int32 key = 0; key < m_numKeys; ++key) {
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s", word);
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s %f", word, &value);
            m_times[key] =
                static_cast<uint16>(static_cast<int32>(value * 256.0f));
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s %f", word, &m_keys[attrib][key]);
        }
    }
}
