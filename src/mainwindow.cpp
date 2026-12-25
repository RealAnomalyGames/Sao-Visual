
#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QCloseEvent>
#include <QLineEdit>
#include <QMenu>
#include <QRegularExpression>
#include <QKeySequence>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupInterface();
    setupMenus();

    resize(1100, 700);
    setMinimumSize(800, 500);

    updateWindowTitle();

    statusBar()->showMessage("Ready");
}

void MainWindow::setupInterface()
{
    centralStack = new QStackedWidget(this);

    welcomePage = new QLabel;
    welcomePage->setAlignment(Qt::AlignCenter);
    welcomePage->setText(
        "<h1>Welcome to Sao Visual</h1>"
        "<p>Create your first game project.</p>"
    );

    auto* newButton = new QPushButton("New Project");
    auto* openButton = new QPushButton("Open Project");

    auto* welcomeLayout = new QVBoxLayout;
    welcomeLayout->addStretch();
    welcomeLayout->addWidget(
        welcomePage,
        0,
        Qt::AlignCenter
    );
    welcomeLayout->addSpacing(20);
    welcomeLayout->addWidget(
        newButton,
        0,
        Qt::AlignCenter
    );
    welcomeLayout->addWidget(
        openButton,
        0,
        Qt::AlignCenter
    );
    welcomeLayout->addStretch();

    auto* welcomeContainer = new QWidget;
    welcomeContainer->setLayout(welcomeLayout);

    workspacePage = new QLabel;
    workspacePage->setAlignment(Qt::AlignCenter);

    auto* workspaceContainer = new QWidget;
    auto* workspaceLayout = new QVBoxLayout(workspaceContainer);
    workspaceLayout->addWidget(workspacePage);

    centralStack->addWidget(welcomeContainer);
    centralStack->addWidget(workspaceContainer);

    setCentralWidget(centralStack);

    connect(newButton, &QPushButton::clicked,
            this, &MainWindow::createProject);

    connect(openButton, &QPushButton::clicked,
            this, &MainWindow::openProject);

    setStyleSheet(R"(
        QMainWindow {
            background-color: #D4D0C8;
        }

        QWidget {
            color: #000000;
        }

        QPushButton {
            background-color: #D4D0C8;
            border: 2px outset #FFFFFF;
            padding: 6px 18px;
            min-width: 120px;
        }

        QPushButton:pressed {
            border-style: inset;
        }

        QMenuBar {
            background-color: #D4D0C8;
            border-bottom: 1px solid #808080;
        }

        QMenuBar::item {
            padding: 4px 8px;
        }

        QMenuBar::item:selected {
            background-color: #000080;
            color: white;
        }

        QMenu {
            background-color: #D4D0C8;
            border: 1px solid #000000;
        }

        QMenu::item {
            padding: 5px 25px;
        }

        QMenu::item:selected {
            background-color: #000080;
            color: white;
        }

        QStatusBar {
            background-color: #D4D0C8;
            border-top: 1px solid #808080;
        }
    )");
}

