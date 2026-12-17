#include "Effect2dFree.h"

#include <cstring>

#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc/Free (reversed)
#include "RwBinary.h" // RwStreamReadInt32/Real, RwTextureRead/Destroy
#include "TxdStore.h" // CTxdStore (reversed)

// Bodies for Effect2dFree.h; see there for addresses/quirks.
// Externals not declared in a header that can be included
// next to the ones above (RwClump.h pulls a competing
// RwTexture/RpAtomic layout via Peds/ClothesBuilder.h):
// signatures match the canonical headers, dedupe at
// integration. Ledger status: RpAtomicDestroy/SetFrame
// reversed, RwFrameDestroy wrapper-known, RwStreamRead
// wrapper-known, RwStreamSkip unmapped.
struct RwFrame;
RwBool RpAtomicDestroy(RpAtomic* atomic);              // 0x2BA534
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic,
                           RwFrame* frame);            // 0x2BA5C8
RwBool RwFrameDestroy(RwFrame* frame);                 // 0x26FD08
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length);                    // 0x28091C
RwStream* RwStreamSkip(RwStream* stream, uint32 length); // 0x280C40

namespace {
// Plugin slot inside the geometry (offset sign-extended,
// TERAMATI ldrsw in every callback).
void*& PluginSlot(void* geometry) {
    return *reinterpret_cast<void**>(
        static_cast<char*>(geometry) + g2dEffectPluginOffset);
}

template <typename T>
T* Attr(C2dEffect* effect) {
    return reinterpret_cast<T*>(effect->attr);
}
} // namespace

// 0x2385E8 / 0x2385EC. Compiler-generated array dtors for
// this TU's static arrays; both are a bare ret (element
// dtors are empty). Which arrays they belong to is
// BELUM TERBUKTI; the observable behaviour is empty.
// `used` keeps the local symbols, as in the original.
__attribute__((used)) static void CxxGlobalArrayDtor()
    asm("__cxx_global_array_dtor.Effect2dFree");
static void CxxGlobalArrayDtor() {}
__attribute__((used)) static void CxxGlobalArrayDtor3()
    asm("__cxx_global_array_dtor.3.Effect2dFree");
static void CxxGlobalArrayDtor3() {}

// SwapEndianness instantiations: bare ret each (TERAMATI).
template <>
void SwapEndianness<LightAttrFileStructure>(
    LightAttrFileStructure*) {} // 0x6C0C54
template <>
void SwapEndianness<OldLightAttrFileStructure>(
    OldLightAttrFileStructure*) {} // 0x6C0C58
template <>
void SwapEndianness<ParticleAttrFileStructure>(
    ParticleAttrFileStructure*) {} // 0x6C0C5C
template <>
void SwapEndianness<RoadsignAttrFileStructure>(
    RoadsignAttrFileStructure*) {} // 0x6C0C60
template <>
void SwapEndianness<PedQueueAttrFileStructure>(
    PedQueueAttrFileStructure*) {} // 0x6C0C64

// 0x6C0CE4.
void* RpGeometry2dEffectConstructor(void* geometry, int32,
                                    int32) {
    PluginSlot(geometry) = nullptr;
    return geometry;
}

// 0x6C0E04. Quirk: source not copied, slot just nulled.
void* RpGeometry2dEffectCopy(void* geometry, const void*,
                             int32, int32) {
    PluginSlot(geometry) = nullptr;
    return geometry;
}

