#include "ImplShader.h"

#include "EmuImmRendering.h" // emu_glBegin/Vertex3f/TexCoord2f/EndInternal
#include "ImplShaderCache.h" // InitShaderCache (canonical)
#include "RQShader.h"        // RQShaderBuildSource shim

#include <cstdlib>
#include <cstring>

// ImplShader.cpp — see ImplShader.h. Every body below is
// TERAMATI from the arm64 disassembly at the address in
// its comment; parameter/local names and decl lines are
// DWARF TERAMATI.

// TU globals, .bss (zero-initialised).
EmuShader* curAssignedShader; // :27, 0x891988
bool ShaderClosetInitialized; // :29, 0x891990

namespace ext { // external symbols, original names
extern bool emu_InternalBlendEnabled
    asm("emu_InternalBlendEnabled"); // ImplInternal.cpp:34, 0x891178
extern RenderQueue* renderQueue asm("renderQueue"); // 0x89A238
void OS_MutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void RQDeleteShader(RQShader*)
    asm("_Z14RQDeleteShaderP8RQShader");
} // namespace ext

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// RenderQueue::QueueCommand + QueueData + ApplyQueued,
// inlined at every original call site here (emuinternal.h
// / RenderQueue.h, DWARF). No reserve/flush-up-front check
// (TERAMATI, same shape as EmuShader.cpp): opcode mirrored
// at queue+0x428, int32 words written at the cursor
// (+0x420, renderQueue reloaded per word), then under the
// optional mutex (+0x3E9 flag, +0x3F0 mutex) the committed
// pointer (+0x418) is atomically advanced, Process runs
// unless +0x3E8 (multiThread) is set, Flush when committed
// + 0x400 passes the end pointer (+0x400). Field names
// from RenderQueue.h; offsets TERAMATI here.
void QueueCommand(int32 opcode, int32 a, int32 b, int words) {
    Field<int32>(ext::renderQueue, 0x428) = opcode;
    int32 vals[3] = {opcode, a, b};
    for (int i = 0; i < words; i++) {
        char*& cursor = Field<char*>(ext::renderQueue, 0x420);
        *reinterpret_cast<int32*>(cursor) = vals[i];
        cursor += 4;
    }
    void* queue = ext::renderQueue;
    if (Field<uint8>(queue, 0x3E9))
        ext::OS_MutexObtain(Field<void*>(queue, 0x3F0));
    int64 delta = (int64)Field<char*>(queue, 0x420) -
                  (int64)Field<char*>(queue, 0x418);
    __atomic_fetch_add(&Field<int64>(queue, 0x418), delta,
                       __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, 0x3E9))
        ext::OS_MutexRelease(Field<void*>(queue, 0x3F0));
    if (!Field<uint8>(queue, 0x3E8))
        ext::renderQueue->Process();
    if (Field<char*>(queue, 0x418) + 0x400 >
        Field<char*>(queue, 0x400))
        ext::renderQueue->Flush();
}

// emu_InternalEnableBlend / emu_InternalDisableBlend
// (emuinternal.h:14/:21), inlined at every call site:
// queue rqEnableBlend (34) with 1/0 only on a state
// change, then flip the flag.
void InternalEnableBlend() {
    if (!ext::emu_InternalBlendEnabled) {
        QueueCommand(34, 1, 0, 2);
        ext::emu_InternalBlendEnabled = true;
    }
}
void InternalDisableBlend() {
    if (ext::emu_InternalBlendEnabled) {
        QueueCommand(34, 0, 0, 2);
        ext::emu_InternalBlendEnabled = false;
    }
}
} // namespace

// 0x252D20 (:31). Also inlined into AssignShader and
// emu_ShaderListCompile. Quirks: the closet is memset
// without deleting the shaders in it (they leak), and
// curCustomShader/curSelectedShader are not touched.
void InitializeShaderCloset() {
    std::memset(EmuShader::ShaderCloset, 0,
                sizeof(EmuShader::ShaderCloset));
    curAssignedShader = nullptr;
    ShaderClosetInitialized = true;
    InitShaderCache();
}

// 0x253F54 (:553). Rebuilds the assigned shader's sources
// from its flags and strcpy's them out (no bounds check);
// with nothing assigned both buffers get "N/A" (the
// original stores the 4 bytes as one word 0x00412F4E).
void emu_ShaderGetCurSource(char* pSource, char* vSource) {
    if (curAssignedShader) {
        const char* p;
        const char* v;
        RQShaderBuildSource(curAssignedShader->GetFlags(), &p,
                            &v);
        std::strcpy(pSource, p);
        std::strcpy(vSource, v);
    } else {
        std::strcpy(pSource, "N/A");
        std::strcpy(vSource, pSource);
    }
}

