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
FILES = """
原野手记.exe README.md LICENSE API.md CONTRIBUTING.md 原野测试说明.md 小徽章调研.md
检查环境.cmd 开始原野测试.cmd 离线图鉴.cmd 移除测试模块.cmd 跨进程验证.cmd
data/LICENSE.txt data/SOURCES.md data/locations.tsv data/recipes.tsv
data/species.tsv data/stats.tsv data/traits.tsv data/skills.tsv data/talents.tsv data/wiki.tsv data/meadow.png
provider/TestSession.ps1 third_party/flat/LICENSE
build/DQM4-Check.exe build/DQM4-Feed.exe build/DQM4-Overlay.exe
build/field/winhttp.dll build/field/LICENSE build/field/THIRD_PARTY_LICENSES.txt
""".split()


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
