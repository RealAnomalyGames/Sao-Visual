
import json
from pathlib import Path

DEFAULT_CONFIG = {
    "game": {
        "name": "Untitled Game",
        "description": "",
        "author": "",
        "version": "1.0.0"
    },
    "resolution": {
        "grid_width": 20,
        "grid_height": 16,
        "cell_width": 20,
        "cell_height": 20
    },
    "settings": {
        "steps_per_second": 10
    },
    "export": {
        "target": "windows-x64-modern"
    }
}


def save_config(path, config):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)

    with path.open("w", encoding="utf-8") as file:
        json.dump(config, file, indent=4)


def load_config(path):
    with Path(path).open("r", encoding="utf-8") as file:
        return json.load(file)
