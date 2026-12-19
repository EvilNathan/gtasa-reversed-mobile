// Adapter penyemaian fake-JNIEnv batch26 (S6b remaining-queue
// batch24; desain batch21 fake-jnienv §4/§6). Inventaris global
// methodID/fieldID/receiver/kelas/VM per TU + mesin seed/restore
// fail-closed untuk kedua sisi (orig base+alamat, rev nama rev_).
// Dokumen + metode inventaris + batas:
// proposals/batch26/fake-jni-adapter.md.
//
// BELUM TERBUKTI di perangkat, 0 klaim: header ini hanya membuat
// penyemaian bisa ditulis; lulus fake = kesetaraan terhadap
// kontrak JNI karangan batch21, bukan bukti ART/Java asli, dan
// notes klaim masa depan wajib menyebutnya (batch21 §2/§4).
#pragma once
#include "fake_jnienv.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace fakejniadapter {

enum Kind : uint8_t {
    kMethod,        // jmethodID instance
    kStaticMethod,  // jmethodID static
    kField,         // jfieldID instance
    kClass,         // jclass global ref
    kObject,        // jobject receiver global ref
    kVm,            // JavaVM*
    kEnv,           // JNIEnv* cache (L36 env)
};

enum SeedFlag : uint32_t {
    kSeedNone = 0,
    // Kontrak Java tidak diketahui (WarGameService L02: tidak ada
    // string kelas/member di lib, init bare-ret — batch17).
    // cls/member/sig nullptr; Seed menolak baris ini apa adanya.
    // Menyemainya butuh nama KARANGAN + keputusan kebijakan
    // terpisah, bukan adapter ini.
    kContractUnknown = 1u << 0,
    // Definisi anon-namespace ganda di rev: tiap TU punya
    // storage lokal sendiri dan nama rev_ tidak diekspor
    // (globalize build_apk hanya untuk definisi tunggal), jadi
    // tidak bisa disemai by-name. Seed menolak. (s_vm L28+L30
    // dulu satu-satunya kasus; disatukan batch27 ke storage
    // tunggal _ZL4s_vm milik L30, kini seedable — flag ini
    // tidak lagi dipakai baris mana pun, dipertahankan agar
    // nilai flag lain tidak bergeser.)
    kRevAnonDup = 1u << 1,
    // Definisi global ganda di rev (nama sama, beberapa TU):
    // --allow-multiple-definition melebur jadi satu storage dan
    // semua referensi mengikat ke situ, jadi menyemai rev_<nama>
    // sekali menyemai semua TU. Seed mendedup slot yang sama.
    kRevMerged = 1u << 2,
    // Satu storage orig dipakai beberapa baris (salinan rev per
    // TU): orig ditulis nilai token yang sama, idempoten.
    kOrigShared = 1u << 3,
    // Salinan rev tidak pernah di-assign di TU-nya (di orig ia
    // storage yang sama dengan TU peng-assign): tanpa seeding
    // nilainya tetap nullptr di rev walau init TU lain jalan.
    kNeverAssignedRev = 1u << 4,
};

struct Entry {
    const char* tu;        // TU definisi rev ("L28", "L46", ...)
    const char* global;    // nama global di source rev
    Kind kind;
    const char* cls;       // kelas Java pemilik (slash), nullptr=?
    const char* member;    // nama method/field, nullptr=?
    const char* sig;       // signature JNI, nullptr=?
    const char* receiver;  // grup receiver ("globalThiz", ...)
    uint32_t origAddr;     // alamat orig (symtab lib ab39a4ce)
    const char* revName;   // nama ekspor libdtrev ("rev_...")
    uint32_t flags;        // SeedFlag
};

