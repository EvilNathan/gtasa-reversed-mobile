#include "RwDevice.h"

#include <cstring>

// badevice.cpp reimplementation; see RwDevice.h for status/labels.

// File statics (forward declarations; definitions below).
static void* MallocWrapper(RwFreeList* freeList);
static RwFreeList* FreeWrapper(RwFreeList* freeList, void* entry);

// ---- externals (other TUs, mangling TERAMATI) --------------------
int32 _rwerror(int32 code, ...);                       // 0x27D308
void RwErrorSet(RwError* error);                       // 0x27D274
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor ctor,
                                 RwPluginObjectDestructor dtor,
                                 RwPluginObjectCopy copy); // 0x281578
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID);   // 0x28154C
void* _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                  void* object);           // 0x281858
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);          // 0x2818CC
RwDevice* _rwDeviceGetHandle();                            // 0x23ED8C
RwBool RwImageSetGamma(float gamma);                       // 0x2706F8
void _rwFreeListEnable(int32 enable);                      // 0x27F2C0
void* _rwFreeListAllocReal(RwFreeList* freeList);          // 0x27F584
RwFreeList* _rwFreeListFreeReal(RwFreeList* freeList,
                                void* entry);              // 0x27F6F8
RwBool _rwStringOpen();                                    // 0x282C94
void _rwStringClose();                                     // 0x282E5C
RwBool _rwMemoryOpen(const RwMemoryFunctions* functions);  // 0x27FDC8
void _rwMemoryClose();                                     // 0x27FECC
RwBool _rwFileSystemOpen();                                // 0x27D508
void _rwFileSystemClose();                                 // 0x27D63C
RwBool _rwPluginRegistryOpen();                            // 0x281374
void _rwPluginRegistryClose();                             // 0x2813C0
int32 _rwPipeAttach();                                     // 0x2768FC
RwBool _rwDeviceRegisterPlugin();                          // 0x242F2C
// Core module open/close pairs registered by RwEngineInit.
void* _rwErrorOpen(void* instance, int32 offset, int32 size);
void* _rwErrorClose(void* instance, int32 offset, int32 size);
void* _rwVectorOpen(void* instance, int32 offset, int32 size);
void* _rwVectorClose(void* instance, int32 offset, int32 size);
void* _rwColorOpen(void* instance, int32 offset, int32 size);
void* _rwColorClose(void* instance, int32 offset, int32 size);
void* _rwMatrixOpen(void* instance, int32 offset, int32 size);
void* _rwMatrixClose(void* instance, int32 offset, int32 size);
void* _rwFrameOpen(void* instance, int32 offset, int32 size);
void* _rwFrameClose(void* instance, int32 offset, int32 size);
void* _rwStreamModuleOpen(void* instance, int32 offset, int32 size);
void* _rwStreamModuleClose(void* instance, int32 offset, int32 size);
void* _rwCameraOpen(void* instance, int32 offset, int32 size);
void* _rwCameraClose(void* instance, int32 offset, int32 size);
void* _rwImageOpen(void* instance, int32 offset, int32 size);
void* _rwImageClose(void* instance, int32 offset, int32 size);
void* _rwRasterOpen(void* instance, int32 offset, int32 size);
void* _rwRasterClose(void* instance, int32 offset, int32 size);
void* _rwTextureOpen(void* instance, int32 offset, int32 size);
void* _rwTextureClose(void* instance, int32 offset, int32 size);
void* _rwRenderPipelineOpen(void* instance, int32 offset, int32 size);
void* _rwRenderPipelineClose(void* instance, int32 offset, int32 size);
void* _rwIm3DOpen(void* instance, int32 offset, int32 size);
void* _rwIm3DClose(void* instance, int32 offset, int32 size);
void* _rwResourcesOpen(void* instance, int32 offset, int32 size);
void* _rwResourcesClose(void* instance, int32 offset, int32 size);

// ---- globals (initial values TERAMATI from .data/.bss) -----------
// engineTKList 0x85A608 {sizeof(RwGlobals), sizeof(RwGlobals), 0, 0,
// nullptr, nullptr}; engineInstancesOpened 0x89A360;
// staticGlobals 0x89A368. All file-static in the original.
static RwPluginRegistry engineTKList = {648, 648, 0, 0, nullptr, nullptr};
static int32 engineInstancesOpened = 0;
static RwGlobals staticGlobals = {};

