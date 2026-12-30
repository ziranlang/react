#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS
export HARMONY_DESKTOP_RECOVERY=0
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./ziran build modules/react/tests/window-visibility.tsx --target native -o "$work/visibility"
export HOME="$work" XDG_DATA_HOME="$work" XDG_CONFIG_HOME="$work" XDG_RUNTIME_DIR="$work"
xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' unshare -Urn python3 - <<'PY'
from pathlib import Path
import subprocess
import time

log = Path.home() / 'events'
with log.open('w') as output:
    app = subprocess.Popen(['stdbuf', '-oL', Path.home() / 'visibility'], stdout=output)
try:
    window = subprocess.check_output(['xdotool', 'search', '--sync', '--onlyvisible',
                                      '--pid', str(app.pid)], timeout=10).splitlines()[0]
    expected = ['initial active']
    for action, state in [('windowunmap', 'background'), ('windowmap', 'active')] * 2:
        subprocess.run(['xdotool', action, '--sync', window], check=True, timeout=5)
        expected.append(f'change {state} {state}')
        deadline = time.monotonic() + 3
        while log.read_text().splitlines() != expected:
            assert app.poll() is None and time.monotonic() < deadline, log.read_text()
            time.sleep(.02)
    print('PASS X11 AppState transitions and currentState')
finally:
    app.terminate()
    try:
        app.wait(timeout=5)
    except subprocess.TimeoutExpired:
        app.kill()
        app.wait()
PY
