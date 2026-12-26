#pragma once

#include "project.h"

#include <QMainWindow>
#include <QString>

class QLabel;
class QStackedWidget;
class QAction;
class QCloseEvent;
class QDockWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QMovie;
class QComboBox;
class QListWidget;
class QLineEdit;
class QPlainTextEdit;
class SceneCanvas;
class QPushButton;
class VisualProgrammingWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    Project project;
    QString projectFilePath;

    bool projectOpen = false;
    bool modified = false;

    QString currentSceneId;
    QString selectedSpriteId;
    QString selectedEventType = "create";

    QStackedWidget* centralStack = nullptr;
    QLabel* welcomePage = nullptr;
    SceneCanvas* sceneCanvas = nullptr;

    QDockWidget* assetDock = nullptr;
    QTreeWidget* assetTree = nullptr;

    QDockWidget* spriteDock = nullptr;
    QTreeWidget* spriteTree = nullptr;

    QDockWidget* sceneDock = nullptr;
    QTreeWidget* sceneTree = nullptr;

    QDockWidget* programmingDock = nullptr;
    QComboBox* eventCombo = nullptr;
    QListWidget* blockList = nullptr;
    QComboBox* blockTypeCombo = nullptr;
    QLineEdit* triggerTargetEdit = nullptr;
    QPlainTextEdit* parameterEditor = nullptr;

    QAction* saveAction = nullptr;
    QAction* saveAsAction = nullptr;
    VisualProgrammingWindow* visualProgrammingWindow = nullptr;

    void setupInterface();
    void setupMenus();
    void setupAssetDock();
    void setupSpriteDock();
    void setupSceneDock();
    void setupProgrammingDock();

    void updateWindowTitle();
    void updateWorkspace();

    void refreshAssetExplorer();
    void refreshSpriteExplorer();
    void refreshSceneExplorer();
    void refreshProgrammingEditor();

    void showSelectedAsset(QTreeWidgetItem* item, int column);
    void showSelectedSprite(QTreeWidgetItem* item, int column);
    void showSelectedScene(QTreeWidgetItem* item, int column);

    void importAssets(const QString& assetType);
    void deleteSelectedAsset();
    void assignImageToSprite();

    void createSprite();
    void renameSprite();
    void deleteSprite();
    void placeSelectedSprite();

    void createScene();
    void renameScene();
    void deleteScene();
    void openVisualProgramming();

    void addProgrammingBlock();
    void deleteProgrammingBlock();
    void moveProgrammingBlock(int direction);
    void saveBlockParameters();
    void saveEventTrigger();

    bool confirmDiscardChanges();
    bool saveProject();
    bool saveProjectAs();

    void createProject();
    void openProject();
    void loadProject(const QString& filePath);

    void setModified(bool value);

private slots:
    void showAbout();
};