static RwGlobals* Instance() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}
static void SetInstance(RwGlobals* instance) {
    RwEngineInstance = instance;
}

// Inlined error report (TERAMATI at every site): pluginID is
// stored 0, errorCode is the _rwerror result (quirk).
static void SetRequestError(int32 request) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(0x18, request);
    RwErrorSet(&error);
}
static void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}

// Request through the open device (RwGlobals +0x20), no null
// checks anywhere (quirk).
static RwBool SystemRequest(int32 request, void* out, void* in,
                            int32 numIn) {
    return Instance()->dOpenDevice.fpSystem(request, out, in, numIn);
}
// Request returning an int32 through out; failure sets the error
// and yields -1 (TERAMATI pattern).
static int32 SystemRequestInt(int32 request) {
    int32 value;
    if (!SystemRequest(request, &value, nullptr, 0)) {
        SetRequestError(request);
        return -1;
    }
    return value;
}
// Request returning RwBool; failure sets the error.
static RwBool SystemRequestBool(int32 request, int32 numIn) {
    if (!SystemRequest(request, nullptr, nullptr, numIn)) {
        SetRequestError(request);
        return 0;
    }
    return 1;
}

RwBool _rwDeviceSystemRequest(RwDevice* device, int32 request, void* out,
                              void* in, int32 numIn) { // 0x26E708
    if (device->fpSystem(request, out, in, numIn))
        return 1;
    switch (request) {
    case 13:
        *static_cast<int32*>(out) = 1;
        return 1;
    case 14:
        if (numIn == 0) {
            // stringFuncs strcpy slot at RwGlobals +0x1E0.
            using StrcpyFn = char* (*)(char* dst, const char* src);
            auto strcpyFn = *reinterpret_cast<StrcpyFn*>(
                reinterpret_cast<char*>(RwEngineInstance) + 0x1E0);
            strcpyFn(static_cast<char*>(out), "Only rendering sub system");
            return 1;
        }
        break;
    case 15:
        *static_cast<int32*>(out) = 0;
        return 1;
    case 16:
        if (numIn == 0)
            return 1;
        break;
    case 17:
    case 18:
        return 1;
    default:
        break;
    }
    SetRequestError(request);
    return 0;
}

int32 _rwGetNumEngineInstances() { // 0x26E800
    return engineInstancesOpened;
}

uint32 RwEngineGetVersion() { // 0x26E80C
    return 0x03060003;
}

int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor ctor,
                             RwPluginObjectDestructor dtor) { // 0x26E818
    return _rwPluginRegistryAddPlugin(&engineTKList, size, pluginID, ctor,
                                      dtor, nullptr);
}

int32 RwEngineGetPluginOffset(uint32 pluginID) { // 0x26E84C
    return _rwPluginRegistryGetPluginOffset(&engineTKList, pluginID);
}

int32 RwEngineGetNumSubSystems() { // 0x26E864
    int32 numSubSystems = 1;
    if (SystemRequest(13, &numSubSystems, nullptr, 0))
        return numSubSystems;
    return 1;
}

RwSubSystemInfo* RwEngineGetSubSystemInfo(RwSubSystemInfo* info,
                                          int32 index) { // 0x26E8BC
    if (SystemRequest(14, info, nullptr, index))
        return info;
    if (index == 0) {
        using StrcpyFn = char* (*)(char* dst, const char* src);
        auto strcpyFn = *reinterpret_cast<StrcpyFn*>(
            reinterpret_cast<char*>(RwEngineInstance) + 0x1E0);
        strcpyFn(info->name, "Only rendering sub system");
        return info;
    }
    SetRequestError(14);
    return nullptr;
}

int32 RwEngineGetCurrentSubSystem() { // 0x26E958
    int32 current;
    if (SystemRequest(15, &current, nullptr, 0))
        return current;
    return 0;
}

RwBool RwEngineSetSubSystem(int32 index) { // 0x26E9A4
    if (SystemRequest(16, nullptr, nullptr, index))
        return 1;
    if (index == 0)
        return 1;
    SetRequestError(16);
    return 0;
}

