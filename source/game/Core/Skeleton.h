#pragma once

#include "../../core/Types.h"

// Skeleton — original skeleton/skeleton.cpp + skeleton/skeleton.h
// (DWARF decl skeleton.h:82..158). All 34 ledger free functions of
// that TU (0x5D4808..0x5D55CC) reimplemented in Skeleton.cpp from
// the arm64 disassembly/DWARF/relocations of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI): RsGlobalType size 0x50 (DWARF), RsInputDevice
// size 0x10 (DWARF); member offsets from RsInitialize/RsInput-
// DeviceAttach relocations into RsGlobal (0xC9B320). Member names
// INFERENSI (classic RW skeleton spellings; rsWidth/rsHeight/
// rsFrame/rsID strings in DWARF). The +0x18 word is never written
// by RsInitialize (quirk TERAMATI).
//
// Enum values TERAMATI where used below; enumerator names
// INFERENSI (DWARF name strings, classic order). Only values this
// TU touches are named; the full RsEvent list (key/mouse/pad
// events between 11..36) belongs to the Main.cpp batch.
// rsEVENTPROCESSED=1 / rsEVENTNOTPROCESSED=2 TERAMATI from the
// handler returns; rsEVENTERROR=0 INFERENSI.
//
// Integration conflicts (do not edit those files from here):
// - HUD/MenuManager.cpp + tests/test_menu_manager.cpp declare
//   RsEventHandler(int32, void*) via asm label; same symbol,
//   compatible. tests/collision_stubs.cpp weak-stubs it.
// - Renderer/RwFrame.h (untracked at writing) defines RwBool and
//   RwOpCombineType; this header spells booleans int32 and
//   Skeleton.cpp declares RwOpCombineType locally, so do not
//   include RwFrame.h into Skeleton.cpp until deduped.
// - RwCamera/RwV2d stay forward-declared (canonical layout in
//   Renderer/RwWorldObj.h, untracked at writing); Skeleton.cpp
//   reaches camera->frame (+0x08) and near/far (+0xA8/+0xAC) by
//   byte offset, same pattern as RwFrame.cpp.

struct RwCamera; // bacamera.h, size 0x1B0
struct RwV2d;    // batypes.h, size 0x08

enum RsEventStatus : int32 {
    rsEVENTERROR = 0,
    rsEVENTPROCESSED = 1,
    rsEVENTNOTPROCESSED = 2,
};

enum RsInputDeviceType : int32 {
    rsKEYBOARD = 0,
    rsMOUSE = 1,
    rsPAD = 2,
};

enum RsEvent : int32 {
    rsNULL = 0,
    rsINPUTDEVICEATTACH = 1,
    rsPLUGINATTACH = 2,
    rsREGISTERIMAGELOADER = 3,
    rsINITDEBUG = 4,
    rsIDLE = 9,
    rsFRONTENDIDLE = 10,
    rsRWINITIALIZE = 21,
    rsRWTERMINATE = 22,
    rsSELECTDEVICE = 23,
    rsINITIALIZE = 24,
    rsTERMINATE = 25,
    rsQUITAPP = 30,
    rsCOMMANDLINE = 37, // "-vms" compare; name BELUM TERBUKTI
};

using RsInputEventHandler = RsEventStatus (*)(RsEvent, void*);

struct RsInputDevice { // size 0x10 (DWARF skeleton.h:150)
    RsInputDeviceType inputDeviceType; // 0x00
    int32 attached;                    // 0x04 (RwBool)
    RsInputEventHandler inputEventHandler; // 0x08
};
VALIDATE_SIZE(RsInputDevice, 0x10);
VALIDATE_OFFSET(RsInputDevice, attached, 0x04);
VALIDATE_OFFSET(RsInputDevice, inputEventHandler, 0x08);

struct RsGlobalType { // size 0x50 (DWARF skeleton.h:158)
    const char* appName;      // 0x00
    int32 maximumWidth;       // 0x08
    int32 maximumHeight;      // 0x0C
    int32 maxFPS;             // 0x10
    int32 quit;               // 0x14
    void* ps;                 // 0x18 (never written here)
    RsInputDevice keyboard;   // 0x20
    RsInputDevice mouse;      // 0x30
    RsInputDevice pad;        // 0x40
};
VALIDATE_SIZE(RsGlobalType, 0x50);
VALIDATE_OFFSET(RsGlobalType, maximumWidth, 0x08);
VALIDATE_OFFSET(RsGlobalType, quit, 0x14);
VALIDATE_OFFSET(RsGlobalType, keyboard, 0x20);
VALIDATE_OFFSET(RsGlobalType, mouse, 0x30);
VALIDATE_OFFSET(RsGlobalType, pad, 0x40);

extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320 (.bss)

// --- skeleton.cpp ---------------------------------------------------
char RsKeyFromScanCode(uint8 scanCode, int32 shifted); // 0x5D4808
uint32 RsTimer();                                      // 0x5D4830
void RsWindowSetText(const char* text);                // 0x5D4834
void RsErrorMessage(const char* message);              // 0x5D4838
RsEventStatus RsKeyboardEventHandler(RsEvent event,
                                     void* param);     // 0x5D4884
void RsWarningMessage(const char* message);            // 0x5D48A4
char RsPathGetSeparator();                             // 0x5D48F0
int32 RsCameraShowRaster(RwCamera* camera);            // 0x5D48F4
int32 RsCameraBeginUpdate(RwCamera* camera);           // 0x5D48F8
void RsAlwaysOnTop(int32 always);                      // 0x5D48FC
int32 RsRegisterImageLoader();                         // 0x5D4900
void RsMouseSetVisibility(int32 visible);              // 0x5D4908
void RsMouseSetPos(RwV2d* pos);                        // 0x5D490C
int32 RsSelectDevice();                                // 0x5D4910
int32 RsInputDeviceAttach(RsInputDeviceType type,
                          RsInputEventHandler handler); // 0x5D4914
RsEventStatus RsMouseEventHandler(RsEvent event,
                                  void* param);        // 0x5D4950
RsEventStatus RsPadEventHandler(RsEvent event,
                                void* param);          // 0x5D4970
void QuitApp();                                        // 0x5D4990
RsEventStatus RsEventHandler(RsEvent event, void* param); // 0x5D49A4
void RsRwTerminate();                                  // 0x5D4AB4
int32 RsRwInitialize(void* param);                     // 0x5D4ACC
int32 RsTerminate();                                   // 0x5D4BA0
int32 RsInitialize();                                  // 0x5D4BA4
void RsPathnameDestroy(char* pathname);                // 0x5D4BDC
char* RsPathnameCreate(const char* pathname);          // 0x5D4BE0
int32 RsSetModelTexturePath(const char* path);         // 0x5D4BE4
int32 RsSetPresetView(RwCamera* camera, int32 index);  // 0x5D4D80
int32 RsSetNextPresetView(RwCamera* camera);           // 0x5D4E6C
int32 RsSetPreviousPresetView(RwCamera* camera);       // 0x5D4EB8
int32 RsDestroyPresetViews();                          // 0x5D4F04
int32 RsLoadPresetViews();                             // 0x5D4F5C
char* RsGetPresetViewDescription();                    // 0x5D526C
int32 RsSavePresetView(RwCamera* camera);              // 0x5D52C0
int32 RsGrabScreen(RwCamera* camera);                  // 0x5D55C8
