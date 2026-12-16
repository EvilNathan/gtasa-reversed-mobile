// CCredits — see Credits.h. Reimplemented from the arm64
// disassembly of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
//
// Behaviour notes (TERAMATI unless marked):
// - Render/Update gate on bCreditsGoing && gMobileMenu
//   screenStack.numEntries (+0x24) == 0 && pendingScreen
//   (+0x30) == nullptr; Render wraps RenderCredits with the
//   printingCredits byte (0xC43668) set/cleared, Update stops
//   the credits when widget 41 (WIDGET_SKIP_CUTSCENE) is
//   released (IsReleased(id, nullptr, 2)).
// - RenderCredits is fully unrolled in the original: 616
//   TheText.Get(key) + PrintCreditText pairs in the order of
//   kEntries below (keys/flags extracted from the disassembly;
//   CRED088 is loaded once into x20 and reused for its 6
//   occurrences). The table loop here preserves call order,
//   arguments and line arithmetic exactly. Flags: bit0 =
//   highlight, bits1-2 = space added to line before the entry
//   (0 / 12.5 / 25 / 37.5, the inlined PrintCreditSpace
//   0.5/1.0/1.5 * 25), bit3 = scale 0.78 instead of 1.1
//   (201 entries in four 0.78 segments: indices 266-309,
//   316-398, 419-450, 462-503, TERAMATI).
// - Scroll offset = (CTimer::m_snTimeInMilliseconds -
//   CreditsStartTime) / 23.0f, unsigned subtraction (quirk:
//   a start time in the future wraps to a huge scroll).
// - PrintCreditText ignores its first float argument
//   (quirk); y = RsGlobal.maximumHeight + line - scroll and
//   the text is drawn only when -CFont::GetHeight(false) < y
//   < maximumHeight (strict, TERAMATI). Shadow pass black at
//   (maximumWidth/2, y), foreground white/grey at
//   (maximumWidth/2 - 1, y - 1); integer width/2 (signed,
//   rounding toward zero). Line always advances by
//   scale * 20, drawn or not.
// - After the entries: RenderFontBuffer, wide-screen borders
//   if TheCamera.m_WideScreenOn (+0x43), the skip widget's
//   CWidgetButton::Draw called directly (not virtually) when
//   present, and bCreditsGoing cleared once
//   line + maximumHeight - scroll < -10.

#include "Credits.h"

#include "../Core/Text.h"            // TheText (reversed)
#include "../Core/Timer.h"           // CTimer (reversed)
#include "../HUD/Font.h"             // CFont/CRGBA (reversed)

