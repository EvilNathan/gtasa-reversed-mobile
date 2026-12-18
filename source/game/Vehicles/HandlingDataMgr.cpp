// cHandlingDataMgr — see HandlingDataMgr.h. Reversed from
// arm64 disassembly + DWARF of the locked target; NOT
// verified on device. Addresses in comments are TERAMATI.
#include "HandlingDataMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Core/FileLoader.h" // CFileLoader::LoadLine
#include "../Core/FileMgr.h"    // CFileMgr::SetDir/OpenFile/CloseFile

// cTransmission ctor (0x6A4BAC) belongs to the cTransmission
// batch; call it with its original mangled name.
void cTransmission_ctor(cTransmission* self)
    asm("_ZN13cTransmissionC1Ev");

// Definisi storage VehicleNames (0x88D090, 210 x char[14]
// .data, symtab asli): sebelumnya hanya extern sehingga
// rev_VehicleNames adapter tidak ada dan GetHandlingId rev
// membaca tabel libGTASA.so asli. Isi awal persis tabel
// .data asli (nama model, nol-pad ke 14 byte), TERAMATI.
extern "C" { char VehicleNames[210][14] = {
    "LANDSTAL", "BRAVURA", "BUFFALO", "LINERUN", "PEREN", "SENTINEL",
    "DUMPER", "FIRETRUK", "TRASH", "STRETCH", "MANANA", "INFERNUS",
    "VOODOO", "PONY", "MULE", "CHEETAH", "AMBULAN", "MOONBEAM",
    "ESPERANT", "TAXI", "WASHING", "BOBCAT", "MRWHOOP", "BFINJECT",
    "PREMIER", "ENFORCER", "SECURICA", "BANSHEE", "BUS", "RHINO",
    "BARRACKS", "HOTKNIFE", "ARTICT1", "PREVION", "COACH", "CABBIE",
    "STALLION", "RUMPO", "RCBANDIT", "ROMERO", "PACKER", "MONSTER",
    "ADMIRAL", "TRAM", "AIRTRAIN", "ARTICT2", "TURISMO", "FLATBED",
    "YANKEE", "GOLFCART", "SOLAIR", "TOPFUN", "GLENDALE", "OCEANIC",
    "PATRIOT", "HERMES", "SABRE", "ZR350", "WALTON", "REGINA",
    "COMET", "BURRITO", "CAMPER", "BAGGAGE", "DOZER", "RANCHER",
    "FBIRANCH", "VIRGO", "GREENWOO", "HOTRING", "SANDKING", "BLISTAC",
    "BOXVILLE", "BENSON", "MESA", "BLOODRA", "BLOODRB", "SUPERGT",
    "ELEGANT", "JOURNEY", "PETROL", "RDTRAIN", "NEBULA", "MAJESTIC",
    "BUCCANEE", "CEMENT", "TOWTRUCK", "FORTUNE", "CADRONA", "FBITRUCK",
    "WILLARD", "FORKLIFT", "TRACTOR", "COMBINE", "FELTZER", "REMINGTN",
    "SLAMVAN", "BLADE", "FREIGHT", "STREAK", "VINCENT", "BULLET",
    "CLOVER", "SADLER", "RANGER", "HUSTLER", "INTRUDER", "PRIMO",
    "TAMPA", "SUNRISE", "MERIT", "UTILITY", "YOSEMITE", "WINDSOR",
    "MTRUCK_A", "MTRUCK_B", "URANUS", "JESTER", "SULTAN", "STRATUM",
    "ELEGY", "RCTIGER", "FLASH", "TAHOMA", "SAVANNA", "BANDITO",
    "FREIFLAT", "CSTREAK", "KART", "MOWER", "DUNE", "SWEEPER",
    "BROADWAY", "TORNADO", "DFT30", "HUNTLEY", "STAFFORD", "NEWSVAN",
    "TUG", "PETROTR", "EMPEROR", "FLOAT", "EUROS", "HOTDOG",
    "CLUB", "ARTICT3", "RCCAM", "POLICE_LA", "POLICE_SF", "POLICE_VG",
    "POLRANGER", "PICADOR", "SWATVAN", "ALPHA", "PHOENIX", "BAGBOXA",
    "BAGBOXB", "STAIRS", "BOXBURG", "FARM_TR1", "UTIL_TR1", "ROLLER",
    "BIKE", "MOPED", "DIRTBIKE", "FCR900", "NRG500", "HPV1000",
    "BF400", "WAYFARER", "QUADBIKE", "BMX", "CHOPPERB", "MTB",
    "FREEWAY", "PREDATOR", "SPEEDER", "REEFER", "RIO", "SQUALO",
    "TROPIC", "COASTGRD", "DINGHY", "MARQUIS", "CUPBOAT", "LAUNCH",
    "SEAPLANE", "VORTEX", "RUSTLER", "BEAGLE", "CROPDUST", "STUNT",
    "SHAMAL", "HYDRA", "NEVADA", "AT400", "ANDROM", "DODO",
    "SPARROW", "SEASPAR", "MAVERICK", "COASTMAV", "POLMAV", "HUNTER",
    "LEVIATHN", "CARGOBOB", "RAINDANC", "RCBARON", "RCGOBLIN", "RCRAIDER",
}; }

