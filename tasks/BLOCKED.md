# Blocked: needs Kshot

Format: task, exact error or need, what was tried, one question.

- **M1-14 — Game Animation Sample for movement.** Need: the sample itself, imported under `Content/ThirdParty/` (never committed) and wired to `AAshPlayerCharacter`, plus three shots showing no foot sliding. Exact gate: the Fab listing (checked 26 Dec 2026, last update 10 Dec 2026) now covers Unreal 5.4–5.9, is Free under the Standard License, and is distributed as a complete project only — but it says "Allows usage with AI: No", and docs/04 says do not use anything tagged NoAI until Kshot decides. Downloading also requires an Epic/Fab account and accepting the licence transaction, which AGENTS.md forbids the agent to do.
- Tried: searched this PC for any existing copy (none; no Fab CLI, no Epic launcher cache, nothing in the 5.9 engine `Content/`); read the live Fab listing and the docs/04 and docs/05 rules. Not tried, deliberately: downloading, importing, or substituting another pack (e.g. CC0 Quaternius) — the latter would reopen the docs/05 decision that movement comes from the Game Animation Sample.
- Question for Kshot: will you download the Game Animation Sample yourself into `Content/ThirdParty/` (accepting its terms) and confirm an AI agent may handle it despite "Allows usage with AI: No" — or should M1-14 be rewritten to use a CC0 pack instead?
