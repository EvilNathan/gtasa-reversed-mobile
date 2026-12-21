// L30 nv_libs implementation. See header for provenance.
// Quirks marked TERAMATI are preserved from the disassembly.
#include "library/nv_libs/L30NvMisc.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

char StorageRootBuffer[512];
char StorageBaseRootBuffer[512];

// nv_thread s_vm: .bss 0x8BD520, SATU storage asli (TERAMATI
// ab39a4ce: symtab tunggal _ZL4s_vm 8B; hanya 4 akses di seluruh
// lib, semua ke alamat itu — JNI_OnLoad L28 str, NVThreadInit
// str, NVThreadGetCurrentJNIEnv ldr, NVThreadSpawnProc ldr).
// Definisi tunggal di sini dengan asm label asli agar L28
// mengacu storage yang sama (bukan salinan anon-namespace
// sendiri) dan adapter device-test bisa menyemai
// rev__ZL4s_vm by-name (batch27 svm-storage).
JavaVM* s_vm asm("_ZL4s_vm") = nullptr;

namespace {
// nv_thread key: .bss 0x8BD528
pthread_key_t s_envKey = 0;
// nv_util globals: 0x8BD530..0x8BD550
jmethodID s_hasMid = nullptr;
jmethodID s_getMid = nullptr;
jmethodID s_setMid = nullptr;
jmethodID s_getParameterMid = nullptr;
jobject s_nvUtilInstance = nullptr;
} // namespace

// 0x3281C4
void NVThreadInit(JavaVM* vm) { s_vm = vm; }

// 0x31DF10
JNIEnv* NVThreadGetCurrentJNIEnv() {
    JNIEnv* env = nullptr;
    if (s_envKey != 0) {
        env = static_cast<JNIEnv*>(pthread_getspecific(s_envKey));
        if (env)
            return env;
    } else {
        pthread_key_create(&s_envKey, nullptr);
    }
    if (!s_vm) {
        __android_log_print(3, "OSWrapper",
                            "Error - could not find JVM!");
        return nullptr;
    }
    jint rc = s_vm->AttachCurrentThread(&env, nullptr);
    __android_log_print(3, "OSWrapper", "AttachCurrentThread: %d, 0x%p",
                        rc, static_cast<void*>(env));
    if (rc == 0 && env) {
        pthread_setspecific(s_envKey, env);
        return env;
    }
    __android_log_print(3, "OSWrapper",
                        "Error - could not attach thread to JVM!");
    return nullptr;
}

// 0x332040 (static)
static void* NVThreadSpawnProc(void* arg) {
    struct SpawnArgs {
        void* data;
        void* (*func)(void*);
        char name[32];
    };
    auto* args = static_cast<SpawnArgs*>(arg);
    void* data = args->data;
    void* (*func)(void*) = args->func;
    // TERAMATI: result discarded; env re-fetched via getspecific.
    NVThreadGetCurrentJNIEnv();
    if (args->name[0] != '\0') {
        JNIEnv* env =
            static_cast<JNIEnv*>(pthread_getspecific(s_envKey));
        jclass threadCls = env->FindClass("java/lang/Thread");
        jmethodID currentMid = env->GetStaticMethodID(
            threadCls, "currentThread", "()Ljava/lang/Thread;");
        jmethodID setNameMid = env->GetMethodID(
            threadCls, "setName", "(Ljava/lang/String;)V");
        jobject thread =
            env->CallStaticObjectMethod(threadCls, currentMid);
        jstring jname = env->NewStringUTF(args->name);
        env->CallVoidMethod(thread, setNameMid, jname);
        env->DeleteLocalRef(jname);
    }
    std::free(args);
    void* result = func(data);
    if (s_vm)
        s_vm->DetachCurrentThread();
    return result;
}

