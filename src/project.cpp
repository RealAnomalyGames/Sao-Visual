#include "project.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QUuid>

static QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

static QString assetDirectory(const QString& type)
{
    if (type == "sprite")
        return "assets/sprites";

    if (type == "background")
        return "assets/backgrounds";

    if (type == "sound")
        return "assets/sounds";

    return {};
}

static bool isSupportedFormat(
    const QString& type,
    const QString& extension
)
{
    const QString ext = extension.toLower();

    if (type == "sprite" || type == "background")
        return ext == "png" || ext == "bmp" || ext == "gif";

    if (type == "sound")
        return ext == "wav" || ext == "mp3" || ext == "ogg";

    return false;
}

Project::Project()
{
    ProjectScene mainScene;
    mainScene.id = newId();
    mainScene.name = "Main";
    scenes.append(mainScene);
}

ProjectScene* Project::findScene(const QString& sceneId)
{
    for (ProjectScene& scene : scenes)
    {
        if (scene.id == sceneId)
            return &scene;
    }

    return nullptr;
}

const ProjectAsset* Project::findAsset(const QString& assetId) const
{
    for (const ProjectAsset& asset : assets)
    {
        if (asset.id == assetId)
            return &asset;
    }

    return nullptr;
}

bool Project::save(const QString& filePath, QString& error) const
{
    QFileInfo info(filePath);
    QDir directory(info.absolutePath());

    if (!directory.exists() && !directory.mkpath("."))
    {
        error = "Could not create the project directory.";
        return false;
    }

    const QStringList directories = {
        "assets/sprites",
        "assets/backgrounds",
        "assets/sounds",
        "scenes"
    };

    for (const QString& path : directories)
    {
        if (!directory.mkpath(path))
        {
            error = "Could not create project directory: " + path;
            return false;
        }
    }

    QJsonObject resolution;
    resolution["width"] = resolutionWidth;
    resolution["height"] = resolutionHeight;
    resolution["grid_size"] = gridSize;

    QJsonArray assetArray;

    for (const ProjectAsset& asset : assets)
    {
        QJsonObject object;
        object["id"] = asset.id;
        object["name"] = asset.name;
        object["type"] = asset.type;
        object["path"] = asset.path;
        object["format"] = asset.format;

        assetArray.append(object);
    }

    QJsonArray sceneArray;

    for (const ProjectScene& scene : scenes)
    {
        QJsonObject sceneObject;
        sceneObject["id"] = scene.id;
        sceneObject["name"] = scene.name;

        QJsonArray spriteArray;

        for (const SceneSpriteInstance& sprite : scene.sprites)
        {
            QJsonObject spriteObject;
            spriteObject["id"] = sprite.id;
            spriteObject["asset_id"] = sprite.assetId;
            spriteObject["x"] = sprite.x;
            spriteObject["y"] = sprite.y;

            spriteArray.append(spriteObject);
        }

        sceneObject["sprites"] = spriteArray;
        sceneArray.append(sceneObject);
    }

    QJsonObject root;
    root["format_version"] = 1;
    root["name"] = name;
    root["description"] = description;
    root["author"] = author;
    root["version"] = version;
    root["resolution"] = resolution;
    root["steps_per_second"] = stepsPerSecond;
    root["assets"] = assetArray;
    root["scenes"] = sceneArray;

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        error = "Could not open the project file for writing:\n"
                + file.errorString();
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));

    if (!file.commit())
    {
        error = "Could not save the project file:\n"
                + file.errorString();
        return false;
    }

    return true;
}

