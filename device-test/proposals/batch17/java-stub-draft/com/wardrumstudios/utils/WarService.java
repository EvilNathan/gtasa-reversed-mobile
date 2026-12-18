// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarService {
    public void LocalPushNotification(int a0, java.lang.String a1, java.lang.String a2) { JniStubRecorder.logOnly("WarService.LocalPushNotification(ILjava/lang/String;Ljava/lang/String;)V", a0, a1, a2); }
    public void LocalPushNotificationCancel() { JniStubRecorder.logOnly("WarService.LocalPushNotificationCancel()V"); }
    public native void jniWarService();
}
