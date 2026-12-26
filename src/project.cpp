#include "project.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>

namespace
{
QString makeId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QStringList events()
{
    return {
        "create",
        "step",
        "destroy",
        "mouse",
        "keyboard",
        "collision"
    };
}

QStringList actions()
{
    return {
        "set_movement",
        "set_horizontal_movement",
        "set_vertical_movement",
        "set_position",
        "set_random_position",
        "play_sound",
        "create_sprite",
        "destroy_sprite",
        "display_message",
        "sleep",
        "change_scene",
        "stop_game"
    };
}

QString assetDirectory(const QString& type)
{
    if (type == "sprite") return "assets/sprites";
    if (type == "background") return "assets/backgrounds";
    if (type == "sound") return "assets/sounds";
    return {};
}

bool supportedAsset(const QString& type, const QString& extension)
{
    const QString ext = extension.toLower();

    if (type == "sprite" || type == "background")
        return ext == "png" || ext == "bmp" || ext == "gif";

    if (type == "sound")
        return ext == "wav" || ext == "mp3" || ext == "ogg";

    return false;
}

SpriteDefinition makeSprite(
    const QString& name,
    const QString& imageAssetId = {}
)
{
    SpriteDefinition sprite;
    sprite.id = makeId();
    sprite.name = name;
    sprite.imageAssetId = imageAssetId;

    for (const QString& event : events())
    {
        SpriteEventRack rack;
        rack.eventType = event;
        sprite.eventRacks.append(rack);
    }

    return sprite;
}

QJsonObject blockToJson(const VisualBlock& block)
{
    return {
        {"id", block.id},
        {"type", block.type},
        {"parameters", block.parameters}
    };
}

QJsonObject spriteToJson(const SpriteDefinition& sprite)
{
    QJsonObject object;
    object["id"] = sprite.id;
    object["name"] = sprite.name;
    object["image_asset_id"] = sprite.imageAssetId;

    QJsonObject eventObject;

    for (const SpriteEventRack& rack : sprite.eventRacks)
    {
        QJsonArray blocks;

        for (const VisualBlock& block : rack.blocks)
            blocks.append(blockToJson(block));

        eventObject[rack.eventType] = QJsonObject{
            {"trigger_target", rack.triggerTarget},
            {"blocks", blocks}
        };
    }

    object["events"] = eventObject;
    return object;
}

bool spriteFromJson(
    const QJsonObject& object,
    SpriteDefinition& sprite,
    QString& error
)
{
    sprite.id = object["id"].toString();
    sprite.name = object["name"].toString();
    sprite.imageAssetId = object["image_asset_id"].toString();

    if (sprite.id.isEmpty() || sprite.name.isEmpty())
    {
        error = "Invalid sprite definition.";
        return false;
    }

    const QJsonObject eventObject = object["events"].toObject();

    for (const QString& event : events())
    {
        SpriteEventRack rack;
        rack.eventType = event;

        const QJsonObject rackObject = eventObject[event].toObject();
        rack.triggerTarget = rackObject["trigger_target"].toString();

        const QJsonArray blocks = rackObject["blocks"].toArray();

        for (const QJsonValue& value : blocks)
        {
            if (!value.isObject())
                continue;

            const QJsonObject blockObject = value.toObject();

            VisualBlock block;
            block.id = blockObject["id"].toString();
            block.type = blockObject["type"].toString();
            block.parameters = blockObject["parameters"].toObject();

            if (block.id.isEmpty() || !actions().contains(block.type))
            {
                error = "Invalid visual programming block.";
                return false;
            }

            rack.blocks.append(block);
        }

        sprite.eventRacks.append(rack);
    }

    return true;
}
}

Project::Project()
{
    ProjectScene scene;
    scene.id = makeId();
    scene.name = "Main";
    scenes.append(scene);
}

