# Backlog

Work from the top. Each task is meant to fit in one session. **Check** is what must be seen to be true. Only M0 to M2 are broken down. When M4 is broken down, include Looks from document 08 and every Demo row in document 09. Later milestones are broken down after the one before them passes, because what is learned will change them.

## M0: The workshop

- [x] **M0-01** Confirm you are on the `dev` branch and that Python, Git, Unreal and the C++ compiler all run from the terminal. Write their versions in STATUS. *Check: `python scripts/balance_check.py` prints all ok.*
- [x] **M0-02** Make a blank C++ Unreal 5.9 project named AshesOfOlympus in this folder, without starter content. Add `.gitignore` entries for it. *Check: it opens in the editor.*
- [x] **M0-03** Write `scripts/build.sh`. Engine path comes from the `UE` variable. *Check: passes on good code, fails on a deliberate typo, then passes again.*
- [x] **M0-04** Add the `AshesTests` module with one test. *Check: the test shows in the editor's test list.*
- [x] **M0-05** Write `scripts/test.sh` as document 05 describes. *Check: reports failure for a broken test and for zero tests found.*
- [x] **M0-06** Write `scripts/lock.sh` with `take` and `release`. A lock over 3 hours old is ignored. *Check: a second `take` is refused.*
- [x] **M0-07** Write `scripts/check.sh`, including a forbidden-files check on what Git is about to commit: anything in `ThirdParty`, any file over 5 MB, anything that looks like a key. *Check: each of those three is refused.*
- [x] **M0-08** Write `scripts/backup.sh`. The target drive comes from a variable. *Check: restore into an empty folder, and the project opens.*
- [x] **M0-09** Turn on Unreal MCP, connect it to Hermes, and write the steps in `docs/07_EDITOR_ACCESS.md`. *Check: the agent places a cube and describes a screenshot of it.*
- [x] **M0-10** Write `scripts/shots.sh`, which saves one image from each `SHOT_` camera on card B. *Check: two cameras give two correct images.*
- [x] **M0-11** Run the model and the editor together for an hour. Log both cards' memory each minute. *Check: neither runs out. Put the numbers in STATUS.*

## M1: The grey box

Read document 02 "Combat rules" and document 05 "Code structure" for all of these.