// 0x321D4C
int NVThreadSpawnJNIThread(long* thread, const pthread_attr_t* attr,
                           const char* name, void* (*func)(void*),
                           void* data) {
    if (!func)
        return -1;
    struct SpawnArgs {
        void* data;
        void* (*func)(void*);
        char name[32];
    };
    auto* args = static_cast<SpawnArgs*>(std::malloc(0x30));
    args->data = data;
    args->func = func;
    // TERAMATI: strncpy 31 into unzeroed malloc; a >=31-char name
    // is left unterminated.
    std::strncpy(args->name, name, 31);
    int rc = pthread_create(reinterpret_cast<pthread_t*>(thread), attr,
                            NVThreadSpawnProc, args);
    if (rc != 0)
        std::free(args);
    return rc;
}

// 0x332188
int NVThreadSleep(unsigned long ms) {
    timespec req;
    req.tv_sec = static_cast<time_t>(ms / 1000);
    req.tv_nsec = static_cast<long>((ms % 1000) * 1000000UL);
    timespec rem = req;
    // TERAMATI: at most one retry with the remaining time; the
    // second result is ignored and 1 is always returned.
    if (nanosleep(&req, &rem) != 0) {
        req = rem;
        nanosleep(&req, &rem);
    }
    return 1;
}

// 0x332234 (static)
static __attribute__((used, noinline)) void NvUtilGetStringValue(
    jmethodID mid, char* buf, int len,
                                 const char* name) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jname = env->NewStringUTF(name);
    jobject result =
        env->CallObjectMethod(s_nvUtilInstance, mid, jname);
    int copyLen = 0;
    if (result) {
        const char* utf = env->GetStringUTFChars(
            static_cast<jstring>(result), nullptr);
        int strLen = static_cast<int>(std::strlen(utf));
        // TERAMATI: signed compare; len<=0 makes copyLen negative
        // and strncpy huge. No DeleteLocalRef for jname/result.
        copyLen = (strLen < len) ? strLen : len - 1;
        std::strncpy(buf, utf,
                     static_cast<size_t>(static_cast<int64_t>(copyLen)));
        env->ReleaseStringUTFChars(static_cast<jstring>(result), utf);
    }
    buf[copyLen] = '\0';
}

// 0x31E5F4
void NvUtilInit() {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jclass cls = env->FindClass("com/nvidia/devtech/NvUtil");
    s_hasMid = env->GetMethodID(cls, "hasAppLocalValue",
                                "(Ljava/lang/String;)Z");
    s_getMid = env->GetMethodID(
        cls, "getAppLocalValue", "(Ljava/lang/String;)Ljava/lang/String;");
    s_setMid = env->GetMethodID(
        cls, "setAppLocalValue",
        "(Ljava/lang/String;Ljava/lang/String;)V");
    s_getParameterMid = env->GetMethodID(
        cls, "getParameter", "(Ljava/lang/String;)Ljava/lang/String;");
    jmethodID getInstanceMid = env->GetStaticMethodID(
        cls, "getInstance", "()Lcom/nvidia/devtech/NvUtil;");
    s_nvUtilInstance = env->CallStaticObjectMethod(cls, getInstanceMid);
    NvUtilGetStringValue(s_getMid, StorageRootBuffer, 512, "STORAGE_ROOT");
    NvUtilGetStringValue(s_getMid, StorageBaseRootBuffer, 512,
                         "STORAGE_ROOT_BASE");
    __android_log_print(3, "OSWrapper", "Storage root is %s",
                        StorageRootBuffer);
}

// 0x33220C
void NvUtilGetLocalAppValue(char* buf, int len, const char* name) {
    NvUtilGetStringValue(s_getMid, buf, len, name);
}

// 0x3323D8
void NvUtilGetParameter(char* buf, int len, const char* name) {
    NvUtilGetStringValue(s_getParameterMid, buf, len, name);
}

// 0x332308
bool NvUtilHasLocalAppValue(const char* name) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jname = env->NewStringUTF(name);
    jboolean result =
        env->CallBooleanMethod(s_nvUtilInstance, s_hasMid, jname);
    return (result & 0xff) == 1;
}

