
#pragma once

#include <QString>
#include <QList>
#include <QJsonObject>

// --------------------------------------------------
// ASSETS
// --------------------------------------------------

struct ProjectAsset
{
    QString id;
    QString name;
    QString type;
    QString path;
    QString format;
};

// --------------------------------------------------
// VISUAL PROGRAMMING
// --------------------------------------------------

struct VisualBlock
{
    QString id;
    QString type;
    QJsonObject parameters;
};

struct SpriteEventRack
{
    QString eventType;

    // Used by On Mouse, On Keyboard and On Collision.
    QString triggerTarget;

    QList<VisualBlock> blocks;
};

// --------------------------------------------------
// SPRITE DEFINITIONS
// --------------------------------------------------

struct SpriteDefinition
{
    QString id;
    QString name;

    // Empty means this sprite has no visual image.
    QString imageAssetId;

    QList<SpriteEventRack> eventRacks;
};

// --------------------------------------------------
// SCENE OBJECTS
// --------------------------------------------------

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

// --------------------------------------------------
// PROJECT
// --------------------------------------------------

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
    QList<SpriteDefinition> sprites;
    QList<ProjectScene> scenes;

    Project();

    // Project file operations.
    bool save(const QString& filePath, QString& error) const;

    static bool load(
        const QString& filePath,
        Project& project,
        QString& error
    );

    // Asset operations.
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

    // Sprite operations.
    SpriteDefinition* createSprite(const QString& name);

    bool removeSprite(const QString& spriteId);

    SpriteDefinition* findSprite(const QString& spriteId);

    const SpriteDefinition* findSprite(
        const QString& spriteId
    ) const;

    // Visual programming operations.
    SpriteEventRack* findEventRack(
        const QString& spriteId,
        const QString& eventType
    );

    VisualBlock* findBlock(
        const QString& spriteId,
        const QString& eventType,
        const QString& blockId
    );

    bool addBlock(
        const QString& spriteId,
        const QString& eventType,
        const QString& blockType,
        const QJsonObject& parameters = QJsonObject()
    );

    bool removeBlock(
        const QString& spriteId,
        const QString& eventType,
        const QString& blockId
    );

    // Scene operations.
    ProjectScene* findScene(const QString& sceneId);

    const ProjectAsset* findAsset(
        const QString& assetId
    ) const;
};
