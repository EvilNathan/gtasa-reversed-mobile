// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarAdMob {
    public int GetAdState(int a0) { return JniStubRecorder.integer("WarAdMob.GetAdState(I)I", 0, a0); }
    public void ShowAdPopup() { JniStubRecorder.logOnly("WarAdMob.ShowAdPopup()V"); }
    public native void jniWarAdMob();
}
