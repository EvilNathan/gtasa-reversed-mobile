// Skeleton — skeleton/skeleton.cpp (see Skeleton.h). All 34
// ledger functions reimplemented from the arm64 disassembly of
// the locked target. Status: reversed, NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - RsErrorMessage/RsWarningMessage first poke the keyboard
//   handler with event 29 and &{0x420} when attached, then always
//   call psErrorMessage/psWarningMessage.
// - RsMouseSetPos is an empty ret; RsRegisterImageLoader returns
//   1 without doing anything.
// - RsInitialize never writes RsGlobal.ps (+0x18).
// - RsSetModelTexturePath rewrites the last '.' of the path to
//   the separator, writes ';' two bytes later and NUL three bytes
//   later, leaving the first extension character in place
//   ("gta3.img" -> "gta3/i;").
// - Preset views are head-inserted, so list order is the reverse
//   of views.txt; index walks NumPresetViews-1-index links with
//   no null check on the walk (short list faults).
// - RsSetNextPresetView computes (cur+1 >= num) ? 1 : cur
//   (csinc encoding TERAMATI) — it does not advance past cur
//   except wrapping to 1; from CurrentPresetView=-1 it tries
//   index -1 and fails. Intent BELUM TERBUKTI.
// - RsLoadPresetViews sscanf format is literally
//   "%f%f%f%f%f%f%f %[^" (unterminated scanset in .rodata,
//   TERAMATI bytes); on Malloc failure it returns 0 without
//   closing the file. Lines with <= 6 conversions are skipped;
//   exactly 7 gets description "View<NumPresetViews>".
// - RsSavePresetView appends, reloads, then selects the last
//   view; returns the reload result even if selecting fails.
//
// BELUM TERBUKTI: enumerator/member name spellings (INFERENSI),
// RwGlobals string-function field names, buffer sizes 0x400/0x40
// (INFERENSI from stack layout), preset struct name.

#include "Skeleton.h"

#include <cmath>
#include <cctype>
#include <cstring>

#include "../Peds/ClothesBuilder.h" // RwV3d layout (canonical)
#include "MemoryMgr.h"              // CMemoryMgr::Malloc/Free

// --- externals (not yet reversed; ledger unmapped/wrapper) -----
struct RwFrame;
struct RwMatrixTag;
struct RwMemoryFunctions;
struct RwEngineOpenParams {
    void* param; // 0x00 (only field written here)
};
enum RwOpCombineType : int32 { // local; see Skeleton.h conflict
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

uint32 psTimer();
void OS_SystemSetEmulatorTitle(const char* title);
void psErrorMessage(const char* message);
void psWarningMessage(const char* message);
char psPathGetSeparator();
int32 psCameraShowRaster(RwCamera* camera);
int32 psCameraBeginUpdate(RwCamera* camera);
void psAlwaysOnTop(int32 always);
void psMouseSetVisibility(int32 visible);
int32 psSelectDevice();
int32 psInitialize();
int32 psTerminate();
int32 psGrabScreen(RwCamera* camera);
char* psPathnameCreate(const char* pathname);
void psPathnameDestroy(char* pathname);
RsEventStatus AppEventHandler(RsEvent event, void* param);

const RwMemoryFunctions* psGetMemoryFunctions();
int32 RwEngineInit(const RwMemoryFunctions* memoryFunctions,
                   uint32 initFlags, uint32 maxSubSystems);
void psInstallFileSystem();
int32 RwEngineOpen(RwEngineOpenParams* params);
int32 RwEngineStart();
void RwEngineStop();
void RwEngineClose();
void RwEngineTerm();
void psNativeTextureSupport();
void RwTextureSetMipmapping(int32 enable);
void RwTextureSetAutoMipmapping(int32 enable);
void RwImageSetPath(const char* path);

RwFrame* RwFrameSetIdentity(RwFrame* frame);
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis,
                       float angle, RwOpCombineType combineOp);
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* translation,
                          RwOpCombineType combineOp);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float nearClip);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float farClip);

