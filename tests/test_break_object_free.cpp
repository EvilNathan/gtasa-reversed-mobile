// Host tests for the Objects/BreakObject.cpp free functions
// (BreakObjectFree, reversed, not device-verified). Weak
// out-of-line stubs for the not-yet-reversed RenderWare
// externals (RwStreamRead/Write, RwTextureRead/Destroy,
// RpGeometryRegisterPlugin/Stream); operator new[]/delete are
// the real ones, as in the original.

#undef NDEBUG
#include "../source/game/Objects/BreakObjectFree.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake RenderWare types (incomplete in the header) ----
struct RwStream {
    std::vector<uint8> in;
    std::size_t pos = 0;
    std::vector<uint8> out;
    std::vector<uint32> writeLens;
};
struct RpAtomic {
    uint8 pad00[0x30];
    void* geometry;
};

// ---- weak stubs: RenderWare externals ----
static std::vector<std::string> log_;
static int32 stubPluginOffset = 24;
static int32 stubStreamResult = 0;
static void* stubCtorFn;
static void* stubDtorFn;
static void* stubCopyFn;
static void* stubReadFn;
static void* stubWriteFn;
static void* stubGetSizeFn;
static int32 stubRegisterSize;
static uint32 stubRegisterId;
static uint32 stubStreamId;
static BreakInfo_t* destroyMutateInfo; // shrink numGroups mid-loop

__attribute__((weak)) uint32 RwStreamRead(RwStream* stream, void* data,
                                          uint32 length) {
    std::size_t avail = stream->in.size() - stream->pos;
    std::size_t n = length < avail ? length : avail;
    std::memcpy(data, stream->in.data() + stream->pos, n);
    stream->pos += n;
    return static_cast<uint32>(n);
}
__attribute__((weak)) RwStream* RwStreamWrite(RwStream* stream,
                                              const void* data,
                                              uint32 length) {
    const uint8* bytes = static_cast<const uint8*>(data);
    stream->out.insert(stream->out.end(), bytes, bytes + length);
    stream->writeLens.push_back(length);
    return stream;
}
__attribute__((weak)) RwTexture* RwTextureRead(const char* name,
                                               const char* mask) {
    log_.push_back(std::string("RwTextureRead(") + name + "," +
                   (mask ? mask : "null") + ")");
    static int fakeTexture;
    return reinterpret_cast<RwTexture*>(&fakeTexture);
}
__attribute__((weak)) RwBool RwTextureDestroy(RwTexture* texture) {
    log_.push_back("RwTextureDestroy(" +
                   std::to_string(reinterpret_cast<std::uintptr_t>(
                       texture)) +
                   ")");
    if (destroyMutateInfo) {
        destroyMutateInfo->numGroups = 1;
        destroyMutateInfo = nullptr;
    }
    return 1;
}
__attribute__((weak)) int32 RpGeometryRegisterPlugin(
    int32 size, uint32 pluginId,
    void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32)) {
    stubRegisterSize = size;
    stubRegisterId = pluginId;
    stubCtorFn = reinterpret_cast<void*>(constructor);
    stubDtorFn = reinterpret_cast<void*>(destructor);
    stubCopyFn = reinterpret_cast<void*>(copy);
    log_.push_back("RegisterPlugin");
    return stubPluginOffset;
}
__attribute__((weak)) int32 RpGeometryRegisterPluginStream(
    uint32 pluginId,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32)) {
    stubStreamId = pluginId;
    stubReadFn = reinterpret_cast<void*>(read);
    stubWriteFn = reinterpret_cast<void*>(write);
    stubGetSizeFn = reinterpret_cast<void*>(getSize);
    log_.push_back("RegisterPluginStream");
    return stubStreamResult;
}

static BreakInfo_t** SlotAt(void* object, int32 offset) {
    return reinterpret_cast<BreakInfo_t**>(static_cast<char*>(object) +
                                           offset);
}
static void Append(RwStream& stream, const void* data, std::size_t n) {
    const uint8* bytes = static_cast<const uint8*>(data);
    stream.in.insert(stream.in.end(), bytes, bytes + n);
}

