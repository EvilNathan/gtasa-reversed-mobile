// AudioScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 3107). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor adds both a SettingSelection(MS_DefaultStation)
//   slider and the RadioSelection for the same setting, sets
//   renderLastAtBottom, then — when the station value is
//   <= 12 — StartRadio(station, 0), Service, StopRadio,
//   Service, RetuneRadio(station), in that order.
// - RadioSelection loads only 11 station textures;
//   radioTex[11] is nullptr (station 12 = off) and ul/lr are
//   left uninitialised until the first Render.
// - RadioSelection::Render ignores its alpha argument, draws
//   the selected station's sprite with alpha 0 (the others
//   115) and then a gradient quad plus four border quads over
//   it; the border colour array is reused for all four, so
//   DrawQuad's in-place alpha scaling compounds per edge.
// - HandleInput: pointerState != 0 delegates to
//   SettingSelection::HandleInput; otherwise a click inside
//   the ul/lr rect picks station
//   int((x - ul.x) * 12 / (lr.x - ul.x)) + 1, except 12 and
//   the current station are ignored (no retune).
// - OnBack calls stack[n-2]->SetPreviousScreen(stack[n-1])
//   when the stack holds at least 2 screens, then removes the
//   top screen, stops the radio, reports frontend event 35
//   and applies the audio settings (no Amazon-download guard,
//   unlike SelectScreen's event reporting).
#include "AudioScreen.h"

#include <cmath>

// ---- external types/functions (minimal, asm-labelled) ----
namespace {

extern "C" {
// MenuScreen methods not declared in the minimal MobileMenu.h
// MenuScreen; the CRGBA argument travels by invisible
// reference, hence the pointer (see header note).
void MenuScreenDrawSprite(void* screen, RwTexture* tex,
                          CRGBA* colour, CVector2D a, CVector2D b,
                          bool keepAlpha)
    asm("_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2D"
        "S3_b");
void MenuScreenDrawQuad(void* screen, CVector2D a, CVector2D b,
                        CRGBA* colours)
    asm("_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop,
                               bool keepIfEmpty)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
void MenuApplyAudioSettings() asm("_Z23Menu_ApplyAudioSettingsv");
void CAudioEngineStartRadio(void* self, int8 station, int8 a)
    asm("_ZN12CAudioEngine10StartRadioEaa");
void CAudioEngineService(void* self)
    asm("_ZN12CAudioEngine7ServiceEv");
void CAudioEngineStopRadio(void* self, void* settings, bool a)
    asm("_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh");
void CAudioEngineRetuneRadio(void* self, int8 station)
    asm("_ZN12CAudioEngine11RetuneRadioEa");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void* TextureDatabaseGetDatabase(const char* name)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TextureDatabaseRegister(void* db)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
RwTexture* TextureDatabaseGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
void RwTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
} // extern "C"

// gMobileMenu's screenStack is protected in MobileMenu.h;
// reach it through this overlay (offsets TERAMATI).
struct RawMobileMenuStack {
    uint8 pad00[0x20];
    uint32 stackNumAlloced;  // 0x20
    uint32 stackNumEntries;  // 0x24
    MenuScreen** stackData;  // 0x28
};

// GetTexture wrapper: fetch + refCount++ (TERAMATI inline).
RwTexture* GetTextureRef(const char* name) {
    RwTexture* tex = TextureDatabaseGetTexture(name);
    tex->refCount++;
    return tex;
}

// DestroyTexture(RwTexture*&) inline (TERAMATI).
void DestroyTexture(RwTexture*& tex) {
    if (tex) {
        RwTextureDestroy(tex);
        tex = nullptr;
    }
}

} // namespace

extern uint8 AudioEngine[] asm("AudioEngine"); // 0xBB65F8
extern int32 lastDevice asm("lastDevice");     // 0x8BE850

// 0x363768
AudioScreen::AudioScreen() : CharSelectScreen("FEH_AUD", true) {
    AddItem(new SettingSelection(MS_SFXVolume));
    AddItem(new SettingSelection(MS_MusicVolume));
    AddItem(new SettingSelection(MS_HRTF));
    AddItem(new SettingSelection(MS_Autotune));
    AddItem(new SettingSelection(MS_DefaultStation));
    AddItem(new RadioSelection());
    AddItem(new ActionSelection("MOB_RTD", &OnRestoreDefaults, 0));
    renderLastAtBottom = true;
    int32 station = MobileSettings_settings[MS_DefaultStation].value;
    if (station <= 12) {
        CAudioEngineStartRadio(AudioEngine,
                               static_cast<int8>(station), 0);
        CAudioEngineService(AudioEngine);
        CAudioEngineStopRadio(AudioEngine, nullptr, false);
        CAudioEngineService(AudioEngine);
        CAudioEngineRetuneRadio(AudioEngine,
                                static_cast<int8>(station));
    }
}