// RwFileFunctions (bafsys.h): only the slots this TU calls are
// named; offsets TERAMATI, names INFERENSI.
struct RwFileFunctions {
    void* pad00;                                        // 0x00
    void* (*fopen)(const char* name, const char* mode); // 0x08
    int32 (*fclose)(void* stream);                      // 0x10
    void* pad18;                                        // 0x18
    void* pad20;                                        // 0x20
    char* (*fgets)(char* buf, int32 size, void* stream); // 0x28
    int32 (*fputs)(const char* buf, void* stream);      // 0x30
};
VALIDATE_OFFSET(RwFileFunctions, fopen, 0x08);
VALIDATE_OFFSET(RwFileFunctions, fclose, 0x10);
VALIDATE_OFFSET(RwFileFunctions, fgets, 0x28);
VALIDATE_OFFSET(RwFileFunctions, fputs, 0x30);
RwFileFunctions* RwOsGetFileInterface();

// RwGlobals string functions reached through RwEngineInstance
// (offsets TERAMATI, field names INFERENSI).
extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358
namespace {
template <typename Fn>
Fn engineFn(std::size_t offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using SprintfFn = int32 (*)(char*, const char*, ...);
using SscanfFn = int32 (*)(const char*, const char*, ...);
using StrcpyFn = char* (*)(char*, const char*);
using StrcatFn = char* (*)(char*, const char*);
using StrlenFn = std::size_t (*)(const char*);
} // namespace

RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320

// --- file statics (TERAMATI symbols/values) --------------------
// Key tables: 256 entries of {char key; uint8 kind} (stride 2);
// only the key byte is read here. Bytes copied verbatim from
// .rodata (KeysShifted 0x75E824, KeysNormal 0x75EA24).
static const uint8 KeysShifted[512] asm("_ZL11KeysShifted") = {
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x0d,0x00,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x00,0x21,0x00,0x22,0x00,0x23,0x00,0x24,0x00,0x25,0x00,0x26,0x00,0x22,0x00,
    0x28,0x00,0x29,0x00,0x2a,0x00,0x2b,0x00,0x3c,0x00,0x5f,0x00,0x3e,0x00,0x3f,0x00,
    0x29,0x00,0x21,0x00,0x40,0x00,0x23,0x00,0x24,0x00,0x25,0x00,0x5e,0x00,0x26,0x00,
    0x2a,0x00,0x28,0x00,0x3a,0x00,0x3a,0x00,0x3c,0x00,0x2b,0x00,0x3e,0x00,0x3f,0x00,
    0x40,0x00,0x41,0x00,0x42,0x00,0x43,0x00,0x44,0x00,0x45,0x00,0x46,0x00,0x47,0x00,
    0x48,0x00,0x49,0x00,0x4a,0x00,0x4b,0x00,0x4c,0x00,0x4d,0x00,0x4e,0x00,0x4f,0x00,
    0x50,0x00,0x51,0x00,0x52,0x00,0x53,0x00,0x54,0x00,0x55,0x00,0x56,0x00,0x57,0x00,
    0x58,0x00,0x59,0x00,0x5a,0x00,0x7b,0x00,0x7c,0x00,0x7d,0x00,0x5e,0x00,0x5f,0x00,
    0x7e,0x00,0x41,0x00,0x42,0x00,0x43,0x00,0x44,0x00,0x45,0x00,0x46,0x00,0x47,0x00,
    0x48,0x00,0x49,0x00,0x4a,0x00,0x4b,0x00,0x4c,0x00,0x4d,0x00,0x4e,0x00,0x4f,0x00,
    0x50,0x00,0x51,0x00,0x52,0x00,0x53,0x00,0x54,0x00,0x55,0x00,0x56,0x00,0x57,0x00,
    0x58,0x00,0x59,0x00,0x5a,0x00,0x7b,0x00,0x7c,0x00,0x7d,0x00,0x7e,0x00,0x7f,0x00,
    0x1b,0x00,0xe9,0x03,0xea,0x03,0xeb,0x03,0xec,0x03,0xed,0x03,0xee,0x03,0xef,0x03,
    0xf0,0x03,0xf1,0x03,0xf2,0x03,0xf3,0x03,0xf4,0x03,0xf5,0x03,0x7f,0x00,0xf7,0x03,
    0xf8,0x03,0xf9,0x03,0xfa,0x03,0xfb,0x03,0xfc,0x03,0xfd,0x03,0xfe,0x03,0xf5,0x03,
    0x7f,0x00,0xf7,0x03,0xf8,0x03,0xf9,0x03,0xfa,0x03,0xfb,0x03,0xfc,0x03,0xfd,0x03,
    0xfe,0x03,0x09,0x04,0x2f,0x00,0x2a,0x00,0x2d,0x00,0x2b,0x00,0x0d,0x00,0x20,0x00,
    0x08,0x00,0x09,0x00,0x14,0x04,0x0d,0x00,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
};
static const uint8 KeysNormal[512] asm("_ZL10KeysNormal") = {
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x0d,0x00,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x00,0x21,0x00,0x22,0x00,0x23,0x00,0x24,0x00,0x25,0x00,0x26,0x00,0x27,0x00,
    0x28,0x00,0x29,0x00,0x2a,0x00,0x2b,0x00,0x2c,0x00,0x2d,0x00,0x2e,0x00,0x2f,0x00,
    0x30,0x00,0x31,0x00,0x32,0x00,0x33,0x00,0x34,0x00,0x35,0x00,0x36,0x00,0x37,0x00,
    0x38,0x00,0x39,0x00,0x3a,0x00,0x3b,0x00,0x3c,0x00,0x3d,0x00,0x3e,0x00,0x3f,0x00,
    0x40,0x00,0x41,0x00,0x42,0x00,0x43,0x00,0x44,0x00,0x45,0x00,0x46,0x00,0x47,0x00,
    0x48,0x00,0x49,0x00,0x4a,0x00,0x4b,0x00,0x4c,0x00,0x4d,0x00,0x4e,0x00,0x4f,0x00,
    0x50,0x00,0x51,0x00,0x52,0x00,0x53,0x00,0x54,0x00,0x55,0x00,0x56,0x00,0x57,0x00,
    0x58,0x00,0x59,0x00,0x5a,0x00,0x7b,0x00,0x7c,0x00,0x7d,0x00,0x5e,0x00,0x5f,0x00,
    0x60,0x00,0x61,0x00,0x62,0x00,0x63,0x00,0x64,0x00,0x65,0x00,0x66,0x00,0x67,0x00,
    0x68,0x00,0x69,0x00,0x6a,0x00,0x6b,0x00,0x6c,0x00,0x6d,0x00,0x6e,0x00,0x6f,0x00,
    0x70,0x00,0x71,0x00,0x72,0x00,0x73,0x00,0x74,0x00,0x75,0x00,0x76,0x00,0x77,0x00,
    0x78,0x00,0x79,0x00,0x7a,0x00,0x7b,0x00,0x7c,0x00,0x7d,0x00,0x7e,0x00,0x7f,0x00,
    0x1b,0x00,0xe9,0x03,0xea,0x03,0xeb,0x03,0xec,0x03,0xed,0x03,0xee,0x03,0xef,0x03,
    0xf0,0x03,0xf1,0x03,0xf2,0x03,0xf3,0x03,0xf4,0x03,0xf5,0x03,0x7f,0x00,0xf7,0x03,
    0xf8,0x03,0xf9,0x03,0xfa,0x03,0xfb,0x03,0xfc,0x03,0xfd,0x03,0xfe,0x03,0xf5,0x03,
    0x7f,0x00,0xf7,0x03,0xf8,0x03,0xf9,0x03,0xfa,0x03,0xfb,0x03,0xfc,0x03,0xfd,0x03,
    0xfe,0x03,0x09,0x04,0x2f,0x00,0x2a,0x00,0x2d,0x00,0x2b,0x00,0x0d,0x00,0x20,0x00,
    0x08,0x00,0x09,0x00,0x14,0x04,0x0d,0x00,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
    0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,0x20,0x04,
};

// Preset view node (size 0x30 TERAMATI from Malloc(0x30);
// member names INFERENSI, rsRotX/rsRotY DWARF strings).
struct RsPresetView {
    RwV3d pos;          // 0x00
    float rotX;         // 0x0C
    float rotY;         // 0x10
    float nearClip;     // 0x14
    float farClip;      // 0x18
    uint32 pad1C;       // 0x1C
    char* description;  // 0x20
    RsPresetView* next; // 0x28
};
VALIDATE_SIZE(RsPresetView, 0x30);
VALIDATE_OFFSET(RsPresetView, rotX, 0x0C);
VALIDATE_OFFSET(RsPresetView, description, 0x20);
VALIDATE_OFFSET(RsPresetView, next, 0x28);

static RsPresetView* PresetViews asm("_ZL11PresetViews");       // 0xC9B388
static int32 NumPresetViews asm("_ZL14NumPresetViews");         // 0xC9B380
static int32 CurrentPresetView asm("_ZL17CurrentPresetView") = -1; // 0x88CD2C
static RwV3d Xaxis asm("_ZL5Xaxis") = {1.0f, 0.0f, 0.0f};      // 0x88CD30
static RwV3d Yaxis asm("_ZL5Yaxis") = {0.0f, 1.0f, 0.0f};      // 0x88CD3C
static char ViewsFileName[12] asm("_ZL13ViewsFileName") = "./views.txt"; // 0x88CD48

namespace {
// Inlined RsErrorMessage body seen in the preset functions.
void errorMessage(const char* message) {
    if (RsGlobal.keyboard.attached) {
        int32 param = 0x420;
        RsGlobal.keyboard.inputEventHandler(
            static_cast<RsEvent>(29), &param);
    }
    psErrorMessage(message);
}

void destroyPresetViewList() {
    RsPresetView* view = PresetViews;
    while (view) {
        RsPresetView* next = view->next;
        if (view->description)
            CMemoryMgr::Free(view->description);
        CMemoryMgr::Free(view);
        view = next;
    }
}

// Walk NumPresetViews-1-index links from the head. The original
// checks the node for null only mid-walk in a way that still
// dereferences a null tail (quirk); keep the same walk shape.
RsPresetView* presetViewAt(int32 index) {
    int32 steps = NumPresetViews - index; // >= 1 at call sites
    RsPresetView* view = PresetViews;
    if (steps >= 2) {
        while (view) {
            view = view->next;
            if (steps < 3)
                break;
            --steps;
        }
    }
    return view;
}

RwFrame* cameraFrame(RwCamera* camera) { // camera->object.parent
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(camera) + 0x08);
}
float& cameraNearClip(RwCamera* camera) {
    return *reinterpret_cast<float*>(
        reinterpret_cast<char*>(camera) + 0xA8);
}
float& cameraFarClip(RwCamera* camera) {
    return *reinterpret_cast<float*>(
        reinterpret_cast<char*>(camera) + 0xAC);
}
} // namespace

