// CObjectData reimplementation from the arm64 disassembly of the
// locked target build (Initialise 0x5536AC, SetObjectData
// 0x53F584). Status: reversed, NOT verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
// - Initialise's bool argument is never read.
// - Preset entry 0 is only partly written (fields up to 0x1E);
//   bytes from 0x1F on keep whatever the array already held, and
//   presets 1..4 are memcpy copies of that partly-written entry
//   with one or two bytes patched. Re-running Initialise does
//   not clear the tail either.
// - Lines starting with '\0' or ';' are skipped; a line starting
//   with '*' stops parsing (rest of file unread). No other
//   whitespace/comment handling here (LoadLine already turned
//   ',' into ' ').
// - sscanf's return value is ignored; the slot was memset first,
//   so missing columns stay 0 (the %s buffers are unbounded).
// - fBuoyancyConstant is overwritten after parsing with
//   fMass * 0.008f * (100.0f / percentTemp), in that order; the
//   percent column itself is not stored.
// - nFxType is the parsed %d truncated to a byte, but the
//   FindFxSystemBP lookup is gated on the full int >= 1.
// - A model name that GetModelInfo cannot resolve does NOT
//   consume the slot: the next line reuses (and re-memsets) it.
// - Dedupe compares every field except pad21/pad51 with float
//   ==, so NaN fields never match and -0.0f matches 0.0f. The
//   scan covers presets 0..4 too, but a fast path first maps
//   "default-looking" records (mass/damageMult/field1C equal to
//   preset 0, field1D 0 or 4) straight onto presets 0..3 by
//   field1D/field1E without comparing the remaining fields.
// - No bounds check on the slot count against the 160 entries.
// - SetObjectData with m_dynamicIndex == -1 points the object at
//   preset 0, hardcodes mass/turnMass 99999.0f, touches only the
//   physical-flags word, and skips the damage-effect copy and
//   the field1D switch. Any other index (including other
//   negatives) indexes the array unchecked.
// - The heavy-mass flag fixup (fMass >= 99998.0f, i.e. NOT
//   fMass < 99998.0f, so NaN counts as heavy) runs before the
//   field1D switch; field1C == 0 additionally sets bit 31.
// - field1D case 8 sets centre-of-mass to (0, 0, colModel
//   bounding-box min.z * 0.8f) — min, not centre (TERAMATI).

#include "ObjectData.h"

#include <cstdio>
#include <cstring>

#include "../Core/FileLoader.h"  // CFileLoader::LoadLine
#include "../Fx/FxManager.h"     // g_fxMan.FindFxSystemBP
#include "../ModelInfo/ModelInfo.h" // CModelInfo, CBaseModelInfo

CObjectInfo CObjectData::ms_aObjectInfo[160];

// ModelInfo.h still carries a placeholder CFileMgr (OpenFile/
// CloseFile only) that collides with Core/FileMgr.h, so SetDir
// is reached through its mangled name until that placeholder is
// deleted at integration.
extern void CFileMgr_SetDir(const char* dir)
    __asm__("_ZN8CFileMgr6SetDirEPKc"); // 0x4D28B0

