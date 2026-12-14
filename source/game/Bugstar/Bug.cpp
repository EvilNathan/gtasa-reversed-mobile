#include "Bug.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

// Reimplemented from arm64 disassembly of the locked target build
// (Bugstar/BugstarInterface.cpp, DWARF lines in parentheses):
//   AppendData 0x49D060 (11), SetField 0x49D0F4 (25),
//   ClearBugBuffer 0x49D1C0 (44), GetMessage 0x49D1F0,
//   GetMessageSize 0x49D1F8, SetOwner 0x49D200 (68),
//   SetSeverity 0x49D2C8 (75), SetSummary 0x49D394 (82),
//   SetProduct 0x49D4F0 (96), SetPlatform 0x49D5BC (103),
//   SetVersion 0x49D6D0 (114), SetComponent 0x49D7E4 (125),
//   BeginField 0x49D8F8 (137), EndField 0x49DA38 (ret),
//   BeginCustomFieldData 0x49DA3C (ret),
//   EndCustomFieldData 0x49DA40 (188),
//   AddCustomFieldData 0x49DAB8 (196)
//
// PLT calls resolved via .rela.plt (TERAMATI): operator new[]
// (_Znam), operator delete[] (_ZdaPv), memset, memcpy, strlen,
// sprintf, vsprintf. No game global is touched.
//
// Quirks kept: every append reallocates and copies the whole buffer
// (no capacity); the new buffer is memset to 0 before copying;
// string fields store strlen bytes with no NUL; SetPlatform /
// SetVersion / SetComponent format the unsigned value with "%d"
// (rodata 0x7646A4), so values above INT_MAX print negative;
// SetSummary vsprintf's into a fixed char[2048] with no bound;
// ClearBugBuffer only resets m_buff_size when m_buff is non-null.

void CBug::AppendData(void* data, unsigned int size) {
    char* tmp = new char[m_buff_size + size];
    std::memset(tmp, 0, m_buff_size + size);
    std::memcpy(tmp, m_buff, m_buff_size);
    std::memcpy(tmp + m_buff_size, data, size);
    if (m_buff)
        delete[] static_cast<char*>(m_buff);
    m_buff_size += size;
    m_buff = tmp;
}

void CBug::SetField(int id, void* data, unsigned int size) {
    int new_size = static_cast<int>(size + 8);
    char* tmp = new char[new_size];
    *reinterpret_cast<int*>(tmp) = id;
    *reinterpret_cast<unsigned int*>(tmp + 4) = size;
    std::memcpy(tmp + 8, data, size);
    AppendData(tmp, static_cast<unsigned int>(new_size));
    delete[] tmp;
}

void CBug::ClearBugBuffer() {
    if (m_buff) {
        delete[] static_cast<char*>(m_buff);
        m_buff = nullptr;
        m_buff_size = 0;
    }
}

void* CBug::GetMessage() {
    return m_buff;
}

unsigned int CBug::GetMessageSize() {
    return m_buff_size;
}

void CBug::SetOwner(const char* val) {
    SetField(BUG_ASSIGNED_TO, const_cast<char*>(val),
             static_cast<unsigned int>(std::strlen(val)));
}

void CBug::SetSeverity(const char* val) {
    SetField(BUG_SEVERITY, const_cast<char*>(val),
             static_cast<unsigned int>(std::strlen(val)));
}

void CBug::SetSummary(const char* val, ...) {
    char value[2048];
    va_list argptr;
    va_start(argptr, val);
    std::vsprintf(value, val, argptr);
    va_end(argptr);
    SetField(BUG_SHORT_DESC, value,
             static_cast<unsigned int>(std::strlen(value)));
}

void CBug::SetProduct(const char* val) {
    SetField(BUG_PRODUCT, const_cast<char*>(val),
             static_cast<unsigned int>(std::strlen(val)));
}

void CBug::SetPlatform(unsigned int val) {
    char value[2048];
    std::sprintf(value, "%d", static_cast<int>(val));
    SetField(BUG_REP_PLATFORM, value,
             static_cast<unsigned int>(std::strlen(value)));
}

void CBug::SetVersion(unsigned int val) {
    char value[2048];
    std::sprintf(value, "%d", static_cast<int>(val));
    SetField(BUG_VERSION, value,
             static_cast<unsigned int>(std::strlen(value)));
}

void CBug::SetComponent(unsigned int val) {
    char value[2048];
    std::sprintf(value, "%d", static_cast<int>(val));
    SetField(BUG_COMPONENT, value,
             static_cast<unsigned int>(std::strlen(value)));
}

void CBug::BeginField(const char* name, const char* dtype) {
    int name_len = static_cast<int>(std::strlen(name));
    int type_len = static_cast<int>(std::strlen(dtype));
    int size = name_len + type_len + 8;
    char* tmp = new char[size];
    *reinterpret_cast<int*>(tmp) = name_len;
    std::memcpy(tmp + 4, name, name_len);
    *reinterpret_cast<int*>(tmp + 4 + name_len) = type_len;
    std::memcpy(tmp + 8 + name_len, dtype, type_len);
    SetField(BUG_CUSTOMFIELDS, tmp, static_cast<unsigned int>(size));
    delete[] tmp;
}

void CBug::EndField() {}

void CBug::BeginCustomFieldData() {}

void CBug::EndCustomFieldData() {
    int tmp = 0;
    AppendData(&tmp, 4);
}

void CBug::AddCustomFieldData(void* data, unsigned int size) {
    // Allocation size is (size_t)size + 4 in the original (64-bit add
    // of the zero-extended size), unlike SetField's int new_size.
    char* tmp = new char[static_cast<std::size_t>(size) + 4];
    *reinterpret_cast<unsigned int*>(tmp) = size;
    std::memcpy(tmp + 4, data, size);
    AppendData(tmp, size + 4);
    delete[] tmp;
}