// --- the 34 functions -------------------------------------------
char RsKeyFromScanCode(uint8 scanCode, int32 shifted) { // 0x5D4808
    const uint8* table = shifted ? KeysShifted : KeysNormal;
    return static_cast<char>(table[scanCode * 2]);
}

uint32 RsTimer() { return psTimer(); } // 0x5D4830

void RsWindowSetText(const char* text) { // 0x5D4834
    OS_SystemSetEmulatorTitle(text);
}

void RsErrorMessage(const char* message) { // 0x5D4838
    errorMessage(message);
}

RsEventStatus RsKeyboardEventHandler(RsEvent event, void* param) { // 0x5D4884
    if (RsGlobal.keyboard.attached)
        return RsGlobal.keyboard.inputEventHandler(event, param);
    return rsEVENTNOTPROCESSED;
}

void RsWarningMessage(const char* message) { // 0x5D48A4
    if (RsGlobal.keyboard.attached) {
        int32 param = 0x420;
        RsGlobal.keyboard.inputEventHandler(
            static_cast<RsEvent>(29), &param);
    }
    psWarningMessage(message);
}

char RsPathGetSeparator() { return psPathGetSeparator(); } // 0x5D48F0

int32 RsCameraShowRaster(RwCamera* camera) { // 0x5D48F4
    return psCameraShowRaster(camera);
}