// 0x6C0CF8. Count and block pointer re-read every iteration
// (quirk); slot not nulled after the free (quirk).
void* RpGeometry2dEffectDestructor(void* geometry, int32,
                                   int32) {
    void* block = nullptr;
    for (uint64 i = 0;; ++i) {
        block = PluginSlot(geometry);
        const uint32 count =
            block ? *static_cast<uint32*>(block) : 0;
        if (i >= count)
            break;
        C2dEffect* effect = reinterpret_cast<C2dEffect*>(
            static_cast<char*>(block) + 4 +
            i * sizeof(C2dEffect));
        if (effect->m_type == 7) { // roadsign
            CRoadsignAttr* attr = Attr<CRoadsignAttr>(effect);
            if (attr->textTabPtr) {
                CMemoryMgr::Free(attr->textTabPtr);
                attr->textTabPtr = nullptr;
            }
            if (attr->m_rsAtomic) {
                // Frame pointer at atomic+0x08 (object.parent,
                // INFERENSI name, TERAMATI offset).
                RwFrame* frame = *reinterpret_cast<RwFrame**>(
                    reinterpret_cast<char*>(attr->m_rsAtomic) +
                    0x08);
                if (frame) {
                    RpAtomicSetFrame(attr->m_rsAtomic, nullptr);
                    RwFrameDestroy(frame);
                }
                RpAtomicDestroy(attr->m_rsAtomic);
                attr->m_rsAtomic = nullptr;
            }
        } else if (effect->m_type == 0) { // light
            CLightAttr* attr = Attr<CLightAttr>(effect);
            if (attr->m_pCoronaTex) {
                RwTextureDestroy(attr->m_pCoronaTex);
                attr->m_pCoronaTex = nullptr;
            }
            if (attr->m_pShadowTex) {
                RwTextureDestroy(attr->m_pShadowTex);
                attr->m_pShadowTex = nullptr;
            }
        }
    }
    if (block)
        CMemoryMgr::Free(block);
    return geometry;
}