// 0x69332C. Quirk TERAMATI: constructs all 210 transmissions
// first, then memsets the whole manager to zero, wiping them
// (the original cTransmission ctor is a bare ret, 4 bytes).
cHandlingDataMgr::cHandlingDataMgr() {
    for (int i = 0; i < 210; i++)
        cTransmission_ctor(&m_aHandlingData[i].Transmission);
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}

// 0x55D3D8.
void cHandlingDataMgr::Initialise() {
    LoadHandlingData();
    m_fCoefficientOfRestitution = 0.1f;
    m_fWheelFriction = 0.9f;
    m_aResistanceTable[0] = 1.0f;
    m_aResistanceTable[1] = 0.8f;
    m_aResistanceTable[2] = 0.98f;
}

// 0x693260. Searches szArray (nMaxCount entries of nWidth
// bytes) for an entry equal to the start of szLine; returns
// its index, or nMaxCount when not found. Quirks TERAMATI:
// do-while (always checks entry 0, even for nMaxCount <= 0),
// comparison length is strlen(entry) so a longer szLine with
// the entry as prefix matches, and the keyword copy goes
// through a char[20] with no bounds check / NUL termination.
int cHandlingDataMgr::FindExactWord(char* szLine, char* szArray,
                                    int nWidth, int nMaxCount) {
    bool bfound = false;
    int index = 0;
    char* ptrArray = szArray;
    do {
        char szKeyword[20];
        int len = static_cast<int>(std::strlen(ptrArray));
        std::strncpy(szKeyword, ptrArray, len);
        if (std::strncmp(szLine, szKeyword, len) == 0)
            bfound = true;
        else
            index++;
        if (!bfound)
            ptrArray += nWidth;
    } while (index < nMaxCount && !bfound);
    return bfound ? index : nMaxCount;
}

// 0x693378. Returns the VehicleNames index of name, or 210
// when not found (loop bound 0xD1 with pre-increment quirk:
// all 210 entries are checked). strncmp over the full
// 14-byte zero-padded entry.
int32 cHandlingDataMgr::GetHandlingId(const char* name) {
    int32 index = -1;
    const char* ptr = &VehicleNames[0][0];
    do {
        if (std::strncmp(name, ptr, 14) == 0)
            break;
        index++;
        ptr += 14;
    } while (index < 0xD1);
    return index + 1;
}