void MainWindow::setupMenus()
{
    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* newAction =
        fileMenu->addAction("New Project");

    newAction->setShortcut(QKeySequence::New);

    QAction* openAction =
        fileMenu->addAction("Open Project...");

    openAction->setShortcut(QKeySequence::Open);

    fileMenu->addSeparator();

    saveAction = fileMenu->addAction("Save");
    saveAction->setShortcut(QKeySequence::Save);
    saveAction->setEnabled(false);

    saveAsAction = fileMenu->addAction("Save As...");
    saveAsAction->setShortcut(
        QKeySequence("Ctrl+Shift+S")
    );
    saveAsAction->setEnabled(false);

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction("Exit");

    connect(newAction, &QAction::triggered,
            this, &MainWindow::createProject);

    connect(openAction, &QAction::triggered,
            this, &MainWindow::openProject);

    connect(saveAction, &QAction::triggered,
            this, [this]() { saveProject(); });

    connect(saveAsAction, &QAction::triggered,
            this, [this]() { saveProjectAs(); });

    connect(exitAction, &QAction::triggered,
            this, &QWidget::close);

    QMenu* editMenu = menuBar()->addMenu("&Edit");

    QAction* undoAction = editMenu->addAction("Undo");
    undoAction->setShortcut(QKeySequence::Undo);
    undoAction->setEnabled(false);

    QAction* redoAction = editMenu->addAction("Redo");
    redoAction->setShortcut(QKeySequence::Redo);
    redoAction->setEnabled(false);

    editMenu->addSeparator();

    QAction* cutAction = editMenu->addAction("Cut");
    cutAction->setShortcut(QKeySequence::Cut);
    cutAction->setEnabled(false);

    QAction* copyAction = editMenu->addAction("Copy");
    copyAction->setShortcut(QKeySequence::Copy);
    copyAction->setEnabled(false);

    QAction* pasteAction = editMenu->addAction("Paste");
    pasteAction->setShortcut(QKeySequence::Paste);
    pasteAction->setEnabled(false);

    QMenu* viewMenu = menuBar()->addMenu("&View");

    QAction* workspaceAction =
        viewMenu->addAction("Workspace");

    QAction* assetAction =
        viewMenu->addAction("Asset Explorer");

    QAction* propertiesAction =
        viewMenu->addAction("Properties");

    workspaceAction->setEnabled(false);
    assetAction->setEnabled(false);
    propertiesAction->setEnabled(false);

    QMenu* gameMenu = menuBar()->addMenu("&Game");

    QAction* propertiesGameAction =
        gameMenu->addAction("Game Properties");

    QAction* runAction =
        gameMenu->addAction("Run Game");

    QAction* exportAction =
        gameMenu->addAction("Export");

    propertiesGameAction->setEnabled(false);
    runAction->setEnabled(false);
    exportAction->setEnabled(false);

    QMenu* helpMenu = menuBar()->addMenu("&Help");

    QAction* aboutAction =
        helpMenu->addAction("About Sao Visual");

    connect(aboutAction, &QAction::triggered,
            this, &MainWindow::showAbout);
}

void MainWindow::updateWindowTitle()
{
    QString title = "Sao Visual";

    if (projectOpen)
    {
        title += " - " + project.name;
    }

    if (modified)
    {
        title += " *";
    }

    setWindowTitle(title);
}

void MainWindow::updateWorkspace()
{
    workspacePage->setText(
        QString(
            "<h2>%1</h2>"
            "<p>Project opened successfully.</p>"
            "<p>Project file: %2</p>"
            "<p>Resolution: %3 x %4 grids</p>"
            "<p>Steps per second: %5</p>"
            "<p>Workspace features will be added in future milestones.</p>"
        )
        .arg(project.name.toHtmlEscaped())
        .arg(projectFilePath.toHtmlEscaped())
        .arg(project.resolutionWidth)
        .arg(project.resolutionHeight)
        .arg(project.stepsPerSecond)
    );

    centralStack->setCurrentIndex(1);
}

bool MainWindow::confirmDiscardChanges()
{
    if (!modified)
    {
        return true;
    }

    QMessageBox::StandardButton result =
        QMessageBox::warning(
            this,
            "Unsaved Changes",
            "This project has unsaved changes.\n"
            "Do you want to save them before continuing?",
            QMessageBox::Save |
            QMessageBox::Discard |
            QMessageBox::Cancel,
            QMessageBox::Save
        );

    if (result == QMessageBox::Save)
    {
        return saveProject();
    }

    if (result == QMessageBox::Discard)
    {
        return true;
    }

    return false;
}

bool MainWindow::saveProject()
{
    if (!projectOpen)
    {
        return false;
    }

    if (projectFilePath.isEmpty())
    {
        return saveProjectAs();
    }

    QString error;

    if (!project.save(projectFilePath, error))
    {
        QMessageBox::critical(
            this,
            "Save Error",
            error
        );

        return false;
    }

    setModified(false);

    statusBar()->showMessage(
        "Project saved successfully.",
        3000
    );

    return true;
}

