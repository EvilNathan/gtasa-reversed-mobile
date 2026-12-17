// Host tests for TaskCarAccessoriesFree2 (SayJacking,
// SayJacked). Recording fakes for the three externals; all
// are already reversed elsewhere, so the stubs are weak
// (attribute in front). No libc/libm/std:: stubs, no vptr
// assertions: peds/vehicle are raw zeroed buffers, only
// their addresses (and +0x198 / +0x340 member addresses)
// matter. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

#include "game/Task/TaskCarAccessoriesFree2.h"

namespace {

struct Raw {
    alignas(16) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};

Raw g_ped, g_occupant, g_vehicle;
std::string g_order; // 'T' type query, 'F' female query, 'S' Say
int16 g_typeSeq[4] = {};
int g_typeCalls = 0;
void* g_typePtr = nullptr;
uint8 g_female = 0;
void* g_femalePtr = nullptr;
int16 g_sayResult = 0;
void* g_sayPed = nullptr;
uint16 g_sayId = 0;
uint32 g_sayDelay = 0;
float g_sayVolume = 0.0f;
uint8 g_sayTail[3] = {};

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Occupant() { return reinterpret_cast<CPed*>(g_occupant.b); }
CVehicle* Vehicle() { return reinterpret_cast<CVehicle*>(g_vehicle.b); }

void Reset(int16 type0, int16 type1, uint8 female, int16 sayResult) {
    g_order.clear();
    g_typeSeq[0] = type0;
    g_typeSeq[1] = type1;
    g_typeCalls = 0;
    g_typePtr = nullptr;
    g_female = female;
    g_femalePtr = nullptr;
    g_sayResult = sayResult;
    g_sayPed = nullptr;
    g_sayId = 0;
    g_sayDelay = 0;
    g_sayVolume = 0.0f;
    g_sayTail[0] = g_sayTail[1] = g_sayTail[2] = 0xFF;
}

void AssertSay(void* speaker, uint16 id, uint32 delay) {
    assert(g_sayPed == speaker);
    assert(g_sayId == id);
    assert(g_sayDelay == delay);
    assert(g_sayVolume == 1.0f);
    assert(g_sayTail[0] == 0 && g_sayTail[1] == 0 && g_sayTail[2] == 0);
    assert(g_typePtr == g_vehicle.b + 0x198);
}

} // namespace

// Weak: CAEVehicleAudioEntity::GetVehicleTypeForAudio is
// reversed in Audio/AEVehicleAudioEntity.cpp.
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* audio)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* audio) {
    g_order += 'T';
    g_typePtr = audio;
    assert(g_typeCalls < 4);
    return g_typeSeq[g_typeCalls++];
}

// Weak: CAEPedSpeechAudioEntity::IsPedFemaleForAudio is
// reversed in Audio/AEPedSpeechAudioEntity.cpp.
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* audio)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* audio) {
    g_order += 'F';
    g_femalePtr = audio;
    return g_female;
}

// Weak: CPed::Say is reversed in Peds/Ped.cpp.
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id, uint32 delay,
                                    float volume, uint8 a, uint8 b,
                                    uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id, uint32 delay,
                                    float volume, uint8 a, uint8 b,
                                    uint8 c) {
    g_order += 'S';
    g_sayPed = ped;
    g_sayId = id;
    g_sayDelay = delay;
    g_sayVolume = volume;
    g_sayTail[0] = a;
    g_sayTail[1] = b;
    g_sayTail[2] = c;
    return g_sayResult;
}

namespace {

void TestSayJacked() {
    // Type 0 -> 0x76, queried once.
    Reset(0, 0, 0, 0);
    assert(SayJacked(Ped(), Vehicle(), 123) == 1);
    assert(g_order == "TS");
    AssertSay(g_ped.b, 0x76, 123);

    // Any nonzero type -> 0x77, including -1 (low 16 bits set).
    Reset(2, 0, 0, 7);
    assert(SayJacked(Ped(), Vehicle(), 0) == 1);
    assert(g_order == "TS");
    AssertSay(g_ped.b, 0x77, 0);
    Reset(-1, 0, 0, 7);
    assert(SayJacked(Ped(), Vehicle(), 5) == 1);
    AssertSay(g_ped.b, 0x77, 5);

    // Say failure (-1) -> 0; other results -> 1.
    Reset(0, 0, 0, -1);
    assert(SayJacked(Ped(), Vehicle(), 0) == 0);
    Reset(0, 0, 0, -2);
    assert(SayJacked(Ped(), Vehicle(), 0) == 1);
}

void TestSayJacking() {
    // Type 1 -> 0x79, single query, no female check.
    Reset(1, 0, 1, 0);
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 42) == 1);
    assert(g_order == "TS");
    AssertSay(g_ped.b, 0x79, 42);

    // Type != 1 then nonzero on the second query -> 0x7C.
    Reset(2, 2, 1, 0);
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 0) == 1);
    assert(g_order == "TTS");
    AssertSay(g_ped.b, 0x7C, 0);
    Reset(0, 5, 0, 0);
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 0) == 1);
    assert(g_order == "TTS");
    AssertSay(g_ped.b, 0x7C, 0);

    // Second query zero -> occupant sex decides; the female
    // check runs on occupant+0x340, Say on the jacking ped.
    Reset(0, 0, 1, 0);
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 9) == 1);
    assert(g_order == "TTFS");
    assert(g_femalePtr == g_occupant.b + 0x340);
    AssertSay(g_ped.b, 0x7A, 9);
    Reset(2, 0, 0, 0); // first nonzero, second zero: still sex path
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 0) == 1);
    assert(g_order == "TTFS");
    AssertSay(g_ped.b, 0x7B, 0);

    // Say failure (-1) -> 0.
    Reset(1, 0, 0, -1);
    assert(SayJacking(Ped(), Occupant(), Vehicle(), 0) == 0);
    assert(g_order == "TS");
}

} // namespace

int main() {
    TestSayJacked();
    TestSayJacking();
    std::printf("test_task_car_accessories_free2: ok\n");
    return 0;
}