int main() {
    alignas(8) uint8 object[64];
    std::memset(object, 0xAA, sizeof(object));

    // Constructor: offset < 1 leaves the object untouched.
    g_BreakablePlugin = 0;
    CHECK(BreakableConstructor(object, 0, 0) == object);
    CHECK(object[0] == 0xAA);
    g_BreakablePlugin = -8;
    CHECK(BreakableConstructor(object, 0, 0) == object);
    CHECK(object[0] == 0xAA);
    // Offset >= 1 zeroes only the slot.
    g_BreakablePlugin = 16;
    CHECK(BreakableConstructor(object, 1, 2) == object);
    CHECK(*SlotAt(object, 16) == nullptr);
    CHECK(object[15] == 0xAA && object[24] == 0xAA);

    // Destructor: offset < 1 and null slot are no-ops.
    log_.clear();
    g_BreakablePlugin = 0;
    CHECK(BreakableDestructor(object, 0, 0) == object);
    g_BreakablePlugin = 16;
    CHECK(BreakableDestructor(object, 0, 0) == object);
    CHECK(log_.empty());

    // Destructor destroys non-null textures, frees the info,
    // and does not clear the slot. numGroups is reloaded per
    // iteration: shrinking it to 1 in the first destroy stops
    // the loop (original TERAMATI reload).
    static int texA, texB, texC;
    {
        char* block = static_cast<char*>(::operator new[](0x60 + 24));
        BreakInfo_t* info = reinterpret_cast<BreakInfo_t*>(block);
        std::memset(info, 0, sizeof(*info));
        info->numGroups = 3;
        info->pTexture =
            reinterpret_cast<RwTexture**>(block + 0x60);
        info->pTexture[0] = reinterpret_cast<RwTexture*>(&texA);
        info->pTexture[1] = reinterpret_cast<RwTexture*>(&texB);
        info->pTexture[2] = reinterpret_cast<RwTexture*>(&texC);
        *SlotAt(object, 16) = info;
        destroyMutateInfo = info;
        log_.clear();
        CHECK(BreakableDestructor(object, 0, 0) == object);
        CHECK(log_.size() == 1);
        CHECK(*SlotAt(object, 16) == info); // not cleared
    }

    // GetSize: 4 without info, 0x60 with (arrays uncounted).
    *SlotAt(object, 16) = nullptr;
    CHECK(BreakableStreamGetSize(object, 0, 0) == 4);
    BreakInfo_t info{};
    *SlotAt(object, 16) = &info;
    CHECK(BreakableStreamGetSize(object, 0, 0) == 0x60);

    // SwapEndianness is empty, even on null.
    SwapEndianness(nullptr);
    SwapEndianness(&info);

    // Transfer copies src geometry's slot to dst's, src kept.
    alignas(8) uint8 srcGeo[32], dstGeo[32];
    std::memset(srcGeo, 0, sizeof(srcGeo));
    std::memset(dstGeo, 0, sizeof(dstGeo));
    *SlotAt(srcGeo, 16) = &info;
    RpAtomic srcAtomic{}, dstAtomic{};
    srcAtomic.geometry = srcGeo;
    dstAtomic.geometry = dstGeo;
    BreakableTransfer(&srcAtomic, &dstAtomic);
    CHECK(*SlotAt(dstGeo, 16) == &info);
    CHECK(*SlotAt(srcGeo, 16) == &info);

    // StreamWrite with null info writes just the 8-byte slot.
    {
        RwStream stream;
        *SlotAt(object, 16) = nullptr;
        CHECK(BreakableStreamWrite(&stream, 0, object, 0, 0) ==
              &stream);
        CHECK(stream.writeLens == std::vector<uint32>{8});
        CHECK(stream.out.size() == 8);
        BreakInfo_t* written;
        std::memcpy(&written, stream.out.data(), 8);
        CHECK(written == nullptr);
    }

    // StreamWrite with info: slot, 0x60 struct, then arrays in
    // field order; pTexture array itself is not written.
    {
        float verts[6] = {1, 2, 3, 4, 5, 6};
        float texCoords[4] = {7, 8, 9, 10};
        uint8 preLit[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        uint16 vtxIdx[3] = {0, 1, 1};
        uint16 groupId[1] = {0};
        Name32_t texNames[1] = {"texname"};
        Name32_t texMaskNames[1] = {"maskname"};
        float matCols[3] = {11, 12, 13};
        RwTexture* textures[1] = {reinterpret_cast<RwTexture*>(&texA)};
        std::memset(&info, 0, sizeof(info));
        info.version = 0x1234;
        info.numVerts = 2;
        info.verts = verts;
        info.texCoords = texCoords;
        info.preLitCols = preLit;
        info.numTris = 1;
        info.vtxIndices = vtxIdx;
        info.groupId = groupId;
        info.numGroups = 1;
        info.pTexture = textures;
        info.texNames = texNames;
        info.texMaskNames = texMaskNames;
        info.matCols = matCols;
        *SlotAt(object, 16) = &info;
        RwStream stream;
        CHECK(BreakableStreamWrite(&stream, 0, object, 0, 0) ==
              &stream);
        CHECK(stream.writeLens ==
              (std::vector<uint32>{8, 0x60, 24, 16, 8, 6, 2, 32, 32,
                                   12}));
        // Tail is matCols; the texture pointer never appears as
        // a written array (only inside the 0x60 struct copy).
        float tail[3];
        std::memcpy(tail, stream.out.data() + stream.out.size() - 12,
                    12);
        CHECK(tail[0] == 11 && tail[2] == 13);
    }

    // StreamRead with a zero slot marker allocates nothing.
    {
        RwStream stream;
        uint32 zero = 0;
        Append(stream, &zero, 4);
        *SlotAt(object, 16) = nullptr;
        CHECK(BreakableStreamRead(&stream, 0, object, 0, 0) ==
              &stream);
        CHECK(*SlotAt(object, 16) == nullptr);
        CHECK(stream.pos == 4);
    }

    // StreamRead quirk: only 4 slot bytes are read, so a stale
    // high half keeps the slot non-null and the header is read
    // anyway (zero counts here: a bare 0x60 block).
    {
        RwStream stream;
        uint32 zero = 0;
        Append(stream, &zero, 4);
        uint8 header[0x34] = {};
        Append(stream, header, sizeof(header));
        *SlotAt(object, 16) = reinterpret_cast<BreakInfo_t*>(
            static_cast<std::uintptr_t>(0x100000000ull));
        CHECK(BreakableStreamRead(&stream, 0, object, 0, 0) ==
              &stream);
        BreakInfo_t* read = *SlotAt(object, 16);
        CHECK(read != nullptr);
        CHECK(read->numVerts == 0 && read->numGroups == 0);
        CHECK(reinterpret_cast<char*>(read->verts) ==
              reinterpret_cast<char*>(read) + 0x60);
        ::operator delete(read);
    }

    // StreamRead full: one block, arrays in read order with
    // pTexture last, textures resolved with mask-or-null.
    {
        RwStream stream;
        uint32 marker = 1;
        Append(stream, &marker, 4);
        uint8 header[0x34] = {};
        uint32 version = 0x99;
        uint16 numVerts = 2, numTris = 1, numGroups = 2;
        std::memcpy(header + 0x00, &version, 4);
        std::memcpy(header + 0x04, &numVerts, 2);
        std::memcpy(header + 0x14, &numTris, 2);
        std::memcpy(header + 0x20, &numGroups, 2);
        Append(stream, header, sizeof(header));
        float verts[6] = {1, 2, 3, 4, 5, 6};
        float texCoords[4] = {7, 8, 9, 10};
        uint8 preLit[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        uint16 vtxIdx[3] = {0, 1, 1};
        uint16 groupId[1] = {1};
        Name32_t texNames[2] = {"first", "second"};
        Name32_t texMaskNames[2] = {"", "mask2"};
        float matCols[6] = {11, 12, 13, 14, 15, 16};
        Append(stream, verts, sizeof(verts));
        Append(stream, texCoords, sizeof(texCoords));
        Append(stream, preLit, sizeof(preLit));
        Append(stream, vtxIdx, sizeof(vtxIdx));
        Append(stream, groupId, sizeof(groupId));
        Append(stream, texNames, sizeof(texNames));
        Append(stream, texMaskNames, sizeof(texMaskNames));
        Append(stream, matCols, sizeof(matCols));

        *SlotAt(object, 16) = nullptr;
        log_.clear();
        CHECK(BreakableStreamRead(&stream, 0, object, 0, 0) ==
              &stream);
        CHECK(stream.pos == stream.in.size());
        BreakInfo_t* read = *SlotAt(object, 16);
        CHECK(read->version == 0x99);
        CHECK(read->numVerts == 2 && read->numTris == 1 &&
              read->numGroups == 2);
        char* base = reinterpret_cast<char*>(read);
        CHECK(reinterpret_cast<char*>(read->verts) == base + 0x60);
        CHECK(reinterpret_cast<char*>(read->texCoords) ==
              base + 0x60 + 24);
        CHECK(reinterpret_cast<char*>(read->preLitCols) ==
              base + 0x60 + 24 + 16);
        CHECK(reinterpret_cast<char*>(read->vtxIndices) ==
              base + 0x60 + 24 + 16 + 8);
        CHECK(reinterpret_cast<char*>(read->groupId) ==
              base + 0x60 + 24 + 16 + 8 + 6);
        CHECK(reinterpret_cast<char*>(read->texNames) ==
              base + 0x60 + 24 + 16 + 8 + 6 + 2);
        CHECK(reinterpret_cast<char*>(read->texMaskNames) ==
              base + 0x60 + 24 + 16 + 8 + 6 + 2 + 64);
        CHECK(reinterpret_cast<char*>(read->matCols) ==
              base + 0x60 + 24 + 16 + 8 + 6 + 2 + 64 + 64);
        CHECK(reinterpret_cast<char*>(read->pTexture) ==
              base + 0x60 + 24 + 16 + 8 + 6 + 2 + 64 + 64 + 24);
        CHECK(read->verts[5] == 6 && read->texCoords[3] == 10);
        CHECK(read->preLitCols[7] == 8);
        CHECK(read->vtxIndices[2] == 1 && read->groupId[0] == 1);
        CHECK(std::strcmp(read->texNames[1], "second") == 0);
        CHECK(read->matCols[5] == 16);
        CHECK(log_.size() == 2);
        CHECK(log_[0] == "RwTextureRead(first,null)");
        CHECK(log_[1] == "RwTextureRead(second,mask2)");
        CHECK(read->pTexture[0] != nullptr &&
              read->pTexture[1] != nullptr);
        // Round-trip cleanup through the destructor.
        log_.clear();
        BreakableDestructor(object, 0, 0);
        CHECK(log_.size() == 2);
    }

    // PluginAttach: registration arguments and failure paths.
    log_.clear();
    stubPluginOffset = -1;
    stubStreamResult = 0;
    CHECK(BreakablePluginAttach() == 0);
    CHECK(g_BreakablePlugin == -1);
    CHECK(log_ == std::vector<std::string>{"RegisterPlugin"});
    CHECK(stubRegisterSize == 8);
    CHECK(stubRegisterId == 0x0253F2FD);
    CHECK(stubCtorFn ==
          reinterpret_cast<void*>(&BreakableConstructor));
    CHECK(stubDtorFn ==
          reinterpret_cast<void*>(&BreakableDestructor));
    CHECK(stubCopyFn == nullptr);

    log_.clear();
    stubPluginOffset = 24;
    stubStreamResult = -1;
    CHECK(BreakablePluginAttach() == 0);
    CHECK(g_BreakablePlugin == -1); // reset on stream failure
    CHECK(stubStreamId == 0x0253F2FD);
    CHECK(stubReadFn ==
          reinterpret_cast<void*>(&BreakableStreamRead));
    CHECK(stubWriteFn ==
          reinterpret_cast<void*>(&BreakableStreamWrite));
    CHECK(stubGetSizeFn ==
          reinterpret_cast<void*>(&BreakableStreamGetSize));

    stubPluginOffset = 0; // valid-but-skipped offset quirk
    stubStreamResult = 0;
    CHECK(BreakablePluginAttach() == 1);
    CHECK(g_BreakablePlugin == 0);

    stubPluginOffset = 24;
    CHECK(BreakablePluginAttach() == 1);
    CHECK(g_BreakablePlugin == 24);

    if (failures == 0)
        std::printf("test_break_object_free: all checks passed\n");
    return failures ? 1 : 0;
}