int32 RwEngineGetNumVideoModes() { // 0x26EA1C
    return SystemRequestInt(5);
}

RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* mode,
                                      int32 index) { // 0x26EA88
    if (SystemRequest(6, mode, nullptr, index))
        return mode;
    SetRequestError(6);
    return nullptr;
}

int32 RwEngineGetCurrentVideoMode() { // 0x26EAF8
    return SystemRequestInt(10);
}

RwBool RwEngineSetVideoMode(int32 index) { // 0x26EB64
    return SystemRequestBool(7, index);
}

int32 RwEngineGetTextureMemorySize() { // 0x26EBD0
    return SystemRequestInt(12);
}

int32 RwEngineGetMaxTextureSize() { // 0x26EC3C
    return SystemRequestInt(19);
}

RwBool RwEngineSetFocus(int32 focus) { // 0x26ECA8
    return SystemRequestBool(8, focus);
}

RwMetrics* RwEngineGetMetrics() { // 0x26ED14
    return Instance()->metrics;
}

RwBool RwEngineStop() { // 0x26ED28
    RwGlobals* instance = Instance();
    instance->dOpenDevice.fpSystem(18, nullptr, nullptr, 0);
    _rwPluginRegistryDeInitObject(&engineTKList, instance);
    RwBool result = instance->dOpenDevice.fpSystem(3, nullptr, nullptr, 0);
    if (!result) {
        SetRequestError(3);
        return 0;
    }
    Instance()->engineStatus = 2;
    return result;
}

RwBool RwEngineStart() { // 0x26EDC8
    RwGlobals* instance = Instance();
    if (!SystemRequest(2, nullptr, nullptr, 0)) {
        SetRequestError(2);
        return 0;
    }
    if (!_rwPluginRegistryInitObject(&engineTKList, instance)) {
        RwBool result =
            instance->dOpenDevice.fpSystem(3, nullptr, nullptr, 0);
        if (!result)
            SetRequestError(3);
        return 0;
    }
    RwImageSetGamma(Instance()->dOpenDevice.gammaCorrection);
    instance->dOpenDevice.fpSystem(17, nullptr, nullptr, 0);
    Instance()->engineStatus = 3;
    return 1;
}

RwBool RwEngineClose() { // 0x26EEB0
    RwBool result = SystemRequest(1, nullptr, nullptr, 0);
    if (!result) {
        SetRequestError(1);
        return result;
    }
    RwGlobals* instance = Instance();
    std::memcpy(&staticGlobals, instance, sizeof(RwGlobals));
    SetInstance(&staticGlobals);
    staticGlobals.memoryFuncs.rwfree(instance);
    engineInstancesOpened--;
    Instance()->engineStatus = 1;
    return result;
}

RwBool RwEngineOpen(RwEngineOpenParams* params) { // 0x26EF70
    if (!Instance())
        SetInstance(&staticGlobals);
    if (Instance()->engineStatus != 1) {
        SetError(static_cast<int32>(0x80000001));
        return 0;
    }
    if (!params) {
        SetError(static_cast<int32>(0x80000016));
        return 0;
    }
    RwDevice* device = _rwDeviceGetHandle();
    if (!device)
        return 0;
    RwGlobals* instance = static_cast<RwGlobals*>(
        Instance()->memoryFuncs.rwmalloc(engineTKList.sizeOfStruct));
    SetInstance(instance);
    if (!instance) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(static_cast<int32>(0x80000013),
                                   engineTKList.sizeOfStruct);
        RwErrorSet(&error);
        return 0;
    }
    std::memcpy(instance, &staticGlobals, sizeof(RwGlobals));
    // Request 4 failure is reported but does not abort (quirk).
    if (!device->fpSystem(4, &instance->dOpenDevice,
                          &instance->memoryFuncs, 0))
        SetRequestError(4);
    if (!device->fpSystem(0, nullptr, params, 0)) {
        SetRequestError(0);
        std::memcpy(&staticGlobals, instance, sizeof(RwGlobals));
        SetInstance(&staticGlobals);
        staticGlobals.memoryFuncs.rwfree(instance);
        return 0;
    }
    // Request 11 failure likewise does not abort (quirk).
    if (!device->fpSystem(11, instance->stdFunc, nullptr, 29))
        SetRequestError(11);
    engineInstancesOpened++;
    Instance()->engineStatus = 2;
    return 1;
}