namespace {

// CObject fields SetObjectData touches, at their Object.h
// offsets. A local layout because Object.h's partial CObjectInfo
// collides with this header's full one (see ObjectData.h note);
// delete this and include Object.h once that copy is removed.
struct ObjectLayout {
    char pad00[0x64];
    uint32 m_nPhysicalFlags;        // 0x64
    char pad68[0xB0 - 0x68];
    float m_fMass;                  // 0xB0
    float m_fTurnMass;              // 0xB4
    float m_fMassMultiplier;        // 0xB8, untouched here
    float m_fAirResistance;         // 0xBC
    float m_fElasticity;            // 0xC0
    float m_fBuoyancyConstant;      // 0xC4
    CVector m_vecCOM;               // 0xC8
    char padD4[0x1A4 - 0xD4];
    uint32 m_nObjectFlags;          // 0x1A4
    uint8 m_nCollisionDamageEffect; // 0x1A8
    char pad1A9[0x1C4 - 0x1A9];
    CObjectInfo* m_pObjectInfo __attribute__((packed)); // 0x1C4
};

VALIDATE_OFFSET(ObjectLayout, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(ObjectLayout, m_fMass, 0xB0);
VALIDATE_OFFSET(ObjectLayout, m_fTurnMass, 0xB4);
VALIDATE_OFFSET(ObjectLayout, m_fAirResistance, 0xBC);
VALIDATE_OFFSET(ObjectLayout, m_fElasticity, 0xC0);
VALIDATE_OFFSET(ObjectLayout, m_fBuoyancyConstant, 0xC4);
VALIDATE_OFFSET(ObjectLayout, m_vecCOM, 0xC8);
VALIDATE_OFFSET(ObjectLayout, m_nObjectFlags, 0x1A4);
VALIDATE_OFFSET(ObjectLayout, m_nCollisionDamageEffect, 0x1A8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ObjectLayout, m_pObjectInfo, 0x1C4);
#pragma GCC diagnostic pop

// Field-by-field equality of the dedupe scan (TERAMATI order is
// irrelevant; pad21/pad51 are not compared).
bool SameObjectInfo(const CObjectInfo& a, const CObjectInfo& b) {
    return a.fMass == b.fMass && a.fTurnMass == b.fTurnMass &&
           a.fAirResistance == b.fAirResistance &&
           a.fElasticity == b.fElasticity &&
           a.fBuoyancyConstant == b.fBuoyancyConstant &&
           a.field14 == b.field14 &&
           a.fDamageMultiplier == b.fDamageMultiplier &&
           a.field1C == b.field1C && a.field1D == b.field1D &&
           a.field1E == b.field1E && a.bExplodes == b.bExplodes &&
           a.nFxType == b.nFxType &&
           a.vecFxOffset.x == b.vecFxOffset.x &&
           a.vecFxOffset.y == b.vecFxOffset.y &&
           a.vecFxOffset.z == b.vecFxOffset.z &&
           a.pFxSystemBP == b.pFxSystemBP &&
           a.fBreakThreshold == b.fBreakThreshold &&
           a.vecBreak.x == b.vecBreak.x &&
           a.vecBreak.y == b.vecBreak.y &&
           a.vecBreak.z == b.vecBreak.z &&
           a.fBreakArg == b.fBreakArg && a.field4C == b.field4C &&
           a.field50 == b.field50;
}

} // namespace

void CObjectData::Initialise(char* name, bool /*unknown*/) {
    // Preset 0; only the fields below are written (quirk above).
    // 1599.9841f is the exact rodata/immediate value
    // 0x44C7FF7E (TERAMATI), i.e. 99999 * 0.008 * 2 rounded.
    CObjectInfo& preset = ms_aObjectInfo[0];
    preset.fMass = 99999.0f;
    preset.fTurnMass = 99999.0f;
    preset.fAirResistance = 0.99f;
    preset.fElasticity = 0.1f;
    preset.fBuoyancyConstant = 1599.9841f;
    preset.field14 = 0.0f;
    preset.fDamageMultiplier = 1.0f;
    preset.field1C = 0;
    preset.field1D = 0;
    preset.field1E = 2;

    std::memcpy(&ms_aObjectInfo[1], &preset, sizeof(CObjectInfo));
    ms_aObjectInfo[1].field1E = 0;
    std::memcpy(&ms_aObjectInfo[2], &preset, sizeof(CObjectInfo));
    ms_aObjectInfo[2].field1D = 4;
    std::memcpy(&ms_aObjectInfo[3], &preset, sizeof(CObjectInfo));
    ms_aObjectInfo[3].field1D = 4;
    ms_aObjectInfo[3].field1E = 0;
    std::memcpy(&ms_aObjectInfo[4], &preset, sizeof(CObjectInfo));
    ms_aObjectInfo[4].field1D = 5;

    CFileMgr_SetDir("");
    unsigned long long file = CFileMgr::OpenFile(name, "rb");

    int32 count = 5;
    char* line = CFileLoader::LoadLine(file);
    while (line != nullptr) {
        if (line[0] == '*') {
            break;
        }
        if (line[0] != '\0' && line[0] != ';') {
            CObjectInfo& info = ms_aObjectInfo[count];
            std::memset(static_cast<void*>(&info), 0,
                        sizeof(CObjectInfo));

            char modelName[256]; // size INFERENSI from stack frame
            char fxName[256];    // size INFERENSI from stack frame
            float percentTemp;
            int32 field1CTemp, field1DTemp, field1ETemp;
            int32 bExplodesTemp, nFxTypeTemp, field50Temp;
            std::sscanf(line,
                        "%s %f %f %f %f %f %f %f %d %d %d %d %d "
                        "%f %f %f %s %f %f %f %f %f %d %d",
                        modelName, &info.fMass, &info.fTurnMass,
                        &info.fAirResistance, &info.fElasticity,
                        &percentTemp, &info.field14,
                        &info.fDamageMultiplier, &field1CTemp,
                        &field1DTemp, &field1ETemp, &bExplodesTemp,
                        &nFxTypeTemp, &info.vecFxOffset.x,
                        &info.vecFxOffset.y, &info.vecFxOffset.z,
                        fxName, &info.fBreakThreshold,
                        &info.vecBreak.x, &info.vecBreak.y,
                        &info.vecBreak.z, &info.fBreakArg,
                        &info.field4C, &field50Temp);

            info.pFxSystemBP = nullptr;
            info.nFxType = static_cast<uint8>(nFxTypeTemp);
            if (nFxTypeTemp >= 1) {
                info.pFxSystemBP = g_fxMan.FindFxSystemBP(fxName);
            }
            info.fBuoyancyConstant =
                info.fMass * 0.008f * (100.0f / percentTemp);
            info.field1C = static_cast<uint8>(field1CTemp);
            info.field1D = static_cast<uint8>(field1DTemp);
            info.field1E = static_cast<uint8>(field1ETemp);
            info.bExplodes = static_cast<uint8>(bExplodesTemp);
            info.field50 = static_cast<uint8>(field50Temp);

            CBaseModelInfo* modelInfo =
                CModelInfo::GetModelInfo(modelName, nullptr);
            if (modelInfo != nullptr) {
                if (info.fMass == preset.fMass &&
                    info.fDamageMultiplier ==
                        preset.fDamageMultiplier &&
                    info.field1C == preset.field1C &&
                    (info.field1D == preset.field1D ||
                     info.field1D == ms_aObjectInfo[2].field1D)) {
                    // Fast path onto presets 0..3 (TERAMATI
                    // mapping); remaining fields not compared.
                    if (info.field1D != preset.field1D) {
                        modelInfo->m_dynamicIndex =
                            info.field1E != 0 ? 2 : 3;
                    } else {
                        modelInfo->m_dynamicIndex =
                            info.field1E != 0 ? 0 : 1;
                    }
                } else {
                    int32 i = 0;
                    while (i < count &&
                           !SameObjectInfo(info, ms_aObjectInfo[i])) {
                        ++i;
                    }
                    modelInfo->m_dynamicIndex =
                        static_cast<int16>(i);
                    if (i == count) {
                        ++count;
                    }
                }
            }
            // Unresolved model: slot not consumed (quirk above).
        }
        line = CFileLoader::LoadLine(file);
    }
    CFileMgr::CloseFile(file);
}

void CObjectData::SetObjectData(int32 modelId, CObject& object) {
    ObjectLayout& obj = reinterpret_cast<ObjectLayout&>(object);
    CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[modelId];
    int16 index = modelInfo->m_dynamicIndex;

    if (index == -1) {
        obj.m_pObjectInfo = &ms_aObjectInfo[0];
        obj.m_fMass = 99999.0f;
        obj.m_fTurnMass = 99999.0f;
        obj.m_nPhysicalFlags =
            (obj.m_nPhysicalFlags & 0xFF7FFFF1u) | 0x8000000Cu;
        return;
    }

    CObjectInfo& info = ms_aObjectInfo[index];
    obj.m_pObjectInfo = &info;
    obj.m_fMass = info.fMass;
    obj.m_fTurnMass = info.fTurnMass;
    obj.m_fAirResistance = info.fAirResistance;
    obj.m_fElasticity = info.fElasticity;
    obj.m_fBuoyancyConstant = info.fBuoyancyConstant;
    obj.m_nCollisionDamageEffect = info.field1C;

    if (!(info.fMass < 99998.0f)) {
        uint32 flags = obj.m_nPhysicalFlags & ~0xEu;
        obj.m_nPhysicalFlags = flags | 0xCu;
        if (info.field1C == 0) {
            obj.m_nPhysicalFlags = flags | 0x8000000Cu;
        }
    }

    switch (info.field1D) {
    case 6:
        obj.m_nPhysicalFlags |= 0x20u;
        obj.m_nObjectFlags &= ~0xC000u;
        break;
    case 7:
        obj.m_nPhysicalFlags |= 0x2Cu;
        obj.m_nObjectFlags =
            (obj.m_nObjectFlags & ~0xC000u) | 0x4000u;
        break;
    case 8:
        obj.m_nPhysicalFlags |= 0x40u;
        obj.m_vecCOM.x = 0.0f;
        obj.m_vecCOM.y = 0.0f;
        obj.m_vecCOM.z =
            modelInfo->m_pColModel->m_boxBound.m_vecMin.z * 0.8f;
        break;
    case 9:
        obj.m_nPhysicalFlags =
            (obj.m_nPhysicalFlags & ~0x82u) | 0x80u;
        break;
    default:
        break;
    }
}
