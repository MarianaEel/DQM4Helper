"""Fetch public GameWith DQM4 catalogue facts for the offline trait audit."""
import argparse
import concurrent.futures
import datetime
import html
import json
from pathlib import Path
import re
import threading
import time
import unicodedata

import requests


BASE = "https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters"
ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "build/trait-audit"
local = threading.local()
lock = threading.Lock()
next_request = 0.0


def fetch(url):
    global next_request
    if not hasattr(local, "session"):
        local.session = requests.Session()
    for attempt in range(4):
        with lock:
            time.sleep(max(0, next_request - time.monotonic()))
            next_request = time.monotonic() + 0.33
        try:
            r = local.session.get(url, timeout=(10, 30))
            if r.status_code in (429, 503):
                with lock:
                    next_request = max(next_request, time.monotonic() + int(r.headers.get("Retry-After", "30")))
            r.raise_for_status()
            return r.content.decode("utf-8")
        except requests.RequestException as e:
            if attempt == 3 or (e.response is not None and e.response.status_code in (403, 404)):
                raise
            time.sleep(2 ** attempt)


def norm(s):
    return unicodedata.normalize("NFKC", html.unescape(s).strip())


def parse_page(s, num, ident, name):
    # Parse the visible profile, excluding the synthesis tree and related monsters.
    stats = s.split('id="stats"', 1)[1].split('id="traits"', 1)[0]
    icon = re.search(r'icons/monsters/(\d+)\.webp', stats)[1]
    number = re.search(r'No\.(\d+)</', stats)[1]
    title, initial, listing = re.search(
        r'<h3 [^>]*id="traits"[^>]*>([^<]+)的特性（初始体型：([SL])）</h3><ul[^>]*>(.*?)</ul>',
        s, re.S).groups()
    if (icon, number, norm(title)) != (ident, num, norm(name)):
        raise ValueError((icon, number, title, ident, num, name))
    traits = []
    for row in re.findall(r'<li\b[^>]*>(.*?)</li>', listing, re.S):
        label, size, level = re.search(
            r'/traits/[^"]+">([^<]+)</a><span[^>]*>(S体型|L体型追加)</span><span[^>]*>Lv(\d+)</span>',
            row).groups()
        traits.append([html.unescape(label), size, int(level)])
    if not traits:
        raise ValueError("empty traits")
    return initial, traits


def collect(entry, refresh):
    num, slug, name, ident = entry
    name = html.unescape(name)
    path = CACHE / (num + ".json")
    url = BASE + "/" + slug
    if not refresh and path.exists():
        old = json.loads(path.read_text("utf-8"))
        if (old["id"], old["name"], old["url"], old["number"]) == (ident, name, url, num):
            return
    s = fetch(url)
    initial, traits = parse_page(s, num, ident, name)
    row = dict(number=num, id=ident, name=name, url=url, initial=initial, traits=traits,
               utc=datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"))
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(row, ensure_ascii=False), encoding="utf-8")
    tmp.replace(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--refresh", action="store_true", help="download all profiles again")
    args = parser.parse_args()
    CACHE.mkdir(parents=True, exist_ok=True)
    index = CACHE / "index.html"
    if args.refresh or not index.exists():
        index.write_text(fetch(BASE), encoding="utf-8")
    entries = re.findall(r'No\.(\d{3})</small><a href="[^"]+/monsters/([\w-]+)">([^<]+)</a>.*?icons/monsters/(\d+)\.webp',
                         index.read_text("utf-8"))
    if len(entries) != 580 or any(len({row[k] for row in entries}) != 580 for k in (0, 1, 3)):
        raise ValueError("Unexpected catalogue size or duplicate number, slug or ID")
    errors = 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        tasks = {pool.submit(collect, row, args.refresh): row for row in entries}
        for i, future in enumerate(concurrent.futures.as_completed(tasks), 1):
            try:
                future.result()
            except Exception as exc:
                errors += 1
                print(tasks[future], repr(exc), flush=True)
            if i % 25 == 0 or i == len(tasks):
                print(f"{i}/{len(tasks)} complete, {errors} errors", flush=True)
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
