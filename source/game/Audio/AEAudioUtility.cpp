// CAEAudioUtility — see AEAudioUtility.h. Reimplemented from
// the arm64 disassembly of the locked target build. Status:
// reversed, NOT yet verified on device.
#include "AEAudioUtility.h"

#include <cmath>
#include <cstdlib>

#include "../Core/Physical.h" // CWorld, CPed, FindPlayerPed/Vehicle

// --- External globals/functions (original mangled names) ---
// int[30] in DWARF (AEAudioUtility.cpp:25, 0x867BD4), declared
// unsized here because GetBankAndSound... indexes it up to
// 199 (see quirk there).
extern int32 gScriptBanksLookup[] asm("gScriptBanksLookup");
uint32 OS_TimeMS() asm("_Z9OS_TimeMSv"); // 0x321F68

float CAEAudioUtility::m_sfLogLookup[50][2];

namespace {

// The original converts float->int with fcvtms (floor) /
// fcvtzs (truncate), which saturate to INT32_MIN/MAX and map
// NaN to 0 (TERAMATI instruction choice; saturation/NaN
// behaviour is the ARM definition). A plain C++ cast is UB
// out of range, so reproduce the instruction semantics.
int32 FloorToInt32(float value) {
    if (std::isnan(value))
        return 0;
    if (value >= 2147483648.0f)
        return INT32_MAX;
    if (value < -2147483648.0f)
        return INT32_MIN;
    return static_cast<int32>(std::floor(value));
}
int32 TruncToInt32(float value) {
    if (std::isnan(value))
        return 0;
    if (value >= 2147483648.0f)
        return INT32_MAX;
    if (value < -2147483648.0f)
        return INT32_MIN;
    return static_cast<int32>(value);
}

} // namespace

// 0x5591B4. Seeds two pairs, then fills m_sfLogLookup[2..49]
// [0] with 10 / 1.2^i for i = 47..0 (so [49][0] = 10 and
// [2][0] is the smallest). The [1] column of pairs 2..49 is
// never written (TERAMATI: 4-byte stores at 8-byte stride) —
// zero only because the table is BSS; a second call leaves
// whatever was there. Finally [1][1] is overwritten with
// log10 of the last value written (10), i.e. 1, replacing
// the -100 seed.
void CAEAudioUtility::StaticInitialise() {
    m_sfLogLookup[0][0] = 0.0f;
    m_sfLogLookup[0][1] = -100.0f;
    m_sfLogLookup[1][0] = 1.0e-5f;
    m_sfLogLookup[1][1] = -100.0f;
    float value = 0.0f;
    for (int32 i = 47; i >= 0; --i) {
        value = 10.0f / std::pow(1.2f, static_cast<float>(i));
        m_sfLogLookup[49 - i][0] = value;
    }
    m_sfLogLookup[1][1] = std::log10(value);
}

// 0x46DBD0. Inclusive range. Quirk: rand() is masked to 16
// bits and scaled by 1/65536 (TERAMATI constant 0x37800000),
// unlike the float overload's full-range 2^-31 scaling, so
// only 65536 distinct fractions occur. min > max is not
// guarded; the arithmetic just runs backwards.
int32 CAEAudioUtility::GetRandomNumberInRange(int32 min, int32 max) {
    const float fraction =
        static_cast<float>(std::rand() & 0xFFFF) * (1.0f / 65536.0f);
    const float span = static_cast<float>(1 - min + max);
    return TruncToInt32(fraction * span) + min;
}

// 0x46DC24. rand() scaled by 2^-31 (TERAMATI constant
// 0x30000000), so the result is in [min, max) for min < max
// as long as rand() <= RAND_MAX = 2^31-1 (INFERENSI: the
// Android libc RAND_MAX; BELUM TERBUKTI on device).
float CAEAudioUtility::GetRandomNumberInRange(float min, float max) {
    const float fraction =
        static_cast<float>(std::rand()) * (1.0f / 2147483648.0f);
    return (max - min) * fraction + min;
}

// 0x46DC60. probability >= 1 returns true without calling
// rand() (TERAMATI). probability <= 0 still calls rand() and
// (for rand() >= 0) returns false. NaN probability takes the
// rand() path and returns TRUE: fcmp with a NaN operand sets
// N=0,Z=0,C=1,V=1, so cset lt (N != V) is 1 (TERAMATI
// 0x46DC94). !(roll >= probability) reproduces that;
// roll < probability would give false for NaN.
uint8 CAEAudioUtility::ResolveProbability(float probability) {
    if (probability >= 1.0f)
        return 1;
    const float roll =
        static_cast<float>(std::rand()) * (1.0f / 2147483648.0f);
    return !(roll >= probability) ? 1 : 0;
}

// 0x46DCB0. Maps a script-slot audio event to bank/sound.
// Returns 0 (writing nothing) for event < 1800. Events
// 1800..1999 take the bank from gScriptBanksLookup[event -
// 1800] and sound = -1 — quirk TERAMATI: the table is
// int[30], so events >= 1830 read past it into the adjacent
// gCollisionLookup data in the original; the unsized extern
// above preserves that read. Event 0xFFFF is special: bank
// 291, sound 0 or 2 from slot bit 0, or 0 when slot > 3
// (unsigned compare, so negative slots also give 0). All
// other events >= 2000: bank = floor((event - 2000) / 200)
// + 147, sound = (event - 2000) % 200.
uint8 CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
    int32* event, int32* bank, int32* sound, int32 slot) {
    const int32 audioEvent = *event;
    if (audioEvent < 1800)
        return 0;
    if (audioEvent <= 1999) {
        *bank = gScriptBanksLookup[audioEvent - 1800];
        *sound = -1;
        return 1;
    }
    if (audioEvent == 0xFFFF) {
        *bank = 291;
        *sound = static_cast<uint32>(slot) > 3
                     ? 0
                     : ((slot & 1) << 1);
        return 1;
    }
    const int32 offset = audioEvent - 2000;
    *bank = FloorToInt32(static_cast<float>(offset) / 200.0f) + 147;
    *sound = offset % 200;
    return 1;
}