bool Project::save(const QString& filePath, QString& error) const
{
    const QFileInfo info(filePath);
    QDir directory(info.absolutePath());

    if (!directory.exists() && !directory.mkpath("."))
    {
        error = "Could not create project directory.";
        return false;
    }

    directory.mkpath("assets/sprites");
    directory.mkpath("assets/backgrounds");
    directory.mkpath("assets/sounds");
    directory.mkpath("scenes");

    QJsonObject root;
    root["format_version"] = 2;
    root["name"] = name;
    root["description"] = description;
    root["author"] = author;
    root["version"] = version;
    root["resolution_width"] = resolutionWidth;
    root["resolution_height"] = resolutionHeight;
    root["grid_size"] = gridSize;
    root["steps_per_second"] = stepsPerSecond;

    QJsonArray assetArray;

    for (const ProjectAsset& asset : assets)
    {
        assetArray.append(QJsonObject{
            {"id", asset.id},
            {"name", asset.name},
            {"type", asset.type},
            {"path", asset.path},
            {"format", asset.format}
        });
    }

    root["assets"] = assetArray;

    QJsonArray spriteArray;

    for (const SpriteDefinition& sprite : sprites)
        spriteArray.append(spriteToJson(sprite));

    root["sprites"] = spriteArray;

    QJsonArray sceneArray;

    for (const ProjectScene& scene : scenes)
    {
        QJsonArray instances;

        for (const SceneSpriteInstance& instance : scene.sprites)
        {
            instances.append(QJsonObject{
                {"id", instance.id},
                {"sprite_id", instance.spriteId},
                {"x", instance.x},
                {"y", instance.y}
            });
        }

        sceneArray.append(QJsonObject{
            {"id", scene.id},
            {"name", scene.name},
            {"sprites", instances}
        });
    }

    root["scenes"] = sceneArray;

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        error = file.errorString();
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));

    if (!file.commit())
    {
        error = file.errorString();
        return false;
    }

    error.clear();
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
        error = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject())
    {
        error = "Invalid project JSON.";
        return false;
    }

    const QJsonObject root = document.object();
    Project loaded;

    loaded.name = root["name"].toString("Untitled");
    loaded.description = root["description"].toString();
    loaded.author = root["author"].toString();
    loaded.version = root["version"].toString("1.0");
    loaded.resolutionWidth = root["resolution_width"].toInt(20);
    loaded.resolutionHeight = root["resolution_height"].toInt(16);
    loaded.gridSize = root["grid_size"].toInt(20);
    loaded.stepsPerSecond = root["steps_per_second"].toInt(10);

    if (loaded.resolutionWidth <= 0
        || loaded.resolutionHeight <= 0
        || loaded.gridSize <= 0
        || loaded.stepsPerSecond <= 0)
    {
        error = "Invalid game properties.";
        return false;
    }

    for (const QJsonValue& value : root["assets"].toArray())
    {
        if (!value.isObject())
            continue;

        const QJsonObject object = value.toObject();

        ProjectAsset asset;
        asset.id = object["id"].toString();
        asset.name = object["name"].toString();
        asset.type = object["type"].toString();
        asset.path = object["path"].toString();
        asset.format = object["format"].toString();

        if (asset.id.isEmpty()
            || asset.name.isEmpty()
            || asset.path.isEmpty()
            || assetDirectory(asset.type).isEmpty())
        {
            error = "Invalid project asset.";
            return false;
        }

        loaded.assets.append(asset);
    }

    for (const QJsonValue& value : root["sprites"].toArray())
    {
        if (!value.isObject())
            continue;

        SpriteDefinition sprite;

        if (!spriteFromJson(value.toObject(), sprite, error))
            return false;

        if (!sprite.imageAssetId.isEmpty())
        {
            const ProjectAsset* asset =
                loaded.findAsset(sprite.imageAssetId);

            if (!asset || asset->type != "sprite")
            {
                error = "Sprite references an invalid image asset.";
                return false;
            }
        }

        loaded.sprites.append(sprite);
    }

    const QJsonArray sceneArray = root["scenes"].toArray();

    if (!sceneArray.isEmpty())
    {
        loaded.scenes.clear();

        for (const QJsonValue& value : sceneArray)
        {
            if (!value.isObject())
                continue;

            const QJsonObject object = value.toObject();

            ProjectScene scene;
            scene.id = object["id"].toString();
            scene.name = object["name"].toString();

            if (scene.id.isEmpty() || scene.name.isEmpty())
            {
                error = "Invalid scene.";
                return false;
            }

            for (const QJsonValue& instanceValue :
                 object["sprites"].toArray())
            {
                if (!instanceValue.isObject())
                    continue;

                const QJsonObject instanceObject =
                    instanceValue.toObject();

                SceneSpriteInstance instance;
                instance.id = instanceObject["id"].toString();
                instance.spriteId =
                    instanceObject["sprite_id"].toString();

                // M3 migration: old instances referenced image assets.
                if (instance.spriteId.isEmpty())
                {
                    const QString oldAssetId =
                        instanceObject["asset_id"].toString();

                    if (!oldAssetId.isEmpty())
                    {
                        SpriteDefinition* migrated = nullptr;

                        for (SpriteDefinition& existing : loaded.sprites)
                        {
                            if (existing.imageAssetId == oldAssetId)
                            {
                                migrated = &existing;
                                break;
                            }
                        }

                        if (!migrated)
                        {
                            const ProjectAsset* asset =
                                loaded.findAsset(oldAssetId);

                            if (!asset || asset->type != "sprite")
                            {
                                error = "Old scene instance references an invalid sprite asset.";
                                return false;
                            }

                            loaded.sprites.append(
                                makeSprite(asset->name, oldAssetId)
                            );

                            migrated = &loaded.sprites.last();
                        }

                        instance.spriteId = migrated->id;
                    }
                }

                instance.x = instanceObject["x"].toInt();
                instance.y = instanceObject["y"].toInt();

                if (instance.id.isEmpty()
                    || !loaded.findSprite(instance.spriteId))
                {
                    error = "Invalid scene sprite instance.";
                    return false;
                }

                scene.sprites.append(instance);
            }

            loaded.scenes.append(scene);
        }
    }

    if (loaded.scenes.isEmpty())
    {
        ProjectScene scene;
        scene.id = makeId();
        scene.name = "Main";
        loaded.scenes.append(scene);
    }

    project = loaded;
    error.clear();
    return true;
}

