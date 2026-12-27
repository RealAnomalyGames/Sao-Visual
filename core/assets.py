from pathlib import Path

IMAGE_EXTENSIONS = {".png", ".bmp", ".gif"}
AUDIO_EXTENSIONS = {".wav", ".mp3", ".ogg"}


def classify_asset(path):
    extension = Path(path).suffix.lower()

    if extension in IMAGE_EXTENSIONS:
        return "image"

    if extension in AUDIO_EXTENSIONS:
        return "sound"

    return None


def scan_assets(project_path):
    project_path = Path(project_path)
    assets = {
        "sprites": [],
        "backgrounds": [],
        "sounds": []
    }

    directories = {
        "sprites": project_path / "assets" / "sprites",
        "backgrounds": project_path / "assets" / "backgrounds",
        "sounds": project_path / "assets" / "sounds"
    }

    for category, directory in directories.items():
        if directory.exists():
            for file in directory.rglob("*"):
                if not file.is_file():
                    continue

                kind = classify_asset(file)

                if category == "sounds" and kind == "sound":
                    assets[category].append(str(file))

                elif category != "sounds" and kind == "image":
                    assets[category].append(str(file))

    return assets
