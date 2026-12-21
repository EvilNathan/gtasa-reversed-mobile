// Host tests for L30 nv_libs (22 functions). Externals stubbed
// here only. Reversed != verified: pins disassembly behaviour.
#undef NDEBUG
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "library/nv_libs/L30NvMisc.h"

// Storage tunggal asli s_vm (batch27): definisi di L30,
// L28 JNI_OnLoad menulis storage yang sama.
extern JavaVM* s_vm asm("_ZL4s_vm");

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(float a, float b) { return a - b < 1e-6f && b - a < 1e-6f; }

// ---- log stub ----
std::vector<std::string> g_logs;
} // namespace
extern "C" int __android_log_print(int, const char* tag, const char* fmt,
                                   ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    g_logs.push_back(std::string(tag) + "|" + buf);
    return 0;
}
namespace {
bool LogContains(const char* needle) {
    for (auto& s : g_logs)
        if (s.find(needle) != std::string::npos)
            return true;
    return false;
}

// ---- fake JNI ----
JNINativeInterface_ g_envTable{};
JNIInvokeInterface_ g_vmTable{};
_JNIEnv g_env{&g_envTable};
_JavaVM g_vm{&g_vmTable};
int g_attachCalls = 0;
int g_detachCalls = 0;
int g_attachRc = 0;
std::vector<std::string> g_findClass;
std::vector<std::string> g_methodIds; // "name sig"
struct FakeObj : _jstring {
    std::string str;
};
FakeObj g_instanceObj;
FakeObj g_threadObj;
_jclass g_fakeClass;
std::vector<FakeObj*> g_jstrings;
jstring MakeJString(const char* s) {
    auto* o = new FakeObj();
    o->str = s ? s : "";
    g_jstrings.push_back(o);
    return o;
}
std::string JStr(jobject o) {
    return o ? static_cast<FakeObj*>(o)->str : std::string("<null>");
}
// method ids are small integers cast to pointers
jmethodID Mid(int n) { return reinterpret_cast<jmethodID>(intptr_t(n)); }

jclass FakeFindClass(const _JNIEnv*, const char* name) {
    g_findClass.push_back(name);
    return &g_fakeClass;
}
void FakeDeleteLocalRef(const _JNIEnv*, jobject) {}
jmethodID FakeGetMethodID(const _JNIEnv*, jclass, const char* name,
                          const char* sig) {
    g_methodIds.push_back(std::string(name) + " " + sig);
    std::string n = name;
    if (n == "hasAppLocalValue") return Mid(1);
    if (n == "getAppLocalValue") return Mid(2);
    if (n == "setAppLocalValue") return Mid(3);
    if (n == "getParameter") return Mid(4);
    if (n == "setName") return Mid(5);
    return Mid(99);
}
jmethodID FakeGetStaticMethodID(const _JNIEnv*, jclass, const char* name,
                                const char* sig) {
    g_methodIds.push_back(std::string(name) + " " + sig);
    return std::string(name) == "getInstance" ? Mid(6) : Mid(7);
}
jstring FakeNewStringUTF(const _JNIEnv*, const char* s) {
    return MakeJString(s);
}
const char* FakeGetStringUTFChars(const _JNIEnv*, jstring s, jboolean*) {
    return static_cast<FakeObj*>(s)->str.c_str();
}
void FakeReleaseStringUTFChars(const _JNIEnv*, jstring, const char*) {}
jint FakeAttach(const _JavaVM*, JNIEnv** env, void*) {
    ++g_attachCalls;
    *env = &g_env;
    return g_attachRc;
}
jint FakeDetach(const _JavaVM*) {
    ++g_detachCalls;
    return 0;
}

// Call*Method recording
std::string g_lastSetName;
std::string g_lastSetKey, g_lastSetValue;
bool g_hasValue = true;
} // namespace