// 0x332364
void NvUtilSetLocalAppValue(const char* name, const char* value) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jname = env->NewStringUTF(name);
    jstring jvalue = env->NewStringUTF(value);
    env->CallVoidMethod(s_nvUtilInstance, s_setMid, jname, jvalue);
}

// 0x32F200: Lehmer generator, seed double in .data init 1.0
float NvRandf() {
    static double seed = 1.0;
    double v = seed * 16807.0;
    int q = static_cast<int>(v / 2147483647.0);
    seed = v - static_cast<double>(q) * 2147483647.0;
    return static_cast<float>(seed * (1.0 / 2147483647.0));
}

// 0x32F244
float NvClockDiffInSecs(long long end, long long start) {
    return static_cast<float>(end - start) / 1000000000.0f;
}

// 0x31E5F0 / 0x331AF4: bare ret in the binary
void nv_shader_init() {}
void nv_flush_tracked_attribs() {}

// 0x3315CC
char* load_file(const char* path) {
    // TERAMATI: first NvFOpen arg is "" (empty string at
    // 0x756FFD), no null check on the returned handle.
    NvFile* file = NvFOpen("", path, false, true);
    char* buf;
    int64_t length;
    if (file->type == 1) {
        FILE* fp = static_cast<FILE*>(file->handle);
        long pos = std::ftell(fp);
        std::fseek(fp, 0, SEEK_END);
        length = std::ftell(fp);
        std::fseek(fp, static_cast<long>(static_cast<int>(pos)),
                   SEEK_SET);
        buf = new char[static_cast<int>(length) + 1];
        // TERAMATI: fread result ignored.
        std::fread(buf, 1, static_cast<size_t>(static_cast<int>(length)),
                   fp);
    } else {
        AAsset* asset = static_cast<AAsset*>(file->handle);
        length = AAsset_getLength(asset);
        buf = new char[length + 1];
        int64_t a = AAsset_getLength(asset);
        int64_t b = AAsset_getLength(asset);
        int64_t remaining = AAsset_getRemainingLength(asset);
        int64_t avail = remaining - b + a;
        // TERAMATI: signed 32-bit compare picks the read count.
        int64_t readLen =
            (static_cast<int>(length) > static_cast<int>(avail)) ? avail
                                                                 : length;
        AAsset_read(asset, buf,
                    static_cast<size_t>(static_cast<int>(readLen)));
    }
    // TERAMATI: close dispatch re-reads file->type.
    if (file->type == 1)
        std::fclose(static_cast<FILE*>(file->handle));
    else
        AAsset_close(static_cast<AAsset*>(file->handle));
    std::free(file);
    buf[length] = '\0';
    return buf;
}

namespace {
void LogShaderInfoLog(unsigned int shader) {
    int infoLen = 0;
    glGetShaderiv(shader, 0x8B84, &infoLen); // GL_INFO_LOG_LENGTH
    if (infoLen >= 1) {
        char* log = static_cast<char*>(std::malloc(infoLen));
        if (log) {
            glGetShaderInfoLog(shader, infoLen, nullptr, log);
            __android_log_print(3, "nv_shader", "shader_debug: %s\n",
                                log);
            std::free(log);
        }
    }
}
} // namespace

