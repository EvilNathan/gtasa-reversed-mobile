#pragma once

#include "Automobile.h" // CAutomobile, CVehicle, CColModel, CWorld,
                        // CModelInfo, CTimer, CMatrix, ...

// CTrailer — original in Vehicles/Trailer.cpp (DWARF decl
// Trailer.h:16, size 0xC38, base CAutomobile). All 17 ledger
// CTrailer rows (15 unique addresses; C1/C2 ctor and D1/D2 dtor
// share bodies) are reimplemented in Trailer.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was logic/
// name reference only. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI in Trailer.cpp.
//
// Vtable _ZTV8CTrailer @ 0x83CDF8, address point +0x10. Virtual
// overrides (slots TERAMATI from DWARF vtable_elem_location):
// dtor 0, ProcessControl 11, PreRender 18,
// ProcessEntityCollision 23 (protected in DWARF),
// SetupSuspensionLines 49, GetTowHitchPos 60, GetTowBarPos 61,
// SetTowLink 62, BreakTowLink 63, ProcessAI 67,
// ResetSuspension 68, ProcessSuspension 71. No new virtuals.
// NoSupportRequired is declared in DWARF (Trailer.h:51) but has
// NO symbol in the locked build; declared only, never defined
// (same pattern as CBoat::NextHandlingField). Its inlined body
// is the m_fSupportExtension == -1000.0f sentinel test repeated
// at every use site (INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h is included for CAutomobile/CVehicle and its
//   stand-ins (see its header note).
// - CVehicleRecording in Automobile.h has no
//   IsPlaybackGoingOnForCar, CPhysical (Vehicle.h stand-in) has
//   no AddToMovingList/RemoveFromMovingList, and the audio
//   entity member type is opaque; Trailer.cpp reaches those
//   through asm-labelled free functions with the original
//   mangled names instead of second definitions.

// Tow-link tuning globals (.data init values TERAMATI from the
// locked build; owning TU BELUM TERBUKTI, declared extern like
// CBoat's wake globals in Boat.h).
extern float TRAILER_TOWED_MINRATIO;       // 0x88DC6C, .data 0.9
extern float RELINK_TRAILER_DIFF_LIMIT_XY; // 0x88DC70, .data 0.48
extern float RELINK_TRAILER_DIFF_LIMIT_Z;  // 0x88DC74, .data 1.0

class CTrailer : public CAutomobile {
public:
    CColPoint m_aSupportColPoints[2]; // 0xBC8
    float m_aSupportRatios[2];        // 0xC20
    float m_fSupportStartZ;           // 0xC28
    float m_fSupportExtension;        // 0xC2C
    float m_fSupportMinRatio;         // 0xC30
    // 0xC34..0xC37 tail padding

    static float m_fTrailerSuspensionForce; // 0x88DC64, .data 1.5
    static float m_fTrailerDampingForce;    // 0x88DC68, .data 0.1

    CTrailer(int32 modelIndex, uint8 createdBy); // C1/C2 0x69E6A4
    static void* operator new(std::size_t, void* ptr) {
        return ptr;
    }
    ~CTrailer() override; // D1/D2 0x69E728, D0 0x69E72C

    // Virtual overrides (slots in the header note).
    void SetupSuspensionLines() override;  // 0x69E750
    void ProcessControl() override;        // 0x69EB18
    bool ProcessAI(uint32& extraHandlingFlags) override; // 0x69EC18
    void ProcessSuspension() override;     // 0x69EEC0
    void PreRender() override;             // 0x69F350
    void ResetSuspension() override;       // 0x69F51C
    bool GetTowHitchPos(CVector& pos, bool checkModel,
                        CVehicle* vehicle) override; // 0x69F56C
    bool GetTowBarPos(CVector& pos, bool checkModel,
                      CVehicle* vehicle) override;   // 0x69F630
    bool SetTowLink(CVehicle* vehicle, bool a) override; // 0x69F6BC
    bool BreakTowLink() override;          // 0x69F8C4

    // Non-virtual (ledger address).
    void ScanForTowLink();                 // 0x69ED3C

    // Declared in DWARF, no symbol in the locked build.
    bool NoSupportRequired();

protected:
    int32 ProcessEntityCollision(CEntity* entity,
                                 CColPoint* colPoints) override; // 0x69F958
};

VALIDATE_SIZE(CTrailer, 0xC38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTrailer, m_aSupportColPoints, 0xBC8);
VALIDATE_OFFSET(CTrailer, m_aSupportRatios, 0xC20);
VALIDATE_OFFSET(CTrailer, m_fSupportStartZ, 0xC28);
VALIDATE_OFFSET(CTrailer, m_fSupportExtension, 0xC2C);
VALIDATE_OFFSET(CTrailer, m_fSupportMinRatio, 0xC30);
#pragma GCC diagnostic pop
