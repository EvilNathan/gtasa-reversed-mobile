// Host tests for ClothesBuilderFree (8 free functions of
// Clothes/ClothesBuilder.cpp). No device, no game process;
// RenderWare/CStreaming/CKeyGen externals are stubbed with an
// order log. Stubs for symbols reversed elsewhere are weak.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Peds/ClothesBuilderFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }

struct RwImage { int32 w, h, d; };
struct RwCamera { int32 id; };
struct RwStream {
    uint8 pad00[0x10];
    int32 field10;
};
enum RwOpCombineType : int32;
enum RwStreamType : int32;
enum RwStreamAccessType : int32;

static RwImage g_image;
static int32 g_createArgs[3];
static const char* g_pngName;
static RwRaster* g_setRaster;
__attribute__((weak)) RwImage* RwImageCreate(int32 w, int32 h,
                                             int32 d) {
    Log("create");
    g_createArgs[0] = w; g_createArgs[1] = h; g_createArgs[2] = d;
    return &g_image;
}
__attribute__((weak)) RwImage* RwImageAllocatePixels(RwImage* i) {
    Log("alloc");
    CHECK(i == &g_image);
    return i;
}
__attribute__((weak)) RwImage* RwImageSetFromRaster(RwImage* i,
                                                    RwRaster* r) {
    Log("setraster");
    CHECK(i == &g_image);
    g_setRaster = r;
    return i;
}
__attribute__((weak)) RwImage* RtPNGImageWrite(RwImage* i,
                                               const char* name) {
    Log("png");
    CHECK(i == &g_image);
    g_pngName = name;
    return i;
}
__attribute__((weak)) int32 RwImageDestroy(RwImage* i) {
    Log("destroyimage");
    CHECK(i == &g_image);
    return 1;
}

static RwV3d g_scale;
static int32 g_combine = -1;
static RwFrame* g_scaledFrame;
__attribute__((weak)) RwFrame* RwFrameScale(RwFrame* frame,
                                            const RwV3d* scale,
                                            RwOpCombineType combine) {
    Log("scale");
    g_scaledFrame = frame;
    g_scale = *scale;
    g_combine = (int32)combine;
    return frame;
}
static RwCamera g_camera{7};
static RwCamera* g_beginCam;
static RwCamera* g_endCam;
__attribute__((weak)) RwCamera* RwCameraBeginUpdate(RwCamera* c) {
    Log("begin");
    g_beginCam = c;
    return c;
}
__attribute__((weak)) RwCamera* RwCameraEndUpdate(RwCamera* c) {
    Log("end");
    g_endCam = c;
    return c;
}

static std::vector<RpAtomic*> g_atomics;
static RpAtomic* (*g_lastCallback)(RpAtomic*, void*);
__attribute__((weak)) RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data) {
    Log("forall");
    g_lastCallback = callback;
    for (RpAtomic* atomic : g_atomics)
        if (!callback(atomic, data))
            break; // nullptr stops the walk
    return clump;
}
static std::vector<RpAtomic*> g_instanced;
__attribute__((weak)) RpAtomic* RpAtomicInstance(RpAtomic* atomic) {
    Log("instance");
    g_instanced.push_back(atomic);
    return nullptr; // CB must still return the atomic
}

static RwStream g_writeStream, g_readStream;
static int32 g_openTypes[4];
static int g_openCount;
static bool g_failWriteOpen, g_failReadOpen;
static void* g_openData[2];
static uint32 g_descSize[2];
static void* g_descBuffer[2];
__attribute__((weak)) RwStream* RwStreamOpen(
    RwStreamType type, RwStreamAccessType access, const void* data) {
    Log("open");
    int i = g_openCount++;
    g_openTypes[i * 2] = (int32)type;
    g_openTypes[i * 2 + 1] = (int32)access;
    g_openData[i] = const_cast<void*>(data);
    struct Desc { void* b; uint32 s; };
    const auto* desc = static_cast<const Desc*>(data);
    g_descBuffer[i] = desc->b;
    g_descSize[i] = desc->s;
    if (i == 0)
        return g_failWriteOpen ? nullptr : &g_writeStream;
    return g_failReadOpen ? nullptr : &g_readStream;
}
static int32 g_field10AtWrite = -1;
__attribute__((weak)) RpClump* RpClumpStreamWrite(RpClump* clump,
                                                  RwStream* s) {
    Log("streamwrite");
    CHECK(s == &g_writeStream);
    g_field10AtWrite = s->field10;
    return clump;
}
static std::vector<void*> g_closeData;
__attribute__((weak)) int32 RwStreamClose(RwStream* s, void* data) {
    Log("close");
    (void)s;
    g_closeData.push_back(data);
    return 1;
}
static RpClump* g_destroyedClump;
__attribute__((weak)) int32 RpClumpDestroy(RpClump* clump) {
    Log("destroyclump");
    g_destroyedClump = clump;
    return 1;
}
static uint32 g_chunkType;
static bool g_chunkFound = true;
__attribute__((weak)) int32 RwStreamFindChunk(RwStream* s,
                                               uint32 type,
                                               uint32* length,
                                               uint32* version) {
    Log("findchunk");
    CHECK(s == &g_readStream);
    CHECK(length == nullptr && version == nullptr);
    g_chunkType = type;
    return g_chunkFound ? 1 : 0;
}
static RpClump g_readClump;
__attribute__((weak)) RpClump* RpClumpStreamRead(RwStream* s) {
    Log("streamread");
    CHECK(s == &g_readStream);
    return &g_readClump;
}

