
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

struct VisualBlock
{
    QString id;
    QString type;
    QJsonObject parameters;
};

struct SpriteEventRack
{
    QString id;
    QString eventType;
    QList<VisualBlock> blocks;
};

struct SpriteDefinition
{
    QString id;
    QString name;
    QString imageAssetId;
    QList<SpriteEventRack> racks;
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

    bool save(const QString& filePath, QString& error) const;
    static bool load(const QString& filePath, Project& project,
                     QString& error);

    bool importAsset(const QString& projectFilePath,
                     const QString& sourcePath,
                     const QString& assetType,
                     QString& error);

    bool removeAsset(const QString& projectFilePath,
                     const QString& assetId,
                     QString& error);

    SpriteDefinition* findSprite(const QString& id);
    const SpriteDefinition* findSprite(const QString& id) const;

    ProjectScene* findScene(const QString& id);
    const ProjectAsset* findAsset(const QString& id) const;

    SpriteDefinition* createSprite(const QString& name,
                                   const QString& imageAssetId = QString());

    bool removeSprite(const QString& spriteId);

    SpriteEventRack* findRack(const QString& spriteId,
                              const QString& eventType);

    VisualBlock* findBlock(const QString& spriteId,
                           const QString& eventType,
                           const QString& blockId);

    bool addActionBlock(const QString& spriteId,
                        const QString& eventType,
                        const QString& blockType);

    bool removeActionBlock(const QString& spriteId,
                           const QString& eventType,
                           const QString& blockId);

    bool moveActionBlock(const QString& spriteId,
                         const QString& eventType,
                         int from,
                         int to);

    static QStringList eventTypes();
    static QStringList actionTypes();

private:
    static SpriteEventRack createRack(const QString& eventType);
    static VisualBlock createEventBlock(const QString& eventType);
};