jobject _JNIEnv::CallObjectMethod(jobject, jmethodID mid, ...) {
    va_list ap;
    va_start(ap, mid);
    jobject arg = va_arg(ap, jobject);
    va_end(ap);
    std::string key = JStr(arg);
    if (mid == Mid(2)) { // getAppLocalValue
        if (key == "STORAGE_ROOT") return MakeJString("/root");
        if (key == "STORAGE_ROOT_BASE") return MakeJString("/base");
        if (key == "missing") return nullptr;
        return MakeJString("value-of-xyz-long");
    }
    if (mid == Mid(4)) return MakeJString("param!");
    return nullptr;
}
jboolean _JNIEnv::CallBooleanMethod(jobject, jmethodID, ...) {
    return g_hasValue ? 1 : 0;
}
void _JNIEnv::CallVoidMethod(jobject, jmethodID mid, ...) {
    va_list ap;
    va_start(ap, mid);
    jobject a = va_arg(ap, jobject);
    jobject b = va_arg(ap, jobject);
    va_end(ap);
    if (mid == Mid(5)) g_lastSetName = JStr(a);
    if (mid == Mid(3)) {
        g_lastSetKey = JStr(a);
        g_lastSetValue = JStr(b);
    }
}
jobject _JNIEnv::CallStaticObjectMethod(jclass, jmethodID mid, ...) {
    return mid == Mid(6) ? static_cast<jobject>(&g_instanceObj)
                         : static_cast<jobject>(&g_threadObj);
}

// ---- GL stubs ----
namespace {
struct GlCall {
    std::string name;
    long a, b, c, d;
    float f;
    std::string s;
};
std::vector<GlCall> g_gl;
unsigned int g_glErrorQueue[4] = {0, 0, 0, 0};
int g_glErrorIdx = 0;
int g_shaderInfoLen = 0;
int g_programInfoLen = 0;
int CountGl(const char* n) {
    int c = 0;
    for (auto& g : g_gl)
        if (g.name == n) ++c;
    return c;
}
} // namespace
extern "C" {
unsigned int glGetError() {
    g_gl.push_back({"glGetError", 0, 0, 0, 0, 0, ""});
    return g_glErrorQueue[g_glErrorIdx < 3 ? g_glErrorIdx++ : 3];
}
void glGenTextures(int, unsigned int* t) { *t = 42; }
void glBindTexture(unsigned int target, unsigned int tex) {
    g_gl.push_back({"glBindTexture", (long)target, (long)tex, 0, 0, 0, ""});
}
void glCompressedTexImage2D(unsigned int target, int level, int fmt,
                            int w, int h, int, int size, const void*) {
    g_gl.push_back({"glCompressedTexImage2D", (long)target, level, w, h,
                    (float)size, std::to_string(fmt)});
}
void glTexImage2D(unsigned int target, int level, int fmt, int w, int h,
                  int, unsigned int format, unsigned int type,
                  const void*) {
    g_gl.push_back({"glTexImage2D", (long)target, level, w, h, 0,
                    std::to_string(fmt) + "/" + std::to_string(format) +
                        "/" + std::to_string(type)});
}
void glTexParameterf(unsigned int target, unsigned int pname, float p) {
    g_gl.push_back(
        {"glTexParameterf", (long)target, (long)pname, 0, 0, p, ""});
}
const unsigned char* glGetString(unsigned int) {
    return reinterpret_cast<const unsigned char*>("OpenGL ES 3.0");
}
unsigned int glCreateShader(unsigned int type) {
    g_gl.push_back({"glCreateShader", (long)type, 0, 0, 0, 0, ""});
    return type == 0x8B31 ? 11 : 12;
}
unsigned int glCreateProgram() { return 13; }
void glAttachShader(unsigned int p, unsigned int s) {
    g_gl.push_back({"glAttachShader", (long)p, (long)s, 0, 0, 0, ""});
}
void glShaderSource(unsigned int shader, int count,
                    const char* const* src, const int* len) {
    std::string joined;
    for (int i = 0; i < count; ++i)
        joined += std::string(src[i], len[i]) + "|";
    g_gl.push_back(
        {"glShaderSource", (long)shader, count, 0, 0, 0, joined});
}
void glCompileShader(unsigned int s) {
    g_gl.push_back({"glCompileShader", (long)s, 0, 0, 0, 0, ""});
}
void glGetShaderiv(unsigned int, unsigned int, int* p) {
    *p = g_shaderInfoLen;
}
void glGetShaderInfoLog(unsigned int, int, int*, char* log) {
    std::strcpy(log, "shader log");
}
void glLinkProgram(unsigned int p) {
    g_gl.push_back({"glLinkProgram", (long)p, 0, 0, 0, 0, ""});
}
void glGetProgramiv(unsigned int, unsigned int, int* p) {
    *p = g_programInfoLen;
}
void glGetProgramInfoLog(unsigned int, int, int*, char* log) {
    std::strcpy(log, "program log");
}
int glGetAttribLocation(unsigned int, const char* name) {
    g_gl.push_back({"glGetAttribLocation", 0, 0, 0, 0, 0, name});
    return 7;
}
void glVertexAttribPointer(unsigned int i, int size, unsigned int type,
                           unsigned char norm, int stride, const void*) {
    g_gl.push_back({"glVertexAttribPointer", (long)i, size, (long)type,
                    stride, (float)norm, ""});
}
void glEnableVertexAttribArray(unsigned int i) {
    g_gl.push_back({"glEnableVertexAttribArray", (long)i, 0, 0, 0, 0, ""});
}
} // extern "C"