// 0x253FD8 (:568). Two passes over all 256 buckets: count
// (stored to *outCount as it goes), malloc count*4 with no
// null check (malloc(0) when empty), then fill with the
// programFlags in bucket/list order.
uint32* emu_ShaderListGetList(uint32* outCount) {
    *outCount = 0;
    for (int i = 0; i < 256; i++)
        for (EmuShader* curShader = EmuShader::ShaderCloset[i];
             curShader; curShader = curShader->nextShader)
            (*outCount)++;
    uint32* ret = static_cast<uint32*>(
        std::malloc(*outCount * sizeof(uint32)));
    uint32* cur = ret;
    for (int i = 0; i < 256; i++)
        for (EmuShader* curShader = EmuShader::ShaderCloset[i];
             curShader; curShader = curShader->nextShader)
            *cur++ = curShader->programFlags;
    return ret;
}

// 0x254060 (:599). For each requested flag not already in
// the closet: construct the EmuShader (ctor inlined in
// the original; it builds/hashes/creates/registers),
// push it on its bucket head, Select(true), then draw a
// 3-vertex triangle strip three times (j = 0..2) under
// blend off / blend on + blend-func(4,5) / blend-func
// (1,1) — rqBlendFunc is 35. Flags already present are
// skipped entirely. Afterwards the entry blend state is
// restored asymmetrically (quirk): was on -> enable (a
// no-op if still on) plus another blend-func(4,5); was
// off -> disable only. That tail also runs for count == 0
// and when every flag was already present.
void emu_ShaderListCompile(uint32* buffer, uint32 count) {
    if (!ShaderClosetInitialized)
        InitializeShaderCloset();
    bool wasBlendEnabled = ext::emu_InternalBlendEnabled;
    for (uint32 i = 0; i < count; i++) {
        uint32 flags = buffer[i];
        uint32 bucket = flags & 0xFF;
        EmuShader* shader = EmuShader::ShaderCloset[bucket];
        for (; shader; shader = shader->nextShader)
            if (shader->programFlags == flags)
                break;
        if (shader)
            continue;
        shader = new EmuShader(flags);
        shader->nextShader = EmuShader::ShaderCloset[bucket];
        EmuShader::ShaderCloset[bucket] = shader;
        shader->Select(true);
        for (int j = 0; j < 3; j++) {
            if (j == 0) {
                InternalDisableBlend();
            } else if (j == 1) {
                InternalEnableBlend();
                QueueCommand(35, 4, 5, 3);
            } else {
                QueueCommand(35, 1, 1, 3);
            }
            emu_glBegin(5); // GL_TRIANGLE_STRIP
            emu_glVertex3f(-1.0f, 0.0f, 0.0f);
            emu_glTexCoord2f(0.0f, 1.0f);
            emu_glVertex3f(1.0f, 0.0f, 0.0f);
            emu_glTexCoord2f(1.0f, 1.0f);
            emu_glVertex3f(-1.0f, 0.0f, 0.0f);
            emu_glTexCoord2f(0.0f, 0.0f);
            emu_glEndInternal();
        }
    }
    if (wasBlendEnabled) {
        InternalEnableBlend();
        QueueCommand(35, 4, 5, 3);
    } else {
        InternalDisableBlend();
    }
}

// 0x254798 (:669). Deletes every shader in every bucket
// (dtor inlined in the original: RQDeleteShader(shader)
// regardless of ownsShader, then operator delete) and
// nulls each bucket. Quirks: curAssignedShader and
// ShaderClosetInitialized are left untouched.
void emu_ShutdownShaders() {
    for (int i = 0; i < 256; i++) {
        EmuShader* curShader = EmuShader::ShaderCloset[i];
        while (curShader) {
            EmuShader* nextShader = curShader->nextShader;
            // Match the inlined original destructor
            // exactly: delete the RQShader, then free
            // the EmuShader storage. Do not call the
            // out-of-line EmuShader destructor here.
            ext::RQDeleteShader(curShader->shader);
            operator delete(curShader);
            curShader = nextShader;
        }
        EmuShader::ShaderCloset[i] = nullptr;
    }
}
