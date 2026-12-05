import json
import tempfile
import unittest
from pathlib import Path

from scripts.ar.scene_transform import wrap_scene


class SceneTransformTest(unittest.TestCase):
    def test_wrap_preserves_scene_and_adds_root_transform(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "source.json"
            output = Path(directory) / "output.json"
            source.write_text(json.dumps({"groups": [{"primitives": [{"type": "cube"}]}]}))
            wrap_scene(source, output, 0.1, (1.0, 2.0, 3.0), 45.0)
            scene = json.loads(output.read_text())
            self.assertEqual(scene["groups"][0]["scale"], [0.1, 0.1, 0.1])
            self.assertEqual(scene["groups"][0]["translate"], [1.0, 2.0, 3.0])
            self.assertEqual(scene["groups"][0]["groups"][0]["primitives"][0]["type"], "cube")


if __name__ == "__main__":
    unittest.main()
