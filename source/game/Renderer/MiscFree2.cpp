// MiscFree2.cpp — see MiscFree2.h. Bodies from the arm64
// disassembly of the locked target. Status: reversed, NOT
// verified on device.
#include "MiscFree2.h"

#include <atomic>
#include <cstring>

// Externals (other TUs; mangling TERAMATI from PLT/GOT
// relocations). renderQueue/RenderQueue::Process/Flush come
// from RenderQueue.h, RQVertexState::curState/Apply from
// RQVertexState.h, trashCan/activeSources from OALSource.h,
// CPools::ms_pBuildingPool from Pools.h.
void OS_MutexObtain(void* mutex);  // 0x31B5A0
void OS_MutexRelease(void* mutex); // 0x31B5B4
extern void* trashMutex;           // 0x8BE390
int32 _rwerror(int32 code, ...);   // 0x27D308
RwError* RwErrorSet(RwError* error); // 0x27D274
// OpenAL (al* PLT symbols of the locked build).
void alGetSourcei(uint32 source, int32 param, int32* value);
void alSourceUnqueueBuffers(uint32 source, int32 count,
                            uint32* buffers);
void alSourceQueueBuffers(uint32 source, int32 count,
                          const uint32* buffers);

// RQBuffer.cpp TU globals (see header). bufferChanged starts
// true in .data (TERAMATI initial byte 1 at 0x852498).
char cachedDescription[0x8C]; // 0x89A258
bool bufferChanged = true;    // 0x852498

// 0x265420. Reads colorType (+0x08) unchecked.
RQTextureFormat GetES2TargetFormat(RQRenderTarget* target) {
    return target->GetColorType() == TCT_RGB_565 ? TF_RGB_565
                                                 : TF_RGBA_8888;
}

// 0x268B18.
void RQSetDescription(const RQVertexBufferDescription& desc) {
    if (RQVertexState::curState)
        RQVertexState::Apply(nullptr);
    const int32 cmp =
        std::memcmp(&desc, cachedDescription, 0x8C);
    const bool changed = bufferChanged; // read after memcmp
    if (cmp == 0 && !changed)
        return;
    std::memcpy(cachedDescription, &desc, 0x8C);

    // Inline RenderQueue enqueue (TERAMATI): command word,
    // bufferChanged word, then the 0x8C description bytes; no
    // queue-space reserve (quirk).
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = rqSetVertexDescription;
    *reinterpret_cast<int32*>(queue->mainWorkPointer) =
        rqSetVertexDescription;
    queue->mainWorkPointer += 4;
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        changed ? 1u : 0u;
    queue->mainWorkPointer += 4;
    std::memcpy(queue->mainWorkPointer, &desc, 0x8C);
    queue->mainWorkPointer += 0x8C;
    if (queue->useMutex)
        OS_MutexObtain(queue->commandMutex);
    reinterpret_cast<std::atomic<char*>*>(&queue->mainPointer)
        ->fetch_add(queue->mainWorkPointer - queue->mainPointer);
    if (queue->useMutex)
        OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
    bufferChanged = false;
}

// 0x27BF14.
int32 _rxNotAFunction17(int32 x) {
    return static_cast<int32>(static_cast<uint32>(x) *
                              static_cast<uint32>(x));
}

