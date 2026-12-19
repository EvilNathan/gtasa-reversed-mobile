#include "EmuImmRendering.h"

#include <cstdlib>
#include <cstring>

// EmuImmRendering, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted.
//
// Shape (TERAMATI): emu_glBegin zeroes each array's
// used/stride/format (count/capacity/data survive) and sets
// curEmulatorStateFlags bit 0x40000000 ("inside Begin").
// Every emu_glColor/TexCoord/Vertex/Normal appends one
// vertex worth of native-typed components to its array,
// initialising count/stride/format only when stride is
// still 0; the append amount is the (possibly stale)
// stride, so mixing types inside one Begin writes a fixed
// number of components into a differently sized slot
// (quirk kept). Growth: capacity = (3 * needed) / 2,
// malloc + memcpy + free (no realloc).
// emu_glColor4* outside Begin instead updates GlobalColor
// (converted to float) and sets GlobalColorDirty, but only
// when the value actually changed (fcmp chain; NaN counts
// as changed). emu_glColor3* has NO such path: it always
// appends, even outside Begin (quirk kept), and integer
// Color3 appends a 4th alpha component at the type max
// with count 4, while float/double Color3 has count 3.

// TU globals under their original symbol names (TERAMATI
// symtab sizes: Imm 0x80, desc 0x8C, GlobalColor 0x10,
// storageInited/GlobalColorDirty 1, ImmArrayMode 4).
// GlobalColorDirty starts true (.data byte 1, TERAMATI);
// GlobalColor starts (0,0,0,0) in .bss (quirk kept).
ImmArrays Imm asm("Imm");
bool storageInited asm("storageInited");
uint32 ImmArrayMode asm("ImmArrayMode");
RQVertexBufferDescription desc asm("desc");
float GlobalColor[4] asm("GlobalColor");
bool GlobalColorDirty asm("GlobalColorDirty") = true;

namespace ext { // external symbols, original mangled names
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
extern RenderQueue* renderQueue asm("renderQueue");
// RQVertexBuffer::Set(const void*, uint32, void (*)())
// static; the original passes nullptr as first argument.
void RQVertexBufferSet(const void*, uint32, void (*)())
    asm("_ZN14RQVertexBuffer3SetEPKvjPFvvE");
void RQSetDescription(const RQVertexBufferDescription&)
    asm("_Z16RQSetDescriptionRK25RQVertexBufferDescription");
RQDrawMode GLDrawModeToRQ(GLenum) asm("_Z14GLDrawModeToRQj");
void RQDrawNonIndexed(RQShader*, RQDrawMode, uint32, uint32)
    asm("_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj");
} // namespace ext

namespace {
// Append one slot to `a`, initialising count/stride/format
// when stride is 0 (TERAMATI in every append function).
// Returns the slot; a.used advances by the stride.
char* PushSlot(ImmArray& a, uint32 count, uint32 stride,
               RQVertexAttributeFormat format) {
    uint32 append = a.stride;
    if (!append) {
        a.count = count;
        a.stride = stride;
        a.format = format;
        append = stride;
    }
    int32 used = a.used;
    int32 needed = used + (int32)append;
    if (a.capacity < needed) {
        // (3 * needed) / 2 with signed truncation (TERAMATI:
        // add w8, w25, w25 lsl 1; cinc if negative; asr 1).
        int32 triple = needed + needed * 2;
        int32 newCapacity = (triple + (triple < 0 ? 1 : 0)) / 2;
        a.capacity = newCapacity;
        char* fresh = (char*)std::malloc((size_t)newCapacity);
        if (a.data) {
            std::memcpy(fresh, a.data, (size_t)used);
            std::free(a.data);
            used = a.used; // reloaded in the original
        }
        a.data = fresh;
    }
    a.used = needed;
    return (char*)a.data + used;
}

template <typename T>
void Push(ImmArray& a, uint32 count,
          RQVertexAttributeFormat format, const T* vals,
          uint32 n) {
    T* slot = (T*)PushSlot(a, count, count * (uint32)sizeof(T),
                           format);
    for (uint32 i = 0; i < n; i++)
        slot[i] = vals[i];
}

// emu_glColor4* outside Begin: update GlobalColor only on
// change, then flag dirty (TERAMATI fcmp chain).
void SetGlobalIfChanged(const float c[4]) {
    if (GlobalColor[0] == c[0] && GlobalColor[1] == c[1] &&
        GlobalColor[2] == c[2] && GlobalColor[3] == c[3])
        return;
    GlobalColor[0] = c[0];
    GlobalColor[1] = c[1];
    GlobalColor[2] = c[2];
    GlobalColor[3] = c[3];
    GlobalColorDirty = true;
}
bool InsideBegin() {
    return (ext::curEmulatorStateFlags & 0x40000000u) != 0;
}
} // namespace