int32 RsCameraBeginUpdate(RwCamera* camera) { // 0x5D48F8
    return psCameraBeginUpdate(camera);
}

void RsAlwaysOnTop(int32 always) { psAlwaysOnTop(always); } // 0x5D48FC

int32 RsRegisterImageLoader() { return 1; } // 0x5D4900

void RsMouseSetVisibility(int32 visible) { // 0x5D4908
    psMouseSetVisibility(visible);
}

void RsMouseSetPos(RwV2d* /*pos*/) {} // 0x5D490C empty

int32 RsSelectDevice() { return psSelectDevice(); } // 0x5D4910

int32 RsInputDeviceAttach(RsInputDeviceType type, // 0x5D4914
                          RsInputEventHandler handler) {
    if (static_cast<uint32>(type) > 2)
        return 0;
    RsInputDevice* devices = &RsGlobal.keyboard;
    devices[type].inputEventHandler = handler;
    devices[type].attached = 1;
    return 1;
}

RsEventStatus RsMouseEventHandler(RsEvent event, void* param) { // 0x5D4950
    if (RsGlobal.mouse.attached)
        return RsGlobal.mouse.inputEventHandler(event, param);
    return rsEVENTNOTPROCESSED;
}

RsEventStatus RsPadEventHandler(RsEvent event, void* param) { // 0x5D4970
    if (RsGlobal.pad.attached)
        return RsGlobal.pad.inputEventHandler(event, param);
    return rsEVENTNOTPROCESSED;
}