bool Project::load(
    const QString& filePath,
    Project& project,
    QString& error
)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        error = "Could not open the project file:\n"
                + file.errorString();
        return false;
    }

    QJsonParseError parseError;

    QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject())
    {
        error = "Invalid project JSON:\n" + parseError.errorString();
        return false;
    }

    QJsonObject root = document.object();

    if (root["format_version"].toInt(-1) != 1)
    {
        error = "Unsupported or missing project format version.";
        return false;
    }

    if (!root["name"].isString()
        || !root["description"].isString()
        || !root["author"].isString()
        || !root["version"].isString()
        || !root["resolution"].isObject()
        || !root["steps_per_second"].isDouble())
    {
        error = "The project file is missing required properties.";
        return false;
    }

    QJsonObject resolution = root["resolution"].toObject();

    if (!resolution["width"].isDouble()
        || !resolution["height"].isDouble()
        || !resolution["grid_size"].isDouble())
    {
        error = "The project resolution settings are invalid.";
        return false;
    }

    Project loaded;

    loaded.name = root["name"].toString();
    loaded.description = root["description"].toString();
    loaded.author = root["author"].toString();
    loaded.version = root["version"].toString();

    loaded.resolutionWidth = resolution["width"].toInt();
    loaded.resolutionHeight = resolution["height"].toInt();
    loaded.gridSize = resolution["grid_size"].toInt();
    loaded.stepsPerSecond = root["steps_per_second"].toInt();

    if (loaded.name.trimmed().isEmpty()
        || loaded.resolutionWidth <= 0
        || loaded.resolutionHeight <= 0
        || loaded.gridSize <= 0
        || loaded.stepsPerSecond <= 0)
    {
        error = "The project contains invalid property values.";
        return false;
    }

    if (root.contains("assets"))
    {
        if (!root["assets"].isArray())
        {
            error = "The project asset registry is invalid.";
            return false;
        }

        for (const QJsonValue& value : root["assets"].toArray())
        {
            if (!value.isObject())
            {
                error = "An asset entry is invalid.";
                return false;
            }

            QJsonObject object = value.toObject();

            if (!object["id"].isString()
                || !object["name"].isString()
                || !object["type"].isString()
                || !object["path"].isString()
                || !object["format"].isString())
            {
                error = "An asset entry is missing required properties.";
                return false;
            }

            ProjectAsset asset;
            asset.id = object["id"].toString();
            asset.name = object["name"].toString();
            asset.type = object["type"].toString();
            asset.path = object["path"].toString();
            asset.format = object["format"].toString();

            if (asset.id.isEmpty()
                || asset.name.isEmpty()
                || assetDirectory(asset.type).isEmpty())
            {
                error = "An asset entry contains invalid values.";
                return false;
            }

            loaded.assets.append(asset);
        }
    }

    // Scenes are optional for compatibility with M1/M2 projects.
    if (root.contains("scenes"))
    {
        if (!root["scenes"].isArray())
        {
            error = "The project scene registry is invalid.";
            return false;
        }

        loaded.scenes.clear();

        for (const QJsonValue& value : root["scenes"].toArray())
        {
            if (!value.isObject())
            {
                error = "A scene entry is invalid.";
                return false;
            }

            QJsonObject object = value.toObject();

            if (!object["id"].isString()
                || !object["name"].isString()
                || !object["sprites"].isArray())
            {
                error = "A scene is missing required properties.";
                return false;
            }

            ProjectScene scene;
            scene.id = object["id"].toString();
            scene.name = object["name"].toString();

            if (scene.id.isEmpty() || scene.name.trimmed().isEmpty())
            {
                error = "A scene contains invalid values.";
                return false;
            }

            for (const QJsonValue& spriteValue :
                 object["sprites"].toArray())
            {
                if (!spriteValue.isObject())
                {
                    error = "A scene sprite entry is invalid.";
                    return false;
                }

                QJsonObject spriteObject = spriteValue.toObject();

                if (!spriteObject["id"].isString()
                    || !spriteObject["asset_id"].isString()
                    || !spriteObject["x"].isDouble()
                    || !spriteObject["y"].isDouble())
                {
                    error = "A scene sprite is missing required properties.";
                    return false;
                }

                SceneSpriteInstance sprite;
                sprite.id = spriteObject["id"].toString();
                sprite.assetId = spriteObject["asset_id"].toString();
                sprite.x = spriteObject["x"].toInt();
                sprite.y = spriteObject["y"].toInt();

                if (sprite.id.isEmpty() || sprite.assetId.isEmpty()
                    || sprite.x < 0 || sprite.y < 0
                    || sprite.x >= loaded.resolutionWidth
                    || sprite.y >= loaded.resolutionHeight)
                {
                    error = "A scene sprite contains invalid values.";
                    return false;
                }

                if (!loaded.findAsset(sprite.assetId)
                    || loaded.findAsset(sprite.assetId)->type != "sprite")
                {
                    error = "A scene references a missing or invalid sprite asset.";
                    return false;
                }

                scene.sprites.append(sprite);
            }

            loaded.scenes.append(scene);
        }
    }

    if (loaded.scenes.isEmpty())
    {
        ProjectScene mainScene;
        mainScene.id = newId();
        mainScene.name = "Main";
        loaded.scenes.append(mainScene);
    }

    project = loaded;
    return true;
}

