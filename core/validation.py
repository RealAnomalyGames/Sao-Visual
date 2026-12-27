import json
from pathlib import Path


def validate_project(project_path):
    root = Path(project_path)
    errors = []
    warnings = []

    if not root.exists() or not root.is_dir():
        return False, ["Project directory does not exist."], []

    config_path = root / "project.json"

    if not config_path.is_file():
        return False, ["Missing project.json."], []

    try:
        with config_path.open("r", encoding="utf-8") as file:
            config = json.load(file)
    except (json.JSONDecodeError, OSError) as exc:
        return False, [f"Invalid project.json: {exc}"], []

    required_sections = [
        "game",
        "resolution",
        "settings",
        "export"
    ]

    for section in required_sections:
        if not isinstance(config.get(section), dict):
            errors.append(f"Missing or invalid section: {section}")

    if errors:
        return False, errors, warnings

    game = config["game"]
    resolution = config["resolution"]
    settings = config["settings"]

    if not game.get("name"):
        errors.append("Game name cannot be empty.")

    for key in ("grid_width", "grid_height",
                "cell_width", "cell_height"):
        value = resolution.get(key)

        if not isinstance(value, int) or isinstance(value, bool) or value <= 0:
            errors.append(f"Invalid resolution setting: {key}")

    steps = settings.get("steps_per_second")

    if not isinstance(steps, int) or isinstance(steps, bool) or steps <= 0:
        errors.append("Steps per second must be a positive integer.")

    for directory in (
        "assets/sprites",
        "assets/backgrounds",
        "assets/sounds",
        "objects",
        "scenes",
        "export"
    ):
        if not (root / directory).is_dir():
            warnings.append(f"Missing directory: {directory}")

    return len(errors) == 0, errors, warnings
