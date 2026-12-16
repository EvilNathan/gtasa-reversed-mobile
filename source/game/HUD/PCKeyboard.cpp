#include "PCKeyboard.h"

// All four bodies are `mov w0, wzr; ret` in the locked
// build (TERAMATI): the keyboard is compiled out, so every
// query returns 0/false and nothing is read or written —
// not this, not the arguments, not the char* out-parameter,
// not CurrentKeyboardMode. GetKeyJustUp/GetKeyUp/ms_bDebugOn
// have no symbol/storage there and are not defined here.

// 0x4F27D0 (Core/ps2keyboard.cpp:958).
bool8 CPCKeyboard::GetKeyJustDown(uint16, uint8, char*) {
    return 0;
}

// 0x4F27D8 (Core/ps2keyboard.cpp:1017).
bool8 CPCKeyboard::GetKeyDown(uint16, uint8, char*) {
    return 0;
}

// 0x4F27E0 (Core/ps2keyboard.cpp:1058).
u_char CPCKeyboard::GetCurrentKeyPressed(uint8) {
    return 0;
}

// 0x4F27E8 (Core/ps2keyboard.cpp:1080).
u_char CPCKeyboard::KeyToAscii(u_char, int, int) {
    return 0;
}