RwBool RwEngineTerm() { // 0x26F150
    if (engineInstancesOpened != 0)
        return 0;
    _rwPluginRegistryClose();
    _rwFileSystemClose();
    _rwMemoryClose();
    Instance()->engineStatus = 0;
    return 1;
}

RwBool RwEngineInit(const RwMemoryFunctions* memoryFunctions,
                    uint32 initFlags, uint32 resArenaInitSize) { // 0x26F19C
    SetInstance(&staticGlobals);
    int32 freeListEnable;
    if (initFlags & 1) {
        staticGlobals.memoryAlloc = MallocWrapper;
        staticGlobals.memoryFree = FreeWrapper;
        freeListEnable = 0;
    } else {
        staticGlobals.memoryAlloc = _rwFreeListAllocReal;
        staticGlobals.memoryFree = _rwFreeListFreeReal;
        freeListEnable = 1;
    }
    _rwFreeListEnable(freeListEnable);
    int32 engineStatus = Instance()->engineStatus;
    Instance()->resArenaInitSize = resArenaInitSize;
    if (engineStatus != 0)
        return 0;
    // A failed _rwStringOpen returns with no cleanup (quirk); the
    // later stages unwind in reverse order.
    if (!_rwStringOpen())
        return 0;
    if (!_rwMemoryOpen(memoryFunctions)) {
        _rwStringClose();
        return 0;
    }
    if (!_rwFileSystemOpen()) {
        _rwMemoryClose();
        _rwStringClose();
        return 0;
    }
    if (!_rwPluginRegistryOpen()) {
        _rwFileSystemClose();
        _rwMemoryClose();
        _rwStringClose();
        return 0;
    }
    struct ModulePlugin {
        int32 size;
        uint32 pluginID;
        RwPluginObjectConstructor ctor;
        RwPluginObjectDestructor dtor;
    };
    static const ModulePlugin modules[] = {
        {8, 0x40F, _rwErrorOpen, _rwErrorClose},
        {0x30, 0x401, _rwVectorOpen, _rwVectorClose},
        {0, 0x40D, _rwColorOpen, _rwColorClose},
        {0x28, 0x402, _rwMatrixOpen, _rwMatrixClose},
        {8, 0x403, _rwFrameOpen, _rwFrameClose},
        {8, 0x404, _rwStreamModuleOpen, _rwStreamModuleClose},
        {8, 0x405, _rwCameraOpen, _rwCameraClose},
        {0x238, 0x406, _rwImageOpen, _rwImageClose},
        {0xA8, 0x407, _rwRasterOpen, _rwRasterClose},
        {0x60, 0x408, _rwTextureOpen, _rwTextureClose},
        {0x98, 0x409, _rwRenderPipelineOpen, _rwRenderPipelineClose},
        {0xE8, 0x40A, _rwIm3DOpen, _rwIm3DClose},
        {0x48, 0x40B, _rwResourcesOpen, _rwResourcesClose},
    };
    int32 combined = 0;
    for (const ModulePlugin& module : modules) {
        // _rwPipeAttach runs between the render-pipeline and Im3D
        // registrations, its result ORed in like a plugin offset.
        if (module.pluginID == 0x40A)
            combined |= _rwPipeAttach();
        combined |= _rwPluginRegistryAddPlugin(
            &engineTKList, module.size, module.pluginID, module.ctor,
            module.dtor, nullptr);
    }
    if (combined < 0 || !_rwDeviceRegisterPlugin()) {
        _rwPluginRegistryClose();
        _rwFileSystemClose();
        _rwMemoryClose();
        _rwStringClose();
        return 0;
    }
    Instance()->engineStatus = 1;
    return 1;
}

static void* MallocWrapper(RwFreeList* freeList) { // 0x26F498
    // RwFreeList::entrySize at +0x00 (bamemory.h, TERAMATI).
    int32 entrySize = *reinterpret_cast<int32*>(freeList);
    return Instance()->memoryFuncs.rwmalloc(entrySize);
}

static RwFreeList* FreeWrapper(RwFreeList* freeList,
                               void* entry) { // 0x26F4B0
    Instance()->memoryFuncs.rwfree(entry);
    return freeList;
}
