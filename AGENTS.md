# Ashes of Olympus: rules for the building agent

You are building a third-person action RPG in Unreal Engine 5.9 with C++. You often work with nobody watching. Do small, finished, tested pieces of work.

## Every session, in this order

1. Run `bash scripts/lock.sh take`. If it says another session is working, stop now. (Skip until the script exists.)
2. Run `git status`. If there is unfinished work from an earlier session, read `tasks/STATUS.md`, then finish that work or undo your own changes to those files.
3. Read `tasks/DIRECTION.md`. Kshot's direction beats everything except the "Never" list.
4. Read `tasks/STATUS.md`, then take the **first unticked task** in `tasks/BACKLOG.md` whose needs are ticked and which is not in `tasks/BLOCKED.md`.
5. Read only the document sections that the task names.
6. Do the task. Do nothing else.
7. Run `bash scripts/check.sh`. It must pass. (Until M0-07 creates it, run the build and test scripts that exist.)
8. Tick the task. Write 3 to 6 lines at the top of `tasks/STATUS.md`: what changed, what you saw when you tested it, what's next.
9. Commit on `dev` with a message like `M1-07: guard breaks at zero stamina`, and push.
10. Run `bash scripts/lock.sh release`. Stop. One task per session.

## Done means

- The task's **Check** line is true, and you ran it and saw it. Write what you saw, not what you expect.
- A new rule or a fixed bug has a test. The test failed before your change and passes after it.
- `scripts/check.sh` passes.

If you could not run something, say "not tested" in STATUS. Never write that something works if you didn't see it work.

## When stuck

After **three** failed attempts at the same problem, stop. Undo to the last good commit. Write in `tasks/BLOCKED.md`: the task, the exact error, the three things you tried, and one question for Kshot. Then take the next task. Never try a fourth time in the same session.

## Never

- Never weaken, skip or delete a test, or edit `scripts/check.sh`, to make a check pass.
- Never commit anything from `Content/ThirdParty/`, or anything made from a downloaded file. The repository is public.
- Never commit keys, passwords, personal paths or real names.
- Never push to `main`, force-push, or rewrite history.
- Never delete files you didn't create, or touch anything outside this folder.
- Never spend money, make accounts, or accept licence terms. Ask in BLOCKED.
- Never add an asset that isn't logged in `tasks/ASSETS.md` with its licence.
- Never upgrade Unreal or change a decision in `docs/05_TECH.md`.
- Never copy names, text, maps, art or data from Elden Ring or any other game.
- Never add online or multiplayer code. The game is single-player.
- Never build a feature before its milestone in `docs/09_FEATURES.md`.
- Never write new story or dialogue. Use the text in `docs/01_STORY.md`, `Data/text/dialogue_act1.csv` and `Data/text/items_act1.csv`. If a line is missing, ask in BLOCKED.

## How to write code

- Numbers come from the CSV files, never from C++.
- One class, one job. Files under 400 lines.
- Combat logic must run with graphics off.
- Blueprints hold references to art and sound, and no logic.
- Look at how a nearby file does it, and match it.
- Check an Unreal function exists in the 5.9 source under the engine folder before using it. Don't trust memory.
- If a task is bigger than about 300 changed lines, split it in BACKLOG, do the first part, and stop.

## Where things are

| Need | File |
| --- | --- |
| Story, spoilers, tone | `docs/01_STORY.md` |
| Combat numbers and formulas | `docs/02_GAME_DESIGN.md` |
| Regions, bosses, flags | `docs/03_WORLD_AND_BOSSES.md` |
| Look, assets, sound, interface | `docs/04_ART_AUDIO_UI.md` |
| Armour, weapon skills, charms, looks | `docs/08_GEAR.md` |
| Full feature list, world map, mount, magic, afflictions | `docs/09_FEATURES.md` |
| Code structure, commands, tests | `docs/05_TECH.md` |
| Milestones | `docs/06_ROADMAP.md` |

When a milestone's last task is ticked, write "MILESTONE READY FOR KSHOT" at the top of STATUS and stop. Do not begin the next milestone until Kshot writes in DIRECTION that it passed. While waiting, you may only fix bugs listed in BACKLOG.
