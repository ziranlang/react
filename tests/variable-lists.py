#!/usr/bin/env python3
"""Run actual mounted list implementations with private display and storage."""
import os
from pathlib import Path
import select
import signal
import subprocess
import tempfile

MODULE = Path(__file__).resolve().parents[1]
SDK = MODULE.parents[1]


def stop(process):
    if process is not None:
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()


def main():
    with tempfile.TemporaryDirectory(prefix="react-variable-lists-") as folder:
        scratch = Path(folder)
        env = {key: os.environ[key] for key in ("PATH", "LANG", "LC_ALL", "LD_LIBRARY_PATH") if key in os.environ}
        env.update(ZIRAN_ROOT=str(SDK), SQLITE_HOME=str(Path.home() / ".local/sqlite3"),
                   HARMONY_DESKTOP_RECOVERY="0", GDK_BACKEND="x11", MAKEFLAGS="-j2")
        env["PKG_CONFIG_PATH"] = subprocess.check_output(
            ["sh", str(SDK / "tools/native-env"), "--print-pkg-config-path"],
            env={**env, "HOME": str(Path.home())}, text=True)
        for key in ("HOME", "XDG_DATA_HOME", "XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_STATE_HOME", "XDG_RUNTIME_DIR"):
            path = scratch / key.lower()
            path.mkdir(mode=0o700)
            env[key] = str(path)
        server = process = None
        try:
            server = subprocess.Popen(["Xvfb", "-displayfd", "1", "-screen", "0", "800x600x24", "-nolisten", "tcp"],
                                      env=env, stdout=subprocess.PIPE, start_new_session=True)
            if not select.select([server.stdout], [], [], 8)[0]:
                raise RuntimeError("Private display did not start")
            display = server.stdout.readline().decode().strip()
            if not display.isdigit() or display == "0":
                raise RuntimeError("Invalid private display")
            env["DISPLAY"] = ":" + display
            lifecycle = scratch / "lifecycle.ts"
            lifecycle.write_text('import { probe } from "' + str(MODULE / "tests/list-lifecycle.tsx") + '";\n'
                                 'probe();\n'
                                 'console.log("list lifecycle pass");\n')
            for source in (MODULE / "tests/variable-list-layout.ts", MODULE / "tests/variable-lists.tsx", lifecycle):
                process = subprocess.Popen([str(SDK / "ziran"), "run", str(source)],
                                           cwd=MODULE, env=env, start_new_session=True)
                try:
                    if process.wait(timeout=180):
                        raise RuntimeError(str(source) + " failed")
                finally:
                    stop(process)
                    process = None
        finally:
            stop(process)
            stop(server)


if __name__ == "__main__":
    main()