- [x] **M1-01** `UAshMath`: every formula in document 02. *Check: tests at the start, middle and end of every curve. Damage matches `balance_check.py` for three enemies.*
- [x] **M1-02** `UAshDataSubsystem`: load weapons and enemies from CSV. *Check: a missing column, a duplicate ID and a bad number each give a clear error.*
- [x] **M1-03** Make `Data/moves.csv` from the attack table and `FAshMoveRow`. *Check: loads, and enemy wind-ups under 0.4 are refused.*
- [x] **M1-04** `UAshStatsComponent`: health, stamina with its delay, focus. *Check: tests with simulated time.*
- [x] **M1-05** Poise: damage, refill, stagger event. *Check: tests.*
- [x] **M1-06** `UAshCombatComponent`: states and allowed changes between them, no attacks yet. *Check: a test tries every pair of states.*
- [x] **M1-07** Attacks run from move data: wind-up, active, recovery, cancel, 0.35 input buffer, three-hit chain. *Check: tests on exact times.*
- [x] **M1-08** `UAshHitboxComponent` and `ApplyHit`. *Check: one swing hits each target once. A fast swing doesn't pass through a target at 30 frames a second.*
- [x] **M1-09** Dodge with the three load classes. *Check: hits inside the invulnerable time do nothing, and one 0.01 after it lands.*
- [x] **M1-10** Guard and guard break. *Check: tests on the arc, stamina loss and break.*
- [x] **M1-11** Parry, critical hit, backstab. *Check: tests on the window's edges.*
- [x] **M1-11b** Answering Blow, two-handing and fall damage, from document 09. *Check: tests at the edges of each rule.*
- [ ] **M1-12** Player character, camera and gamepad and keyboard input. *Check: walk, run and jump around a flat map.* (Split: M1-12a then M1-12c; tick M1-12 when both are ticked.)
- [x] **M1-12a** Player character C++: `AAshCharacterBase` (stats + combat wired, 1.8 m capsule) and `AAshPlayerCharacter` (spring-arm camera, Enhanced Input bindings, camera-relative Move, Look, sprint speed, jump flag). *Check: `System.Ashes.Player.*` tests pass.*
- [ ] **M1-12c** Input assets and flat level: build `/Game/Ashes/Input/` actions + mapping context (WASD/mouse, left/right sticks, Space/B sprint, F/A jump) and a flat `L_Flat` level with the player and a PlayerStart, via a `Tools/editor/` script. *Check: walk, run and jump around the flat map in the editor.*
- [x] **M1-12b** Crouch: quieter, slower, harder to see. *Check: noise distances match document 02.*
- [x] **M1-13** Lock-on. *Check: switches targets, and drops after 1.5 seconds without sight.*
- [ ] **M1-14** Bring in Epic's Game Animation Sample for movement, under `Content/ThirdParty/` (never committed). Kshot chose it on 26 December 2026. Only wire the files into the game: never use them to train or build an AI, or as material for making new animations. Log it in ASSETS. *Check: no foot sliding visible in three shots.* (Split: tick M1-14 when both parts are ticked.)
- [ ] **M1-14a** Import only what movement needs (UEFN mannequin mesh, skeleton, and idle, walk, run, sprint, crouch, jump and land clips) from `D:/Epic/UE_5.9/GameAnimationSample` (5.9, complete, 7 GB). Read that folder only; never change it. Its assets point at each other by `/Game/...` paths, so copying files straight into `Content/ThirdParty/` breaks them: move them to `/Game/ThirdParty/GameAnimationSample/` in the editor inside a scratch copy first, then copy that folder over. Nothing from the sample may land outside `Content/ThirdParty/`, because this repository is public. Log it in ASSETS first. *Check: a fresh editor process loads the mesh and each clip with no missing references, and `git status` shows no file from the sample.*
- [ ] **M1-14b** Wire the M1-14a clips to `AAshPlayerCharacter`, through references that can be swapped. *Check: no foot sliding visible in three shots; open the shots and look.*
- [ ] **M1-15** Attack, dodge, hit and guard clips, speed-matched to the data. *Check: no rate warning in the log.*
- [x] **M1-16** Hit-stop, shake, rumble, sparks and sounds, all from `OnHitResolved`. *Check: turning them off changes no test result.*
- [x] **M1-17** Enemy base: sight, sound, home, giving up. *Check: tests on each distance in document 02.*
- [x] **M1-18** `UAshAttackPicker`. *Check: 10,000 simulated choices never give the same attack three times running.*
- [x] **M1-19** Shore Husk and Coin-Eater in grey shapes. *Check: at most two attack at once out of five.*
- [x] **M1-20** Hearth: rest, refill, respawn enemies, set respawn point. *Check: tests.*
- [x] **M1-21** Death, dropped obols, picking them up, losing them on a second death. *Check: tests on all three.*
- [x] **M1-22** The Kylix. *Check: being hit before 0.8 seconds cancels the heal and still uses the sip.*
- [ ] **M1-23** Bars, lock-on dot, obol count. *Check: visible in a shot at 1080p and 1440p.*
- [ ] **M1-24** A test arena with five enemies, a hearth and every feature, and a packaged build for Kshot. *Check: runs outside the editor.*

## M2: The Shore

Read document 03 "Region 0" and story "Act I: The Shore".

- [ ] **M2-01** `UAshFlagSubsystem` with every flag in document 03. *Check: an unknown flag name is an error.*
- [ ] **M2-02** `UAshSaveSubsystem`, with an `FAshAppearance` block of default values (document 08). *Check: the save tests in document 05.*
- [ ] **M2-03** `UAshDialogueSubsystem`, reading `Data/text/dialogue_act1.csv`. *Check: a test walks every line and condition.*
- [ ] **M2-04** Dialogue box and interaction prompt. *Check: Tamia's first talk plays by gamepad.*
- [ ] **M2-05** Level-up screen. *Check: costs match the formula. Can't spend what you don't have.*
- [ ] **M2-06** Inventory of owned items and quick slots. Each owned item has an ID, unique number, level, temper and form. *Check: tests, and it survives save and load.*
- [ ] **M2-07** Hephaestus: weapon upgrades, with materials and costs from document 09. *Check: +1 raises damage as the formula says, and takes the right items.*

