// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.nvidia.devtech;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class NvEventQueueActivity extends com.wardrumstudios.utils.WarMedia {
    public static class RawData { public int length; public byte[] data; }
    public static class RawTexture { public int width; public int height; public byte[] data; }
    public boolean InitEGLAndGLES2(int a0) { return JniStubRecorder.bool("NvEventQueueActivity.InitEGLAndGLES2(I)Z", true, a0); }
    public void finish() { JniStubRecorder.logOnly("NvEventQueueActivity.finish()V"); }
    public int getOrientation() { return JniStubRecorder.integer("NvEventQueueActivity.getOrientation()I", 0); }
    public boolean getSupportPauseResume() { return JniStubRecorder.bool("NvEventQueueActivity.getSupportPauseResume()Z", true); }
    public RawData loadFile(String a0) { byte[] d = JniStubRecorder.bytes("NvEventQueueActivity.loadFile(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawData;", new byte[]{1,2,3,4}, a0); RawData r = new RawData(); r.data = d; r.length = d == null ? 0 : d.length; return r; }
    public RawTexture loadTexture(String a0) { byte[] d = JniStubRecorder.bytes("NvEventQueueActivity.loadTexture(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$RawTexture;", new byte[]{1,2,3,4}, a0); RawTexture r = new RawTexture(); r.width = 2; r.height = 2; r.data = d; return r; }
    public boolean makeCurrent() { return JniStubRecorder.bool("NvEventQueueActivity.makeCurrent()Z", true); }
    public boolean swapBuffers() { return JniStubRecorder.bool("NvEventQueueActivity.swapBuffers()Z", true); }
    public boolean unMakeCurrent() { return JniStubRecorder.bool("NvEventQueueActivity.unMakeCurrent()Z", true); }
    public native boolean init(boolean a0);
    public native boolean touchEvent(int a0, int a1, int a2, android.view.MotionEvent a3);
    public native boolean multiTouchEvent(int a0, int a1, int a2, int a3, int a4, int a5, android.view.MotionEvent a6);
    public native boolean multiTouchEvent4(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, android.view.MotionEvent a10);
    public native boolean keyEvent(int a0, int a1, int a2, int a3, android.view.KeyEvent a4);
    public native boolean accelerometerEvent(float a0, float a1, float a2);
    public native void cleanup();
    public native void setWindowSize(int a0, int a1);
    public native void quitAndWait();
    public native void resumeEvent();
    public native void pauseEvent();
    public native void imeClosed();
    public native void lowMemoryEvent();
    public native void jniNvAPKInit(Object a0);
}
