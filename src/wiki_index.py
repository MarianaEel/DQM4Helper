"""Update local image references from public Wiki indexes without mirroring articles."""
from pathlib import Path
from urllib.request import urlopen
import re

ROOT=Path(__file__).resolve().parents[1]
SITE="https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/"
ICON=re.compile(rb'https://assets\.gamewith\.ai/dragon-quest-monsters-the-withered-world/(\d{13}-\d+)/icons/monsters/(\d+)\.webp')
def update():
    ids={int(line.split("\t",1)[0]) for line in (ROOT/"data/species.tsv").read_text("utf8").splitlines()}
    versions={}
    for section in ("synthesis","monsters"):
        try:
            with urlopen(SITE+section,timeout=18) as page:
                matches=ICON.findall(page.read(6000000))
            print(section,len(set(matches)))
            for release,key in matches:
                if int(key) in ids:versions[int(key)]=release.decode("ascii")
        except OSError as exc:
            print(section,exc)
    if len(versions)<550:
        raise SystemExit("Incomplete index. Existing index retained.")
    out=ROOT/"data/wiki.tsv"
    if out.exists():
        for line in out.read_text("ascii").splitlines():
            key,release=line.split()
            if int(key) in ids:versions.setdefault(int(key),release)
    tmp=out.with_suffix(".tmp")
    tmp.write_text("".join(f"{key}\t{versions[key]}\n" for key in sorted(versions)),"ascii")
    tmp.replace(out)
    print("matched",len(versions),"missing",sorted(ids-versions.keys()))
if __name__=="__main__":
    update()
