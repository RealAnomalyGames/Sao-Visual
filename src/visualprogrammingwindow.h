#pragma once

#include "project.h"

#include <QMainWindow>
#include <QString>

class QComboBox;
class QFormLayout;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QWidget;

// Standalone editor for a sprite's six reusable visual-programming racks.
class VisualProgrammingWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit VisualProgrammingWindow(Project* project,
                                     QWidget* parent = nullptr);

signals:
    void projectModified();

private:
    Project* project = nullptr;

    QComboBox* spriteSelector = nullptr;
    QComboBox* rackSelector = nullptr;

    QListWidget* blockPalette = nullptr;
    QListWidget* rackBlocks = nullptr;

    QWidget* parameterContainer = nullptr;
    QFormLayout* parameterLayout = nullptr;
    QLabel* selectedBlockLabel = nullptr;

    QString selectedSpriteId;
    QString selectedRackId;
    QString selectedBlockId;

    // Interface construction and refresh
    void setupInterface();
    void refreshSprites();
    void refreshRacks();
    void refreshBlocks();
    void refreshParameters();

    // Sprite management
    void createSprite();
    void renameSprite();
    void deleteSprite();

    // Rack block management
    void addBlock(const QString& type);
    void deleteBlock();
    void moveBlockUp();
    void moveBlockDown();
    void selectBlock(QListWidgetItem* item);

    // Block parameter editing
    void saveParameters();

    // Display helpers
    QString blockDisplayName(const QString& type) const;
    QString blockDescription(const QString& type) const;
    QString eventDisplayName(const QString& type) const;
    QString iconPath(const QString& type) const;
};
