#include "FxPrimBP.h"

#include <cstdio>

// FxPrimBP_c — see FxPrimBP.h. Reimplemented from the arm64
// disassembly at 0x43E9C8..0x43EBD4 and 0x559FB8..0x55A3C8
// of the locked target. Status: reversed, NOT yet verified
// on device.

// ---- Externals (asm labels are the original mangled names) ----
// RenderWare texture destroy (not reversed).
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
// FxMemoryPool_c::GetMem (reversed, Fx/FxMemoryPool.cpp).
uint8* FxMemoryPool_GetMem(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
// FxInfoManager_c dtor / Load (reversed,
// Fx/FxInfoManager.cpp). Declared via asm labels because
// FxEmitter.h defaulted the member dtor (a declared one
// would run twice) and spells Load as returning uint8
// where the original returns void (mangling identical).
void FxInfoManager_Dtor(void* man)
    asm("_ZN15FxInfoManager_cD2Ev");
void FxInfoManager_Load(void* man, unsigned long long file,
                        int32 version)
    asm("_ZN15FxInfoManager_c4LoadEyi");
// Global FxManager_c (reversed, Fx/FxManager.cpp); only its
// m_fxMemPool at +0x100 is touched here.
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380

// 0x43E9C8 (C2 only; protected, abstract base). Only the
// List_c member is constructed and the 4 texture pointers
// nulled; every other field is left uninitialised
// (TERAMATI).
FxPrimBP_c::FxPrimBP_c()
    : m_texturePtr(nullptr), m_texturePtr2(nullptr),
      m_texturePtr3(nullptr), m_texturePtr4(nullptr) {}

// 0x43EA08 (D1/D2; D0 0x43EA70 is a `brk #1` trap in the
// original pure-virtual vtable). Destroys textures 1-3
// only — m_texturePtr4 and m_matVals_i16 leak (TERAMATI).
// The List_c member dtor runs after this body, matching
// the original tail call; m_fxInfoMan's real dtor is
// invoked explicitly because the header defaulted it.
FxPrimBP_c::~FxPrimBP_c() {
    if (m_texturePtr) {
        RwTextureDestroy(m_texturePtr);
        m_texturePtr = nullptr;
    }
    if (m_texturePtr2) {
        RwTextureDestroy(m_texturePtr2);
        m_texturePtr2 = nullptr;
    }
    if (m_texturePtr3) {
        RwTextureDestroy(m_texturePtr3);
        m_texturePtr3 = nullptr;
    }
    FxInfoManager_Dtor(&m_fxInfoMan);
}

// 0x43EA74. Writes right/up/at/pos from the fixed-point
// matrix (int16 / 32767.0f), or identity + zero pos when
// m_matVals_i16 is null; flags/pad words untouched either
// way (TERAMATI). The original returns void (INFERENSI
// from DWARF) leaving `this` in x0; the header declaration
// returns RwMatrixTag*, so `this` is returned reinterpreted
// to preserve that register state.
RwMatrixTag* FxPrimBP_c::GetRWMatrix(RwMatrixTag* matrix) {
    if (m_matVals_i16) {
        float* out[12] = {&matrix->right.x, &matrix->right.y,
                          &matrix->right.z, &matrix->up.x,
                          &matrix->up.y,    &matrix->up.z,
                          &matrix->at.x,    &matrix->at.y,
                          &matrix->at.z,    &matrix->pos.x,
                          &matrix->pos.y,   &matrix->pos.z};
        for (int32 i = 0; i < 12; ++i) {
            *out[i] = static_cast<float>(m_matVals_i16[i]) /
                      32767.0f;
        }
    } else {
        matrix->right = {1.0f, 0.0f, 0.0f};
        matrix->up = {0.0f, 1.0f, 0.0f};
        matrix->at = {0.0f, 0.0f, 1.0f};
        matrix->pos = {0.0f, 0.0f, 0.0f};
    }
    return reinterpret_cast<RwMatrixTag*>(this);
}

// 0x559FB8. Always returns 1; every ReadLine/sscanf result
// is ignored (TERAMATI). Buffer sizes INFERENSI from the
// frame layout (line 0x100, label 0x80).
uint8 FxPrimBP_c::Load(unsigned long long file, int32 version,
                       FxName32_t* names) {
    char line[0x100];
    char label[0x80];
    float mat[12];
    int32 tmpInt;

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s", label);

    ReadLine(file, line, 0x100);
    // Quirk: both %s conversions write the same buffer.
    std::sscanf(line, "%s %s", label, label);

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %f %f %f %f %f %f %f %f %f %f %f %f",
                label, &mat[0], &mat[1], &mat[2], &mat[3],
                &mat[4], &mat[5], &mat[6], &mat[7], &mat[8],
                &mat[9], &mat[10], &mat[11]);

    // Exact float equality; NaN therefore counts as
    // non-identity, exactly as the fcmp/b.ne chain does.
    if (mat[0] == 1.0f && mat[1] == 0.0f && mat[2] == 0.0f &&
        mat[3] == 0.0f && mat[4] == 1.0f && mat[5] == 0.0f &&
        mat[6] == 0.0f && mat[7] == 0.0f && mat[8] == 1.0f &&
        mat[9] == 0.0f && mat[10] == 0.0f && mat[11] == 0.0f) {
        m_matVals_i16 = nullptr;
    } else {
        // Pool allocation at align 2 (TERAMATI); any previous
        // m_matVals_i16 leaks.
        m_matVals_i16 = reinterpret_cast<int16*>(
            FxMemoryPool_GetMem(g_fxMan + 0x100, 0x18, 2));
        for (int32 i = 0; i < 12; ++i) {
            m_matVals_i16[i] = static_cast<int16>(
                static_cast<int32>(mat[i] * 32767.0f));
        }
    }

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %s", label, names[0].m_name);
    if (version >= 102) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %s", label, names[1].m_name);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %s", label, names[2].m_name);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %s", label, names[3].m_name);
    }

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", label, &tmpInt);
    m_alphaOn = static_cast<uint8>(tmpInt);

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", label, &tmpInt);
    m_srcBlendId = static_cast<int8>(tmpInt);

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", label, &tmpInt);
    m_dstBlendId = static_cast<int8>(tmpInt);

    FxInfoManager_Load(&m_fxInfoMan, file, version);
    return 1;
}