// 0x6933D0.
void cHandlingDataMgr::ConvertDataToWorldUnits(tHandlingData* pHand) {
    pHand->fCollisionDamageMultiplier =
        pHand->fCollisionDamageMultiplier * pHand->fMass / 2000.0f;
    pHand->Transmission.m_fMaxVelocity /= 0.00555556f;
    pHand->fBrakeDeceleration /= 0.0004f;
    // Inverse of the game-units factor below.
    float factor =
        pHand->Transmission.m_nDriveType == '4' ? 0.25f : 0.5f;
    pHand->Transmission.m_fEngineAcceleration =
        pHand->Transmission.m_fEngineAcceleration / 0.0004f / factor;
}

// 0x69343C.
void cHandlingDataMgr::ConvertDataToGameUnits(tHandlingData* pHand) {
    cTransmission& trans = pHand->Transmission;
    float maxVel = trans.m_fMaxVelocity * 0.00555556f;
    float engineAccel = trans.m_fEngineAcceleration * 0.0004f;
    float brake = pHand->fBrakeDeceleration * 0.0004f;
    pHand->fOneOverMass = 1.0f / pHand->fMass;
    // nPercentSubmerged == 0 gives +inf here (quirk kept).
    pHand->fBuoyancyConstant =
        pHand->fMass * 0.008f * 100.0f / pHand->nPercentSubmerged;
    pHand->fCollisionDamageMultiplier =
        pHand->fCollisionDamageMultiplier * 2000.0f / pHand->fMass;
    pHand->fBrakeDeceleration = brake;
    trans.m_fEngineAcceleration = engineAccel;
    trans.m_fMaxVelocity = maxVel;

    float flatVel = maxVel;
    if (maxVel > 0.0f) {
        float accelDiv6 = static_cast<float>(
            static_cast<double>(engineAccel) * (1.0 / 6.0));
        float dragHalfMilli = pHand->fDragCoeff * 0.5f / 1000.0f;
        for (;;) {
            flatVel = static_cast<float>(
                static_cast<double>(flatVel) - 0.01);
            if (pHand->fDragCoeff < 0.01f) {
                // fnmadd t, flatVel, -flatVel = flatVel - t*flatVel
                // (TERAMATI @0x693534; sign was flipped here).
                float t = 1.0f / (pHand->fDragCoeff * flatVel *
                                      flatVel +
                                  1.0f);
                t = flatVel - t * flatVel;
                if (t <= accelDiv6)
                    break;
            } else if (flatVel * flatVel * dragHalfMilli <=
                       accelDiv6) {
                break;
            }
            if (flatVel <= 0.0f)
                break;
        }
    }

    if (pHand->nVehicleID == 0x26) {
        trans.m_fMaxFlatVelocity = maxVel;
        trans.m_fMaxReverseVelocity = -maxVel;
    } else if (pHand->hFlags & 0x01000000) {
        trans.m_fMaxFlatVelocity = maxVel / 1.2f;
        trans.m_fMaxReverseVelocity =
            std::fmin(trans.m_fMaxFlatVelocity * -0.25f, -0.2f);
    } else {
        trans.m_fMaxVelocity = flatVel * 1.2f;
        trans.m_fMaxFlatVelocity = flatVel;
        // cmp #0xd, b.hs in original: 0xA2..0xAE only (0xAF excluded).
        if (static_cast<uint32>(pHand->nVehicleID - 0xA2) < 0xD)
            trans.m_fMaxReverseVelocity = -0.05f;
        else
            trans.m_fMaxReverseVelocity =
                std::fmin(flatVel * -0.3f, -0.2f);
    }

    float factor = trans.m_nDriveType == '4' ? 0.25f : 0.5f;
    trans.m_fEngineAcceleration = engineAccel * factor;
    trans.InitGearRatios();
}

