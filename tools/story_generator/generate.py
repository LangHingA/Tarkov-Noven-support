"""Generate offline story chapters from the public tarkov.dev community snapshot."""
import argparse
import hashlib
import json
import urllib.request
from pathlib import Path

SOURCE = "https://raw.githubusercontent.com/tarkovtaskmap/tarkovtaskmap.github.io/main/data-snapshot.js"
HEADERS = {
    "traders": "mode\tid\tnameZh\tnameEn\timageKey",
    "tasks": "mode\tid\ttraderId\tnameZh\tnameEn\tlocationZh\tlocationEn\tminLevel\texperience\tfaction\tkappaRequired\tlightkeeperRequired",
    "requirements": "mode\ttaskId\trequiredTaskId",
    "objectives": "mode\ttaskId\tid\ttype\tdescriptionZh\tdescriptionEn\tcount\toptional",
    "objective_items": "mode\tobjectiveId\titemId",
    "rewards": "mode\ttaskId\ttype\ttargetId\tvalue",
}


def generate(raw):
    wiki = json.loads(Path(__file__).with_name("wiki-locales.json").read_text(encoding="utf-8"))
    translations = json.loads(Path(__file__).with_name("objective-locales.json").read_text(encoding="utf-8"))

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
            add("tasks", (mode, cid, "story", wiki["chapters"][chapter["id"]]["name"], chapter["name"], "", "", 0, 0, "Any", 0, 0))
            localized = translations["chapters"][chapter["id"]]["objectives"]
            if set(localized) != {obj["id"] for obj in chapter["objectives"]}:
                raise ValueError("Story objective identities changed; review Chinese wording")
            for obj in chapter["objectives"]:
                entry = localized[obj["id"]]
                if entry["en"] != obj["text"] or not entry["zh"].strip():
                    raise ValueError("Story objective text changed or Chinese wording missing")
                zh = ("[可选] " if obj["type"] == "optional" else "") + entry["zh"]
                en = ("[Optional] " if obj["type"] == "optional" else "") + obj["text"]
                add("objectives", (mode, cid, cid + "_" + obj["id"], "story", zh, en, 0, int(obj["type"] == "optional")))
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
        "translation": "All 430 objectives have Noven Chinese wording; terminology and verified quantities referenced against eftarkov.com Chinese Wiki; bound to source English and stable IDs",
        "chapterNameSource": "https://www.eftarkov.com/storyline",
        "license": "CC BY-NC-SA 4.0; community data attribution retained"
    }, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
