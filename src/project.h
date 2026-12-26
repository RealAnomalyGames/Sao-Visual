#pragma once

#include <QString>
#include <QList>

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
    QString assetId;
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
    QList<ProjectScene> scenes;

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
};