bool MainWindow::saveProjectAs()
{
    if (!projectOpen)
    {
        return false;
    }

    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Project As",
        projectFilePath.isEmpty()
            ? project.name + ".svproj"
            : projectFilePath,
        "Sao Visual Projects (*.svproj)"
    );

    if (filePath.isEmpty())
    {
        return false;
    }

    if (!filePath.endsWith(
            ".svproj",
            Qt::CaseInsensitive))
    {
        filePath += ".svproj";
    }

    QString error;

    if (!project.save(filePath, error))
    {
        QMessageBox::critical(
            this,
            "Save Error",
            error
        );

        return false;
    }

    projectFilePath = QFileInfo(filePath).absoluteFilePath();

    setModified(false);

    statusBar()->showMessage(
        "Project saved successfully.",
        3000
    );

    return true;
}

void MainWindow::createProject()
{
    if (!confirmDiscardChanges())
    {
        return;
    }

    QString parentDirectory =
        QFileDialog::getExistingDirectory(
            this,
            "Choose Project Location"
        );

    if (parentDirectory.isEmpty())
    {
        return;
    }

    bool accepted = false;

    QString projectName = QInputDialog::getText(
        this,
        "New Project",
        "Project Name:",
        QLineEdit::Normal,
        "My Game",
        &accepted
    );

    if (!accepted)
    {
        return;
    }

    projectName = projectName.trimmed();

    if (projectName.isEmpty()
        || projectName == "."
        || projectName == ".."
        || projectName.contains(
            QRegularExpression(R"([<>:"/\\|?*\x00-\x1F])")
        )
        || projectName.endsWith('.')
        || projectName.endsWith(' '))
    {
        QMessageBox::warning(
            this,
            "Invalid Project Name",
            "Please enter a valid Windows folder name."
        );

        return;
    }

    QDir parent(parentDirectory);

    if (parent.exists(projectName))
    {
        QMessageBox::warning(
            this,
            "Project Already Exists",
            "A folder with this name already exists."
        );

        return;
    }

    QString projectDirectory =
        parent.filePath(projectName);

    if (!parent.mkdir(projectName))
    {
        QMessageBox::critical(
            this,
            "Project Error",
            "Could not create the project directory."
        );

        return;
    }

    Project newProject;
    newProject.name = projectName;

    QString newFilePath =
        QDir(projectDirectory).filePath(
            projectName + ".svproj"
        );

    QString error;

    if (!newProject.save(newFilePath, error))
    {
        QMessageBox::critical(
            this,
            "Project Error",
            error
        );

        return;
    }

    project = newProject;
    projectFilePath = QFileInfo(newFilePath).absoluteFilePath();

    projectOpen = true;
    setModified(false);

    updateWorkspace();
    updateWindowTitle();

    saveAction->setEnabled(true);
    saveAsAction->setEnabled(true);

    statusBar()->showMessage(
        "New project created successfully.",
        4000
    );
}

void MainWindow::openProject()
{
    if (!confirmDiscardChanges())
    {
        return;
    }

    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Sao Visual Project",
        QString(),
        "Sao Visual Projects (*.svproj)"
    );

    if (filePath.isEmpty())
    {
        return;
    }

    loadProject(filePath);
}

void MainWindow::loadProject(const QString& filePath)
{
    Project loadedProject;
    QString error;

    if (!Project::load(filePath, loadedProject, error))
    {
        QMessageBox::critical(
            this,
            "Project Loading Error",
            error
        );

        return;
    }

    project = loadedProject;
    projectFilePath = QFileInfo(filePath).absoluteFilePath();

    projectOpen = true;
    setModified(false);

    updateWorkspace();
    updateWindowTitle();

    saveAction->setEnabled(true);
    saveAsAction->setEnabled(true);

    statusBar()->showMessage(
        "Project opened successfully.",
        4000
    );
}

void MainWindow::setModified(bool value)
{
    modified = value;
    updateWindowTitle();
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        "About Sao Visual",
        "<h2>Sao Visual</h2>"
        "<p>Version 1.0.0</p>"
        "<p>A visual game development application.</p>"
        "<p>Developed by Neptune Corporation.</p>"
    );
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (confirmDiscardChanges())
    {
        event->accept();
    }
    else
    {
        event->ignore();
    }
}
