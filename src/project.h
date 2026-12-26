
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
};
