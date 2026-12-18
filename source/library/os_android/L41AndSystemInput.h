// L41_os_android — OSWrapper ANDSystem/ANDMovie/war_billing/ANDGamepad/
// war_gamepad/ANDKeyboard (49 fungsi). Status maks: reversed (belum verified).
// Sumber: disassembly/DWARF libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Label: TERAMATI = langsung dari instruksi/string/GOT/PLT; INFERENSI =
// nama/semantik dari konteks; BELUM TERBUKTI = belum bisa dipastikan.
// Host compile tanpa Android SDK: JNI direpresentasikan tabel fungsi
// _JNIEnv (indeks slot JNI asli TERAMATI dari offset vtable) + hook L41Host
// untuk NVThreadGetCurrentJNIEnv/LIB_InputEvent/OS_ApplicationEvent/
// Call*Method/log/kaps/ZIPFile (shortcut host, dikomentari di .cpp).
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

struct _JNIEnv;
struct _jobject;
struct _jstring;
struct _jmethodID;
using jmethodID = _jmethodID*;
// Enum tanpa enumerator bernama: nilai mentah dipertahankan (INFERENSI nama
// enumerator asli tidak teramati; mangling hanya butuh nama tipe).
enum OSGamepadType : int {};
enum OSKeyboardKey : int {};

// Tabel JNI: slot void* pada indeks spesifikasi JNI (TERAMATI offset/8).
struct L41JNINativeInterface {
    void* slots[232]{};
};
struct _JNIEnv {
    const L41JNINativeInterface* functions = nullptr;
    // Wrapper JNI C++ asli (PLT _ZN7_JNIEnv13CallIntMethod... /
    // CallObjectMethod... TERAMATI di AND_SystemInitialize).
    int CallIntMethod(_jobject* obj, jmethodID method, ...);
    _jobject* CallObjectMethod(_jobject* obj, jmethodID method, ...);
};
enum : int {
    kJniFindClass = 6,          // 0x30
    kJniExceptionClear = 17,    // 0x88
    kJniDeleteLocalRef = 23,    // 0xb8
    kJniGetMethodID = 33,       // 0x108
    kJniNewStringUTF = 167,     // 0x538
    kJniGetStringUTFChars = 169,// 0x548
    kJniReleaseStringUTFChars = 170, // 0x550
    kJniRegisterNatives = 215,  // 0x6b8
    kJniExceptionCheck = 228,   // 0x720
};
struct L41JNINativeMethod {
    const char* name;
    const char* signature;
    void* fnPtr;
};

// Argumen Call*Method yang diteruskan ke hook host (shortcut: aslinya
// varargs JNIEnv::Call*Method; urutan i[] = urutan argumen Java,
// obj = argumen objek pertama (jstring), d = argumen double/float).
struct L41CallArgs {
    long long i[10]{};
    double d = 0.0;
    void* obj = nullptr;
};
// nvGetSystemCapabilities: hanya 3 byte yang dibaca AND_SystemInitialize
// (offset caps+0x325/0x326/0x327 TERAMATI; nama field INFERENSI).
struct L41NvSysCaps {
    unsigned char flag325 = 0, flag326 = 0, flag327 = 0;
};
// ZIPFile::FindFromStorage: entri stride 16, dua int pertama dipakai;
// path = (char*)zip + 0x18 (TERAMATI layout, nama field INFERENSI).
struct L41ZipEntry { int a = 0, b = 0; int pad[2]{}; };
struct L41ZipFile {
    void* pad0 = nullptr;
    void* pad1 = nullptr;
    L41ZipEntry* entries = nullptr; // +0x10
    char path[256]{};               // +0x18
};
// items billing: stride 16, +0 nama, +9 byte berubah, +12 int state.
struct L41BillingItem {
    const char* name = nullptr;
    unsigned char pad8 = 0;
    unsigned char changed = 0; // +9
    unsigned char pad10[2]{};
    int state = 0;             // +12
};

struct L41HostHooks {
    std::function<_JNIEnv*()> currentEnv;
    std::function<void(int, void*)> libInputEvent;
    std::function<void(int, void*)> osApplicationEvent;
    std::function<int(_JNIEnv*, _jobject*, jmethodID, const L41CallArgs&)> callInt;
    std::function<float(_JNIEnv*, _jobject*, jmethodID, const L41CallArgs&)> callFloat;
    std::function<unsigned char(_JNIEnv*, _jobject*, jmethodID, const L41CallArgs&)> callBoolean;
    std::function<void*(_JNIEnv*, _jobject*, jmethodID, const L41CallArgs&)> callObject;
    std::function<void(_JNIEnv*, _jobject*, jmethodID, const L41CallArgs&)> callVoid;
    std::function<int(int, const char*, const char*, const char*)> logPrint;
    std::function<void(L41NvSysCaps*, bool)> nvGetSystemCapabilities;
    std::function<int(const char*, L41ZipFile**)> zipFindFromStorage;
};
L41HostHooks& L41Host();