bool Project::importAsset(
    const QString& projectFilePath,
    const QString& sourcePath,
    const QString& assetType,
    QString& error
)
{
    QFileInfo sourceInfo(sourcePath);

    if (!sourceInfo.exists() || !sourceInfo.isFile())
    {
        error = "The selected asset file does not exist.";
        return false;
    }

    const QString folder = assetDirectory(assetType);

    if (folder.isEmpty())
    {
        error = "Unknown asset type.";
        return false;
    }

    const QString extension = sourceInfo.suffix().toLower();

    if (!isSupportedFormat(assetType, extension))
    {
        error = "This file format is not supported for "
                + assetType + " assets.";
        return false;
    }

    QDir projectDirectory(
        QFileInfo(projectFilePath).absolutePath()
    );

    if (!projectDirectory.exists()
        && !projectDirectory.mkpath("."))
    {
        error = "Could not create the project directory.";
        return false;
    }

    if (!projectDirectory.mkpath(folder))
    {
        error = "Could not create asset directory: " + folder;
        return false;
    }

    QDir destinationDirectory(projectDirectory.filePath(folder));

    QString baseName = sourceInfo.completeBaseName();
    QString fileName = sourceInfo.fileName();

    QString destinationPath =
        destinationDirectory.filePath(fileName);

    int counter = 2;

    while (QFileInfo::exists(destinationPath))
    {
        fileName = baseName + "_" + QString::number(counter)
                   + "." + extension;

        destinationPath = destinationDirectory.filePath(fileName);
        ++counter;
    }

    if (!QFile::copy(sourceInfo.absoluteFilePath(), destinationPath))
    {
        error = "Could not copy the asset into the project.";
        return false;
    }

    ProjectAsset asset;
    asset.id = newId();
    asset.name = sourceInfo.completeBaseName();
    asset.type = assetType;
    asset.path = folder + "/" + fileName;
    asset.format = extension;

    assets.append(asset);
    return true;
}

bool Project::removeAsset(
    const QString& projectFilePath,
    const QString& assetId,
    QString& error
)
{
    for (int i = 0; i < assets.size(); ++i)
    {
        if (assets[i].id != assetId)
            continue;

        const ProjectAsset asset = assets[i];
        const QString expectedDirectory = assetDirectory(asset.type);

        if (expectedDirectory.isEmpty()
            || !asset.path.startsWith(expectedDirectory + "/"))
        {
            error = "The asset path is invalid.";
            return false;
        }

        // Do not remove an asset that is still used by a scene.
        for (const ProjectScene& scene : scenes)
        {
            for (const SceneSpriteInstance& sprite : scene.sprites)
            {
                if (sprite.assetId == assetId)
                {
                    error = "This sprite is still used in a scene. "
                            "Remove its scene instances first.";
                    return false;
                }
            }
        }

        QDir projectDirectory(
            QFileInfo(projectFilePath).absolutePath()
        );

        const QString absolutePath =
            projectDirectory.filePath(asset.path);

        if (QFileInfo::exists(absolutePath)
            && !QFile::remove(absolutePath))
        {
            error = "Could not delete the asset file.";
            return false;
        }

        assets.removeAt(i);
        return true;
    }

    error = "The requested asset could not be found.";
    return false;
}