The next tasks, M2-G01 to M2-G12, are gear. Read document 08 for all of them, and document 09 "Growth" for the last two. Do them before M2-08.

- [ ] **M2-G01** Load `armor.csv`, `shields.csv`, `tempers.csv`, `forms.csv` and `votives.csv`. *Check: an unknown effect key, slot or weapon class is a clear error.*
- [ ] **M2-G02** `UAshLoadoutMath`: protection, poise, weight and load class. *Check: the numbers match `balance_check.py` for all three sets.*
- [ ] **M2-G03** `UAshEquipmentComponent`, and make combat read `FAshLoadout`. *Check: changing armour mid-game changes the dodge used and the damage taken.*
- [ ] **M2-G04** Player stagger uses armour poise, with the heavy attack bonus. *Check: tests at one below, equal and one above.*
- [ ] **M2-G05** Shields use guard protection and guard strength. *Check: tests for all three shields and for guarding with a weapon.*
- [ ] **M2-G06** Tempers, and Hephaestus's screen for them. *Check: Heavy beats Keen at Strength 40, Skill 10, and the reverse.*
- [ ] **M2-G07** Forms: the L2 rule, focus cost, class limits, and Turning Hand, Phalanx Step and Ash Step. *Check: tests for each, and the interface shows which L2 action is active.*
- [ ] **M2-G08** The other three forms. *Check: tests for each.*
- [ ] **M2-G09** Votives: effect keys, slots opened by flags, no duplicates. *Check: one test for each effect key, and one for two effects together.*
- [ ] **M2-G10** Equipment screen and hearth screens, with before and after numbers. *Check: a full change of gear by gamepad alone.*

- [ ] **M2-G11** Callings and grave gifts from `callings.csv`, chosen on the black sand. No name is asked for. *Check: a test confirms each calling's level equals its stats, and that each can equip what it starts with.*
- [ ] **M2-G12** Split the Kylix between wine and honey, and the storage chest. *Check: tests on the split and on moving items both ways.*
- [ ] **M2-08** Create `L_World` with World Partition. Shore layout in grey shapes at its position in document 09, from `Tools/editor/build_shore.py`. *Check: running it twice gives the same level. The bot walks the route.*
- [ ] **M2-09** Teaching stones and enemy placement. *Check: each lesson comes before it's needed.*
- [ ] **M2-10** `AAshBossBase`: arena gate, name bar, phases, music states. *Check: dying resets it, winning never does.*
- [ ] **M2-10b** Herms beside boss gates, and leaning smoke on hearths. *Check: after dying near a herm, both choices work.*
- [ ] **M2-11** Eurynomos, claws and leap. *Check: wind-ups match document 03, in tests.*
- [ ] **M2-12** Eurynomos, grab, fly cloud and rests. *Check: after every combo he rests 1.2 to 1.8 seconds.*
- [ ] **M2-13** The Last Hearth, with Tamia, Hephaestus and Kassandra in place. *Check: a shot shows the fire as the only warm light.*
- [ ] **M2-14** Kassandra's journal rule. *Check: a test flips `ledger.read` and sees the old entries change.*
- [ ] **M2-15** Title screen, pause, options and accessibility from document 02. *Check: the whole game can be used by gamepad alone.*
- [ ] **M2-16** The bot plays from waking to the boss gate. *Check: ten runs in a row without getting stuck.*
- [ ] **M2-17** Packaged build for Kshot. *Check: a new save reaches the Last Hearth.*

## Bugs

(Add as `- [ ] **BUG-001** what happens, how to repeat it`)

- [x] **BUG-001** Neither picture from `scripts/shots.sh` shows a recognisable lit cube: SHOT_A and SHOT_B are mostly black with stray light patches, and they include the whole editor window. Repeat: run `scripts/shots.sh` and open both PNGs. Likely cause: in `Tools/editor/make_shots_level.py`, `unreal.Rotator(a, b, c)` takes roll, pitch, yaw, but the script passes pitch, yaw, roll, so the sun points upward. Use named arguments, rebuild `L_Shots`, and make sure a rebuild doesn't duplicate the ground, cube or lights. *Check: open both PNGs. Each shows the viewport only, with the lit cube standing on the plane, from two different angles.*