bool Project::importAsset(
    const QString& projectFilePath,
    const QString& sourcePath,
    const QString& assetType,
    QString& error
)
{
    const QString relativeDirectory = assetDirectory(assetType);

    if (relativeDirectory.isEmpty())
    {
        error = "Unknown asset type.";
        return false;
    }

    const QFileInfo source(sourcePath);

    if (!source.exists() || !source.isFile()
        || !supportedAsset(assetType, source.suffix()))
    {
        error = "Unsupported or missing asset file.";
        return false;
    }

    QDir projectDirectory(QFileInfo(projectFilePath).absolutePath());

    if (!projectDirectory.mkpath(relativeDirectory))
    {
        error = "Could not create asset directory.";
        return false;
    }

    const QString baseName = source.completeBaseName();
    const QString extension = source.suffix().toLower();

    QString fileName = source.fileName();
    QString destination =
        projectDirectory.filePath(relativeDirectory + "/" + fileName);

    int number = 2;

    while (QFileInfo::exists(destination))
    {
        fileName = baseName + "_" + QString::number(number++)
            + "." + extension;

        destination =
            projectDirectory.filePath(relativeDirectory + "/" + fileName);
    }

    if (!QFile::copy(sourcePath, destination))
    {
        error = "Could not copy asset.";
        return false;
    }

    ProjectAsset asset;
    asset.id = makeId();
    asset.name = baseName;
    asset.type = assetType;
    asset.path = relativeDirectory + "/" + fileName;
    asset.format = extension;

    assets.append(asset);

    error.clear();
    return true;
}

