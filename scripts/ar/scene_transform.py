import copy
import json
from pathlib import Path


def wrap_scene(input_path, output_path, scale=1.0, translate=(0.0, 0.0, 0.0), rotate_y=0.0):
    scene = json.loads(Path(input_path).read_text())
    original_groups = scene.get("groups", [])
    transformed_group = {
        "translate": list(translate),
        "rotate": [0.0, 1.0, 0.0, rotate_y],
        "scale": [scale, scale, scale],
        "groups": original_groups,
    }
    scene["groups"] = [transformed_group]
    Path(output_path).write_text(json.dumps(scene, indent=2) + "\n")
