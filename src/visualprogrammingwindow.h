
#pragma once

#include "project.h"

#include <QMainWindow>

class QComboBox;
class QListWidget;
class QListWidgetItem;
class QFormLayout;
class QWidget;
class QLabel;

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
    QString selectedEventType;
    QString selectedBlockId;

    void setupInterface();
    void refreshSprites();
    void refreshRacks();
    void refreshBlocks();
    void refreshParameters();

    void createSprite();
    void renameSprite();
    void deleteSprite();

    void addBlock(const QString& type);
    void deleteBlock();
    void moveBlockUp();
    void moveBlockDown();
    void saveParameters();

    void selectBlock(QListWidgetItem* item);

    QString blockDisplayName(const QString& type) const;
    QString blockDescription(const QString& type) const;
    QString eventDisplayName(const QString& type) const;
    QString iconPath(const QString& type) const;
};
