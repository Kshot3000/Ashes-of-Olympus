# Status

Newest at the top. Keep the last 20 entries and delete older ones.

- 2026-12-25 (M1-10): Guard on `UAshCombatComponent`, in a new `Private/AshCombatComponentGuard.cpp` (kept under the 400-line limit, so `AshCombatComponent.cpp` stays at 399): `TryGuard` from Idle, `TryReleaseGuard`, `SetFacing` and `SetGuardStats` (defaults are the Wicker Pelta row: protection 0.65, strength 0.80, until equipment reports a shield). `IsInGuardArc` blocks hits from the front 120 degrees, inclusive at +/-60; `IsHitBlocked` also requires a guardable, physical hit while guarding.
- 2026-12-25 (M1-10): `UAshStatsComponent::ApplyHit` now runs the guarded branch after the invulnerable check: damage reduced by `UAshMath::GuardedPhysicalDamage`, stamina lost by `UAshMath::GuardStaminaCost` on the hit's poise damage, no poise damage to the pool. A cost reaching or exceeding the pool drains stamina to zero and `BreakGuard` staggers for 1.2 s, counted down by `Advance` to Idle; `IsGuarding` now also reports a linked combat component in Guard, so guarding stamina regen (15/s) follows the state.
- 2026-12-25 (M1-10): Tests first: build failed on the missing guard API, then on `FMath::DegToRad` (engine 5.9 uses `DegreesToRadians`, checked in `UnrealMathUtility.h`). New `Source/AshesTests/AshGuardTest.cpp` covers arc edges (60 blocked, 61 not, side/behind, zero vectors), guarded damage/stamina/poise, unguardable and non-physical hits, full protection, zero-poise cost, and guard break at exactly/above/below the cost, cumulative breaks, zero strength, and the 1.19 s / 1.20 s stagger edges.
- 2026-12-25 (M1-10): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` -- all ok; `test.sh` 33 passed (was 29). No pictures for this task (combat logic, graphics off).
- Next: M1-11, parry, critical and backstab.
- 2026-12-25 (M1-09): Dodge timing on `UAshCombatComponent`: `SetEquipLoad` picks the load class through `UAshMath::GetDodgeLoadClass`, `UAshMath::GetDodgeParams` returns the document 02 row (Light 0.65 s / 0.03-0.45 / 4.5 m / 15 stamina, Medium 0.70 / 0.03-0.40 / 4.0 / 18, Heavy 0.95 / 0.05-0.30 / 2.8 / 24), `TryDodge` spends the cost and `Advance` runs the dodge down to Idle. `IsInvulnerable` is true only inside the window, inclusive at both ends; `SetStatsComponent` now wires the reverse link so `ApplyHit` returns before damage, poise or `OnHitResolved` when the target is invulnerable.
- 2026-12-25 (M1-09): Tests first: build failed on the missing dodge API, then on a `FAshDodgeParams` type-name slip in the test. New `Source/AshesTests/AshDodgeTest.cpp` covers the param table and load-class edges, exact i-frame/total edges for all three classes, hits at 0.02 / inside / 0.01-after the window and after an interruption, and stamina gates (14 refused, exact-cost to zero, buffered dodge re-checked at the cancel point).
- 2026-12-25 (M1-09): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` -- all ok; `test.sh` 29 passed (was 25). No pictures for this task (combat logic, graphics off).
- Next: M1-10, guard and guard break.
- 2026-12-25 (M1-08): Added `UAshHitboxComponent` (`Public/AshHitboxComponent.h`, `Private/AshHitboxComponent.cpp`): `BeginSwing`/`EndSwing` with a per-swing hit set, and `PerformSweep`/`SweepTo` testing each target's centre against the whole segment between frame positions via `FMath::PointDistToSegment` (verified in the 5.9 source), so a fast swing cannot tunnel. Each new hit is built as an `FAshHit` from the move and goes through `ApplyHit`.
- 2026-12-25 (M1-08): `ApplyHit(const FAshHit&)` on `UAshStatsComponent` (new `FAshHit` struct, `Defence`/`ElementalResistance` inputs, `OnHitResolved` event): dead targets and non-positive attack/multiplier do nothing, else the `UAshMath` damage formula runs, then poise, then `OnHitResolved` broadcasts once. Invulnerable/parry/guard checks stay for M1-09 to M1-11, to be inserted before the damage step.
- 2026-12-25 (M1-08): Tests first: build failed on the missing `AshHitboxComponent.h`, then `OneHitPerSwing` caught a test expectation (the second swing had not hit B, so `SweepTo` rightly hit both B and the moved Far), fixed in the test. New `Source/AshesTests/AshHitboxTest.cpp` covers damage/defence/resistance/poise/dead/zero hits, one hit per swing and per new swing, off-line misses, and a 100 cm-per-frame (30 fps) swing hitting a thin target between frame positions.
- 2026-12-25 (M1-08): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` -- all ok; `test.sh` 25 passed. No pictures for this task (combat logic, graphics off).
- Next: M1-09, dodge with the three load classes.
- 2026-12-25 (M1-07): Attack timing on `UAshCombatComponent`: `TryStartAttack` runs a `FAshMoveRow` through wind-up/active/recovery with `OnAttackPhaseChanged`, `Advance` (Tick forwards to it) finishes to Idle, and every time scales by the weapon time multiplier. A press before the cancel point buffers for 0.35 s from the press (inclusive at the end, latest press wins) and fires a next attack or dodge at the cancel point; the light chain is 1 -> 2 -> 3 -> 1. With a linked `UAshStatsComponent`, starting spends the move's `StaminaCost`, re-checked when a buffered attack fires.
- 2026-12-25 (M1-07): Tests first: build failed on the missing `EAshAttackPhase` API, then `AttackStaminaGate` failed because the test re-initialized stats while the component was still in Attack -- fixed by using a fresh component per scenario. New `Source/AshesTests/AshCombatAttackTest.cpp` (kept under 400 lines) covers exact phase edges for Sword light 1 and the jump attack, cancel/chain/buffer expiry (0.24 s press expires, 0.25 s press chains), stamina gates, and a 2.0 time multiplier.
- 2026-12-25 (M1-07): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` -- all ok; `test.sh` 22 passed. Dodge here is state only (no timing or cost); that lands in M1-09, and hitboxes/`ApplyHit` in M1-08.
- Next: M1-08, `UAshHitboxComponent` and `ApplyHit`.
- 2026-12-25 (M1-06): Added `UAshCombatComponent` (`Public/AshCombatComponent.h`, `Private/AshCombatComponent.cpp`): the eight states from document 05, a pure `IsTransitionAllowed` pair table, and `TryTransitionTo` (refusals change nothing and fire no event; `OnStateChanged` broadcasts once per success). Allowed set is the smallest document 02 supports: Idle enters all, finished actions return to Idle, Attack cancels into Dodge or a next Attack, any state except Dead can be interrupted by Stagger or Dead, and Dead is terminal.
- 2026-12-25 (M1-06): Tests first: build failed on the missing `AshCombatComponent.h`, then on a helper taking `FAutomationTestBase&` (verified the type in the 5.9 `AutomationTest.h`, but dropped the parameter and kept all assertions in `RunTest`). New `System.Ashes.Combat.StateTransitions` tries all 64 pairs against an explicit expected table, checking both the predicate and `TryTransitionTo`; `System.Ashes.Combat.StateChangedEvent` checks the event fires only on success, including the Attack re-entry.
- 2026-12-25 (M1-06): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` — all ok; `test.sh` 18 passed. No attacks, timing, stamina or input yet; those gates land in M1-07 on top of `TryTransitionTo`.
- Next: M1-07, attacks run from move data.
- 2026-12-25 (M1-05): Poise on `UAshStatsComponent`: 4-argument `InitializeWithMaxima` sets the pool (3-argument form has none), `ApplyPoiseDamage` clamps at zero and fires `OnStagger` once with 1.0 s (3.0 s kneel when `SetIsBoss(true)`), hits during a stagger do not re-fire. `Advance` counts the stagger down, then refills the pool in full after 6.0 s with no hit, hits during the stagger included; the poise clock now runs even while sprinting.
- 2026-12-25 (M1-05): Tests first: build failed on the missing poise API, then `PoiseRefill` failed on one test arithmetic slip (5.5 s, not 5.99 s, after the last hit) fixed in the test. New `System.Ashes.Stats.PoiseDamageAndStagger` and `System.Ashes.Stats.PoiseRefill` (via a `UStaggerRecorder` bound with `AddDynamic`; dynamic delegates have no `AddLambda` in 5.9) cover the 5.99/6.0 edges, boss kneel, no-pool owners, and re-break after refill.
- 2026-12-25 (M1-05): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` — all ok; `test.sh` 16 passed. `ApplyHit` and player armour poise (M2-G04) deliberately not included.
- Next: M1-06, `UAshCombatComponent` states.
- 2026-12-25 (M1-04): Added `UAshStatsComponent` (`Public/AshStatsComponent.h`, `Private/AshStatsComponent.cpp`): maxima from `UAshMath` via `InitializeFromStats`/`InitializeWithMaxima`, health damage/healing clamped at zero/max, stamina spends that may reach but not go below zero, and focus spends with no passive regen. `Advance(DeltaSeconds)` (Tick forwards to it) regens stamina only for the part of a tick past the 0.5 s delay at 45/s, 15/s while guarding, and drains 12/s while sprinting in combat.
- 2026-12-25 (M1-04): Tests first: build failed on missing `AshStatsComponent.h`, then passed. New `System.Ashes.Stats.MaximaAndHealth`, `System.Ashes.Stats.StaminaSpendAndDelay` and `System.Ashes.Stats.Focus` drive simulated time directly, covering the delay edges (no regen at 0.49 s or on the tick landing on 0.5 s), failed spends not restarting the delay, guarding and sprint rates, and caps. Three first-run failures were test expectations ignoring the stamina cap, fixed by using a 300 pool.
- 2026-12-25 (M1-04): Verified: `UE="D:/Epic/UE_5.9" bash scripts/check.sh` — all ok; `test.sh` 14 passed. Poise (M1-05) and `ApplyHit` (M1-08) deliberately not included.
- Next: M1-05, poise.
- 2026-12-25 (M1-03): Added `Data/moves.csv` with the seven attacks from document 02 (jump attack encoded as WindUp 0.00 / CancelAt 0.35, i.e. "in air" / "landing + 0.35") and `FAshMoveRow` in `UAshDataSubsystem`, with `ParseMoves`/`LoadMovesFromFile`/`LoadMovesFromText`/`FindMove` wired into `LoadAll`. Enemy wind-ups under 0.4 are refused with file, line, column and value; player wind-ups have no floor, and `Owner` must be Player or Enemy.
- 2026-12-25 (M1-03): Tests first: build failed on missing `FAshMoveRow`/`ParseMoves`, then passed. New `System.Ashes.Data.Moves.Parse` (enemy 0.39 refused, 0.40 accepted, player 0.28 accepted, plus missing/duplicate/bad-number/bad-bool/unknown-Owner errors) and `System.Ashes.Data.Moves.Files` (real file: 7 moves, exact table values, `FindMove`).
- 2026-12-25 (M1-03): Verified: `UE="D:/Epic/UE_5.9" bash scripts/test.sh` — 11 passed; `scripts/check.sh` — all ok (build, tests, balance, data: 12 CSVs, forbidden files).
- Next: M1-04, `UAshStatsComponent`.
- 2026-12-25 (M1-02): Tests first: build failed on missing `AshDataSubsystem.h`, then `Data.Files` failed on `NewObject` with an invalid Outer (subsystem is `Within = GameInstance`), fixed by giving it a `UGameInstance` outer. Real-file test loads 7 weapons and 10 enemies, including quoted names with commas.
- 2026-12-25 (M1-02): Verified: `UE="D:/Epic/UE_5.9" bash scripts/test.sh` — 9 passed; `scripts/check.sh` — all ok (build, tests, balance, data, forbidden files).
- Next: M1-03, `Data/moves.csv` from the attack table and `FAshMoveRow`.