static RwTexture* g_removedTex;
static RwTexture* g_destroyedTex;
__attribute__((weak)) RwTexture* RwTexDictionaryRemoveTexture(
    RwTexture* texture) {
    Log("removetex");
    g_removedTex = texture;
    return texture;
}
__attribute__((weak)) void RwTextureDestroy(RwTexture* texture) {
    Log("destroytex");
    g_destroyedTex = texture;
}
static RwTexDictionary* g_addDict;
static RwTexture* g_addTex;
__attribute__((weak)) RwTexture* RwTexDictionaryAddTexture(
    RwTexDictionary* dict, RwTexture* texture) {
    Log("addtex");
    g_addDict = dict;
    g_addTex = texture;
    return texture;
}

static char g_frameName[64];
__attribute__((weak)) char* GetFrameNodeName(RwFrame* frame) {
    // Frame pointer encodes the name index in these tests.
    std::snprintf(g_frameName, sizeof(g_frameName), "atomic%ld",
                  (long)(uintptr_t)frame);
    return g_frameName;
}

// ---- game globals / classes ----
struct SceneType {
    void* world;
    RwCamera* camera;
};
SceneType Scene{nullptr, &g_camera};

struct ClothesId {
    const char* name;
    uint32 hash;
    uint32 pad0C;
};
ClothesId clothesIDs[] = {{"torso", 0, 0},
                          {"LEGS", 0, 0},
                          {nullptr, 0xDEAD, 0},
                          {"unreached", 0, 0}};

class CStreaming {
public:
    static void FlushChannels();
    static char* ms_pStreamingBuffer[2];
    static int32 ms_streamingBufferSize;
};
static char g_streamBuffer[64];
char* CStreaming::ms_pStreamingBuffer[2] = {g_streamBuffer,
                                            g_streamBuffer + 32};
int32 CStreaming::ms_streamingBufferSize = 5;
__attribute__((weak)) void CStreaming::FlushChannels() {
    Log("flush");
}

class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* str);
};
__attribute__((weak)) uint32 CKeyGen::GetUppercaseKey(
    const char* str) {
    uint32 hash = 0;
    for (; *str; ++str)
        hash = hash * 31 + (uint8)(*str & ~0x20);
    return hash;
}

