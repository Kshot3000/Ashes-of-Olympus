"""Capture one PNG per SHOT_ camera via the Unreal MCP server.

Run against a GUI editor started with -graphicsadapter=1 (card B). Camera
poses come from the CAMERAS table in make_shots_level.py, so the level and
the shots never drift apart. Uses SceneCaptureToolset.CaptureEditorViewport,
which returns the viewport only; EditorAppToolset.CaptureEditorImage
screenshots the whole editor window, panels included. Writes
reports/shots/<name>.png and prints SHOT_OK per camera. Exits non-zero if
any camera fails.
"""
import ast
import base64
import json
import os
import re
import sys
import urllib.request

URL = "http://127.0.0.1:8000/mcp"
LEVEL_PATH = "/Game/Ashes/L_Shots"


def req(payload, session=None):
    r = urllib.request.Request(URL, data=json.dumps(payload).encode(), method="POST",
        headers={"Content-Type": "application/json",
                 "Accept": "application/json, text/event-stream",
                 **({"Mcp-Session-Id": session} if session else {})})
    with urllib.request.urlopen(r, timeout=90) as resp:
        return resp.read().decode(), resp.headers.get("Mcp-Session-Id")


def load_cameras():
    here = os.path.dirname(os.path.abspath(__file__))
    source = open(os.path.join(here, "make_shots_level.py")).read()
    block = re.search(r"CAMERAS\s*=\s*(\{.*?\n\})", source, re.S).group(1)
    return ast.literal_eval(block)


def main():
    cameras = load_cameras()
    body, sid = req({"jsonrpc": "2.0", "id": 1, "method": "initialize",
                     "params": {"protocolVersion": "2025-03-26", "capabilities": {},
                                "clientInfo": {"name": "ashes-shots", "version": "0.1"}}})
    req({"jsonrpc": "2.0", "method": "notifications/initialized"}, sid)
    counter = [10]

    def call(toolset, tool, arguments, raw=False):
        counter[0] += 1
        r, _ = req({"jsonrpc": "2.0", "id": counter[0], "method": "tools/call",
                    "params": {"name": "call_tool",
                               "arguments": {"toolset_name": toolset, "tool_name": tool,
                                             "arguments": arguments}}}, sid)
        if raw:
            return r
        d = json.loads(r)
        text = d.get("result", {}).get("content", [{}])[0].get("text", "")
        if d.get("result", {}).get("isError"):
            raise RuntimeError(f"{tool} failed: {text}")
        return json.loads(text) if text.startswith("{") else text

    call("EditorToolset.LevelToolset", "LoadLevel", {"levelPath": LEVEL_PATH})

    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    out_dir = os.path.join(root, "reports", "shots")
    os.makedirs(out_dir, exist_ok=True)

    for name, ((x, y, z), (pitch, yaw, roll)) in sorted(cameras.items()):
        print("SHOT_CAM", name, (x, y, z), (pitch, yaw, roll), flush=True)
        raw = call("SceneCaptureToolset.SceneCaptureToolset",
                   "CaptureEditorViewport",
                   {"captureTransform": {
                        "translation": {"x": x, "y": y, "z": z},
                        "rotation": {"pitch": pitch, "yaw": yaw, "roll": roll},
                        "scale3D": {"x": 1, "y": 1, "z": 1}},
                    "bShowUI": False}, raw=True)
        result = json.loads(raw).get("result", {})
        if result.get("isError"):
            text = result.get("content", [{}])[0].get("text", "")
            raise RuntimeError(f"{name}: CaptureEditorViewport failed: {text}")
        text = next((c["text"] for c in result.get("content", [])
                     if c.get("type") == "text"), "")
        meta = json.loads(text).get("returnValue", {})
        if not meta.get("width") or not meta.get("height"):
            raise RuntimeError(f"{name}: capture returned no dimensions: {text[:200]}")
        image = [c for c in result.get("content", []) if c.get("type") == "image"]
        if not image:
            raise RuntimeError(f"{name}: CaptureEditorViewport returned no image")
        path = os.path.join(out_dir, name + ".png")
        open(path, "wb").write(base64.b64decode(image[0]["data"]))
        print("SHOT_OK", name, meta["width"], "x", meta["height"], path, flush=True)

    print(f"shots: {len(cameras)} image(s) written")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"capture_shots_mcp: {exc}", file=sys.stderr)
        sys.exit(1)