// ---- file / asset / DDS externals ----
namespace {
std::string g_lastNvFOpenMode, g_lastNvFOpenPath;
bool g_assetMode = false;
struct FakeAsset {
    std::string data;
    int64_t remaining;
};
FakeAsset g_asset{"asset-data!", 11};
int g_assetCloseCalls = 0;
NVHHDDSImage* g_ddsLoadResult = nullptr;
int g_ddsLoadFlip = -1;
std::string g_nvLogError;
void FakeNvLogError(const char* a, const char* b) {
    g_nvLogError = std::string(a) + "|" + b;
}
} // namespace
void (*NVLogError)(const char*, const char*) = FakeNvLogError;

NvFile* NvFOpen(const char* mode, const char* path, bool, bool) {
    g_lastNvFOpenMode = mode;
    g_lastNvFOpenPath = path;
    auto* f = static_cast<NvFile*>(std::malloc(sizeof(NvFile)));
    std::string p = path;
    if (g_assetMode) {
        f->type = 2;
        f->handle = &g_asset;
    } else {
        f->type = 1;
        // shader files: synthesize via tmpfile
        FILE* fp = std::tmpfile();
        std::string content = "file:" + p;
        std::fwrite(content.data(), 1, content.size(), fp);
        std::rewind(fp);
        f->handle = fp;
    }
    return f;
}
extern "C" {
int64_t AAsset_getLength(AAsset* a) {
    return (int64_t)reinterpret_cast<FakeAsset*>(a)->data.size();
}
int64_t AAsset_getRemainingLength(AAsset* a) {
    return reinterpret_cast<FakeAsset*>(a)->remaining;
}
int AAsset_read(AAsset* a, void* buf, size_t count) {
    auto* fa = reinterpret_cast<FakeAsset*>(a);
    std::memcpy(buf, fa->data.data(), count);
    return (int)count;
}
void AAsset_close(AAsset*) { ++g_assetCloseCalls; }
}
NVHHDDSImage* NVHHDDSLoad(const char*, int flip) {
    g_ddsLoadFlip = flip;
    return g_ddsLoadResult;
}

namespace {
void* ThreadFunc(void* data) {
    *static_cast<int*>(data) = 123;
    return reinterpret_cast<void*>(intptr_t(55));
}
} // namespace