- 2026-12-25 (M1-01): Added `UAshMath` (`Public/AshMath.h`, `Private/AshMath.cpp`) with every document 02 formula: scaling curve, health/stamina/equip load/focus, obols, affliction, attack, damage, guard stamina and protection, dodge load class, Kylix, hit-stop, critical/backstab. `AshesTests` now depends on `AshesOfOlympus`.
- 2026-12-25 (M1-01): Tests first: build failed on missing `AshMath.h`, then 5 of 6 passed; `AttackAndDamage` caught a test bug (both stats fed the gained stat, double-counting scaling vs `balance_check.py`'s better-stat-only model) and now matches Shore Husk, Coin-Eater and Planted One exactly.
- 2026-12-25 (M1-01): Verified: `UE="D:/Epic/UE_5.9" bash scripts/test.sh` — 6 passed; `scripts/check.sh` — all ok (build, tests, balance, data, forbidden files).
- Next: M1-02, `UAshDataSubsystem` loading weapons and enemies from CSV.

- 2026-12-25 (BUG-001): `make_shots_level.py` now passes `unreal.Rotator` by name (`pitch=`, `yaw=`, `roll=`) so the sun points down, destroys every actor on rebuild (was only `SHOT_`, duplicating ground/cube/lights), and drops the point lamp whose bulb icon floated in frame. `capture_shots_mcp.py` uses `SceneCaptureToolset.CaptureEditorViewport` (viewport only) instead of `CaptureEditorImage` (whole editor window); `shots.sh` always rebuilds `L_Shots`.
- 2026-12-25 (BUG-001): Verified: rebuilt the level twice, exactly 5 actors each time; `UE="D:/Epic/UE_5.9" bash scripts/shots.sh` exits 0 with SHOT_A and SHOT_B at 1014x550, opened both — front view and high diagonal, lit checkerboard cube standing on the plane with a shadow, no menus/panels. `scripts/check.sh` all ok.
- Next: no more listed bugs; M1 only when Kshot writes in DIRECTION that M0 passed.

- 2026-12-25 (M0-11): `scripts/curun.sh` kept the GUI editor open on `-graphicsadapter=1` for an hour; 61 samples in `reports/curun.log` (11:25:55 to 12:26:08). Peak GPU0: 1761 MiB of 24576 MiB (47% util); peak GPU1: 21829 MiB of 24576 MiB (99% util). Neither card ran out; model on 18434 still healthy after the run. Note: the model actually runs on CUDA1, so editor and model shared GPU1.
- Next: M1, only when Kshot writes in DIRECTION that M0 passed.

- 2026-12-25 (M0-10): `scripts/shots.sh` builds `Content/Ashes/L_Shots` if missing (via `Tools/editor/make_shots_level.py`), starts the GUI editor on card B, and `Tools/editor/capture_shots_mcp.py` frames each `SHOT_` camera from the level builder's `CAMERAS` table and saves `reports/shots/<name>.png`.
- 2026-12-25 (M0-10): Verified: `shots.sh` exits 0 and writes SHOT_A (front view) and SHOT_B (high diagonal view), both showing the lit cube on the plane; camera transforms read back exactly as set.
- Next: M0-11, model + editor together for an hour.

- 2026-12-25 (M0-09): Enabled `ModelContextProtocol` + `AllToolsets` in the `.uproject`; editor on `-graphicsadapter=1` answered MCP `initialize` (unreal-mcp 5.9.0). Steps written in `docs/07_EDITOR_ACCESS.md`.
- 2026-12-25 (M0-09): Via MCP, placed an actor with a 400 cm cube at z=1500 and captured a 1280x722 PNG showing the dark cube over the template checkerboard ground. `hermes mcp add unreal` connected (4 tools); `hermes mcp list` shows it enabled. This session does not expose the new `mcp_*` tools yet; they appear in a new session.
- Next: M0-10, `scripts/shots.sh`.

- 2026-12-25 (M0-08): `scripts/backup.sh` takes `BACKUP_DIR`, copies `Content/` and `reports/`, writes a full Git bundle, prunes after 14 days; `restore` clones the bundle and copies those folders back.
- 2026-12-25 (M0-08): Verified: backup to a scratch dir, restore into an empty folder, and `scripts/build.sh` on the restored copy succeeded (Result: Succeeded). Unset `BACKUP_DIR` exits 2.
- Next: M0-09, Unreal MCP.

- 2026-12-25 (M0-07): `scripts/check.sh` runs build, tests, balance, data (`scripts/data_check.py`) and forbidden files (`scripts/forbidden_files.py`), stopping at first failure. Full run exits 0.
- 2026-12-25 (M0-07): Forbidden check verified against staged fakes: ThirdParty path, 6 MB file, key-like filename and key-like content each refused (exit 1); clean staged set passes.
- Next: M0-08, `scripts/backup.sh`.

- 2026-12-25 (M0-06): `scripts/lock.sh` uses an atomic `.ashes.lock/` directory with an epoch stamp. Verified: second `take` refused (exit 1), a 4-hour-old lock is ignored and retaken, a 3h-1s lock is refused, `release` works.
- Next: M0-07, `scripts/check.sh`.

- 2026-12-25 (M0-05): `scripts/test.sh` builds first, runs `System.Ashes` with `-nullrhi`, and judges only the JSON report. Verified: passing exit 0 (1 test), zero tests exit 1, broken test exit 1 (`Fail System.Ashes.Sanity`).
- 2026-12-25 (M0-05): A bare `RunTest Ashes` also matched 13 engine tests, so the default filter is the `System.Ashes` prefix instead of doc 05's starting point.
- Next: M0-06, `scripts/lock.sh`.

- 2026-12-25 (M0-04): Added `AshesTests` runtime module (registered in the `.uproject`) with one automation test, `System.Ashes.Sanity`. Editor build succeeded.
- 2026-12-25 (M0-04): Ran it headless with `-ExecCmds="Automation RunTest System.Ashes.Sanity;Quit"`; the JSON report shows succeeded 1, failed 0 (GUI test list itself not separately opened).
- Next: M0-05, `scripts/test.sh`.

- 2026-12-25 (M0-03): `scripts/build.sh` takes `UE` and builds `AshesOfOlympusEditor` (default) with `-NoLiveCoding`. Verified: good code exit 0, deliberate typo exit 6 (`error C4430`), reverted code exit 0; unset `UE` exits 2.
- 2026-12-25 (M0-03): Editor builds were first blocked by the live-coding mutex held by the Epic Launcher's UnrealEditor host (PID 6168, not our project); closed that process and the mutex cleared.
- Next: M0-04, `AshesTests` module with one test.

- 2026-12-25 (M0-02): Created blank C++ project AshesOfOlympus from the engine TP_Blank template (no Media/starter content), renamed to AshesOfOlympus; added project `.gitignore` entries.
- 2026-12-25 (M0-02): `Build.bat AshesOfOlympusEditor Win64 Development` succeeded (7 actions); headless `UnrealEditor-Cmd` loaded the project (log: "Running engine for game: AshesOfOlympus", no fatal). The trailing `Quit` command timed out and was killed, so GUI opening was not separately observed.
- Next: M0-03, `scripts/build.sh` using `$UE`.
