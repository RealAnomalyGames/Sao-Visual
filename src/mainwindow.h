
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

    QStackedWidget* centralStack = nullptr;
    QLabel* welcomePage = nullptr;
    QLabel* workspacePage = nullptr;

    QDockWidget* assetDock = nullptr;
    QTreeWidget* assetTree = nullptr;

    QLabel* assetPreview = nullptr;
    QLabel* assetDetails = nullptr;

    QMovie* previewMovie = nullptr;

    QAction* saveAction = nullptr;
    QAction* saveAsAction = nullptr;
    QAction* assetExplorerAction = nullptr;

    void setupInterface();
    void setupMenus();
    void updateWindowTitle();
    void updateWorkspace();

    void refreshAssetExplorer();
    void showSelectedAsset(
        QTreeWidgetItem* item,
        int column
    );

    void importAssets(const QString& assetType);
    void deleteSelectedAsset();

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
