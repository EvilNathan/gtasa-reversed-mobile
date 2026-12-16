// CloudSavesFree — free functions of original
// FrontEnd/CloudSaves.cpp. Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - IsSCCloudAvailable caches IsSCSignedIn in TempSignIn and
//   only refreshes when (uint32)(NextCheckTime + 5000) is
//   strictly below OS_TimeMS() (unsigned compare, so equality
//   keeps the stale value); NextCheckTime is re-read from a
//   second OS_TimeMS() call after the sign-in check.
// - IsSCCloudFree is just cloudGetBufferPtr() == nullptr.
// - SaveSCCloudGameToDisk does nothing for nBytes < 1; the
//   cloud slot maps to PcSave slot SlotNum + 6 and the file is
//   opened OSFDA_User/OSFAT_Write. All results are discarded.
// - UpdateCloudSaves throttles on getUnixTime() (tv_sec * 1000,
//   tv_usec ignored, inlined at both call sites): it returns
//   while currTime < lastUpdateCheck + 30 (30 ms, not seconds),
//   and only stamps lastUpdateCheck when it actually kicks the
//   state machine from 9 to 1.
// - WriteCloudInfo/AddSCCloudWatch share "gtacloudsave.set" in
//   OSFDA_User, writing/reading exactly sizeof(myCloudSaves)
//   (0x182) bytes; errors are discarded.
// - AddSCCloudWatch reads the .set file and zeroes
//   myCloudSaves[i] for occupied PcSave slots 6/7
//   (CGenericGameStorage::GetSlot inlined to ms_Slots[i]) only
//   on the first call (static firstTime, set before the open
//   attempt); the cloudModAddWatch pair is guarded separately
//   by isWatching, also set before the calls.
// - NewSCCloudSaveAvailable always returns false. It kicks the
//   state machine only from state 9, to state 1 for slot 0 and
//   state 6 for any non-zero slot (csinc), then calls
//   cloudModReset. The Date strcmp is skipped when IsModified
//   is set or Date is empty.
// - SaveGameToSCCloud is a tail call to cloudStartUpload with
//   the fixed MIME type "multipart/form-data".
// - OS_ApplicationPreinit passes AND_GetJNIFunc()'s return
//   straight to SetJNEEnvFunc and stores
//   OS_GetDeviceInfo(1) != 0 into hasTouchScreen.
// - SCCloudSaveStateUpdate: states 0..8 dispatch, 9 (and any
//   value above 8, unsigned) idle. Slot 0 runs states 1..4,
//   slot 1 states 5..8. A null download buffer jumps straight
//   to 9 without cloudGetFree/check-mod, and
//   cloudGetBufferPtr is called twice on the success path. After a download the
//   check-mod is started without re-testing cloudIsBusy (the
//   busy test belongs to states 3/7). State 4 advances to 5
//   even when cloudModFind returns null, but state 8 goes to 9
//   either way; both copy the found cloudMod into myCloudSaves,
//   WriteCloudInfo and PopulateSlotInfo only when found.
//   IsSCCloudAvailable/SaveSCCloudGameToDisk/WriteCloudInfo
//   were inlined by the original compiler; calling them here is
//   behaviour-identical.
#include "CloudSavesFree.h"

#include <cstring>
#include <sys/time.h>

namespace {

// getUnixTime (CloudSaves.cpp, inlined at both call sites;
// DWARF abstract origin _Z11getUnixTimev). tv_usec is ignored.
inline long long getUnixTime() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    return static_cast<long long>(tv.tv_sec) * 1000;
}

} // namespace

// Globals (DWARF decl lines in the header).
bool TempSignIn;
int32 NextCheckTime;
int32 CloudSaveState;
cloudMod myCloudSaves[2];
const char* cloudFilename[2] = {"SaveGame0.save", "SaveGame1.save"};
bool isWatching;

// Function statics, asm-labelled with the original mangling but
// global binding (repo convention, cf. MobileMenuFree.cpp).
long long lastUpdateCheck asm("_ZZ16UpdateCloudSavesvE15lastUpdateCheck");
bool firstTime asm("_ZZ15AddSCCloudWatchvE9firstTime");

// 0x341C1C, CloudSaves.cpp:11
bool IsSCCloudAvailable() {
    if (static_cast<uint32>(NextCheckTime + 5000) < OS_TimeMS()) {
        TempSignIn = IsSCSignedIn();
        NextCheckTime = static_cast<int32>(OS_TimeMS());
    }
    return TempSignIn;
}

// 0x341C7C, CloudSaves.cpp:39
bool IsSCCloudFree() {
    return cloudGetBufferPtr() == nullptr;
}

// 0x341C98, CloudSaves.cpp:50
void SaveSCCloudGameToDisk(int32 SlotNum, void* pSaveData,
                           int32 nBytes) {
    if (nBytes >= 1) {
        char saveFilename[128];
        PcSaveHelper.GenerateGameFilename(SlotNum + 6, saveFilename);
        void* saveFile;
        if (OS_FileOpen(OSFDA_User, &saveFile, saveFilename,
                        OSFAT_Write) == 0) {
            OS_FileWrite(saveFile, pSaveData, nBytes);
            OS_FileClose(saveFile);
        }
    }
}

