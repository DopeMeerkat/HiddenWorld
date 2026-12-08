import copy
import json
from pathlib import Path


def _resolve_material_paths(value, basepath):
    if isinstance(value, list):
        for item in value:
            _resolve_material_paths(item, basepath)
    elif isinstance(value, dict):
        for key, item in value.items():
            if key in ("textureFile", "bumpMapFile") and isinstance(item, str):
                path = Path(item)
                if not path.is_absolute():
                    value[key] = str((basepath / path).resolve())
            else:
                _resolve_material_paths(item, basepath)


def wrap_scene(input_path, output_path, scale=1.0, translate=(0.0, 0.0, 0.0), rotate_y=0.0):
    input_path = Path(input_path).resolve()
    scene = json.loads(input_path.read_text())
    # The C++ scene reader resolves material paths relative to the scene's grandparent.
    # Generated AR scenes live in a debug directory, so preserve the original assets
    # by making texture and normal-map paths absolute before writing the wrapper.
    _resolve_material_paths(scene, input_path.parent.parent)
    original_groups = scene.get("groups", [])
    transformed_group = {
        "translate": list(translate),
        "rotate": [0.0, 1.0, 0.0, rotate_y],
        "scale": [scale, scale, scale],
        "groups": original_groups,
    }
    scene["groups"] = [transformed_group]
    Path(output_path).write_text(json.dumps(scene, indent=2) + "\n")
