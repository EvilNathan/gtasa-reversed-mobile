#include "RQES2ShaderFree.h"

#include "TextureDatabaseRuntime.h" // TDBArray<T> (canonical)

#include <cstdint>
#include <cstdlib>
#include <cstring>

// RQES2Shader free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted in the header. GL entry points are the
// target's PLT imports (TERAMATI via .rela.plt).

namespace ext { // external symbols, original mangled names
extern RenderQueue* renderQueue asm("renderQueue"); // 0x89A238
void RQ_CheckThread() asm("_Z14RQ_CheckThreadv");   // 0x267D58
uint32 HashString(const char* str)
    asm("_Z10HashStringPKc"); // 0x282E88
void OS_DebugOut(const char* str)
    asm("_Z11OS_DebugOutPKc"); // 0x31B418
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
} // namespace ext

// GLES entry points (external, declared only).
extern "C" {
void glUseProgram(uint32 program);
void glUniform1fv(int32 location, int32 count,
                  const float* value);
void glUniform2fv(int32 location, int32 count,
                  const float* value);
void glUniform3fv(int32 location, int32 count,
                  const float* value);
void glUniform4fv(int32 location, int32 count,
                  const float* value);
void glUniformMatrix3fv(int32 location, int32 count,
                        uint8 transpose,
                        const float* value);
void glUniformMatrix4fv(int32 location, int32 count,
                        uint8 transpose,
                        const float* value);
void glVertexAttrib4fv(uint32 index, const float* value);
}

// TU globals (0x896170 / 0x896180), plain symbols.
TDBArray<RQCompiledShader> pixelShaders asm("pixelShaders");
TDBArray<RQCompiledShader> vertexShaders asm("vertexShaders");

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T> T Load(const char* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
const char* Align8(const char* p) {
    return reinterpret_cast<const char*>(
        (reinterpret_cast<std::uintptr_t>(p) + 7) &
        ~std::uintptr_t(7));
}

// RenderQueue field offsets (RenderQueue.h layout; see
// header CONFLICTS for why offsets, not the class).
constexpr int kQueueMultiThread = 0x3E8;
constexpr int kQueueUseMutex = 0x3E9;
constexpr int kQueueMutex = 0x3F0;
constexpr int kQueueEnd = 0x400;
constexpr int kQueueMain = 0x418;     // committed
constexpr int kQueueCursor = 0x420;   // producer cursor
constexpr int kQueueCurCommand = 0x428;

// Raw cursor writes with no reserve/align, exactly as the
// enqueue sides of RQCreateShader/RQDeleteShader do it
// (quirk: the pointer fields land wherever the cursor is).
void QueueWriteInt(int32 value) {
    char*& cursor = Field<char*>(ext::renderQueue,
                                 kQueueCursor);
    std::memcpy(cursor, &value, sizeof(value));
    cursor += 4;
}
void QueueWritePtr(const void* value) {
    char*& cursor = Field<char*>(ext::renderQueue,
                                 kQueueCursor);
    std::memcpy(cursor, &value, sizeof(value));
    cursor += 8;
}
void QueueWriteUInt(uint32 value) {
    char*& cursor = Field<char*>(ext::renderQueue,
                                 kQueueCursor);
    std::memcpy(cursor, &value, sizeof(value));
    cursor += 4;
}

// Commit shape shared by both enqueue sides: optional
// mutex around the atomic committed-pointer advance,
// Process unless multiThread, Flush when committed +
// 0x400 passes the queue end (unsigned compare).
void QueueCommit() {
    void* queue = ext::renderQueue;
    if (Field<uint8>(queue, kQueueUseMutex))
        ext::OS_MutexObtain(Field<void*>(queue, kQueueMutex));
    int64 delta = (int64)Field<char*>(queue, kQueueCursor) -
                  (int64)Field<char*>(queue, kQueueMain);
    __atomic_fetch_add(&Field<int64>(queue, kQueueMain),
                       delta, __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, kQueueUseMutex))
        ext::OS_MutexRelease(Field<void*>(queue, kQueueMutex));
    if (!Field<uint8>(queue, kQueueMultiThread))
        ext::renderQueue->Process();
    if (Field<char*>(queue, kQueueMain) + 0x400 >
        Field<char*>(queue, kQueueEnd))
        ext::renderQueue->Flush();
}
} // namespace

// 0x261548.
RQCompiledShader*
GetCompiledShaderWithCode(const char* code,
                          TDBArray<RQCompiledShader>& cache) {
    uint32 hash = ext::HashString(code);
    for (uint32 i = 0; i < cache.numEntries; i++)
        if (cache.dataPtr[i].hash == hash)
            return &cache.dataPtr[i];
    return nullptr;
}

// 0x26159C.
void OutputShaderCode(const char* source) {
    char line[512];
    bool inBraces = false;
    const char* start = source;
    const char* scan = source;
    for (;;) {
        char c = *scan;
        if (c == '\0')
            return;
        if (c != ';' && c != '{' && c != '}') {
            scan++;
            continue;
        }
        bool notClose = c != '}';
        std::strcpy(line, (inBraces && notClose) ? "    " : "");
        bool wasInBraces = inBraces && notClose;
        std::strncat(line, start, (size_t)(scan - start) + 1);
        c = *scan++;
        inBraces = wasInBraces || c == '{';
        ext::OS_DebugOut(line);
        start = scan;
    }
}

