#!/usr/bin/env python3
"""Refuse anything Git is about to commit that must never be committed:
paths under ThirdParty, files over 5 MB, and files that look like keys.
Inspects the staged (index) state only, via git.
"""
import re
import subprocess
import sys

MAX_BYTES = 5 * 1024 * 1024

KEY_FILENAMES = re.compile(
    r"(^|/)(\.env[^/]*|.*\.(pem|key|p12|pfx)|id_rsa|id_ed25519|credentials[^/]*|secrets?\.json)$",
    re.IGNORECASE,
)
KEY_PATTERNS = [
    re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH |PGP )?PRIVATE KEY-----"),
    re.compile(r"gh[pousr]_[A-Za-z0-9]{20,}"),
    re.compile(r"AKIA[0-9A-Z]{16}"),
    re.compile(r"(?i)(api[_-]?key|secret|password|passwd|token)\s*[:=]\s*['\"]?[A-Za-z0-9_\-]{16,}"),
]


def staged_paths():
    out = subprocess.run(
        ["git", "diff", "--cached", "--name-only", "--diff-filter=ACM"],
        capture_output=True, text=True, check=True,
    ).stdout
    return [line.strip() for line in out.splitlines() if line.strip()]


def staged_bytes(path):
    proc = subprocess.run(["git", "show", f":{path}"], capture_output=True)
    return proc.stdout


def main():
    bad = []
    for path in staged_paths():
        if "ThirdParty" in path.split("/"):
            bad.append(f"ThirdParty path: {path}")
            continue
        if KEY_FILENAMES.search(path):
            bad.append(f"key-like filename: {path}")
            continue
        try:
            data = staged_bytes(path)
        except Exception:
            continue
        if len(data) > MAX_BYTES:
            bad.append(f"over 5 MB ({len(data)} bytes): {path}")
            continue
        text = data.decode("utf-8", errors="ignore")
        for pattern in KEY_PATTERNS:
            if pattern.search(text):
                bad.append(f"key-like content ({pattern.pattern[:40]}): {path}")
                break
    if bad:
        for item in bad:
            print(f"forbidden_files: REFUSED {item}", file=sys.stderr)
        return 1
    print(f"forbidden_files: ok ({len(staged_paths())} staged file(s) checked)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
