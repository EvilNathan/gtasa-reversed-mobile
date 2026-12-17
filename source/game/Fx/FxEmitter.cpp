#include "FxEmitter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

// FxEmitterBP_c — see FxEmitter.h. Reimplemented from the
// arm64 disassembly at 0x4370E0..0x438D34 and
// 0x559D58..0x559FB8 of the locked target. Status: reversed,
// NOT yet verified. RenderBegin/RenderEnd are called here
// where the original inlined them (identical globals/state,
// TERAMATI at 0x436C48/0x436E20); RenderAddTri is called as
// in the original.

// ---- Externals (not reversed yet unless noted; asm labels are
// the original mangled names) ----
void RenderBegin(RwRaster* raster, RwMatrixTag* matrix,
                 uint32 flags) asm("_Z11RenderBeginP8RwRasterP11RwMatrixTagj");
void RenderEnd() asm("_Z9RenderEndv");
void RenderAddTri(float x1, float y1, float z1, float x2,
                  float y2, float z2, float x3, float y3,
                  float z3, float u1, float v1, float u2,
                  float v2, float u3, float v3, int32 r1,
                  int32 g1, int32 b1, int32 a1, int32 r2,
                  int32 g2, int32 b2, int32 a2, int32 r3,
                  int32 g3, int32 b3, int32 a3)
    asm("_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count,
                            const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");
RwTexture* RwTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
uint8 CWaterLevel_GetWaterLevel(float x, float y, float z,
                                float* waterLevel, bool unknown,
                                void* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");

// FxManager_c methods/globals (reversed, Fx/FxManager.cpp;
// FxManager.h cannot be included here, see header conflicts).
RwMatrixTag* FxMan_FxRwMatrixCreate(void* man)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
void FxMan_FxRwMatrixDestroy(void* man, RwMatrixTag* matrix)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
void FxMan_ReturnParticle(void* man, FxEmitterPrt_c* particle)
    asm("_ZN11FxManager_c14ReturnParticleEP14FxEmitterPrt_c");
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380
extern uint8 g_fx[] asm("g_fx");       // 0xA062A8, Fx/Fx.cpp
extern int32 g_blendFunctions[] asm("g_blendFunctions");
extern float ext_SinTable[] asm("_ZN6CMaths11ms_SinTableE");
extern uint8 ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern float ext_TimeStep asm("_ZN6CTimer12ms_fTimeStepE");
// FxEmitter_c vtable (class not reversed yet); CreateInstance
// installs it exactly as the original does.
extern void* ext_FxEmitterVTable[] asm("_ZTV11FxEmitter_c");
// FxPrim_c is abstract (pure virtuals, FxPrim.h): clang emits
// only the C2 ctor for it, never C1 (TERAMATI: FxPrim.cpp
// object has _ZN8FxPrim_cC2Ev and no C1; the original binary
// likewise has C2 only at 0x43EBD4, and CreateInstance at
// 0x43715C calls C2 through the PLT). A placement-new here
// referenced the nonexistent C1, which in libdtrev bound to a
// zeroed .comm stub from gen_stubs.py -- calling it jumped
// into BSS (r13 fx_diag_create_instance_rev* sig11, TERAMATI
// root cause). Call C2 directly, exactly as the original.
void FxPrim_c_C2(void* self) asm("_ZN8FxPrim_cC2Ev");
uint8* FxMemoryPool_GetMem(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");

namespace {

template <typename T>
T& Field(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

RwV3d Cross(const RwV3d& a, const RwV3d& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

float Clamp01(float v) {
    return std::fmax(std::fmin(v, 1.0f), 0.0f);
}

// Camera frame matrix: frame = *(camera + 8), matrix at
// frame + 0x20 (TERAMATI in Render/RenderHeatHaze).
RwMatrixTag* CameraMatrix(RwCamera* camera) {
    void* frame = Field<void*>(camera, 0x8);
    return &Field<RwMatrixTag>(frame, 0x20);
}

RwV3d ParticleWorldPos(FxEmitterPrt_c* particle) {
    if (!particle->m_localToSystem) {
        return particle->m_pos;
    }
    RwMatrixTag* matrix = FxMan_FxRwMatrixCreate(g_fxMan);
    particle->m_fxSysPtr->GetCompositeMatrix(matrix);
    RwV3d pos;
    RwV3dTransformPoints(&pos, &particle->m_pos, 1, matrix);
    FxMan_FxRwMatrixDestroy(g_fxMan, matrix);
    return pos;
}

void ProcessRenderInfo(FxEmitterBP_c* bp, FxEmitterPrt_c* particle,
                       RenderInfo_t* info) {
    FxSystem_c* system = particle->m_fxSysPtr;
    bp->m_fxInfoMan.ProcessRenderInfo(
        system->m_currTime,
        particle->m_currLife / particle->m_life, 0.0f,
        system->m_bpPtr->m_length, 0, info);
}

// Identity rotation/pos in a pooled matrix; flags preserved
// and ORed with 0x20003 (TERAMATI).
RwMatrixTag* BorrowIdentityMatrix() {
    RwMatrixTag* matrix = FxMan_FxRwMatrixCreate(g_fxMan);
    uint32 flags = matrix->flags;
    *matrix = {};
    matrix->right.x = 1.0f;
    matrix->up.y = 1.0f;
    matrix->at.z = 1.0f;
    matrix->flags = flags | 0x20003;
    return matrix;
}

// Basis for one particle: `right`/`tmp` span the quad, the
// rotation axis is matrix->at. Trail/dir particles build the
// matrix from cross products; flat/camera particles copy it.
struct Basis {
    RwV3d right;
    RwV3d tmp;
};

Basis MakeBasis(RwMatrixTag* matrix, const RwV3d& axis) {
    (void)axis;
    return {matrix->right, matrix->up};
}

void SetDirBasis(RwMatrixTag* matrix, RwV3d dir,
                 const RwV3d& posWorld, const RwV3d& camPos) {
    RwV3d camDir = {posWorld.x - camPos.x, posWorld.y - camPos.y,
                    posWorld.z - camPos.z};
    RwV3dNormalize(&camDir, &camDir);
    matrix->right = Cross(camDir, dir);
    matrix->up = dir;
    matrix->at = Cross(matrix->right, matrix->up);
}

// zRot/currRot handling + Rodrigues rotation of matrix->right
// around matrix->at via the CMaths sin table (TERAMATI).
Basis RotateBasis(RwMatrixTag* matrix, FxEmitterPrt_c* particle) {
    float rot;
    if (particle->m_zRot != 0xFF) {
        rot = particle->m_zRot * 2.0f;
        particle->m_currRot = rot;
        if (rot >= 360.0f) {
            while (rot >= 360.0f) {
                rot -= 360.0f;
            }
            particle->m_currRot = rot;
            if (rot <= 0.0f) {
                return MakeBasis(matrix, matrix->at);
            }
        } else if (rot <= 0.0f) {
            return MakeBasis(matrix, matrix->at);
        }
    } else {
        rot = particle->m_currRot;
        if (rot < 0.0f) {
            while (rot < 0.0f) {
                rot += 360.0f;
            }
            particle->m_currRot = rot;
        }
        if (rot >= 360.0f) {
            while (rot >= 360.0f) {
                rot -= 360.0f;
            }
            particle->m_currRot = rot;
        }
        if (rot <= 0.0f) {
            return MakeBasis(matrix, matrix->at);
        }
    }
    float scaled = rot * 0.017453279346227646f * 256.0f /
                   6.2831854820251465f;
    float sinRot = ext_SinTable[static_cast<uint32>(scaled) & 0xFF];
    float cosRot =
        ext_SinTable[static_cast<uint32>(scaled + 64.0f) & 0xFF];
    RwV3d axis = matrix->at;
    RwV3d right = matrix->right;
    RwV3d rotated = {
        right.x * cosRot +
            (axis.y * right.z - axis.z * right.y) * sinRot +
            axis.x * (axis.x * right.x + axis.y * right.y +
                      axis.z * right.z) *
                (1.0f - cosRot),
        right.y * cosRot +
            (axis.z * right.x - axis.x * right.z) * sinRot +
            axis.y * (axis.x * right.x + axis.y * right.y +
                      axis.z * right.z) *
                (1.0f - cosRot),
        right.z * cosRot +
            (axis.x * right.y - axis.y * right.x) * sinRot +
            axis.z * (axis.x * right.x + axis.y * right.y +
                      axis.z * right.z) *
                (1.0f - cosRot)};
    return {rotated, Cross(axis, rotated)};
}

void ApplySizeBias(RenderInfo_t* info, FxEmitterPrt_c* particle) {
    info->size.x += info->sizeBias.x *
                    (particle->m_randR / 255.0f - 0.5f);
    info->size.y += info->sizeBias.y *
                    (particle->m_randG / 255.0f - 0.5f);
    if (particle->m_multSize != 0xFF) {
        float scale = particle->m_multSize / 255.0f;
        info->size.x *= scale;
        info->size.y *= scale;
    }
}

// Animated-texture raster selection with flush on change.
RwRaster* SelectRaster(FxEmitterBP_c* bp, RenderInfo_t* info,
                       RwRaster* current) {
    RwTexture* texture = bp->m_texturePtr;
    if (info->hasAnimTextures) {
        switch (info->currTexId) {
        case 1: texture = bp->m_texturePtr; break;
        case 2: texture = bp->m_texturePtr2; break;
        case 3: texture = bp->m_texturePtr3; break;
        case 4: texture = bp->m_texturePtr4; break;
        default: return current;
        }
        if (!texture) {
            texture = bp->m_texturePtr;
        }
    }
    RwRaster* raster =
        texture ? Field<RwRaster*>(texture, 0) : nullptr;
    if (raster != current) {
        RenderEnd();
        RenderBegin(raster, nullptr, 1);
        return raster;
    }
    return current;
}

void AddQuad(const RwV3d& pos, const Basis& basis,
             const RenderInfo_t& info, float rectX, float rectY,
             int32 r, int32 g, int32 b, int32 a) {
    float a1 = info.size.y * rectX;
    float a2 = info.size.y * rectY;
    float b1 = info.size.x * info.spriteRect.z;
    float b2 = info.size.x * info.spriteRect.w;
    auto corner = [&](float ta, float rb) {
        return RwV3d{pos.x + basis.tmp.x * ta + basis.right.x * rb,
                     pos.y + basis.tmp.y * ta + basis.right.y * rb,
                     pos.z + basis.tmp.z * ta + basis.right.z * rb};
    };
    RwV3d v1 = corner(a1, b1);
    RwV3d v2 = corner(a2, b1);
    RwV3d v3 = corner(a2, b2);
    RwV3d v4 = corner(a1, b2);
    RenderAddTri(v1.x, v1.y, v1.z, v2.x, v2.y, v2.z, v3.x, v3.y,
                 v3.z, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, r, g,
                 b, a, r, g, b, a, r, g, b, a);
    RenderAddTri(v3.x, v3.y, v3.z, v4.x, v4.y, v4.z, v1.x, v1.y,
                 v1.z, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, r, g,
                 b, a, r, g, b, a, r, g, b, a);
}

} // namespace

FxEmitterBP_c::FxEmitterBP_c() {
    m_type = 0;
}

FxEmitterBP_c::~FxEmitterBP_c() {}

void* FxEmitterBP_c::operator new(unsigned long size) {
    // g_fxMan.m_fxMemPool.GetMem((int32)size, 4) (TERAMATI).
    return FxMemoryPool_GetMem(g_fxMan + 0x100,
                               static_cast<int32>(size), 4);
}

FxPrim_c* FxEmitterBP_c::CreateInstance() {
    void* mem = ::operator new(0x20);
    FxPrim_c_C2(mem); // C2, not placement-new C1 (see above)
    FxPrim_c* prim = static_cast<FxPrim_c*>(mem);
    *reinterpret_cast<void**>(prim) = ext_FxEmitterVTable + 2;
    return prim;
}

int32 FxEmitterBP_c::Update(float deltaTime) {
    int32 count = m_particleList.GetNumItems();
    if (!count) {
        return count;
    }
    for (ListItem_c* item = m_particleList.m_head; item;) {
        FxEmitterPrt_c* particle =
            static_cast<FxEmitterPrt_c*>(item);
        ListItem_c* next = item->m_next;
        FxSystem_c* system = particle->m_fxSysPtr;
        if (system->m_killStatus == 3) {
            system->m_killStatus = 2;
        }
        if (system->m_playStatus != 2 &&
            UpdateParticle(deltaTime, particle)) {
            m_particleList.RemoveItem(particle);
            FxMan_ReturnParticle(g_fxMan, particle);
        }
        item = next;
    }
    return count;
}

uint8 FxEmitterBP_c::UpdateParticle(float deltaTime,
                                    FxEmitterPrt_c* particle) {
    FxSystem_c* system = particle->m_fxSysPtr;
    float scaledDelta =
        deltaTime * (system->m_timeMult_ui16 / 1000.0f);
    particle->m_currLife += scaledDelta;
    if (particle->m_currLife >= particle->m_life) {
        return 1;
    }
    particle->m_pos.x += particle->m_vel.x * scaledDelta;
    particle->m_pos.y += particle->m_vel.y * scaledDelta;
    particle->m_pos.z += particle->m_vel.z * scaledDelta;

    MovementInfo_t info;
    info.pos = particle->m_pos;
    info.vel = particle->m_vel;
    m_fxInfoMan.ProcessMovementInfo(
        system->m_currTime,
        particle->m_currLife / particle->m_life, scaledDelta,
        system->m_bpPtr->m_length, 0, &info);
    particle->m_pos = info.pos;
    particle->m_vel = info.vel;

    if (info.hasFloatInfo || info.hasUnderwaterInfo) {
        float waterLevel;
        uint8 hit = CWaterLevel_GetWaterLevel(
            particle->m_pos.x, particle->m_pos.y,
            particle->m_pos.z, &waterLevel, true, nullptr);
        if (info.hasFloatInfo && hit &&
            particle->m_pos.z < waterLevel) {
            particle->m_pos.z = waterLevel;
        }
        if (info.hasUnderwaterInfo &&
            (!hit || particle->m_pos.z > waterLevel)) {
            return 1;
        }
    }

    bool posRot = info.rot[0] > 0.0f || info.rot[1] > 0.0f;
    bool negRot = info.rot[2] > 0.0f || info.rot[3] > 0.0f;
    if (posRot && negRot) {
        if (static_cast<int8>(particle->m_randR) < 0) {
            float t = (particle->m_randR - 128.0f) * 0.0078125f;
            float interp =
                info.rot[2] + t * (info.rot[3] - info.rot[2]);
            particle->m_currRot += scaledDelta * interp *
                                   particle->m_multRot / -255.0f;
        } else {
            float t = particle->m_randR * 0.0078125f;
            float interp =
                info.rot[0] + t * (info.rot[1] - info.rot[0]);
            particle->m_currRot += scaledDelta * interp *
                                   particle->m_multRot / 255.0f;
        }
    } else if (posRot) {
        float t = particle->m_randR / 255.0f;
        float interp = info.rot[0] + t * (info.rot[1] - info.rot[0]);
        particle->m_currRot +=
            scaledDelta * interp * particle->m_multRot / 255.0f;
    } else if (negRot) {
        float t = particle->m_randR / 255.0f;
        float interp = info.rot[2] + t * (info.rot[3] - info.rot[2]);
        particle->m_currRot -=
            scaledDelta * interp * particle->m_multRot / 255.0f;
    }
    return 0;
}

uint8 FxEmitterBP_c::IsFxInfoPresent(int32 type) {
    for (int32 i = 0; i < m_fxInfoMan.m_numFxInfos; ++i) {
        if (m_fxInfoMan.m_fxInfoPtrs[i]->m_type == type) {
            return 1;
        }
    }
    return 0;
}

uint8 FxEmitterBP_c::FreePrtFromPrim(FxSystem_c* system) {
    for (ListItem_c* item = m_particleList.m_head; item;
         item = item->m_next) {
        FxEmitterPrt_c* particle =
            static_cast<FxEmitterPrt_c*>(item);
        if (particle->m_fxSysPtr == system) {
            m_particleList.RemoveItem(particle);
            FxMan_ReturnParticle(g_fxMan, particle);
            return 1;
        }
    }
    return 0;
}

void FxEmitterBP_c::Render(RwCamera* camera, uint32 unknown,
                           float alpha, uint8 heatHaze) {
    bool hasHeatHazeInfo = IsFxInfoPresent(0x4008);
    if (heatHaze) {
        if (m_hasHeatHazeFxInfo) {
            RenderHeatHaze(camera, unknown, alpha);
        }
        return;
    }
    if (hasHeatHazeInfo) {
        if (m_particleList.GetNumItems() >= 1) {
            // g_fxMan.m_foundHeatHazeInfo
            g_fxMan[0x110] = 1;
        }
        return;
    }
    if (!m_particleList.GetNumItems()) {
        return;
    }
    RwRaster* raster = Field<RwRaster*>(m_texturePtr, 0);
    if (!m_particleList.GetNumItems()) {
        return;
    }
    RwRenderStateSet(12, reinterpret_cast<void*>(
                             static_cast<uintptr_t>(m_alphaOn)));
    if (m_alphaOn) {
        RwRenderStateSet(10, reinterpret_cast<void*>(static_cast<
                                 uintptr_t>(
                                 g_blendFunctions[m_srcBlendId])));
        RwRenderStateSet(11, reinterpret_cast<void*>(static_cast<
                                 uintptr_t>(
                                 g_blendFunctions[m_dstBlendId])));
    } else {
        RwRenderStateSet(10, reinterpret_cast<void*>(static_cast<
                                 uintptr_t>(g_blendFunctions[1])));
        RwRenderStateSet(11, reinterpret_cast<void*>(static_cast<
                                 uintptr_t>(g_blendFunctions[0])));
    }
    RenderBegin(raster, nullptr, 1);

    RwMatrixTag* camMatrix = CameraMatrix(camera);
    float rectX = 0.0f; // stale spriteRect.x/y (see header)
    float rectY = 0.0f;
    for (ListItem_c* item = m_particleList.m_head; item;
         item = item->m_next) {
        FxEmitterPrt_c* particle =
            static_cast<FxEmitterPrt_c*>(item);
        RwV3d posWorld = ParticleWorldPos(particle);
        RenderInfo_t info;
        ProcessRenderInfo(this, particle, &info);

        if (info.smokeType >= 0) {
            float bright = info.smokeBright;
            float jitter =
                (bright - 2.0f * bright *
                              (std::rand() * 4.656612873077393e-10f)) /
                255.0f;
            FxPrtMult_c mult;
            mult.m_red = Clamp01(info.smokeRed / 255.0f + jitter);
            mult.m_green =
                Clamp01(info.smokeGreen / 255.0f + jitter);
            mult.m_blue = Clamp01(info.smokeBlue / 255.0f + jitter);
            mult.m_alpha = info.smokeAlpha / 255.0f;
            mult.m_size = info.smokeSize;
            mult.m_rot = 1.0f;
            mult.m_life = info.smokeTime;
            RwV3d pos = particle->m_pos;
            RwV3d vel = {0.0f, 0.0f, 0.0f};
            // g_fx.m_fxSysSmokeHuge
            FxSystem_c* smoke = Field<FxSystem_c*>(g_fx, 0x40);
            smoke->AddParticle(&pos, &vel, 0.0f, &mult, -1.0f,
                               1.2f, 0.6f, 0);
        }

        RwMatrixTag* matrix = BorrowIdentityMatrix();
        RwV3d trailDir = {0.0f, 0.0f, 0.0f};
        if (info.trailId == 2) {
            float t = ext_TimeStep / 50.0f;
            RwV3d prev = {particle->m_pos.x - particle->m_vel.x * t,
                          particle->m_pos.y - particle->m_vel.y * t,
                          particle->m_pos.z - particle->m_vel.z * t};
            RwV3d camVec = Field<RwV3d>(ext_TheCamera, 0x9F0);
            trailDir = {(particle->m_pos.x - camMatrix->pos.x) -
                            (prev.x - camVec.x),
                        (particle->m_pos.y - camMatrix->pos.y) -
                            (prev.y - camVec.y),
                        (particle->m_pos.z - camMatrix->pos.z) -
                            (prev.z - camVec.z)};
            trailDir.x *= info.trailTime;
            trailDir.y *= info.trailTime;
            trailDir.z *= info.trailTime;
            RwV3d dir = trailDir;
            if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
                dir.z = 1.0f;
                SetDirBasis(matrix, dir, particle->m_pos,
                            camMatrix->pos);
            } else {
                RwV3dNormalize(&dir, &dir);
                SetDirBasis(matrix, dir, particle->m_pos,
                            camMatrix->pos);
            }
        } else if (info.trailId >= 1) {
            trailDir = {particle->m_vel.x * info.trailTime,
                        particle->m_vel.y * info.trailTime,
                        particle->m_vel.z * info.trailTime};
            RwV3d dir = trailDir;
            if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
                dir.z = 1.0f;
                SetDirBasis(matrix, dir, particle->m_pos,
                            camMatrix->pos);
            } else {
                RwV3dNormalize(&dir, &dir);
                SetDirBasis(matrix, dir, particle->m_pos,
                            camMatrix->pos);
            }
        } else if (info.hasDir) {
            RwV3d dir;
            if (info.useVel) {
                dir = particle->m_vel;
                if (dir.x == 0.0f && dir.y == 0.0f &&
                    dir.z == 0.0f) {
                    dir.z = 1.0f;
                }
            } else {
                dir = info.dirVec;
            }
            RwV3dNormalize(&dir, &dir);
            SetDirBasis(matrix, dir, posWorld, camMatrix->pos);
        } else if (info.isFlat) {
            *matrix = info.flatMat;
        } else {
            *matrix = *camMatrix;
        }
        Basis basis = RotateBasis(matrix, particle);
        RwV3d matrixPos = matrix->pos;
        FxMan_FxRwMatrixDestroy(g_fxMan, matrix);
        // LOD distance reads the pooled matrix pos after it was
        // returned (quirk); matrixPos is that same value.
        float dx = posWorld.x - matrixPos.x;
        float dy = posWorld.y - matrixPos.y;
        float dz = posWorld.z - matrixPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;

        float sizeX = info.size.x + info.sizeBias.x *
                                        (particle->m_randR /
                                             255.0f -
                                         0.5f);
        float sizeY = info.size.y + info.sizeBias.y *
                                        (particle->m_randG /
                                             255.0f -
                                         0.5f);
        float lod = std::fmin(
            (4.0f - sizeX * sizeY / distSq) * 0.5f, 1.0f);
        info.size.x = sizeX;
        info.size.y = sizeY;
        if (particle->m_multSize != 0xFF) {
            float scale = particle->m_multSize / 255.0f;
            info.size.x *= scale;
            info.size.y *= scale;
        }
        float alphaValue = lod * info.colour.a;
        if (alphaValue < 0.0f) {
            continue;
        }
        float red = info.colour.r;
        float green = info.colour.g;
        float blue = info.colour.b;
        if (info.colId == 2) {
            float add = info.colour2.a *
                        (1.0f - particle->m_randR * 0.0078125f);
            red = std::fmin(std::fmax(red + add, 0.0f), 255.0f);
            green =
                std::fmin(std::fmax(green + add, 0.0f), 255.0f);
            blue = std::fmin(std::fmax(blue + add, 0.0f), 255.0f);
        } else if (info.colId == 1) {
            red += (info.colour2.r - red) *
                   (particle->m_randR / 255.0f);
            green += (info.colour2.g - green) *
                     (particle->m_randG / 255.0f);
            blue += (info.colour2.b - blue) *
                    (particle->m_randB / 255.0f);
        }
        if (particle->m_multR != 0xFF) {
            red *= particle->m_multR / 255.0f;
        }
        if (particle->m_multG != 0xFF) {
            green *= particle->m_multG / 255.0f;
        }
        if (particle->m_multB != 0xFF) {
            blue *= particle->m_multB / 255.0f;
        }
        if (particle->m_multA != 0xFF) {
            alphaValue *= particle->m_multA / 255.0f;
        }
        if (!info.isSelfLit) {
            alpha = particle->m_brightness < 101
                        ? particle->m_brightness * 0.01f
                        : alpha;
            red *= alpha;
            green *= alpha;
            blue *= alpha;
        }
        raster = SelectRaster(this, &info, raster);
        if (info.trailId > 0) {
            rectX = RwV3dLength(&trailDir);
            rectY = 0.0f;
        }
        AddQuad(posWorld, basis, info, rectX, rectY,
                static_cast<int32>(red), static_cast<int32>(green),
                static_cast<int32>(blue),
                static_cast<int32>(alphaValue));
    }
    RenderEnd();
}

void FxEmitterBP_c::RenderHeatHaze(RwCamera* camera,
                                   uint32 unknown, float alpha) {
    (void)unknown;
    (void)alpha;
    if (!m_particleList.GetNumItems()) {
        return;
    }
    RwRaster* raster = Field<RwRaster*>(m_texturePtr, 0);
    if (!m_particleList.GetNumItems()) {
        return;
    }
    RwRenderStateSet(12, reinterpret_cast<void*>(static_cast<uintptr_t>(1)));
    RwRenderStateSet(10, reinterpret_cast<void*>(static_cast<uintptr_t>(5)));
    RwRenderStateSet(11, reinterpret_cast<void*>(static_cast<uintptr_t>(2)));
    RenderBegin(raster, nullptr, 1);

    RwMatrixTag* camMatrix = CameraMatrix(camera);
    for (ListItem_c* item = m_particleList.m_head; item;
         item = item->m_next) {
        FxEmitterPrt_c* particle =
            static_cast<FxEmitterPrt_c*>(item);
        RwV3d posWorld = ParticleWorldPos(particle);
        RenderInfo_t info;
        ProcessRenderInfo(this, particle, &info);

        RwMatrixTag* matrix = BorrowIdentityMatrix();
        if (info.hasDir) {
            RwV3d dir;
            if (info.useVel) {
                dir = particle->m_vel;
            } else {
                dir = info.dirVec;
            }
            RwV3dNormalize(&dir, &dir);
            SetDirBasis(matrix, dir, posWorld, camMatrix->pos);
        } else if (info.isFlat) {
            *matrix = info.flatMat;
        } else {
            *matrix = *camMatrix;
        }
        Basis basis = RotateBasis(matrix, particle);
        FxMan_FxRwMatrixDestroy(g_fxMan, matrix);

        ApplySizeBias(&info, particle);
        raster = SelectRaster(this, &info, raster);
        AddQuad(posWorld, basis, info, info.spriteRect.x,
                info.spriteRect.y, 0, 0, 0, info.colour.a);
    }
    RenderEnd();
}

uint8 FxEmitterBP_c::Load(unsigned long long file, int32 version,
                          FxName32_t* names) {
    FxPrimBP_c::Load(file, version, names);
    char line[256];
    char name[128];
    float value;
    ReadLine(file, line, 256);
    std::sscanf(line, "%s %f", name, &value);
    m_lodStart_ui16 =
        static_cast<uint16>(static_cast<int32>(value * 64.0f));
    ReadLine(file, line, 256);
    std::sscanf(line, "%s %f", name, &value);
    m_lodEnd_ui16 =
        static_cast<uint16>(static_cast<int32>(value * 64.0f));
    return 1;
}

uint8 FxEmitterBP_c::LoadTextures(FxName32_t* names,
                                  int32 version) {
    char mask[64];
    auto loadOne = [&](FxName32_t* name, RwTexture** slot) {
        std::sprintf(mask, "%sm", name->m_name);
        *slot = RwTextureRead(name->m_name, mask);
        if (!*slot) {
            *slot = RwTextureRead(name->m_name, nullptr);
        }
    };
    loadOne(&names[0], &m_texturePtr);
    if (version >= 102) {
        RwTexture** slots[3] = {&m_texturePtr2, &m_texturePtr3,
                                &m_texturePtr4};
        for (int32 i = 0; i < 3; ++i) {
            if (std::strcmp(names[i + 1].m_name, "NULL") != 0) {
                loadOne(&names[i + 1], slots[i]);
            }
        }
    }
    return 1;
}
