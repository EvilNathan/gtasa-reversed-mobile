#include "FxInterpInfoU255.h"

#include <cstdio>

#include "FxManager.h" // g_fxMan.m_fxMemPool (reversed)

// FxInterpInfoU255_c — see FxInterpInfoU255.h. Reimplemented
// from the arm64 disassembly at 0x43D224..0x43D3EC
// (fxInterp.cpp) and 0x55AFA4 (fxLoad.cpp) of the locked
// target. Status: reversed, NOT verified on device.

// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");

namespace {
// Key times and values are stored as uint16 x * 256 (TERAMATI:
// the 0.00390625f constant at 0x740AE4 in GetVal).
constexpr float kScale = 0.00390625f; // 1/256
} // namespace

// 0x43D224: base ctor zeroes m_looped/m_times; m_keys nulled.
// m_numKeys/m_numAttribs are left uninitialised (TERAMATI).
FxInterpInfoU255_c::FxInterpInfoU255_c() : m_keys(nullptr) {}

// 0x43CE50 (D1/D2, shared empty body): m_times/m_keys are pool
// memory and are not freed. D0 (0x43D240) tail-calls delete.
FxInterpInfoU255_c::~FxInterpInfoU255_c() {}

// 0x43D244
void FxInterpInfoU255_c::GetVal(float* values, float time) {
    if (m_numKeys == 1) {
        for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
            values[attrib] = m_keys[attrib][0] * kScale;
        return;
    }
    if (m_looped) {
        const float lastTime = m_times[m_numKeys - 1] * kScale;
        time -= static_cast<int32>(time / lastTime) * lastTime;
    }
    if (m_numKeys > 1) {
        for (int32 key = 1; key < m_numKeys; ++key) {
            const float keyTime = m_times[key] * kScale;
            // fcmp + b.lt in the original: NaN time enters
            // interpolation (values become NaN), so the test
            // is !(time >= keyTime), not time < keyTime.
            if (!(time >= keyTime)) {
                const float prevTime = m_times[key - 1] * kScale;
                const float ratio =
                    (time - prevTime) / (keyTime - prevTime);
                for (int32 attrib = 0; attrib < m_numAttribs; ++attrib) {
                    const float prev = m_keys[attrib][key - 1] * kScale;
                    const float next = m_keys[attrib][key] * kScale;
                    // fnmsub s3,s3,s1,s2 = s2 - next*scale
                    // (prev - next; FNMSUB Sd,Sn,Sm,Sa =
                    // Sa - Sn*Sm, TERAMATI 0x43D3CC);
                    // fmadd adds ratio * that: reversed
                    // slope quirk.
                    values[attrib] = prev + ratio * (prev - next);
                }
                return;
            }
        }
    }
    // Past the end (also m_numKeys <= 0: negative index, quirk).
    for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
        values[attrib] = m_keys[attrib][m_numKeys - 1] * kScale;
}

// 0x55AFA4: caller presets m_numAttribs and the m_keys array.
void FxInterpInfoU255_c::Load(unsigned long long file) {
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
        m_keys[attrib] = reinterpret_cast<uint16*>(
            g_fxMan.m_fxMemPool.GetMem(m_numKeys * 2, 2));
        for (int32 key = 0; key < m_numKeys; ++key) {
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s", word);
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s %f", word, &value);
            m_times[key] =
                static_cast<uint16>(static_cast<int32>(value * 256.0f));
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s %f", word, &value);
            m_keys[attrib][key] =
                static_cast<uint16>(static_cast<int32>(value * 256.0f));
        }
    }
}
