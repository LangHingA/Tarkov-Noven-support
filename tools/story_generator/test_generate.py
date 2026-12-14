import importlib.util
import json
import re
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("story_generate", Path(__file__).with_name("generate.py"))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class StoryGenerationTests(unittest.TestCase):
    def test_deterministic_catalog_and_references(self):
        raw = Path(__file__).with_name("source.json").read_bytes()
        a = module.generate(raw)
        self.assertEqual(a, module.generate(raw))
        for name, content in a.items():
            self.assertEqual(content, (Path(__file__).parents[2] / "assets/data/story" / name).read_text(encoding="utf-8"))
        tasks = [line.split("\t") for line in a["task_tasks.tsv"].splitlines()[1:]]
        self.assertEqual(len(tasks), 20)
        names = {r[1]: r[3] for r in tasks}
        self.assertEqual(names["story-tour"], "塔科夫之旅")
        self.assertEqual(names["story-falling-skies"], "陨落星辰")
        self.assertEqual(names["story-the-ticket"], "门票")
        self.assertEqual(names["story-batya"], "Batya")
        self.assertEqual(names["story-boreas"], "Boreas")
        keys = {(r[0], r[1]) for r in tasks}
        objectives = [line.split("\t") for line in a["task_objectives.tsv"].splitlines()[1:]]
        self.assertEqual(len(objectives), 860)
        self.assertTrue(all((r[0], r[1]) in keys for r in objectives))
        for row in objectives:
            self.assertRegex(row[4], r"[一-鿿]", "every objective has Chinese wording")
            self.assertEqual(row[4].startswith("[可选] "), row[7] == "1")
            for number in re.findall(r"[0-9]+(?:\.[0-9]+)?", row[5]):
                self.assertIn(number, row[4], "source numbers must survive translation")
        source = json.loads(raw)["data"]["story"]["chapters"]
        expected = {(mode, "story-"+c["id"]+"_"+o["id"]): ("[Optional] " if o["type"]=="optional" else "")+o["text"]
                    for mode in ("regular", "pve") for c in source for o in c["objectives"]}
        self.assertEqual({(r[0], r[2]): r[5] for r in objectives}, expected)

        self.assertEqual(len({(r[0], r[2]) for r in objectives}), 860)
        for line in a["task_requirements.tsv"].splitlines()[1:]:
            mode, task, required = line.split("\t")
            self.assertIn((mode, task), keys)
            self.assertIn((mode, required), keys)


    def test_changed_english_requires_review(self):
        data = json.loads(Path(__file__).with_name("source.json").read_bytes())
        data["data"]["story"]["chapters"][0]["objectives"][0]["text"] += " changed"
        with self.assertRaisesRegex(ValueError, "text changed"):
            module.generate(json.dumps(data).encode())

    def test_changed_identity_requires_review(self):
        data = json.loads(Path(__file__).with_name("source.json").read_bytes())
        data["data"]["story"]["chapters"][0]["objectives"][0]["id"] += "-changed"
        with self.assertRaisesRegex(ValueError, "identities changed"):
            module.generate(json.dumps(data).encode())


if __name__ == "__main__":
    unittest.main()
