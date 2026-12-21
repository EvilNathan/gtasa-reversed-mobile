#include "ES2Shader.h"

#include "TextureDatabaseRuntime.h" // TDBArray<T> (canonical)

#include <cstring>

// ES2Shader, reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Quirks of the original are kept and noted inline.
//
// RenderQueue command stream TERAMATI: opcode 17 opens a
// shader-select block {17, ES2Shader*, subcommands..., 8};
// subcommands 4/5 = matrix binding (Apply33/Apply44),
// 6 = bones, 7 = colour attribute; vector bindings enqueue
// 0..3 themselves inside ES2VectorBinding::Apply. The push
// shape matches RQTexture.cpp: reserve/flush up front, write
// at the cursor (+0x420), then under the optional mutex
// (+0x3E9 flag, +0x3F0 mutex) atomically advance the committed
// pointer (+0x418), Process unless +0x3E8 is set, Flush when
// committed + 0x400 passes the end pointer (+0x400). The
// opcode is also mirrored at +0x428. Field names BELUM
// TERBUKTI.

namespace es2ext { // external symbols, original mangled names
extern RenderQueue* renderQueue asm("renderQueue"); // 0x89A238
void RQ_CheckThread() asm("_Z14RQ_CheckThreadv");   // 0x267D58
uint32 HashString(const char* str)
    asm("_Z10HashStringPKc"); // 0x282E88
void OS_DebugOut(const char* str)
    asm("_Z11OS_DebugOutPKc"); // 0x31B418
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
} // namespace es2ext

// GLES entry points (external, declared only).
extern "C" {
uint32 glCreateProgram();
uint32 glCreateShader(uint32 type);
void glShaderSource(uint32 shader, int32 count,
                    const char* const* strings,
                    const int32* lengths);
void glCompileShader(uint32 shader);
void glGetShaderiv(uint32 shader, uint32 pname, int32* params);
void glGetShaderInfoLog(uint32 shader, int32 bufSize,
                        int32* length, char* infoLog);
void glAttachShader(uint32 program, uint32 shader);
void glBindAttribLocation(uint32 program, uint32 index,
                          const char* name);
void glLinkProgram(uint32 program);
void glGetProgramiv(uint32 program, uint32 pname, int32* params);
void glUseProgram(uint32 program);
void glDeleteProgram(uint32 program);
void glDeleteShader(uint32 shader);
int32 glGetUniformLocation(uint32 program, const char* name);
void glUniform1i(int32 location, int32 value);
}

// RQCompiledShader (RQES2Shader.cpp): cache entry, layout
// TERAMATI in Build; member names INFERENSI.
struct RQCompiledShader {
    uint32 hash;   // 0x00
    uint32 shader; // 0x04
};
VALIDATE_SIZE(RQCompiledShader, 0x08);

// Compiled-shader caches (0x896170 / 0x896180). Defined in
// the original RQES2Shader.cpp TU outside this class; kept
// external here so integration does not duplicate them.
extern TDBArray<RQCompiledShader> pixelShaders
    asm("pixelShaders");
extern TDBArray<RQCompiledShader> vertexShaders
    asm("vertexShaders");

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

