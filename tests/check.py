"""Run at the repository root, with Python 3.9+ and a C11 compiler."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
files = re.findall(r'"([^"]+\.c)"', (root / 'BUILD.gn').read_text(encoding='utf8'))
if not files or any(not (root / file).is_file() for file in files):
    raise SystemExit('Missing local GN source')
print(f'PASS  GN     {len(files)} source paths exist', flush=True)
with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / 'check.exe'
    subprocess.run([os.getenv('CC', 'gcc'), '-std=c11', '-Wall', '-Wextra',
                    '-Werror', '-pedantic', 'tests/test_logic.c',
                    'mqtt_client/command.c', '-o', str(exe)], cwd=root, check=True)
    subprocess.run([str(exe)], check=True)
