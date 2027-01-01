"""Offline, species-by-species check of DQM4 trait assignments.

Run tools/fetch_traits.py then pass --export NEW.tsv to check a fresh capture.
Without arguments the checked-in reference is used, with no network access.
"""
import argparse
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import re
import unicodedata


ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / "docs/trait-reference.tsv"
JAPANESE = ROOT / "docs/trait-reference-ja.tsv"
HEADER = ["图鉴号", "资料ID", "名称", "初始体型", "详情页", "采集时间UTC"] + [
    f"特性{i}" for i in range(1, 7)
]
SIZES = {"S体型": "S", "L体型追加": "L"}


def norm(value):
    return unicodedata.normalize("NFKC", value).strip()


def export(path):
    # Never derive a reference field from the local tables or slot positions.
    rows = []
    for i in range(1, 581):
        number = f"{i:03d}"
        page = json.loads((ROOT / f"build/trait-audit/{number}.json").read_text("utf-8"))
        if page["number"] != number or len(page["traits"]) != 6:
            raise ValueError(f"Invalid or incomplete source page {number}")
        rows.append([number, page["id"], page["name"], page["initial"], page["url"], page["utc"],
                     *(f"{SIZES[size]}:{level}:{name}" for name, size, level in page["traits"])])
    with path.open("x", newline="", encoding="utf-8") as f:
        writer = csv.writer(f, delimiter="\t", lineterminator="\n")
        writer.writerow(HEADER)
        writer.writerows(rows)


def table(name):
    by_id = {}
    with (ROOT / "data" / name).open(encoding="utf-8") as f:
        for ident, *fields in csv.reader(f, delimiter="\t"):
            if ident in by_id:
                raise ValueError(f"{name} duplicate {ident}")
            by_id[ident] = fields
    return by_id


def check(path):
    species, locations, stats = map(table, ("species.tsv", "locations.tsv", "stats.tsv"))
    if not (species.keys() == locations.keys() == stats.keys() and len(species) == 580):
        raise ValueError("Inconsistent local species IDs")
    code = (ROOT / "src/bestiary.hpp").read_text("utf-8")
    levels = re.search(r"traitLevel\[6\]\s*=\s*\{([^}]+)\}", code)
    if not levels:
        raise ValueError("Review the current trait level mapping before running this audit")
    levels = list(map(int, levels[1].split(",")))
    seen, links = set(), set()
    reports = []
    with path.open(encoding="utf-8") as f:
        reader = csv.reader(f, delimiter="\t")
        if next(reader) != HEADER:
            raise ValueError("Unexpected reference columns")
        for i, row in enumerate(reader, 1):
            number, ident, name, initial, url, at, *cells = row
            if (number != f"{i:03d}" or ident in seen or ident not in species or url in links
                    or initial not in ("S", "L") or len(cells) != 6 or len(stats[ident]) != 12):
                raise ValueError(f"Invalid record {row}")
            seen.add(ident)
            links.add(url)
            if locations[ident][0] != number or norm(species[ident][0]) != norm(name):
                raise ValueError(f"Identity mismatch {number} {ident} {name}")
            ref = []
            for cell in cells:
                size, level, label = cell.split(":", 2)
                if size not in ("S", "L") or not label or not int(level):
                    raise ValueError(f"{number} {cell}")
                ref.append((size, int(level), norm(label)))
            actual = list(zip("SSSLLL", levels, stats[ident][6:], strict=True))
            missing, extra = Counter(ref) - Counter(actual), Counter(actual) - Counter(ref)
            status = "差异" if missing or extra else "一致" if actual == ref else "仅顺序不同"
            reports.append(dict(number=number, id=ident, name=name, initial=initial, url=url,
                                utc=at, reference=ref, local=actual, status=status,
                                missing=list(missing.elements()), extra=list(extra.elements())))
    if seen != species.keys():
        raise ValueError(f"Missing IDs: {species.keys() - seen}")
    return reports


def crosscheck(reports, path=JAPANESE):
    """Validate Japanese conditions without inferring a level from the local slot."""
    conditions = {"最初から": ("S", 1), "Lサイズ": ("L", 1), "Lv20": ("S", 20),
                  "Lv40": ("S", 40), "Lv60（Lサイズ）": ("L", 60)}
    grouped = defaultdict(list)
    with path.open(encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            cond = r["condition"]
            if cond in conditions:
                requirement = conditions[cond]
            else:
                scope, level = cond.split(" Lv")
                requirement = ({"通常": "S", "Lサイズで追加": "L"}[scope], int(level))
            if requirement != (r["size"], int(r["level"])):
                raise ValueError(f"Japanese condition mismatch: {r}")
            grouped[r["no"]].append(r)
    if grouped.keys() != {r["number"] for r in reports}:
        raise ValueError("Japanese coverage mismatch")
    for report in reports:
        rows = grouped[report["number"]]
        if (len(rows) != 6 or len({(r["mn"], r["jp"]) for r in rows}) != 1
                or {r["initial"] for r in rows} != {report["initial"]}):
            raise ValueError(f"Inconsistent Japanese profile: {report['number']}")
        expected = Counter((r["size"], int(r["level"]), norm(r["trait"])) for r in rows)
        local = Counter(report["local"])
        report["jp_missing"] = list((expected - local).elements())
        report["jp_extra"] = list((local - expected).elements())
    return grouped


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--export", type=Path, help="write fresh results to a new reference file")
    parser.add_argument("--reference", type=Path, default=REFERENCE)
    args = parser.parse_args()
    if args.export:
        export(args.export)
    reports = check(args.export or args.reference)
    crosscheck(reports)
    issues = [r for r in reports if r["status"] == "差异"]
    for r in issues:
        print(r["number"], r["name"], "reference only", r["missing"], "local only", r["extra"])
    print("Initial sizes", dict(Counter(r["initial"] for r in reports)))
    print("Species", dict(Counter(r["status"] for r in reports)))
    print("Reference slots", dict(Counter((s, l) for r in reports for s, l, _ in r["reference"])))
    jp_issues = [r for r in reports if r["jp_missing"] or r["jp_extra"]]
    for r in jp_issues:
        print(r["number"], r["name"], "JA only", r["jp_missing"], "local only", r["jp_extra"])
    print("Matched slots (GameWith)", sum(6 - len(r["missing"]) for r in reports))
    print("Matched slots (JA)", sum(6 - len(r["jp_missing"]) for r in reports))
    return int(bool(issues or jp_issues))


if __name__ == "__main__":
    raise SystemExit(main())
