// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarHttp {
    public WarBase base;
    public WarHttp(WarBase a0) { this.base = a0; JniStubRecorder.logOnly("WarHttp.<init>(Lcom/wardrumstudios/utils/WarBase;)V", a0); }
    public void AddHttpGetLineFeeds(boolean a0) { JniStubRecorder.logOnly("WarHttp.AddHttpGetLineFeeds(Z)V", a0); }
    public java.lang.String HttpGet(java.lang.String a0) { return JniStubRecorder.string("WarHttp.HttpGet(Ljava/lang/String;)Ljava/lang/String;", "stub-http-get", a0); }
    public byte[] HttpGetData(java.lang.String a0) { return JniStubRecorder.bytes("WarHttp.HttpGetData(Ljava/lang/String;)[B", new byte[]{1, 2, 3, 4}, a0); }
    public java.lang.String HttpPost(java.lang.String a0) { return JniStubRecorder.string("WarHttp.HttpPost(Ljava/lang/String;)Ljava/lang/String;", "stub-http-post", a0); }
}
