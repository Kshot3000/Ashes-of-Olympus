# Start here, Kshot

This is what you do. The rest of the folder is for Hermes.

## Set up once

1. **Unreal.** In the Epic Games Launcher, install Unreal Engine 5.9, and Visual Studio 2026 with the "Game development with C++" workload.
2. **The model.** `ollama pull muse-glimmer-1.5:30b`. It is [about 19 GB, sees images and can use tools](https://ollama.com/library/muse-glimmer-1.5:30b).
3. **One card for the model.** Run `nvidia-smi -L`. Copy the ID of the card your monitor is *not* plugged into. Set these Windows environment variables, then restart Ollama:
   - `CUDA_VISIBLE_DEVICES` = that ID. If you set it for all of Windows, other GPU programs see only that card too, so it's better set in a shortcut or script that starts Ollama alone
   - `OLLAMA_KEEP_ALIVE` = `24h`
4. **A big enough memory.** Hermes [needs at least 64,000 tokens of context](https://hermesagent.com/docs/guides/local-ollama-setup), and Ollama's default is far smaller. Make a file named `Modelfile`:

   ```
   FROM muse-glimmer-1.5:30b
   PARAMETER num_ctx 128000
   ```

   Then run `ollama create glimmer-128k -f Modelfile`. One [guide](https://modelbrief.app/muse-glimmer-1-5/articles/local-deployment/) says much more than this fits on a 24 GB card. Watch `nvidia-smi` in the first hour, and drop to 64000 if the card fills up.
5. **Hermes.** In its config file:

   ```yaml
   model:
     default: "glimmer-128k"
     provider: "custom"
     base_url: "http://localhost:11434/v1"
   ```

6. **The repo.** Clone it to a short path such as `D:\Ashes`, and open that folder as the project in Hermes Desktop.
7. **A different physical drive** for nightly backups, so not D:, where the project is. Downloaded art never goes to GitHub, so this is its only copy.

## Keep it safe

Hermes will be running commands on your PC while you sleep.

- Leave command approval on its default, `smart`, and leave `cron_mode` on `deny`. [Hermes' own advice](https://hermesagent.com/docs/user-guide/security) is to keep these for unattended work. Don't turn on "yolo".
- Give it its own Windows account if you can, with no access to your personal files.
- Hermes works on the `dev` branch only. You move work to `main` when a milestone passes.

## Start it

**First few days, while you're around.** Open a chat in the project and send:

```
/goal Finish milestone M0 in tasks/BACKLOG.md, one task at a time, following AGENTS.md. Stop when every M0 task is ticked or everything left is in tasks/BLOCKED.md.
```

Once `scripts/check.sh` exists, add it as a gate, so that Hermes can't call broken work finished: `/goal gate add bash scripts/check.sh`. A goal [pauses after 250 turns](https://hermesagent.com/docs/user-guide/features/goals); `/goal resume` continues it.

**Then around the clock.** A small model does best with one small task and a clean memory each time. Use a scheduled job, which [starts fresh on every run](https://hermesagent.com/docs/user-guide/features/cron):

```bash
hermes gateway install
hermes cron create "every 30m" "Follow AGENTS.md. Do exactly one task from tasks/BACKLOG.md, then stop." --name ashes-builder --workdir "D:/Ashes"
```

The lock described in `AGENTS.md` stops two runs working at once. Keep Windows from sleeping.

## Give direction

Write in `tasks/DIRECTION.md`, in your own words. Hermes reads it before every task, and it beats the backlog. Good direction names a place and a feeling: "SHOT_04 is too bright, I want to feel small there."

Ask Claude for: reviews of screenshots, detailed plans for the next region, hard bugs Hermes has given up on, dialogue and story, and checks on whether a milestone is truly done.

**Your ten minutes a day:** read `tasks/STATUS.md`, look at the newest shots, answer `tasks/BLOCKED.md`, and play the build. Playing matters most. No agent can tell you whether a dodge feels good.
