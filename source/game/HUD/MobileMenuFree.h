#pragma once

#include "MobileMenu.h" // MobileMenu, gMobileMenu, CRGBA,
                        // CVector2D, RwTexture, RwOpenGLVertex
                        // (via Sprite2d.h). MenuScreen.h is NOT
                        // included: its canonical MenuScreen
                        // conflicts with the minimal one in
                        // MobileMenu.h in a single TU.

// MobileMenuFree — free functions of original
// FrontEnd/MobileMenu.cpp (DWARF decl lines 122..6017). All 45
// ledger symbols of that file not yet reversed (44 unmapped +
// GetTexture hooked-in-samptest) reimplemented in
// MobileMenuFree.cpp from the arm64 disassembly at
// 0x3524F4..0x357C60 (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - downloadFileSt below is taken over from DownloadScreen.h
//   (its note assigns it to this worker); drop that copy and
//   include this header there. Until then including both
//   headers in one TU is a redefinition.
// - KeyboardControlsScreen.cpp carries an anonymous-namespace
//   copy of OnSelectKey; the original is the file-static at
//   0x357C50 defined here. Drop the copy at integration.
// - FlowScreen.cpp inlines DestroyTexture/GetTexture/Play*Sound
//   and AdjustableHUD.cpp externs PlayNavSound; both can use
//   these declarations instead. MobileMenu.cpp externs
//   NeedsAmazonDownload/BackPressed/LeftPressed/RightPressed/
//   UpPressed/DownPressed and the Menu_* callbacks; same.
// - File-static globals (currentDownloadFile, fLastAnalogTime,
//   bInputDialogActive) and OnSelectKey are defined with asm
//   labels carrying the original _ZL mangling but global
//   binding, so other TUs that extern them by asm label link
//   (repo convention, cf. MenuSystem.cpp m_fLastAnalogTime).
//   Names are exact; binding differs from the locked build.

// downloadFileSt (MobileMenu.cpp:122, size 0x18, DWARF).
struct downloadFileSt {
    char* name;              // 0x00
    uint32 size;             // 0x08
    bool isDownloaded;       // 0x0C
    // 0x0D..0x0F padding
    int32 percentDownloaded; // 0x10
    // 0x14..0x17 padding
};
VALIDATE_SIZE(downloadFileSt, 0x18);
VALIDATE_OFFSET(downloadFileSt, name, 0x0);
VALIDATE_OFFSET(downloadFileSt, size, 0x8);
VALIDATE_OFFSET(downloadFileSt, isDownloaded, 0xC);
VALIDATE_OFFSET(downloadFileSt, percentDownloaded, 0x10);

// Download globals (addresses TERAMATI via nm/GOT). The table
// initialiser (12 Amazon .obb names/sizes) is in the .cpp.
extern downloadFileSt AmazonDownloadFilenames[12]; // 0x85DE00
extern int32 DownloadFileCount;        // 0x8BE760
extern uint32 TotalDownloadSizeMB;     // 0x8BE764
extern uint32 TotalDownloadPayloadMB;  // 0x8BE768
extern uint32 TotalSizeDownloadedMB;   // 0x8BE76C
extern bool needsAmazonDownload;       // 0x8BE771
extern int32 sizeDownloadedMB;         // 0x8BE774
extern int32 CurrentDownloadingError;  // 0x8BE778

// Amazon data download (MobileMenu.cpp:130..553).
void SCSetCurrentLangauge(const char* lang); // 0x3524F4 (sic)
bool NeedsAmazonDownload();                  // 0x35250C
void SetupDataDownload();                    // 0x352698
bool AllowNagScreen();                       // 0x3527DC
bool IsFileDownloaded(int32 index);          // 0x352808
char* GetDownloadFilename(int32 index);      // 0x352890
bool UseHiDetailPlayer();                    // 0x352A10
void AddAmazonFiles(bool loadTextures);      // 0x352A18
uint32 DownloadThread(void* param);          // 0x352C4C
void StartDownload(int32 index);             // 0x352F80
bool ProcessDataDownload();                  // 0x353054

// Menu/screen coordinates and textures (683..723).
CVector2D MenuToScreen(const CVector2D& pos);   // 0x353138
CVector2D ScreenToMenu(const CVector2D& pos);   // 0x353180
bool VectorInBox(CVector2D pos, CVector2D min, CVector2D max);
                                                // 0x3531CC
RwTexture* GetTexture(const char* name);        // 0x3531F4
void DestroyTexture(RwTexture*& tex);           // 0x353214
bool PointerClicked();                          // 0x353240
bool PS3MenuActive();                           // 0x35329C

// Input helpers (753..992). HIDMapping values are raw int32 in
// the .cpp (HID.h conflicts with Sprite2d.h CVector2D).
bool SelectPressed();   // 0x3532A4
bool BackPressed();     // 0x3532D0
bool UpPressed();       // 0x35340C
bool DownPressed();     // 0x35348C
bool LeftPressed();     // 0x35350C
bool RightPressed();    // 0x35358C
bool UpHeld();          // 0x35360C
bool DownHeld();        // 0x35366C
bool LeftHeld();        // 0x3536CC
bool RightHeld();       // 0x35372C
bool ScrollUpHeld();    // 0x35378C
bool ScrollDownHeld();  // 0x353794
bool ScrollLeftHeld();  // 0x35379C
bool ScrollRightHeld(); // 0x3537A4
void PlayNavSound();    // 0x3537AC
void PlaySelectSound(); // 0x3537E0
void PlayBackSound();   // 0x353814
void PlayErrorSound();  // 0x353848
float GetTitleSafeFontTop(); // 0x353940

bool IsCloudSlot(int32 slot); // 0x355B4C

// Screen callbacks (void* unused in all of them).
void Menu_RetryMissionWrapped(void*); // 0x357804
void Menu_DontRetryMission(void*);    // 0x357820
void Menu_LoadFailedOK(void*);        // 0x357934
void Menu_SaveFailedOK(void*);        // 0x357A00
void Menu_RateGame(void*);            // 0x357AC0

// Writes maVertices[index] with z = rhw = 1 (0x357C0C).
void SetVert(int32 index, float x, float y, float s, float t,
             const CRGBA& colour);

// OnSelectKey (0x357C50) is file-static in the original and
// defined in the .cpp only; SelectScreen is forward-declared
// there for its mangling.
