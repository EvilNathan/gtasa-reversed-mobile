// L30 nv_libs: nv_shader/nv_util/nv_thread/nv_images/nv_math
// (22 functions) reversed from libGTASA.so arm64
// (SHA-256 ab39a4ce...073355). Status: reversed, NOT verified.
// Minimal JNI/GL surface declared locally (no jni.h/GLES headers
// on host); vtable slot indices are TERAMATI from the
// disassembly offsets/8: FindClass 6, DeleteLocalRef 23,
// GetMethodID 33, GetStaticMethodID 113, NewStringUTF 167,
// GetStringUTFChars 169, ReleaseStringUTFChars 170;
// JavaVM AttachCurrentThread 4, DetachCurrentThread 5.
#pragma once

#include <cstddef>
#include <cstdint>
#include <pthread.h>

// --- minimal JNI types (names must mangle as in the binary) ---
struct _jobject {};
struct _jclass : _jobject {};
struct _jstring : _jobject {};
struct _jmethodID {};
using jobject = _jobject*;
using jclass = _jclass*;
using jstring = _jstring*;
using jmethodID = _jmethodID*;
using jboolean = unsigned char;
using jint = int;

struct JNINativeInterface_ {
    void* slots[234];
};
struct JNIInvokeInterface_ {
    void* slots[8];
};

struct _JNIEnv {
    const JNINativeInterface_* functions;

    jclass FindClass(const char* name) const {
        using Fn = jclass (*)(const _JNIEnv*, const char*);
        return reinterpret_cast<Fn>(functions->slots[6])(this, name);
    }
    void DeleteLocalRef(jobject obj) const {
        using Fn = void (*)(const _JNIEnv*, jobject);
        reinterpret_cast<Fn>(functions->slots[23])(this, obj);
    }
    jmethodID GetMethodID(jclass cls, const char* name,
                          const char* sig) const {
        using Fn = jmethodID (*)(const _JNIEnv*, jclass, const char*,
                                 const char*);
        return reinterpret_cast<Fn>(functions->slots[33])(this, cls, name,
                                                          sig);
    }
    jmethodID GetStaticMethodID(jclass cls, const char* name,
                                const char* sig) const {
        using Fn = jmethodID (*)(const _JNIEnv*, jclass, const char*,
                                 const char*);
        return reinterpret_cast<Fn>(functions->slots[113])(this, cls, name,
                                                           sig);
    }
    jstring NewStringUTF(const char* str) const {
        using Fn = jstring (*)(const _JNIEnv*, const char*);
        return reinterpret_cast<Fn>(functions->slots[167])(this, str);
    }
    const char* GetStringUTFChars(jstring str, jboolean* isCopy) const {
        using Fn = const char* (*)(const _JNIEnv*, jstring, jboolean*);
        return reinterpret_cast<Fn>(functions->slots[169])(this, str,
                                                           isCopy);
    }
    void ReleaseStringUTFChars(jstring str, const char* chars) const {
        using Fn = void (*)(const _JNIEnv*, jstring, const char*);
        reinterpret_cast<Fn>(functions->slots[170])(this, str, chars);
    }
    // Defined in another TU of the binary (jni.h C++ wrappers);
    // declared only here, stubbed in tests.
    jobject CallObjectMethod(jobject obj, jmethodID mid, ...);
    jboolean CallBooleanMethod(jobject obj, jmethodID mid, ...);
    void CallVoidMethod(jobject obj, jmethodID mid, ...);
    jobject CallStaticObjectMethod(jclass cls, jmethodID mid, ...);
};
using JNIEnv = _JNIEnv;

struct _JavaVM {
    const JNIInvokeInterface_* functions;
    jint AttachCurrentThread(JNIEnv** env, void* args) const {
        using Fn = jint (*)(const _JavaVM*, JNIEnv**, void*);
        return reinterpret_cast<Fn>(functions->slots[4])(this, env, args);
    }
    jint DetachCurrentThread() const {
        using Fn = jint (*)(const _JavaVM*);
        return reinterpret_cast<Fn>(functions->slots[5])(this);
    }
};
using JavaVM = _JavaVM;

// --- NVHHDDSImage layout: DWARF (nv_hhdds.h:79), size 0x7b0 ---
struct NVHHDDSImage {
    int32_t width;           // 0x00
    int32_t height;          // 0x04
    int32_t components;      // 0x08
    int32_t componentFormat; // 0x0c
    int32_t bytesPerPixel;   // 0x10
    int32_t compressed;      // 0x14
    int32_t numMipmaps;      // 0x18
    int32_t cubemap;         // 0x1c
    int32_t format;          // 0x20
    int32_t alpha;           // 0x24
    void* dataBlock;         // 0x28
    void* data[96];          // 0x30
    int32_t size[96];        // 0x330
    int32_t mipwidth[96];    // 0x4b0
    int32_t mipheight[96];   // 0x630
};
static_assert(sizeof(NVHHDDSImage) == 0x7b0, "NVHHDDSImage size");
static_assert(offsetof(NVHHDDSImage, data) == 0x30, "data offset");
static_assert(offsetof(NVHHDDSImage, size) == 0x330, "size offset");