void QueueReserve(uint32 bytes) {
    void* queue = es2ext::renderQueue;
    if (Field<char*>(queue, 0x418) + bytes + 7 >
        Field<char*>(queue, 0x400))
        es2ext::renderQueue->Flush();
}
void QueueWriteInt(int32 value) {
    void* queue = es2ext::renderQueue;
    char*& cursor = Field<char*>(queue, 0x420);
    *reinterpret_cast<int32*>(cursor) = value;
    cursor += 4;
}
void QueueWritePtr(const void* value) {
    void* queue = es2ext::renderQueue;
    char*& cursor = Field<char*>(queue, 0x420);
    *reinterpret_cast<const void**>(cursor) = value;
    cursor += 8;
}
void QueueAlign8() {
    void* queue = es2ext::renderQueue;
    char*& cursor = Field<char*>(queue, 0x420);
    cursor = reinterpret_cast<char*>(
        (reinterpret_cast<uintptr_t>(cursor) + 7) &
        ~(uintptr_t)7);
}
void QueueWriteBytes(const void* data, uint32 bytes) {
    void* queue = es2ext::renderQueue;
    char*& cursor = Field<char*>(queue, 0x420);
    std::memcpy(cursor, data, bytes);
    cursor += bytes;
}
void QueueCommit() {
    void* queue = es2ext::renderQueue;
    if (Field<uint8>(queue, 0x3E9))
        es2ext::OS_MutexObtain(Field<void*>(queue, 0x3F0));
    int64 delta = (int64)Field<char*>(queue, 0x420) -
                  (int64)Field<char*>(queue, 0x418);
    __atomic_fetch_add(&Field<int64>(queue, 0x418), delta,
                       __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, 0x3E9))
        es2ext::OS_MutexRelease(Field<void*>(queue, 0x3F0));
    if (!Field<uint8>(queue, 0x3E8))
        es2ext::renderQueue->Process();
    if (Field<char*>(queue, 0x418) + 0x400 >
        Field<char*>(queue, 0x400))
        es2ext::renderQueue->Flush();
}
// Opens the {17, this, ...} block shared by Select and
// SetBonesConstant.
void QueueBeginShader(ES2Shader* shader) {
    Field<int32>(es2ext::renderQueue, 0x428) = 17;
    QueueWriteInt(17);
    QueueWritePtr(shader);
}

// OutputShaderCode (0x26159C), inlined at every call site in
// this TU: dumps the source one statement per OS_DebugOut
// call, prefixing four spaces while inside braces (the
// closing-brace statement itself is not indented). The
// 512-byte line buffer is unchecked (quirk kept).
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
        es2ext::OS_DebugOut(line);
        start = scan;
    }
}
} // namespace

ES2AttributeVectorBinding ES2Shader::aBindings[1];
ES2Shader* ES2Shader::activeShader;

// 0x263350 (weak in the original: defined in RQES2.h).
// TERAMATI: bonesLocation = -1, pixelShader = vertexShader =
// fullProgram = 0 (0x2635CC mov w9,#-1 zero-extends, then
// str x9,[x0,#0x3D8] writes bonesLocation=-1 and
// pixelShader=0 in one store); ownsPixelShader,
// ownsVertexShader and
// flags are NOT initialised (quirk kept — Build sets the owns
// flags before the dtor can read them on the normal path).
__attribute__((weak)) ES2Shader::ES2Shader()
    : bonesLocation(-1), pixelShader(0),
      vertexShader(0), fullProgram(0) {}

// 0x261B6C (D1/D2) + 0x261BE8 (D0, compiler-generated
// operator delete tail). No RQ_CheckThread here (quirk:
// SetActive/InitializeAfterCompile do check).
ES2Shader::~ES2Shader() {
    if (activeShader == this) {
        activeShader = nullptr;
        glUseProgram(0);
    }
    glDeleteProgram(fullProgram);
    if (ownsPixelShader)
        glDeleteShader(pixelShader);
    if (ownsVertexShader)
        glDeleteShader(vertexShader);
}

// 0x2616A0. On failure dumps the source via OutputShaderCode
// and fetches the info log into the same buffer — which is
// then never printed (quirk kept). `type` and `this` unused.
bool ES2Shader::CheckCompile(uint32 shader, uint32 /*type*/,
                             const char* source) {
    int32 status = 0;
    glGetShaderiv(shader, 0x8B81 /*GL_COMPILE_STATUS*/, &status);
    if (status)
        return true;
    OutputShaderCode(source);
    char log[512];
    int32 length;
    glGetShaderInfoLog(shader, 512, &length, log);
    return false;
}

// 0x261B24.
void ES2Shader::SetActive() {
    es2ext::RQ_CheckThread();
    if (activeShader != this) {
        activeShader = this;
        glUseProgram(fullProgram);
    }
}

