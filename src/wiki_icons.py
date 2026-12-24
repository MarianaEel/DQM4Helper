"""Cache one visible page of public GameWith icons for the local viewer."""
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path
from urllib.request import build_opener, HTTPRedirectHandler, Request
from PIL import Image
import os
import sys
import time
import re

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "build" / "wiki-icons"
REVISIONS = {}
for line in (ROOT/"data/wiki.tsv").read_text("ascii").splitlines():
    key, release = line.split()
    if re.fullmatch(r"[0-9]{13}-[0-9]+", release):
        REVISIONS[int(key)] = release
BASE = "https://assets.gamewith.ai/dragon-quest-monsters-the-withered-world/"
LIMIT = 512 * 1024

class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None

def pixels(data):
    with Image.open(BytesIO(data), formats=["WEBP"]) as image:
        if not (0 < image.width <= 1024 and 0 < image.height <= 1024) or image.is_animated:
            raise ValueError("Unexpected icon dimensions")
        return image.convert("RGBA")

def fetch(key):
    target = CACHE / f"{key}.png"
    temporary = target.with_suffix(f".{os.getpid()}.part")
    try:
        if target.exists() and time.time()-target.stat().st_mtime < 31536000:
            return key, "hit"
        request = Request(BASE + f"{REVISIONS[key]}/icons/monsters/{key}.webp", headers={"Accept":"image/webp"})
        with build_opener(NoRedirect).open(request, timeout=9) as response:
            if response.status != 200 or response.headers.get_content_type() != "image/webp":
                raise ValueError("Not an icon")
            policy = response.headers.get("Cache-Control","").lower()
            if "no-store" in policy or "no-cache" in policy:
                raise ValueError("Cache disabled")
            data = response.read(LIMIT+1)
        if len(data)>LIMIT:
            raise ValueError("Oversized icon")
        image = pixels(data)
        image.save(temporary,format="PNG")
        temporary.replace(target)
        return key, f"{image.width}x{image.height}"
    except Exception as error:
        return key, "error " + str(error)
    finally:
        temporary.unlink(missing_ok=True)

def main(args):
    available = {int(row.split("\t",1)[0]) for row in (ROOT/"data/species.tsv").read_text("utf8").splitlines()}
    valid = available.intersection(REVISIONS)
    bulk = False
    workers = 3
    raw = []
    i = 0
    while i < len(args):
        if args[i] == "--all":
            bulk = True
            workers = 6
        elif args[i] == "--workers" and i + 1 < len(args):
            i += 1
            workers = max(1, min(8, int(args[i])))
        else:
            raw.append(args[i])
        i += 1
    if bulk:
        portraits = ROOT / "data" / "portraits"
        keys = sorted(k for k in valid if not (portraits / f"{k}.png").exists())
    else:
        keys = list(dict.fromkeys(map(int, raw)))
        if not 1 <= len(keys) <= 6 or not set(keys) <= valid:
            return 2
    CACHE.mkdir(parents=True, exist_ok=True)
    failed = 0
    done = 0
    hits = 0
    total = len(keys)
    with ThreadPoolExecutor(max_workers=workers) as pool:
        for key, status in pool.map(fetch, keys):
            done += 1
            if status == "hit":
                hits += 1
            elif status.startswith("error"):
                failed += 1
            if bulk:
                if status != "hit" or done == total or done % 25 == 0:
                    print(f"[{done}/{total}] #{key} {status}", flush=True)
            else:
                print(key, status, flush=True)
    if bulk:
        print(f"Done: {total - failed}/{total} cached ({hits} already local, {failed} failed).", flush=True)
    return int(failed > 0)

if __name__=="__main__":
    sys.exit(main(sys.argv[1:]))