int main() {
    // WriteRaster: order + raster fields + name.
    {
        g_log.clear();
        RwRaster raster{};
        raster.width = 64;
        raster.height = 32;
        raster.depth = 24;
        WriteRaster(&raster, "out.png");
        CHECK(g_log == "create;alloc;setraster;png;destroyimage;");
        CHECK(g_createArgs[0] == 64 && g_createArgs[1] == 32 &&
              g_createArgs[2] == 24);
        CHECK(g_setRaster == &raster);
        CHECK(std::strcmp(g_pngName, "out.png") == 0);
    }

    // InstanceAtomicCB / RemoveTexturesCB / AddPlayerTexture.
    {
        g_log.clear();
        g_instanced.clear();
        RpAtomic atomic{};
        CHECK(InstanceAtomicCB(&atomic, nullptr) == &atomic);
        CHECK(g_instanced.size() == 1 && g_instanced[0] == &atomic);

        RwTexture texture{};
        CHECK(RemoveTexturesCB(&texture, nullptr) == &texture);
        CHECK(g_removedTex == &texture);
        CHECK(g_destroyedTex == &texture);
        CHECK(g_log == "instance;removetex;destroytex;");

        RwTexDictionary dict{};
        AddPlayerTexture(&dict, &texture);
        CHECK(g_addDict == &dict && g_addTex == &texture);
    }

    // FindAtomicFromNameCB + GetAtomicWithName.
    {
        RpAtomic a0{}, a1{}, a2{};
        a0.frame = (RwFrame*)(uintptr_t)0;
        a1.frame = (RwFrame*)(uintptr_t)1;
        a2.frame = (RwFrame*)(uintptr_t)2;
        FindAtomicData find{"ATOMIC1", nullptr}; // case-insensitive
        CHECK(FindAtomicFromNameCB(&a0, &find) == &a0);
        CHECK(find.atomic == nullptr);
        CHECK(FindAtomicFromNameCB(&a1, &find) == nullptr);
        CHECK(find.atomic == &a1);

        g_atomics = {&a0, &a1, &a2};
        RpClump clump{};
        CHECK(GetAtomicWithName(&clump, "atomic2") == &a2);
        CHECK(GetAtomicWithName(&clump, "missing") == nullptr);
        g_atomics.clear();
    }

    // ResolveClothesIDs: fills until null name, recomputes.
    {
        ResolveClothesIDs();
        CHECK(clothesIDs[0].hash ==
              CKeyGen::GetUppercaseKey("torso"));
        CHECK(clothesIDs[1].hash ==
              CKeyGen::GetUppercaseKey("LEGS"));
        CHECK(clothesIDs[2].hash == 0xDEAD); // terminator untouched
        CHECK(clothesIDs[3].hash == 0);      // past terminator
        clothesIDs[0].hash = 1;
        ResolveClothesIDs(); // no already-resolved guard
        CHECK(clothesIDs[0].hash != 1);
    }

    // PreInstanceClump happy path.
    {
        g_log.clear();
        g_openCount = 0;
        g_closeData.clear();
        g_instanced.clear();
        g_failWriteOpen = g_failReadOpen = false;
        g_chunkFound = true;
        g_writeStream.field10 = 99;
        RpAtomic atomic{};
        g_atomics = {&atomic};
        RpClump clump{};
        RwFrame frame{};
        clump.object.parent = &frame;
        RpClump* result = PreInstanceClump(&clump);
        CHECK(result == &g_readClump);
        CHECK(g_log == "flush;scale;begin;forall;instance;end;"
                       "open;streamwrite;close;destroyclump;open;"
                       "findchunk;streamread;close;");
        CHECK(g_scaledFrame == &frame);
        CHECK(g_scale.x == 0.0f && g_scale.y == 0.0f &&
              g_scale.z == 0.0f); // zero-scale quirk
        CHECK(g_combine == 0);
        CHECK(g_beginCam == &g_camera && g_endCam == &g_camera);
        CHECK(g_openTypes[0] == 3 && g_openTypes[1] == 3);
        CHECK(g_openTypes[2] == 3 && g_openTypes[3] == 1);
        CHECK(g_descBuffer[0] == g_streamBuffer);
        CHECK(g_descSize[0] == (5u << 12));
        CHECK(g_descBuffer[1] == g_streamBuffer);
        CHECK(g_descSize[1] == (5u << 12));
        CHECK(g_field10AtWrite == 0);
        CHECK(g_closeData.size() == 2);
        CHECK(g_closeData[0] == g_openData[0]); // &memory
        CHECK(g_closeData[1] == nullptr);
        CHECK(g_destroyedClump == &clump);
        g_atomics.clear();
    }

    // PreInstanceClump: write-open fails, still destroys + reads.
    {
        g_log.clear();
        g_openCount = 0;
        g_closeData.clear();
        g_failWriteOpen = true;
        g_failReadOpen = false;
        g_chunkFound = true;
        RpClump clump{};
        RwFrame frame{};
        clump.object.parent = &frame;
        CHECK(PreInstanceClump(&clump) == &g_readClump);
        CHECK(g_log == "flush;scale;begin;forall;end;open;"
                       "destroyclump;open;findchunk;streamread;"
                       "close;");
        CHECK(g_destroyedClump == &clump);
    }

    // PreInstanceClump: read-open fails -> nullptr, no 2nd close.
    {
        g_log.clear();
        g_openCount = 0;
        g_closeData.clear();
        g_failWriteOpen = false;
        g_failReadOpen = true;
        RpClump clump{};
        RwFrame frame{};
        clump.object.parent = &frame;
        CHECK(PreInstanceClump(&clump) == nullptr);
        CHECK(g_closeData.size() == 1);
    }

    // PreInstanceClump: chunk not found -> nullptr, still closes.
    {
        g_log.clear();
        g_openCount = 0;
        g_closeData.clear();
        g_failWriteOpen = g_failReadOpen = false;
        g_chunkFound = false;
        RpClump clump{};
        RwFrame frame{};
        clump.object.parent = &frame;
        CHECK(PreInstanceClump(&clump) == nullptr);
        CHECK(g_chunkType == 0x10);
        CHECK(g_closeData.size() == 2);
        CHECK(g_closeData[1] == nullptr);
        CHECK(g_log.find("streamread") == std::string::npos);
    }

    if (failures == 0)
        std::printf("test_clothes_builder_free: all checks passed\n");
    return failures ? 1 : 0;
}