namespace credits_ext {

// Externals reached by asm label (see Credits.h dedupe note).
extern uint8 gMobileMenu[] asm("gMobileMenu");       // 0x8BE780
extern uint8 TheCamera[] asm("TheCamera");           // 0xBBA8D0
extern uint8 printingCredits asm("printingCredits"); // 0xC43668

struct RsGlobalView { // 0xC9B320, fields TERAMATI
    void* _pad0;
    int32 maximumWidth;  // +0x8
    int32 maximumHeight; // +0xC
};
extern RsGlobalView RsGlobal asm("RsGlobal");

void DefinedState2d() asm("_Z14DefinedState2dv");
void DrawBordersForWideScreen(void* camera)
    asm("_ZN7CCamera24DrawBordersForWideScreenEv");
void WidgetButtonDraw(void* widget)
    asm("_ZN13CWidgetButton4DrawEv");
// CTouchInterface (reversed) reached by asm label:
// HUD/TouchInterface.h defines its own CRGBA/CRect/CSprite2d
// copies that clash with HUD/Font.h.
bool TouchIsReleased(int32 id, void* coords, int32 priority)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
extern void* TouchWidgets[]
    asm("_ZN15CTouchInterface10m_pWidgetsE");

inline bool MenuClear() {
    return *reinterpret_cast<int32*>(gMobileMenu + 0x24) == 0 &&
           *reinterpret_cast<void**>(gMobileMenu + 0x30) == nullptr;
}

struct CreditEntry {
    const char* key;
    uint8 flags;
};
constexpr CreditEntry kEntries[] = {
    {"CRED000", 1}, {"CRED001", 7}, {"CRED002", 0}, {"CRED003", 7}, 
    {"CRED004", 0}, {"CRED005", 7}, {"CRED006", 0}, {"CRED007", 0}, 
    {"CRED008", 7}, {"CRED009", 0}, {"CRD009A", 7}, {"CRD009B", 0}, 
    {"CRD009C", 0}, {"CRD009D", 0}, {"CRED019", 7}, {"CRED020", 0}, 
    {"CRED010", 7}, {"CRED011", 0}, {"CRED012", 7}, {"CRED013", 0}, 
    {"CRED014", 0}, {"CRD014A", 0}, {"CRED015", 0}, {"CRED016", 7}, 
    {"CRD016A", 0}, {"CRED017", 0}, {"CRED018", 0}, {"CRED028", 7}, 
    {"CRED029", 0}, {"CRED030", 7}, {"CRED031", 0}, {"CRED032", 7}, 
    {"CRED033", 0}, {"CRED034", 0}, {"CRED035", 0}, {"CRED036", 0}, 
    {"CRED047", 7}, {"CRED048", 0}, {"CRED049", 7}, {"CRED050", 0}, 
    {"CRED051", 0}, {"CRED052", 0}, {"CRED053", 7}, {"CRED054", 0}, 
    {"CRED055", 7}, {"CRED056", 0}, {"CRED057", 0}, {"CRED058", 7}, 
    {"CRED059", 0}, {"CRED060", 7}, {"CRED061", 0}, {"CRED062", 0}, 
    {"CRED063", 0}, {"CRED021", 7}, {"CRED022", 0}, {"CRED023", 7}, 
    {"CRED024", 0}, {"CRED025", 0}, {"CRED026", 0}, {"CRED027", 0}, 
    {"CRED064", 7}, {"CRED065", 0}, {"CRED066", 7}, {"CRED067", 0}, 
    {"CRED068", 0}, {"CRED069", 7}, {"CRED070", 0}, {"CRED071", 7}, 
    {"CRED072", 0}, {"CRED073", 0}, {"CRED074", 0}, {"CRED075", 0}, 
    {"CRED037", 7}, {"CRED038", 0}, {"CRED039", 7}, {"CRED040", 0}, 
    {"CRED041", 7}, {"CRED042", 0}, {"CRED043", 0}, {"CRED044", 7}, 
    {"CRED991", 0}, {"CRED045", 0}, {"CRED046", 0}, {"CRED076", 7}, 
    {"CRED077", 0}, {"CRED078", 0}, {"CRED079", 0}, {"CRED080", 0}, 
    {"CRED081", 0}, {"CRED100", 0}, {"CRED082", 0}, {"CRED083", 0}, 
    {"CRED084", 0}, {"CRED085", 0}, {"CRED086", 0}, {"CRED087", 0}, 
    {"CRED088", 7}, {"CRED089", 0}, {"CRED090", 0}, {"CRED091", 0}, 
    {"CRED092", 0}, {"CRED093", 0}, {"CRED094", 0}, {"CRED095", 0}, 
    {"CRED096", 0}, {"CRED097", 0}, {"CRED098", 0}, {"CRED099", 0}, 
    {"CRED101", 0}, {"CRED102", 0}, {"CRED103", 7}, {"CRED104", 0}, 
    {"CRED105", 7}, {"CRED106", 0}, {"CRED088", 7}, {"CRED108", 0}, 
    {"CRED109", 7}, {"CRED110", 0}, {"CRED111", 7}, {"CRED112", 4}, 
    {"CRED113", 7}, {"CRED114", 0}, {"CRED115", 0}, {"CRED116", 7}, 
    {"CRED117", 0}, {"CRED118", 7}, {"CRED997", 0}, {"CRD118A", 0}, 
    {"CRED119", 0}, {"CRED120", 0}, {"CRED996", 0}, {"CRD120A", 0}, 
    {"CRED121", 0}, {"CRD121A", 0}, {"CRED995", 0}, {"CRED122", 0}, 
    {"CRED994", 0}, {"CRED123", 0}, {"CRED124", 0}, {"CRED125", 0}, 
    {"CRED126", 0}, {"CRD126A", 0}, {"CRD126B", 0}, {"CRED127", 0}, 
    {"CRED128", 0}, {"CRED129", 0}, {"CRD129A", 0}, {"CRED130", 0}, 
    {"CRED131", 0}, {"CRED132", 0}, {"CRED133", 0}, {"CRED134", 0}, 
    {"CRED992", 0}, {"CRD134A", 0}, {"CRED135", 0}, {"CRED136", 0}, 
    {"CRD136A", 0}, {"CRED137", 0}, {"CRED138", 0}, {"CRD138A", 0}, 
    {"CRED139", 0}, {"CRED140", 0}, {"CRED141", 0}, {"CRED993", 0}, 
    {"CRED142", 0}, {"CRED143", 0}, {"CRED144", 7}, {"CRED145", 0}, 
    {"CRED146", 7}, {"CRED147", 0}, {"CRED148", 7}, {"CRED149", 0}, 
    {"CRED150", 7}, {"CRED151", 0}, {"CRED152", 7}, {"CRED153", 0}, 
    {"CRD153A", 0}, {"CRED154", 0}, {"CRD154A", 0}, {"CRED155", 7}, 
    {"CRED156", 0}, {"CRED157", 7}, {"CRED158", 0}, {"CRED159", 0}, 
    {"CRED199", 7}, {"CRED200", 7}, {"CRED201", 0}, {"CRED202", 7}, 
    {"CRED203", 0}, {"CRED204", 7}, {"CRED205", 0}, {"CRED206", 7}, 
    {"CRED207", 0}, {"CRED208", 7}, {"CRED209", 0}, {"CRED210", 7}, 
    {"CRED211", 0}, {"CRED212", 7}, {"CRED213", 0}, {"CRED214", 7}, 
    {"CRED215", 0}, {"CRED216", 0}, {"CRED217", 0}, {"CRED218", 7}, 
    {"CRED219", 0}, {"CRED220", 0}, {"CRED221", 0}, {"CRED222", 0}, 
    {"CRED223", 0}, {"CRED224", 0}, {"CRED225", 0}, {"CRED226", 0}, 
    {"CRED227", 0}, {"CRED228", 0}, {"CRED229", 0}, {"CRED230", 0}, 
    {"CRED231", 0}, {"CRED232", 0}, {"CRED233", 0}, {"CRED234", 0}, 
    {"CRED235", 7}, {"CRED236", 0}, {"CRED237", 7}, {"CRED238", 0}, 
    {"CRED239", 0}, {"CRED240", 7}, {"CRED241", 0}, {"CRED242", 0}, 
    {"CRED243", 0}, {"CRED244", 0}, {"CRED245", 0}, {"CRED246", 7}, 
    {"CRED247", 0}, {"CRED248", 7}, {"CRED249", 0}, {"CRED250", 0}, 
    {"CRED251", 7}, {"CRED252", 0}, {"CRED253", 0}, {"CRED254", 7}, 
    {"CRED255", 0}, {"CRED256", 0}, {"CRED257", 7}, {"CRED258", 0}, 
    {"CRED259", 7}, {"CRED260", 0}, {"CRED261", 7}, {"CRED262", 4}, 
    {"CRED263", 7}, {"CRED264", 0}, {"CRED265", 7}, {"CRED266", 0}, 
    {"CRED267", 0}, {"CRED999", 7}, {"CRED998", 4}, {"CRED268", 7}, 
    {"CRED269", 0}, {"CRED270", 0}, {"CRED271", 0}, {"CRED272", 0}, 
    {"CRED273", 0}, {"CRED274", 7}, {"CRED275", 0}, {"CRED276", 0}, 
    {"CRED277", 7}, {"CRED278", 7}, {"CRED279", 8}, {"CRED280", 10}, 
    {"CRED281", 8}, {"CRED282", 8}, {"CRED283", 8}, {"CRED284", 8}, 
    {"CRED285", 8}, {"CRED286", 8}, {"CRED287", 8}, {"CRED288", 8}, 
    {"CRED289", 8}, {"CRED290", 8}, {"CRED291", 8}, {"CRED292", 8}, 
    {"CRED293", 8}, {"CRED294", 8}, {"CRED295", 8}, {"CRED296", 8}, 
    {"CRED297", 8}, {"CRED298", 8}, {"CRED299", 8}, {"CRED300", 8}, 
    {"CRED301", 8}, {"CRED302", 8}, {"CRED303", 8}, {"CRED304", 8}, 
    {"CRED305", 8}, {"CRED306", 8}, {"CRED307", 8}, {"CRED308", 8}, 
    {"CRD308A", 8}, {"CRD308B", 8}, {"CRD308C", 8}, {"CRD308D", 8}, 
    {"CRD308E", 8}, {"CRD308F", 8}, {"CRD308G", 8}, {"CRD308H", 8}, 
    {"CRD308I", 8}, {"CRD308J", 8}, {"CRD308K", 8}, {"CRD308L", 8}, 
    {"CRD308M", 10}, {"CRD308N", 10}, {"CRED309", 7}, {"CRED310", 0}, 
    {"CRED311", 7}, {"CRED312", 0}, {"CRED313", 0}, {"CRED314", 7}, 
    {"CRED315", 8}, {"CRED316", 8}, {"CRED317", 8}, {"CRED318", 8}, 
    {"CRED319", 8}, {"CRED320", 8}, {"CRED321", 8}, {"CRED322", 8}, 
    {"CRED323", 8}, {"CRED324", 8}, {"CRED325", 8}, {"CRED326", 8}, 
    {"CRED327", 8}, {"CRED328", 8}, {"CRED329", 8}, {"CRED330", 8}, 
    {"CRED331", 8}, {"CRED332", 8}, {"CRED333", 8}, {"CRED334", 8}, 
    {"CRED335", 8}, {"CRED336", 8}, {"CRED337", 8}, {"CRED338", 8}, 
    {"CRED339", 8}, {"CRED340", 8}, {"CRED341", 8}, {"CRED342", 8}, 
    {"CRED343", 8}, {"CRED344", 8}, {"CRED345", 8}, {"CRED346", 8}, 
    {"CRED347", 8}, {"CRED348", 8}, {"CRED349", 8}, {"CRED350", 8}, 
    {"CRED351", 8}, {"CRED352", 8}, {"CRED353", 8}, {"CRED354", 8}, 
    {"CRED355", 8}, {"CRED356", 8}, {"CRED357", 8}, {"CRED358", 8}, 
    {"CRED359", 8}, {"CRED360", 8}, {"CRED361", 8}, {"CRED362", 8}, 
    {"CRED363", 8}, {"CRED364", 8}, {"CRED365", 8}, {"CRED366", 8}, 
    {"CRED367", 8}, {"CRED368", 8}, {"CRED369", 8}, {"CRED370", 8}, 
    {"CRED371", 8}, {"CRED372", 8}, {"CRED373", 8}, {"CRED374", 8}, 
    {"CRED375", 8}, {"CRED376", 8}, {"CRED377", 8}, {"CRED378", 8}, 
    {"CRED379", 8}, {"CRED380", 8}, {"CRED381", 8}, {"CRED382", 8}, 
    {"CRED383", 8}, {"CRED384", 8}, {"CRED385", 8}, {"CRED386", 8}, 
    {"CRED387", 8}, {"CRED388", 8}, {"CRED389", 8}, {"CRED390", 8}, 
    {"CRED391", 8}, {"CRED392", 8}, {"CRED393", 8}, {"CRED394", 8}, 
    {"CRED395", 8}, {"CRED396", 8}, {"CRED397", 8}, {"CRED398", 7}, 
    {"CRED399", 0}, {"CRED400", 7}, {"CRED401", 0}, {"CRED402", 0}, 
    {"CRED403", 7}, {"CRED404", 0}, {"CRED405", 0}, {"CRED406", 0}, 
    {"CRED407", 0}, {"CRED408", 0}, {"CRED409", 0}, {"CRED410", 3}, 
    {"CRED411", 0}, {"CRED412", 0}, {"CRED413", 0}, {"CRED414", 0}, 
    {"CRED415", 0}, {"CRED416", 0}, {"CRED417", 7}, {"CRED418", 8}, 
    {"CRED419", 8}, {"CRED420", 8}, {"CRED421", 8}, {"CRED422", 8}, 
    {"CRED423", 8}, {"CRED424", 8}, {"CRED425", 8}, {"CRED426", 8}, 
    {"CRED427", 8}, {"CRED428", 8}, {"CRED429", 8}, {"CRED430", 8}, 
    {"CRED431", 8}, {"CRED432", 8}, {"CRED433", 8}, {"CRED434", 8}, 
    {"CRED435", 8}, {"CRED436", 8}, {"CRED437", 8}, {"CRED438", 8}, 
    {"CRED439", 8}, {"CRED440", 8}, {"CRED441", 8}, {"CRED442", 8}, 
    {"CRED443", 8}, {"CRED444", 8}, {"CRED445", 8}, {"CRED446", 8}, 
    {"CRED447", 8}, {"CRED448", 8}, {"CRED449", 8}, {"CRED450", 7}, 
    {"CRED451", 0}, {"CRED452", 7}, {"CRED453", 0}, {"CRED454", 7}, 
    {"CRED455", 0}, {"CRD455A", 7}, {"CRD455B", 0}, {"CRD455C", 7}, 
    {"CRD455D", 0}, {"CRED456", 7}, {"CRED457", 8}, {"CRED458", 8}, 
    {"CRED459", 8}, {"CRED460", 8}, {"CRED461", 8}, {"CRED462", 8}, 
    {"CRED463", 8}, {"CRED464", 8}, {"CRED465", 8}, {"CRED466", 8}, 
    {"CRED467", 8}, {"CRED468", 8}, {"CRED469", 8}, {"CRED470", 8}, 
    {"CRED471", 8}, {"CRED472", 8}, {"CRED473", 8}, {"CRED474", 8}, 
    {"CRED475", 8}, {"CRED476", 8}, {"CRED477", 8}, {"CRED478", 8}, 
    {"CRED479", 8}, {"CRED480", 8}, {"CRED481", 8}, {"CRED482", 8}, 
    {"CRED483", 8}, {"CRED484", 8}, {"CRED485", 8}, {"CRED486", 8}, 
    {"CRED487", 8}, {"CRED488", 8}, {"CRED489", 8}, {"CRED490", 8}, 
    {"CRED491", 8}, {"CRED492", 8}, {"CRED493", 8}, {"CRED494", 8}, 
    {"CRED495", 8}, {"CRED496", 8}, {"CRED497", 8}, {"CRED498", 8}, 
    {"CRED499", 7}, {"CRED500", 0}, {"CRED501", 0}, {"CRED502", 7}, 
    {"CRED503", 0}, {"CRED504", 0}, {"CRED505", 7}, {"CRED506", 0}, 
    {"CRED507", 0}, {"CRED508", 0}, {"CRED509", 0}, {"CRED510", 0}, 
    {"CRED511", 0}, {"CRED512", 0}, {"CRED515", 0}, {"CRED516", 0}, 
    {"CRED517", 0}, {"CRED518", 0}, {"CRED519", 0}, {"CRED520", 0}, 
    {"CRED521", 0}, {"CRED522", 0}, {"CRED523", 0}, {"CRED524", 0}, 
    {"CRED525", 0}, {"CRED526", 0}, {"CRED527", 0}, {"CRED529", 0}, 
    {"CRED530", 0}, {"CRED531", 0}, {"CRED532", 0}, {"CRED533", 0}, 
    {"CRED534", 0}, {"CRED535", 0}, {"CRED536", 0}, {"CRED537", 0}, 
    {"CRED538", 0}, {"CRED539", 0}, {"CRED540", 0}, {"CRED541", 0}, 
    {"CRD541A", 0}, {"CRD541B", 0}, {"CRD541C", 0}, {"CRED542", 7}, 
    {"CRED543", 0}, {"CRED544", 0}, {"CRED545", 0}, {"CREWD0", 7}, 
    {"CREWD1", 7}, {"CREWD2", 0}, {"CREWD3", 7}, {"CREWD4", 0}, 
    {"CRED088", 7}, {"CREWD5", 0}, {"CREWD6", 0}, {"CREWD13", 0}, 
    {"CREWD7", 7}, {"CREWD8", 0}, {"CRED088", 7}, {"CREWD9", 0}, 
    {"CRED088", 7}, {"CREWD10", 0}, {"CREWD11", 0}, {"CREWD12", 0}, 
    {"CRED600", 7}, {"CRED601", 7}, {"CRED602", 0}, {"CRED603", 7}, 
    {"CRED604", 0}, {"CRED605", 7}, {"CRED606", 0}, {"CRED607", 0}, 
    {"CRED608", 0}, {"CRED088", 7}, {"CRED610", 0}, {"CRED611", 0}, 
    {"CRED612", 0}, {"CRED613", 0}, {"CRED614", 0}, {"CRED615", 0}, 
    {"CRED616", 0}, {"CRED617", 0}, {"CRED618", 0}, {"CRED619", 0}, 
    {"CRED620", 7}, {"CRED621", 0}, {"CRED622", 0}, {"CRED623", 0}, 
    {"CRED624", 0}, {"CRED625", 0}, {"CRED626", 0}, {"CRED627", 0}, 
    {"CRED628", 0}, {"CRED629", 7}, {"CRED630", 0}, {"CRED700", 7}, 
    {"CRED701", 0}, {"CRED702", 0}, {"CRED703", 0}, {"CRED704", 0}, 
    {"CRED705", 0}, {"CRED706", 0}, {"CRED707", 0}, {"CRED708", 0}, 
    {"CRED709", 0}, {"CRED710", 0}, {"CRED711", 0}, {"CRED712", 0}, 
    {"CRED713", 0}, {"CRED714", 0}, {"CRED715", 0}, {"CRED716", 0}, 
};

} // namespace credits_ext

