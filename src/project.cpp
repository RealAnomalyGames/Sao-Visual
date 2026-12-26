
#include "project.h"

#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>

static QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QStringList Project::eventTypes()
{
    return {
        "on_create",
        "on_step",
        "on_destroy",
        "on_mouse",
        "on_keyboard",
        "on_collision"
    };
}

QStringList Project::actionTypes()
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

VisualBlock Project::createEventBlock(const QString& type)
{
    VisualBlock block;
    block.id = newId();
    block.type = type;
    return block;
}

SpriteEventRack Project::createRack(const QString& eventType)
{
    SpriteEventRack rack;
    rack.id = newId();
    rack.eventType = eventType;
    rack.blocks.append(createEventBlock(eventType));
    return rack;
}

Project::Project()
{
}

SpriteDefinition* Project::createSprite(const QString& spriteName,
                                        const QString& imageAssetId)
{
    SpriteDefinition sprite;
    sprite.id = newId();
    sprite.name = spriteName;
    sprite.imageAssetId = imageAssetId;

    for (const QString& event : eventTypes())
        sprite.racks.append(createRack(event));

    sprites.append(sprite);
    return &sprites.last();
}

bool Project::removeSprite(const QString& spriteId)
{
    for (int i = 0; i < sprites.size(); ++i)
    {
        if (sprites[i].id == spriteId)
        {
            sprites.removeAt(i);

            for (ProjectScene& scene : scenes)
            {
                for (int j = scene.sprites.size() - 1; j >= 0; --j)
                {
                    if (scene.sprites[j].spriteId == spriteId)
                        scene.sprites.removeAt(j);
                }
            }

            return true;
        }
    }

    return false;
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

SpriteEventRack* Project::findRack(const QString& spriteId,
                                   const QString& eventType)
{
    SpriteDefinition* sprite = findSprite(spriteId);
    if (!sprite)
        return nullptr;

    for (SpriteEventRack& rack : sprite->racks)
        if (rack.eventType == eventType)
            return &rack;

    return nullptr;
}

VisualBlock* Project::findBlock(const QString& spriteId,
                                const QString& eventType,
                                const QString& blockId)
{
    SpriteEventRack* rack = findRack(spriteId, eventType);
    if (!rack)
        return nullptr;

    for (VisualBlock& block : rack->blocks)
        if (block.id == blockId)
            return &block;

    return nullptr;
}

bool Project::addActionBlock(const QString& spriteId,
                             const QString& eventType,
                             const QString& blockType)
{
    if (!actionTypes().contains(blockType))
        return false;

    SpriteEventRack* rack = findRack(spriteId, eventType);
    if (!rack)
        return false;

    VisualBlock block;
    block.id = newId();
    block.type = blockType;

    if (blockType == "set_movement")
    {
        block.parameters = {
            {"direction", 0},
            {"speed", 0},
            {"relevant", 0}
        };
    }
    else if (blockType == "set_horizontal_movement" ||
             blockType == "set_vertical_movement")
    {
        block.parameters = {
            {"speed", 0},
            {"relevant", 0}
        };
    }
    else if (blockType == "set_position")
    {
        block.parameters = {
            {"x", 0},
            {"y", 0},
            {"relevant", 0}
        };
    }
    else if (blockType == "set_random_position")
    {
        block.parameters = {
            {"relevant", 0}
        };
    }
    else if (blockType == "play_sound")
    {
        block.parameters = {
            {"sound", ""},
            {"relevant", 0}
        };
    }
    else if (blockType == "create_sprite")
    {
        block.parameters = {
            {"sprite", ""},
            {"x", 0},
            {"y", 0},
            {"relevant", 0}
        };
    }
    else if (blockType == "destroy_sprite")
    {
        block.parameters = {
            {"sprite", ""},
            {"relevant", 0}
        };
    }
    else if (blockType == "display_message")
    {
        block.parameters = {
            {"message", ""},
            {"relevant", 0}
        };
    }
    else if (blockType == "sleep")
    {
        block.parameters = {
            {"steps", 0},
            {"relevant", 0}
        };
    }
    else if (blockType == "change_scene")
    {
        block.parameters = {
            {"scene", ""},
            {"relevant", 0}
        };
    }
    else if (blockType == "stop_game")
    {
        block.parameters = {
            {"relevant", 0}
        };
    }

    rack->blocks.append(block);
    return true;
}

bool Project::removeActionBlock(const QString& spriteId,
                                const QString& eventType,
                                const QString& blockId)
{
    SpriteEventRack* rack = findRack(spriteId, eventType);
    if (!rack)
        return false;

    // Index zero is always the event trigger.
    for (int i = 1; i < rack->blocks.size(); ++i)
    {
        if (rack->blocks[i].id == blockId)
        {
            rack->blocks.removeAt(i);
            return true;
        }
    }

    return false;
}

bool Project::moveActionBlock(const QString& spriteId,
                              const QString& eventType,
                              int from,
                              int to)
{
    SpriteEventRack* rack = findRack(spriteId, eventType);
    if (!rack)
        return false;

    if (from <= 0 || to <= 0 ||
        from >= rack->blocks.size() ||
        to >= rack->blocks.size())
        return false;

    if (from == to)
        return true;

    rack->blocks.move(from, to);
    return true;
}


SpriteEventRack* Project::findEventRack(
    const QString& spriteId,
    const QString& eventType)
{
    return findRack(spriteId, eventType);
}

bool Project::addBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockType)
{
    return addActionBlock(spriteId, eventType, blockType);
}

