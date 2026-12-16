// Host tests for CSpecialPlateHandler (reversed, NOT
// verified on device). Only SpecialPlateHandler.cpp is
// linked; its sole external is libc strcpy, so no stubs.
// Out-of-range quirk cases run inside a padded buffer so
// the original's unchecked slot addressing stays in-bounds
// for the test process.
#include "../source/game/Vehicles/SpecialPlateHandler.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
#include <cassert>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

struct Padded {
    char pre[64];
    CSpecialPlateHandler h;
    char post[256];
};

static void SetSlot(CSpecialPlateHandler& h, int32 i, int32 gen,
                    const char* text) {
    h.m_aSpecialPlates[i].generatorIndex = gen;
    std::strcpy(h.m_aSpecialPlates[i].plateText, text);
}

int main() {
    char out[64];
    char plate[64];

    // Init: count 0, indices -1, plateText[0] 0, rest kept.
    {
        CSpecialPlateHandler h;
        std::memset(&h, 0xA5, sizeof(h));
        h.Init();
        CHECK(h.m_nSpecialPlates == 0);
        for (int32 i = 0; i < 15; i++) {
            CHECK(h.m_aSpecialPlates[i].generatorIndex == -1);
            CHECK(h.m_aSpecialPlates[i].plateText[0] == 0);
            CHECK(static_cast<uint8>(
                      h.m_aSpecialPlates[i].plateText[1]) == 0xA5);
            CHECK(static_cast<uint8>(
                      h.m_aSpecialPlates[i].plateText[11]) == 0xA5);
        }
    }

    // Add appends at slot[count]; Find returns slot + text.
    {
        CSpecialPlateHandler h;
        h.Init();
        std::strcpy(plate, "ABC123");
        h.Add(10, plate);
        std::strcpy(plate, "XYZ");
        h.Add(20, plate);
        CHECK(h.m_nSpecialPlates == 2);
        CHECK(h.m_aSpecialPlates[0].generatorIndex == 10);
        CHECK(std::strcmp(h.m_aSpecialPlates[1].plateText,
                          "XYZ") == 0);
        std::strcpy(out, "junk");
        CHECK(h.Find(20, out) == 1);
        CHECK(std::strcmp(out, "XYZ") == 0);
        CHECK(h.Find(10, out) == 0);
        CHECK(std::strcmp(out, "ABC123") == 0);
        // No match: -1 and out cleared.
        std::strcpy(out, "junk");
        CHECK(h.Find(99, out) == -1);
        CHECK(out[0] == 0);
    }

    // Find with count == 0 never scans, even if slots match.
    {
        CSpecialPlateHandler h;
        h.Init();
        SetSlot(h, 0, 7, "SEVEN");
        std::strcpy(out, "junk");
        CHECK(h.Find(7, out) == -1);
        CHECK(out[0] == 0);
    }

    // Quirk: nonzero count scans all 15 slots — match beyond
    // count, duplicate takes first, empty slot matches -1,
    // negative count still scans.
    {
        CSpecialPlateHandler h;
        h.Init();
        SetSlot(h, 14, 42, "LAST");
        SetSlot(h, 3, 42, "FIRST");
        h.m_nSpecialPlates = 1;
        CHECK(h.Find(42, out) == 3);
        CHECK(std::strcmp(out, "FIRST") == 0);
        h.m_aSpecialPlates[3].generatorIndex = -2;
        CHECK(h.Find(42, out) == 14);
        CHECK(h.Find(-1, out) == 0); // empty slot, text ""
        CHECK(out[0] == 0);
        h.m_nSpecialPlates = -5;
        CHECK(h.Find(42, out) == 14);
    }

    // Add at exactly 15 is a no-op; 14 -> 15 works.
    {
        CSpecialPlateHandler h;
        h.Init();
        for (int32 i = 0; i < 15; i++) {
            std::snprintf(plate, sizeof(plate), "P%d", i);
            h.Add(i, plate);
        }
        CHECK(h.m_nSpecialPlates == 15);
        std::strcpy(plate, "EXTRA");
        h.Add(99, plate);
        CHECK(h.m_nSpecialPlates == 15);
        CHECK(h.Find(99, out) == -1);
        CHECK(h.Find(14, out) == 14);
        CHECK(std::strcmp(out, "P14") == 0);
    }

    // Quirk: count > 15 / negative still writes slot[count].
    {
        Padded p;
        std::memset(&p, 0, sizeof(p));
        p.h.Init();
        p.h.m_nSpecialPlates = 16;
        std::strcpy(plate, "OVER");
        p.h.Add(77, plate);
        CHECK(p.h.m_nSpecialPlates == 17);
        TSpecialPlate* s16 = reinterpret_cast<TSpecialPlate*>(
            reinterpret_cast<char*>(&p.h) + 16 * 0x10);
        CHECK(s16->generatorIndex == 77);
        CHECK(std::strcmp(s16->plateText, "OVER") == 0);

        p.h.m_nSpecialPlates = -1;
        std::strcpy(plate, "UNDER");
        p.h.Add(55, plate);
        CHECK(p.h.m_nSpecialPlates == 0);
        TSpecialPlate* sNeg = reinterpret_cast<TSpecialPlate*>(
            reinterpret_cast<char*>(&p.h) - 0x10);
        CHECK(sNeg->generatorIndex == 55);
        CHECK(std::strcmp(sNeg->plateText, "UNDER") == 0);
    }

    // Quirk: unbounded strcpy — 15-char plate overruns
    // plateText[12] into the next slot's generatorIndex.
    {
        CSpecialPlateHandler h;
        h.Init();
        std::strcpy(plate, "0123456789ABCDE");
        h.Add(1, plate);
        CHECK(h.m_nSpecialPlates == 1);
        CHECK(std::memcmp(h.m_aSpecialPlates[0].plateText,
                          "0123456789ABCDE", 16) == 0);
        // Bytes 12..15 of the text land on slot 1's index:
        // 'C','D','E','\0' little-endian.
        CHECK(h.m_aSpecialPlates[1].generatorIndex ==
              (0x43 | (0x44 << 8) | (0x45 << 16)));
    }

    // Remove: swap-remove moves whole last slot down; the
    // vacated last slot keeps its old contents.
    {
        CSpecialPlateHandler h;
        h.Init();
        std::strcpy(plate, "AAA");
        h.Add(10, plate);
        std::strcpy(plate, "BBB");
        h.Add(20, plate);
        std::strcpy(plate, "CCC");
        h.Add(30, plate);
        h.Remove(0);
        CHECK(h.m_nSpecialPlates == 2);
        CHECK(h.m_aSpecialPlates[0].generatorIndex == 30);
        CHECK(std::strcmp(h.m_aSpecialPlates[0].plateText,
                          "CCC") == 0);
        CHECK(h.m_aSpecialPlates[2].generatorIndex == 30);
        CHECK(std::strcmp(h.m_aSpecialPlates[2].plateText,
                          "CCC") == 0);
        CHECK(h.Find(10, out) == -1);
        // Removing the last slot just clears + decrements.
        h.Remove(1);
        CHECK(h.m_nSpecialPlates == 1);
        CHECK(h.m_aSpecialPlates[1].generatorIndex == -1);
        CHECK(h.m_aSpecialPlates[1].plateText[0] == 0);
        CHECK(h.m_aSpecialPlates[1].plateText[1] == 'B');
    }

    // Remove no-ops: negative index, zero count.
    {
        CSpecialPlateHandler h;
        h.Init();
        std::strcpy(plate, "AAA");
        h.Add(10, plate);
        h.Remove(-1);
        CHECK(h.m_nSpecialPlates == 1);
        CHECK(h.m_aSpecialPlates[0].generatorIndex == 10);
        h.m_nSpecialPlates = 0;
        h.Remove(0);
        CHECK(h.m_nSpecialPlates == 0);
        CHECK(h.m_aSpecialPlates[0].generatorIndex == 10);
    }

    // Quirk: index >= count still clears that slot and
    // decrements; negative count decrements further.
    {
        Padded p;
        std::memset(&p, 0, sizeof(p));
        p.h.Init();
        std::strcpy(plate, "AAA");
        p.h.Add(10, plate);
        std::strcpy(plate, "BBB");
        p.h.Add(20, plate);
        TSpecialPlate* s20 = reinterpret_cast<TSpecialPlate*>(
            reinterpret_cast<char*>(&p.h) + 20 * 0x10);
        s20->generatorIndex = 123;
        s20->plateText[0] = 'Q';
        s20->plateText[1] = 'R';
        p.h.Remove(20);
        CHECK(p.h.m_nSpecialPlates == 1);
        CHECK(s20->generatorIndex == -1);
        CHECK(s20->plateText[0] == 0);
        CHECK(s20->plateText[1] == 'R');
        CHECK(p.h.m_aSpecialPlates[0].generatorIndex == 10);

        p.h.m_nSpecialPlates = -2;
        p.h.Remove(0);
        CHECK(p.h.m_nSpecialPlates == -3);
        CHECK(p.h.m_aSpecialPlates[0].generatorIndex == -1);
    }

    if (failures == 0)
        std::printf("test_special_plate_handler: all ok\n");
    return failures == 0 ? 0 : 1;
}
