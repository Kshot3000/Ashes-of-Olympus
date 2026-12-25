# Backlog

Work from the top. Each task is meant to fit in one session. **Check** is what must be seen to be true. Only M0 to M2 are broken down. Later milestones are broken down after the one before them passes, because what is learned will change them.

## M0: The workshop

- [ ] **M0-01** Confirm you are on the `dev` branch and that Python, Git, Unreal and the C++ compiler all run from the terminal. Write their versions in STATUS. *Check: `python scripts/balance_check.py` prints all ok.*
- [ ] **M0-02** Make a blank C++ Unreal 5.9 project named AshesOfOlympus in this folder, without starter content. Add `.gitignore` entries for it. *Check: it opens in the editor.*
- [ ] **M0-03** Write `scripts/build.sh`. Engine path comes from the `UE` variable. *Check: passes on good code, fails on a deliberate typo, then passes again.*
- [ ] **M0-04** Add the `AshesTests` module with one test. *Check: the test shows in the editor's test list.*
- [ ] **M0-05** Write `scripts/test.sh` as document 05 describes. *Check: reports failure for a broken test and for zero tests found.*
- [ ] **M0-06** Write `scripts/lock.sh` with `take` and `release`. A lock over 3 hours old is ignored. *Check: a second `take` is refused.*
- [ ] **M0-07** Write `scripts/check.sh`, including a forbidden-files check on what Git is about to commit: anything in `ThirdParty`, any file over 5 MB, anything that looks like a key. *Check: each of those three is refused.*
- [ ] **M0-08** Write `scripts/backup.sh`. The target drive comes from a variable. *Check: restore into an empty folder, and the project opens.*
- [ ] **M0-09** Turn on Unreal MCP, connect it to Hermes, and write the steps in `docs/07_EDITOR_ACCESS.md`. *Check: the agent places a cube and describes a screenshot of it.*
- [ ] **M0-10** Write `scripts/shots.sh`, which saves one image from each `SHOT_` camera on card B. *Check: two cameras give two correct images.*
- [ ] **M0-11** Run the model and the editor together for an hour. Log both cards' memory each minute. *Check: neither runs out. Put the numbers in STATUS.*

## M1: The grey box

Read document 02 "Combat rules" and document 05 "Code structure" for all of these.

- [ ] **M1-01** `UAshMath`: every formula in document 02. *Check: tests at the start, middle and end of every curve. Damage matches `balance_check.py` for three enemies.*
- [ ] **M1-02** `UAshDataSubsystem`: load weapons and enemies from CSV. *Check: a missing column, a duplicate ID and a bad number each give a clear error.*
- [ ] **M1-03** Make `Data/moves.csv` from the attack table and `FAshMoveRow`. *Check: loads, and enemy wind-ups under 0.4 are refused.*
- [ ] **M1-04** `UAshStatsComponent`: health, stamina with its delay, focus. *Check: tests with simulated time.*
- [ ] **M1-05** Poise: damage, refill, stagger event. *Check: tests.*
- [ ] **M1-06** `UAshCombatComponent`: states and allowed changes between them, no attacks yet. *Check: a test tries every pair of states.*
- [ ] **M1-07** Attacks run from move data: wind-up, active, recovery, cancel, 0.35 input buffer, three-hit chain. *Check: tests on exact times.*
- [ ] **M1-08** `UAshHitboxComponent` and `ApplyHit`. *Check: one swing hits each target once. A fast swing doesn't pass through a target at 30 frames a second.*
- [ ] **M1-09** Dodge with the three load classes. *Check: hits inside the invulnerable time do nothing, and one 0.01 after it lands.*
- [ ] **M1-10** Guard and guard break. *Check: tests on the arc, stamina loss and break.*
- [ ] **M1-11** Parry, critical hit, backstab. *Check: tests on the window's edges.*
- [ ] **M1-12** Player character, camera and gamepad and keyboard input. *Check: walk, run and jump around a flat map.*
- [ ] **M1-13** Lock-on. *Check: switches targets, and drops after 1.5 seconds without sight.*
- [ ] **M1-14** Bring in the Game Animation Sample for movement. Log it in ASSETS. *Check: no foot sliding visible in three shots.*
- [ ] **M1-15** Attack, dodge, hit and guard clips, speed-matched to the data. *Check: no rate warning in the log.*
- [ ] **M1-16** Hit-stop, shake, rumble, sparks and sounds, all from `OnHitResolved`. *Check: turning them off changes no test result.*
- [ ] **M1-17** Enemy base: sight, sound, home, giving up. *Check: tests on each distance in document 02.*
- [ ] **M1-18** `UAshAttackPicker`. *Check: 10,000 simulated choices never give the same attack three times running.*
- [ ] **M1-19** Shore Husk and Coin-Eater in grey shapes. *Check: at most two attack at once out of five.*
- [ ] **M1-20** Hearth: rest, refill, respawn enemies, set respawn point. *Check: tests.*
- [ ] **M1-21** Death, dropped obols, picking them up, losing them on a second death. *Check: tests on all three.*
- [ ] **M1-22** The Kylix. *Check: being hit before 0.8 seconds cancels the heal and still uses the sip.*
- [ ] **M1-23** Bars, lock-on dot, obol count. *Check: visible in a shot at 1080p and 1440p.*
- [ ] **M1-24** A test arena with five enemies, a hearth and every feature, and a packaged build for Kshot. *Check: runs outside the editor.*

## M2: The Shore

Read document 03 "Region 0" and story "Act I: The Shore".

- [ ] **M2-01** `UAshFlagSubsystem` with every flag in document 03. *Check: an unknown flag name is an error.*
- [ ] **M2-02** `UAshSaveSubsystem`. *Check: the save tests in document 05.*
- [ ] **M2-03** `UAshDialogueSubsystem`, reading `Data/text/dialogue_act1.csv`. *Check: a test walks every line and condition.*
- [ ] **M2-04** Dialogue box and interaction prompt. *Check: Tamia's first talk plays by gamepad.*
- [ ] **M2-05** Level-up screen. *Check: costs match the formula. Can't spend what you don't have.*
- [ ] **M2-06** Inventory, equipment, quick slots. *Check: tests on equip load classes.*
- [ ] **M2-07** Hephaestus: weapon upgrades. *Check: +1 raises damage as the formula says.*
- [ ] **M2-08** Shore layout in grey shapes, from `Tools/editor/build_shore.py`. *Check: running it twice gives the same level. The bot walks the route.*
- [ ] **M2-09** Teaching stones and enemy placement. *Check: each lesson comes before it's needed.*
- [ ] **M2-10** `AAshBossBase`: arena gate, name bar, phases, music states. *Check: dying resets it, winning never does.*
- [ ] **M2-11** Eurynomos, claws and leap. *Check: wind-ups match document 03, in tests.*
- [ ] **M2-12** Eurynomos, grab, fly cloud and rests. *Check: after every combo he rests 1.2 to 1.8 seconds.*
- [ ] **M2-13** The Last Hearth, with Tamia, Hephaestus and Kassandra in place. *Check: a shot shows the fire as the only warm light.*
- [ ] **M2-14** Kassandra's journal rule. *Check: a test flips `ledger.read` and sees the old entries change.*
- [ ] **M2-15** Title screen, pause, options and accessibility from document 02. *Check: the whole game can be used by gamepad alone.*
- [ ] **M2-16** The bot plays from waking to the boss gate. *Check: ten runs in a row without getting stuck.*
- [ ] **M2-17** Packaged build for Kshot. *Check: a new save reaches the Last Hearth.*

## Bugs

(Add as `- [ ] **BUG-001** what happens, how to repeat it`)
