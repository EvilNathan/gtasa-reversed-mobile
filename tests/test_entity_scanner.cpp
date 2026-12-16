// Host tests for CEntityScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols (CEntity
// reference methods, CWorld statics/ClearScanCodes) are weak
// (front, out-of-line) so real definitions win when linked;
// FindPlayerPed is unreversed, so its stub is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted.
#undef NDEBUG
#include "../source/game/Peds/EntityScanner.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::pair<void*, void*>> cleanUpCalls;
static std::vector<std::pair<void*, void*>> registerCalls;
static int clearScanCodesCalls = 0;
static void* stubPlayer = nullptr;

// ---- weak globals: defined by reversed World.cpp ----
extern "C" __attribute__((weak)) alignas(8) char
    stubRepeatSectors[256 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE") = {};
extern "C" __attribute__((weak)) uint16 stubCurrentScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE") = 0;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) void
stub_CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void
stub_CleanUpOldReference(void* self, void* slot) {
    cleanUpCalls.emplace_back(self, slot);
}
extern "C" __attribute__((weak)) void
stub_RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void
stub_RegisterReference(void* self, void* slot) {
    registerCalls.emplace_back(self, slot);
}
extern "C" __attribute__((weak)) void stub_ClearScanCodes()
    asm("_ZN6CWorld14ClearScanCodesEv");
extern "C" __attribute__((weak)) void stub_ClearScanCodes() {
    clearScanCodesCalls++;
}

// ---- strong stub: FindPlayerPed is unreversed ----
extern "C" void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
extern "C" void* stub_FindPlayerPed(int32 player) {
    CHECK(player == -1);
    return stubPlayer;
}

namespace {

// Fake ped/entity storage: position +0x08, matrix +0x18,
// scan code +0x48, intelligence +0x538, ped state +0x54C.
struct FakeEntity {
    alignas(8) uint8 bytes[0x560] = {};
    void SetPos(float x, float y, float z) {
        float pos[3] = {x, y, z};
        std::memcpy(bytes + 0x8, pos, sizeof(pos));
    }
    void SetMatrixPos(float x, float y, float z) {
        float pos[3] = {x, y, z};
        std::memcpy(matrix + 0x30, pos, sizeof(pos));
        void* mat = matrix;
        std::memcpy(bytes + 0x18, &mat, sizeof(mat));
    }
    uint16 ScanCode() const {
        uint16 code;
        std::memcpy(&code, bytes + 0x48, sizeof(code));
        return code;
    }
    void SetState(int32 state) {
        std::memcpy(bytes + 0x54C, &state, sizeof(state));
    }
    CEntity* AsEntity() {
        return reinterpret_cast<CEntity*>(bytes);
    }
    alignas(8) uint8 matrix[0x50] = {};
};

struct FakePed {
    FakeEntity entity;
    alignas(8) uint8 intelligence[0x180] = {};
    FakePed(float hearing, float seeing) {
        entity.SetPos(25.0f, 25.0f, 0.0f); // sector (60, 60)
        void* intel = intelligence;
        std::memcpy(entity.bytes + 0x538, &intel, sizeof(intel));
        std::memcpy(intelligence + 0x168, &hearing, sizeof(hearing));
        std::memcpy(intelligence + 0x16C, &seeing, sizeof(seeing));
    }
    CPed& AsPed() {
        return *reinterpret_cast<CPed*>(entity.bytes);
    }
};

struct Node {
    void* item;
    Node* next;
    void* prev;
};

// Sector (60, 60) is the only one overlapped at range <= 15
// from (25, 25); repeat-sector index ((60&15)<<4)|(60&15).
constexpr int kSector = ((60 & 15) << 4) | (60 & 15);

void SetListHead(int32 scanType, Node* head) {
    void* ptr = head;
    std::memcpy(stubRepeatSectors + kSector * 0x18 + scanType * 8,
                &ptr, sizeof(ptr));
}

void ResetWorld() {
    std::memset(stubRepeatSectors, 0, sizeof(stubRepeatSectors));
    stubCurrentScanCode = 0;
    cleanUpCalls.clear();
    registerCalls.clear();
    clearScanCodesCalls = 0;
    stubPlayer = nullptr;
}

} // namespace

int main() {
    // Ctor / statics.
    {
        CEntityScanner scanner;
        CHECK(CEntityScanner::ms_iScanPeriod == 16);
        CHECK(scanner.m_timer.m_iCount == 0);
        CHECK(scanner.m_timer.m_iPeriod == 16);
        for (CEntity* entity : scanner.m_entities)
            CHECK(entity == nullptr);
        CHECK(scanner.m_pClosestEntity == nullptr);
    }

    // Clear + dtor clean up every slot, timer untouched.
    ResetWorld();
    void* bBytes = nullptr;
    {
        FakeEntity a, b;
        bBytes = b.bytes;
        CEntityScanner scanner;
        scanner.m_entities[0] = a.AsEntity();
        scanner.m_entities[15] = b.AsEntity();
        scanner.m_pClosestEntity = a.AsEntity();
        scanner.m_timer.m_iCount = 7;
        scanner.Clear();
        CHECK(cleanUpCalls.size() == 3);
        CHECK(cleanUpCalls[0].first == a.bytes);
        CHECK(cleanUpCalls[0].second == &scanner.m_entities[0]);
        CHECK(cleanUpCalls[1].first == b.bytes);
        CHECK(cleanUpCalls[2].second == &scanner.m_pClosestEntity);
        CHECK(scanner.m_entities[0] == nullptr);
        CHECK(scanner.m_entities[15] == nullptr);
        CHECK(scanner.m_pClosestEntity == nullptr);
        CHECK(scanner.m_timer.m_iCount == 7);
        scanner.m_entities[3] = b.AsEntity();
    } // dtor cleans slot 3
    CHECK(cleanUpCalls.size() == 4);
    CHECK(cleanUpCalls[3].first == bBytes);

    // Timer gate: only an old count of 0 scans; the count
    // wraps period -> 1 and never returns to 0 (quirk).
    ResetWorld();
    {
        FakePed ped(15.0f, 15.0f);
        FakeEntity near;
        near.SetPos(26.0f, 25.0f, 0.0f);
        Node node{near.bytes, nullptr, nullptr};
        SetListHead(CEntityScanner::VEHICLE_SCAN, &node);
        CEntityScanner scanner;
        scanner.m_timer.m_iCount = 1;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_timer.m_iCount == 2);
        CHECK(scanner.m_entities[0] == nullptr);
        scanner.m_timer.m_iCount = 16;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_timer.m_iCount == 1);
        CHECK(scanner.m_entities[0] == nullptr);
        scanner.m_timer.m_iCount = 0;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_timer.m_iCount == 1);
        CHECK(scanner.m_entities[0] == near.AsEntity());
        // Second call is gated out, results survive.
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_entities[0] == near.AsEntity());
    }

    // Sorted insert, closest, registration, scan-code stamps,
    // range = max(hearing, seeing), exact-range exclusion.
    ResetWorld();
    {
        FakePed ped(10.0f, 15.0f);
        FakeEntity far, near, mid, edge, outside;
        far.SetPos(28.0f, 25.0f, 0.0f);    // dist 3
        near.SetPos(26.0f, 25.0f, 0.0f);   // dist 1
        mid.SetPos(25.0f, 27.0f, 0.0f);    // dist 2
        edge.SetPos(40.0f, 25.0f, 0.0f);   // dist 15 == range
        outside.SetPos(45.0f, 25.0f, 0.0f);
        Node n5{outside.bytes, nullptr, nullptr};
        Node n4{edge.bytes, &n5, nullptr};
        Node n3{mid.bytes, &n4, nullptr};
        Node n2{near.bytes, &n3, nullptr};
        Node n1{far.bytes, &n2, nullptr};
        SetListHead(CEntityScanner::VEHICLE_SCAN, &n1);
        CEntityScanner scanner;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_entities[0] == near.AsEntity());
        CHECK(scanner.m_entities[1] == mid.AsEntity());
        CHECK(scanner.m_entities[2] == far.AsEntity());
        CHECK(scanner.m_entities[3] == nullptr);
        CHECK(scanner.m_pClosestEntity == near.AsEntity());
        CHECK(registerCalls.size() == 4);
        CHECK(registerCalls[0].second == &scanner.m_entities[0]);
        CHECK(registerCalls[3].first == near.bytes);
        CHECK(registerCalls[3].second == &scanner.m_pClosestEntity);
        CHECK(stubCurrentScanCode == 1);
        CHECK(ped.entity.ScanCode() == 1);
        CHECK(near.ScanCode() == 1);
        CHECK(edge.ScanCode() == 1); // stamped though excluded
        CHECK(outside.ScanCode() == 1);

        // Re-scan (count reset by hand) cleans the old slots.
        cleanUpCalls.clear();
        scanner.m_timer.m_iCount = 0;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(cleanUpCalls.size() == 4); // 3 slots + closest
        CHECK(scanner.m_entities[0] == near.AsEntity());
        CHECK(stubCurrentScanCode == 2);
    }

    // Dedup by scan code, equal-distance stability, matrix
    // position wins over placement position.
    ResetWorld();
    {
        FakePed ped(15.0f, 15.0f);
        FakeEntity a, b;
        a.SetPos(100.0f, 100.0f, 0.0f);
        a.SetMatrixPos(27.0f, 25.0f, 0.0f); // dist 2 via matrix
        b.SetPos(23.0f, 25.0f, 0.0f);       // dist 2
        Node n3{a.bytes, nullptr, nullptr};  // duplicate of a
        Node n2{b.bytes, &n3, nullptr};
        Node n1{a.bytes, &n2, nullptr};
        SetListHead(CEntityScanner::OBJECT_SCAN, &n1);
        CEntityScanner scanner;
        scanner.ScanForEntitiesInRange(CEntityScanner::OBJECT_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_entities[0] == a.AsEntity());
        CHECK(scanner.m_entities[1] == b.AsEntity());
        CHECK(scanner.m_entities[2] == nullptr);
    }

    // PED_SCAN skips state-55 peds unless the scanner is the
    // player; VEHICLE_SCAN ignores the state.
    ResetWorld();
    {
        FakePed ped(15.0f, 15.0f);
        FakeEntity dead, alive;
        dead.SetPos(26.0f, 25.0f, 0.0f);
        dead.SetState(55);
        alive.SetPos(27.0f, 25.0f, 0.0f);
        alive.SetState(54);
        Node n2{alive.bytes, nullptr, nullptr};
        Node n1{dead.bytes, &n2, nullptr};
        SetListHead(CEntityScanner::PED_SCAN, &n1);
        SetListHead(CEntityScanner::VEHICLE_SCAN, &n1);
        CEntityScanner scanner;
        scanner.ScanForEntitiesInRange(CEntityScanner::PED_SCAN,
                                       ped.AsPed());
        CHECK(scanner.m_entities[0] == alive.AsEntity());
        CHECK(scanner.m_entities[1] == nullptr);

        ResetWorld();
        stubCurrentScanCode = 10; // entities already stamped 1
        SetListHead(CEntityScanner::PED_SCAN, &n1);
        stubPlayer = ped.entity.bytes;
        CEntityScanner playerScanner;
        playerScanner.ScanForEntitiesInRange(
            CEntityScanner::PED_SCAN, ped.AsPed());
        CHECK(playerScanner.m_entities[0] == dead.AsEntity());
        CHECK(playerScanner.m_entities[1] == alive.AsEntity());

        ResetWorld();
        stubCurrentScanCode = 20;
        SetListHead(CEntityScanner::VEHICLE_SCAN, &n1);
        CEntityScanner vehicleScanner;
        vehicleScanner.ScanForEntitiesInRange(
            CEntityScanner::VEHICLE_SCAN, ped.AsPed());
        CHECK(vehicleScanner.m_entities[0] == dead.AsEntity());
    }

    // Scan-code wrap: 0xFFFE hands out 0xFFFF with no clear;
    // 0xFFFF clears and hands out 1.
    ResetWorld();
    {
        FakePed ped(15.0f, 15.0f);
        CEntityScanner scanner;
        stubCurrentScanCode = 0xFFFE;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(stubCurrentScanCode == 0xFFFF);
        CHECK(clearScanCodesCalls == 0);
        CHECK(scanner.m_pClosestEntity == nullptr);
        scanner.m_timer.m_iCount = 0;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        CHECK(stubCurrentScanCode == 1);
        CHECK(clearScanCodesCalls == 1);
        CHECK(ped.entity.ScanCode() == 1);
    }

    // Cap: 20 candidates keep the nearest 16, sorted.
    ResetWorld();
    {
        FakePed ped(15.0f, 15.0f);
        FakeEntity entities[20];
        Node nodes[20];
        for (int i = 0; i < 20; ++i) {
            // distances 20..1 in list order (farthest first),
            // all inside range via the z axis would leave the
            // sector; use x offsets up to 14 then y offsets.
            const float d = static_cast<float>(20 - i) * 0.5f;
            entities[i].SetPos(25.0f + d, 25.0f, 0.0f);
            nodes[i] = {entities[i].bytes,
                        i + 1 < 20 ? &nodes[i + 1] : nullptr,
                        nullptr};
        }
        SetListHead(CEntityScanner::VEHICLE_SCAN, &nodes[0]);
        CEntityScanner scanner;
        scanner.ScanForEntitiesInRange(CEntityScanner::VEHICLE_SCAN,
                                       ped.AsPed());
        for (int i = 0; i < 16; ++i)
            CHECK(scanner.m_entities[i] ==
                  entities[19 - i].AsEntity());
        CHECK(scanner.m_pClosestEntity == entities[19].AsEntity());
        CHECK(registerCalls.size() == 17);
    }

    if (failures == 0)
        std::printf("test_entity_scanner: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