// 0x262A9C.
RQShader* RQCreateShader(const char* pixelSource,
                         const char* vertexSource,
                         uint32 flags) {
    ES2Shader* shader = new ES2Shader;
    Field<int32>(ext::renderQueue, kQueueCurCommand) = 16;
    QueueWriteInt(16); // rqBuildShader
    QueueWritePtr(shader);
    QueueWritePtr(pixelSource);
    QueueWritePtr(vertexSource);
    QueueWriteUInt(flags);
    QueueCommit();
    return shader;
}

// 0x262BD4.
void RQDeleteShader(RQShader* shader) {
    Field<int32>(ext::renderQueue, kQueueCurCommand) = 18;
    QueueWriteInt(18); // rqDeleteShader
    QueueWritePtr(shader);
    QueueCommit();
}

// 0x262CA4.
void strreplace(char* str, const char* find,
                const char* replace) {
    char* at = std::strstr(str, find);
    if (!at)
        return;
    uint32 length = (uint32)std::strlen(replace);
    do {
        std::memcpy(at, replace, length);
        at = std::strstr(at, find);
    } while (at);
}

// 0x262D08.
void RQ_Command_rqBuildShader(char*& p) {
    ES2Shader* shader = Load<ES2Shader*>(p);
    char* pixelSource = Load<char*>(p + 8);
    char* vertexSource = Load<char*>(p + 0x10);
    uint32 flags = Load<uint32>(p + 0x18);
    p += 0x1C;
    if (!shader->Build(pixelSource, vertexSource)) {
        char patched[4096];
        std::strcpy(patched, pixelSource);
        strreplace(patched, "/*ATBEGIN*/", "/*ATBEGIN  ");
        strreplace(patched, "/*ATEND*/", "  ATEND*/");
        if (!shader->Build(patched, vertexSource))
            __builtin_trap(); // brk #1 (assert)
    }
    std::free(pixelSource);
    std::free(vertexSource);
    shader->flags = flags;
}

// 0x262E78.
void RQ_Command_rqSelectShader(char*& p) {
    ES2Shader* shader = Load<ES2Shader*>(p);
    p += 8;
    ext::RQ_CheckThread();
    if (ES2Shader::activeShader != shader) {
        ES2Shader::activeShader = shader;
        glUseProgram(shader->fullProgram);
    }
    for (;;) {
        int32 sub = Load<int32>(p);
        p += 4;
        if (sub == 8)
            return;
        if (sub == 6) { // bones, no index field
            int32 location = shader->bonesLocation;
            int32 count = Load<int32>(p);
            // Producer SetBonesConstant: sub(6), count,
            // QueueAlign8(), data. p menunjuk count
            // (sub sejajar 8, count di +4), jadi data =
            // Align8(p + 4). Align8(p + 11) lama membaca
            // 8 byte terlambat (batch66 glUniform4fv).
            const float* data =
                reinterpret_cast<const float*>(Align8(p + 4));
            p = const_cast<char*>(
                reinterpret_cast<const char*>(data)) +
                (uint32)(count * 16);
            if (location >= 0)
                glUniform4fv(location, count, data);
            continue;
        }
        int32 index = Load<int32>(p);
        const char* dataField = p + 4; // align base
        p += 4;
        if (sub == 7) { // colour attribute, no binding read
            const float* data =
                reinterpret_cast<const float*>(
                    Align8(dataField));
            p = const_cast<char*>(
                    reinterpret_cast<const char*>(data)) +
                0x10;
            glVertexAttrib4fv(3, data);
            continue;
        }
        // The binding's uniformID is read (unchecked index)
        // before the subcommand range check (quirk kept).
        int32 location = (sub == 4 || sub == 5)
                             ? shader->mBindings[index]
                                   .uniformID
                             : shader->vBindings[index]
                                   .uniformID;
        if ((uint32)sub > 7)
            continue; // data not consumed: stream desyncs
        const float* data =
            reinterpret_cast<const float*>(Align8(dataField));
        char* next = const_cast<char*>(
            reinterpret_cast<const char*>(data));
        switch (sub) {
        case 0:
            p = next + 8;
            if (location >= 0)
                glUniform1fv(location, 1, data);
            break;
        case 1:
            // Producer ES2VectorBinding::Apply numVals=2
            // menulis slot payload 8 byte (TERAMATI di
            // ES2VectorBinding.cpp); consumer orig maju 8,
            // bukan 16 (batch65: orig FAULT desync sesudah
            // Uniform2 bila builder menulis 16).
            p = next + 8;
            if (location >= 0)
                glUniform2fv(location, 1, data);
            break;
        case 2:
            p = next + 0x10;
            if (location >= 0)
                glUniform3fv(location, 1, data);
            break;
        case 3:
            p = next + 0x10;
            if (location >= 0)
                glUniform4fv(location, 1, data);
            break;
        case 4: { // 3x3 corner of the 4x4
            p = next + 0x40;
            if (location >= 0) {
                float tmp[9] = {data[0], data[1], data[2],
                                data[4], data[5], data[6],
                                data[8], data[9], data[10]};
                glUniformMatrix3fv(location, 1, 0, tmp);
            }
            break;
        }
        case 5:
            p = next + 0x40;
            if (location >= 0)
                glUniformMatrix4fv(location, 1, 0, data);
            break;
        }
    }
}

// 0x263120.
void RQ_Command_rqDeleteShader(char*& p) {
    RQShader* shader = Load<RQShader*>(p);
    p += 8;
    if (shader)
        delete shader;
}
