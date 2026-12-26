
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
    QString newId()
    {
        return QUuid::createUuid().toString(
            QUuid::WithoutBraces
        );
    }

    QString assetDirectory(const QString& type)
    {
        if (type == "sprite")
            return "assets/sprites";

        if (type == "background")
            return "assets/backgrounds";

        if (type == "sound")
            return "assets/sounds";

        return {};
    }

    bool isSupportedAsset(
        const QString& type,
        const QString& extension
    )
    {
        const QString ext = extension.toLower();

        if (type == "sprite" || type == "background")
        {
            return ext == "png"
                || ext == "bmp"
                || ext == "gif";
        }

        if (type == "sound")
        {
            return ext == "wav"
                || ext == "mp3"
                || ext == "ogg";
        }

        return false;
    }

    QStringList eventTypes()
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

    QStringList actionTypes()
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

    SpriteDefinition makeSprite(
        const QString& name,
        const QString& imageAssetId = {}
    )
    {
        SpriteDefinition sprite;

        sprite.id = newId();
        sprite.name = name;
        sprite.imageAssetId = imageAssetId;

        for (const QString& eventType : eventTypes())
        {
            SpriteEventRack rack;
            rack.eventType = eventType;
            sprite.eventRacks.append(rack);
        }

        return sprite;
    }

    QJsonObject blockToJson(const VisualBlock& block)
    {
        QJsonObject object;

        object["id"] = block.id;
        object["type"] = block.type;
        object["parameters"] = block.parameters;

        return object;
    }

    QJsonObject spriteToJson(
        const SpriteDefinition& sprite
    )
    {
        QJsonObject object;

        object["id"] = sprite.id;
        object["name"] = sprite.name;
        object["image_asset_id"] = sprite.imageAssetId;

        QJsonObject events;

        for (const SpriteEventRack& rack : sprite.eventRacks)
        {
            QJsonObject eventObject;
            QJsonArray blocks;

            eventObject["trigger_target"] = rack.triggerTarget;

            for (const VisualBlock& block : rack.blocks)
                blocks.append(blockToJson(block));

            eventObject["blocks"] = blocks;

            events[rack.eventType] = eventObject;
        }

        object["events"] = events;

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
        sprite.imageAssetId =
            object["image_asset_id"].toString();

        if (sprite.id.isEmpty() || sprite.name.isEmpty())
        {
            error = "A sprite definition has an invalid ID or name.";
            return false;
        }

        QJsonObject events = object["events"].toObject();

        for (const QString& eventType : eventTypes())
        {
            SpriteEventRack rack;
            rack.eventType = eventType;

            QJsonObject eventObject =
                events[eventType].toObject();

            rack.triggerTarget =
                eventObject["trigger_target"].toString();

            QJsonArray blocks =
                eventObject["blocks"].toArray();

            for (const QJsonValue& value : blocks)
            {
                if (!value.isObject())
                    continue;

                QJsonObject blockObject = value.toObject();

                VisualBlock block;

                block.id = blockObject["id"].toString();
                block.type = blockObject["type"].toString();
                block.parameters =
                    blockObject["parameters"].toObject();

                if (block.id.isEmpty()
                    || !actionTypes().contains(block.type))
                {
                    error = "A sprite contains an invalid visual block.";
                    return false;
                }

                rack.blocks.append(block);
            }

            sprite.eventRacks.append(rack);
        }

        return true;
    }
}

// --------------------------------------------------
// CONSTRUCTOR
// --------------------------------------------------

Project::Project()
{
    ProjectScene mainScene;

    mainScene.id = newId();
    mainScene.name = "Main";

    scenes.append(mainScene);
}

// --------------------------------------------------
// SAVE PROJECT
// --------------------------------------------------

bool Project::save(
    const QString& filePath,
    QString& error
) const
{
    QFileInfo info(filePath);

    QDir directory(info.absolutePath());

    if (!directory.exists()
        && !directory.mkpath("."))
    {
        error = "Could not create the project directory.";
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

    // Assets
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

    // Sprite definitions and visual programming
    QJsonArray spriteArray;

    for (const SpriteDefinition& sprite : sprites)
        spriteArray.append(spriteToJson(sprite));

    root["sprites"] = spriteArray;

    // Scenes
    QJsonArray sceneArray;

    for (const ProjectScene& scene : scenes)
    {
        QJsonObject sceneObject;

        sceneObject["id"] = scene.id;
        sceneObject["name"] = scene.name;

        QJsonArray instanceArray;

        for (const SceneSpriteInstance& instance : scene.sprites)
        {
            QJsonObject instanceObject;

            instanceObject["id"] = instance.id;
            instanceObject["sprite_id"] = instance.spriteId;
            instanceObject["x"] = instance.x;
            instanceObject["y"] = instance.y;

            instanceArray.append(instanceObject);
        }

        sceneObject["sprites"] = instanceArray;
        sceneArray.append(sceneObject);
    }

    root["scenes"] = sceneArray;

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        error = file.errorString();
        return false;
    }

    file.write(
        QJsonDocument(root).toJson(QJsonDocument::Indented)
    );

    if (!file.commit())
    {
        error = file.errorString();
        return false;
    }

    error.clear();
    return true;
}

