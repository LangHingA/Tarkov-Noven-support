"""Generate offline story chapters from the public tarkov.dev community snapshot."""
import argparse
import hashlib
import json
import urllib.request
from pathlib import Path

SOURCE = "https://raw.githubusercontent.com/tarkovtaskmap/tarkovtaskmap.github.io/main/data-snapshot.js"
NAMES = {"tour": "初来乍到", "falling-skies": "天降之灾", "batya": "老爹",
         "the-unheard": "闻所未闻", "blue-fire": "蓝色火焰",
         "they-are-already-here": "他们已经来了", "accidental-witness": "意外目击者",
         "the-labyrinth": "迷宫", "the-ticket": "船票", "boreas": "北风"}
HEADERS = {
    "traders": "mode\tid\tnameZh\tnameEn\timageKey",
    "tasks": "mode\tid\ttraderId\tnameZh\tnameEn\tlocationZh\tlocationEn\tminLevel\texperience\tfaction\tkappaRequired\tlightkeeperRequired",
    "requirements": "mode\ttaskId\trequiredTaskId",
    "objectives": "mode\ttaskId\tid\ttype\tdescriptionZh\tdescriptionEn\tcount\toptional",
    "objective_items": "mode\tobjectiveId\titemId",
    "rewards": "mode\ttaskId\ttype\ttargetId\tvalue",
}


def generate(raw):
    text = raw.decode("utf-8")
    data = json.loads(text[text.index("{"):].strip().rstrip(";"))
    chapters = data["data"]["story"]["chapters"]
    if len(chapters) != 10 or len({c["id"] for c in chapters}) != 10:
        raise ValueError("Invalid story chapters")
    rows = {k: [v] for k, v in HEADERS.items()}
    def add(table, values):
        rows[table].append("\t".join(str(v).replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n") for v in values))
    for mode in ("regular", "pve"):
        add("traders", (mode, "story", "剧情主线", "Story", ""))
        for chapter in chapters:
            cid = "story-" + chapter["id"]
            add("tasks", (mode, cid, "story", NAMES[chapter["id"]], chapter["name"], "", "", 0, 0, "Any", 0, 0))
            for obj in chapter["objectives"]:
                add("objectives", (mode, cid, cid + "_" + obj["id"], "story", "", ("[Optional] " if obj["type"] == "optional" else "") + obj["text"], 0, int(obj["type"] == "optional")))
        for cid, prev in (("falling-skies", "tour"), ("the-ticket", "falling-skies")):
            add("requirements", (mode, "story-" + cid, "story-" + prev))
    return {f"task_{k}.tsv": "\n".join(v) + "\n" for k, v in rows.items()}


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--source", type=Path, default=Path(__file__).with_name("source.json"))
    p.add_argument("--output", type=Path, default=Path("assets/data/story"))
    a = p.parse_args()
    raw = a.source.read_bytes() if a.source else urllib.request.urlopen(SOURCE, timeout=40).read()
    outputs = generate(raw)
    a.output.mkdir(parents=True, exist_ok=True)
    for name, content in outputs.items():
        (a.output / name).write_text(content, encoding="utf-8", newline="\n")
    (a.output / "source.json").write_text(json.dumps({
        "source": SOURCE, "sha256": hashlib.sha256(raw).hexdigest(),
        "upstream": "https://tarkov.dev", "snapshotDate": "2026-12-06",
        "pve": "Shared PvP reference, not independently verified for PvE",
        "translation": "Chapter titles translated by Noven; objective text falls back to English",
        "license": "CC BY-NC-SA 4.0; community data attribution retained"
    }, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
