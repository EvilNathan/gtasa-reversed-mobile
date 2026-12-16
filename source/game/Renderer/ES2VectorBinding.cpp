#include "ES2VectorBinding.h"

#include <cstring>

// ES2VectorBinding::Apply (0x263178, 472 bytes, weak in the
// original), reversed from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. TERAMATI: the body only enqueues
// {opcode numVals-1, index, 8-aligned payload slot} at the
// renderQueue producer cursor (mainWorkPointer, +0x420) and
// clears isDirty; no glUniform*, reserve, commit, Process or
// Flush. Quirks kept exactly (see the header): uniformID -1
// returns with isDirty still set, -2 passes the gate,
// numVals outside 1..4 enqueues nothing but clears isDirty,
// and the numVals 2..3 payloads never write value.arr[1]
// (unwritten slot bytes keep their previous stream contents).

// TU global (0x89A238), external; same declaration shape as
// ES2Shader.cpp. The cursor is reached by offset because
// RenderQueue.h conflicts with ES2Shader.h's minimal
// RenderQueue declaration (see the header).
extern void* renderQueue asm("renderQueue");

namespace {
char*& Cursor() {
    return *reinterpret_cast<char**>(
        static_cast<char*>(renderQueue) + 0x420);
}
void QueueWriteInt(uint32 value) {
    char*& cursor = Cursor();
    *reinterpret_cast<uint32*>(cursor) = value;
    cursor += 4;
}
char* QueueAlign8() {
    char*& cursor = Cursor();
    cursor = reinterpret_cast<char*>(
        (reinterpret_cast<uintptr_t>(cursor) + 7) &
        ~(uintptr_t)7);
    return cursor;
}
void QueueWriteFloat(char* at, float value) {
    *reinterpret_cast<float*>(at) = value;
}
} // namespace

__attribute__((weak)) void ES2VectorBinding::Apply(uint32 index) {
    if (!isDirty)
        return;
    if (uniformID == -1)
        return;
    switch (numVals) {
    case 1: {
        QueueWriteInt(0);
        QueueWriteInt(index);
        char* payload = QueueAlign8();
        QueueWriteFloat(payload, value.arr[0]);
        Cursor() = payload + 8;
        break;
    }
    case 2: {
        QueueWriteInt(1);
        QueueWriteInt(index);
        char* payload = QueueAlign8();
        // Quirk: arr[1] is not written; payload+4..+7 keep
        // their previous stream bytes.
        QueueWriteFloat(payload, value.arr[0]);
        Cursor() = payload + 8;
        break;
    }
    case 3: {
        QueueWriteInt(2);
        QueueWriteInt(index);
        char* payload = QueueAlign8();
        // Quirk: arr[2] at +8, arr[0] at +0 (that store
        // order); arr[1] and the +4/+12 gaps are not written.
        QueueWriteFloat(payload + 8, value.arr[2]);
        QueueWriteFloat(payload, value.arr[0]);
        Cursor() = payload + 16;
        break;
    }
    case 4: {
        QueueWriteInt(3);
        QueueWriteInt(index);
        char* payload = QueueAlign8();
        std::memcpy(payload, value.arr, sizeof(float) * 4);
        Cursor() = payload + 16;
        break;
    }
    default:
        break;
    }
    isDirty = false;
}
