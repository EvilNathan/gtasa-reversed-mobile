// Host tests for ObjectSaveStructure.cpp (CObjectSaveStructure,
// 2 ledger symbols). Both externals (CCompressedMatrixNotAligned
// Compress/Decompress) are already reversed elsewhere, so their
// stubs below are weak and functional (out-of-line, so the real
// Maths TU wins when linked into gtarev and these win over
// tests/collision_stubs.cpp's weak-inert stubs by link order);
// there are no not-yet-reversed externals. No libc/libm/std::/
// global new/delete or vtable/typeinfo stubs. The CObject is
// raw storage at the DWARF offsets, so no real ctor runs and
// no vptr is asserted.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2
//       tests/test_object_save_structure.cpp
//       source/game/Objects/ObjectSaveStructure.cpp
//       -o /tmp/test_object_save_structure
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Objects/ObjectSaveStructure.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- recording state -------------------------------------------
static int compressCalls = 0, decompressCalls = 0;
static void* compressSelf = nullptr, *compressMat = nullptr;
static void* decompressSelf = nullptr, *decompressMat = nullptr;

alignas(16) static char objectBuf[0x1F8];
alignas(16) static char matrixBuf[0x50];

// --- weak stubs: already reversed ------------------------------
#define WEAK(ret, name, mangled, args)                                  \
    extern "C" __attribute__((weak)) ret name args asm(mangled);        \
    extern "C" __attribute__((weak)) ret name args

WEAK(void, stub_Compress,
     "_ZN27CCompressedMatrixNotAligned22CompressFromFullMatrixER7CMatrix",
     (void* self, void* mat)) {
    ++compressCalls;
    compressSelf = self;
    compressMat = mat;
    At<float>(self, 0x00) = 11.0f; // CoorX marker
    At<int8>(self, 0x0C) = 42;     // Matrix_xx marker
}

WEAK(void, stub_Decompress,
     "_ZN27CCompressedMatrixNotAligned24DecompressIntoFullMatrixER7CMatrix",
     (void* self, void* mat)) {
    ++decompressCalls;
    decompressSelf = self;
    decompressMat = mat;
    At<float>(mat, 0x30) = At<float>(self, 0x00); // tx <- CoorX
}

static CObject* Object() {
    return reinterpret_cast<CObject*>(objectBuf);
}

