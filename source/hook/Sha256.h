#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace gtarev {

// SHA-256 of a file as lowercase hex, empty string on read failure.
// Used to refuse hooking a libGTASA.so build other than the locked one.
std::string Sha256FileHex(const char* path);

} // namespace gtarev
