// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarBilling extends WarGamepad {
    public void AddSKU(java.lang.String a0) { JniStubRecorder.logOnly("WarBilling.AddSKU(Ljava/lang/String;)V", a0); }
    public boolean InitBilling() { return JniStubRecorder.bool("WarBilling.InitBilling()Z", true); }
    public java.lang.String LocalizedPrice(java.lang.String a0) { return JniStubRecorder.string("WarBilling.LocalizedPrice(Ljava/lang/String;)Ljava/lang/String;", "Rp0", a0); }
    public boolean RequestPurchase(java.lang.String a0) { return JniStubRecorder.bool("WarBilling.RequestPurchase(Ljava/lang/String;)Z", true, a0); }
    public void SetBillingKey(java.lang.String a0) { JniStubRecorder.logOnly("WarBilling.SetBillingKey(Ljava/lang/String;)V", a0); }
    public native void notifyChange(String a0, int a1);
    public native void changeConnection(boolean a0);
}