bool CCredits::bCreditsGoing;
uint32 CCredits::CreditsStartTime;

void CCredits::Start() {
    bCreditsGoing = true;
    CreditsStartTime = CTimer::m_snTimeInMilliseconds;
}

void CCredits::Stop() {
    bCreditsGoing = false;
}

void CCredits::Update() {
    if (bCreditsGoing && credits_ext::MenuClear() &&
        credits_ext::TouchIsReleased(41, nullptr, 2)) {
        bCreditsGoing = false;
    }
}

void CCredits::Render() {
    if (bCreditsGoing && credits_ext::MenuClear()) {
        credits_ext::printingCredits = 1;
        RenderCredits();
        credits_ext::printingCredits = 0;
    }
}

void CCredits::PrintCreditSpace(float scale, uint32& line) {
    line = static_cast<uint32>(static_cast<float>(line) +
                               scale * 25.0f);
}

void CCredits::PrintCreditText(float /*unused*/, float scale,
                               uint16* text, uint32& line,
                               float scroll, bool highlight) {
    const float y = static_cast<float>(credits_ext::RsGlobal.maximumHeight) +
                    static_cast<float>(line) - scroll;
    if (y > -CFont::GetHeight(false) &&
        y < static_cast<float>(credits_ext::RsGlobal.maximumHeight)) {
        CFont::SetScale(scale);
        CFont::SetColor(CRGBA(0, 0, 0, 255));
        CFont::PrintString(
            static_cast<float>(credits_ext::RsGlobal.maximumWidth / 2), y, text);
        const uint8 shade = highlight ? 255 : 210;
        CFont::SetColor(CRGBA(shade, shade, shade, 255));
        CFont::PrintString(
            static_cast<float>(credits_ext::RsGlobal.maximumWidth / 2 - 1),
            y - 1.0f, text);
    }
    line = static_cast<uint32>(static_cast<float>(line) +
                               scale * 20.0f);
}