// 0x2617E4. Binding Setup is inlined as a bare uniformID
// store: isDirty is NOT touched (quirk kept — it stays true
// from the ctor until the first Select). Order TERAMATI:
// Diffuse/EnvMap sampler units first, then matrices, then
// vectors with WaterSpecs (vBindings[23]) set up between
// FogColor and ContrastMult.
void ES2Shader::InitializeAfterCompile() {
    SetActive();
    int32 diffuse = glGetUniformLocation(fullProgram, "Diffuse");
    if (diffuse != -1)
        glUniform1i(diffuse, 0);
    int32 envMap = glGetUniformLocation(fullProgram, "EnvMap");
    if (envMap != -1)
        glUniform1i(envMap, 1);
    mBindings[SCM_ProjectionMatrix].uniformID =
        glGetUniformLocation(fullProgram, "ProjMatrix");
    mBindings[SCM_ViewMatrix].uniformID =
        glGetUniformLocation(fullProgram, "ViewMatrix");
    mBindings[SCM_ObjectMatrix].uniformID =
        glGetUniformLocation(fullProgram, "ObjMatrix");
    mBindings[SCM_NormalMatrix].uniformID =
        glGetUniformLocation(fullProgram, "NormalMatrix");
    static const char* const vectorNames[SCV_MAX] = {
        "AmbientLightColor",   "DirLightDiffuseColor",
        "DirLightDirection",   "DirBackLightDirection",
        "DirLight2DiffuseColor", "DirLight2Direction",
        "DirLight3DiffuseColor", "DirLight3Direction",
        "MaterialEmissive",    "MaterialAmbient",
        "MaterialDiffuse",     "EnvMapCoefficient",
        "CameraPosition",      "FogDistances",
        "FogColor",            "ContrastMult",
        "ContrastAdd",         "DetailTiling",
        "AlphaModulate",       "ColorInterp",
        "RedGrade",            "GreenGrade",
        "BlueGrade",           "WaterSpecs",
    };
    // Setup order: 0..14, 23, 15..22 (TERAMATI).
    for (int32 i = 0; i < SCV_MAX; i++) {
        int32 id = i < 15 ? i : (i == 15 ? SCV_WaterSpecs : i - 1);
        vBindings[id].uniformID =
            glGetUniformLocation(fullProgram, vectorNames[id]);
    }
    bonesLocation = glGetUniformLocation(fullProgram, "Bones");
}

namespace {
// One half of Build: reuse a cached compiled shader with the
// same source hash, else compile and cache it. The hash is
// recomputed after compiling (TERAMATI). GetCompiledShader-
// WithCode (0x261548) is inlined here as the search loop.
bool BuildShaderHalf(ES2Shader* self,
                     TDBArray<RQCompiledShader>& cache,
                     const char* source, uint32 type,
                     uint32& shader, bool& owns) {
    uint32 hash = es2ext::HashString(source);
    for (uint32 i = 0; i < cache.numEntries; i++) {
        if (cache.dataPtr[i].hash == hash) {
            owns = false;
            shader = cache.dataPtr[i].shader;
            return true;
        }
    }
    shader = glCreateShader(type);
    owns = true;
    int32 length = (int32)std::strlen(source);
    glShaderSource(shader, 1, &source, &length);
    glCompileShader(shader);
    if (!self->CheckCompile(shader, type, source))
        return false;
    RQCompiledShader entry = {es2ext::HashString(source), shader};
    cache.Add(entry);
    return true;
}
} // namespace

// 0x261C60. Pixel half first, then vertex. A compile failure
// returns false immediately with no cleanup (quirk kept); a
// link failure dumps both sources but still runs
// InitializeAfterCompile and returns true (quirk kept).
bool ES2Shader::Build(const char* pixelSource,
                      const char* vertexSource) {
    fullProgram = glCreateProgram();
    if (!BuildShaderHalf(this, pixelShaders, pixelSource,
                         0x8B30 /*GL_FRAGMENT_SHADER*/,
                         pixelShader, ownsPixelShader))
        return false;
    if (!BuildShaderHalf(this, vertexShaders, vertexSource,
                         0x8B31 /*GL_VERTEX_SHADER*/,
                         vertexShader, ownsVertexShader))
        return false;
    glAttachShader(fullProgram, vertexShader);
    glAttachShader(fullProgram, pixelShader);
    static const char* const attribNames[7] = {
        "Position", "TexCoord0", "Normal",    "GlobalColor",
        "BoneWeight", "BoneIndices", "Color2",
    };
    for (uint32 i = 0; i < 7; i++)
        glBindAttribLocation(fullProgram, i, attribNames[i]);
    glLinkProgram(fullProgram);
    int32 linked = 0;
    glGetProgramiv(fullProgram, 0x8B82 /*GL_LINK_STATUS*/,
                   &linked);
    if (!linked) {
        OutputShaderCode(pixelSource);
        OutputShaderCode(vertexSource);
    }
    InitializeAfterCompile();
    return true;
}