// Inventaris 172 baris: definisi global JNI per TU di source rev
// (L02/L28/L30/L36/L39/L40/L41/L42/L46 + globalVM InitOverlay).
// Alamat orig dari symtab lib yang dipakai device-test
// (ab39a4ce; selisih vs target terkunci tetap terbuka), nama rev
// + binding/duplikat dari nm arsip gtarev + dynsym libdtrev
// build 18 Des. Rincian + yang sengaja di luar tabel (statik
// lokal fungsi, s_manager, bool pendamping) di dokumen batch26.
inline const Entry kInventory[] = {
    {"L28", "s_event_globalThiz", kObject, "com/nvidia/devtech/NvEventQueueActivity", nullptr, nullptr, "globalThiz", 0x8b60c0, "rev__ZN12_GLOBAL__N_118s_event_globalThizE", kOrigShared},
    {"L28", "s_getOri", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "getOrientation", "()I", "globalThiz", 0x8b60c8, "rev__ZN12_GLOBAL__N_18s_getOriE", kSeedNone},
    {"L28", "s_loadFile", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "loadFile", "(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawData;", "globalThiz", 0x8b60d0, "rev__ZN12_GLOBAL__N_110s_loadFileE", kSeedNone},
    {"L28", "s_event_dataId", kField, "com/nvidia/devtech/NvEventQueueActivity$RawData", "data", "[B", "rawData", 0x8b60d8, "rev__ZN12_GLOBAL__N_114s_event_dataIdE", kSeedNone},
    {"L28", "s_event_lengthId", kField, "com/nvidia/devtech/NvEventQueueActivity$RawData", "length", "I", "rawData", 0x8b60e0, "rev__ZN12_GLOBAL__N_116s_event_lengthIdE", kSeedNone},
    {"L28", "s_loadTexture", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "loadTexture", "(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawTexture;", "globalThiz", 0x8b60e8, "rev__ZN12_GLOBAL__N_113s_loadTextureE", kSeedNone},
    {"L28", "s_texDataId", kField, "com/nvidia/devtech/NvEventQueueActivity$RawTexture", "data", "[B", "rawTexture", 0x8b60f0, "rev__ZN12_GLOBAL__N_111s_texDataIdE", kSeedNone},
    {"L28", "s_widthId", kField, "com/nvidia/devtech/NvEventQueueActivity$RawTexture", "width", "I", "rawTexture", 0x8b60f8, "rev__ZN12_GLOBAL__N_19s_widthIdE", kSeedNone},
    {"L28", "s_heightId", kField, "com/nvidia/devtech/NvEventQueueActivity$RawTexture", "height", "I", "rawTexture", 0x8b6100, "rev__ZN12_GLOBAL__N_110s_heightIdE", kSeedNone},
    {"L28", "s_initEGL", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "InitEGLAndGLES2", "(I)Z", "globalThiz", 0x8b79b0, "rev__ZN12_GLOBAL__N_19s_initEGLE", kOrigShared},
    {"L28", "s_makeCurrent", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "makeCurrent", "()Z", "globalThiz", 0x8b79b8, "rev__ZN12_GLOBAL__N_113s_makeCurrentE", kOrigShared},
    {"L28", "s_unMakeCurrent", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "unMakeCurrent", "()Z", "globalThiz", 0x8b79c0, "rev__ZN12_GLOBAL__N_115s_unMakeCurrentE", kOrigShared},
    {"L28", "s_swap", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "swapBuffers", "()Z", "globalThiz", 0x8b79c8, "rev__ZN12_GLOBAL__N_16s_swapE", kOrigShared},
    {"L28", "s_finish", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "finish", "()V", "globalThiz", 0x8b81f8, "rev__ZN12_GLOBAL__N_18s_finishE", kSeedNone},
    {"L28", "s_vm", kVm, nullptr, nullptr, nullptr, "-", 0x8bd520, "rev__ZL4s_vm", kRevMerged|kOrigShared},
    {"L30", "s_vm", kVm, nullptr, nullptr, nullptr, "-", 0x8bd520, "rev__ZL4s_vm", kRevMerged|kOrigShared},
    {"L30", "s_hasMid", kMethod, "com/nvidia/devtech/NvUtil", "hasAppLocalValue", "(Ljava/lang/String;)Z", "nvUtil", 0x8bd530, "rev__ZN12_GLOBAL__N_18s_hasMidE", kSeedNone},
    {"L30", "s_getMid", kMethod, "com/nvidia/devtech/NvUtil", "getAppLocalValue", "(Ljava/lang/String;)Ljava/lang/String;", "nvUtil", 0x8bd538, "rev__ZN12_GLOBAL__N_18s_getMidE", kSeedNone},
    {"L30", "s_setMid", kMethod, "com/nvidia/devtech/NvUtil", "setAppLocalValue", "(Ljava/lang/String;Ljava/lang/String;)V", "nvUtil", 0x8bd540, "rev__ZN12_GLOBAL__N_18s_setMidE", kSeedNone},
    {"L30", "s_getParameterMid", kMethod, "com/nvidia/devtech/NvUtil", "getParameter", "(Ljava/lang/String;)Ljava/lang/String;", "nvUtil", 0x8bd548, "rev__ZN12_GLOBAL__N_117s_getParameterMidE", kSeedNone},
    {"L30", "s_nvUtilInstance", kObject, "com/nvidia/devtech/NvUtil", nullptr, nullptr, "nvUtil", 0x8bd550, "rev__ZN12_GLOBAL__N_116s_nvUtilInstanceE", kSeedNone},
    {"L36", "javaVM", kVm, nullptr, nullptr, nullptr, "-", 0x8b4620, "rev_javaVM", kSeedNone},
    {"L36", "env", kEnv, nullptr, nullptr, nullptr, "-", 0x8b4628, "rev_env", kSeedNone},
    {"L36", "cAudioTrack", kClass, "android/media/AudioTrack", nullptr, nullptr, "audioTrackClass", 0x8b4630, "rev_cAudioTrack", kSeedNone},
    {"L36", "mAudioTrack", kMethod, "android/media/AudioTrack", "<init>", "(IIIIII)V", "audioTrack", 0x8b4650, "rev_mAudioTrack", kSeedNone},
    {"L36", "mGetMinBufferSize", kStaticMethod, "android/media/AudioTrack", "getMinBufferSize", "(III)I", "audioTrackClass", 0x8b4658, "rev_mGetMinBufferSize", kSeedNone},
    {"L36", "mPlay", kMethod, "android/media/AudioTrack", "play", "()V", "audioTrack", 0x8b4660, "rev_mPlay", kSeedNone},
    {"L36", "mPause", kMethod, "android/media/AudioTrack", "pause", "()V", "audioTrack", 0x8b4668, "rev_mPause", kSeedNone},
    {"L36", "mStop", kMethod, "android/media/AudioTrack", "stop", "()V", "audioTrack", 0x8b4670, "rev_mStop", kSeedNone},
    {"L36", "mRelease", kMethod, "android/media/AudioTrack", "release", "()V", "audioTrack", 0x8b4678, "rev_mRelease", kSeedNone},
    {"L36", "mWrite", kMethod, "android/media/AudioTrack", "write", "([BII)I", "audioTrack", 0x8b4680, "rev_mWrite", kSeedNone},
    {"L39", "s_DeleteFile", kMethod, "com/wardrumstudios/utils/WarMedia", "DeleteFile", "(Ljava/lang/String;)Z", "globalThiz", 0x8bd5a8, "rev_s_DeleteFile", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L39", "s_FileRename", kMethod, "com/wardrumstudios/utils/WarMedia", "FileRename", "(Ljava/lang/String;Ljava/lang/String;I)Z", "globalThiz", 0x8bd5b0, "rev_s_FileRename", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L39", "s_event_globalThiz", kObject, "com/nvidia/devtech/NvEventQueueActivity", nullptr, nullptr, "globalThiz", 0x8b60c0, "rev_s_event_globalThiz", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_event_globalThiz", kObject, "com/nvidia/devtech/NvEventQueueActivity", nullptr, nullptr, "globalThiz", 0x8b60c0, "rev_s_event_globalThiz", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_initEGL", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "InitEGLAndGLES2", "(I)Z", "globalThiz", 0x8b79b0, "rev_s_initEGL", kNeverAssignedRev|kOrigShared},
    {"L40", "s_makeCurrent", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "makeCurrent", "()Z", "globalThiz", 0x8b79b8, "rev_s_makeCurrent", kNeverAssignedRev|kOrigShared},
    {"L40", "s_unMakeCurrent", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "unMakeCurrent", "()Z", "globalThiz", 0x8b79c0, "rev_s_unMakeCurrent", kNeverAssignedRev|kOrigShared},
    {"L40", "s_swap", kMethod, "com/nvidia/devtech/NvEventQueueActivity", "swapBuffers", "()Z", "globalThiz", 0x8b79c8, "rev_s_swap", kNeverAssignedRev|kOrigShared},
    {"L40", "s_ScreenSetWakeLock", kMethod, "com/wardrumstudios/utils/WarMedia", "ScreenSetWakeLock", "(Z)V", "globalThiz", 0x8bd690, "rev_s_ScreenSetWakeLock", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_IsAppInstalled", kMethod, "com/wardrumstudios/utils/WarMedia", "IsAppInstalled", "(Ljava/lang/String;)Z", "globalThiz", 0x8bd5e8, "rev_s_IsAppInstalled", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_OpenLink", kMethod, "com/wardrumstudios/utils/WarMedia", "OpenLink", "(Ljava/lang/String;)V", "globalThiz", 0x8bd5f0, "rev_s_OpenLink", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_GetDeviceType", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceType", "()I", "globalThiz", 0x8bd5c0, "rev_s_GetDeviceType", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_IsWifiAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "isWiFiAvailable", "()Z", "globalThiz", 0x8bd6b8, "rev_s_IsWifiAvailable", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_IsNetworkAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "isNetworkAvailable", "()Z", "globalThiz", 0x8bd6b0, "rev_s_IsNetworkAvailable", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_addSku", kMethod, "com/wardrumstudios/utils/WarBilling", "AddSKU", "(Ljava/lang/String;)V", "globalThiz", 0x8bdbe8, "rev_s_addSku", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_initBilling", kMethod, "com/wardrumstudios/utils/WarBilling", "InitBilling", "()Z", "globalThiz", 0x8bdbf0, "rev_s_initBilling", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_setBillingKey", kMethod, "com/wardrumstudios/utils/WarBilling", "SetBillingKey", "(Ljava/lang/String;)V", "globalThiz", 0x8bdc08, "rev_s_setBillingKey", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_requestPurchase", kMethod, "com/wardrumstudios/utils/WarBilling", "RequestPurchase", "(Ljava/lang/String;)Z", "globalThiz", 0x8bdbf8, "rev_s_requestPurchase", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "s_localizedPrice", kMethod, "com/wardrumstudios/utils/WarBilling", "LocalizedPrice", "(Ljava/lang/String;)Ljava/lang/String;", "globalThiz", 0x8bdc00, "rev_s_localizedPrice", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L40", "WarAdMob_thiz", kObject, "com/wardrumstudios/utils/WarAdMob", nullptr, nullptr, "warAdMob", 0x8b4f38, "rev__ZN12_GLOBAL__N_113WarAdMob_thizE", kSeedNone},
    {"L40", "s_showAdPopup", kMethod, "com/wardrumstudios/utils/WarAdMob", "ShowAdPopup", "()V", "warAdMob", 0x8b4f40, "rev__ZN12_GLOBAL__N_113s_showAdPopupE", kSeedNone},
    {"L40", "s_getAdState", kMethod, "com/wardrumstudios/utils/WarAdMob", "GetAdState", "(I)I", "warAdMob", 0x8b4f48, "rev__ZN12_GLOBAL__N_112s_getAdStateE", kSeedNone},
    {"L40", "WarService_thiz", kObject, "com/wardrumstudios/utils/WarService", nullptr, nullptr, "warService", 0x8b4f50, "rev__ZN12_GLOBAL__N_115WarService_thizE", kSeedNone},
    {"L40", "s_LocalPushNotification", kMethod, "com/wardrumstudios/utils/WarService", "LocalPushNotification", "(ILjava/lang/String;Ljava/lang/String;)V", "warService", 0x8b4f58, "rev__ZN12_GLOBAL__N_123s_LocalPushNotificationE", kSeedNone},
    {"L40", "s_LocalPushNotificationCancel", kMethod, "com/wardrumstudios/utils/WarService", "LocalPushNotificationCancel", "()V", "warService", 0x8b4f60, "rev__ZN12_GLOBAL__N_129s_LocalPushNotificationCancelE", kSeedNone},
    {"L41", "L41_s_event_globalThiz", kObject, "com/nvidia/devtech/NvEventQueueActivity", nullptr, nullptr, "globalThiz", 0x8b60c0, "rev_L41_s_event_globalThiz", kNeverAssignedRev|kOrigShared},
    {"L41", "WarKeyboard_class", kClass, "com/wardrumstudios/utils/WarMedia", nullptr, nullptr, "warMediaClass", 0x8b4938, "rev_WarKeyboard_class", kSeedNone},
    {"L41", "s_getGamepadType", kMethod, "com/wardrumstudios/utils/WarGamepad", "GetGamepadType", "(I)I", "globalThiz", 0x8bd558, "rev_s_getGamepadType", kSeedNone},
    {"L41", "s_getGamepadButtons", kMethod, "com/wardrumstudios/utils/WarGamepad", "GetGamepadButtons", "(I)I", "globalThiz", 0x8bd560, "rev_s_getGamepadButtons", kSeedNone},
    {"L41", "s_getGamepadAxis", kMethod, "com/wardrumstudios/utils/WarGamepad", "GetGamepadAxis", "(II)F", "globalThiz", 0x8bd568, "rev_s_getGamepadAxis", kSeedNone},
    {"L41", "s_getGamepadTrack", kMethod, "com/wardrumstudios/utils/WarGamepad", "GetGamepadTrack", "(III)I", "globalThiz", 0x8bd570, "rev_s_getGamepadTrack", kSeedNone},
    {"L41", "s_ShowKeyboard", kMethod, "com/wardrumstudios/utils/WarMedia", "ShowKeyboard", "(I)V", "globalThiz", 0x8b4928, "rev_s_ShowKeyboard", kSeedNone},
    {"L41", "s_IsKeyboardShown", kMethod, "com/wardrumstudios/utils/WarMedia", "IsKeyboardShown", "()Z", "globalThiz", 0x8b4930, "rev_s_IsKeyboardShown", kSeedNone},
    {"L41", "s_PlayMovieInWindow", kMethod, "com/wardrumstudios/utils/WarMedia", "PlayMovieInWindow", "(Ljava/lang/String;IIIIFIIIZ)V", "globalThiz", 0x8bd588, "rev_s_PlayMovieInWindow", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_MovieIsSkippable", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetSkippable", "(Z)V", "globalThiz", 0x8bd598, "rev_s_MovieIsSkippable", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_StopMovie", kMethod, "com/wardrumstudios/utils/WarMedia", "StopMovie", "()V", "globalThiz", 0x8bd590, "rev_s_StopMovie", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_IsMoviePlaying", kMethod, "com/wardrumstudios/utils/WarMedia", "IsMoviePlaying", "()I", "globalThiz", 0x8bd5a0, "rev_s_IsMoviePlaying", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_MovieSetText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetText", "(Ljava/lang/String;ZZ)V", "globalThiz", 0x8bd628, "rev_s_MovieSetText", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_MovieClearText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieClearText", "(Z)V", "globalThiz", 0x8bd640, "rev_s_MovieClearText", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_MovieDisplayText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieDisplayText", "(Z)V", "globalThiz", 0x8bd630, "rev_s_MovieDisplayText", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_MovieTextScale", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetTextScale", "(I)V", "globalThiz", 0x8bd638, "rev_s_MovieTextScale", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_GetDeviceType", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceType", "()I", "globalThiz", 0x8bd5c0, "rev_s_GetDeviceType", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_GetAndroidBuildinfo", kMethod, "com/wardrumstudios/utils/WarMedia", "GetAndroidBuildinfo", "(I)Ljava/lang/String;", "globalThiz", 0x8bd5d0, "rev_s_GetAndroidBuildinfo", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_GetDeviceInfo", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceInfo", "(I)I", "globalThiz", 0x8bd5c8, "rev_s_GetDeviceInfo", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_GetDeviceID", kMethod, "com/wardrumstudios/utils/WarMedia", "OBFU_GetDeviceID", "()Ljava/lang/String;", "globalThiz", 0x8bd5d8, "rev_s_GetDeviceID", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_IsTV", kMethod, "com/wardrumstudios/utils/WarMedia", "isTV", "()Z", "globalThiz", 0x8bd6c0, "rev_s_IsTV", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L41", "s_addSku", kMethod, "com/wardrumstudios/utils/WarBilling", "AddSKU", "(Ljava/lang/String;)V", "globalThiz", 0x8bdbe8, "rev_s_addSku", kRevMerged|kOrigShared},
    {"L41", "s_initBilling", kMethod, "com/wardrumstudios/utils/WarBilling", "InitBilling", "()Z", "globalThiz", 0x8bdbf0, "rev_s_initBilling", kRevMerged|kOrigShared},
    {"L41", "s_requestPurchase", kMethod, "com/wardrumstudios/utils/WarBilling", "RequestPurchase", "(Ljava/lang/String;)Z", "globalThiz", 0x8bdbf8, "rev_s_requestPurchase", kRevMerged|kOrigShared},
    {"L41", "s_localizedPrice", kMethod, "com/wardrumstudios/utils/WarBilling", "LocalizedPrice", "(Ljava/lang/String;)Ljava/lang/String;", "globalThiz", 0x8bdc00, "rev_s_localizedPrice", kRevMerged|kOrigShared},
    {"L41", "s_setBillingKey", kMethod, "com/wardrumstudios/utils/WarBilling", "SetBillingKey", "(Ljava/lang/String;)V", "globalThiz", 0x8bdc08, "rev_s_setBillingKey", kRevMerged|kOrigShared},
    {"L42", "s_warHttp", kObject, "com/wardrumstudios/utils/WarHttp", nullptr, nullptr, "warHttp", 0x8bdda0, "rev_s_warHttp", kSeedNone},
    {"L42", "s_warHttp_class", kClass, "com/wardrumstudios/utils/WarHttp", nullptr, nullptr, "warHttpClass", 0x8bdda8, "rev_s_warHttp_class", kSeedNone},
    {"L42", "s_warHttpGet", kMethod, "com/wardrumstudios/utils/WarHttp", "HttpGet", "(Ljava/lang/String;)Ljava/lang/String;", "warHttp", 0x8bddb0, "rev_s_warHttpGet", kSeedNone},
    {"L42", "s_warHttpPost", kMethod, "com/wardrumstudios/utils/WarHttp", "HttpPost", "(Ljava/lang/String;)Ljava/lang/String;", "warHttp", 0x8bddb8, "rev_s_warHttpPost", kSeedNone},
    {"L42", "s_warHttpGetData", kMethod, "com/wardrumstudios/utils/WarHttp", "HttpGetData", "(Ljava/lang/String;)[B", "warHttp", 0x8bddc0, "rev_s_warHttpGetData", kSeedNone},
    {"L42", "s_warAddLineFeeds", kMethod, "com/wardrumstudios/utils/WarHttp", "AddHttpGetLineFeeds", "(Z)V", "warHttp", 0x8bddc8, "rev_s_warAddLineFeeds", kSeedNone},
    {"L42", "s_warHttp_ctor", kMethod, "com/wardrumstudios/utils/WarHttp", "<init>", "(Lcom/wardrumstudios/utils/WarBase;)V", "warHttp", 0x8bddd0, "rev_s_warHttp_ctor", kSeedNone},
    {"L42", "s_GetDeviceLocale", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceLocale", "()I", "globalThiz", 0x8bd5b8, "rev_s_GetDeviceLocale", kNeverAssignedRev|kRevMerged|kOrigShared},
    {"L42", "L42_s_event_globalThiz", kObject, "com/nvidia/devtech/NvEventQueueActivity", nullptr, nullptr, "globalThiz", 0x8b60c0, "rev_L42_s_event_globalThiz", kNeverAssignedRev|kOrigShared},
    {"L46", "s_PlayMovie", kMethod, "com/wardrumstudios/utils/WarMedia", "PlayMovie", "(Ljava/lang/String;F)V", "globalThiz", 0x8bd578, "rev_s_PlayMovie", kSeedNone},
    {"L46", "s_PlayMovieInFile", kMethod, "com/wardrumstudios/utils/WarMedia", "PlayMovieInFile", "(Ljava/lang/String;FII)V", "globalThiz", 0x8bd580, "rev_s_PlayMovieInFile", kSeedNone},
    {"L46", "s_PlayMovieInWindow", kMethod, "com/wardrumstudios/utils/WarMedia", "PlayMovieInWindow", "(Ljava/lang/String;IIIIFIIIZ)V", "globalThiz", 0x8bd588, "rev_s_PlayMovieInWindow", kRevMerged|kOrigShared},
    {"L46", "s_StopMovie", kMethod, "com/wardrumstudios/utils/WarMedia", "StopMovie", "()V", "globalThiz", 0x8bd590, "rev_s_StopMovie", kRevMerged|kOrigShared},
    {"L46", "s_MovieIsSkippable", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetSkippable", "(Z)V", "globalThiz", 0x8bd598, "rev_s_MovieIsSkippable", kRevMerged|kOrigShared},
    {"L46", "s_IsMoviePlaying", kMethod, "com/wardrumstudios/utils/WarMedia", "IsMoviePlaying", "()I", "globalThiz", 0x8bd5a0, "rev_s_IsMoviePlaying", kRevMerged|kOrigShared},
    {"L46", "s_DeleteFile", kMethod, "com/wardrumstudios/utils/WarMedia", "DeleteFile", "(Ljava/lang/String;)Z", "globalThiz", 0x8bd5a8, "rev_s_DeleteFile", kRevMerged|kOrigShared},
    {"L46", "s_FileRename", kMethod, "com/wardrumstudios/utils/WarMedia", "FileRename", "(Ljava/lang/String;Ljava/lang/String;I)Z", "globalThiz", 0x8bd5b0, "rev_s_FileRename", kRevMerged|kOrigShared},
    {"L46", "s_GetDeviceLocale", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceLocale", "()I", "globalThiz", 0x8bd5b8, "rev_s_GetDeviceLocale", kRevMerged|kOrigShared},
    {"L46", "s_GetDeviceType", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceType", "()I", "globalThiz", 0x8bd5c0, "rev_s_GetDeviceType", kRevMerged|kOrigShared},
    {"L46", "s_GetDeviceInfo", kMethod, "com/wardrumstudios/utils/WarMedia", "GetDeviceInfo", "(I)I", "globalThiz", 0x8bd5c8, "rev_s_GetDeviceInfo", kRevMerged|kOrigShared},
    {"L46", "s_GetAndroidBuildinfo", kMethod, "com/wardrumstudios/utils/WarMedia", "GetAndroidBuildinfo", "(I)Ljava/lang/String;", "globalThiz", 0x8bd5d0, "rev_s_GetAndroidBuildinfo", kRevMerged|kOrigShared},
    {"L46", "s_GetDeviceID", kMethod, "com/wardrumstudios/utils/WarMedia", "OBFU_GetDeviceID", "()Ljava/lang/String;", "globalThiz", 0x8bd5d8, "rev_s_GetDeviceID", kRevMerged|kOrigShared},
    {"L46", "s_FileGetArchiveName", kMethod, "com/wardrumstudios/utils/WarMedia", "FileGetArchiveName", "(I)Ljava/lang/String;", "globalThiz", 0x8bd5e0, "rev_s_FileGetArchiveName", kSeedNone},
    {"L46", "s_IsAppInstalled", kMethod, "com/wardrumstudios/utils/WarMedia", "IsAppInstalled", "(Ljava/lang/String;)Z", "globalThiz", 0x8bd5e8, "rev_s_IsAppInstalled", kRevMerged|kOrigShared},
    {"L46", "s_OpenLink", kMethod, "com/wardrumstudios/utils/WarMedia", "OpenLink", "(Ljava/lang/String;)V", "globalThiz", 0x8bd5f0, "rev_s_OpenLink", kRevMerged|kOrigShared},
    {"L46", "s_LoadAllGamesFromCloud", kMethod, "com/wardrumstudios/utils/WarMedia", "LoadAllGamesFromCloud", "()V", "globalThiz", 0x8bd5f8, "rev_s_LoadAllGamesFromCloud", kSeedNone},
    {"L46", "s_LoadGameFromCloud", kMethod, "com/wardrumstudios/utils/WarMedia", "LoadGameFromCloud", "(I[B)Ljava/lang/String;", "globalThiz", 0x8bd600, "rev_s_LoadGameFromCloud", kSeedNone},
    {"L46", "s_SaveGameToCloud", kMethod, "com/wardrumstudios/utils/WarMedia", "SaveGameToCloud", "(I[BI)V", "globalThiz", 0x8bd608, "rev_s_SaveGameToCloud", kSeedNone},
    {"L46", "s_IsCloudAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "IsCloudAvailable", "()Z", "globalThiz", 0x8bd610, "rev_s_IsCloudAvailable", kSeedNone},
    {"L46", "s_NewCloudSaveAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "NewCloudSaveAvailable", "(I)Z", "globalThiz", 0x8bd618, "rev_s_NewCloudSaveAvailable", kSeedNone},
    {"L46", "s_MovieKeepAspectRatio", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieKeepAspectRatio", "(Z)V", "globalThiz", 0x8bd620, "rev_s_MovieKeepAspectRatio", kSeedNone},
    {"L46", "s_MovieSetText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetText", "(Ljava/lang/String;ZZ)V", "globalThiz", 0x8bd628, "rev_s_MovieSetText", kRevMerged|kOrigShared},
    {"L46", "s_MovieDisplayText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieDisplayText", "(Z)V", "globalThiz", 0x8bd630, "rev_s_MovieDisplayText", kRevMerged|kOrigShared},
    {"L46", "s_MovieTextScale", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieSetTextScale", "(I)V", "globalThiz", 0x8bd638, "rev_s_MovieTextScale", kRevMerged|kOrigShared},
    {"L46", "s_MovieClearText", kMethod, "com/wardrumstudios/utils/WarMedia", "MovieClearText", "(Z)V", "globalThiz", 0x8bd640, "rev_s_MovieClearText", kRevMerged|kOrigShared},
    {"L46", "s_GetSpecialBuildType", kMethod, "com/wardrumstudios/utils/WarMedia", "GetSpecialBuildType", "()I", "globalThiz", 0x8bd648, "rev_s_GetSpecialBuildType", kSeedNone},
    {"L46", "s_SendStatEvent", kMethod, "com/wardrumstudios/utils/WarMedia", "SendStatEvent", "(Ljava/lang/String;Z)V", "globalThiz", 0x8bd650, "rev_s_SendStatEvent", kSeedNone},
    {"L46", "s_SendStatEventParam", kMethod, "com/wardrumstudios/utils/WarMedia", "SendStatEvent", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V", "globalThiz", 0x8bd658, "rev_s_SendStatEventParam", kSeedNone},
    {"L46", "s_SendTimedStatEventEnd", kMethod, "com/wardrumstudios/utils/WarMedia", "SendTimedStatEventEnd", "(Ljava/lang/String;)V", "globalThiz", 0x8bd660, "rev_s_SendTimedStatEventEnd", kSeedNone},
    {"L46", "s_getTotalMemory", kMethod, "com/wardrumstudios/utils/WarMedia", "GetTotalMemory", "()I", "globalThiz", 0x8bd668, "rev_s_getTotalMemory", kSeedNone},
    {"L46", "s_getLowThreshhold", kMethod, "com/wardrumstudios/utils/WarMedia", "GetLowThreshhold", "()I", "globalThiz", 0x8bd670, "rev_s_getLowThreshhold", kSeedNone},
    {"L46", "s_getAvailableMemory", kMethod, "com/wardrumstudios/utils/WarMedia", "GetAvailableMemory", "()I", "globalThiz", 0x8bd678, "rev_s_getAvailableMemory", kSeedNone},
    {"L46", "s_getScreenWidthInches", kMethod, "com/wardrumstudios/utils/WarMedia", "GetScreenWidthInches", "()F", "globalThiz", 0x8bd680, "rev_s_getScreenWidthInches", kSeedNone},
    {"L46", "s_GetAppId", kMethod, "com/wardrumstudios/utils/WarMedia", "GetAppId", "()Ljava/lang/String;", "globalThiz", 0x8bd688, "rev_s_GetAppId", kSeedNone},
    {"L46", "s_ScreenSetWakeLock", kMethod, "com/wardrumstudios/utils/WarMedia", "ScreenSetWakeLock", "(Z)V", "globalThiz", 0x8bd690, "rev_s_ScreenSetWakeLock", kRevMerged|kOrigShared},
    {"L46", "s_ServiceAppCommand", kMethod, "com/wardrumstudios/utils/WarMedia", "ServiceAppCommand", "(Ljava/lang/String;Ljava/lang/String;)Z", "globalThiz", 0x8bd698, "rev_s_ServiceAppCommand", kSeedNone},
    {"L46", "s_ServiceAppCommandValue", kMethod, "com/wardrumstudios/utils/WarMedia", "ServiceAppCommandValue", "(Ljava/lang/String;Ljava/lang/String;)I", "globalThiz", 0x8bd6a0, "rev_s_ServiceAppCommandValue", kSeedNone},
    {"L46", "s_ServiceAppCommandInt", kMethod, "com/wardrumstudios/utils/WarMedia", "ServiceAppCommandInt", "(Ljava/lang/String;I)Z", "globalThiz", 0x8bd6a8, "rev_s_ServiceAppCommandInt", kSeedNone},
    {"L46", "s_IsNetworkAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "isNetworkAvailable", "()Z", "globalThiz", 0x8bd6b0, "rev_s_IsNetworkAvailable", kRevMerged|kOrigShared},
    {"L46", "s_IsWifiAvailable", kMethod, "com/wardrumstudios/utils/WarMedia", "isWiFiAvailable", "()Z", "globalThiz", 0x8bd6b8, "rev_s_IsWifiAvailable", kRevMerged|kOrigShared},
    {"L46", "s_IsTV", kMethod, "com/wardrumstudios/utils/WarMedia", "isTV", "()Z", "globalThiz", 0x8bd6c0, "rev_s_IsTV", kRevMerged|kOrigShared},
    {"L46", "s_CreateTextBox", kMethod, "com/wardrumstudios/utils/WarMedia", "CreateTextBox", "(IIIII)V", "globalThiz", 0x8bd6c8, "rev_s_CreateTextBox", kSeedNone},
    {"L46", "s_ConvertToBitmap", kMethod, "com/wardrumstudios/utils/WarMedia", "ConvertToBitmap", "([BI)Z", "globalThiz", 0x8bd6d0, "rev_s_ConvertToBitmap", kSeedNone},
    {"L46", "s_VibratePhone", kMethod, "com/wardrumstudios/utils/WarMedia", "VibratePhone", "(I)V", "globalThiz", 0x8bd6d8, "rev_s_VibratePhone", kSeedNone},
    {"L46", "s_VibratePhoneEffect", kMethod, "com/wardrumstudios/utils/WarMedia", "VibratePhoneEffect", "(I)V", "globalThiz", 0x8bd6e0, "rev_s_VibratePhoneEffect", kSeedNone},
    {"L02", "s_warGameService", kObject, nullptr, nullptr, nullptr, "warGameService", 0x8bdc90, "rev_s_warGameService", kContractUnknown},
    {"L02", "s_warGameService_class", kClass, nullptr, nullptr, nullptr, "warGameService", 0x8bdc98, "rev_s_warGameService_class", kContractUnknown},
    {"L02", "s_warGameService_ctor", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd08, "rev_s_warGameService_ctor", kContractUnknown},
    {"L02", "s_showSignInUI", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdca0, "rev_s_showSignInUI", kContractUnknown},
    {"L02", "s_signOut", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdca8, "rev_s_signOut", kContractUnknown},
    {"L02", "s_showAchievementList", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcb0, "rev_s_showAchievementList", kContractUnknown},
    {"L02", "s_getConnectionStatus", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcb8, "rev_s_getConnectionStatus", kContractUnknown},
    {"L02", "s_GameServiceExists", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcc0, "rev_s_GameServiceExists", kContractUnknown},
    {"L02", "s_unlockAchievement", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcc8, "rev_s_unlockAchievement", kContractUnknown},
    {"L02", "s_incrementAchievement", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcd0, "rev_s_incrementAchievement", kContractUnknown},
    {"L02", "s_showLeaderboards", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcd8, "rev_s_showLeaderboards", kContractUnknown},
    {"L02", "s_showLeaderboard", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdce0, "rev_s_showLeaderboard", kContractUnknown},
    {"L02", "s_submitScore", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdce8, "rev_s_submitScore", kContractUnknown},
    {"L02", "s_SubmitLeaderboardQueryMethod", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcf0, "rev_s_SubmitLeaderboardQueryMethod", kContractUnknown},
    {"L02", "s_CancelLeaderboardQueryMethod", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdcf8, "rev_s_CancelLeaderboardQueryMethod", kContractUnknown},
    {"L02", "s_refreshData", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd00, "rev_s_refreshData", kContractUnknown},
    {"L02", "s_resolveState", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd10, "rev_s_resolveState", kContractUnknown},
    {"L02", "s_saveToCloud", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd18, "rev_s_saveToCloud", kContractUnknown},
    {"L02", "s_loadFromCloud", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd20, "rev_s_loadFromCloud", kContractUnknown},
    {"L02", "s_showSnapshotList", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd28, "rev_s_showSnapshotList", kContractUnknown},
    {"L02", "s_loadSnapshot", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd30, "rev_s_loadSnapshot", kContractUnknown},
    {"L02", "s_loadSnapshotCount", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd38, "rev_s_loadSnapshotCount", kContractUnknown},
    {"L02", "s_saveSnapshot", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd40, "rev_s_saveSnapshot", kContractUnknown},
    {"L02", "s_deleteSnapshot", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd48, "rev_s_deleteSnapshot", kContractUnknown},
    {"L02", "s_deleteAllSnapshots", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd50, "rev_s_deleteAllSnapshots", kContractUnknown},
    {"L02", "s_saveScreenshot", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd58, "rev_s_saveScreenshot", kContractUnknown},
    {"L02", "s_getPlayerName", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd60, "rev_s_getPlayerName", kContractUnknown},
    {"L02", "s_startQuickGame", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd68, "rev_s_startQuickGame", kContractUnknown},
    {"L02", "s_startInvitedGame", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd70, "rev_s_startInvitedGame", kContractUnknown},
    {"L02", "s_invitePlayers", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd78, "rev_s_invitePlayers", kContractUnknown},
    {"L02", "s_sendData", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd80, "rev_s_sendData", kContractUnknown},
    {"L02", "s_leaveRoom", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd88, "rev_s_leaveRoom", kContractUnknown},
    {"L02", "s_updateMuliplayer", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd90, "rev_s_updateMuliplayer", kContractUnknown},
    {"L02", "s_setPopupView", kMethod, nullptr, nullptr, nullptr, "warGameService", 0x8bdd98, "rev_s_setPopupView", kContractUnknown},
    {"InitOverlay", "globalVM", kVm, nullptr, nullptr, nullptr, "-", 0x8b79d0, "rev_globalVM", kSeedNone},
};
inline constexpr size_t kInventoryCount =
    sizeof(kInventory) / sizeof(kInventory[0]);

inline bool Seedable(const Entry& e) {
    return e.origAddr != 0 && e.revName != nullptr &&
           !(e.flags & (kContractUnknown | kRevAnonDup));
}

// Resolver sisi: orig = base DSO orig (adapter case mengambilnya
// via dladdr fungsi orig), rev = dlsym nama rev_ (Ctx::revNamedFn
// di framework; fungsi bebas di sini agar header bisa diuji host
// tanpa framework.h).
struct Resolver {
    uintptr_t origBase = 0;
    std::function<void*(const char* revName)> revNamed;
};

struct Report {
    int requested = 0;
    int seeded = 0;       // baris yang ditulis (slot unik di bawah)
    int slots = 0;        // slot pointer unik yang ditulis
    int refused = 0;      // baris tak-seedable/tak-ter-resolve
    std::string firstRefusal;  // "TU global: sebab"
};

// Sesi seed satu sisi. Urutan pakai per sisi (batch21 §4):
//   fakejni::Reset(specSama);
//   SeedSession s; s.Seed(resolver, side, entries)  // fail-closed
//   ... panggil fungsi target dengan fakejni::Env() ...
//   dump = fakejni::Dump(); s.Restore();
// Receiver dibuat ulang per sesi (token sisi pertama tidak sah di
// sisi kedua); grup receiver yang sama berbagi satu token, dan
// urutan alokasi mengikuti urutan entries agar ordinal log sama
// antar sisi bila entries sama. Nilai lama tiap slot disimpan dan
// dipulihkan persis oleh Restore()/destruktor.
class SeedSession {
  public:
    SeedSession() = default;
    SeedSession(const SeedSession&) = delete;
    SeedSession& operator=(const SeedSession&) = delete;
    ~SeedSession() { Restore(); }

    // side 0=orig (base+origAddr), 1=rev (revNamed). Semua baris
    // di-resolve + token dibuat DULU; satu saja gagal = tidak ada
    // slot yang ditulis (fail-closed, Report.firstRefusal terisi).
    bool Seed(const Resolver& res, int side,
              const std::vector<const Entry*>& entries,
              Report* report = nullptr) {
        Report rep;
        rep.requested = (int)entries.size();
        auto refuse = [&](const Entry& e, const char* why) {
            ++rep.refused;
            if (rep.firstRefusal.empty())
                rep.firstRefusal = std::string(e.tu) + " " + e.global +
                                   ": " + why;
        };
        struct Pending {
            void** slot;
            void* value;
        };
        std::vector<Pending> pending;
        std::map<std::string, void*> receivers;
        for (const Entry* ep : entries) {
            const Entry& e = *ep;
            if (!Seedable(e)) {
                refuse(e, (e.flags & kContractUnknown)
                              ? "kontrak Java tidak diketahui"
                              : "storage rev anon ganda, tak ter-resolve by-name");
                continue;
            }
            void** slot = nullptr;
            if (side == 0) {
                if (!res.origBase) {
                    refuse(e, "origBase kosong");
                    continue;
                }
                slot = reinterpret_cast<void**>(res.origBase +
                                                e.origAddr);
            } else {
                if (!res.revNamed) {
                    refuse(e, "resolver rev kosong");
                    continue;
                }
                slot = static_cast<void**>(res.revNamed(e.revName));
                if (!slot) {
                    refuse(e, "nama rev tidak ter-resolve");
                    continue;
                }
            }
            void* value = nullptr;
            switch (e.kind) {
                case kMethod:
                    value = fakejni::SeedId(e.cls, e.member, e.sig,
                                            false, false);
                    break;
                case kStaticMethod:
                    value = fakejni::SeedId(e.cls, e.member, e.sig,
                                            true, false);
                    break;
                case kField:
                    value = fakejni::SeedId(e.cls, e.member, e.sig,
                                            false, true);
                    break;
                case kClass:
                    value = fakejni::SeedClass(e.cls);
                    break;
                case kObject: {
                    auto it = receivers.find(e.receiver);
                    if (it == receivers.end()) {
                        void* obj = fakejni::SeedObject(e.cls);
                        it = receivers.emplace(e.receiver, obj).first;
                    }
                    value = it->second;
                    break;
                }
                case kVm:
                    value = fakejni::Vm();
                    break;
                case kEnv:
                    value = fakejni::Env();
                    break;
            }
            if (!value) {
                refuse(e, "kelas di luar kontrak fake");
                continue;
            }
            pending.push_back({slot, value});
        }
        if (rep.refused > 0) {
            if (report) *report = rep;
            return false;  // tidak ada slot ditulis
        }
        for (const Pending& p : pending) {
            bool known = false;
            for (const Saved& s : saved_)
                if (s.slot == p.slot) known = true;
            if (!known) saved_.push_back({p.slot, *p.slot});
            *p.slot = p.value;
            ++rep.seeded;
        }
        rep.slots = (int)saved_.size();
        if (report) *report = rep;
        return true;
    }

    void Restore() {
        for (size_t i = saved_.size(); i-- > 0;)
            *saved_[i].slot = saved_[i].old;
        saved_.clear();
    }
    size_t SlotCount() const { return saved_.size(); }

  private:
    struct Saved {
        void** slot;
        void* old;
    };
    std::vector<Saved> saved_;
};

// Pemilih baris: semua baris satu TU, atau semua baris seedable
// (untuk validasi inventaris; Seed atasnya tetap fail-closed per
// resolver nyata).
inline std::vector<const Entry*> ByTu(const char* tu) {
    std::vector<const Entry*> out;
    for (const Entry& e : kInventory)
        if (std::strcmp(e.tu, tu) == 0) out.push_back(&e);
    return out;
}
inline std::vector<const Entry*> AllSeedable() {
    std::vector<const Entry*> out;
    for (const Entry& e : kInventory)
        if (Seedable(e)) out.push_back(&e);
    return out;
}
inline const Entry* Find(const char* tu, const char* global) {
    for (const Entry& e : kInventory)
        if (std::strcmp(e.tu, tu) == 0 &&
            std::strcmp(e.global, global) == 0)
            return &e;
    return nullptr;
}

}  // namespace fakejniadapter
