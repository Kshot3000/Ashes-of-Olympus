# 07 Editor access (Unreal MCP)

Epic's Unreal MCP server (the `ModelContextProtocol` plugin, friendly name
"Unreal MCP") runs inside the editor at `http://127.0.0.1:8000/mcp`. It has no
password and must never be opened to the network. Hermes connects to it as an
HTTP MCP server named `unreal`.

## Turn it on

1. `AshesOfOlympus.uproject` enables `ModelContextProtocol` and `AllToolsets`.
   Build once so the editor starts with them:
   `UE="D:/Epic/UE_5.9" bash scripts/build.sh`
2. Start the editor on card B (card A runs the model; never touch the model
   process):
   `UnrealEditor.exe AshesOfOlympus.uproject -graphicsadapter=1 -unattended -nosplash`
   The MCP port takes a couple of minutes on first start. It answers
   `405` on a plain GET to `/mcp` and `200` on a JSON-RPC `initialize` POST.

## Connect Hermes

```bash
printf 'n\nY\n' | hermes mcp add unreal http://127.0.0.1:8000/mcp
hermes mcp list        # unreal, http://127.0.0.1:8000/mcp, enabled
```

This writes `mcp_servers.unreal` (`url`, `enabled: true`) into Hermes
`config.yaml`. The four top-level tools are `call_tool`, `describe_tools`,
`describe_toolsets` and `list_toolsets`; real work goes through `call_tool`
with `toolset_name` / `tool_name`, e.g. `EditorToolset.LevelToolset` /
`AddToSceneFromClass` and `EditorToolset.PrimitiveToolset` / `AddCube`.
Tools appear in a new Hermes session (or after the session reconciles).

## Use it

- Discover first: `list_toolsets`, then `describe_toolsets`, then
  `describe_tools` for the exact input schema before calling anything.
- Look, experiment, take pictures. When a result is worth keeping, write it
  as a Python script in `Tools/editor/` so it can be rebuilt (doc 05).
- Screenshots: `EditorToolset.EditorAppToolset.CaptureEditorImage` returns a
  PNG in the tool result, but it screenshots the whole editor window.
  For viewport-only shots use `SceneCaptureToolset.SceneCaptureToolset.
  CaptureEditorViewport` with a `captureTransform` and `bShowUI: false`
  (see `Tools/editor/capture_shots_mcp.py`). Frame first with
  `SetCameraTransform` or `FocusOnActors` — the default template terrain
  can bury small objects.

## Verified 2026-12-25

Editor started with `-graphicsadapter=1`; `initialize` returned server
`unreal-mcp` 5.9.0-61469031. Via MCP, an `Actor` was added at (0, 0, 1500)
and a 400 cm cube component added to it; `CaptureEditorImage` returned a
1280x722 PNG showing the dark cube over the template checkerboard ground.
`hermes mcp add` connected and found the 4 tools; `hermes mcp list` shows
`unreal` enabled. The cube was left in the unsaved `Untitled` level.
