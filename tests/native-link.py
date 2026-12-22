"""Build React Native programs as native Linux programs, with and without a window."""
import os
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sdk = Path(os.environ.get('ZIRAN_ROOT', root.parents[1]))


def build(source, output):
    subprocess.run([sdk / 'build/ziran-compile', 'build', source, '--target', 'native',
                    '-o', output], cwd=root, check=True)


with tempfile.TemporaryDirectory(prefix='react-link-') as directory:
    program = Path(directory) / 'program'
    build('tests/native-link.ts', program)
    result = subprocess.run([program], text=True, capture_output=True, timeout=60)
    if result.returncode or 'PASS React Native without a window' not in result.stdout:
        raise SystemExit(result.stdout + result.stderr)
    build('tests/components.tsx', Path(directory) / 'window')
print('PASS React Native links as a native program')
