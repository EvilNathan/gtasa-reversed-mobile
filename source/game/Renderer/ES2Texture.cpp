#include "ES2Texture.h"

#include "RenderQueue.h"

#include <cstdint>
#include <cstring>

// ES2Texture, reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Quirks of the original are kept and noted inline.
//
// RenderQueue command opcodes TERAMATI: 22 = rqTextureMip,
// 24 = rqSelectTexture. Both UploadMip and Select enqueue
// through the inlined RenderQueue push (same shape as
// RQTexture.cpp): write at the producer cursor (+0x420), then
// under the optional mutex (+0x3E9 useMutex, +0x3F0
// commandMutex) atomically advance the committed pointer
// (+0x418 mainPointer) by the bytes written, Process unless
// the +0x3E8 multiThread flag is set, Flush when committed +
// 0x400 passes the end pointer (+0x400 queueEnd).

namespace es2textureext { // external symbols, original names
extern RenderQueue* renderQueue asm("renderQueue"); // 0x89A238
// ES2ResourceContainer object (0x89A1C0); only its address is
// used here, as the PutResource this pointer.
extern char es2TexPool asm("es2TexPool");
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
// 0x26515C, unreversed (own ledger class ES2ResourceContainer).
void PutResource(void* pool, uint32 texID, uint32 size)
    asm("_ZN20ES2ResourceContainer11PutResourceEjj");
} // namespace es2textureext

extern "C" {
void glActiveTexture(uint32 texture);
void glBindTexture(uint32 target, uint32 texture);
void glDeleteTextures(int32 n, const uint32* textures);
}

namespace {
constexpr uint32 kGLTexture2D = 0xDE1;    // GL_TEXTURE_2D
constexpr uint32 kGLTexture0 = 0x84C0;    // GL_TEXTURE0

void WriteU32(RenderQueue* queue, uint32 value) {
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) = value;
    queue->mainWorkPointer += 4;
}
void WritePtr(RenderQueue* queue, const void* value) {
    *reinterpret_cast<const void**>(queue->mainWorkPointer) = value;
    queue->mainWorkPointer += 8;
}
void AlignCursor8(RenderQueue* queue) {
    std::uintptr_t p =
        reinterpret_cast<std::uintptr_t>(queue->mainWorkPointer);
    queue->mainWorkPointer =
        reinterpret_cast<char*>((p + 7) & ~std::uintptr_t(7));
}

// Inlined RenderQueue commit shared by UploadMip/Select.
void Commit(RenderQueue* queue) {
    if (queue->useMutex)
        es2textureext::OS_MutexObtain(queue->commandMutex);
    int64 delta = (int64)queue->mainWorkPointer -
                  (int64)queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        es2textureext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}
} // namespace

// Statics, initial values TERAMATI (see ES2Texture.h).
uint32 es2texture::curActiveTexture = 255;
uint32 es2texture::boundTextures[8] = {0xFFFFFFFFu, 0xFFFFFFFFu,
                                       0xFFFFFFFFu, 0xFFFFFFFFu,
                                       0xFFFFFFFFu, 0xFFFFFFFFu,
                                       0xFFFFFFFFu, 0xFFFFFFFFu};
uint32 es2texture::activeTextures[3] = {0, 0, 0};

// 0x2669DC. Unrolled over stages 0..2 in the original; the
// loop here is observably identical.
void es2texture::BindActiveTextures() {
    for (uint32 i = 0; i < 3; i++) {
        uint32 tex = activeTextures[i];
        if (tex == 0 || boundTextures[i] == tex)
            continue;
        if (curActiveTexture != i) {
            glActiveTexture(kGLTexture0 + i);
            curActiveTexture = i;
        }
        glBindTexture(kGLTexture2D, tex);
        boundTextures[i] = tex;
    }
}

// 0x266B04 (D1/D2; D0 0x266C24 is the compiler-generated
// deleting destructor, TERAMATI: D2 then operator delete).
// Unbinds texID from every bound slot (all 8, activating the
// unit first when needed) and clears it from activeTextures
// (3 slots; also "clears" slots already 0 when texID == 0, a
// no-op). Then, quirk: a texture with a render target is
// deleted directly with glDeleteTextures, while a plain
// texture is returned to es2TexPool with its full texture
// size for reuse. texID == 0 is not checked either way.
ES2Texture::~ES2Texture() {
    uint32 id = texID;
    for (uint32 i = 0; i < 8; i++) {
        if (es2texture::boundTextures[i] == 0 ||
            es2texture::boundTextures[i] != id)
            continue;
        if (es2texture::curActiveTexture != i) {
            glActiveTexture(kGLTexture0 + i);
            es2texture::curActiveTexture = i;
        }
        glBindTexture(kGLTexture2D, 0);
        es2texture::boundTextures[i] = 0;
    }
    for (uint32 i = 0; i < 3; i++) {
        if (es2texture::activeTextures[i] == id)
            es2texture::activeTextures[i] = 0;
    }
    if (target != nullptr) {
        glDeleteTextures(1, &texID);
    } else {
        uint32 size =
            GetTextureSize(GetWidth(), GetHeight(), GetFormat());
        es2textureext::PutResource(&es2textureext::es2TexPool,
                                   id, size);
    }
}

// 0x266C48. Enqueues rqTextureMip {this, mip, size, ...}
// where size = GetMipSize(mip). If the committed pointer plus
// size + 0x47 still fits before queueEnd (unsigned compare,
// TERAMATI; the check uses mainPointer, not the cursor), the
// mip data is copied inline: a u32 aligned-size (size rounded
// up to 4), 8-alignment padding, then size bytes with the
// cursor advanced by size rounded up to 8. Otherwise a u32 0
// marker and the raw data pointer are enqueued instead
// (INFERENSI: the queue handler distinguishes the two by the
// zero marker). No bounds check on mip or data.
void ES2Texture::UploadMip(uint32 mip, const void* data) {
    uint32 size = GetMipSize(mip);
    RenderQueue* queue = es2textureext::renderQueue;
    queue->curQueueingCommand = rqTextureMip;
    WriteU32(queue, rqTextureMip);
    bool fits =
        reinterpret_cast<std::uintptr_t>(queue->mainPointer) +
                size + 0x40 + 7 <=
            reinterpret_cast<std::uintptr_t>(queue->queueEnd);
    WritePtr(queue, this);
    WriteU32(queue, mip);
    WriteU32(queue, size);
    if (fits) {
        uint32 alignedSize =
            (size & 3) ? (size + 3) & ~3u : size;
        WriteU32(queue, alignedSize);
        AlignCursor8(queue);
        std::memcpy(queue->mainWorkPointer, data, size);
        queue->mainWorkPointer +=
            (size & 7) ? (size + 7) & ~std::size_t(7) : size;
    } else {
        WriteU32(queue, 0);
        AlignCursor8(queue);
        WritePtr(queue, data);
    }
    Commit(queue);
}

// 0x266EA0. Records selected[stage] = this (no bounds check:
// stage >= 4 writes past RQTexture::selected[4], quirk kept),
// then enqueues rqSelectTexture {this, stage}.
void ES2Texture::Select(uint32 stage) {
    selected[stage] = this;
    RenderQueue* queue = es2textureext::renderQueue;
    queue->curQueueingCommand = rqSelectTexture;
    WriteU32(queue, rqSelectTexture);
    WritePtr(queue, this);
    WriteU32(queue, stage);
    Commit(queue);
}