// --------------------------------------------------
// LOAD PROJECT
// --------------------------------------------------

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

    QJsonDocument document = QJsonDocument::fromJson(
        file.readAll(),
        &parseError
    );

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject())
    {
        error = "The project file contains invalid JSON.";
        return false;
    }

    QJsonObject root = document.object();

    Project loaded;

    loaded.name = root["name"].toString("Untitled");
    loaded.description = root["description"].toString();
    loaded.author = root["author"].toString();
    loaded.version = root["version"].toString("1.0");

    loaded.resolutionWidth =
        root["resolution_width"].toInt(20);

    loaded.resolutionHeight =
        root["resolution_height"].toInt(16);

    loaded.gridSize =
        root["grid_size"].toInt(20);

    loaded.stepsPerSecond =
        root["steps_per_second"].toInt(10);

    if (loaded.resolutionWidth <= 0
        || loaded.resolutionHeight <= 0
        || loaded.gridSize <= 0
        || loaded.stepsPerSecond <= 0)
    {
        error = "The project contains invalid game properties.";
        return false;
    }

    // Load assets
    QJsonArray assetArray = root["assets"].toArray();

    for (const QJsonValue& value : assetArray)
    {
        if (!value.isObject())
            continue;

        QJsonObject object = value.toObject();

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
            error = "The project contains an invalid asset.";
            return false;
        }

        loaded.assets.append(asset);
    }

    // Load sprite definitions.
    QJsonArray spriteArray = root["sprites"].toArray();

    for (const QJsonValue& value : spriteArray)
    {
        if (!value.isObject())
            continue;

        SpriteDefinition sprite;

        if (!spriteFromJson(value.toObject(), sprite, error))
            return false;

        if (!sprite.imageAssetId.isEmpty())
        {
            const ProjectAsset* image =
                loaded.findAsset(sprite.imageAssetId);

            if (!image || image->type != "sprite")
            {
                error = "A sprite references an invalid image asset.";
                return false;
            }
        }

        loaded.sprites.append(sprite);
    }

    // Load scenes.
    QJsonArray sceneArray = root["scenes"].toArray();

    if (!sceneArray.isEmpty())
    {
        loaded.scenes.clear();

        for (const QJsonValue& value : sceneArray)
        {
            if (!value.isObject())
                continue;

            QJsonObject object = value.toObject();

            ProjectScene scene;

            scene.id = object["id"].toString();
            scene.name = object["name"].toString();

            if (scene.id.isEmpty() || scene.name.isEmpty())
            {
                error = "The project contains an invalid scene.";
                return false;
            }

            QJsonArray instanceArray =
                object["sprites"].toArray();

            for (const QJsonValue& instanceValue : instanceArray)
            {
                if (!instanceValue.isObject())
                    continue;

                QJsonObject instanceObject =
                    instanceValue.toObject();

                SceneSpriteInstance instance;

                instance.id =
                    instanceObject["id"].toString();

                // Version 2 uses sprite_id.
                instance.spriteId =
                    instanceObject["sprite_id"].toString();

                // Migration from M3: instances used asset_id.
                if (instance.spriteId.isEmpty())
                {
                    QString oldAssetId =
                        instanceObject["asset_id"].toString();

                    if (!oldAssetId.isEmpty())
                    {
                        SpriteDefinition* migratedSprite = nullptr;

                        for (SpriteDefinition& existing : loaded.sprites)
                        {
                            if (existing.imageAssetId == oldAssetId)
                            {
                                migratedSprite = &existing;
                                break;
                            }
                        }

                        if (!migratedSprite)
                        {
                            const ProjectAsset* oldAsset =
                                loaded.findAsset(oldAssetId);

                            if (!oldAsset || oldAsset->type != "sprite")
                            {
                                error = "An old scene instance references an invalid sprite asset.";
                                return false;
                            }

                            loaded.sprites.append(
                                makeSprite(oldAsset->name, oldAssetId)
                            );

                            migratedSprite = &loaded.sprites.last();
                        }

                        instance.spriteId = migratedSprite->id;
                    }
                }

                instance.x = instanceObject["x"].toInt();
                instance.y = instanceObject["y"].toInt();

                if (instance.id.isEmpty()
                    || instance.spriteId.isEmpty()
                    || !loaded.findSprite(instance.spriteId))
                {
                    error = "A scene contains an invalid sprite instance.";
                    return false;
                }

                scene.sprites.append(instance);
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

    error.clear();
    return true;
}

// --------------------------------------------------
// IMPORT ASSET
// --------------------------------------------------

bool Project::importAsset(
    const QString& projectFilePath,
    const QString& sourcePath,
    const QString& assetType,
    QString& error
)
{
    const QString destinationDirectory =
        assetDirectory(assetType);

    if (destinationDirectory.isEmpty())
    {
        error = "Unknown asset type.";
        return false;
    }

    QFileInfo sourceInfo(sourcePath);

    if (!sourceInfo.exists() || !sourceInfo.isFile())
    {
        error = "The selected asset does not exist.";
        return false;
    }

    const QString extension =
        sourceInfo.suffix().toLower();

    if (!isSupportedAsset(assetType, extension))
    {
        error = "This file format is not supported for this asset type.";
        return false;
    }

    QDir projectDirectory(
        QFileInfo(projectFilePath).absolutePath()
    );

    const QString relativeDirectory = destinationDirectory;

    if (!projectDirectory.mkpath(relativeDirectory))
    {
        error = "Could not create the asset directory.";
        return false;
    }

    QString fileName = sourceInfo.fileName();
    QString destinationPath =
        projectDirectory.filePath(
            relativeDirectory + "/" + fileName
        );

    QString baseName = sourceInfo.completeBaseName();
    int suffix = 2;

    while (QFileInfo::exists(destinationPath))
    {
        fileName = baseName
            + "_"
            + QString::number(suffix++)
            + "."
            + extension;

        destinationPath =
            projectDirectory.filePath(
                relativeDirectory + "/" + fileName
            );
    }

    if (!QFile::copy(sourcePath, destinationPath))
    {
        error = "Could not copy the selected asset into the project.";
        return false;
    }

    ProjectAsset asset;

    asset.id = newId();
    asset.name = sourceInfo.completeBaseName();
    asset.type = assetType;
    asset.path = relativeDirectory + "/" + fileName;
    asset.format = extension;

    assets.append(asset);

    error.clear();
    return true;
}

// --------------------------------------------------
// REMOVE ASSET
// --------------------------------------------------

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
            error = "This image is assigned to a sprite. Remove or change that sprite's image first.";
            return false;
        }
    }

    for (int i = 0; i < assets.size(); ++i)
    {
        if (assets[i].id != assetId)
            continue;

        const QString absolutePath =
            QDir(QFileInfo(projectFilePath).absolutePath())
                .filePath(assets[i].path);

        if (QFileInfo::exists(absolutePath)
            && !QFile::remove(absolutePath))
        {
            error = "Could not delete the asset file.";
            return false;
        }

        assets.removeAt(i);

        error.clear();
        return true;
    }

    error = "The requested asset was not found.";
    return false;
}

