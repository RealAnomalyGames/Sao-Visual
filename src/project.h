
#pragma once

#include <QString>
#include <QList>
#include <QJsonObject>

struct ProjectAsset
{
    QString id;
    QString name;
    QString type;
    QString path;
    QString format;
};

struct SceneSpriteInstance
{
    QString id;
    QString spriteId;
    int x = 0;
    int y = 0;
};

struct ProjectScene
{
    QString id;
    QString name;
    QList<SceneSpriteInstance> sprites;
};

struct SpriteDefinition
{
    QString id;
    QString name;
    QString imageAssetId;
    QList<QString> eventRackIds;
};

struct VisualBlock
{
    QString id;
    QString type;
    QJsonObject parameters;
};

struct SpriteEventRack
{
    QString id;
    QString name;
    QString eventType;
    QString triggerTarget;
    QList<QString> assignedSpriteIds;
    QList<VisualBlock> blocks;
};

class Project
{
public:
    QString name = "Untitled";
    QString description;
    QString author;
    QString version = "1.0";

    int resolutionWidth = 20;
    int resolutionHeight = 16;
    int gridSize = 20;
    int stepsPerSecond = 10;

    QList<ProjectAsset> assets;
    QList<ProjectScene> scenes;
    QList<SpriteDefinition> sprites;
    QList<SpriteEventRack> eventRacks;

    Project();

    bool save(const QString& filePath, QString& error) const;

    static bool load(
        const QString& filePath,
        Project& project,
        QString& error
    );

    bool importAsset(
        const QString& projectFilePath,
        const QString& sourcePath,
        const QString& assetType,
        QString& error
    );

    bool removeAsset(
        const QString& projectFilePath,
        const QString& assetId,
        QString& error
    );

    ProjectScene* findScene(const QString& sceneId);
    const ProjectAsset* findAsset(const QString& assetId) const;

    SpriteDefinition* findSprite(const QString& spriteId);
    const SpriteDefinition* findSprite(const QString& spriteId) const;

    SpriteEventRack* findEventRack(const QString& rackId);
    const SpriteEventRack* findEventRack(const QString& rackId) const;

    SpriteEventRack* createEventRack(
        const QString& name,
        const QString& eventType
    );

    bool assignRackToSprite(
        const QString& rackId,
        const QString& spriteId
    );

    bool unassignRackFromSprite(
        const QString& rackId,
        const QString& spriteId
    );

    bool removeEventRack(const QString& rackId);

    SpriteDefinition* createSprite(const QString& name);
    bool removeSprite(const QString& spriteId);

    bool addBlock(
        const QString& rackId,
        const QString& blockType
    );

    bool removeBlock(
        const QString& rackId,
        const QString& blockId
    );

    bool moveBlock(
        const QString& rackId,
        const QString& blockId,
        int direction
    );
};