// 0x693608. Angles to degrees; bank/wheelie/stoppie go
// through asinf first, full-anim does not (TERAMATI).
void cHandlingDataMgr::ConvertBikeDataToWorldUnits(
    tBikeHandlingData* pHand) {
    pHand->fMaxBankAngle =
        std::asin(pHand->fMaxBankAngle) * 180.0f / 3.1415927f;
    pHand->fFullAnimAngle =
        pHand->fFullAnimAngle * 180.0f / 3.1415927f;
    pHand->fWheelieBalancePoint =
        std::asin(pHand->fWheelieBalancePoint) * 180.0f / 3.1415927f;
    pHand->fStoppieBalancePoint =
        std::asin(pHand->fStoppieBalancePoint) * 180.0f / 3.1415927f;
}

// 0x69368C. Inverse of the above (sinf, full-anim plain).
void cHandlingDataMgr::ConvertBikeDataToGameUnits(
    tBikeHandlingData* pHand) {
    pHand->fMaxBankAngle =
        std::sin(pHand->fMaxBankAngle * 3.1415927f / 180.0f);
    pHand->fFullAnimAngle =
        pHand->fFullAnimAngle * 3.1415927f / 180.0f;
    pHand->fWheelieBalancePoint = std::sin(
        pHand->fWheelieBalancePoint * 3.1415927f / 180.0f);
    pHand->fStoppieBalancePoint = std::sin(
        pHand->fStoppieBalancePoint * 3.1415927f / 180.0f);
}

// 0x69370C. Valid ids 186..209; anything else returns
// element 0 (quirk TERAMATI, no clamp to the last entry).
tFlyingHandlingData* cHandlingDataMgr::GetFlyingPointer(uint8 id) {
    int index = id - 186;
    if (static_cast<uint8>(id + 0x46) >= 24)
        index = 0;
    return &m_aFlyingHandlingData[index];
}

// 0x693738. Valid ids 175..186; anything else element 0.
tBoatHandlingData* cHandlingDataMgr::GetBoatPointer(uint8 id) {
    int index = id - 175;
    if (static_cast<uint8>(id + 0x51) >= 12)
        index = 0;
    return &m_aBoatHandlingData[index];
}

