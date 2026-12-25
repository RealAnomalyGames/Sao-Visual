#pragma once

#include <QString>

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

    bool save(const QString& filePath, QString& error) const;

    static bool load(
        const QString& filePath,
        Project& project,
        QString& error
    );
};
