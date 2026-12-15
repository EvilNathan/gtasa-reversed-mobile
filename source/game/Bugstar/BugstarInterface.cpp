#include "BugstarInterface.h"

#include <cstdio>
#include <cstring>

#include "../Network/NetworkPC.h" // canonical CBugstarNetwork decl
#include "Bug.h"

// Reimplemented from arm64 disassembly of the locked target build
// (Bugstar/BugstarInterface.cpp, DWARF definition lines in
// parentheses): ctor 0x49DB7C (216), SendMsg 0x49DB98 (227),
// CreateBug 0x49DD54 (248), Init 0x49E424, Term 0x49E428,
// RecvData 0x49E42C (335), ParseParameterLine 0x49E4F0 (370),
// SendData 0x49DCCC (321; also inlined into SendMsg at call lines
// 238/240, TERAMATI via DWARF inlined_subroutine). D1/D2 0x49DB90
// bare ret, D0 0x49DB94 bare `brk #1` (abstract class, see header).
//
// Network calls go through the CBugstarNetwork vtable (TERAMATI
// slot offsets from the address point): Connect +0x10,
// Disconnect +0x18, SendBytes +0x20, RecvBytes +0x28. PLT calls
// resolved via .rela.plt (TERAMATI): operator new[] (_Znam),
// operator delete (_ZdlPv), strlen, sprintf, strcmp, puts. CBug
// methods are the already-reversed Bugstar/Bug.cpp ones; several
// are inlined in the original CreateBug (SetOwner/SetProduct/
// AddCustomFieldData/EndCustomFieldData/GetMessageSize), which
// does not change the bytes produced.
//
// Quirks kept:
// - ctor initializes nothing besides the vptr and m_network.
// - SendMsg returns 0 unconditionally, even when Connect fails
//   (then nothing is sent and Disconnect is not called); SendBytes
//   results are ignored everywhere.
// - RecvData passes `data` itself (void**) to RecvBytes instead of
//   *data, so the payload lands on top of the caller's pointer
//   variable, and frees with operator delete although the buffer
//   came from operator new[] (TERAMATI PLT _ZdlPv vs _Znam). If
//   the first size word is 0 the outputs are left untouched; a
//   nonzero trailing size word frees and nulls the outputs.
// - ParseParameterLine puts() the line before and after, searches
//   for ':' and '\n' with no NUL/bounds checks (buff is char[100],
//   m_method char[10]), and only '\n' terminates the value.
// - CreateBug hard-codes platform 1 and product "SA".

CBugstarInterface::CBugstarInterface(CBugstarNetwork* network)
    : m_network(network) {}

CBugstarInterface::~CBugstarInterface() {}

int CBugstarInterface::SendMsg(unsigned int msg_id, void* data,
                               unsigned int data_size) {
    m_socket = m_network->Connect(m_port, m_target_ip);
    if (m_socket) {
        SendData(&msg_id, 4);
        SendData(data, data_size);
        m_network->Disconnect(static_cast<int>(m_socket));
        m_socket = 0;
    }
    return 0;
}

void CBugstarInterface::CreateBug(float x, float y, float z, char* grid,
                                  char* owner, void* screen,
                                  unsigned int screen_size) {
    char tmp[64]; // DWARF variable tmp, line 250
    CBug bug;     // DWARF variable bug

    bug.SetOwner(owner);
    bug.SetPlatform(1);
    bug.SetProduct("SA");

    std::sprintf(tmp, "%f", static_cast<double>(x));
    bug.BeginField("XCoord", "text");
    bug.AddCustomFieldData(
        tmp, static_cast<unsigned int>(std::strlen(tmp)));
    bug.EndCustomFieldData();

    std::sprintf(tmp, "%f", static_cast<double>(y));
    bug.BeginField("YCoord", "text");
    bug.AddCustomFieldData(
        tmp, static_cast<unsigned int>(std::strlen(tmp)));
    bug.EndCustomFieldData();

    std::sprintf(tmp, "%f", static_cast<double>(z));
    bug.BeginField("ZCoord", "text");
    bug.AddCustomFieldData(
        tmp, static_cast<unsigned int>(std::strlen(tmp)));
    bug.EndCustomFieldData();

    bug.BeginField("grid", "text");
    bug.AddCustomFieldData(
        grid, static_cast<unsigned int>(std::strlen(grid)));
    bug.EndCustomFieldData();

    bug.BeginField("ScreenShot", "image");
    bug.AddCustomFieldData(screen, screen_size);
    bug.EndCustomFieldData();

    // INFERENSI: GetMessage/GetMessageSize (inlined in the
    // original) rather than direct m_buff/m_buff_size access,
    // which are protected in CBug.
    SendMsg(MSG_BUG, bug.GetMessage(), bug.GetMessageSize());
}

void CBugstarInterface::Init() {}

void CBugstarInterface::Term() {}

void CBugstarInterface::SendData(void* data, unsigned int size) {
    m_network->SendBytes(static_cast<int>(m_socket), &size, 4);
    m_network->SendBytes(static_cast<int>(m_socket), data, size);
    unsigned int zero = 0; // DWARF variable zero, line 328
    m_network->SendBytes(static_cast<int>(m_socket), &zero, 4);
}

void CBugstarInterface::RecvData(void** data, unsigned int* size) {
    unsigned int tmp_data = 0; // DWARF variable tmp_data, line 338
    m_network->RecvBytes(static_cast<int>(m_socket), &tmp_data, 4);
    if (tmp_data) {
        *data = new char[tmp_data];
        *size = tmp_data;
        // Quirk (TERAMATI): `data`, not `*data`.
        m_network->RecvBytes(static_cast<int>(m_socket), data, tmp_data);
        m_network->RecvBytes(static_cast<int>(m_socket), &tmp_data, 4);
        if (tmp_data) {
            // Quirk (TERAMATI): operator delete, not delete[].
            if (*data)
                operator delete(*data);
            *data = nullptr;
            *size = 0;
        }
    }
}

void CBugstarInterface::ParseParameterLine(char* param) {
    std::puts(param);
    char buff[100]; // DWARF variable buff, line 373
    int i;          // DWARF variable i, line 372
    int ti;         // DWARF variable ti, line 374
    for (i = 0; param[i] != ':'; i++)
        buff[i] = param[i];
    buff[i] = '\0';
    ti = i + 1;
    // Each branch (TERAMATI, four inlined copies in the original):
    // skip spaces after the ':', copy until '\n', NUL-terminate.
    // An unknown key leaves every member untouched.
    if (!std::strcmp(buff, "target_ip")) {
        while (param[ti] == ' ')
            ti++;
        for (i = 0; param[ti] != '\n'; i++, ti++)
            m_target_ip[i] = param[ti];
        m_target_ip[i] = '\0';
    } else if (!std::strcmp(buff, "target_name")) {
        while (param[ti] == ' ')
            ti++;
        for (i = 0; param[ti] != '\n'; i++, ti++)
            m_target_name[i] = param[ti];
        m_target_name[i] = '\0';
    } else if (!std::strcmp(buff, "user_name")) {
        while (param[ti] == ' ')
            ti++;
        for (i = 0; param[ti] != '\n'; i++, ti++)
            m_user_name[i] = param[ti];
        m_user_name[i] = '\0';
    } else if (!std::strcmp(buff, "method")) {
        while (param[ti] == ' ')
            ti++;
        for (i = 0; param[ti] != '\n'; i++, ti++)
            m_method[i] = param[ti];
        m_method[i] = '\0';
    }
    std::puts(param);
}
