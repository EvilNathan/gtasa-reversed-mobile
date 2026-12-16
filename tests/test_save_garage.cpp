// Host tests for CSaveGarage (reversed, not device-verified).
// No game externals to stub: the bodies only call strcpy
// (libc, never stubbed). CHECK stays live under -DNDEBUG.

#include "../source/game/Buildings/SaveGarage.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

static unsigned char Byte(const void* p, int off) {
    return static_cast<const unsigned char*>(p)[off];
}

int main() {
    CGarage garage;
    std::memset(&garage, 0x5A, sizeof(garage));
    garage.BaseX = 1.5f;  garage.BaseY = -2.5f; garage.BaseZ = 3.25f;
    garage.Delta1X = 4.0f; garage.Delta1Y = 5.0f;
    garage.Delta2X = 6.0f; garage.Delta2Y = 7.0f;
    garage.CeilingZ = 8.5f;
    garage.Delta1Length = 9.0f; garage.Delta2Length = 10.0f;
    garage.MinX = -11.0f; garage.MaxX = 12.0f;
    garage.MinY = -13.0f; garage.MaxY = 14.0f;
    garage.Openness = 0.75f;
    garage.TimeOfNextEvent = 0xDEADBEEFu;
    garage.pCarToCollect =
        reinterpret_cast<CAutomobile*>(static_cast<uintptr_t>(0x1234));
    std::memcpy(garage.Name, "ABC\0ZZZZ", 8); // junk after NUL
    garage.Type = 7; garage.State = 2; garage.OriginalType = 9;
    std::memset(&garage.Flags, 0, 1);
    garage.Flags.bRotatyDoor = 1;   // bit 3
    garage.Flags.bFreeResprays = 1; // bit 7

    CSaveGarage save;
    std::memset(&save, 0xAA, sizeof(save));
    save.CopyGarageIntoSaveGarage(&garage);

    CHECK(save.Type == 7 && save.State == 2 && save.OriginalType == 9);
    CHECK(Byte(&save, 0x02) == 0x88);       // Flags byte verbatim
    CHECK(Byte(&save, 0x03) == 0xAA);       // pad never written
    CHECK(save.BaseX == 1.5f && save.BaseY == -2.5f && save.BaseZ == 3.25f);
    CHECK(save.Delta1X == 4.0f && save.Delta1Y == 5.0f);
    CHECK(save.Delta2X == 6.0f && save.Delta2Y == 7.0f);
    CHECK(save.CeilingZ == 8.5f);
    CHECK(save.Delta1Length == 9.0f && save.Delta2Length == 10.0f);
    CHECK(save.MinX == -11.0f && save.MaxX == 12.0f);
    CHECK(save.MinY == -13.0f && save.MaxY == 14.0f);
    CHECK(save.Openness == 0.75f);
    CHECK(save.TimeOfNextEvent == 0xDEADBEEFu);
    CHECK(std::strcmp(save.Name, "ABC") == 0);
    CHECK(Byte(&save, 0x44 + 4) == 0xAA);   // strcpy stops at NUL
    CHECK(Byte(&save, 0x4D) == 0xAA && Byte(&save, 0x4F) == 0xAA);

    // Out: into a sentinel garage; pCar nulled, audio untouched.
    CGarage out;
    std::memset(&out, 0x3C, sizeof(out));
    out.pCarToCollect =
        reinterpret_cast<CAutomobile*>(static_cast<uintptr_t>(0x5678));
    save.CopyGarageOutOfSaveGarage(&out);

    CHECK(out.Type == 7 && out.State == 2 && out.OriginalType == 9);
    CHECK(Byte(&out, 0x52) == 0x88);
    CHECK(out.BaseX == 1.5f && out.BaseY == -2.5f && out.BaseZ == 3.25f);
    CHECK(out.Delta1X == 4.0f && out.Delta2Y == 7.0f);
    CHECK(out.CeilingZ == 8.5f && out.Openness == 0.75f);
    CHECK(out.MinX == -11.0f && out.MaxY == 14.0f);
    CHECK(out.TimeOfNextEvent == 0xDEADBEEFu);
    CHECK(out.pCarToCollect == nullptr);    // quirk: always nulled
    CHECK(std::strcmp(out.Name, "ABC") == 0);
    CHECK(Byte(&out, 0x48 + 4) == 0x3C);    // strcpy stops at NUL
    CHECK(Byte(&out, 0x54) == 0x3C);        // door audio untouched
    CHECK(Byte(&out, 0xF3) == 0x3C);

    if (failures == 0)
        std::printf("test_save_garage: all checks passed\n");
    return failures ? 1 : 0;
}
