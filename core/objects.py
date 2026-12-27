from __future__ import annotations

import json
import re
import shutil
import uuid
from pathlib import Path
from typing import Any


IMAGE_EXTENSIONS = {".png", ".bmp", ".gif"}
AUDIO_EXTENSIONS = {".wav", ".mp3", ".ogg"}

ASSET_DIRECTORIES = {
    "Sprite": "sprites",
    "Background": "backgrounds",
    "Sound": "sounds",
}

OBJECT_VERSION = 1


def safe_name(value: str) -> str:
    value = value.strip()
    value = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", value)
    value = value.rstrip(". ")
    return value or "NewObject"


def read_json(path: Path, default: Any = None) -> Any:
    if not path.exists():
        return default

    with path.open("r", encoding="utf-8") as file:
        return json.load(file)


def write_json(path: Path, data: Any) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)

    temporary = path.with_suffix(path.suffix + ".tmp")

    with temporary.open("w", encoding="utf-8") as file:
        json.dump(data, file, indent=4, ensure_ascii=False)

    temporary.replace(path)


class SaoProject:
    def __init__(self, project_file: str | Path):
        self.project_file = Path(project_file).resolve()

        if self.project_file.is_dir():
            candidates = list(self.project_file.glob("*.svproj"))
            if candidates:
                self.project_file = candidates[0]
            else:
                raise FileNotFoundError(
                    "No .svproj project file was found in this folder."
                )

        if not self.project_file.exists():
            raise FileNotFoundError(
                f"Project file does not exist: {self.project_file}"
            )

        self.root = self.project_file.parent
        self.data = read_json(self.project_file, {})

        if not isinstance(self.data, dict):
            raise ValueError("The project file must contain a JSON object.")

        self.name = self.data.get("name", self.root.name)

        self.ensure_structure()

    def ensure_structure(self) -> None:
        for directory in (
            "assets/sprites",
            "assets/backgrounds",
            "assets/sounds",
            "objects",
            "scenes",
            "export",
        ):
            (self.root / directory).mkdir(
                parents=True,
                exist_ok=True,
            )

    def save(self) -> None:
        write_json(self.project_file, self.data)

    def asset_directory(self, asset_type: str) -> Path:
        if asset_type not in ASSET_DIRECTORIES:
            raise ValueError("Unsupported asset type.")

        return self.root / "assets" / ASSET_DIRECTORIES[asset_type]

    def object_directory(self) -> Path:
        return self.root / "objects"

    def relative_path(self, path: Path) -> str:
        return path.resolve().relative_to(self.root).as_posix()

    def resolve_path(self, relative_path: str) -> Path:
        candidate = (self.root / relative_path).resolve()

        try:
            candidate.relative_to(self.root)
        except ValueError:
            raise ValueError("Resource path escapes the project directory.")

        return candidate

    def list_assets(self, asset_type: str) -> list[Path]:
        directory = self.asset_directory(asset_type)

        if asset_type in ("Sprite", "Background"):
            extensions = IMAGE_EXTENSIONS
        else:
            extensions = AUDIO_EXTENSIONS

        return sorted(
            (
                path for path in directory.iterdir()
                if path.is_file()
                and path.suffix.lower() in extensions
            ),
            key=lambda path: path.name.lower(),
        )

    def import_asset(
        self,
        source: str | Path,
        asset_type: str,
    ) -> Path:
        source = Path(source).resolve()

        if not source.is_file():
            raise FileNotFoundError(source)

        if asset_type in ("Sprite", "Background"):
            allowed = IMAGE_EXTENSIONS
        elif asset_type == "Sound":
            allowed = AUDIO_EXTENSIONS
        else:
            raise ValueError("Unsupported asset type.")

        if source.suffix.lower() not in allowed:
            raise ValueError(
                f"{source.suffix} is not supported for {asset_type} assets."
            )

        destination_directory = self.asset_directory(asset_type)
        destination_directory.mkdir(parents=True, exist_ok=True)

        destination = destination_directory / source.name

        if source.resolve() == destination.resolve():
            return destination

        if destination.exists():
            stem = source.stem
            suffix = source.suffix
            counter = 2

            while destination.exists():
                destination = destination_directory / (
                    f"{stem}_{counter}{suffix}"
                )
                counter += 1

        shutil.copy2(source, destination)
        return destination

    def create_object(
        self,
        name: str,
        sprite: str = "",
    ) -> Path:
        name = safe_name(name)
        directory = self.object_directory()
        directory.mkdir(parents=True, exist_ok=True)

        destination = directory / f"{name}.svo"

        if destination.exists():
            raise FileExistsError(
                f"An object named '{name}' already exists."
            )

        data = {
            "format": "sao-visual-object",
            "format_version": OBJECT_VERSION,
            "id": str(uuid.uuid4()),
            "name": name,
            "sprite": sprite,
            "properties": {
                "visible": True,
                "solid": False,
                "collision_enabled": False,
                "collision_shape": "rectangle",
                "width": 20,
                "height": 20,
                "origin_x": 0,
                "origin_y": 0,
                "depth": 0,
            },
            "custom_properties": {},
            "scripts": [],
        }

        write_json(destination, data)
        return destination

    def load_object(self, path: str | Path) -> dict:
        path = Path(path).resolve()

        try:
            path.relative_to(self.object_directory().resolve())
        except ValueError:
            raise ValueError("Object file is outside the project objects folder.")

        data = read_json(path)

        if not isinstance(data, dict):
            raise ValueError("Invalid object definition.")

        if data.get("format") != "sao-visual-object":
            raise ValueError("This is not a Sao Visual object file.")

        data.setdefault("format_version", OBJECT_VERSION)
        data.setdefault("id", str(uuid.uuid4()))
        data.setdefault("name", path.stem)
        data.setdefault("sprite", "")
        data.setdefault("properties", {})
        data.setdefault("custom_properties", {})
        data.setdefault("scripts", [])

        defaults = {
            "visible": True,
            "solid": False,
            "collision_enabled": False,
            "collision_shape": "rectangle",
            "width": 20,
            "height": 20,
            "origin_x": 0,
            "origin_y": 0,
            "depth": 0,
        }

        for key, value in defaults.items():
            data["properties"].setdefault(key, value)

        return data

    def save_object(self, path: str | Path, data: dict) -> None:
        path = Path(path).resolve()

        try:
            path.relative_to(self.object_directory().resolve())
        except ValueError:
            raise ValueError("Object file is outside the project objects folder.")

        if data.get("format") != "sao-visual-object":
            raise ValueError("Invalid object format.")

        write_json(path, data)

    def rename_object(
        self,
        old_path: str | Path,
        new_name: str,
    ) -> Path:
        old_path = Path(old_path).resolve()
        new_name = safe_name(new_name)
        new_path = old_path.parent / f"{new_name}.svo"

        if new_path.exists() and new_path != old_path:
            raise FileExistsError(
                f"An object named '{new_name}' already exists."
            )

        data = self.load_object(old_path)
        data["name"] = new_name

        if new_path != old_path:
            old_path.unlink()

        self.save_object(new_path, data)
        return new_path

    def list_objects(self) -> list[Path]:
        directory = self.object_directory()

        return sorted(
            directory.glob("*.svo"),
            key=lambda path: path.name.lower(),
        )

    def delete_object(self, path: str | Path) -> None:
        path = Path(path).resolve()

        try:
            path.relative_to(self.object_directory().resolve())
        except ValueError:
            raise ValueError("Object file is outside the project objects folder.")

        if path.exists():
            path.unlink()

    def validate(self) -> list[str]:
        errors = []

        if not self.project_file.exists():
            errors.append("Project file is missing.")

        for asset_type in ASSET_DIRECTORIES:
            for asset in self.list_assets(asset_type):
                if asset.stat().st_size == 0:
                    errors.append(
                        f"Empty asset file: {self.relative_path(asset)}"
                    )

        for object_path in self.list_objects():
            try:
                data = self.load_object(object_path)
                sprite = data.get("sprite", "")

                if sprite:
                    sprite_path = self.resolve_path(sprite)

                    if not sprite_path.is_file():
                        errors.append(
                            f"{object_path.name}: missing sprite '{sprite}'."
                        )

                properties = data.get("properties", {})

                if int(properties.get("width", 0)) <= 0:
                    errors.append(
                        f"{object_path.name}: width must be greater than zero."
                    )

                if int(properties.get("height", 0)) <= 0:
                    errors.append(
                        f"{object_path.name}: height must be greater than zero."
                    )

            except Exception as error:
                errors.append(
                    f"{object_path.name}: {error}"
                )

        return errors