// 0x341D34, CloudSaves.cpp:82
void UpdateCloudSaves() {
    long long currTime = getUnixTime();
    if (currTime < lastUpdateCheck + 30)
        return;
    if (IsSCCloudAvailable() && IsSCCloudFree() &&
        CloudSaveState == 9) {
        CloudSaveState = 1;
        lastUpdateCheck = getUnixTime();
    }
}

// 0x341E14, CloudSaves.cpp:108
void WriteCloudInfo() {
    void* outFile;
    if (OS_FileOpen(OSFDA_User, &outFile, "gtacloudsave.set",
                    OSFAT_Write) == 0) {
        OS_FileWrite(outFile, myCloudSaves, sizeof(myCloudSaves));
        OS_FileClose(outFile);
    }
}

// 0x341E64, CloudSaves.cpp:120
void AddSCCloudWatch() {
    if (!firstTime) {
        firstTime = true;
        void* inFile;
        if (OS_FileOpen(OSFDA_User, &inFile, "gtacloudsave.set",
                        OSFAT_Read) == 0) {
            OS_FileRead(inFile, myCloudSaves, sizeof(myCloudSaves));
            OS_FileClose(inFile);
        }
        // CGenericGameStorage::GetSlot(6/7), inlined to ms_Slots.
        if (CGenericGameStorage::ms_Slots[6] != 0)
            std::memset(&myCloudSaves[0], 0, sizeof(cloudMod));
        if (CGenericGameStorage::ms_Slots[7] != 0)
            std::memset(&myCloudSaves[1], 0, sizeof(cloudMod));
    }
    if (!isWatching) {
        isWatching = true;
        cloudModAddWatch(cloudFilename[0]);
        cloudModAddWatch(cloudFilename[1]);
    }
}

// 0x341F3C, CloudSaves.cpp:144
bool NewSCCloudSaveAvailable(int32 slot) {
    cloudMod* find = cloudModFind(cloudFilename[slot]);
    if (find != nullptr &&
        (find->IsModified ||
         (find->Date[0] != '\0' &&
          std::strcmp(find->Date, myCloudSaves[slot].Date) != 0)) &&
        CloudSaveState == 9) {
        CloudSaveState = slot != 0 ? 6 : 1;
        cloudModReset(cloudFilename[slot]);
    }
    return false;
}

// 0x341FDC, CloudSaves.cpp:158
void SaveGameToSCCloud(int32 SlotNum, const char* saveGameData,
                       int32 filesize) {
    cloudStartUpload(cloudFilename[SlotNum], "multipart/form-data",
                     saveGameData, filesize);
}

// 0x342008, CloudSaves.cpp:176
void OS_ApplicationPreinit() {
    if ((OS_ServiceAppCommand("IsAmazonBuild", "") & 1) != 0)
        SetupDataDownload();
    SetJNEEnvFunc(
        reinterpret_cast<void* (*)(void*)>(AND_GetJNIFunc()));
    hasTouchScreen = OS_GetDeviceInfo(1) != 0;
}

// 0x342058, CloudSaves.cpp:191
void SCCloudSaveStateUpdate() {
    if (!IsSCCloudAvailable())
        return;
    scmainUpdate();
    switch (CloudSaveState) {
    case 0:
        CloudSaveState = 1;
        break;
    case 1:
        if (cloudStartDownload(cloudFilename[0]))
            CloudSaveState = 2;
        break;
    case 2: {
        if (cloudIsBusy())
            break;
        if (cloudGetBufferPtr() == nullptr) {
            CloudSaveState = 9;
            break;
        }
        void* data = cloudGetBufferPtr(); // called twice (quirk)
        int32 length = cloudGetBufferLen();
        SaveSCCloudGameToDisk(0, data, length);
        cloudGetFree();
        cloudStartCheckMod(cloudFilename[0]);
        CloudSaveState = 4;
        break;
    }
    case 3:
        if (cloudIsBusy())
            break;
        cloudStartCheckMod(cloudFilename[0]);
        CloudSaveState = 4;
        break;
    case 4: {
        if (cloudIsBusy())
            break;
        cloudMod* find = cloudModFind(cloudFilename[0]);
        if (find != nullptr) {
            std::memcpy(&myCloudSaves[0], find, sizeof(cloudMod));
            WriteCloudInfo();
            PcSaveHelper.PopulateSlotInfo();
        }
        CloudSaveState = 5;
        break;
    }
    case 5:
        if (cloudStartDownload(cloudFilename[1]))
            CloudSaveState = 6;
        break;
    case 6: {
        if (cloudIsBusy())
            break;
        if (cloudGetBufferPtr() == nullptr) {
            CloudSaveState = 9;
            break;
        }
        void* data = cloudGetBufferPtr(); // called twice (quirk)
        int32 length = cloudGetBufferLen();
        SaveSCCloudGameToDisk(1, data, length);
        cloudGetFree();
        cloudStartCheckMod(cloudFilename[1]);
        CloudSaveState = 8;
        break;
    }
    case 7:
        if (cloudIsBusy())
            break;
        cloudStartCheckMod(cloudFilename[1]);
        CloudSaveState = 8;
        break;
    case 8: {
        if (cloudIsBusy())
            break;
        cloudMod* find = cloudModFind(cloudFilename[1]);
        if (find != nullptr) {
            std::memcpy(&myCloudSaves[1], find, sizeof(cloudMod));
            WriteCloudInfo();
            PcSaveHelper.PopulateSlotInfo();
        }
        CloudSaveState = 9;
        break;
    }
    default: // 9 and above: idle
        break;
    }
}
