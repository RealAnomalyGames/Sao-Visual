from pathlib import Path

PROJECT_EXTENSION = ".svproj"

PROJECT_DIRECTORIES = [
    "assets/sprites",
    "assets/backgrounds",
    "assets/sounds",
    "objects",
    "scenes",
    "export"
]


def normalize_project_path(path):
    path = Path(path).expanduser().resolve()

    if path.suffix.lower() != PROJECT_EXTENSION:
        path = path.with_name(path.name + PROJECT_EXTENSION)

    return path


def create_project_directories(path):
    for directory in PROJECT_DIRECTORIES:
        (Path(path) / directory).mkdir(parents=True, exist_ok=True)