// 0x36396C — ul/lr deliberately uninitialised (see quirk note).
AudioScreen::RadioSelection::RadioSelection()
    : SettingSelection(MS_DefaultStation) {
    TextureDatabaseRegister(TextureDatabaseGetDatabase("txd"));
    radioTex[0] = GetTextureRef("radio_playback");
    radioTex[1] = GetTextureRef("radio_krose");
    radioTex[2] = GetTextureRef("radio_KDST");
    radioTex[3] = GetTextureRef("radio_bounce");
    radioTex[4] = GetTextureRef("radio_SFUR");
    radioTex[5] = GetTextureRef("radio_RLS");
    radioTex[6] = GetTextureRef("radio_RADIOX");
    radioTex[7] = GetTextureRef("radio_csr");
    radioTex[8] = GetTextureRef("radio_kjah");
    radioTex[9] = GetTextureRef("radio_mastersounds");
    radioTex[10] = GetTextureRef("radio_WCTR");
    radioTex[11] = nullptr;
}

// 0x363BD8
AudioScreen::RadioSelection::~RadioSelection() {
    for (int i = 0; i < 12; i++)
        DestroyTexture(radioTex[i]);
}

// 0x363AF8 — data unused (TERAMATI).
void AudioScreen::OnRestoreDefaults(SelectScreen* screen,
                                    int32 data) {
    SelectScreen::OnRestoreDefaults(screen, data);
    MenuApplyAudioSettings();
    CAudioEngineRetuneRadio(
        AudioEngine,
        static_cast<int8>(
            MobileSettings_settings[MS_DefaultStation].value));
}

// 0x363B48
void AudioScreen::Update(float dt) { CharSelectScreen::Update(dt); }

// 0x363B4C
void AudioScreen::Render(int a) { CharSelectScreen::Render(a); }

// 0x363B50
void AudioScreen::OnBack() {
    RawMobileMenuStack& menu =
        *reinterpret_cast<RawMobileMenuStack*>(&gMobileMenu);
    uint32 num = menu.stackNumEntries;
    if (num >= 2)
        menu.stackData[num - 2]->SetPreviousScreen(
            menu.stackData[num - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
    CAudioEngineStopRadio(AudioEngine, nullptr, false);
    CAudioEngineReportFrontendAudioEvent(AudioEngine, 35, 0.0f,
                                         1.0f);
    MenuApplyAudioSettings();
}

// 0x363CE8 — alpha unused (TERAMATI).
void AudioScreen::RadioSelection::Render(SelectScreen* screen,
                                         CVector2D pos,
                                         CVector2D size,
                                         float alpha) {
    (void)alpha;
    float cell = std::fmin(size.y + 2.0f, (size.x + 2.0f) / 12.0f);
    ul = CVector2D(pos.x + size.x * 0.5f - cell * 6.0f,
                   pos.y + size.y * 0.5f - cell * 0.5f);
    lr = CVector2D(ul.x + cell * 12.0f, ul.y + cell);
    CRGBA gradient[4] = {CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0),
                         CRGBA(240, 240, 240, 96),
                         CRGBA(240, 240, 240, 96)};
    CRGBA border[4] = {CRGBA(255, 255, 255, 128),
                       CRGBA(255, 255, 255, 128),
                       CRGBA(255, 255, 255, 128),
                       CRGBA(255, 255, 255, 128)};
    float x = ul.x;
    for (int i = 0; i < 11; i++) {
        int32 selected = MobileSettings_settings[forSetting].value - 1;
        CRGBA colour(255, 255, 255,
                     static_cast<uint8>(i == selected ? 0 : 115));
        MenuScreenDrawSprite(screen, radioTex[i], &colour,
                             CVector2D(x, ul.y),
                             CVector2D(x + cell, lr.y), false);
        if (i == selected) {
            MenuScreenDrawQuad(screen, CVector2D(x, ul.y),
                               CVector2D(x + cell, lr.y), gradient);
            MenuScreenDrawQuad(
                screen, CVector2D(x + 1.0f, ul.y),
                CVector2D(x + cell - 1.0f, ul.y + 0.75f), border);
            MenuScreenDrawQuad(
                screen, CVector2D(x + 1.0f, lr.y - 0.75f),
                CVector2D(x + cell - 1.0f, lr.y), border);
            MenuScreenDrawQuad(screen, CVector2D(x, ul.y),
                               CVector2D(x + 1.0f, lr.y), border);
            MenuScreenDrawQuad(screen,
                               CVector2D(x + cell - 1.0f, ul.y),
                               CVector2D(x + cell, lr.y), border);
        }
        x += cell;
    }
}

// 0x364664 — dt only forwarded on the delegate path.
void AudioScreen::RadioSelection::HandleInput(SelectScreen* screen,
                                              float dt) {
    if (gMobileMenu.pointerState[lastDevice] != 0) {
        SettingSelection::HandleInput(screen, dt);
        return;
    }
    CVector2D pointer = gMobileMenu.pointerCoords[lastDevice];
    if (pointer.y > lr.y || pointer.y < ul.y || pointer.x < ul.x ||
        pointer.x > lr.x)
        return;
    int32 station = static_cast<int32>((pointer.x - ul.x) * 12.0f /
                                       (lr.x - ul.x)) +
                    1;
    if (station == 12)
        return;
    if (station == MobileSettings_settings[MS_DefaultStation].value)
        return;
    MobileSettings_settings[MS_DefaultStation].value = station;
    CAudioEngineRetuneRadio(AudioEngine,
                            static_cast<int8>(station));
}
