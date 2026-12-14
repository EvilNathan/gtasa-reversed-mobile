#include "FxSystemBP.h"

#include <cstdio>
#include <cstring>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey (reversed)

// FxSystemBP_c — see FxSystemBP.h. Reimplemented from the
// arm64 disassembly at 0x43EDC8..0x43EFE4 and
// 0x559940..0x559D58 of the locked target.
// Status: reversed, NOT yet verified on device.

// ---- Externals (asm labels are the original mangled names) ----
// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
// FxMemoryPool_c::GetMem (Effects/fxMem.cpp, not reversed).
uint8* FxMemoryPool_GetMem(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
// FxEmitterBP_c (reversed, Fx/FxEmitter.cpp; its header cannot
// be included here, see FxSystemBP.h conflicts).
void* FxEmitterBP_OperatorNew(unsigned long size)
    asm("_ZN13FxEmitterBP_cnwEm");
void* FxEmitterBP_Ctor(void* emitter) asm("_ZN13FxEmitterBP_cC1Ev");
uint8 FxEmitterBP_IsFxInfoPresent(void* emitter, int32 type)
    asm("_ZN13FxEmitterBP_c15IsFxInfoPresentEi");
// Global FxManager_c (reversed, Fx/FxManager.cpp); only its
// m_fxMemPool at +0x100 is touched here.
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380

namespace {

// g_fxMan.m_fxMemPool.GetMem(size, 4) (TERAMATI at every
// allocation site in this class).
void* PoolAlloc(int32 size) {
    return FxMemoryPool_GetMem(g_fxMan + 0x100, size, 4);
}

} // namespace

FxSystemBP_c::FxSystemBP_c() : m_boundingSphere(nullptr) {}

FxSystemBP_c::~FxSystemBP_c() {}

void* FxSystemBP_c::operator new(unsigned long size) {
    return PoolAlloc(static_cast<int32>(size));
}

void FxSystemBP_c::Unload() {}

uint8 FxSystemBP_c::Update(float deltaTime) {
    for (int32 i = 0; i < m_numFxPrimBPs; ++i) {
        m_fxPrimBPPtrs[i]->Update(deltaTime);
    }
    return 0;
}

void FxSystemBP_c::Render(RwCamera* camera, float alpha,
                          uint8 heatHaze) {
    for (int32 i = 0; i < m_numFxPrimBPs; ++i) {
        m_fxPrimBPPtrs[i]->Render(camera, 0, alpha, heatHaze);
    }
}

uint8 FxSystemBP_c::FreePrtFromSystem(FxSystem_c* system) {
    for (int32 i = 0; i < m_numFxPrimBPs; ++i) {
        if (m_fxPrimBPPtrs[i]->FreePrtFromPrim(system)) {
            return 1;
        }
    }
    return 0;
}

FxSphere_c* FxSystemBP_c::GetBoundingSphere() {
    return m_boundingSphere;
}

void FxSystemBP_c::SetBoundingSphere(RwV3d* center, float radius) {
    if (radius > 0.0f && !m_boundingSphere) {
        FxSphere_c* sphere =
            static_cast<FxSphere_c*>(PoolAlloc(0x14));
        sphere->m_lastPlaneRejected = 0;
        m_boundingSphere = sphere;
        sphere->m_center = *center;
        sphere->m_radius = radius;
    }
}

uint8 FxSystemBP_c::Load(char* /*name*/, unsigned long long file,
                         int32 version) {
    char line[0x100];
    char label[0x20];
    char token[0x80];
    char sysName[0x20];
    // Fixed 8-prim stack array in the original (INFERENSI from
    // the frame layout); the sphere centre is sscanf'd into
    // the first name slot, exactly as the original overlaps
    // them (TERAMATI).
    union {
        FxName32_t primNames[8][4];
        float sphereCenter[3];
    };
    float sphereRadius;
    float cullDist;
    int32 tmpInt;

    ReadLine(file, line, 0x100);
    if (version >= 101) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %s", label, token);
    }
    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %s", label, sysName);
    m_hashName = CKeyGen::GetUppercaseKey(sysName);

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %f", label, &m_length);

    if (version >= 106) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %f", label, &m_loopIntervalMin);
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %f", label, &m_loopIntervalMax);
    } else {
        m_loopIntervalMin = 0.0f;
        m_loopIntervalMax = 0.0f;
    }

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", label, &tmpInt);
    m_playMode = static_cast<int8>(tmpInt);

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %f", label, &cullDist);
    m_cullDist_ui16 =
        static_cast<uint16>(static_cast<int32>(cullDist * 256.0f));

    if (version >= 104) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %f %f %f %f", label, &sphereCenter[0],
                    &sphereCenter[1], &sphereCenter[2], &sphereRadius);
        m_boundingSphere = nullptr;
        SetBoundingSphere(
            reinterpret_cast<RwV3d*>(sphereCenter), sphereRadius);
    }

    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", label, &tmpInt);
    m_numFxPrimBPs = static_cast<int8>(tmpInt);
    m_fxPrimBPPtrs = static_cast<FxPrimBP_c**>(
        PoolAlloc(m_numFxPrimBPs * 8));

    for (int32 i = 0; i < m_numFxPrimBPs; ++i) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s", label);
        if (std::strcmp(label, "FX_PRIM_EMITTER_DATA:") == 0) {
            void* mem = FxEmitterBP_OperatorNew(0x78);
            FxPrimBP_c* prim =
                static_cast<FxPrimBP_c*>(FxEmitterBP_Ctor(mem));
            m_fxPrimBPPtrs[i] = prim;
            // FxEmitterBP_c::m_hasFlatFxInfo / m_hasHeatHazeFxInfo
            uint8* emitterBytes = static_cast<uint8*>(mem);
            emitterBytes[0x74] = 0;
            emitterBytes[0x75] = 0;
            ReadLine(file, line, 0x100);
            prim->Load(file, version, primNames[i]);
            emitterBytes[0x74] =
                FxEmitterBP_IsFxInfoPresent(mem, 0x4020);
            emitterBytes[0x75] =
                FxEmitterBP_IsFxInfoPresent(mem, 0x4008);
        }
        // Non-emitter header: slot left untouched (quirk).
    }

    if (version > 107) {
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s %d", label, &tmpInt);
        if (version != 108) {
            ReadLine(file, line, 0x100);
            std::sscanf(line, "%s %s", label, token);
        }
    }

    for (int32 i = 0; i < m_numFxPrimBPs; ++i) {
        m_fxPrimBPPtrs[i]->LoadTextures(primNames[i], version);
    }
    return 0;
}
