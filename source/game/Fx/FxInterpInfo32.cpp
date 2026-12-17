#include "FxInterpInfo32.h"

#include <cstdio>

#include "FxManager.h" // g_fxMan.m_fxMemPool (reversed)

// FxInterpInfo32_c — see FxInterpInfo32.h. Reimplemented from
// the arm64 disassembly at 0x43D3EC..0x43D5D4 (fxInterp.cpp)
// and 0x55B1D4 (fxLoad.cpp) of the locked target. Status:
// reversed, NOT verified on device.

// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");

namespace {
// Key times are stored as uint16 time * 256 (TERAMATI: the
// 0.00390625f constant at 0x740AE4 in GetVal).
constexpr float kTimeScale = 0.00390625f; // 1/256
// Key values are stored as int16 value * 1000 (TERAMATI: the
// 1000.0f constant at 0x7338EC in both GetVal and Load).
constexpr float kValueScale = 1000.0f;

float KeyVal(int16 stored) {
    return stored / kValueScale;
}
} // namespace

// 0x43D3EC: base ctor zeroes m_looped/m_times; m_keys nulled.
// m_numKeys/m_numAttribs are left uninitialised (TERAMATI).
FxInterpInfo32_c::FxInterpInfo32_c() : m_keys(nullptr) {}

// 0x43CE50 (D1/D2): empty; m_times/m_keys are pool memory and
// are not freed. D0 (0x43D408) tail-calls operator delete.
FxInterpInfo32_c::~FxInterpInfo32_c() {}

// 0x43D40C
void FxInterpInfo32_c::GetVal(float* values, float time) {
    if (m_numKeys == 1) {
        for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
            values[attrib] = KeyVal(m_keys[attrib][0]);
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
                    const float prev = KeyVal(m_keys[attrib][key - 1]);
                    values[attrib] =
                        prev + ratio * (KeyVal(m_keys[attrib][key]) - prev);
                }
                return;
            }
        }
    }
    // Past the end (also m_numKeys <= 0: negative index, quirk).
    for (int32 attrib = 0; attrib < m_numAttribs; ++attrib)
        values[attrib] = KeyVal(m_keys[attrib][m_numKeys - 1]);
}

// 0x55B1D4: caller presets m_numAttribs and the m_keys array.
void FxInterpInfo32_c::Load(unsigned long long file) {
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
        m_keys[attrib] = reinterpret_cast<int16*>(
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
            m_keys[attrib][key] = static_cast<int16>(
                static_cast<int32>(value * kValueScale));
        }
    }
}
