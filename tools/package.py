"""Package a clean Windows build. Never recurse into the working build/ or data/."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import os
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FILES = (ROOT / 'tools/package-files.txt').read_text(encoding='utf-8').splitlines()


def package(version):
    if not re.fullmatch(r'v\d+\.\d+\.\d+(?:-[a-zA-Z0-9.-]+)?', version):
        raise ValueError('Expected vX.Y.Z or vX.Y.Z-preview.N')
    if (ROOT / 'data/home').exists():
        raise RuntimeError('Package only from a clean build without local artwork.')
    content = {name: (ROOT / name).read_bytes() for name in FILES}
    if any(not data for data in content.values()):
        raise ValueError('Empty release input')
    if any(('home.' + name).encode() in content['原野手记.exe']
           for name in ['library_hero.jpg','logo.png','3.png','29.png','7.png','10.png']):
        raise ValueError('Local artwork embedded in launcher')
    if 'wiki_icons.py'.encode('utf-16le') in content['build/DQM4-Overlay.exe']:
        raise ValueError('Rebuild with DQM4_PUBLIC_BUILD=1 for local-only portraits')
    module = sha256(content['build/field/winhttp.dll']).hexdigest().upper()
    script = 'provider/TestSession.ps1'
    source = content[script].decode('utf-8-sig')
    source, n = re.subn(r"(?m)^\$digest='[A-F0-9]{64}'", f"$digest='{module}'", source)
    if n != 1:
        raise ValueError('Expected one module digest')
    content[script] = source.encode('utf-8-sig')
    out = ROOT / 'dist'
    out.mkdir(exist_ok=True)
    filename = f'DQM4Helper-{version}-win-x64.zip'
    with TemporaryDirectory(dir=out) as folder:
        archive = Path(folder) / filename
        with ZipFile(archive, 'w', compression=ZIP_DEFLATED, compresslevel=8) as z:
            for name, data in content.items():
                z.writestr(name, data)
        with ZipFile(archive) as z:
            if z.namelist() != FILES or any(z.read(k) != v for k, v in content.items()):
                raise ValueError('Archive verification failed')
            z.extractall(folder)
        # As in Launcher.cs, let Windows PowerShell discover its own modules
        # even when launched from a PowerShell 7 build step.
        env = {k: v for k, v in os.environ.items() if k.upper() != 'PSMODULEPATH'}
        subprocess.run(['powershell.exe', '-NoLogo', '-NoProfile', '-NonInteractive',
                        '-File', script, '-Mode', 'Test'], cwd=folder, env=env, check=True, timeout=90)
        digest = sha256(archive.read_bytes()).hexdigest()
        archive.replace(out / filename)
    (out / (filename+'.sha256')).write_bytes(f'{digest}  {filename}\n'.encode('ascii'))
    print(f'{filename} ({len(FILES)} files) SHA256 {digest}')


if __name__ == '__main__':
    package(sys.argv[1])
