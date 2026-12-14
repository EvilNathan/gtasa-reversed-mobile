#pragma once

#include "../../core/Types.h"

// CDirectory — Core/Directory.cpp in the original (DWARF decl
// Directory.h:13, byte_size 0x18; DirectoryInfo at :16, 0x20).
// All 13 ledger symbols (10 unique addresses, C1/C2 and D1/D2
// aliases) reimplemented in Directory.cpp from the arm64
// disassembly at 0x4CA0B8..0x4CA468 of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (see ledger).
//
// Quirks kept as-is (TERAMATI):
//  - The default constructor zeroes only m_pDirInfo/m_size/
//    m_number; m_bOwnBuffer is left uninitialized.
//  - ReadDirFile appends to whatever is already present
//    (m_number is not reset), reads the 4-byte ident via
//    CFileMgr::ReadBytes but the count and entries via
//    OS_FileRead directly, and never checks the file handle.
//  - WriteDirFile writes only the raw entries — no ident or
//    count header — so its output is not a readable .dir file.
//  - FindItem reports DirectoryInfo::size, not realSize.
//  - AddItem on a full directory just puts() a message whose
//    text ("Too many objects without modelinfo structures")
//    does not mention directories at all.
//
// Integration conflict (do not edit that file from here):
// Core/Streaming.h still carries its own declaration-only
// CDirectory (with FindItem(const char*) wrongly returning
// bool; DWARF says DirectoryInfo*) — dedupe by including this
// header when integrating. Empty()/IsEmpty() are declared in
// DWARF (Directory.h:37/38) but have no symbol in the locked
// build (inlined or dead; BELUM TERBUKTI which), so they are
// declared without bodies here.

class CDirectory {
public:
    struct DirectoryInfo { // size 0x20, DWARF Directory.h:16
        uint32 posn;       // 0x00
        uint16 size;       // 0x04
        uint16 realSize;   // 0x06
        char name[24];     // 0x08
    };

    DirectoryInfo* m_pDirInfo; // 0x00
    int32 m_size;              // 0x08
    int32 m_number;            // 0x0C
    bool m_bOwnBuffer;         // 0x10

    CDirectory();           // 0x4CA0B8
    CDirectory(int32 size); // 0x4CA0C0
    ~CDirectory();          // 0x4CA108
    void Init(int32 size, void* buffer); // 0x4CA124
    void AddItem(const DirectoryInfo& item); // 0x4CA134
    void ReadDirFile(const char* filename);  // 0x4CA174
    bool WriteDirFile(const char* filename); // 0x4CA278
    bool FindItem(const char* name, uint32& posn,
                  uint32& size); // 0x4CA334
    bool FindItem(uint32 hash, uint32& posn,
                  uint32& size); // 0x4CA3C8
    DirectoryInfo* FindItem(const char* name); // 0x4CA2D4
    void Empty();   // no symbol in locked build
    bool IsEmpty(); // no symbol in locked build
};

VALIDATE_SIZE(CDirectory::DirectoryInfo, 0x20);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, posn, 0x0);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, size, 0x4);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, realSize, 0x6);
VALIDATE_OFFSET(CDirectory::DirectoryInfo, name, 0x8);
VALIDATE_SIZE(CDirectory, 0x18);
VALIDATE_OFFSET(CDirectory, m_pDirInfo, 0x0);
VALIDATE_OFFSET(CDirectory, m_size, 0x8);
VALIDATE_OFFSET(CDirectory, m_number, 0xC);
VALIDATE_OFFSET(CDirectory, m_bOwnBuffer, 0x10);
