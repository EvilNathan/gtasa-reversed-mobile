#pragma once

#include "../../core/Types.h" // VALIDATE_SIZE

// Telemetry::SendTelemetry — the one ledger Telemetry symbol
// (_ZN9Telemetry13SendTelemetryEv at 0x36B950, 660 bytes),
// reversed from the arm64 disassembly + DWARF of the locked
// target (SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked.
//
// Layout (TERAMATI, DWARF FrontEnd/Telemetry.h:112): empty
// class, byte_size 1, no instance members, no vtable. Its
// other members are static and not declared here (out of
// scope): static int TelemetryData[4] (:114),
// AddTelemetry(enumTele, int) (:116), ClearTelemetry()
// (:117). SendTelemetry (:119) has no `this` parameter in
// DWARF, i.e. it is static (TERAMATI).
class Telemetry {
public:
    static void SendTelemetry(); // 0x36B950
};

VALIDATE_SIZE(Telemetry, 1);