float* GetGlobalColor() { return GlobalColor; }
bool* GetGlobalColorDirty() { return &GlobalColorDirty; }
ImmArray* GetImmediateVertexArray() { return &Imm.vertex; }
ImmArray* GetImmediateColorArray() { return &Imm.color; }
ImmArray* GetImmediateTexCoordArray() {
    return &Imm.texCoord;
}
ImmArray* GetImmediateNormalArray() { return &Imm.normal; }

void emu_glBegin(GLenum mode) {
    if (!storageInited) {
        std::memset(&Imm, 0, sizeof(Imm));
        storageInited = true;
    }
    ext::curEmulatorStateFlags |= 0x40000000u;
    ImmArray* arrays[4] = {&Imm.vertex, &Imm.texCoord,
                           &Imm.normal, &Imm.color};
    for (ImmArray* a : arrays) {
        a->used = 0;
        a->stride = 0;
        a->format = VAF_Float;
    }
    ImmArrayMode = mode;
}

void QueueImmCPUData() {
    // Producer cursor aligned up to 8, each enabled array
    // memcpy'd and the cursor advanced by align4(used),
    // finally aligned up to 8 again (TERAMATI). Reloads
    // renderQueue per array, as the original does.
    char*& cursor = *reinterpret_cast<char**>(
        (char*)ext::renderQueue + 0x420);
    cursor = (char*)(((uintptr_t)cursor + 7) & ~(uintptr_t)7);
    ImmArray* arrays[4] = {&Imm.vertex, &Imm.texCoord,
                           &Imm.normal, &Imm.color};
    for (ImmArray* a : arrays) {
        if (!a->stride || a->used / (int32)a->stride < 1)
            continue;
        char*& cur = *reinterpret_cast<char**>(
            (char*)ext::renderQueue + 0x420);
        std::memcpy(cur, a->data, (size_t)a->used);
        cur += (a->used + 3) & ~3;
    }
    char*& cur = *reinterpret_cast<char**>(
        (char*)ext::renderQueue + 0x420);
    cur = (char*)(((uintptr_t)cur + 7) & ~(uintptr_t)7);
}

void emu_glEndInternal() {
    ext::curEmulatorStateFlags &= ~0x40000000u;
    ImmArray* arrays[4] = {&Imm.vertex, &Imm.texCoord,
                           &Imm.normal, &Imm.color};
    int32 total = 0;
    for (int i = 0; i < 4; i++) {
        ImmArray* a = arrays[i];
        RQVertexAttributeDescription& attr =
            desc.attributes[i];
        if (!a->stride || a->used / (int32)a->stride < 1) {
            // Only `enabled` is cleared; the rest of the
            // attribute keeps stale values (quirk kept).
            attr.enabled = false;
            continue;
        }
        attr.enabled = true;
        // normalized for Byte/UByte formats (TERAMATI:
        // (format - 1) < 2 unsigned).
        attr.normalized =
            (uint32)(a->format - 1) < 2;
        attr.count = a->count;
        attr.stride = a->stride;
        attr.offset = (uint32)total;
        attr.format = a->format;
        total += a->used;
    }
    // Flush when committed + total + 0x40 + 7 passes the
    // queue end (unsigned compare, TERAMATI).
    char* mainPointer = *reinterpret_cast<char**>(
        (char*)ext::renderQueue + 0x418);
    char* queueEnd = *reinterpret_cast<char**>(
        (char*)ext::renderQueue + 0x400);
    if ((uintptr_t)(mainPointer + total + 0x40 + 7) >
        (uintptr_t)queueEnd)
        ext::renderQueue->Flush();
    ext::RQVertexBufferSet(nullptr, (uint32)total,
                           &QueueImmCPUData);
    ext::RQSetDescription(desc);
    RQDrawMode mode = ext::GLDrawModeToRQ(ImmArrayMode);
    uint32 vertexCount =
        Imm.vertex.stride
            ? (uint32)(Imm.vertex.used /
                       (int32)Imm.vertex.stride)
            : 0;
    ext::RQDrawNonIndexed(EmuShader::curSelectedShader, mode,
                          0, vertexCount);
}