int main() {
    // NvRandf: Lehmer seed 1 -> 16807, then 16807^2 mod (2^31-1)
    float r1 = NvRandf();
    CHECK(Near(r1, (float)(16807.0 / 2147483647.0)));
    double seed2 = 16807.0 * 16807.0;
    seed2 -= (int)(seed2 / 2147483647.0) * 2147483647.0;
    CHECK(Near(NvRandf(), (float)(seed2 / 2147483647.0)));
    // NvClockDiffInSecs
    CHECK(Near(NvClockDiffInSecs(3000000000LL, 1000000000LL), 2.0f));
    CHECK(Near(NvClockDiffInSecs(0, 500000000LL), -0.5f));
    nv_shader_init();
    nv_flush_tracked_attribs();

    // JNI env: no VM yet
    CHECK(NVThreadGetCurrentJNIEnv() == nullptr);
    CHECK(LogContains("Error - could not find JVM!"));
    // fake tables
    g_envTable.slots[6] = (void*)&FakeFindClass;
    g_envTable.slots[23] = (void*)&FakeDeleteLocalRef;
    g_envTable.slots[33] = (void*)&FakeGetMethodID;
    g_envTable.slots[113] = (void*)&FakeGetStaticMethodID;
    g_envTable.slots[167] = (void*)&FakeNewStringUTF;
    g_envTable.slots[169] = (void*)&FakeGetStringUTFChars;
    g_envTable.slots[170] = (void*)&FakeReleaseStringUTFChars;
    g_vmTable.slots[4] = (void*)&FakeAttach;
    g_vmTable.slots[5] = (void*)&FakeDetach;
    NVThreadInit(&g_vm);
    CHECK(s_vm == &g_vm);
    CHECK(NVThreadGetCurrentJNIEnv() == &g_env);
    CHECK(g_attachCalls == 1);
    CHECK(LogContains("AttachCurrentThread: 0,"));
    CHECK(NVThreadGetCurrentJNIEnv() == &g_env);
    CHECK(g_attachCalls == 1); // cached in TLS

    // NvUtilInit + getters/setters
    NvUtilInit();
    CHECK(g_findClass.back() == "com/nvidia/devtech/NvUtil");
    CHECK(std::string(StorageRootBuffer) == "/root");
    CHECK(std::string(StorageBaseRootBuffer) == "/base");
    CHECK(LogContains("Storage root is /root"));
    char buf[64];
    NvUtilGetLocalAppValue(buf, sizeof(buf), "key");
    CHECK(std::string(buf) == "value-of-xyz-long");
    NvUtilGetLocalAppValue(buf, 6, "key"); // truncates to len-1
    CHECK(std::string(buf) == "value");
    NvUtilGetLocalAppValue(buf, sizeof(buf), "missing");
    CHECK(std::string(buf).empty());
    NvUtilGetParameter(buf, sizeof(buf), "p");
    CHECK(std::string(buf) == "param!");
    g_hasValue = true;
    CHECK(NvUtilHasLocalAppValue("k") == true);
    g_hasValue = false;
    CHECK(NvUtilHasLocalAppValue("k") == false);
    NvUtilSetLocalAppValue("k1", "v1");
    CHECK(g_lastSetKey == "k1" && g_lastSetValue == "v1");

    // Spawn: null func, named thread, empty name
    long tid = 0;
    CHECK(NVThreadSpawnJNIThread(&tid, nullptr, "x", nullptr, nullptr) ==
          -1);
    int data = 0;
    int detachBefore = g_detachCalls;
    CHECK(NVThreadSpawnJNIThread(&tid, nullptr, "worker", ThreadFunc,
                                 &data) == 0);
    void* ret = nullptr;
    pthread_join((pthread_t)tid, &ret);
    CHECK(data == 123);
    CHECK(ret == reinterpret_cast<void*>(intptr_t(55)));
    CHECK(g_lastSetName == "worker");
    CHECK(g_detachCalls == detachBefore + 1);
    g_lastSetName.clear();
    CHECK(NVThreadSpawnJNIThread(&tid, nullptr, "", ThreadFunc, &data) ==
          0);
    pthread_join((pthread_t)tid, &ret);
    CHECK(g_lastSetName.empty());
    CHECK(NVThreadSleep(1) == 1);
    CHECK(NVThreadSleep(0) == 1);

    // load_file FILE branch
    g_assetMode = false;
    char* content = load_file("shader.vert");
    CHECK(g_lastNvFOpenMode.empty()); // TERAMATI quirk
    CHECK(std::string(content) == "file:shader.vert");
    delete[] content;
    // load_file asset branch (remaining == length)
    g_assetMode = true;
    g_asset.remaining = 11;
    content = load_file("a.bin");
    CHECK(std::string(content) == "asset-data!");
    CHECK(g_assetCloseCalls == 1);
    delete[] content;
    g_assetMode = false;

    // nv_load_program file-only
    g_gl.clear();
    g_shaderInfoLen = 12;
    g_programInfoLen = 13;
    unsigned int prog = nv_load_program("base", nullptr);
    CHECK(prog == 13);
    CHECK(CountGl("glAttachShader") == 2);
    CHECK(g_gl[0].name == "glCreateShader" && g_gl[0].a == 0x8B31);
    CHECK(g_gl[1].name == "glCreateShader" && g_gl[1].a == 0x8B30);
    bool sawVert = false, sawFrag = false;
    for (auto& g : g_gl) {
        if (g.name == "glShaderSource" && g.a == 11)
            sawVert = g.s == "file:base.vert|";
        if (g.name == "glShaderSource" && g.a == 12)
            sawFrag = g.s == "file:base.frag|";
    }
    CHECK(sawVert && sawFrag);
    CHECK(LogContains("shader_debug: shader log"));
    CHECK(LogContains("shader_debug: program log"));
    CHECK(LogContains("gl version: OpenGL ES 3.0"));
    // both string + file: fragment sources = [string, fragFile]
    g_gl.clear();
    g_shaderInfoLen = 0;
    g_programInfoLen = 0;
    prog = nv_load_program("base", "void main(){}");
    CHECK(prog == 13);
    bool fragTwo = false, vertTwo = false;
    for (auto& g : g_gl) {
        if (g.name == "glShaderSource" && g.a == 11)
            vertTwo = g.b == 2 && g.s == "void main(){}|file:base.vert|";
        if (g.name == "glShaderSource" && g.a == 12)
            fragTwo = g.b == 2 && g.s == "void main(){}|file:base.frag|";
    }
    CHECK(vertTwo && fragTwo);
    // neither: returns 0 after creating/attaching
    CHECK(nv_load_program(nullptr, nullptr) == 0);

    // attribs
    g_gl.clear();
    int dummy = 0;
    nv_set_attrib_by_name(13, "pos", 3, 0x1406, 1, 12, &dummy);
    CHECK(g_gl.size() == 3);
    CHECK(g_gl[1].name == "glVertexAttribPointer" && g_gl[1].a == 7 &&
          g_gl[1].b == 3 && g_gl[1].d == 12);
    CHECK(g_gl[2].name == "glEnableVertexAttribArray" && g_gl[2].a == 7);
    g_gl.clear();
    nv_set_attrib_by_index(2, 4, 0x1406, 0, 16, &dummy);
    CHECK(g_gl.size() == 2 && g_gl[0].a == 2 && g_gl[1].a == 2);

    // DDS 2D uncompressed with mips: level1 plain >>1 (4,2)->(2,1)
    // (TERAMATI log batch40 trio tex mips, bukan (dim>>1)+1)
    static NVHHDDSImage img{};
    img.width = 4;
    img.height = 2;
    img.componentFormat = 0x1401;
    img.compressed = 0;
    img.numMipmaps = 2;
    img.cubemap = 0;
    img.format = 0x1908;
    img.alpha = 1;
    char pixels[64] = {};
    img.data[0] = pixels;
    img.data[1] = pixels;
    g_gl.clear();
    g_glErrorIdx = 0;
    int w = 0, h = 0;
    unsigned char alpha = 0, cube = 9;
    unsigned int tex =
        NvCreateTextureFromHHDDSImage(img, 1, &w, &h, &alpha, &cube);
    CHECK(tex == 42 && w == 4 && h == 2 && alpha == 1 && cube == 0);
    std::vector<GlCall> uploads, params;
    for (auto& g : g_gl) {
        if (g.name == "glTexImage2D") uploads.push_back(g);
        if (g.name == "glTexParameterf") params.push_back(g);
    }
    CHECK(uploads.size() == 2);
    CHECK(uploads[0].a == 0x0DE1 && uploads[0].b == 0 &&
          uploads[0].c == 4 && uploads[0].d == 2);
    CHECK(uploads[1].b == 1 && uploads[1].c == 2 && uploads[1].d == 1);
    CHECK(params.size() == 4);
    // TERAMATI disasm orig 0x32BD94: paramTarget 2D stays 2D,
    // non-2D becomes GL_TEXTURE_CUBE_MAP (batch37 correction)
    CHECK(params[0].a == 0x0DE1 && params[0].b == 0x2801 &&
          params[0].f == 9985.0f);
    CHECK(params[1].f == 9729.0f && params[2].f == 33071.0f);
    // non-pow2: single level, linear filter
    img.width = 3;
    g_gl.clear();
    NvCreateTextureFromHHDDSImage(img, 1, nullptr, nullptr, nullptr,
                                  nullptr);
    CHECK(CountGl("glTexImage2D") == 1);
    for (auto& g : g_gl)
        if (g.name == "glTexParameterf" && g.b == 0x2801)
            CHECK(g.f == 9729.0f);
    // cubemap compressed: face order + stride numMipmaps+1
    static NVHHDDSImage cubeImg{};
    cubeImg.width = 4;
    cubeImg.height = 4;
    cubeImg.compressed = 1;
    cubeImg.numMipmaps = 1;
    cubeImg.cubemap = 1;
    cubeImg.format = 0x83F1;
    for (int i = 0; i < 16; ++i) {
        cubeImg.data[i] = pixels;
        cubeImg.size[i] = 100 + i;
    }
    g_gl.clear();
    cube = 0;
    NvCreateTextureFromHHDDSImage(cubeImg, 0, &w, &h, &alpha, &cube);
    CHECK(cube == 1 && alpha == 0);
    std::vector<long> faces;
    std::vector<float> sizes;
    for (auto& g : g_gl)
        if (g.name == "glCompressedTexImage2D") {
            faces.push_back(g.a);
            sizes.push_back(g.f);
        }
    CHECK(faces.size() == 6);
    CHECK(faces[0] == 0x8516 && faces[1] == 0x8515 &&
          faces[2] == 0x8517 && faces[5] == 0x851A);
    // stride 2: data indices 0,2,4,6,8,10 -> sizes 100,102,...
    CHECK(sizes[0] == 100 && sizes[1] == 102 && sizes[5] == 110);

    // DDSEx: load failure, success + GL error log
    g_ddsLoadResult = nullptr;
    CHECK(NvCreateTextureFromDDSEx("x.dds", 1, 0, &w, &h, &alpha,
                                   &cube) == 0);
    CHECK(g_ddsLoadFlip == 1);
    auto* heapImg = new NVHHDDSImage{};
    heapImg->width = 2;
    heapImg->height = 2;
    heapImg->format = 0x1908;
    heapImg->componentFormat = 0x1401;
    heapImg->dataBlock = new char[16];
    heapImg->data[0] = heapImg->dataBlock;
    g_ddsLoadResult = heapImg;
    g_glErrorQueue[0] = 0;
    g_glErrorQueue[1] = 0x0502;
    g_glErrorIdx = 0;
    g_nvLogError.clear();
    tex = NvCreateTextureFromDDSEx("x.dds", 0, 0, &w, &h, &alpha, &cube);
    CHECK(tex == 42 && w == 2 && h == 2);
    CHECK(g_nvLogError == "NvCreateTextureFromDDSEx error|");
    g_glErrorQueue[1] = 0;

    if (g_failures == 0)
        std::printf("ALL PASS\n");
    return g_failures ? 1 : 0;
}