// 0x6C0E18. Per-type payload handling (TERAMATI switch on
// m_type, jump table 0x762F38): 0 light (0x4C old / 0x50
// new), 1 particle (0x18), 3 pedqueue (0x38), 6 entryexit
// (0x28/0x2C), 7 roadsign (0x58), 8 trigger (0x04),
// 9 coverpoint (0x0C), 10 escalator (0x28). Types 2/4/5
// and >10 read no payload at all (quirk: the stream is
// left misaligned). A size mismatch skips effectFileSize
// bytes and drops the effect (num--, slot reused).
// Read results are never checked (quirk).
RwStream* RpGeometry2dEffectStreamRead(RwStream* stream, int32,
                                       void* geometry, int32,
                                       int32) {
    // Function-local static, initial -1 (0x88DFD8, TERAMATI);
    // resolved once, before num is read, even if num == 0.
    static int32 particleTxdSlot = -1;
    if (particleTxdSlot == -1)
        particleTxdSlot = CTxdStore::FindTxdSlot("particle");

    uint32 num = 0;
    RwStreamReadInt32(stream, reinterpret_cast<int32*>(&num), 4);
    if (num != 0) {
        void* pBuffer = CMemoryMgr::Malloc(
            4 + static_cast<uint64>(num) * sizeof(C2dEffect));
        C2dEffect* pEffects = reinterpret_cast<C2dEffect*>(
            static_cast<char*>(pBuffer) + 4);
        if (num != 0) {
            for (int32 i = 0; static_cast<uint32>(i) < num;
                 ++i) {
                C2dEffect* effect = &pEffects[i];
                RwStreamReadReal(stream, &effect->m_posn.x, 3);
                uint32 type = 0;
                RwStreamReadInt32(
                    stream, reinterpret_cast<int32*>(&type), 4);
                effect->m_type = static_cast<uint8>(type);
                uint32 effectFileSize = 0;
                RwStreamReadInt32(
                    stream,
                    reinterpret_cast<int32*>(&effectFileSize), 4);

                bool bFail = false;
                switch (effect->m_type) {
                case 0: { // light
                    if (effectFileSize != sizeof(
                            OldLightAttrFileStructure) &&
                        effectFileSize !=
                            sizeof(LightAttrFileStructure)) {
                        bFail = true;
                        break;
                    }
                    LightAttrFileStructure light;
                    RwStreamRead(stream, &light, effectFileSize);
                    CLightAttr* attr = Attr<CLightAttr>(effect);
                    attr->m_colour = light.m_colour;
                    attr->m_lodDistance = light.m_lodDistance;
                    attr->m_size = light.m_size;
                    attr->m_coronaSize = light.m_coronaSize;
                    attr->m_shadowSize = light.m_shadowSize;
                    attr->m_flashiness = light.m_flashiness;
                    attr->m_reflectionType =
                        light.m_reflectionType;
                    attr->m_lensFlareType = light.m_lensFlareType;
                    attr->m_shadowAlpha = light.m_shadowAlpha;
                    attr->m_flags = static_cast<uint16>(
                        light.m_flags |
                        (light.m_extraFlags << 8));
                    attr->m_shadowDepth = light.m_shadowDepth;
                    if (effectFileSize ==
                        sizeof(OldLightAttrFileStructure)) {
                        attr->m_lightDirX = 0;
                        attr->m_lightDirY = 0;
                    } else {
                        attr->m_lightDirX = light.m_lightDirX;
                        attr->m_lightDirY = light.m_lightDirY;
                    }
                    // Quirk: file m_lightDirZ is loaded then
                    // overwritten; always 100 (TERAMATI).
                    attr->m_lightDirZ = 100;
                    CTxdStore::PushCurrentTxd();
                    CTxdStore::SetCurrentTxd(particleTxdSlot,
                                             nullptr);
                    attr->m_pCoronaTex =
                        RwTextureRead(light.m_coronaTex, nullptr);
                    attr->m_pShadowTex =
                        RwTextureRead(light.m_shadowTex, nullptr);
                    CTxdStore::PopCurrentTxd();
                    break;
                }
                case 1: { // particle
                    if (effectFileSize !=
                        sizeof(ParticleAttrFileStructure)) {
                        bFail = true;
                        break;
                    }
                    ParticleAttrFileStructure particle;
                    RwStreamRead(stream, &particle,
                                 effectFileSize);
                    // Unbounded strcpy (quirk).
                    std::strcpy(Attr<CParticleAttr>(effect)->m_name,
                                particle.m_name);
                    break;
                }
                case 3: { // pedqueue
                    if (effectFileSize !=
                        sizeof(PedQueueAttrFileStructure)) {
                        bFail = true;
                        break;
                    }
                    PedQueueAttrFileStructure pedqueue;
                    RwStreamRead(stream, &pedqueue,
                                 effectFileSize);
                    CPedQueueAttr* attr =
                        Attr<CPedQueueAttr>(effect);
                    attr->m_queueDir = {pedqueue.dx, pedqueue.dy,
                                        pedqueue.dz};
                    attr->m_useDir = {pedqueue.dx2, pedqueue.dy2,
                                      pedqueue.dz2};
                    attr->m_forwardDir = {pedqueue.dx3,
                                          pedqueue.dy3,
                                          pedqueue.dz3};
                    attr->m_type =
                        static_cast<uint8>(pedqueue.type);
                    attr->m_interest =
                        static_cast<uint8>(pedqueue.interest);
                    attr->m_lookAt =
                        static_cast<uint8>(pedqueue.lookAt);
                    attr->m_flags =
                        static_cast<uint8>(pedqueue.flags);
                    std::strncpy(attr->m_scriptName,
                                 pedqueue.cScriptName, 8);
                    break;
                }
                case 6: { // entryexit: 0x28 or 0x2C
                    if ((effectFileSize | 4) !=
                        sizeof(CEntryExitAttr)) {
                        bFail = true;
                        break;
                    }
                    CEntryExitAttr entryexit;
                    entryexit.openTime = 0;
                    entryexit.shutTime = 0x18;
                    RwStreamRead(stream, &entryexit,
                                 effectFileSize);
                    CEntryExitAttr* attr =
                        Attr<CEntryExitAttr>(effect);
                    attr->prot = entryexit.prot;
                    attr->wx = entryexit.wx;
                    attr->wy = entryexit.wy;
                    attr->spawnx = entryexit.spawnx;
                    attr->spawny = entryexit.spawny;
                    attr->spawnz = entryexit.spawnz;
                    attr->spawnrot = entryexit.spawnrot;
                    attr->areacode = entryexit.areacode;
                    attr->flags = entryexit.flags;
                    attr->extracol = entryexit.extracol;
                    std::strncpy(attr->cTitle, entryexit.cTitle,
                                 8);
                    // With a 0x28 payload extraFlags keeps
                    // whatever was on the stack (quirk,
                    // BELUM TERBUKTI value).
                    attr->openTime = entryexit.openTime;
                    attr->shutTime = entryexit.shutTime;
                    attr->extraFlags = entryexit.extraFlags;
                    break;
                }
                case 7: { // roadsign
                    if (effectFileSize !=
                        sizeof(RoadsignAttrFileStructure)) {
                        bFail = true;
                        break;
                    }
                    RoadsignAttrFileStructure fsRoadsign;
                    RwStreamRead(stream, &fsRoadsign,
                                 effectFileSize);
                    CRoadsignAttr* attr =
                        Attr<CRoadsignAttr>(effect);
                    attr->width = fsRoadsign.width;
                    attr->height = fsRoadsign.height;
                    attr->rotX = fsRoadsign.rotX;
                    attr->rotY = fsRoadsign.rotY;
                    attr->rotZ = fsRoadsign.rotZ;
                    attr->flags = fsRoadsign.flags;
                    attr->m_rsAtomic = nullptr;
                    attr->textTabPtr = static_cast<char*>(
                        CMemoryMgr::Malloc(0x40));
                    std::memcpy(attr->textTabPtr,
                                fsRoadsign.textTabPtr, 0x40);
                    break;
                }
                case 8: { // trigger
                    if (effectFileSize !=
                        sizeof(CTriggerPointAttr)) {
                        bFail = true;
                        break;
                    }
                    CTriggerPointAttr trigger;
                    RwStreamRead(stream, &trigger, effectFileSize);
                    Attr<CTriggerPointAttr>(effect)->Index =
                        trigger.Index;
                    break;
                }
                case 9: { // coverpoint
                    if (effectFileSize !=
                        sizeof(CCoverPointAttr)) {
                        bFail = true;
                        break;
                    }
                    CCoverPointAttr coverpoint;
                    RwStreamRead(stream, &coverpoint,
                                 effectFileSize);
                    CCoverPointAttr* attr =
                        Attr<CCoverPointAttr>(effect);
                    attr->DirOfCoverX = coverpoint.DirOfCoverX;
                    attr->DirOfCoverY = coverpoint.DirOfCoverY;
                    attr->Usage = coverpoint.Usage;
                    break;
                }
                case 10: { // escalator: whole-struct copy,
                           // pad bytes included (TERAMATI)
                    if (effectFileSize !=
                        sizeof(CEscalatorAttr)) {
                        bFail = true;
                        break;
                    }
                    CEscalatorAttr escalator;
                    RwStreamRead(stream, &escalator,
                                 effectFileSize);
                    std::memcpy(Attr<CEscalatorAttr>(effect),
                                &escalator, sizeof(escalator));
                    break;
                }
                default: // 2, 4, 5, >10: no payload consumed
                    break;
                }
                if (bFail) {
                    RwStreamSkip(stream, effectFileSize);
                    --num;
                    --i;
                }
            }
        }
        *static_cast<uint32*>(pBuffer) = num;
        PluginSlot(geometry) = pBuffer;
    }
    return stream;
}

// 0x6C1348. Writes nothing, returns the stream (x0 kept).
RwStream* RpGeometry2dEffectStreamWrite(RwStream* stream, int32,
                                        const void*, int32,
                                        int32) {
    return stream;
}

// 0x6C134C.
int32 RpGeometry2dEffectStreamGetSize(const void*, int32, int32) {
    return -1;
}