// 0x289664. Same conversion table as the RtBmp.cpp static
// copy (see header dedupe note); verified against the
// disassembly switch (0x104/0x108/0x120/0x404/0x408/0x420/
// 0x808/0x820/0xF20/0x1020/0x1820/0x2020, error 0x80000008).
RwBool BMPImageSetSpan(RwImage* image, int32 y, uint8* cpSpan,
                       int32 depth, int32 bRGB) {
    const int32 width = image->width;
    RwRGBA* rpPal = image->palette;
    uint8* cpDestin =
        image->cpPixels + static_cast<int64>(image->stride) * y;
    RwRGBA* rpDestin = reinterpret_cast<RwRGBA*>(cpDestin);
    const uint32 switchKey = static_cast<uint32>(image->depth) |
                             (static_cast<uint32>(depth) << 8);
    switch (switchKey) {
    case 0x104: // 1 -> 4
    case 0x108: // 1 -> 8
        for (int32 i = 0; i < width; ++i)
            cpDestin[i] = (cpSpan[i >> 3] >> (7 - (i & 7))) & 1;
        break;
    case 0x120: // 1 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] =
                rpPal[(cpSpan[i >> 3] >> (7 - (i & 7))) & 1];
        break;
    case 0x404: // 4 -> 4
    case 0x408: // 4 -> 8
        for (int32 i = 0; i < width; ++i)
            cpDestin[i] = (i & 1) ? (cpSpan[i >> 1] & 0xF)
                                  : (cpSpan[i >> 1] >> 4);
        break;
    case 0x420: // 4 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] = rpPal[(i & 1) ? (cpSpan[i >> 1] & 0xF)
                                        : (cpSpan[i >> 1] >> 4)];
        break;
    case 0x808: // 8 -> 8
        std::memcpy(cpDestin, cpSpan,
                    static_cast<uint32>(width));
        break;
    case 0x820: // 8 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] = rpPal[cpSpan[i]];
        break;
    case 0xF20: // 15 -> 32 (555)
        for (int32 i = 0; i < width; ++i) {
            uint16 v;
            std::memcpy(&v, cpSpan + 2 * i, 2);
            rpDestin[i].r = static_cast<uint8>((v >> 7) & 0xF8);
            rpDestin[i].g = static_cast<uint8>((v >> 2) & 0xF8);
            rpDestin[i].b = static_cast<uint8>(v << 3);
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x1020: // 16 -> 32 (565)
        for (int32 i = 0; i < width; ++i) {
            uint16 v;
            std::memcpy(&v, cpSpan + 2 * i, 2);
            rpDestin[i].r = static_cast<uint8>((v >> 8) & 0xF8);
            rpDestin[i].g = static_cast<uint8>((v >> 3) & 0xFC);
            rpDestin[i].b = static_cast<uint8>(v << 3);
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x1820: // 24 -> 32
        for (int32 i = 0; i < width; ++i) {
            const uint8* src = cpSpan + 3 * i;
            rpDestin[i].r = bRGB ? src[0] : src[2];
            rpDestin[i].g = src[1];
            rpDestin[i].b = bRGB ? src[2] : src[0];
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x2020: // 32 -> 32 (source alpha ignored)
        for (int32 i = 0; i < width; ++i) {
            const uint8* src = cpSpan + 4 * i;
            rpDestin[i].r = src[0];
            rpDestin[i].g = src[1];
            rpDestin[i].b = src[2];
            rpDestin[i].a = 0xFF;
        }
        break;
    default: {
        RwError error{0, _rwerror(static_cast<int32>(0x80000008u))};
        RwErrorSet(&error);
        return 0;
    }
    }
    return 1; // original materialises no value (see header)
}

// 0x339C5C.
void OALService() {
    OS_MutexObtain(trashMutex);
    while (OALBase::trashCan.numEntries != 0) {
        OALBase* base = OALBase::trashCan.dataPtr[0];
        if (base)
            delete base; // deleting dtor via vtable slot 1
        // Re-read after the delete, as the original does.
        OALBase::trashCan.dataPtr[0] =
            OALBase::trashCan
                .dataPtr[OALBase::trashCan.numEntries - 1];
        --OALBase::trashCan.numEntries;
    }
    OS_MutexRelease(trashMutex);

    uint32 count = OALSource::activeSources.numEntries;
    for (uint32 i = 0; i < count; ++i) {
        OALSource* source = OALSource::activeSources.dataPtr[i];
        source->curState = 0;
        if (source->type != OST_Preloop)
            continue;
        int32 processed = 0;
        alGetSourcei(source->sourceId, 0x1016, &processed);
        while (processed-- != 0) {
            uint32 buffer = 0; // unqueued id discarded (quirk)
            alSourceUnqueueBuffers(source->sourceId, 1, &buffer);
            alSourceQueueBuffers(source->sourceId, 1,
                                 &source->oalBuffer->bufferId);
        }
        count = OALSource::activeSources.numEntries;
    }
}

// 0x33AC18. Stride 0x60 = sizeof(CBuilding); the 32-byte
// window and flag sign test are the inlined IsValidPtr
// (see header).
bool IsBuildingPointerValid(CBuilding* building) {
    if (!building)
        return false;
    CBuildingPool* pool = CPools::ms_pBuildingPool;
    const auto diff = reinterpret_cast<const uint8*>(building) -
                      reinterpret_cast<const uint8*>(
                          pool->m_aStorage);
    if (diff < 0)
        return false;
    const int64 index = diff / 0x60;
    if (index >= pool->m_nSize)
        return false;
    if (diff % 0x60 >= 32)
        return false;
    return static_cast<int8>(pool->m_aFlags[index]) >= 0;
}