// 0x55F898. Parses DATA/HANDLING.CFG line by line:
//   ';' comment (';the end' stops), '!' bike, '$' flying,
//   '%' boat, '^' vehicle anim group, anything else a
//   normal handling line. Token 0 is the prefix/name; the
//   per-section switches below are the disassembly jump
//   tables (TERAMATI). count is uint8 in the original, so
//   it wraps after 255 tokens. Pointers persist across
//   lines: a bare '!' line reconverts the previous (or
//   null) bike entry, and a normal line always converts
//   pHand after its tokens (quirks kept).
//
// The '^' locals are zero-initialised here; in the original
// they are stored from an uninitialised register before the
// loop (TERAMATI), which only matters for incomplete '^'
// lines — the value is BELUM TERBUKTI.
void cHandlingDataMgr::LoadHandlingData() {
    CFileMgr::SetDir("DATA");
    unsigned long long fid =
        CFileMgr::OpenFile("HANDLING.CFG", "rb");
    CFileMgr::SetDir("");

    tHandlingData* pHand = nullptr;
    tBikeHandlingData* pBikeHand = nullptr;
    tFlyingHandlingData* pFlyingHand = nullptr;
    tBoatHandlingData* pBoatHand = nullptr;
    int veh = 0;
    int index = 0;
    int firstGroup = 0;
    int secondGroup = 0;
    int flags = 0;
    int specialFlags = 0;
    float criticalAnimTimes[5] = {};
    float processDoorStartTimes[4] = {};
    float processDoorStopTimes[4] = {};

    char* pLine;
    while ((pLine = CFileLoader::LoadLine(fid)) != nullptr) {
        if (std::strcmp(pLine, ";the end") == 0)
            break;
        char seps[3] = {' ', '\t', '\0'};
        char* token = std::strtok(pLine, seps);
        uint8 count = 0;
        switch (pLine[0]) {
        case ';':
            break;
        case '!': // bike
            do {
                switch (count) {
                case 1:
                    veh = FindExactWord(token, &VehicleNames[0][0],
                                        14, 210);
                    pBikeHand = m_aBikeHandlingData + (veh - 162);
                    pBikeHand->nVehicleID = veh;
                    break;
                case 2: pBikeHand->fLeanFwdCOMMult = (float)std::atof(token); break;
                case 3: pBikeHand->fLeanFwdForceMult = (float)std::atof(token); break;
                case 4: pBikeHand->fLeanBakCOMMult = (float)std::atof(token); break;
                case 5: pBikeHand->fLeanBakForceMult = (float)std::atof(token); break;
                case 6: pBikeHand->fMaxBankAngle = (float)std::atof(token); break;
                case 7: pBikeHand->fFullAnimAngle = (float)std::atof(token); break;
                case 8: pBikeHand->fDesLeanReturnFrac = (float)std::atof(token); break;
                case 9: pBikeHand->fSpeedSteerFrac = (float)std::atof(token); break;
                case 10: pBikeHand->fSlippySpeedSteerMult = (float)std::atof(token); break;
                case 11: pBikeHand->fNoRiderCOMz = (float)std::atof(token); break;
                case 12: pBikeHand->fWheelieBalancePoint = (float)std::atof(token); break;
                case 13: pBikeHand->fStoppieBalancePoint = (float)std::atof(token); break;
                case 14: pBikeHand->fWheelieSteerMult = (float)std::atof(token); break;
                case 15: pBikeHand->fRearBalanceMult = (float)std::atof(token); break;
                case 16: pBikeHand->fFrontBalanceMult = (float)std::atof(token); break;
                default: break;
                }
                token = std::strtok(nullptr, seps);
                count++;
            } while (token != nullptr);
            ConvertBikeDataToGameUnits(pBikeHand);
            break;
        case '$': // flying
            do {
                switch (count) {
                case 1:
                    veh = FindExactWord(token, &VehicleNames[0][0],
                                        14, 210);
                    pFlyingHand =
                        m_aFlyingHandlingData + (veh - 186);
                    pFlyingHand->nVehicleID = veh;
                    break;
                case 2: pFlyingHand->fThrust = (float)std::atof(token); break;
                case 3: pFlyingHand->fThrustFallOff = (float)std::atof(token); break;
                case 4: pFlyingHand->fYawMult = (float)std::atof(token); break;
                case 5: pFlyingHand->fYawStabilise = (float)std::atof(token); break;
                case 6: pFlyingHand->fSideSlipMult = (float)std::atof(token); break;
                case 7: pFlyingHand->fRollMult = (float)std::atof(token); break;
                case 8: pFlyingHand->fRollStabilise = (float)std::atof(token); break;
                case 9: pFlyingHand->fPitchMult = (float)std::atof(token); break;
                case 10: pFlyingHand->fPitchStabilise = (float)std::atof(token); break;
                case 11: pFlyingHand->fFormLiftMult = (float)std::atof(token); break;
                case 12: pFlyingHand->fAttackLiftMult = (float)std::atof(token); break;
                case 13: pFlyingHand->fGearUpResMult = (float)std::atof(token); break;
                case 14: pFlyingHand->fGearDownLiftMult = (float)std::atof(token); break;
                case 15: pFlyingHand->fWindMult = (float)std::atof(token); break;
                case 16: pFlyingHand->fMoveRes = (float)std::atof(token); break;
                case 17: pFlyingHand->vecTurnRes.x = (float)std::atof(token); break;
                case 18: pFlyingHand->vecTurnRes.y = (float)std::atof(token); break;
                case 19: pFlyingHand->vecTurnRes.z = (float)std::atof(token); break;
                case 20: pFlyingHand->vecSpeedRes.x = (float)std::atof(token); break;
                case 21: pFlyingHand->vecSpeedRes.y = (float)std::atof(token); break;
                case 22: pFlyingHand->vecSpeedRes.z = (float)std::atof(token); break;
                default: break;
                }
                token = std::strtok(nullptr, seps);
                count++;
            } while (token != nullptr);
            break;
        case '%': // boat
            do {
                switch (count) {
                case 1:
                    veh = FindExactWord(token, &VehicleNames[0][0],
                                        14, 210);
                    pBoatHand =
                        GetBoatPointer(static_cast<uint8>(veh));
                    pBoatHand->nVehicleID = veh;
                    break;
                case 2: pBoatHand->fThrustOffsetY = (float)std::atof(token); break;
                case 3: pBoatHand->fThrustOffsetZ = (float)std::atof(token); break;
                case 4: pBoatHand->fThrustAppOffsetZ = (float)std::atof(token); break;
                case 5: pBoatHand->fAquaplaneForce = (float)std::atof(token); break;
                case 6: pBoatHand->fAquaplaneLimit = (float)std::atof(token); break;
                case 7: pBoatHand->fAquaplaneOffsetY = (float)std::atof(token); break;
                case 8: pBoatHand->fWaveAudioMult = (float)std::atof(token); break;
                case 9: pBoatHand->vecMoveResistance.x = (float)std::atof(token); break;
                case 10: pBoatHand->vecMoveResistance.y = (float)std::atof(token); break;
                case 11: pBoatHand->vecMoveResistance.z = (float)std::atof(token); break;
                case 12: pBoatHand->vecTurnResistance.x = (float)std::atof(token); break;
                case 13: pBoatHand->vecTurnResistance.y = (float)std::atof(token); break;
                case 14: pBoatHand->vecTurnResistance.z = (float)std::atof(token); break;
                case 15: pBoatHand->Look_L_R_CamHeight = (float)std::atof(token); break;
                default: break;
                }
                token = std::strtok(nullptr, seps);
                count++;
            } while (token != nullptr);
            break;
        case '^': // vehicle anim group
            flags = 0;
            specialFlags = 0;
            do {
                switch (count) {
                case 1: index = std::atoi(token); break;
                case 2: firstGroup = std::atoi(token); break;
                case 3: secondGroup = std::atoi(token); break;
                case 4:
                    if (std::atoi(token) != 0)
                        flags |= 1;
                    break;
                case 5: case 6: case 7: case 8: case 9:
                case 10: case 11: case 12: case 13: case 14:
                case 15: case 16: case 17: case 18: case 19:
                case 20: case 21:
                    // Inverted vs case 4 (quirk TERAMATI):
                    // bit set when the token is zero.
                    if (std::atoi(token) == 0)
                        flags |= 1 << (count - 4);
                    break;
                case 22: criticalAnimTimes[0] = (float)std::atof(token); break;
                case 23: criticalAnimTimes[1] = (float)std::atof(token); break;
                case 24: criticalAnimTimes[2] = (float)std::atof(token); break;
                case 25: criticalAnimTimes[3] = (float)std::atof(token); break;
                case 26: criticalAnimTimes[4] = (float)std::atof(token); break;
                case 27: processDoorStartTimes[0] = (float)std::atof(token); break;
                case 28: processDoorStopTimes[0] = (float)std::atof(token); break;
                case 29: processDoorStartTimes[1] = (float)std::atof(token); break;
                case 30: processDoorStopTimes[1] = (float)std::atof(token); break;
                case 31: processDoorStartTimes[2] = (float)std::atof(token); break;
                case 32: processDoorStopTimes[2] = (float)std::atof(token); break;
                case 33: processDoorStartTimes[3] = (float)std::atof(token); break;
                case 34: processDoorStopTimes[3] = (float)std::atof(token); break;
                case 35: specialFlags = std::atoi(token); break;
                default: break;
                }
                token = std::strtok(nullptr, seps);
                count++;
            } while (token != nullptr);
            {
                CVehicleAnimGroup& group =
                    CVehicleAnimGroupData::m_vehicleAnimGroups[index];
                group.m_firstGroup =
                    static_cast<int8>(firstGroup + 0x58);
                group.m_secondGroup =
                    static_cast<int8>(secondGroup + 0x58);
                group.m_flags = flags;
                group.m_specialFlags = specialFlags;
                for (int i = 0; i < 5; i++)
                    group.m_criticalBlendTimes[i] =
                        criticalAnimTimes[i];
                for (int i = 0; i < 4; i++) {
                    group.m_processDoorStartTimes[i] =
                        processDoorStartTimes[i];
                    group.m_processDoorStopTimes[i] =
                        processDoorStopTimes[i];
                }
            }
            break;
        default: // normal handling line
            do {
                switch (count) {
                case 0:
                    veh = FindExactWord(token, &VehicleNames[0][0],
                                        14, 210);
                    pHand = &m_aHandlingData[veh];
                    pHand->nVehicleID = veh;
                    break;
                case 1: pHand->fMass = (float)std::atof(token); break;
                case 2: pHand->fTurnMass = (float)std::atof(token); break;
                case 3: pHand->fDragCoeff = (float)std::atof(token); break;
                case 4: pHand->CentreOfMass.x = (float)std::atof(token); break;
                case 5: pHand->CentreOfMass.y = (float)std::atof(token); break;
                case 6: pHand->CentreOfMass.z = (float)std::atof(token); break;
                case 7: pHand->nPercentSubmerged = (uint8)std::atoi(token); break;
                case 8: pHand->fTractionMultiplier = (float)std::atof(token); break;
                case 9: pHand->fTractionLoss = (float)std::atof(token); break;
                case 10: pHand->fTractionBias = (float)std::atof(token); break;
                case 11: pHand->Transmission.m_nNumberOfGears = (uint8)std::atoi(token); break;
                case 12: pHand->Transmission.m_fMaxVelocity = (float)std::atof(token); break;
                case 13:
                    pHand->Transmission.m_fEngineAcceleration =
                        (float)(std::atof(token) * 0.4);
                    break;
                case 14: pHand->Transmission.m_fEngineInertia = (float)std::atof(token); break;
                case 15: pHand->Transmission.m_nDriveType = token[0]; break;
                case 16: pHand->Transmission.m_nEngineType = token[0]; break;
                case 17: pHand->fBrakeDeceleration = (float)std::atof(token); break;
                case 18: pHand->fBrakeBias = (float)std::atof(token); break;
                case 19: pHand->bABS = std::atoi(token) != 0; break;
                case 20: pHand->fSteeringLock = (float)std::atof(token); break;
                case 21: pHand->fSuspensionForce = (float)std::atof(token); break;
                case 22: pHand->fSuspensionDamping = (float)std::atof(token); break;
                case 23: pHand->fSuspensionHighSpdComDamp = (float)std::atof(token); break;
                case 24: pHand->fSuspensionUpperLimit = (float)std::atof(token); break;
                case 25: pHand->fSuspensionLowerLimit = (float)std::atof(token); break;
                case 26: pHand->fSuspensionBias = (float)std::atof(token); break;
                case 27: pHand->fSuspensionAntiDive = (float)std::atof(token); break;
                case 28: pHand->fSeatOffsetDist = (float)std::atof(token); break;
                case 29: pHand->fCollisionDamageMultiplier = (float)std::atof(token); break;
                case 30: pHand->nMonetaryValue = (uint32)std::atoi(token); break;
                case 31: std::sscanf(token, "%x", &pHand->mFlags); break;
                case 32:
                    std::sscanf(token, "%x", &pHand->hFlags);
                    pHand->Transmission.m_nFlags = pHand->hFlags;
                    break;
                case 33: pHand->HeadLightType = (uint8)std::atoi(token); break;
                case 34: pHand->RearLightType = (uint8)std::atoi(token); break;
                case 35: pHand->AnimGroup = (uint8)std::atoi(token); break;
                default: break;
                }
                token = std::strtok(nullptr, seps);
                count++;
            } while (token != nullptr);
            ConvertDataToGameUnits(pHand);
            break;
        }
    }
    CFileMgr::CloseFile(fid);
}
