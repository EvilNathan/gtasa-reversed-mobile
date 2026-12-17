# Device A/B results — 2026-12-17 (SM-A5560, Android 15)

Standalone test APK (`com.evilnathan.gtasareversed.test`), original
`libGTASA.so` sha256 `ab39a4ce…073355` vs reversed code (`rev_` prefixed),
fork-per-case isolation, edge + random inputs, float tolerance rel 2e-5
(original uses approximate math; 22,594 near-miss checks recorded).

| Metric | Value |
|---|---:|
| Cases | 99 (98 differential + 1 structural) |
| Pass / fail / crash / timeout | 41 / 45 / 11 / 2 |
| Checks | 757,040 |
| Failed checks | 39,179 |
| Functions A/B-verified | **238 / 18,265 (1.30%)** |
| Structural both-sides symbols | 17,357 / 18,265 |

Evidence levels: A/B direct pass = `verified` in the ledger (238).
Everything else stays `reversed`: 277 functions in failing cases,
83 in crash/timeout cases, the rest structural-only or untested
(needs game/render/audio state not reproducible in isolation —
Tasks, Events, Models, SaveLoad, Entity/Physics, Camera, Mobile UI
have no A/B coverage yet).

Notable findings (TERAMATI on device):
- Sign transcription bugs in reversed maths, fixed and re-tested:
  `CMatrix::SetRotate` xx, `RotateX/Y/Z`, `CQuaternion::Multiply`
  (overall sign), `CQuaternion::Set` euler x. Earlier host tests had
  encoded the wrong signs as "quirks".
- Duplicate symbol definitions across reversed chunks
  (`--allow-multiple-definition` needed to link everything at once)
  and 27 versioned `@` symbols in NoSourceFree that break linking.
- 324 referenced globals are not exported by the original; the test
  build stubs them zeroed, so state-dependent paths can false-fail.
- Original hangs on some inputs (LimitRadianAngle inf, FindExactWord
  maxCount<=0, CalculateGear NaN/inf) — excluded from adapters.
- Remaining failures are mostly genuine behavioural deviations
  (collision Process* points, FxInterp/FxInfo, bs2b, IMA encode,
  quaternion slerp/euler, matrix euler/combine) or uninitialised
  global state in the test process — not yet triaged per function.
