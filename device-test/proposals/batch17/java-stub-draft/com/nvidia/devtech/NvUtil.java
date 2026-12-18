// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.nvidia.devtech;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class NvUtil {
    private static final NvUtil INSTANCE = new NvUtil();
    public java.lang.String getAppLocalValue(java.lang.String a0) { return JniStubRecorder.string("NvUtil.getAppLocalValue(Ljava/lang/String;)Ljava/lang/String;", "", a0); }
    public static NvUtil getInstance() { JniStubRecorder.logOnly("NvUtil.getInstance()Lcom/nvidia/devtech/NvUtil;"); return INSTANCE; }
    public java.lang.String getParameter(java.lang.String a0) { return JniStubRecorder.string("NvUtil.getParameter(Ljava/lang/String;)Ljava/lang/String;", "", a0); }
    public boolean hasAppLocalValue(java.lang.String a0) { return JniStubRecorder.bool("NvUtil.hasAppLocalValue(Ljava/lang/String;)Z", true, a0); }
    public void setAppLocalValue(java.lang.String a0, java.lang.String a1) { JniStubRecorder.logOnly("NvUtil.setAppLocalValue(Ljava/lang/String;Ljava/lang/String;)V", a0, a1); }
}
