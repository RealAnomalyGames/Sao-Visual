
#include "project.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileInfoList>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>
#include <QSet>

namespace
{
QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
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

QJsonObject blockToJson(const VisualBlock& block)
{
    QJsonObject object;
    object["id"] = block.id;
    object["type"] = block.type;
    object["parameters"] = block.parameters;
    return object;
}

VisualBlock blockFromJson(const QJsonObject& object)
{
    VisualBlock block;
    block.id = object["id"].toString(newId());
    block.type = object["type"].toString();
    block.parameters = object["parameters"].toObject();
    return block;
}
}

Project::Project()
{
    ProjectScene scene;
    scene.id = newId();
    scene.name = "Main";
    scenes.append(scene);
}

ProjectScene* Project::findScene(const QString& id)
{
    for (ProjectScene& scene : scenes)
        if (scene.id == id)
            return &scene;

    return nullptr;
}

const ProjectAsset* Project::findAsset(const QString& id) const
{
    for (const ProjectAsset& asset : assets)
        if (asset.id == id)
            return &asset;

    return nullptr;
}

SpriteDefinition* Project::findSprite(const QString& id)
{
    for (SpriteDefinition& sprite : sprites)
        if (sprite.id == id)
            return &sprite;

    return nullptr;
}

const SpriteDefinition* Project::findSprite(const QString& id) const
{
    for (const SpriteDefinition& sprite : sprites)
        if (sprite.id == id)
            return &sprite;

    return nullptr;
}

SpriteEventRack* Project::findEventRack(const QString& id)
{
    for (SpriteEventRack& rack : eventRacks)
        if (rack.id == id)
            return &rack;

    return nullptr;
}

const SpriteEventRack* Project::findEventRack(const QString& id) const
{
    for (const SpriteEventRack& rack : eventRacks)
        if (rack.id == id)
            return &rack;

    return nullptr;
}

SpriteDefinition* Project::createSprite(const QString& name)
{
    const QString cleanName = name.trimmed();

    if (cleanName.isEmpty())
        return nullptr;

    for (const SpriteDefinition& existing : sprites)
        if (existing.name.compare(cleanName, Qt::CaseInsensitive) == 0)
            return nullptr;

    SpriteDefinition sprite;
    sprite.id = newId();
    sprite.name = cleanName;
    sprite.imageAssetId.clear();

    sprites.append(sprite);
    return &sprites.last();
}

