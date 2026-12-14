// Host tests for CBug. No device, no game process; the buffer is
// parsed as the original writes it: {int32 id, uint32 size, payload}.
#include <cstdio>
#include <cstring>

#include "../source/game/Bugstar/Bug.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int32 ReadI32(const char* p) {
    int32 v;
    std::memcpy(&v, p, 4);
    return v;
}

static uint32 ReadU32(const char* p) {
    uint32 v;
    std::memcpy(&v, p, 4);
    return v;
}

// Check one field record at *off and advance past it.
static void CheckField(CBug& bug, unsigned int& off, int32 id,
                       const void* payload, uint32 size) {
    const char* msg = static_cast<const char*>(bug.GetMessage());
    CHECK(off + 8 + size <= bug.GetMessageSize());
    if (off + 8 + size > bug.GetMessageSize())
        return;
    CHECK(ReadI32(msg + off) == id);
    CHECK(ReadU32(msg + off + 4) == size);
    CHECK(std::memcmp(msg + off + 8, payload, size) == 0);
    off += 8 + size;
}

static void CheckStringField(CBug& bug, unsigned int& off, int32 id,
                             const char* payload) {
    // String payloads carry no NUL terminator in the original.
    CheckField(bug, off, id, payload,
               static_cast<uint32>(std::strlen(payload)));
}

int main() {
    // Fresh bug: empty, no-ops stay empty.
    {
        CBug bug;
        CHECK(bug.GetMessage() == nullptr);
        CHECK(bug.GetMessageSize() == 0);
        bug.EndField();
        bug.BeginCustomFieldData();
        CHECK(bug.GetMessage() == nullptr);
        CHECK(bug.GetMessageSize() == 0);
        bug.ClearBugBuffer();
        CHECK(bug.GetMessageSize() == 0);
    }

    // String / numeric setters append fields in call order.
    {
        CBug bug;
        bug.SetOwner("alice");
        bug.SetSeverity("high");
        bug.SetSummary("crash at %s (%d)", "spawn", 42);
        bug.SetProduct("GTASA");
        bug.SetPlatform(1);
        bug.SetVersion(0);
        bug.SetComponent(14);
        unsigned int off = 0;
        CheckStringField(bug, off, BUG_ASSIGNED_TO, "alice");
        CheckStringField(bug, off, BUG_SEVERITY, "high");
        CheckStringField(bug, off, BUG_SHORT_DESC, "crash at spawn (42)");
        CheckStringField(bug, off, BUG_PRODUCT, "GTASA");
        CheckStringField(bug, off, BUG_REP_PLATFORM, "1");
        CheckStringField(bug, off, BUG_VERSION, "0");
        CheckStringField(bug, off, BUG_COMPONENT, "14");
        CHECK(off == bug.GetMessageSize());

        // Clear frees and resets; the bug is reusable afterwards.
        bug.ClearBugBuffer();
        CHECK(bug.GetMessage() == nullptr);
        CHECK(bug.GetMessageSize() == 0);
        bug.SetOwner("");
        off = 0;
        CheckStringField(bug, off, BUG_ASSIGNED_TO, "");
        CHECK(bug.GetMessageSize() == 8);
    }

    // "%d" quirk: unsigned values above INT_MAX print negative.
    {
        CBug bug;
        bug.SetPlatform(0xFFFFFFFFu);
        bug.SetVersion(0x80000000u);
        unsigned int off = 0;
        CheckStringField(bug, off, BUG_REP_PLATFORM, "-1");
        CheckStringField(bug, off, BUG_VERSION, "-2147483648");
        CHECK(off == bug.GetMessageSize());
    }

    // Raw AppendData / SetField with binary payload (embedded NULs).
    {
        CBug bug;
        const char raw[] = {'a', '\0', 'b'};
        bug.AppendData(const_cast<char*>(raw), 3);
        const uint32 payload = 0xDEADBEEFu;
        bug.SetField(42, const_cast<uint32*>(&payload), 4);
        const char* msg = static_cast<const char*>(bug.GetMessage());
        CHECK(bug.GetMessageSize() == 3 + 8 + 4);
        CHECK(std::memcmp(msg, raw, 3) == 0);
        unsigned int off = 3;
        CheckField(bug, off, 42, &payload, 4);
        CHECK(off == bug.GetMessageSize());
    }

    // Custom field: BeginField header, length-prefixed data chunks,
    // 4-byte zero terminator from EndCustomFieldData.
    {
        CBug bug;
        bug.BeginField("pos", "vec3");
        bug.BeginCustomFieldData();
        const char chunk[] = {1, 2, 3, 4, 5};
        bug.AddCustomFieldData(const_cast<char*>(chunk), 5);
        bug.AddCustomFieldData(const_cast<char*>(chunk), 0);
        bug.EndCustomFieldData();
        bug.EndField();

        // BeginField payload: {int32 name_len, name, int32 type_len, type}
        char header[8 + 3 + 4];
        const int32 name_len = 3, type_len = 4;
        std::memcpy(header, &name_len, 4);
        std::memcpy(header + 4, "pos", 3);
        std::memcpy(header + 7, &type_len, 4);
        std::memcpy(header + 11, "vec3", 4);
        unsigned int off = 0;
        CheckField(bug, off, BUG_CUSTOMFIELDS, header, sizeof(header));

        const char* msg = static_cast<const char*>(bug.GetMessage());
        CHECK(ReadU32(msg + off) == 5);
        CHECK(std::memcmp(msg + off + 4, chunk, 5) == 0);
        off += 4 + 5;
        CHECK(ReadU32(msg + off) == 0); // empty chunk: length only
        off += 4;
        CHECK(ReadU32(msg + off) == 0); // terminator
        off += 4;
        CHECK(off == bug.GetMessageSize());
    }

    // AppendData of 0 bytes still allocates (new char[0] != nullptr),
    // and ClearBugBuffer then frees it.
    {
        CBug bug;
        bug.AppendData(nullptr, 0);
        CHECK(bug.GetMessage() != nullptr);
        CHECK(bug.GetMessageSize() == 0);
        bug.ClearBugBuffer();
        CHECK(bug.GetMessage() == nullptr);
        CHECK(bug.GetMessageSize() == 0);
    }

    // ClearBugBuffer quirk: with m_buff null it leaves m_buff_size
    // untouched (members are public here, protected in the original).
    {
        CBug bug;
        bug.m_buff_size = 7;
        bug.ClearBugBuffer();
        CHECK(bug.m_buff_size == 7);
        bug.m_buff_size = 0; // keep the dtor on the sane path
    }

    if (failures == 0)
        std::printf("test_bug: all checks passed\n");
    return failures != 0;
}