// --- externals (other chunks / platform) ---
struct NvFile { // INFERENSI from load_file: {int type; void* handle}
    int type;   // 1 = FILE*, else AAsset*
    void* handle;
};
NvFile* NvFOpen(const char* mode, const char* path, bool, bool);
NVHHDDSImage* NVHHDDSLoad(const char* path, int flip);
extern void (*NVLogError)(const char*, const char*);
extern char StorageRootBuffer[512];     // symtab size 512
extern char StorageBaseRootBuffer[512]; // symtab size 512

extern "C" {
int __android_log_print(int prio, const char* tag, const char* fmt, ...);
struct AAsset;
int64_t AAsset_getLength(AAsset* asset);
int64_t AAsset_getRemainingLength(AAsset* asset);
int AAsset_read(AAsset* asset, void* buf, size_t count);
void AAsset_close(AAsset* asset);
// GLES2 subset used by this chunk
unsigned int glGetError();
void glGenTextures(int n, unsigned int* textures);
void glBindTexture(unsigned int target, unsigned int texture);
void glCompressedTexImage2D(unsigned int target, int level,
                            int internalformat, int width, int height,
                            int border, int imageSize, const void* data);
void glTexImage2D(unsigned int target, int level, int internalformat,
                  int width, int height, int border, unsigned int format,
                  unsigned int type, const void* pixels);
void glTexParameterf(unsigned int target, unsigned int pname, float param);
const unsigned char* glGetString(unsigned int name);
unsigned int glCreateShader(unsigned int type);
unsigned int glCreateProgram();
void glAttachShader(unsigned int program, unsigned int shader);
void glShaderSource(unsigned int shader, int count,
                    const char* const* string, const int* length);
void glCompileShader(unsigned int shader);
void glGetShaderiv(unsigned int shader, unsigned int pname, int* params);
void glGetShaderInfoLog(unsigned int shader, int bufSize, int* length,
                        char* infoLog);
void glLinkProgram(unsigned int program);
void glGetProgramiv(unsigned int program, unsigned int pname, int* params);
void glGetProgramInfoLog(unsigned int program, int bufSize, int* length,
                         char* infoLog);
int glGetAttribLocation(unsigned int program, const char* name);
void glVertexAttribPointer(unsigned int index, int size, unsigned int type,
                           unsigned char normalized, int stride,
                           const void* pointer);
void glEnableVertexAttribArray(unsigned int index);
}

// --- the 22 assigned functions ---
JNIEnv* NVThreadGetCurrentJNIEnv();                 // 0x31DF10
void nv_shader_init();                              // 0x31E5F0
void NvUtilInit();                                  // 0x31E5F4
int NVThreadSpawnJNIThread(long* thread,
                           const pthread_attr_t* attr, const char* name,
                           void* (*func)(void*), void* data); // 0x321D4C
void NVThreadInit(JavaVM* vm);                      // 0x3281C4
unsigned int NvCreateTextureFromDDSEx(const char* path,
                                      unsigned char flip,
                                      unsigned char genMips, int* width,
                                      int* height, unsigned char* alpha,
                                      unsigned char* cubemap); // 0x32B128
unsigned int NvCreateTextureFromHHDDSImage(const NVHHDDSImage& image,
                                           unsigned char genMips,
                                           int* width, int* height,
                                           unsigned char* alpha,
                                           unsigned char* cubemap); // 0x32BF68
float NvRandf();                                    // 0x32F200
float NvClockDiffInSecs(long long end, long long start); // 0x32F244
char* load_file(const char* path);                  // 0x3315CC
unsigned int nv_load_program(const char* file,
                             const char* vertString); // 0x33170C
void nv_set_attrib_by_name(unsigned int program, const char* name,
                           int size, unsigned int type,
                           unsigned char normalized, int stride,
                           void* pointer);          // 0x331A70
void nv_set_attrib_by_index(int index, int size, unsigned int type,
                            unsigned char normalized, int stride,
                            void* pointer);         // 0x331AD0
void nv_flush_tracked_attribs();                    // 0x331AF4
int NVThreadSleep(unsigned long ms);                // 0x332188
void NvUtilGetLocalAppValue(char* buf, int len,
                            const char* name);      // 0x33220C
bool NvUtilHasLocalAppValue(const char* name);      // 0x332308
void NvUtilSetLocalAppValue(const char* name,
                            const char* value);     // 0x332364
void NvUtilGetParameter(char* buf, int len,
                        const char* name);          // 0x3323D8
// Static in the binary (not declared here):
//   LoadTextureFromDDSData 0x32BD6C, NVThreadSpawnProc 0x332040,
//   NvUtilGetStringValue 0x332234