bool Project::removeBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId)
{
    return removeActionBlock(spriteId, eventType, blockId);
}

bool Project::moveBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId,
    int direction)
{
    SpriteEventRack* rack = findRack(spriteId, eventType);

    if (!rack || direction == 0)
        return false;

    int index = -1;

    for (int i = 0; i < rack->blocks.size(); ++i)
    {
        if (rack->blocks[i].id == blockId)
        {
            index = i;
            break;
        }
    }

    // The event block at index zero is fixed.
    if (index <= 0)
        return false;

    const int target = index + (direction < 0 ? -1 : 1);

    if (target <= 0 || target >= rack->blocks.size())
        return false;

    return moveActionBlock(spriteId, eventType, index, target);
}

bool Project::save(const QString& filePath, QString& error) const
{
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

    QJsonArray spriteArray;
    for (const SpriteDefinition& sprite : sprites)
    {
        QJsonObject object;
        object["id"] = sprite.id;
        object["name"] = sprite.name;
        object["image_asset_id"] = sprite.imageAssetId;

        QJsonArray rackArray;
        for (const SpriteEventRack& rack : sprite.racks)
        {
            QJsonObject rackObject;
            rackObject["id"] = rack.id;
            rackObject["event_type"] = rack.eventType;
            rackObject["trigger_target"] = rack.triggerTarget;

            QJsonArray blocks;
            for (const VisualBlock& block : rack.blocks)
            {
                QJsonObject blockObject;
                blockObject["id"] = block.id;
                blockObject["type"] = block.type;
                blockObject["parameters"] = block.parameters;
                blocks.append(blockObject);
            }

            rackObject["blocks"] = blocks;
            rackArray.append(rackObject);
        }

        object["racks"] = rackArray;
        spriteArray.append(object);
    }
    root["sprites"] = spriteArray;

    QJsonArray sceneArray;
    for (const ProjectScene& scene : scenes)
    {
        QJsonObject object;
        object["id"] = scene.id;
        object["name"] = scene.name;

        QJsonArray instances;
        for (const SceneSpriteInstance& instance : scene.sprites)
        {
            QJsonObject item;
            item["id"] = instance.id;
            item["sprite_id"] = instance.spriteId;
            item["x"] = instance.x;
            item["y"] = instance.y;
            instances.append(item);
        }

        object["sprites"] = instances;
        sceneArray.append(object);
    }
    root["scenes"] = sceneArray;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly))
    {
        error = file.errorString();
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

bool Project::load(const QString& filePath, Project& project,
                   QString& error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        error = parseError.errorString();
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

    for (const QJsonValue& value : root["assets"].toArray())
    {
        QJsonObject object = value.toObject();
        ProjectAsset asset;
        asset.id = object["id"].toString();
        asset.name = object["name"].toString();
        asset.type = object["type"].toString();
        asset.path = object["path"].toString();
        asset.format = object["format"].toString();
        loaded.assets.append(asset);
    }

    for (const QJsonValue& value : root["sprites"].toArray())
    {
        QJsonObject object = value.toObject();

        SpriteDefinition sprite;
        sprite.id = object["id"].toString();
        sprite.name = object["name"].toString();
        sprite.imageAssetId =
            object["image_asset_id"].toString();

        for (const QJsonValue& rackValue :
             object["racks"].toArray())
        {
            QJsonObject rackObject = rackValue.toObject();

            SpriteEventRack rack;
            rack.id = rackObject["id"].toString();
            rack.eventType =
                rackObject["event_type"].toString();
            rack.triggerTarget =
                rackObject["trigger_target"].toString();

            for (const QJsonValue& blockValue :
                 rackObject["blocks"].toArray())
            {
                QJsonObject blockObject = blockValue.toObject();

                VisualBlock block;
                block.id = blockObject["id"].toString();
                block.type = blockObject["type"].toString();
                block.parameters =
                    blockObject["parameters"].toObject();

                rack.blocks.append(block);
            }

            sprite.racks.append(rack);
        }

        // Repair missing racks and event blocks.
        for (const QString& event : eventTypes())
        {
            bool found = false;

            for (SpriteEventRack& rack : sprite.racks)
            {
                if (rack.eventType == event)
                {
                    found = true;

                    if (rack.blocks.isEmpty() ||
                        rack.blocks.first().type != event)
                    {
                        rack.blocks.prepend(createEventBlock(event));
                    }
                    break;
                }
            }

            if (!found)
                sprite.racks.append(createRack(event));
        }

        loaded.sprites.append(sprite);
    }

    // Convert older M3 projects into sprite definitions.
    // Old scene instances used asset_id instead of sprite_id.
    for (const QJsonValue& value : root["scenes"].toArray())
    {
        QJsonObject object = value.toObject();

        ProjectScene scene;
        scene.id = object["id"].toString();
        scene.name = object["name"].toString();

        for (const QJsonValue& instanceValue :
             object["sprites"].toArray())
        {
            QJsonObject item = instanceValue.toObject();

            SceneSpriteInstance instance;
            instance.id = item["id"].toString();
            instance.x = item["x"].toInt();
            instance.y = item["y"].toInt();

            QString spriteId =
                item["sprite_id"].toString();

            if (spriteId.isEmpty())
            {
                const QString oldAssetId =
                    item["asset_id"].toString();

                SpriteDefinition* converted = nullptr;

                for (SpriteDefinition& existing : loaded.sprites)
                {
                    if (existing.imageAssetId == oldAssetId)
                    {
                        converted = &existing;
                        break;
                    }
                }

                if (!converted)
                {
                    const ProjectAsset* asset =
                        loaded.findAsset(oldAssetId);

                    SpriteDefinition* created =
                        loaded.createSprite(
                            asset ? asset->name : "Sprite",
                            oldAssetId);

                    converted = created;
                }

                spriteId = converted->id;
            }

            instance.spriteId = spriteId;
            scene.sprites.append(instance);
        }

        loaded.scenes.append(scene);
    }

    project = loaded;
    return true;
}

bool Project::importAsset(const QString& projectFilePath,
                          const QString& sourcePath,
                          const QString& assetType,
                          QString& error)
{
    QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists() || !sourceInfo.isFile())
    {
        error = "The selected file does not exist.";
        return false;
    }

    QString folder = "assets/" + assetType;
    QString destinationFolder =
        QFileInfo(projectFilePath).absolutePath() +
        "/" + folder;

    QDir().mkpath(destinationFolder);

    QString filename = sourceInfo.fileName();
    QString destination =
        destinationFolder + "/" + filename;

    if (QFile::exists(destination))
    {
        const QString base = sourceInfo.completeBaseName();
        const QString ext = sourceInfo.suffix();
        filename = base + "_" + newId().left(8) + "." + ext;
        destination = destinationFolder + "/" + filename;
    }

    if (!QFile::copy(sourcePath, destination))
    {
        error = "Could not copy the asset into the project.";
        return false;
    }

    ProjectAsset asset;
    asset.id = newId();
    asset.name = sourceInfo.completeBaseName();
    asset.type = assetType;
    asset.path = folder + "/" + filename;
    asset.format = sourceInfo.suffix().toLower();

    assets.append(asset);
    return true;
}

bool Project::removeAsset(const QString& projectFilePath,
                          const QString& assetId,
                          QString& error)
{
    for (int i = 0; i < assets.size(); ++i)
    {
        if (assets[i].id != assetId)
            continue;

        const QString absolutePath =
            QFileInfo(projectFilePath).absolutePath() +
            "/" + assets[i].path;

        QFile::remove(absolutePath);
        assets.removeAt(i);
        return true;
    }

    error = "Asset not found.";
    return false;
}