void QuitApp() { RsGlobal.quit = 1; } // 0x5D4990

RsEventStatus RsEventHandler(RsEvent event, void* param) { // 0x5D49A4
    RsEventStatus status = AppEventHandler(event, param);
    if (event == rsQUITAPP)
        RsGlobal.quit = 1;
    if (status != rsEVENTNOTPROCESSED)
        return status;
    switch (event) {
    case rsINPUTDEVICEATTACH:
        AppEventHandler(rsPLUGINATTACH, param);
        return rsEVENTPROCESSED;
    case rsREGISTERIMAGELOADER:
    case rsFRONTENDIDLE:
        return rsEVENTPROCESSED;
    case rsRWINITIALIZE:
        return RsRwInitialize(param) ? rsEVENTPROCESSED
                                      : rsEVENTERROR;
    case rsRWTERMINATE:
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
        return rsEVENTPROCESSED;
    case rsSELECTDEVICE:
        return psSelectDevice() ? rsEVENTPROCESSED : rsEVENTERROR;
    case rsINITIALIZE:
        RsInitialize();
        return psInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;
    case rsTERMINATE:
        psTerminate();
        return rsEVENTPROCESSED;
    case rsCOMMANDLINE:
        return std::strcmp(static_cast<const char*>(param), "-vms") == 0
                   ? rsEVENTPROCESSED
                   : rsEVENTERROR;
    default:
        return status;
    }
}

void RsRwTerminate() { // 0x5D4AB4
    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
}

