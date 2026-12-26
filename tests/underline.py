"""Check the Android field drawable and the unmodified Linux fields on private X11."""
import os
from pathlib import Path
import subprocess
import sys
import time

SDK = Path(__file__).resolve().parents[3]


def check(source, android):
    page = subprocess.Popen(['timeout', '15', 'stdbuf', '-oL', './build/ziran-compile', 'run', source],
                            cwd=SDK, stdout=subprocess.PIPE)
    try:
        assert page.stdout.readline() == b'ready\n'
        time.sleep(0.4)
        data = subprocess.check_output(['import', '-window', 'root', '-crop', '200x300+0+0',
                                        '-depth', '8', 'rgb:-'])
        white, yellow = (255, 255, 255), (255, 255, 0)
        red, blue = (255, 0, 0), (0, 0, 255)
        # The first three fields differ only in tint. Their combined height
        # must still place the yellow field at 90, with its bottom at 150.
        stripes = {21: red, 22: red, 141: blue, 142: blue, 171: red, 172: red,
                   201: (255, 33, 33), 231: red, 232: red,
                   261: (127, 255, 127), 262: (127, 255, 127)}
        seen = set()
        for y in range(300):
            for x in range(200):
                i = (200 * y + x) * 3
                pixel = tuple(data[i:i + 3])
                if android:
                    # The focused editor may paint a blinking caret at its text origin.
                    if 210 <= y < 240 and 4 <= x <= 5 and pixel == (0, 0, 0):
                        continue
                    expected = yellow if 90 <= y < 150 else white
                    if y >= 270:
                        expected = (0, 128, 0)
                    if 4 <= x < 196:
                        expected = stripes.get(y, expected)
                    assert pixel == expected, (x, y, pixel, expected)
                else:
                    if x >= 10:
                        seen.add(pixel)
        if not android:
            assert seen == {white, yellow}, seen
    finally:
        page.terminate()
        page.wait(10)


if __name__ == '__main__':
    if '--inside' in sys.argv:
        check('modules/react/tests/underline.tsx', True)
        check('tests/android/underline.tsx', False)
        print('PASS TextInput underline pixels and Linux repro')
    else:
        env = {k: v for k, v in os.environ.items() if k not in (
            'DISPLAY', 'WAYLAND_DISPLAY', 'XAUTHORITY', 'DBUS_SESSION_BUS_ADDRESS')}
        env.update(HARMONY_DESKTOP_RECOVERY='0', ZIRAN_ROOT=str(SDK))
        subprocess.run([SDK / 'tools/private-display', '-s', '-screen 0 411x800x24',
                        sys.executable, __file__, '--inside'], env=env, check=True)