// 0x33170C
unsigned int nv_load_program(const char* file, const char* vertString) {
    __android_log_print(3, "nv_shader", "in nv_load_program");
    __android_log_print(3, "nv_shader", "gl version: %s",
                        glGetString(0x1F02)); // GL_VERSION
    unsigned int vert = glCreateShader(0x8B31); // GL_VERTEX_SHADER
    unsigned int frag = glCreateShader(0x8B30); // GL_FRAGMENT_SHADER
    unsigned int program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);

    const char* sources[2];
    int lengths[2];
    int count = 0;
    char filename[256]; // INFERENSI size from frame layout
    if (vertString) {
        __android_log_print(3, "nv_shader", "compiling string:\n\"%s\"\n",
                            vertString);
        sources[0] = vertString;
        lengths[0] = static_cast<int>(std::strlen(vertString));
        count = 1;
    }
    if (file) {
        std::sprintf(filename, "%s.vert", file);
        __android_log_print(3, "nv_shader", "compiling file: %s\n",
                            filename);
        sources[count] = load_file(filename);
        lengths[count] =
            static_cast<int>(std::strlen(sources[count]));
        ++count;
    } else if (count == 0) {
        return 0;
    }
    glShaderSource(vert, count, sources, lengths);
    glCompileShader(vert);
    // TERAMATI: delete[] on sources[count-1] even when it is the
    // caller's vertString (string-only case).
    if (sources[count - 1])
        delete[] sources[count - 1];
    LogShaderInfoLog(vert);

    // TERAMATI: fragment always loaded from "<file>.frag" (file
    // may be null); replaces sources[count-1], so with both a
    // string and a file the fragment gets [string, fragFile].
    std::sprintf(filename, "%s.frag", file);
    __android_log_print(3, "nv_shader", "compiling file: %s\n", filename);
    sources[count - 1] = load_file(filename);
    lengths[count - 1] =
        static_cast<int>(std::strlen(sources[count - 1]));
    glShaderSource(frag, count, sources, lengths);
    glCompileShader(frag);
    if (sources[count - 1])
        delete[] sources[count - 1];
    LogShaderInfoLog(frag);

    glLinkProgram(program);
    int infoLen = 0;
    glGetProgramiv(program, 0x8B84, &infoLen);
    if (infoLen >= 1) {
        char* log = static_cast<char*>(std::malloc(infoLen));
        if (log) {
            glGetProgramInfoLog(program, infoLen, nullptr, log);
            __android_log_print(3, "nv_shader", "shader_debug: %s\n",
                                log);
            std::free(log);
        }
    }
    return program;
}

// 0x331A70
void nv_set_attrib_by_name(unsigned int program, const char* name,
                           int size, unsigned int type,
                           unsigned char normalized, int stride,
                           void* pointer) {
    int index = glGetAttribLocation(program, name);
    glVertexAttribPointer(static_cast<unsigned int>(index), size, type,
                          normalized, stride, pointer);
    glEnableVertexAttribArray(static_cast<unsigned int>(index));
}

// 0x331AD0
void nv_set_attrib_by_index(int index, int size, unsigned int type,
                            unsigned char normalized, int stride,
                            void* pointer) {
    glVertexAttribPointer(static_cast<unsigned int>(index), size, type,
                          normalized, stride, pointer);
    glEnableVertexAttribArray(static_cast<unsigned int>(index));
}