void emu_glColor3b(int8 v0, int8 v1, int8 v2) {
    const int8 vals[4] = {v0, v1, v2, (int8)0x7F};
    Push(Imm.color, 4, VAF_Byte, vals, 4);
}
void emu_glColor3bv(const int8* v) {
    const int8 vals[4] = {v[0], v[1], v[2], (int8)0x7F};
    Push(Imm.color, 4, VAF_Byte, vals, 4);
}
void emu_glColor3d(double v0, double v1, double v2) {
    const float vals[3] = {(float)v0, (float)v1, (float)v2};
    Push(Imm.color, 3, VAF_Float, vals, 3);
}
void emu_glColor3dv(const double* v) {
    const float vals[3] = {(float)v[0], (float)v[1], (float)v[2]};
    Push(Imm.color, 3, VAF_Float, vals, 3);
}
void emu_glColor3f(float v0, float v1, float v2) {
    const float vals[3] = {v0, v1, v2};
    Push(Imm.color, 3, VAF_Float, vals, 3);
}
void emu_glColor3fv(const float* v) {
    const float vals[3] = {v[0], v[1], v[2]};
    Push(Imm.color, 3, VAF_Float, vals, 3);
}
void emu_glColor3s(int16 v0, int16 v1, int16 v2) {
    const int16 vals[4] = {v0, v1, v2, (int16)0x7FFF};
    Push(Imm.color, 4, VAF_Short, vals, 4);
}
void emu_glColor3sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], (int16)0x7FFF};
    Push(Imm.color, 4, VAF_Short, vals, 4);
}
void emu_glColor3ub(uint8 v0, uint8 v1, uint8 v2) {
    const uint8 vals[4] = {v0, v1, v2, (uint8)0xFF};
    Push(Imm.color, 4, VAF_UByte, vals, 4);
}
void emu_glColor3ubv(const uint8* v) {
    const uint8 vals[4] = {v[0], v[1], v[2], (uint8)0xFF};
    Push(Imm.color, 4, VAF_UByte, vals, 4);
}
void emu_glColor3us(uint16 v0, uint16 v1, uint16 v2) {
    const uint16 vals[4] = {v0, v1, v2, (uint16)0xFFFF};
    Push(Imm.color, 4, VAF_UShort, vals, 4);
}
void emu_glColor3usv(const uint16* v) {
    const uint16 vals[4] = {v[0], v[1], v[2], (uint16)0xFFFF};
    Push(Imm.color, 4, VAF_UShort, vals, 4);
}
void emu_glColor4b(int8 v0, int8 v1, int8 v2, int8 v3) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v0 / 127.0f, (float)v1 / 127.0f, (float)v2 / 127.0f, (float)v3 / 127.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const int8 vals[4] = {v0, v1, v2, v3};
    Push(Imm.color, 4, VAF_Byte, vals, 4);
}
void emu_glColor4bv(const int8* v) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v[0] / 127.0f, (float)v[1] / 127.0f, (float)v[2] / 127.0f, (float)v[3] / 127.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const int8 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.color, 4, VAF_Byte, vals, 4);
}
void emu_glColor4d(double v0, double v1, double v2, double v3) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v0, (float)v1, (float)v2, (float)v3};
        SetGlobalIfChanged(c);
        return;
    }
    const float vals[4] = {(float)v0, (float)v1, (float)v2, (float)v3};
    Push(Imm.color, 4, VAF_Float, vals, 4);
}
void emu_glColor4dv(const double* v) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v[0], (float)v[1], (float)v[2], (float)v[3]};
        SetGlobalIfChanged(c);
        return;
    }
    const float vals[4] = {(float)v[0], (float)v[1], (float)v[2], (float)v[3]};
    Push(Imm.color, 4, VAF_Float, vals, 4);
}
void emu_glColor4f(float v0, float v1, float v2, float v3) {
    if (!InsideBegin()) {
        const float c[4] = {v0, v1, v2, v3};
        SetGlobalIfChanged(c);
        return;
    }
    const float vals[4] = {v0, v1, v2, v3};
    Push(Imm.color, 4, VAF_Float, vals, 4);
}
void emu_glColor4fv(const float* v) {
    if (!InsideBegin()) {
        const float c[4] = {v[0], v[1], v[2], v[3]};
        SetGlobalIfChanged(c);
        return;
    }
    const float vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.color, 4, VAF_Float, vals, 4);
}
void emu_glColor4s(int16 v0, int16 v1, int16 v2, int16 v3) {
    if (!InsideBegin()) { // divisor 32677, not 32767 (TERAMATI quirk)
        const float c[4] = {(float)v0 / 32677.0f, (float)v1 / 32677.0f, (float)v2 / 32677.0f, (float)v3 / 32677.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const int16 vals[4] = {v0, v1, v2, v3};
    Push(Imm.color, 4, VAF_Short, vals, 4);
}
void emu_glColor4sv(const int16* v) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v[0] / 32677.0f, (float)v[1] / 32677.0f, (float)v[2] / 32677.0f, (float)v[3] / 32677.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const int16 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.color, 4, VAF_Short, vals, 4);
}
void emu_glColor4ub(uint8 v0, uint8 v1, uint8 v2, uint8 v3) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v0 / 255.0f, (float)v1 / 255.0f, (float)v2 / 255.0f, (float)v3 / 255.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const uint8 vals[4] = {v0, v1, v2, v3};
    Push(Imm.color, 4, VAF_UByte, vals, 4);
}
void emu_glColor4ubv(const uint8* v) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v[0] / 255.0f, (float)v[1] / 255.0f, (float)v[2] / 255.0f, (float)v[3] / 255.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const uint8 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.color, 4, VAF_UByte, vals, 4);
}
void emu_glColor4us(uint16 v0, uint16 v1, uint16 v2, uint16 v3) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v0 / 65535.0f, (float)v1 / 65535.0f, (float)v2 / 65535.0f, (float)v3 / 65535.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const uint16 vals[4] = {v0, v1, v2, v3};
    Push(Imm.color, 4, VAF_UShort, vals, 4);
}
void emu_glColor4usv(const uint16* v) {
    if (!InsideBegin()) {
        const float c[4] = {(float)v[0] / 65535.0f, (float)v[1] / 65535.0f, (float)v[2] / 65535.0f, (float)v[3] / 65535.0f};
        SetGlobalIfChanged(c);
        return;
    }
    const uint16 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.color, 4, VAF_UShort, vals, 4);
}
void emu_glTexCoord1d(double v0) {
    const float vals[1] = {(float)v0};
    Push(Imm.texCoord, 1, VAF_Float, vals, 1);
}
void emu_glTexCoord1dv(const double* v) {
    const float vals[1] = {(float)v[0]};
    Push(Imm.texCoord, 1, VAF_Float, vals, 1);
}
void emu_glTexCoord1f(float v0) {
    const float vals[1] = {v0};
    Push(Imm.texCoord, 1, VAF_Float, vals, 1);
}
void emu_glTexCoord1fv(const float* v) {
    const float vals[1] = {v[0]};
    Push(Imm.texCoord, 1, VAF_Float, vals, 1);
}
void emu_glTexCoord1s(int16 v0) {
    const int16 vals[1] = {v0};
    Push(Imm.texCoord, 1, VAF_Short, vals, 1);
}
void emu_glTexCoord1sv(const int16* v) {
    const int16 vals[1] = {v[0]};
    Push(Imm.texCoord, 1, VAF_Short, vals, 1);
}
void emu_glTexCoord2d(double v0, double v1) {
    const float vals[2] = {(float)v0, (float)v1};
    Push(Imm.texCoord, 2, VAF_Float, vals, 2);
}
void emu_glTexCoord2dv(const double* v) {
    const float vals[2] = {(float)v[0], (float)v[1]};
    Push(Imm.texCoord, 2, VAF_Float, vals, 2);
}
void emu_glTexCoord2f(float v0, float v1) {
    const float vals[2] = {v0, v1};
    Push(Imm.texCoord, 2, VAF_Float, vals, 2);
}
void emu_glTexCoord2fv(const float* v) {
    const float vals[2] = {v[0], v[1]};
    Push(Imm.texCoord, 2, VAF_Float, vals, 2);
}
void emu_glTexCoord2s(int16 v0, int16 v1) {
    const int16 vals[2] = {v0, v1};
    Push(Imm.texCoord, 2, VAF_Short, vals, 2);
}
void emu_glTexCoord2sv(const int16* v) {
    const int16 vals[2] = {v[0], v[1]};
    Push(Imm.texCoord, 2, VAF_Short, vals, 2);
}
void emu_glTexCoord3d(double v0, double v1, double v2) {
    const float vals[3] = {(float)v0, (float)v1, (float)v2};
    Push(Imm.texCoord, 3, VAF_Float, vals, 3);
}
void emu_glTexCoord3dv(const double* v) {
    const float vals[3] = {(float)v[0], (float)v[1], (float)v[2]};
    Push(Imm.texCoord, 3, VAF_Float, vals, 3);
}
void emu_glTexCoord3f(float v0, float v1, float v2) {
    const float vals[3] = {v0, v1, v2};
    Push(Imm.texCoord, 3, VAF_Float, vals, 3);
}
void emu_glTexCoord3fv(const float* v) {
    const float vals[3] = {v[0], v[1], v[2]};
    Push(Imm.texCoord, 3, VAF_Float, vals, 3);
}
void emu_glTexCoord3s(int16 v0, int16 v1, int16 v2) {
    // Short3 pads a 4th 0x7FFF component, count 4 (TERAMATI
    // orig disasm + device append_w19_c/e diff batch36).
    const int16 vals[4] = {v0, v1, v2, (int16)0x7FFF};
    Push(Imm.texCoord, 4, VAF_Short, vals, 4);
}
void emu_glTexCoord3sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], (int16)0x7FFF};
    Push(Imm.texCoord, 4, VAF_Short, vals, 4);
}
void emu_glTexCoord4d(double v0, double v1, double v2, double v3) {
    const float vals[4] = {(float)v0, (float)v1, (float)v2, (float)v3};
    Push(Imm.texCoord, 4, VAF_Float, vals, 4);
}
void emu_glTexCoord4dv(const double* v) {
    const float vals[4] = {(float)v[0], (float)v[1], (float)v[2], (float)v[3]};
    Push(Imm.texCoord, 4, VAF_Float, vals, 4);
}
void emu_glTexCoord4f(float v0, float v1, float v2, float v3) {
    const float vals[4] = {v0, v1, v2, v3};
    Push(Imm.texCoord, 4, VAF_Float, vals, 4);
}
void emu_glTexCoord4fv(const float* v) {
    const float vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.texCoord, 4, VAF_Float, vals, 4);
}
void emu_glTexCoord4s(int16 v0, int16 v1, int16 v2, int16 v3) {
    const int16 vals[4] = {v0, v1, v2, v3};
    Push(Imm.texCoord, 4, VAF_Short, vals, 4);
}
void emu_glTexCoord4sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.texCoord, 4, VAF_Short, vals, 4);
}
void emu_glVertex2d(double v0, double v1) {
    const float vals[2] = {(float)v0, (float)v1};
    Push(Imm.vertex, 2, VAF_Float, vals, 2);
}
void emu_glVertex2dv(const double* v) {
    const float vals[2] = {(float)v[0], (float)v[1]};
    Push(Imm.vertex, 2, VAF_Float, vals, 2);
}
void emu_glVertex2f(float v0, float v1) {
    const float vals[2] = {v0, v1};
    Push(Imm.vertex, 2, VAF_Float, vals, 2);
}
void emu_glVertex2fv(const float* v) {
    const float vals[2] = {v[0], v[1]};
    Push(Imm.vertex, 2, VAF_Float, vals, 2);
}
void emu_glVertex2s(int16 v0, int16 v1) {
    const int16 vals[2] = {v0, v1};
    Push(Imm.vertex, 2, VAF_Short, vals, 2);
}
void emu_glVertex2sv(const int16* v) {
    const int16 vals[2] = {v[0], v[1]};
    Push(Imm.vertex, 2, VAF_Short, vals, 2);
}
void emu_glVertex3d(double v0, double v1, double v2) {
    const float vals[3] = {(float)v0, (float)v1, (float)v2};
    Push(Imm.vertex, 3, VAF_Float, vals, 3);
}
void emu_glVertex3dv(const double* v) {
    const float vals[3] = {(float)v[0], (float)v[1], (float)v[2]};
    Push(Imm.vertex, 3, VAF_Float, vals, 3);
}
void emu_glVertex3f(float v0, float v1, float v2) {
    const float vals[3] = {v0, v1, v2};
    Push(Imm.vertex, 3, VAF_Float, vals, 3);
}
void emu_glVertex3fv(const float* v) {
    const float vals[3] = {v[0], v[1], v[2]};
    Push(Imm.vertex, 3, VAF_Float, vals, 3);
}
void emu_glVertex3s(int16 v0, int16 v1, int16 v2) {
    // Short3 pads a 4th 0x7FFF component, count 4 (TERAMATI
    // orig disasm + device append_w19_c/e diff batch36).
    const int16 vals[4] = {v0, v1, v2, (int16)0x7FFF};
    Push(Imm.vertex, 4, VAF_Short, vals, 4);
}
void emu_glVertex3sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], (int16)0x7FFF};
    Push(Imm.vertex, 4, VAF_Short, vals, 4);
}
void emu_glVertex4d(double v0, double v1, double v2, double v3) {
    const float vals[4] = {(float)v0, (float)v1, (float)v2, (float)v3};
    Push(Imm.vertex, 4, VAF_Float, vals, 4);
}
void emu_glVertex4dv(const double* v) {
    const float vals[4] = {(float)v[0], (float)v[1], (float)v[2], (float)v[3]};
    Push(Imm.vertex, 4, VAF_Float, vals, 4);
}
void emu_glVertex4f(float v0, float v1, float v2, float v3) {
    const float vals[4] = {v0, v1, v2, v3};
    Push(Imm.vertex, 4, VAF_Float, vals, 4);
}
void emu_glVertex4fv(const float* v) {
    const float vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.vertex, 4, VAF_Float, vals, 4);
}
void emu_glVertex4s(int16 v0, int16 v1, int16 v2, int16 v3) {
    const int16 vals[4] = {v0, v1, v2, v3};
    Push(Imm.vertex, 4, VAF_Short, vals, 4);
}
void emu_glVertex4sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], v[3]};
    Push(Imm.vertex, 4, VAF_Short, vals, 4);
}
void emu_glNormal3b(int8 v0, int8 v1, int8 v2) {
    const int8 vals[3] = {v0, v1, v2};
    Push(Imm.normal, 3, VAF_Byte, vals, 3);
}
void emu_glNormal3bv(const int8* v) {
    const int8 vals[3] = {v[0], v[1], v[2]};
    Push(Imm.normal, 3, VAF_Byte, vals, 3);
}
void emu_glNormal3d(double v0, double v1, double v2) {
    const float vals[3] = {(float)v0, (float)v1, (float)v2};
    Push(Imm.normal, 3, VAF_Float, vals, 3);
}
void emu_glNormal3dv(const double* v) {
    const float vals[3] = {(float)v[0], (float)v[1], (float)v[2]};
    Push(Imm.normal, 3, VAF_Float, vals, 3);
}
void emu_glNormal3f(float v0, float v1, float v2) {
    const float vals[3] = {v0, v1, v2};
    Push(Imm.normal, 3, VAF_Float, vals, 3);
}
void emu_glNormal3fv(const float* v) {
    const float vals[3] = {v[0], v[1], v[2]};
    Push(Imm.normal, 3, VAF_Float, vals, 3);
}
void emu_glNormal3s(int16 v0, int16 v1, int16 v2) {
    // Short3 pads a 4th 0x7FFF component, count 4 (TERAMATI
    // orig disasm + device append_w19_c/e diff batch36).
    const int16 vals[4] = {v0, v1, v2, (int16)0x7FFF};
    Push(Imm.normal, 4, VAF_Short, vals, 4);
}
void emu_glNormal3sv(const int16* v) {
    const int16 vals[4] = {v[0], v[1], v[2], (int16)0x7FFF};
    Push(Imm.normal, 4, VAF_Short, vals, 4);
}

RQVertexAttributeFormat GLTypeToRQ(GLenum type) {
    // GL_BYTE 0x1400 -> 1 (VAF_Byte), GL_UNSIGNED_BYTE
    // 0x1401 -> 2, GL_SHORT 0x1402 -> 3, GL_UNSIGNED_SHORT
    // 0x1403 -> 4; everything else (incl. GL_FLOAT 0x1406,
    // whose >>2 is 0x501) -> 0 VAF_Float (TERAMATI).
    if ((type >> 2) == 0x500)
        return (RQVertexAttributeFormat)(type - 0x13FF);
    return VAF_Float;
}

void emu_glColorMaterial(GLenum, GLenum) {} // bare ret

void emu_ShutdownImm() {
    ImmArray* arrays[4] = {&Imm.vertex, &Imm.texCoord,
                           &Imm.normal, &Imm.color};
    for (ImmArray* a : arrays) {
        a->used = 0;
        a->stride = 0;
        a->format = VAF_Float;
        if (a->data) {
            std::free(a->data);
            a->data = nullptr;
        }
        // capacity/count/storageInited are NOT reset
        // (quirk kept).
    }
}
