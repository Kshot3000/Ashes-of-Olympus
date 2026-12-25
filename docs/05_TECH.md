# 05 Technical Design

## Decisions already made

| Decision | Choice | Why |
| --- | --- | --- |
| Engine | Unreal Engine 5.9, taking 5.9.x fixes only | Realistic lighting and dense scenery come built in. It is free, with a [5% royalty](https://www.unrealengine.com/eula/unrealengine) only after a game earns $1 million |
| Game logic | C++ | It is text, so the agent can read, change, compare and test it |
| Blueprints | Thin children of C++ classes, holding only references to meshes, sounds and effects | Blueprints are binary files. The agent can't review changes to them |
| Data | CSV and JSON in `Data/`, loaded by C++ | Balance and dialogue change without a rebuild |
| Repeated editor work | Python scripts in `Tools/editor/` | Anything built by a script can be rebuilt |
| Ability System plugin (GAS) | Not used | Powerful, but too much hidden machinery for a small local model. Small components of our own are easier to test |
| Multiplayer | None, ever | Kshot confirmed on 25 December 2026: single-player only |
| World | One World Partition map, `L_World`, from the first level built | The open world can't be added afterwards. Positions are in document 09 |
| Combat timing | Runs from data tables, and animations are speed-matched to it | Combat can be tested with graphics off |

Don't reopen these. If one is truly blocking, write it in `tasks/BLOCKED.md`.

## The PC

Two RTX 3090 cards (24 GB each) and 128 GB of RAM. Windows 11 is assumed.

- **Card A** runs the language model. **Card B** runs Unreal, and should be the one the monitor is plugged into.
- Pin the model to card A by its ID, not its number, because [numbers can change](https://docs.ollama.com/gpu.md): run `nvidia-smi -L`, and set `CUDA_VISIBLE_DEVICES` to that ID for the Ollama program only.
- Start Unreal with `-graphicsadapter=N`, where N is card B. Check in Task Manager that it took effect.
- Compiling C++ and running tests with `-nullrhi` use no graphics card at all.

## Folder layout

```
AshesOfOlympus/              repo root
  AGENTS.md                  rules the agent loads every session
  AshesOfOlympus.uproject
  Config/
  Source/AshesOfOlympus/     game code
    Combat/  Characters/  AI/  Bosses/  World/  Items/  Save/  UI/  Data/
  Source/AshesTests/         automated tests
  Content/Ashes/             our own assets
  Content/ThirdParty/        downloaded assets. NEVER committed
  Data/                      CSV and JSON data, dialogue
  Tools/editor/              Python run inside the editor
  scripts/                   build, test, shots, backup
  docs/  tasks/  reports/
```

## What goes in Git, and what doesn't

The repo is public during development. Kshot will make it private before launch.

| Goes in Git | Stays on the PC |
| --- | --- |
| C++, Python, CSV, JSON, documents, config | `Content/ThirdParty/`: Megascans, Epic samples, anything downloaded |
| Small assets we made ourselves, under 5 MB, through Git LFS | Anything that contains a downloaded texture, mesh or animation, even after editing |
| `tasks/ASSETS.md`, listing where each download came from, its licence and any credit owed | `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `reports/shots/`, packaged builds |

- GitHub's free plan has [10 GiB of LFS storage and 10 GiB of bandwidth](https://docs.github.com/en/billing/concepts/product-billing/git-lfs). Every version of a file counts. So commit our own binary assets only when a milestone passes, and check that the total stays under 5 GB.
- Do not use GitHub Actions. Build and test on the PC, which is free.
- **Backup.** `scripts/backup.sh` copies `Content/`, `reports/` and a Git bundle to a second physical drive every night, and keeps 14 days. Files outside Git have no other copy, so this is required, not optional.
- Never commit passwords, keys, personal paths, or anyone's real name.
- There is no open-source licence file, on purpose. The code is visible but not free to reuse.

## Code structure

Keep files under 400 lines. Each class does one job.

| Class | Job |
| --- | --- |
| `UAshStatsComponent` | Health, stamina, focus, poise. All damage goes through `ApplyHit(const FAshHit&)` |
| `UAshCombatComponent` | The action state machine: Idle, Attack, Dodge, Guard, Parry, Stagger, Drink, Dead. Input buffer. Reads `FAshMoveRow` |
| `UAshHitboxComponent` | Sweeps a shape along the weapon during active time. One hit per target per swing |
| `UAshLockOnComponent` | Target choice and camera framing |
| `AAshCharacterBase` | Joins the components. Parent of the player and all enemies |
| `AAshPlayerCharacter` | Input and camera |
| `AAshEnemyCharacter`, `AAshAIController` | Senses, home position, attack scoring |
| `UAshAttackPicker` | Pure function: situation in, chosen move out |
| `AAshBossBase` | Phases, arena, health bar, bind or release |
| `AAshHearth` | Rest, level up, set respawn point, reset enemies |
| `UAshInventoryComponent`, `UAshItemSubsystem` | Owned items, shop |
| `UAshEquipmentComponent`, `UAshLoadoutMath`, `UAshAppearanceComponent` | Gear slots, the numbers they give, and how they look. See document 08 |
| `UAshFlagSubsystem` | Story flags by name. The only place story state lives |
| `UAshDialogueSubsystem` | Reads dialogue CSV, checks conditions against flags |
| `UAshSaveSubsystem` | Versioned saves, 3 slots plus a rolling backup |
| `UAshDataSubsystem` | Loads and checks every CSV at startup. Bad data is a loud error |
| `UAshMath` | Every formula in document 02, as plain functions with no engine state |

### The hit pipeline

Attack enters active time → hitbox sweep finds a target → build `FAshHit` (attacker, move, attack value, poise damage, direction, element) → `ApplyHit` → in order: invulnerable? parried? guarded? → damage formula → poise → broadcast `OnHitResolved` → sound, sparks, hit-stop, shake and interface all listen to that one event. Effects never change the outcome.

### Key data row

```cpp
USTRUCT(BlueprintType)
struct FAshMoveRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FName  AnimTag;
    UPROPERTY(EditAnywhere) float  WindUp = 0.4f;
    UPROPERTY(EditAnywhere) float  Active = 0.12f;
    UPROPERTY(EditAnywhere) float  Recovery = 0.5f;
    UPROPERTY(EditAnywhere) float  CancelAt = 0.7f;
    UPROPERTY(EditAnywhere) float  DamageMult = 1.f;
    UPROPERTY(EditAnywhere) float  PoiseDamage = 20.f;
    UPROPERTY(EditAnywhere) float  StaminaCost = 14.f;
    UPROPERTY(EditAnywhere) float  MinRange = 0.f;
    UPROPERTY(EditAnywhere) float  MaxRange = 200.f;   // cm
    UPROPERTY(EditAnywhere) float  Cooldown = 0.f;
    UPROPERTY(EditAnywhere) bool   bCanBeGuarded = true;
    UPROPERTY(EditAnywhere) bool   bCanBeParried = true;
};
```

### Animation

Movement comes from Epic's Game Animation Sample. Attacks are montages on a full-body slot. For each move, play rate = clip length / (WindUp + Active + Recovery), with a warning in the log if the rate falls outside 0.7 to 1.4. That means the clip is wrong for the move. Root motion is off for attacks; the move row drives the distance, so tests agree with play.

### Saves

One JSON-like save struct with a `Version` number. Loading an older version runs upgrade steps in order. Save on: resting, picking up an item, setting a flag, boss defeat, and quitting. Write to a temporary file, then swap. A half-written save must never replace a good one.

## Commands

Set `UE` to the engine folder. Hermes runs these [through Git Bash on Windows](https://hermesagent.com/docs/user-guide/windows-native). These are starting points: the first tasks prove them on the real PC, then put them into `scripts/`.

Build:

```bash
"$UE/Engine/Build/BatchFiles/Build.bat" AshesOfOlympusEditor Win64 Development \
  -Project="$PWD/AshesOfOlympus.uproject" -WaitMutex
```

Test, with no graphics ([Epic's syntax](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine)):

```bash
"$UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/AshesOfOlympus.uproject" \
  -ExecCmds="Automation RunTest Ashes;Quit" -unattended -nullrhi -nosplash \
  -ReportExportPath="$PWD/reports/tests" -log
```

`scripts/test.sh` must read the JSON report and return failure if any test failed **or if no tests ran**. Don't trust the program's own exit code.

Run an editor Python script:

```bash
"$UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/AshesOfOlympus.uproject" \
  -run=pythonscript -script="Tools/editor/build_shore.py" -unattended
```

Package a build:

```bash
"$UE/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$PWD/AshesOfOlympus.uproject" \
  -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive \
  -archivedirectory="$PWD/Packaged" -unattended
```

**One check to rule them all:** `scripts/check.sh` runs build, tests, `balance_check.py`, a data check and a forbidden-files check, in that order, and stops at the first failure. No commit without it passing.

## Letting the agent see and use the editor

Unreal 5.9 includes Epic's own [Unreal MCP plugin](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.8), which lets an agent place objects, edit materials and [take viewport screenshots](https://better-design.com/blog/unreal-mcp). It listens at `http://127.0.0.1:8000/mcp`. Epic calls it experimental.

- Enable **Unreal MCP** and **All Toolsets**, and add the address to Hermes as an MCP server.
- Use it to look, to experiment and to take pictures. When a result is worth keeping, write it as a Python script in `Tools/editor/`, so that it can be rebuilt.
- It has no password. Never open that port to the network.

## Tests

| Kind | What it proves | When |
| --- | --- | --- |
| Formula tests | Every formula in document 02, at its limits | every check |
| Combat tests, graphics off | A hit inside invulnerable time does nothing, one swing hits once, zero stamina breaks guard, and so on | every check |
| Data tests | Every ID referenced exists, every wind-up is 0.4 or more for enemies, every dialogue condition names a real flag | every check |
| World tests | From M5: every hearth can be reached from every other, before and after each god is released | nightly |
| Story tests | Walk the flags to all four endings | every check |
| Save tests | Save, load, compare. Load each older version. Interrupted write | every check |
| Bot run | A simple bot plays from the shore to the boss without getting stuck or falling out of the world | nightly |
| Performance run | Fly the camera path and record frame times | nightly |
| Shots | One picture for each `SHOT_` camera | after art tasks |

When a bug is fixed, a test that failed before the fix comes with it. No exceptions.
