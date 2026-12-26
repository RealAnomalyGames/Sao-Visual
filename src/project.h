#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QJsonObject>

// -----------------------------------------------------------------------------
// Project data structures
// -----------------------------------------------------------------------------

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

// A rack is a generic, reusable container. It is not tied to an event type.
struct SpriteEventRack
{
    QString id;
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

// -----------------------------------------------------------------------------
// Project
// -----------------------------------------------------------------------------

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

    // File operations
    bool save(const QString& filePath, QString& error) const;
    static bool load(const QString& filePath,
                     Project& project,
                     QString& error);

    // Asset operations
    bool importAsset(const QString& projectFilePath,
                     const QString& sourcePath,
                     const QString& assetType,
                     QString& error);
    bool removeAsset(const QString& projectFilePath,
                     const QString& assetId,
                     QString& error);

    // Object lookup
    SpriteDefinition* findSprite(const QString& id);
    const SpriteDefinition* findSprite(const QString& id) const;
    ProjectScene* findScene(const QString& id);
    const ProjectAsset* findAsset(const QString& id) const;

    // Sprite operations
    SpriteDefinition* createSprite(const QString& name,
                                   const QString& imageAssetId = QString());
    bool removeSprite(const QString& spriteId);

    // Rack and block lookup
    SpriteEventRack* findRack(const QString& spriteId,
                              const QString& rackId);
    SpriteEventRack* findEventRack(const QString& spriteId,
                                   const QString& rackId);
    VisualBlock* findBlock(const QString& spriteId,
                           const QString& rackId,
                           const QString& blockId);

    // Block operations. Event and action blocks are both valid in every rack.
    bool addActionBlock(const QString& spriteId,
                        const QString& rackId,
                        const QString& blockType);
    bool removeActionBlock(const QString& spriteId,
                           const QString& rackId,
                           const QString& blockId);
    bool moveActionBlock(const QString& spriteId,
                         const QString& rackId,
                         int from,
                         int to);

    // General block operations retained for editor compatibility.
    bool addBlock(const QString& spriteId,
                  const QString& rackId,
                  const QString& blockType);
    bool removeBlock(const QString& spriteId,
                     const QString& rackId,
                     const QString& blockId);
    bool moveBlock(const QString& spriteId,
                   const QString& rackId,
                   const QString& blockId,
                   int direction);

    // Available visual-programming blocks
    static QStringList eventTypes();
    static QStringList actionTypes();

private:
    static SpriteEventRack createRack();
};
