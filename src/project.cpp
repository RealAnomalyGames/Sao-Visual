
#include "project.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSaveFile>

bool Project::save(const QString& filePath, QString& error) const
{
    QFileInfo info(filePath);
    QDir directory(info.absolutePath());

    if (!directory.exists() && !directory.mkpath("."))
    {
        error = "Could not create the project directory.";
        return false;
    }

    QJsonObject resolution;
    resolution["width"] = resolutionWidth;
    resolution["height"] = resolutionHeight;
    resolution["grid_size"] = gridSize;

    QJsonObject root;
    root["format_version"] = 1;
    root["name"] = name;
    root["description"] = description;
    root["author"] = author;
    root["version"] = version;
    root["resolution"] = resolution;
    root["steps_per_second"] = stepsPerSecond;

    QJsonDocument document(root);

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly))
    {
        error = "Could not open the project file for writing:\n"
                + file.errorString();
        return false;
    }

    file.write(document.toJson(QJsonDocument::Indented));

    if (!file.commit())
    {
        error = "Could not save the project file:\n"
                + file.errorString();
        return false;
    }

    const QStringList directories = {
        "assets/sprites",
        "assets/backgrounds",
        "assets/sounds",
        "scenes"
    };

    for (const QString& path : directories)
    {
        if (!directory.mkpath(path))
        {
            error = "Could not create project directory: " + path;
            return false;
        }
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
        error = "Could not open the project file:\n"
                + file.errorString();
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError)
    {
        error = "Invalid project JSON:\n" + parseError.errorString();
        return false;
    }

    if (!document.isObject())
    {
        error = "The project file does not contain a valid JSON object.";
        return false;
    }

    QJsonObject root = document.object();

    if (root["format_version"].toInt(-1) != 1)
    {
        error = "Unsupported or missing project format version.";
        return false;
    }

    if (!root["name"].isString()
        || !root["description"].isString()
        || !root["author"].isString()
        || !root["version"].isString()
        || !root["resolution"].isObject()
        || !root["steps_per_second"].isDouble())
    {
        error = "The project file is missing required properties.";
        return false;
    }

    QJsonObject resolution = root["resolution"].toObject();

    if (!resolution["width"].isDouble()
        || !resolution["height"].isDouble()
        || !resolution["grid_size"].isDouble())
    {
        error = "The project resolution settings are invalid.";
        return false;
    }

    Project loaded;

    loaded.name = root["name"].toString();
    loaded.description = root["description"].toString();
    loaded.author = root["author"].toString();
    loaded.version = root["version"].toString();

    loaded.resolutionWidth = resolution["width"].toInt();
    loaded.resolutionHeight = resolution["height"].toInt();
    loaded.gridSize = resolution["grid_size"].toInt();

    loaded.stepsPerSecond =
        root["steps_per_second"].toInt();

    if (loaded.name.trimmed().isEmpty()
        || loaded.resolutionWidth <= 0
        || loaded.resolutionHeight <= 0
        || loaded.gridSize <= 0
        || loaded.stepsPerSecond <= 0)
    {
        error = "The project contains invalid property values.";
        return false;
    }

    project = loaded;
    return true;
}
