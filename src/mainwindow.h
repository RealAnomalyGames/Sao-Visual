#pragma once

#include "project.h"

#include <QMainWindow>
#include <QString>

class QAction;
class QLabel;
class QCloseEvent;
class QDockWidget;
class QMovie;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class SceneCanvas;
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

    // Main workspace
    QStackedWidget* centralStack = nullptr;
    QLabel* welcomePage = nullptr;
    SceneCanvas* sceneCanvas = nullptr;

    // Explorers
    QDockWidget* assetDock = nullptr;
    QTreeWidget* assetTree = nullptr;

    QDockWidget* spriteDock = nullptr;
    QTreeWidget* spriteTree = nullptr;

    QDockWidget* sceneDock = nullptr;
    QTreeWidget* sceneTree = nullptr;

    // File actions and standalone visual-programming editor
    QAction* saveAction = nullptr;
    QAction* saveAsAction = nullptr;
    VisualProgrammingWindow* visualProgrammingWindow = nullptr;

    // Interface construction
    void setupInterface();
    void setupMenus();
    void setupAssetDock();
    void setupSpriteDock();
    void setupSceneDock();

    // Workspace and explorer refresh
    void updateWindowTitle();
    void updateWorkspace();
    void refreshAssetExplorer();
    void refreshSpriteExplorer();
    void refreshSceneExplorer();

    // Explorer selection handlers
    void showSelectedAsset(QTreeWidgetItem* item, int column);
    void showSelectedSprite(QTreeWidgetItem* item, int column);
    void showSelectedScene(QTreeWidgetItem* item, int column);

    // Asset management
    void importAssets(const QString& assetType);
    void deleteSelectedAsset();
    void assignImageToSprite();

    // Sprite management
    void createSprite();
    void renameSprite();
    void deleteSprite();
    void placeSelectedSprite();

    // Scene management
    void createScene();
    void renameScene();
    void deleteScene();

    // Visual programming
    void openVisualProgramming();

    // Project lifecycle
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