bool Project::removeSprite(const QString& spriteId)
{
    SpriteDefinition* sprite = findSprite(spriteId);

    if (!sprite)
        return false;

    for (const ProjectScene& scene : scenes)
        for (const SceneSpriteInstance& instance : scene.sprites)
            if (instance.spriteId == spriteId)
                return false;

    for (const QString& rackId : sprite->eventRackIds)
    {
        SpriteEventRack* rack = findEventRack(rackId);

        if (rack)
            rack->assignedSpriteIds.removeAll(spriteId);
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

SpriteEventRack* Project::createEventRack(
    const QString& name,
    const QString& eventType
)
{
    static const QSet<QString> validEvents = {
        "create", "step", "destroy",
        "mouse", "keyboard", "collision"
    };

    const QString cleanName = name.trimmed();

    if (cleanName.isEmpty() || !validEvents.contains(eventType))
        return nullptr;

    SpriteEventRack rack;
    rack.id = newId();
    rack.name = cleanName;
    rack.eventType = eventType;

    eventRacks.append(rack);
    return &eventRacks.last();
}

bool Project::assignRackToSprite(
    const QString& rackId,
    const QString& spriteId
)
{
    SpriteEventRack* rack = findEventRack(rackId);
    SpriteDefinition* sprite = findSprite(spriteId);

    if (!rack || !sprite)
        return false;

    if (!rack->assignedSpriteIds.contains(spriteId))
        rack->assignedSpriteIds.append(spriteId);

    if (!sprite->eventRackIds.contains(rackId))
        sprite->eventRackIds.append(rackId);

    return true;
}

bool Project::unassignRackFromSprite(
    const QString& rackId,
    const QString& spriteId
)
{
    SpriteEventRack* rack = findEventRack(rackId);
    SpriteDefinition* sprite = findSprite(spriteId);

    if (!rack || !sprite)
        return false;

    rack->assignedSpriteIds.removeAll(spriteId);
    sprite->eventRackIds.removeAll(rackId);

    return true;
}

bool Project::removeEventRack(const QString& rackId)
{
    for (int i = 0; i < eventRacks.size(); ++i)
    {
        if (eventRacks[i].id == rackId)
        {
            for (const QString& spriteId :
                 eventRacks[i].assignedSpriteIds)
            {
                SpriteDefinition* sprite = findSprite(spriteId);

                if (sprite)
                    sprite->eventRackIds.removeAll(rackId);
            }

            eventRacks.removeAt(i);
            return true;
        }
    }

    return false;
}

bool Project::addBlock(
    const QString& rackId,
    const QString& blockType
)
{
    static const QSet<QString> validTypes = {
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

    SpriteEventRack* rack = findEventRack(rackId);

    if (!rack || !validTypes.contains(blockType))
        return false;

    VisualBlock block;
    block.id = newId();
    block.type = blockType;

    // Numeric parameters begin at zero.
    block.parameters["speed"] = 0;
    block.parameters["x"] = 0;
    block.parameters["y"] = 0;
    block.parameters["steps"] = 0;
    block.parameters["relevant"] = false;

    if (blockType == "play_sound")
        block.parameters["sound_id"] = "";

    if (blockType == "create_sprite" ||
        blockType == "destroy_sprite")
        block.parameters["sprite_id"] = "";

    if (blockType == "change_scene")
        block.parameters["scene_id"] = "";

    if (blockType == "display_message")
        block.parameters["message"] = "";

    if (blockType == "set_movement")
        block.parameters["direction"] = 0;

    rack->blocks.append(block);
    return true;
}

bool Project::removeBlock(
    const QString& rackId,
    const QString& blockId
)
{
    SpriteEventRack* rack = findEventRack(rackId);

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
    const QString& rackId,
    const QString& blockId,
    int direction
)
{
    SpriteEventRack* rack = findEventRack(rackId);

    if (!rack || direction == 0)
        return false;

    int index = -1;

    for (int i = 0; i < rack->blocks.size(); ++i)
        if (rack->blocks[i].id == blockId)
            index = i;

    if (index < 0)
        return false;

    const int destination = index + (direction < 0 ? -1 : 1);

    if (destination < 0 || destination >= rack->blocks.size())
        return false;

    rack->blocks.swapItemsAt(index, destination);
    return true;
}

bool Project::importAsset(
    const QString& projectFilePath,
    const QString& sourcePath,
    const QString& assetType,
    QString& error
)
{
    const QFileInfo sourceInfo(sourcePath);
    const QString destinationDirectory = assetDirectory(assetType);

    if (destinationDirectory.isEmpty() ||
        !supportedAsset(assetType, sourceInfo.suffix()))
    {
        error = "Unsupported asset type or file format.";
        return false;
    }

    if (!sourceInfo.exists() || !sourceInfo.isFile())
    {
        error = "The selected file does not exist.";
        return false;
    }

    const QString projectDirectory =
        QFileInfo(projectFilePath).absolutePath();

    const QString targetDirectory =
        QDir(projectDirectory).filePath(destinationDirectory);

    if (!QDir().mkpath(targetDirectory))
    {
        error = "Could not create the asset directory.";
        return false;
    }

    QString fileName = sourceInfo.fileName();
    QString targetPath = QDir(targetDirectory).filePath(fileName);

    int counter = 2;

    while (QFileInfo::exists(targetPath))
    {
        const QString baseName = sourceInfo.completeBaseName();
        const QString suffix = sourceInfo.suffix();

        fileName = QString("%1_%2.%3")
            .arg(baseName)
            .arg(counter++)
            .arg(suffix);

        targetPath = QDir(targetDirectory).filePath(fileName);
    }

    if (!QFile::copy(sourcePath, targetPath))
    {
        error = "Could not copy the selected asset.";
        return false;
    }

    ProjectAsset asset;
    asset.id = newId();
    asset.name = sourceInfo.completeBaseName();
    asset.type = assetType;
    asset.path = destinationDirectory + "/" + fileName;
    asset.format = sourceInfo.suffix().toLower();

    assets.append(asset);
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
            error = "This image is assigned to a sprite. Remove the assignment first.";
            return false;
        }
    }

    for (int i = 0; i < assets.size(); ++i)
    {
        if (assets[i].id == assetId)
        {
            const QString absolutePath =
                QDir(QFileInfo(projectFilePath).absolutePath())
                    .filePath(assets[i].path);

            if (QFileInfo::exists(absolutePath) &&
                !QFile::remove(absolutePath))
            {
                error = "Could not delete the asset file.";
                return false;
            }

            assets.removeAt(i);
            return true;
        }
    }

    error = "Asset not found.";
    return false;
}

bool Project::save(
    const QString& filePath,
    QString& error
) const
{
    const QString directory = QFileInfo(filePath).absolutePath();

    QDir().mkpath(directory);
    QDir().mkpath(directory + "/assets/sprites");
    QDir().mkpath(directory + "/assets/backgrounds");
    QDir().mkpath(directory + "/assets/sounds");
    QDir().mkpath(directory + "/scenes");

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
        QJsonObject object;
        object["id"] = asset.id;
        object["name"] = asset.name;
        object["type"] = asset.type;
        object["path"] = asset.path;
        object["format"] = asset.format;
        assetArray.append(object);
    }

    root["assets"] = assetArray;

    QJsonArray sceneArray;

    for (const ProjectScene& scene : scenes)
    {
        QJsonObject object;
        object["id"] = scene.id;
        object["name"] = scene.name;

        QJsonArray instances;

        for (const SceneSpriteInstance& instance : scene.sprites)
        {
            QJsonObject spriteObject;
            spriteObject["id"] = instance.id;
            spriteObject["sprite_id"] = instance.spriteId;
            spriteObject["x"] = instance.x;
            spriteObject["y"] = instance.y;
            instances.append(spriteObject);
        }

        object["sprites"] = instances;
        sceneArray.append(object);
    }

    root["scenes"] = sceneArray;

    QJsonArray spriteArray;

    for (const SpriteDefinition& sprite : sprites)
    {
        QJsonObject object;
        object["id"] = sprite.id;
        object["name"] = sprite.name;
        object["image_asset_id"] = sprite.imageAssetId;

        QJsonArray rackIds;

        for (const QString& rackId : sprite.eventRackIds)
            rackIds.append(rackId);

        object["event_rack_ids"] = rackIds;
        spriteArray.append(object);
    }

    root["sprites"] = spriteArray;

    QJsonArray rackArray;

    for (const SpriteEventRack& rack : eventRacks)
    {
        QJsonObject object;
        object["id"] = rack.id;
        object["name"] = rack.name;
        object["event_type"] = rack.eventType;
        object["trigger_target"] = rack.triggerTarget;

        QJsonArray assignedSprites;

        for (const QString& spriteId : rack.assignedSpriteIds)
            assignedSprites.append(spriteId);

        object["assigned_sprite_ids"] = assignedSprites;

        QJsonArray blocks;

        for (const VisualBlock& block : rack.blocks)
            blocks.append(blockToJson(block));

        object["blocks"] = blocks;
        rackArray.append(object);
    }

    root["event_racks"] = rackArray;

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

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        error = "The project file contains invalid JSON.";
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

    loaded.assets.clear();
    loaded.scenes.clear();

    for (const QJsonValue& value : root["assets"].toArray())
    {
        const QJsonObject object = value.toObject();

        ProjectAsset asset;
        asset.id = object["id"].toString();
        asset.name = object["name"].toString();
        asset.type = object["type"].toString();
        asset.path = object["path"].toString();
        asset.format = object["format"].toString();

        if (!asset.id.isEmpty())
            loaded.assets.append(asset);
    }

    for (const QJsonValue& value : root["scenes"].toArray())
    {
        const QJsonObject object = value.toObject();

        ProjectScene scene;
        scene.id = object["id"].toString(newId());
        scene.name = object["name"].toString("Scene");

        for (const QJsonValue& spriteValue :
             object["sprites"].toArray())
        {
            const QJsonObject spriteObject = spriteValue.toObject();

            SceneSpriteInstance instance;
            instance.id = spriteObject["id"].toString(newId());
            instance.spriteId =
                spriteObject["sprite_id"].toString(
                    spriteObject["asset_id"].toString()
                );
            instance.x = spriteObject["x"].toInt();
            instance.y = spriteObject["y"].toInt();

            scene.sprites.append(instance);
        }

        loaded.scenes.append(scene);
    }

    if (loaded.scenes.isEmpty())
    {
        ProjectScene scene;
        scene.id = newId();
        scene.name = "Main";
        loaded.scenes.append(scene);
    }

    for (const QJsonValue& value : root["sprites"].toArray())
    {
        const QJsonObject object = value.toObject();

        SpriteDefinition sprite;
        sprite.id = object["id"].toString(newId());
        sprite.name = object["name"].toString("Sprite");
        sprite.imageAssetId =
            object["image_asset_id"].toString();

        for (const QJsonValue& rackId :
             object["event_rack_ids"].toArray())
        {
            sprite.eventRackIds.append(rackId.toString());
        }

        loaded.sprites.append(sprite);
    }

    for (const QJsonValue& value : root["event_racks"].toArray())
    {
        const QJsonObject object = value.toObject();

        SpriteEventRack rack;
        rack.id = object["id"].toString(newId());
        rack.name = object["name"].toString("Event Rack");
        rack.eventType = object["event_type"].toString("create");
        rack.triggerTarget = object["trigger_target"].toString();

        for (const QJsonValue& spriteId :
             object["assigned_sprite_ids"].toArray())
        {
            rack.assignedSpriteIds.append(spriteId.toString());
        }

        for (const QJsonValue& blockValue :
             object["blocks"].toArray())
        {
            rack.blocks.append(blockFromJson(blockValue.toObject()));
        }

        loaded.eventRacks.append(rack);
    }

    // Reconcile both sides of rack assignments.
    for (SpriteDefinition& sprite : loaded.sprites)
    {
        for (const QString& rackId : sprite.eventRackIds)
        {
            SpriteEventRack* rack = loaded.findEventRack(rackId);

            if (rack && !rack->assignedSpriteIds.contains(sprite.id))
                rack->assignedSpriteIds.append(sprite.id);
        }
    }

    for (SpriteEventRack& rack : loaded.eventRacks)
    {
        for (const QString& spriteId : rack.assignedSpriteIds)
        {
            SpriteDefinition* sprite = loaded.findSprite(spriteId);

            if (sprite && !sprite->eventRackIds.contains(rack.id))
                sprite->eventRackIds.append(rack.id);
        }
    }

    // M3 scenes stored asset IDs directly. Convert matching asset IDs
    // to sprite definitions when possible for older project files.
    for (ProjectScene& scene : loaded.scenes)
    {
        for (SceneSpriteInstance& instance : scene.sprites)
        {
            if (loaded.findSprite(instance.spriteId))
                continue;

            const ProjectAsset* oldAsset =
                loaded.findAsset(instance.spriteId);

            if (!oldAsset || oldAsset->type != "sprite")
                continue;

            SpriteDefinition* converted = nullptr;

            for (SpriteDefinition& sprite : loaded.sprites)
            {
                if (sprite.imageAssetId == oldAsset->id)
                {
                    converted = &sprite;
                    break;
                }
            }

            if (!converted)
            {
                SpriteDefinition sprite;
                sprite.id = newId();
                sprite.name = oldAsset->name;
                sprite.imageAssetId = oldAsset->id;

                loaded.sprites.append(sprite);
                converted = &loaded.sprites.last();
            }

            instance.spriteId = converted->id;
        }
    }

    project = loaded;
    return true;
}
