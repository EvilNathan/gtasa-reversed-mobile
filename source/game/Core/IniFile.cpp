// CIniFile::LoadIniFile 0x4D70FC (256 bytes) reimplemented
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Behaviour (TERAMATI): SetDir("") unconditionally, then
// OpenFile("gta3.ini", "r"). On success the first two lines
// are read into the shared gString buffer (0xBC0CE8, 0x160
// bytes) with a 200-byte ReadLine limit and each parsed with
// sscanf("%f") into PedNumberMultiplier then
// CarNumberMultiplier, each clamped to [0.5f, 3.0f] via
// fmaxnm/fminnm (std::fmax/std::fmin, INFERENSI for the
// source spelling). The file is then closed. Whether or not
// the file opened, CPopulation::MaxNumberOfPedsInUse is set
// to 25 and CCarCtrl::MaxNumberOfCarsInUse to 12.
//
// Quirks kept as-is (TERAMATI):
//  - The Max* assignments are plain constants, NOT scaled by
//    the multipliers just read; the multipliers are applied
//    elsewhere (where: BELUM TERBUKTI from this function).
//  - If OpenFile fails (handle 0) the multipliers are left
//    completely untouched -- not reset, not clamped -- but
//    the Max* assignments still run.
//  - ReadLine and sscanf return values are ignored: an
//    unparsable or missing line leaves the previous
//    multiplier value in place, which is then still clamped.
//  - Only the first token of each of the first two lines is
//    read; labels or extra tokens make sscanf fail or are
//    ignored. No comment/section handling.
//  - CloseFile's return value is ignored.

#include "IniFile.h"

#include <cmath>
#include <cstdio>

#include "../Peds/Population.h"    // CPopulation (canonical)
#include "../Vehicles/CarCtrl.h"   // CCarCtrl (canonical)
#include "FileMgr.h"               // CFileMgr (canonical)

extern char gString[] asm("gString"); // 0xBC0CE8

float CIniFile::PedNumberMultiplier = 1.0f; // 0x885DA4
float CIniFile::CarNumberMultiplier = 1.0f; // 0x885DA8

void CIniFile::LoadIniFile() {
    CFileMgr::SetDir("");
    unsigned long long file =
        CFileMgr::OpenFile("gta3.ini", "r");
    if (file) {
        CFileMgr::ReadLine(file, gString, 200);
        std::sscanf(gString, "%f", &PedNumberMultiplier);
        PedNumberMultiplier =
            std::fmin(std::fmax(PedNumberMultiplier, 0.5f),
                      3.0f);
        CFileMgr::ReadLine(file, gString, 200);
        std::sscanf(gString, "%f", &CarNumberMultiplier);
        CarNumberMultiplier =
            std::fmin(std::fmax(CarNumberMultiplier, 0.5f),
                      3.0f);
        CFileMgr::CloseFile(file);
    }
    CPopulation::MaxNumberOfPedsInUse = 25;
    CCarCtrl::MaxNumberOfCarsInUse = 12;
}