void CCredits::RenderCredits() {
    credits_ext::DefinedState2d();
    const float scroll =
        static_cast<float>(CTimer::m_snTimeInMilliseconds -
                           CreditsStartTime) /
        23.0f;
    uint32 line = 0;
    CFont::SetBackground(0, 0);
    CFont::SetCentreSize(
        static_cast<float>(credits_ext::RsGlobal.maximumWidth) * 0.92f);
    CFont::SetOrientation(0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(1);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));

    constexpr float kSpaces[] = {0.0f, 12.5f, 25.0f, 37.5f};
    for (const credits_ext::CreditEntry& entry : credits_ext::kEntries) {
        const float space = kSpaces[(entry.flags >> 1) & 3];
        if (space != 0.0f) {
            line = static_cast<uint32>(
                static_cast<float>(line) + space);
        }
        PrintCreditText(0.0f, (entry.flags & 8) ? 0.78f : 1.1f,
                        TheText.Get(entry.key), line, scroll,
                        (entry.flags & 1) != 0);
    }

    CFont::RenderFontBuffer();
    if (credits_ext::TheCamera[0x43] != 0) {
        credits_ext::DrawBordersForWideScreen(credits_ext::TheCamera);
    }
    void* widget = credits_ext::TouchWidgets[41];
    if (widget != nullptr) {
        credits_ext::WidgetButtonDraw(widget);
    }
    if (static_cast<float>(line +
                           static_cast<uint32>(
                               credits_ext::RsGlobal.maximumHeight)) -
            scroll <
        -10.0f) {
        bCreditsGoing = false;
    }
}
