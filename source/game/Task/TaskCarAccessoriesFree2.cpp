// See TaskCarAccessoriesFree2.h. All addresses/offsets
// TERAMATI from the arm64 disassembly of the locked target
// unless marked otherwise.

#include "TaskCarAccessoriesFree2.h"

namespace {

extern "C" {
// CAEVehicleAudioEntity::GetVehicleTypeForAudio, 0x489B14.
int16 ExtGetVehicleTypeForAudio(void* audioEntity)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
// CAEPedSpeechAudioEntity::IsPedFemaleForAudio, 0x478C08.
uint8 ExtIsPedFemaleForAudio(void* audioEntity)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
} // extern "C"

// vehicle+0x198 (m_VehicleAudioEntity, Vehicles/Vehicle.h).
void* VehicleAudioEntity(CVehicle* vehicle) {
    return static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x198;
}

// True unless Say's low 16 bits are all set (bics with
// #0xFFFF at 0x6130FC / 0x613158).
uint8 SayResult(CPed* ped, uint16 id, uint32 delay) {
    const int16 result = ped->Say(id, delay, 1.0f, 0, 0, 0);
    return static_cast<uint16>(result) != 0xFFFF ? 1 : 0;
}

} // namespace

// 0x613070
uint8 SayJacking(CPed* ped, CPed* occupant, CVehicle* vehicle,
                 uint32 delay) {
    void* const audio = VehicleAudioEntity(vehicle);
    uint16 id;
    if (static_cast<uint16>(ExtGetVehicleTypeForAudio(audio)) == 1) {
        id = 0x79;
    } else if (static_cast<uint16>(ExtGetVehicleTypeForAudio(audio)) !=
               0) {
        id = 0x7C;
    } else {
        id = ExtIsPedFemaleForAudio(&occupant->m_PedSpeechAudioEntity)
                 ? 0x7A
                 : 0x7B;
    }
    return SayResult(ped, id, delay);
}

// 0x613110
uint8 SayJacked(CPed* ped, CVehicle* vehicle, uint32 delay) {
    const uint16 type = static_cast<uint16>(
        ExtGetVehicleTypeForAudio(VehicleAudioEntity(vehicle)));
    return SayResult(ped, type != 0 ? 0x77 : 0x76, delay);
}
