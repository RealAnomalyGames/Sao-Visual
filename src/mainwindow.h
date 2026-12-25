
#pragma once

#include "project.h"

#include <QMainWindow>
#include <QString>

class QLabel;
class QStackedWidget;
class QAction;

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

    QAction* saveAction = nullptr;
    QAction* saveAsAction = nullptr;

    void setupInterface();
    void setupMenus();
    void updateWindowTitle();
    void updateWorkspace();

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
