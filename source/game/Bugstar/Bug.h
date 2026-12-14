#pragma once

#include "../../core/Types.h"

// Anonymous enums from Bugstar/bugstarinterface.h (DWARF: MSG_* at
// line 6, BUG_* field ids at line 13; neither enum has a DWARF name).
enum {
    MSG_BUG = 0,
    MSG_USER = 1000,
};

enum {
    BUG_ASSIGNED_TO = 0,
    BUG_ID = 1,
    BUG_NUMBER = 2,
    BUG_REPORTER = 3,
    BUG_ATTEMPTS = 4,
    BUG_VERIFICATIONS = 5,
    BUG_SEVERITY = 6,
    BUG_STATUS = 7,
    BUG_CREATION_TS = 8,
    BUG_SHORT_DESC = 9,
    BUG_PRODUCT = 10,
    BUG_REP_PLATFORM = 11,
    BUG_VERSION = 12,
    BUG_FIXED_IN_VERSION = 13,
    BUG_COMPONENT = 14,
    BUG_RESOLUTION = 15,
    BUG_DESCRIPTION = 16,
    BUG_CUSTOMFIELDS = 17,
};

// CBug — Bugstar/BugstarInterface.cpp in the original (DWARF decl
// bugstarinterface.h:37, size 0x10, m_buff void* at 0x0 line 71,
// m_buff_size unsigned int at 0x8 line 72, both protected there).
// All 17 ledger symbols reimplemented in Bug.cpp from the arm64
// disassembly at 0x49D060..0x49DB7C. Status: reversed, NOT yet
// verified on device.
//
// The message is a grow-only byte buffer of field records
// {int32 id, uint32 size, payload[size]} appended by SetField; string
// payloads carry no NUL terminator (TERAMATI: strlen length only).
//
// Ctor/dtor have no ledger symbols: both inline in the header
// (INFERENSI from DWARF decl lines 40/41 with no linkage name, the
// inlined ~CBug -> ClearBugBuffer call at header line 43 in
// CBugstarInterface::CreateBug, and that function's AppendData
// inlining constant-folding m_buff == nullptr / m_buff_size == 0).
class CBug {
public:
    // Protected in the original (DWARF); public here like CVector so
    // VALIDATE_OFFSET can name them. Layout/mangling unaffected.
    void* m_buff;           // 0x00
    unsigned int m_buff_size; // 0x08
    // 0x0C: tail padding to the DWARF size 0x10.

    CBug() : m_buff(nullptr), m_buff_size(0) {}
    ~CBug() { ClearBugBuffer(); }

    void SetField(int id, void* data, unsigned int size);
    void AppendData(void* data, unsigned int size);
    void ClearBugBuffer();
    void* GetMessage();
    unsigned int GetMessageSize();

    void SetOwner(const char* val);    // BUG_ASSIGNED_TO
    void SetSeverity(const char* val); // BUG_SEVERITY
    void SetSummary(const char* val, ...); // BUG_SHORT_DESC, vsprintf
    void SetProduct(const char* val);  // BUG_PRODUCT
    void SetPlatform(unsigned int val);  // BUG_REP_PLATFORM, "%d"
    void SetVersion(unsigned int val);   // BUG_VERSION, "%d"
    void SetComponent(unsigned int val); // BUG_COMPONENT, "%d"

    void BeginField(const char* name, const char* dtype);
    void EndField(); // empty in the original (single ret)
    void BeginCustomFieldData(); // empty in the original (single ret)
    void EndCustomFieldData();   // appends a 4-byte zero terminator
    void AddCustomFieldData(void* data, unsigned int size);
};

VALIDATE_SIZE(CBug, 0x10);
VALIDATE_OFFSET(CBug, m_buff, 0x0);
VALIDATE_OFFSET(CBug, m_buff_size, 0x8);
