
import shutil
from pathlib import Path

from .config import DEFAULT_CONFIG, load_config, save_config
from .paths import (
    normalize_project_path,
    create_project_directories
)
from .validation import validate_project


class SaoProject:
    def __init__(self, path):
        self.path = Path(path).resolve()
        self.config_path = self.path / "project.json"
        self.config = load_config(self.config_path)

    @classmethod
    def create(cls, path, name):
        path = normalize_project_path(path)

        if path.exists():
            raise FileExistsError("Project directory already exists.")

        path.mkdir(parents=True)

        config = {
            **DEFAULT_CONFIG,
            "game": {
                **DEFAULT_CONFIG["game"],
                "name": name
            },
            "resolution": DEFAULT_CONFIG["resolution"].copy(),
            "settings": DEFAULT_CONFIG["settings"].copy(),
            "export": DEFAULT_CONFIG["export"].copy()
        }

        try:
            create_project_directories(path)
            save_config(path / "project.json", config)
        except Exception:
            shutil.rmtree(path, ignore_errors=True)
            raise

        return cls(path)

    @classmethod
    def open(cls, path):
        path = Path(path).expanduser().resolve()

        valid, errors, _ = validate_project(path)

        if not valid:
            raise ValueError("\n".join(errors))

        return cls(path)

    def save(self):
        save_config(self.config_path, self.config)

    @property
    def name(self):
        return self.config["game"]["name"]

    @property
    def resolution(self):
        data = self.config["resolution"]

        return (
            data["grid_width"] * data["cell_width"],
            data["grid_height"] * data["cell_height"]
        )

    def set_game_info(self, name=None, description=None,
                      author=None, version=None):
        values = {
            "name": name,
            "description": description,
            "author": author,
            "version": version
        }

        for key, value in values.items():
            if value is not None:
                self.config["game"][key] = value

    def set_resolution(self, width, height):
        if width <= 0 or height <= 0:
            raise ValueError("Grid dimensions must be positive.")

        self.config["resolution"]["grid_width"] = width
        self.config["resolution"]["grid_height"] = height

    def set_steps_per_second(self, steps):
        if steps <= 0:
            raise ValueError("Steps per second must be positive.")

        self.config["settings"]["steps_per_second"] = steps

    def set_export_target(self, target):
        self.config["export"]["target"] = target
