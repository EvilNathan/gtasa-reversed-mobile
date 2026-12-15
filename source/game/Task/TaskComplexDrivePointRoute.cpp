#include "TaskComplexDrivePointRoute.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The inline
// CTaskComplexDriveToPoint subtask (size 0x50) is written by
// raw offset: vehicle 0x18, cruiseSpeed 0x20,
// desiredCarModel 0x24, drivingStyle 0x28, asDriver byte
// 0x2C, isCarSetUp byte 0x30, target 0x34, mode 0x40,
// targetRadius 0x44, achievedTarget byte 0x48; the orig*
// bytes 0x2D..0x2F and padding stay as allocated.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void* ExtPointRouteNew(std::size_t size)
    asm("_ZN11CPointRoutenwEm");
void ExtPointRouteDelete(void* ptr) asm("_ZN11CPointRoutedlEPv");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtCarDrive[] asm("_ZTV20CTaskComplexCarDrive")
    __attribute__((weak));
extern char vtDriveToPoint[]
    asm("_ZTV24CTaskComplexDriveToPoint")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Pool-allocated deep copy; copies m_iRouteSize points with
// no 8-point bound (quirk, TERAMATI in ctor and Clone).
CPointRoute* CopyRoute(const CPointRoute& route) {
    auto* copy =
        static_cast<CPointRoute*>(ExtPointRouteNew(0x64));
    copy->m_iRouteSize = route.m_iRouteSize;
    for (int32 i = 0; i < copy->m_iRouteSize; ++i)
        copy->m_routePoints[i] = route.m_routePoints[i];
    return copy;
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

CTaskComplexDrivePointRoute::CTaskComplexDrivePointRoute(
    CVehicle* vehicle, const CPointRoute& route,
    float cruiseSpeed, int32 mode, int32 desiredCarModel,
    float targetRadius, int32 drivingStyle) {
    // No RegisterReference on the vehicle (quirk, TERAMATI).
    m_pVehicle = vehicle;
    m_pRoute = CopyRoute(route);
    m_fCruiseSpeed = cruiseSpeed;
    m_iMode = mode;
    m_iDesiredCarModel = desiredCarModel;
    m_fTargetRadius = targetRadius;
    m_iDrivingStyle = drivingStyle;
    m_iProgress = 0;
}

CTaskComplexDrivePointRoute::~CTaskComplexDrivePointRoute() {
    if (m_pRoute)
        ExtPointRouteDelete(m_pRoute);
}

CTask* CTaskComplexDrivePointRoute::Clone() const {
    // m_iProgress reset by the ctor, not copied (quirk).
    return new CTaskComplexDrivePointRoute(
        m_pVehicle, *m_pRoute, m_fCruiseSpeed, m_iMode,
        m_iDesiredCarModel, m_fTargetRadius, m_iDrivingStyle);
}

int32 CTaskComplexDrivePointRoute::GetTaskType() const {
    return 721;
}

namespace {
// Inline CTaskComplexDriveToPoint aimed at the current route
// point; shared body of CreateFirst/CreateNextSubTask in the
// original (duplicated there, TERAMATI).
CTask* MakeDriveToPointSubTask(
    const CTaskComplexDrivePointRoute& self) {
    void* task = ExtTaskNew(0x50);
    const CVector& point =
        self.m_pRoute->m_routePoints[self.m_iProgress];
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtCarDrive + 0x10;
    At<void*>(task, 0x18) = self.m_pVehicle;
    At<float>(task, 0x20) = self.m_fCruiseSpeed;
    At<int32>(task, 0x24) = self.m_iDesiredCarModel;
    At<int32>(task, 0x28) = self.m_iDrivingStyle;
    At<uint8>(task, 0x2C) = 1; // asDriver
    At<uint8>(task, 0x30) = 0; // isCarSetUp
    if (self.m_pVehicle)
        ExtRegisterReference(self.m_pVehicle,
                             &At<void*>(task, 0x18));
    At<void*>(task, 0) = vtDriveToPoint + 0x10;
    At<CVector>(task, 0x34) = point;
    At<int32>(task, 0x40) = self.m_iMode;
    At<float>(task, 0x44) = self.m_fTargetRadius;
    At<uint8>(task, 0x48) = 0; // achievedTarget
    return static_cast<CTask*>(task);
}
} // namespace

CTask* CTaskComplexDrivePointRoute::CreateNextSubTask(CPed*) {
    // Only exact equality ends the route; progress past the
    // end keeps building subtasks (quirk, TERAMATI). A null
    // m_pRoute is dereferenced unchecked.
    if (++m_iProgress == m_pRoute->m_iRouteSize)
        return nullptr;
    return MakeDriveToPointSubTask(*this);
}

CTask* CTaskComplexDrivePointRoute::CreateFirstSubTask(CPed*) {
    // Uses the current m_iProgress, not always 0 (quirk).
    return MakeDriveToPointSubTask(*this);
}

CTask* CTaskComplexDrivePointRoute::ControlSubTask(CPed*) {
    return m_pSubTask;
}

void CTaskComplexDrivePointRoute::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 721) {
        ExtClassSerializeError(721, GetTaskType());
        return;
    }
    // Null vehicle saves -1 without the pool-ref call
    // (TERAMATI; DriveToPoint calls it unconditionally).
    SaveValue<int32>(m_pVehicle
                         ? ExtGetPoolVehicleRef(m_pVehicle)
                         : -1);
    SaveValue<CPointRoute>(*m_pRoute);
    SaveValue<float>(m_fCruiseSpeed);
    SaveValue<int32>(m_iMode);
    SaveValue<int32>(m_iDesiredCarModel);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<int32>(m_iDrivingStyle);
}

CTask* CTaskComplexDrivePointRoute::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    CPointRoute route;
    route.m_iRouteSize = 0; // zeroed before the load (TERAMATI)
    route = LoadValue<CPointRoute>();
    const float cruiseSpeed = LoadValue<float>();
    const int32 mode = LoadValue<int32>();
    const int32 desiredCarModel = LoadValue<int32>();
    const float targetRadius = LoadValue<float>();
    const int32 drivingStyle = LoadValue<int32>();
    return new CTaskComplexDrivePointRoute(
        vehicle, route, cruiseSpeed, mode, desiredCarModel,
        targetRadius, drivingStyle);
}