// Global asli (nama/ukuran TERAMATI dari symtab; nilai awal .data TERAMATI).
extern int lastGamepadType[4];      // {-1,0,0,0}
extern int lastGamepadMask[4];
extern float lastGamepadAxis[4][6]; // 96 byte
extern float accelerometerValues[3];
extern int NVtoKK[255];
extern unsigned char KKDown[100];
extern unsigned char KKtoChar[100];
extern unsigned char KKtoShiftedChar[100];
extern int currentLoops;
extern int windowSize[2];           // {1024,600}
extern int deviceChip;              // 19
extern int deviceForm;              // 1
extern int definedDevice;           // 27
extern char staticBuildinfo[3][256];
extern char staticDeviceID[256];
extern char priceBuffer[128];
extern L41BillingItem* items;
extern int numItems;
extern void* billingMutex;          // pthread_mutex_t* aslinya
extern _jobject* L41_s_event_globalThiz; // _ZL18s_event_globalThiz
extern int L41_KeyboardWasVisible;       // _ZL18KeyboardWasVisible
extern unsigned char L41_appDenied;      // _ZL9appDenied, storage
// tunggal: definisi kuat di sini, L40 weak def simbol sama
extern _jobject* WarKeyboard_class;
extern jmethodID s_getGamepadType, s_getGamepadButtons, s_getGamepadAxis,
    s_getGamepadTrack, s_ShowKeyboard, s_IsKeyboardShown, s_PlayMovieInWindow,
    s_MovieIsSkippable, s_StopMovie, s_IsMoviePlaying, s_MovieSetText,
    s_MovieClearText, s_MovieDisplayText, s_MovieTextScale, s_GetDeviceType,
    s_GetAndroidBuildinfo, s_GetDeviceInfo, s_GetDeviceID, s_IsTV, s_addSku,
    s_initBilling, s_requestPurchase, s_localizedPrice, s_setBillingKey;

// --- 49 fungsi assignment (urutan daftar) ---
void AND_GamepadInitialize();
void AND_GamepadUpdate();
int WarGamepad_GetGamepadType(int);
int WarGamepad_GetGamepadButtons(int);
float WarGamepad_GetGamepadAxis(int, int);
bool OS_GamepadIsConnected(unsigned int, OSGamepadType*);
bool OS_GamepadButton(unsigned int, unsigned int);
float OS_GamepadAxis(unsigned int, unsigned int);
bool OS_GamepadTouchpad(unsigned int, unsigned int, float*, float*);
void WarGamepad_GetGamepadTrack(int, int, int*, int*);
void AND_GamepadUpdateAccelerometer(float, float, float);
void OS_GamepadAccelerometer(float*, float*, float*);
void WarKeyboardInit(_JNIEnv*);
void AND_KeyboardInitialize();
char AND_KeyboardGetChar(OSKeyboardKey, int);
void AND_KeyboardEvent(bool, int, int, bool);
void OS_KeyboardRequest(int);
bool OS_KeyboardIsSoftVisible();
void AND_KeyboardSoftClosed();
void AND_SystemInitialize();
void OS_MoviePlay(const char*, bool, bool, float);
void OS_MoviePlayinWindow(const char*, int, int, int, int, bool, bool, float);
void OS_MovieSetSkippable(bool);
void OS_MovieStop();
int OS_MovieIsPlaying(int*);
void OS_MovieSetText(const char*, bool, bool);
void OS_MovieClearText(bool);
void OS_MovieDisplayText(bool);
void OS_MovieTextScale(int);
const char* OS_SystemGetBuildinfo(int);
int OS_SystemChip();
int OS_SystemForm();
int OS_SystemDevice();
int OS_SystemVersion();
int OS_GetDeviceInfo(int);
const char* OS_SystemGetDeviceID();
bool OS_DeviceIsTV();
void WarBilling_AddSku(const char*);
bool WarBilling_InitBilling();
void WarBilling_SetBillingKey(const char*);
bool WarBilling_RequestPurchase(const char*);
const char* WarBilling_LocalizedPrice(const char*);
void WarGamepadInit(_JNIEnv*);
bool WarGamepad_ProcessTouchpadAsPointer(_JNIEnv*, _jobject*, _jobject*, unsigned char);
void WarGamepadShutdown();
void WarBillingInit(_JNIEnv*);
void WarBilling_notifyChange(_JNIEnv*, _jobject*, _jstring*, int);
void WarBilling_changeConnection(_JNIEnv*, _jobject*, unsigned char);
void WarBillingShutdown();
