# Device A/B results — 2026-12-17 (SM-A5560, Android 15)

Standalone test APK (`com.evilnathan.gtasareversed.test`), original
`libGTASA.so` sha256 `ab39a4ce…073355` vs reversed code (`rev_` prefixed),
fork-per-case isolation, edge + random inputs, float tolerance rel 2e-5
(original uses approximate math; near-miss checks recorded separately).

## Wave 2 (verified harness, 2026-12-17 evening)

| Metric | Wave 1 | Wave 2 |
|---|---:|---:|
| Cases | 99 | 153 |
| Pass / fail / crash / timeout | 41 / 45 / 11 / 2 | **95 / 39 / 19 / 0** |
| Checks | 757,040 | 1,139,549 |
| Failed checks | 39,179 | 14,483 |
| Functions A/B-verified | 238 (1.30%) | **1,179 / 18,265 (6.45%)** |
| Structural both-sides symbols | 17,357 | 17,357 / 18,265 |

Wave 2 = triage of all wave-1 failures (10 parallel workers) + new
adapters for Tasks (697 symbols), Events (861), Models/SaveLoad/Camera/
MobileUI/Entity (362), HUD/FX/Weapons/Ped (211). Most wave-1 failures
were real reversed bugs found by A/B and fixed from disassembly:
sign transcriptions (CMatrix/CQuaternion/RtQuat stdkey Hamilton,
FxInfoColour/Force time-mode, Sprite2d vertex order), ARM `fcmp` NaN
semantics (audio/clock/timer/FxSphere/FxInterp/PedIK/BoneNode),
collision dataA/dataB clearing + principal-axis triangle tests +
ClosestSquaredDistance parameter order, mpg123 dct64 + utf16 quirk,
bs2b cross-feed channels, TheScripts table quirks, LoadLine comma
handling, WeaponInfo fire-type, CanPhysicalBeDamaged unsigned gate.
Adapter bugs fixed too (RwEngine not opened, stack RwMatrix destroy,
zlib loop, out-of-domain inputs, gear-count corruption, script label
buffer overflow). Host build repaired (INT123_pnts definition,
CRGBA inline ctor/dtor vs test stubs, stale sign expectations).

Remaining wave-2 failures are the next triage queue: Events adapters
mostly crash (10/12 cases — isolation assumptions wrong somewhere),
Models/Camera/Entity new adapters crash/fail, FxInterp/FxInfo residual,
quaternion Get-euler/aliasing, collision residuals, clock snapshot
exactness, radar/messages/clothes/group new-adapter failures.
Evidence levels unchanged: A/B direct pass = `verified`; everything
else stays `reversed` with the reason recorded here per wave.
