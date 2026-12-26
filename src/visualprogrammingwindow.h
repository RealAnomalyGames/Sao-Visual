
#pragma once

#include "project.h"

#include <QMainWindow>

class QComboBox;
class QListWidget;
class QListWidgetItem;
class QFormLayout;
class QWidget;

class VisualProgrammingWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit VisualProgrammingWindow(
        Project* project,
        QWidget* parent = nullptr
    );

signals:
    void projectModified();

private:
    Project* project = nullptr;

    QComboBox* spriteSelector = nullptr;
    QComboBox* rackSelector = nullptr;
    QComboBox* eventSelector = nullptr;

    QListWidget* rackList = nullptr;
    QListWidget* blockPalette = nullptr;

    QWidget* parameterContainer = nullptr;
    QFormLayout* parameterLayout = nullptr;

    QString selectedRackId;
    QString selectedBlockId;

    void setupInterface();
    void refreshSprites();
    void refreshRacks();
    void refreshBlocks();
    void refreshParameters();

    void createRack();
    void deleteRack();
    void assignRack();
    void unassignRack();

    void addBlock(const QString& type);
    void deleteBlock();
    void saveParameters();

    void selectBlock(QListWidgetItem* item);

    QString blockDescription(const QString& type) const;
    QString blockDisplayName(const QString& type) const;
    QString eventDisplayName(const QString& type) const;
};