// 0x262178. numVals outside 1..4 is a no-op (numVals not even
// stored). Otherwise numVals is always stored; the value is
// copied and isDirty set only when a compared component
// differs (float equality, so NaN always counts as changed).
// No bounds check on id (quirk kept).
void ES2Shader::SetVectorConstant(RQShaderVectorConstantID id,
                                  const float* data,
                                  int32 numVals) {
    if (numVals < 1 || numVals > 4)
        return;
    ES2VectorBinding& binding = vBindings[id];
    binding.numVals = (uint32)numVals;
    bool changed = false;
    for (int32 i = 0; i < numVals; i++)
        if (data[i] != binding.value.arr[i])
            changed = true;
    if (!changed)
        return;
    for (int32 i = 0; i < numVals; i++)
        binding.value.arr[i] = data[i];
    binding.isDirty = true;
}

// 0x26236C. On change copies all 16 floats and sets both the
// binding isDirty and the matrix dirty flag. No bounds check
// on id (quirk kept).
void ES2Shader::SetMatrixConstant(RQShaderMatrixConstantID id,
                                  const float* data) {
    ES2MatrixBinding& binding = mBindings[id];
    if (*(const RQMatrix*)data != binding.value) {
        std::memcpy(binding.value.arr, data, sizeof(float) * 16);
        binding.value.dirty = true;
        binding.isDirty = true;
    }
}

// 0x262350. Writes the shared static aBindings[0]; `this` is
// unused (quirk kept — every shader shares the colour).
void ES2Shader::SetColorAttribute(const float* data) {
    aBindings[0].value = *(const RQVector*)data;
    aBindings[0].isDirty = true;
}

// 0x2623F0. Enqueues {17, this, 6, numBones, aligned bone
// matrices (16 bytes each), 8} for the select handler.
void ES2Shader::SetBonesConstant(int32 numBones,
                                 const float* data) {
    QueueReserve((uint32)numBones * 16 + 0x40);
    QueueBeginShader(this);
    QueueWriteInt(6);
    QueueWriteInt(numBones);
    QueueAlign8();
    QueueWriteBytes(data, (uint32)numBones * 16);
    QueueWriteInt(8);
    QueueCommit();
}

// 0x262590. Enqueues {17, this, vector applies, matrix
// applies (44 for SCM 0..2, 33 for the normal matrix),
// colour attribute, 8}. A dirty matrix whose uniformID is
// -1 stays dirty (quirk kept, same shape as Apply).
void ES2Shader::Select() {
    QueueReserve(0x400);
    QueueBeginShader(this);
    for (uint32 i = 0; i < SCV_MAX; i++)
        vBindings[i].Apply(i);
    for (int32 i = 0; i < SCM_MAX; i++) {
        ES2MatrixBinding& binding = mBindings[i];
        if (!binding.isDirty || binding.uniformID == -1)
            continue;
        QueueWriteInt(i == SCM_NormalMatrix ? 4 : 5);
        QueueWriteInt(i);
        QueueAlign8();
        QueueWriteBytes(binding.value.arr, sizeof(float) * 16);
        binding.isDirty = false;
    }
    if (aBindings[0].isDirty) {
        QueueWriteInt(7);
        QueueWriteInt(0);
        QueueAlign8();
        QueueWriteBytes(aBindings[0].value.arr, sizeof(float) * 4);
        aBindings[0].isDirty = false;
    }
    QueueWriteInt(8);
    QueueCommit();
}