bool Project::removeAsset(
    const QString& projectFilePath,
    const QString& assetId,
    QString& error
)
{
    for (const SpriteDefinition& sprite : sprites)
    {
        if (sprite.imageAssetId == assetId)
        {
            error = "This image is assigned to a sprite.";
            return false;
        }
    }

    for (int i = 0; i < assets.size(); ++i)
    {
        if (assets[i].id != assetId)
            continue;

        const QString path =
            QDir(QFileInfo(projectFilePath).absolutePath())
                .filePath(assets[i].path);

        if (QFileInfo::exists(path) && !QFile::remove(path))
        {
            error = "Could not delete asset file.";
            return false;
        }

        assets.removeAt(i);
        error.clear();
        return true;
    }

    error = "Asset not found.";
    return false;
}

SpriteDefinition* Project::createSprite(const QString& name)
{
    const QString cleanName = name.trimmed();

    if (cleanName.isEmpty())
        return nullptr;

    for (const SpriteDefinition& sprite : sprites)
    {
        if (sprite.name.compare(cleanName, Qt::CaseInsensitive) == 0)
            return nullptr;
    }

    sprites.append(makeSprite(cleanName));
    return &sprites.last();
}

bool Project::removeSprite(const QString& spriteId)
{
    for (const ProjectScene& scene : scenes)
    {
        for (const SceneSpriteInstance& instance : scene.sprites)
        {
            if (instance.spriteId == spriteId)
                return false;
        }
    }

    for (int i = 0; i < sprites.size(); ++i)
    {
        if (sprites[i].id == spriteId)
        {
            sprites.removeAt(i);
            return true;
        }
    }

    return false;
}

SpriteDefinition* Project::findSprite(const QString& spriteId)
{
    for (SpriteDefinition& sprite : sprites)
        if (sprite.id == spriteId)
            return &sprite;

    return nullptr;
}

const SpriteDefinition* Project::findSprite(
    const QString& spriteId
) const
{
    for (const SpriteDefinition& sprite : sprites)
        if (sprite.id == spriteId)
            return &sprite;

    return nullptr;
}

SpriteEventRack* Project::findEventRack(
    const QString& spriteId,
    const QString& eventType
)
{
    SpriteDefinition* sprite = findSprite(spriteId);

    if (!sprite)
        return nullptr;

    for (SpriteEventRack& rack : sprite->eventRacks)
        if (rack.eventType == eventType)
            return &rack;

    return nullptr;
}

VisualBlock* Project::findBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId
)
{
    SpriteEventRack* rack = findEventRack(spriteId, eventType);

    if (!rack)
        return nullptr;

    for (VisualBlock& block : rack->blocks)
        if (block.id == blockId)
            return &block;

    return nullptr;
}

bool Project::addBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockType,
    const QJsonObject& parameters
)
{
    if (!actions().contains(blockType))
        return false;

    SpriteEventRack* rack = findEventRack(spriteId, eventType);

    if (!rack)
        return false;

    VisualBlock block;
    block.id = makeId();
    block.type = blockType;
    block.parameters = parameters;

    rack->blocks.append(block);
    return true;
}

bool Project::removeBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId
)
{
    SpriteEventRack* rack = findEventRack(spriteId, eventType);

    if (!rack)
        return false;

    for (int i = 0; i < rack->blocks.size(); ++i)
    {
        if (rack->blocks[i].id == blockId)
        {
            rack->blocks.removeAt(i);
            return true;
        }
    }

    return false;
}

bool Project::moveBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId,
    int direction
)
{
    SpriteEventRack* rack = findEventRack(spriteId, eventType);

    if (!rack || direction == 0)
        return false;

    for (int i = 0; i < rack->blocks.size(); ++i)
    {
        if (rack->blocks[i].id != blockId)
            continue;

        const int target = i + (direction < 0 ? -1 : 1);

        if (target < 0 || target >= rack->blocks.size())
            return false;

        rack->blocks.swapItemsAt(i, target);
        return true;
    }

    return false;
}

ProjectScene* Project::findScene(const QString& sceneId)
{
    for (ProjectScene& scene : scenes)
        if (scene.id == sceneId)
            return &scene;

    return nullptr;
}

const ProjectAsset* Project::findAsset(const QString& assetId) const
{
    for (const ProjectAsset& asset : assets)
        if (asset.id == assetId)
            return &asset;

    return nullptr;
}
