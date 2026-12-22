#!/usr/bin/env python3
"""Check that StyleSheet.create keeps the types of its styles."""
import os
from pathlib import Path
import subprocess
import tempfile

MODULE = Path(__file__).resolve().parents[1]
SDK = Path(os.environ.get("ZIRAN_ROOT", MODULE.parents[1]))


def check(source):
    return subprocess.run([SDK / "build/ziran-compile", "check", source],
                          env=dict(os.environ, ZIRAN_ROOT=str(SDK)), text=True,
                          capture_output=True)


page = MODULE / "tests/style-types.tsx"
result = check(page)
assert result.returncode == 0, result.stderr
text = page.read_text().replace('"../native.c"', f'"{MODULE}/native.c"')
wrong = text.replace("const padding: number", "const padding: string")
assert wrong != text
with tempfile.TemporaryDirectory(prefix="react-style-types-") as folder:
    source = Path(folder) / "wrong.tsx"
    source.write_text(wrong)
    result = check(source)
assert result.returncode and "TS2322" in result.stderr, result.stderr
print("PASS StyleSheet.create keeps the types of its styles")