int32 RsRwInitialize(void* param) { // 0x5D4ACC
    if (!RwEngineInit(psGetMemoryFunctions(), 0, 0x400000))
        return 0;
    AppEventHandler(rsREGISTERIMAGELOADER, nullptr);
    psInstallFileSystem();
    if (!AppEventHandler(rsIDLE, nullptr) ||
        !AppEventHandler(rsINITDEBUG, nullptr)) {
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    RwEngineOpenParams openParams{param};
    if (!RwEngineOpen(&openParams)) {
        RwEngineTerm();
        return 0;
    }
    RsEventStatus status = AppEventHandler(rsSELECTDEVICE, param);
    int32 ok = (status == rsEVENTNOTPROCESSED)
                   ? psSelectDevice()
                   : static_cast<int32>(status);
    if (!ok || !RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    AppEventHandler(rsFRONTENDIDLE, nullptr);
    psNativeTextureSupport();
    RwTextureSetMipmapping(1);
    RwTextureSetAutoMipmapping(0);
    return 1;
}

int32 RsTerminate() { return psTerminate(); } // 0x5D4BA0

int32 RsInitialize() { // 0x5D4BA4
    RsGlobal.appName = "GTA: San Andreas";
    RsGlobal.maximumWidth = 640;
    RsGlobal.maximumHeight = 480;
    RsGlobal.maxFPS = 30;
    RsGlobal.quit = 0;
    // RsGlobal.ps (+0x18) untouched (quirk).
    RsGlobal.keyboard = {rsKEYBOARD, 0, nullptr};
    RsGlobal.mouse = {rsMOUSE, 0, nullptr};
    RsGlobal.pad = {rsPAD, 0, nullptr};
    return psInitialize();
}

void RsPathnameDestroy(char* pathname) { // 0x5D4BDC
    psPathnameDestroy(pathname);
}

char* RsPathnameCreate(const char* pathname) { // 0x5D4BE0
    return psPathnameCreate(pathname);
}

int32 RsSetModelTexturePath(const char* path) { // 0x5D4BE4
    char separator = psPathGetSeparator();
    auto engineStrcpy = engineFn<StrcpyFn>(0x1E0);
    auto engineStrcat = engineFn<StrcatFn>(0x1F0);
    auto engineStrlen = engineFn<StrlenFn>(0x220);
    auto engineSprintf = engineFn<SprintfFn>(0x1D0);

    char texturePath[0x400];
    engineStrcpy(texturePath, path);
    int32 length = static_cast<int32>(engineStrlen(texturePath));
    for (int32 i = length - 1; i >= 0; --i) {
        if (texturePath[i] == '.') {
            texturePath[i] = separator;
            texturePath[i + 2] = ';';
            texturePath[i + 3] = '\0';
            break;
        }
    }

    char modelPath[0x400];
    engineStrcpy(modelPath, path);
    length = static_cast<int32>(engineStrlen(modelPath));
    for (int32 i = length - 1; i >= 0; --i) {
        if (modelPath[i] == separator) {
            modelPath[i + 1] = '\0';
            break;
        }
    }

    char textures[0x10];
    engineSprintf(textures, "textures%c", separator & 0xFF);
    engineStrcat(texturePath, modelPath);
    engineStrcat(texturePath, textures);
    RwImageSetPath(texturePath);
    return 1;
}

int32 RsSetPresetView(RwCamera* camera, int32 index) { // 0x5D4D80
    if (!camera || !NumPresetViews || index < 0 ||
        NumPresetViews - index <= 0)
        return 0;
    CurrentPresetView = index;
    RwFrame* frame = cameraFrame(camera);
    RsPresetView* view = presetViewAt(index);
    RwFrameSetIdentity(frame);
    RwFrameRotate(frame, &Xaxis, -view->rotX, rwCOMBINEREPLACE);
    RwFrameRotate(frame, &Yaxis, view->rotY, rwCOMBINEPOSTCONCAT);
    RwFrameTranslate(frame, &view->pos, rwCOMBINEPOSTCONCAT);
    RwFrameUpdateObjects(frame);
    RwCameraSetNearClipPlane(camera, view->nearClip);
    RwCameraSetFarClipPlane(camera, view->farClip);
    return 1;
}

int32 RsSetNextPresetView(RwCamera* camera) { // 0x5D4E6C
    if (!camera || !NumPresetViews)
        return 0;
    // csinc quirk (TERAMATI): wraps to 1, otherwise stays.
    int32 index = (CurrentPresetView + 1 >= NumPresetViews)
                      ? 1
                      : CurrentPresetView;
    CurrentPresetView = index;
    return RsSetPresetView(camera, index) ? 1 : 0;
}

int32 RsSetPreviousPresetView(RwCamera* camera) { // 0x5D4EB8
    if (!camera || !NumPresetViews)
        return 0;
    int32 index = CurrentPresetView - 1;
    if (index < 0)
        index = NumPresetViews - 1;
    CurrentPresetView = index;
    return RsSetPresetView(camera, index) ? 1 : 0;
}

int32 RsDestroyPresetViews() { // 0x5D4F04
    destroyPresetViewList();
    PresetViews = nullptr;
    NumPresetViews = 0;
    return 1;
}

int32 RsLoadPresetViews() { // 0x5D4F5C
    destroyPresetViewList();
    PresetViews = nullptr;
    NumPresetViews = 0;
    CurrentPresetView = -1;

    RwFileFunctions* fileInterface = RwOsGetFileInterface();
    if (!fileInterface)
        return NumPresetViews != 0;
    char* pathname = psPathnameCreate(ViewsFileName);
    void* stream = fileInterface->fopen(pathname, "r");
    psPathnameDestroy(pathname);
    if (!stream)
        return NumPresetViews != 0;

    auto engineSscanf = engineFn<SscanfFn>(0x240);
    auto engineSprintf = engineFn<SprintfFn>(0x1D0);
    auto engineStrcpy = engineFn<StrcpyFn>(0x1E0);
    auto engineStrlen = engineFn<StrlenFn>(0x220);

    char line[0x400];
    while (fileInterface->fgets(line, 0x3FF, stream)) {
        // Keep printable characters only, in place.
        char* out = line;
        for (char* in = line; *in; ++in) {
            if (std::isprint(static_cast<uint8>(*in)))
                *out++ = *in;
        }
        *out = '\0';

        float posX, posY, posZ, rotX, rotY, nearClip, farClip;
        char description[0x40];
        int32 conversions = engineSscanf(
            line, "%f%f%f%f%f%f%f %[^", &posX, &posY, &posZ,
            &rotX, &rotY, &nearClip, &farClip, description);
        if (conversions <= 6)
            continue;
        if (conversions == 7) {
            engineSprintf(description, "%s%d", "View",
                          NumPresetViews);
        }
        auto* view = static_cast<RsPresetView*>(
            CMemoryMgr::Malloc(0x30));
        if (!view) {
            errorMessage(
                "Out of memory - not all preset views loaded");
            return 0; // file left open (quirk)
        }
        view->pos = {posX, posY, posZ};
        view->rotX = rotX;
        view->rotY = rotY;
        view->nearClip = nearClip;
        view->farClip = farClip;
        view->description = static_cast<char*>(
            CMemoryMgr::Malloc(engineStrlen(description) + 1));
        if (!view->description) {
            errorMessage(
                "Out of memory - not all preset views loaded");
            CMemoryMgr::Free(view);
            return 0; // file left open (quirk)
        }
        engineStrcpy(view->description, description);
        view->next = PresetViews;
        PresetViews = view;
        ++NumPresetViews;
    }
    fileInterface->fclose(stream);
    return NumPresetViews != 0;
}

char* RsGetPresetViewDescription() { // 0x5D526C
    if (!NumPresetViews || CurrentPresetView == -1)
        return nullptr;
    return presetViewAt(CurrentPresetView)->description;
}

int32 RsSavePresetView(RwCamera* camera) { // 0x5D52C0
    RwFileFunctions* fileInterface = RwOsGetFileInterface();
    if (!fileInterface)
        return 0;
    char* pathname = psPathnameCreate(ViewsFileName);
    void* stream = fileInterface->fopen(pathname, "a");
    psPathnameDestroy(pathname);
    if (!stream) {
        errorMessage("Cannot open preset view file");
        return 0;
    }

    const RwMatrixTag* ltm = RwFrameGetLTM(cameraFrame(camera));
    const float* matrix = reinterpret_cast<const float*>(ltm);
    RwV3d pos{matrix[0x30 / 4], matrix[0x34 / 4], matrix[0x38 / 4]};
    RwV3d at{matrix[0x20 / 4], matrix[0x24 / 4], matrix[0x28 / 4]};

    auto clampUnit = [](float value) {
        if (value > 1.0f)
            return 1.0f;
        if (value < -1.0f)
            return -1.0f;
        return value;
    };
    const float pi = 3.1415927410125732f; // .rodata TERAMATI
    float dotY = at.y; // dot(at, Yaxis)
    float rotX = std::acos(clampUnit(dotY)) * -180.0f / pi + 90.0f;
    RwV3d projected{at.x - dotY * Yaxis.x, at.y - dotY * Yaxis.y,
                    at.z - dotY * Yaxis.z};
    RwV3dNormalize(&projected, &projected);
    float rotY = std::acos(clampUnit(projected.z)) * 180.0f / pi;
    if (projected.x < 0.0f)
        rotY = -rotY;

    auto engineSprintf = engineFn<SprintfFn>(0x1D0);
    auto engineStrlen = engineFn<StrlenFn>(0x220);
    char line[0x400];
    engineSprintf(line, "%0.6f %0.6f %0.6f  %0.6f %0.6f  %0.6f "
                        "%0.6f %s%d\n",
                  static_cast<double>(pos.x),
                  static_cast<double>(pos.y),
                  static_cast<double>(pos.z),
                  static_cast<double>(rotX),
                  static_cast<double>(rotY),
                  static_cast<double>(cameraNearClip(camera)),
                  static_cast<double>(cameraFarClip(camera)),
                  "View", NumPresetViews);
    (void)engineStrlen(line); // original measures, then fputs

    int32 result;
    if (fileInterface->fputs(line, stream) < 1) {
        errorMessage("Cannot write to preset view file");
        result = 0;
    } else {
        result = RsLoadPresetViews();
        if (result)
            RsSetPresetView(camera, NumPresetViews - 1);
    }
    fileInterface->fclose(stream);
    return result;
}

int32 RsGrabScreen(RwCamera* camera) { // 0x5D55C8
    return psGrabScreen(camera);
}