static void ResetObject() {
    std::memset(objectBuf, 0, sizeof(objectBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    Object()->m_pMat = reinterpret_cast<CMatrix*>(matrixBuf);
}

int main() {
    // Layout spot checks (full set is VALIDATE_* in the header).
    CHECK(sizeof(CObjectSaveStructure) == 0x34);
    CHECK(offsetof(CObjectSaveStructure, m_nObjectFlags) == 0x2A);
    CHECK(offsetof(CObjectSaveStructure, StreamedScriptBrainToLoad) ==
          0x32);

    // ---- Construct ---------------------------------------------
    ResetObject();
    CObject* obj = Object();
    obj->ObjectCreatedBy = 7;
    obj->ObjectMessage = 0x5A;
    obj->ObjectMessageAmount = 0xBEEF;
    obj->m_nEndOfLifeTime = 0xDEADBEEF;
    At<uint64>(objectBuf, 0x28) = 0x1122334455667788ull; // entity flags
    At<uint32>(objectBuf, 0x1A4) = 0xA5C33C5A;          // object flags
    obj->m_nCollisionDamageEffect = 3;
    obj->m_nStoredCollisionDamageEffect = 4;
    obj->StreamedScriptBrainToLoad = -1234;
    // Packed phys bits: 2,13,19,21,23 set; 18,20 clear; plus
    // unpacked bits 0 and 22 that must not leak into the byte.
    At<uint32>(objectBuf, 0x64) = (1u << 0) | (1u << 2) | (1u << 13) |
                                  (1u << 19) | (1u << 21) | (1u << 22) |
                                  (1u << 23);

    alignas(8) uint8 raw[0x34];
    std::memset(raw, 0xAA, sizeof(raw));
    CObjectSaveStructure* save =
        reinterpret_cast<CObjectSaveStructure*>(raw);
    save->Construct(obj);

    CHECK(compressCalls == 1);
    CHECK(compressSelf == raw);
    CHECK(compressMat == matrixBuf);
    CHECK(save->m_compressedMatrix.CoorX == 11.0f && save->m_compressedMatrix.Matrix_xx == 42);
    CHECK(save->ObjectMessage == 0x5A);
    CHECK(save->ObjectMessageAmount == 0xBEEF);
    CHECK(save->m_nEndOfLifeTime == 0xDEADBEEF);
    CHECK(At<uint64>(raw, 0x20) == 0x1122334455667788ull);
    CHECK(save->field28 == 0);
    CHECK(save->m_nObjectFlags == 0xA5C33C5A);
    CHECK(save->ObjectCreatedBy == 7);
    CHECK(save->m_nCollisionDamageEffect == 3);
    CHECK(save->m_nStoredCollisionDamageEffect == 4);
    CHECK(save->StreamedScriptBrainToLoad == -1234);
    // bits 0,1,3,5,6 -> 0x6B; bit7 always 0.
    CHECK(save->m_nPhysicalFlagsPacked == 0x6B);
    // Untouched gaps keep the caller's bytes (quirk).
    CHECK(raw[0x14] == 0xAA && raw[0x15] == 0xAA && raw[0x16] == 0xAA &&
          raw[0x17] == 0xAA && raw[0x19] == 0xAA && raw[0x29] == 0xAA);
    // Raw offsets agree with the member view.
    CHECK(raw[0x18] == 0x5A && raw[0x2E] == 7 && raw[0x31] == 0x6B);

    // Packed byte extremes: none set -> 0, all seven -> 0x7F.
    At<uint32>(objectBuf, 0x64) = 0;
    save->Construct(obj);
    CHECK(save->m_nPhysicalFlagsPacked == 0);
    At<uint32>(objectBuf, 0x64) = (1u << 2) | (1u << 13) | (1u << 18) |
                                  (1u << 19) | (1u << 20) | (1u << 21) |
                                  (1u << 23);
    save->Construct(obj);
    CHECK(save->m_nPhysicalFlagsPacked == 0x7F);

    // ---- Extract -----------------------------------------------
    ResetObject();
    obj = Object();
    obj->ObjectCreatedBy = 9;
    // Opposite target bits plus unpacked bits 0/22/31 to preserve.
    At<uint32>(objectBuf, 0x64) = (1u << 0) | (1u << 18) | (1u << 20) |
                                  (1u << 22) | (1u << 31);

    std::memset(raw, 0xAA, sizeof(raw));
    save->m_compressedMatrix.CoorX = 33.0f;
    save->ObjectMessage = 0x3C;
    save->ObjectMessageAmount = 0x1234;
    save->m_nEndOfLifeTime = 0x01020304;
    At<uint64>(raw, 0x20) = 0x8877665544332211ull;
    save->field28 = 0xFF;       // must be ignored
    save->m_nObjectFlags = 0x0F0F0F0F;
    save->ObjectCreatedBy = 7;  // must be ignored, forced to 2
    save->m_nCollisionDamageEffect = 8;
    save->m_nStoredCollisionDamageEffect = 9;
    save->m_nPhysicalFlagsPacked = 0x6B | 0x80; // bit7 ignored
    save->StreamedScriptBrainToLoad = 5678;
    save->Extract(obj);

    CHECK(decompressCalls == 1);
    CHECK(decompressSelf == raw);
    CHECK(decompressMat == matrixBuf);
    CHECK(At<float>(matrixBuf, 0x30) == 33.0f);
    CHECK(obj->ObjectMessage == 0x3C);
    CHECK(obj->ObjectMessageAmount == 0x1234);
    CHECK(obj->m_nEndOfLifeTime == 0x01020304);
    CHECK(At<uint64>(objectBuf, 0x28) == 0x8877665544332211ull);
    CHECK(At<uint32>(objectBuf, 0x1A4) == 0x0F0F0F0F);
    CHECK(obj->ObjectCreatedBy == 2);
    CHECK(obj->m_nCollisionDamageEffect == 8);
    CHECK(obj->m_nStoredCollisionDamageEffect == 9);
    CHECK(obj->StreamedScriptBrainToLoad == 5678);
    // Packed 0x6B -> phys bits 2,13,19,21,23 set, 18,20 cleared,
    // unpacked 0,22,31 preserved.
    CHECK(At<uint32>(objectBuf, 0x64) ==
          ((1u << 0) | (1u << 2) | (1u << 13) | (1u << 19) | (1u << 21) |
           (1u << 22) | (1u << 23) | (1u << 31)));

    // ---- Round trip Construct -> Extract ------------------------
    ResetObject();
    obj = Object();
    obj->ObjectMessage = 1;
    obj->ObjectMessageAmount = 2;
    obj->m_nEndOfLifeTime = 3;
    At<uint64>(objectBuf, 0x28) = 0xCAFEBABE12345678ull;
    At<uint32>(objectBuf, 0x1A4) = 0x13579BDF;
    obj->m_nCollisionDamageEffect = 5;
    obj->m_nStoredCollisionDamageEffect = 6;
    obj->StreamedScriptBrainToLoad = -7;
    const uint32 physIn = (1u << 1) | (1u << 13) | (1u << 20) |
                          (1u << 23);
    At<uint32>(objectBuf, 0x64) = physIn;
    std::memset(raw, 0, sizeof(raw));
    save->Construct(obj);

    ResetObject();
    obj = Object();
    At<uint32>(objectBuf, 0x64) = (1u << 1); // unpacked, preserved
    save->Extract(obj);
    CHECK(obj->ObjectMessage == 1 && obj->ObjectMessageAmount == 2 &&
          obj->m_nEndOfLifeTime == 3);
    CHECK(At<uint64>(objectBuf, 0x28) == 0xCAFEBABE12345678ull);
    CHECK(At<uint32>(objectBuf, 0x1A4) == 0x13579BDF);
    CHECK(obj->m_nCollisionDamageEffect == 5 &&
          obj->m_nStoredCollisionDamageEffect == 6);
    CHECK(obj->StreamedScriptBrainToLoad == -7);
    CHECK(obj->ObjectCreatedBy == 2);
    CHECK(At<uint32>(objectBuf, 0x64) == physIn);

    if (failures == 0)
        std::printf("test_object_save_structure: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
