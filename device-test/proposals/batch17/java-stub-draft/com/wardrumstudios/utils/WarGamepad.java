// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarGamepad extends WarBase {
    public float GetGamepadAxis(int a0, int a1) { return JniStubRecorder.floating("WarGamepad.GetGamepadAxis(II)F", 0.0f, a0, a1); }
    public int GetGamepadButtons(int a0) { return JniStubRecorder.integer("WarGamepad.GetGamepadButtons(I)I", 0, a0); }
    public int GetGamepadTrack(int a0, int a1, int a2) { return JniStubRecorder.integer("WarGamepad.GetGamepadTrack(III)I", 0, a0, a1, a2); }
    public int GetGamepadType(int a0) { return JniStubRecorder.integer("WarGamepad.GetGamepadType(I)I", 0, a0); }
    public native boolean processTouchpadAsPointer(android.view.ViewParent a0, boolean a1);
}