// 0x46DD64. Piecewise-linear interpolation over numPoints
// (x, y) pairs, clamped to the end y values outside the x
// range. Quirks TERAMATI: points[numPoints - 1] is read
// before any bounds check (numPoints <= 0 reads out of
// bounds), x exactly on an interior knot interpolates on
// the segment ending at that knot, duplicate x knots divide
// by zero, and NaN x returns points[numPoints - 1][1]: the
// first fcmp (last.x vs x) b.ge is NOT taken for unordered,
// so the last-y return fires before the first-point check
// (TERAMATI 0x46DD74). The scan is linear from the second point.
float CAEAudioUtility::GetPiecewiseLinear(float x, int16 numPoints,
                                         float (*points)[2]) {
    if (!(points[numPoints - 1][0] >= x))
        return points[numPoints - 1][1];
    // Negated <, not >=: the original's fcmp/b.ge also takes
    // this branch when either side is NaN.
    if (!(points[0][0] < x))
        return points[0][1];
    int32 i = 1;
    while (i < numPoints && points[i][0] < x)
        ++i;
    const float x0 = points[i - 1][0];
    const float y0 = points[i - 1][1];
    const float x1 = points[i][0];
    const float y1 = points[i][1];
    return (x - x0) / (x1 - x0) * (y1 - y0) + y0;
}

// 0x46DE00. FindPlayerVehicle(PlayerInFocus, true) first;
// FindPlayerPed(-1) is called unconditionally (TERAMATI:
// both calls happen before either result is tested). If the
// player has no vehicle, falls back to the ped's
// m_pAttachToEntity (+0x150) when that entity's type
// (m_info.nType, +0x5A low 3 bits) is 2 (vehicle, INFERENSI
// from Entity.h), else nullptr.
CVehicle* CAEAudioUtility::FindVehicleOfPlayer() {
    CVehicle* vehicle = FindPlayerVehicle(CWorld::PlayerInFocus, true);
    CPed* ped = FindPlayerPed(-1);
    if (vehicle != nullptr)
        return vehicle;
    if (ped == nullptr)
        return nullptr;
    CEntity* attached = ped->m_pAttachToEntity;
    if (attached == nullptr)
        return nullptr;
    if (attached->m_info.nType != 2)
        return nullptr;
    return reinterpret_cast<CVehicle*>(attached);
}

// 0x46DE64. log10 with a floor: below 1e-5 (including
// negatives and zero) returns -5. NaN also returns -5: the
// fcmp/b.ge to log10f is not taken for unordered (TERAMATI
// 0x46DE6C). m_sfLogLookup is not used.
float CAEAudioUtility::AudioLog10(float value) {
    if (!(value >= 1.0e-5f))
        return -5.0f;
    return std::log10(value);
}

// 0x46DE80. OS_TimeMS truncated/zero-extended from 32 bits
// (TERAMATI mov w0, w0) despite the uint64 return type.
uint64 CAEAudioUtility::GetCurrentTimeInMilliseconds() {
    return static_cast<uint32>(OS_TimeMS());
}

// 0x46DE98. floor(bytes / (channels * sampleRate * 0.002))
// where 0.002 = 2 bytes per sample / 1000 ms (INFERENSI).
// channels * sampleRate is 32-bit unsigned arithmetic
// (TERAMATI mul w8) before conversion to float, so it wraps
// on overflow. Zero channels/rate divides by zero: +inf
// floors to INT32_MAX via fcvtms saturation, 0/0 is NaN
// and gives 0 (see FloorToInt32).
int32 CAEAudioUtility::ConvertFromBytesToMS(uint32 bytes,
                                            uint32 sampleRate,
                                            uint16 channels) {
    const float bytesPerMs =
        static_cast<float>(static_cast<uint32>(channels) * sampleRate) *
        0.002f;
    return FloorToInt32(static_cast<float>(bytes) / bytesPerMs);
}

// 0x46DEC0. floor(ms * channels * sampleRate * 0.002), then
// quirk TERAMATI: the remainder modulo 2*channels is ADDED
// instead of subtracted, so the result overshoots the next
// frame boundary rather than aligning down to it (e.g. a
// raw 100 bytes at 2 channels becomes 100 + 100 % 4 = 100,
// raw 101 becomes 102). channels == 0 makes bytesPerMs 0
// and the raw value 0; the original's sdiv by zero (which
// yields 0 on ARM) is reproduced explicitly below instead
// of invoking C++ UB.
int32 CAEAudioUtility::ConvertFromMSToBytes(uint32 ms,
                                            uint32 sampleRate,
                                            uint16 channels) {
    const float bytesPerMs =
        static_cast<float>(static_cast<uint32>(channels) * sampleRate) *
        0.002f;
    const int32 bytes =
        FloorToInt32(bytesPerMs * static_cast<float>(ms));
    const int32 frameBytes = static_cast<int32>(channels) * 2;
    const int32 remainder =
        frameBytes != 0 ? bytes % frameBytes : bytes;
    return bytes + remainder;
}
