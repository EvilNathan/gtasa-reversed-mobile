// CCustomBuildingRenderer bodies from the arm64 disassembly
// of the locked target at 0x38B4F4..0x38B7A8. See
// CustomBuildingRenderer.h for layout/conflict notes.
// Status: reversed, NOT verified on device.
#include "CustomBuildingRenderer.h"

#include "../Core/Clock.h" // CClock::ms_nGameClock{...}

#include <cstddef>
#include <cstring>

// External dependency, not yet reversed in this repo; declared
// with its original mangled name (address TERAMATI via
// PLT/GOT relocation).
int32 GetPipelineID(RpAtomic* atomic)
    asm("_Z13GetPipelineIDP8RpAtomic"); // 0x574380

namespace {

template <typename T>
T At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Day/night-data test shared by AtomicSetup and
// IsCBPCPipelineAttached (TERAMATI, same instruction shape
// at 0x38B560.. and 0x38B5D0..): geometry flags +0x10 with
// both bits 0x208 set short-circuits to true; otherwise the
// extra-vert-colour plugin data and the prelit pointer at
// geometry +0x40 must both be non-null (checked in that
// order, short-circuiting). No null check on atomic/geometry
// anywhere in this TU (quirk kept).
bool HasDayNightData(RpAtomic* atomic) {
    RpGeometry* geometry = At<RpGeometry*>(atomic, 0x30);
    const uint32 flags = At<uint32>(geometry, 0x10);
    if ((0x208u & ~flags) == 0) return true;
    if (!CCustomBuildingDNPipeline::GetExtraVertColourPtr(geometry))
        return false;
    return At<void*>(geometry, 0x40) != nullptr;
}

// IEEE half -> float, bit-exact (subnormals, inf, NaN).
float HalfToFloat(uint16 bits) {
    const uint32 sign = (bits & 0x8000u) << 16;
    const uint32 exp = (bits >> 10) & 0x1Fu;
    const uint32 frac = bits & 0x3FFu;
    uint32 out;
    if (exp == 0) {
        if (frac == 0) {
            out = sign;
        } else { // subnormal: normalise
            uint32 e = 0x71u; // 127 - 15 - 1
            uint32 f = frac;
            while ((f & 0x400u) == 0) {
                f <<= 1;
                e--;
            }
            out = sign | (e << 23) | ((f & 0x3FFu) << 13);
        }
    } else if (exp == 0x1Fu) {
        out = sign | 0x7F800000u | (frac << 13);
    } else {
        out = sign | ((exp + 112u) << 23) | (frac << 13);
    }
    float value;
    std::memcpy(&value, &out, sizeof(value));
    return value;
}

// Body shared by UpdateDayNightBalanceParam (0x38B610) and
// Update (0x38B6DC); the original duplicates it verbatim.
void UpdateBalance() {
    // CClock::GetMinutesSinceMidnight inlined (DWARF clock.h:48,
    // call line 224 in both bodies). Quirk kept: the uint16
    // ms_nGameClockSeconds is loaded as an fp16 (ldr h0) and
    // converted half->float (TERAMATI 0x38B630/0x38B64C), so
    // an integer second count contributes almost nothing
    // instead of seconds/60.
    const float minutes = HalfToFloat(CClock::ms_nGameClockSeconds) /
                              60.0f +
                          static_cast<float>(
                              CClock::ms_nGameClockHours * 60 +
                              CClock::ms_nGameClockMinutes);
    // Branch shapes (b.ge / b.lt) and constants TERAMATI:
    // night 1.0 before 06:00, ramp down 06:00-07:00, day 0.0
    // 07:00-20:00, ramp up 20:00-21:00 (via /-60.0f), night
    // 1.0 from 21:00. A NaN minutes lands in the first branch
    // (fcmp/b.ge), as in the original.
    float balance;
    if (!(minutes >= 360.0f)) {
        balance = 1.0f;
    } else if (!(minutes >= 420.0f)) {
        balance = (420.0f - minutes) / 60.0f;
    } else if (minutes < 1200.0f) {
        balance = 0.0f;
    } else if (!(minutes >= 1260.0f)) {
        balance = (1260.0f - minutes) / -60.0f + 1.0f;
    } else {
        balance = 1.0f;
    }
    CCustomBuildingDNPipeline::m_fDNBalanceParam = balance;
}

} // namespace

// 0x38B4F4 / 0x38B4F8: bare ret.
CCustomBuildingRenderer::CCustomBuildingRenderer() {}
CCustomBuildingRenderer::~CCustomBuildingRenderer() {}

// 0x38B4FC: short-circuits on the plain pipeline; the DN
// result is bool-ified (cset ne), the plain failure returns
// its 0 unchanged.
bool CCustomBuildingRenderer::Initialise() {
    if (!CCustomBuildingPipeline::CreatePipe()) return false;
    return CCustomBuildingDNPipeline::CreatePipe() != 0;
}

// 0x38B520
void CCustomBuildingRenderer::Shutdown() {
    CCustomBuildingPipeline::DestroyPipe();
    CCustomBuildingDNPipeline::DestroyPipe();
}

// 0x38B534
bool CCustomBuildingRenderer::PluginAttach() {
    return CCustomBuildingDNPipeline::ExtraVertColourPluginAttach() !=
           0;
}

// 0x38B550
RpAtomic* CCustomBuildingRenderer::AtomicSetup(RpAtomic* atomic) {
    if (HasDayNightData(atomic))
        return CCustomBuildingDNPipeline::CustomPipeAtomicSetup(atomic);
    return CCustomBuildingPipeline::CustomPipeAtomicSetup(atomic);
}

// 0x38B5A8: (id | 4) collapses the DN id 0x53F20098 and the
// plain id 0x53F2009C onto one comparison (TERAMATI orr #4).
// With neither attached it still returns 1 when the geometry
// carries day/night data (quirk kept).
RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(
    RpAtomic* atomic) {
    if ((static_cast<uint32>(GetPipelineID(atomic)) | 4u) ==
        0x53F2009Cu)
        return 1;
    return HasDayNightData(atomic) ? 1 : 0;
}

// 0x38B610
void CCustomBuildingRenderer::UpdateDayNightBalanceParam() {
    UpdateBalance();
}

// 0x38B6DC
void CCustomBuildingRenderer::Update() { UpdateBalance(); }