// 0x32BD6C (static)
static void LoadTextureFromDDSData(unsigned int target, int faceIndex,
                                   const NVHHDDSImage* image,
                                   unsigned char genMips) {
    // TERAMATI disasm orig 0x32BD94: csel w19,w21,w8,eq ->
    // paramTarget = target==0xDE1 ? 0xDE1 : 0x8513 (batch37).
    unsigned int paramTarget =
        (target == 0x0DE1) ? 0x0DE1 : 0x8513; // GL_TEXTURE_2D/CUBE_MAP
    if (!image)
        return;
    int width = image->width;
    int height = image->height;
    int levels = 1;
    if (((width - 1) & width) == 0 && genMips &&
        ((height - 1) & height) == 0) {
        levels = image->numMipmaps;
        // TERAMATI: numMipmaps < 1 skips the upload entirely and
        // only sets parameters (with the non-mip filter).
        if (levels < 1) {
            glTexParameterf(paramTarget, 0x2801, 9729.0f);
            glTexParameterf(paramTarget, 0x2800, 9729.0f);
            glTexParameterf(paramTarget, 0x2802, 33071.0f);
            glTexParameterf(paramTarget, 0x2803, 33071.0f);
            return;
        }
    }
    for (int level = 0; level < levels; ++level) {
        int index = faceIndex + level;
        if (image->compressed) {
            glCompressedTexImage2D(target, level, image->format, width,
                                   height, 0, image->size[index],
                                   image->data[index]);
        } else {
            glTexImage2D(target, level, image->format, width, height, 0,
                         static_cast<unsigned int>(image->format),
                         static_cast<unsigned int>(image->componentFormat),
                         image->data[index]);
        }
        // TERAMATI log batch40 trio tex mips: level1 orig
        // w=32 h=16 dari 64x32 = plain >>1, bukan (dim>>1)+1.
        width = (width > 1) ? (width >> 1) : 1;
        height = (height > 1) ? (height >> 1) : 1;
    }
    // 9985 = GL_LINEAR_MIPMAP_NEAREST, 9729 = GL_LINEAR,
    // 33071 = GL_CLAMP_TO_EDGE (float constants in .rodata)
    glTexParameterf(paramTarget, 0x2801,
                    levels >= 2 ? 9985.0f : 9729.0f);
    glTexParameterf(paramTarget, 0x2800, 9729.0f);
    glTexParameterf(paramTarget, 0x2802, 33071.0f);
    glTexParameterf(paramTarget, 0x2803, 33071.0f);
}

namespace {
// Shared body of the two NvCreateTexture* functions (identical
// instruction sequences in the binary; factored here only).
unsigned int CreateTexture(const NVHHDDSImage* image,
                           unsigned char genMips, int* width, int* height,
                           unsigned char* alpha, unsigned char* cubemap,
                           const char* errorMessage) {
    unsigned int texture = 0;
    if (cubemap)
        *cubemap = image->cubemap != 0;
    if (width)
        *width = image->width;
    if (height)
        *height = image->height;
    if (alpha)
        *alpha = image->alpha != 0;
    glGenTextures(1, &texture);
    if (image->cubemap) {
        glBindTexture(0x8513, texture);
        // TERAMATI quirk: face order NEG_X, POS_X, POS_Y, NEG_Y,
        // POS_Z, NEG_Z; stride numMipmaps+1 (or 1 if zero).
        static const unsigned int kFaces[6] = {0x8516, 0x8515, 0x8517,
                                               0x8518, 0x8519, 0x851A};
        int stride = image->numMipmaps != 0 ? image->numMipmaps + 1 : 1;
        for (int face = 0; face < 6; ++face)
            LoadTextureFromDDSData(kFaces[face], face * stride, image,
                                   genMips);
    } else {
        glBindTexture(0x0DE1, texture);
        LoadTextureFromDDSData(0x0DE1, 0, image, genMips);
    }
    if (glGetError() != 0)
        NVLogError(errorMessage, "");
    return texture;
}
} // namespace

// 0x32BF68
unsigned int NvCreateTextureFromHHDDSImage(const NVHHDDSImage& image,
                                           unsigned char genMips,
                                           int* width, int* height,
                                           unsigned char* alpha,
                                           unsigned char* cubemap) {
    glGetError(); // TERAMATI: result discarded (clears error)
    return CreateTexture(&image, genMips, width, height, alpha, cubemap,
                         "NvCreateTextureFromHHDDSImage error");
}

// 0x32B128
unsigned int NvCreateTextureFromDDSEx(const char* path,
                                      unsigned char flip,
                                      unsigned char genMips, int* width,
                                      int* height, unsigned char* alpha,
                                      unsigned char* cubemap) {
    glGetError(); // TERAMATI: result discarded
    NVHHDDSImage* image = NVHHDDSLoad(path, flip ? 1 : 0);
    if (!image)
        return 0;
    unsigned int texture = CreateTexture(
        image, genMips, width, height, alpha, cubemap,
        "NvCreateTextureFromDDSEx error");
    if (image->dataBlock)
        delete[] static_cast<char*>(image->dataBlock);
    operator delete(image);
    return texture;
}
