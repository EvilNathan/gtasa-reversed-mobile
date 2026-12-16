#include "BugstarPC.h"

#include <cstdio>

// Reimplemented from arm64 disassembly of the locked target build
// (Bugstar/BugstarPC.cpp): Init 0x49E744, ReadConfigData
// 0x49E758, D0 0x49E8DC (inline in the header). PLT calls resolved
// via .rela.plt JUMP_SLOTs (TERAMATI): operator new[] (_Znam),
// fopen, fgetc, fclose, operator delete[] (_ZdaPv). Strings
// TERAMATI: "bugstar.cnf" @ 0x74ED09, "r" @ 0x745FD1.
//
// Quirks kept:
// - Init hard-codes m_port = 0xDA2 (3490), then tail-calls the
//   virtual ReadConfigData (vtable slot +0x20 from the address
//   point), so a subclass override runs instead.
// - ReadConfigData allocates the 100-byte line buffer BEFORE
//   fopen and leaks it when fopen fails (early ret, no delete[]).
// - Exactly four lines are read, whatever the file holds; a 5th
//   line is never touched. Each line keeps its trailing '\n'
//   (the NUL goes after it), which ParseParameterLine relies on
//   as its value terminator.
// - No EOF or bounds check: fgetc returning EOF stores 0xFF and
//   keeps going, and a line longer than 100 bytes overruns the
//   heap buffer. ParseParameterLine is called through the vtable
//   (slot +0x28), not directly.

void CBugstarPC::Init() {
    m_port = 3490;
    ReadConfigData();
}

void CBugstarPC::ReadConfigData() {
    char* buff = new char[100];
    std::FILE* file = std::fopen("bugstar.cnf", "r");
    if (!file)
        return; // quirk: buff leaked
    for (int line = 0; line < 4; line++) {
        int i = 0;
        int c;
        do {
            c = std::fgetc(file);
            buff[i++] = static_cast<char>(c);
        } while ((c & 0xFF) != '\n');
        buff[i] = '\0'; // after the '\n', not over it
        ParseParameterLine(buff);
    }
    std::fclose(file);
    delete[] buff;
}