// --------------------------------------------------
// SPRITE OPERATIONS
// --------------------------------------------------

SpriteDefinition* Project::createSprite(
    const QString& spriteName
)
{
    if (spriteName.trimmed().isEmpty())
        return nullptr;

    for (const SpriteDefinition& existing : sprites)
    {
        if (existing.name.compare(
            spriteName.trimmed(),
            Qt::CaseInsensitive
        ) == 0)
        {
            return nullptr;
        }
    }

    sprites.append(makeSprite(spriteName.trimmed()));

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

SpriteDefinition* Project::findSprite(
    const QString& spriteId
)
{
    for (SpriteDefinition& sprite : sprites)
    {
        if (sprite.id == spriteId)
            return &sprite;
    }

    return nullptr;
}

const SpriteDefinition* Project::findSprite(
    const QString& spriteId
) const
{
    for (const SpriteDefinition& sprite : sprites)
    {
        if (sprite.id == spriteId)
            return &sprite;
    }

    return nullptr;
}

// --------------------------------------------------
// VISUAL PROGRAMMING
// --------------------------------------------------

SpriteEventRack* Project::findEventRack(
    const QString& spriteId,
    const QString& eventType
)
{
    SpriteDefinition* sprite = findSprite(spriteId);

    if (!sprite)
        return nullptr;

    for (SpriteEventRack& rack : sprite->eventRacks)
    {
        if (rack.eventType == eventType)
            return &rack;
    }

    return nullptr;
}

VisualBlock* Project::findBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockId
)
{
    SpriteEventRack* rack =
        findEventRack(spriteId, eventType);

    if (!rack)
        return nullptr;

    for (VisualBlock& block : rack->blocks)
    {
        if (block.id == blockId)
            return &block;
    }

    return nullptr;
}

bool Project::addBlock(
    const QString& spriteId,
    const QString& eventType,
    const QString& blockType,
    const QJsonObject& parameters
)
{
    if (!actionTypes().contains(blockType))
        return false;

    SpriteEventRack* rack =
        findEventRack(spriteId, eventType);

    if (!rack)
        return false;

    VisualBlock block;

    block.id = newId();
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
    SpriteEventRack* rack =
        findEventRack(spriteId, eventType);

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

// --------------------------------------------------
// SCENE OPERATIONS
// --------------------------------------------------

ProjectScene* Project::findScene(
    const QString& sceneId
)
{
    for (ProjectScene& scene : scenes)
    {
        if (scene.id == sceneId)
            return &scene;
    }

    return nullptr;
}

const ProjectAsset* Project::findAsset(
    const QString& assetId
) const
{
    for (const ProjectAsset& asset : assets)
    {
        if (asset.id == assetId)
            return &asset;
    }

    return nullptr;
}
