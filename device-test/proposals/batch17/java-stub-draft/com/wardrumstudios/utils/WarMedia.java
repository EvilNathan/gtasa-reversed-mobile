// DRAFT batch17 - NOT in APK/build. See ../../jni-stub-prep.md.
// Generated from inventory in jni-stub-prep.md (source/ grep + lib strings).
package com.wardrumstudios.utils;

import com.evilnathan.gtasareversed.test.stub.JniStubRecorder;

public class WarMedia extends WarBilling {
    public boolean ConvertToBitmap(byte[] a0, int a1) { return JniStubRecorder.bool("WarMedia.ConvertToBitmap([BI)Z", false, a0, a1); }
    public void CreateTextBox(int a0, int a1, int a2, int a3, int a4) { JniStubRecorder.logOnly("WarMedia.CreateTextBox(IIIII)V", a0, a1, a2, a3, a4); }
    public boolean DeleteFile(java.lang.String a0) { return JniStubRecorder.bool("WarMedia.DeleteFile(Ljava/lang/String;)Z", true, a0); }
    public java.lang.String FileGetArchiveName(int a0) { return JniStubRecorder.string("WarMedia.FileGetArchiveName(I)Ljava/lang/String;", "stub-archive", a0); }
    public boolean FileRename(java.lang.String a0, java.lang.String a1, int a2) { return JniStubRecorder.bool("WarMedia.FileRename(Ljava/lang/String;Ljava/lang/String;I)Z", true, a0, a1, a2); }
    public java.lang.String GetAndroidBuildinfo(int a0) { return JniStubRecorder.string("WarMedia.GetAndroidBuildinfo(I)Ljava/lang/String;", "stub-buildinfo", a0); }
    public java.lang.String GetAppId() { return JniStubRecorder.string("WarMedia.GetAppId()Ljava/lang/String;", "stub-app-id"); }
    public int GetAvailableMemory() { return JniStubRecorder.integer("WarMedia.GetAvailableMemory()I", 524288); }
    public int GetDeviceInfo(int a0) { return JniStubRecorder.integer("WarMedia.GetDeviceInfo(I)I", 0, a0); }
    public int GetDeviceLocale() { return JniStubRecorder.integer("WarMedia.GetDeviceLocale()I", 0); }
    public int GetDeviceType() { return JniStubRecorder.integer("WarMedia.GetDeviceType()I", 1); }
    public int GetLowThreshhold() { return JniStubRecorder.integer("WarMedia.GetLowThreshhold()I", 65536); }
    public float GetScreenWidthInches() { return JniStubRecorder.floating("WarMedia.GetScreenWidthInches()F", 5.0f); }
    public int GetSpecialBuildType() { return JniStubRecorder.integer("WarMedia.GetSpecialBuildType()I", 0); }
    public int GetTotalMemory() { return JniStubRecorder.integer("WarMedia.GetTotalMemory()I", 1048576); }
    public boolean IsAppInstalled(java.lang.String a0) { return JniStubRecorder.bool("WarMedia.IsAppInstalled(Ljava/lang/String;)Z", true, a0); }
    public boolean IsCloudAvailable() { return JniStubRecorder.bool("WarMedia.IsCloudAvailable()Z", true); }
    public boolean IsKeyboardShown() { return JniStubRecorder.bool("WarMedia.IsKeyboardShown()Z", false); }
    public int IsMoviePlaying() { return JniStubRecorder.integer("WarMedia.IsMoviePlaying()I", 0); }
    public void LoadAllGamesFromCloud() { JniStubRecorder.logOnly("WarMedia.LoadAllGamesFromCloud()V"); }
    public java.lang.String LoadGameFromCloud(int a0, byte[] a1) { return JniStubRecorder.string("WarMedia.LoadGameFromCloud(I[B)Ljava/lang/String;", "stub-cloud", a0, a1); }
    public void MovieClearText(boolean a0) { JniStubRecorder.logOnly("WarMedia.MovieClearText(Z)V", a0); }
    public void MovieDisplayText(boolean a0) { JniStubRecorder.logOnly("WarMedia.MovieDisplayText(Z)V", a0); }
    public void MovieKeepAspectRatio(boolean a0) { JniStubRecorder.logOnly("WarMedia.MovieKeepAspectRatio(Z)V", a0); }
    public void MovieSetSkippable(boolean a0) { JniStubRecorder.logOnly("WarMedia.MovieSetSkippable(Z)V", a0); }
    public void MovieSetText(java.lang.String a0, boolean a1, boolean a2) { JniStubRecorder.logOnly("WarMedia.MovieSetText(Ljava/lang/String;ZZ)V", a0, a1, a2); }
    public void MovieSetTextScale(int a0) { JniStubRecorder.logOnly("WarMedia.MovieSetTextScale(I)V", a0); }
    public boolean NewCloudSaveAvailable(int a0) { return JniStubRecorder.bool("WarMedia.NewCloudSaveAvailable(I)Z", false, a0); }
    public java.lang.String OBFU_GetDeviceID() { return JniStubRecorder.string("WarMedia.OBFU_GetDeviceID()Ljava/lang/String;", "stub-device-id"); }
    public void OpenLink(java.lang.String a0) { JniStubRecorder.logOnly("WarMedia.OpenLink(Ljava/lang/String;)V", a0); }
    public void PlayMovie(java.lang.String a0, float a1) { JniStubRecorder.logOnly("WarMedia.PlayMovie(Ljava/lang/String;F)V", a0, a1); }
    public void PlayMovieInFile(java.lang.String a0, float a1, int a2, int a3) { JniStubRecorder.logOnly("WarMedia.PlayMovieInFile(Ljava/lang/String;FII)V", a0, a1, a2, a3); }
    public void PlayMovieInWindow(java.lang.String a0, int a1, int a2, int a3, int a4, float a5, int a6, int a7, int a8, boolean a9) { JniStubRecorder.logOnly("WarMedia.PlayMovieInWindow(Ljava/lang/String;IIIIFIIIZ)V", a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
    public void SaveGameToCloud(int a0, byte[] a1, int a2) { JniStubRecorder.logOnly("WarMedia.SaveGameToCloud(I[BI)V", a0, a1, a2); }
    public void ScreenSetWakeLock(boolean a0) { JniStubRecorder.logOnly("WarMedia.ScreenSetWakeLock(Z)V", a0); }
    public void SendStatEvent(java.lang.String a0, java.lang.String a1, java.lang.String a2, boolean a3) { JniStubRecorder.logOnly("WarMedia.SendStatEvent(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V", a0, a1, a2, a3); }
    public void SendStatEvent(java.lang.String a0, boolean a1) { JniStubRecorder.logOnly("WarMedia.SendStatEvent(Ljava/lang/String;Z)V", a0, a1); }
    public void SendTimedStatEventEnd(java.lang.String a0) { JniStubRecorder.logOnly("WarMedia.SendTimedStatEventEnd(Ljava/lang/String;)V", a0); }
    public boolean ServiceAppCommand(java.lang.String a0, java.lang.String a1) { return JniStubRecorder.bool("WarMedia.ServiceAppCommand(Ljava/lang/String;Ljava/lang/String;)Z", true, a0, a1); }
    public boolean ServiceAppCommandInt(java.lang.String a0, int a1) { return JniStubRecorder.bool("WarMedia.ServiceAppCommandInt(Ljava/lang/String;I)Z", true, a0, a1); }
    public int ServiceAppCommandValue(java.lang.String a0, java.lang.String a1) { return JniStubRecorder.integer("WarMedia.ServiceAppCommandValue(Ljava/lang/String;Ljava/lang/String;)I", 0, a0, a1); }
    public void ShowKeyboard(int a0) { JniStubRecorder.logOnly("WarMedia.ShowKeyboard(I)V", a0); }
    public void StopMovie() { JniStubRecorder.logOnly("WarMedia.StopMovie()V"); }
    public void VibratePhone(int a0) { JniStubRecorder.logOnly("WarMedia.VibratePhone(I)V", a0); }
    public void VibratePhoneEffect(int a0) { JniStubRecorder.logOnly("WarMedia.VibratePhoneEffect(I)V", a0); }
    public boolean isNetworkAvailable() { return JniStubRecorder.bool("WarMedia.isNetworkAvailable()Z", true); }
    public boolean isTV() { return JniStubRecorder.bool("WarMedia.isTV()Z", false); }
    public boolean isWiFiAvailable() { return JniStubRecorder.bool("WarMedia.isWiFiAvailable()Z", true); }
    public native void NativeNotifyNetworkChange(int a0);
}
