
#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMovie>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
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

    // Welcome page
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

    // Workspace page
    auto* workspaceContainer = new QWidget;
    auto* workspaceLayout = new QVBoxLayout(workspaceContainer);

    workspacePage = new QLabel;
    workspacePage->setAlignment(Qt::AlignCenter);
    workspacePage->setWordWrap(true);

    assetPreview = new QLabel("Select an asset to preview it.");

    assetPreview->setAlignment(Qt::AlignCenter);
    assetPreview->setMinimumSize(400, 280);
    assetPreview->setStyleSheet(
        "QLabel {"
        "background-color: #FFFFFF;"
        "border: 2px inset #808080;"
        "}"
    );

    assetDetails = new QLabel;
    assetDetails->setAlignment(Qt::AlignCenter);
    assetDetails->setWordWrap(true);

    workspaceLayout->addWidget(workspacePage);
    workspaceLayout->addWidget(assetPreview, 1);
    workspaceLayout->addWidget(assetDetails);

    centralStack->addWidget(welcomeContainer);
    centralStack->addWidget(workspaceContainer);

    setCentralWidget(centralStack);

    // Asset Explorer dock
    assetDock = new QDockWidget("Asset Explorer", this);
    assetDock->setObjectName("AssetExplorerDock");
    assetDock->setAllowedAreas(
        Qt::LeftDockWidgetArea |
        Qt::RightDockWidgetArea
    );

    auto* assetContainer = new QWidget;
    auto* assetLayout = new QVBoxLayout(assetContainer);

    assetTree = new QTreeWidget;
    assetTree->setHeaderHidden(true);
    assetTree->setAnimated(false);
    assetTree->setIndentation(18);

    auto* importSpriteButton =
        new QPushButton("Import Sprite...");

    auto* importBackgroundButton =
        new QPushButton("Import Background...");

    auto* importSoundButton =
        new QPushButton("Import Sound...");

    auto* deleteAssetButton =
        new QPushButton("Delete Asset");

    assetLayout->addWidget(assetTree, 1);
    assetLayout->addWidget(importSpriteButton);
    assetLayout->addWidget(importBackgroundButton);
    assetLayout->addWidget(importSoundButton);
    assetLayout->addWidget(deleteAssetButton);

    assetDock->setWidget(assetContainer);

    addDockWidget(Qt::LeftDockWidgetArea, assetDock);

    assetDock->hide();

    connect(newButton, &QPushButton::clicked,
            this, &MainWindow::createProject);

    connect(openButton, &QPushButton::clicked,
            this, &MainWindow::openProject);

    connect(importSpriteButton, &QPushButton::clicked,
            this, [this]()
    {
        importAssets("sprite");
    });

    connect(importBackgroundButton, &QPushButton::clicked,
            this, [this]()
    {
        importAssets("background");
    });

    connect(importSoundButton, &QPushButton::clicked,
            this, [this]()
    {
        importAssets("sound");
    });

    connect(deleteAssetButton, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedAsset);

    connect(
        assetTree,
        &QTreeWidget::itemClicked,
        this,
        &MainWindow::showSelectedAsset
    );

    connect(
        assetDock,
        &QDockWidget::visibilityChanged,
        this,
        [this](bool visible)
        {
            if (assetExplorerAction)
                assetExplorerAction->setChecked(visible);
        }
    );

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
            padding: 6px 12px;
            min-width: 100px;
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

        QDockWidget {
            background-color: #D4D0C8;
        }

        QDockWidget::title {
            background-color: #000080;
            color: white;
            padding: 5px;
        }

        QTreeWidget {
            background-color: #FFFFFF;
            border: 2px inset #808080;
        }

        QTreeWidget::item:selected {
            background-color: #000080;
            color: white;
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

    assetExplorerAction =
        viewMenu->addAction("Asset Explorer");

    assetExplorerAction->setCheckable(true);
    assetExplorerAction->setEnabled(false);

    QAction* propertiesAction =
        viewMenu->addAction("Properties");

    workspaceAction->setEnabled(false);
    propertiesAction->setEnabled(false);

    connect(
        assetExplorerAction,
        &QAction::toggled,
        assetDock,
        &QDockWidget::setVisible
    );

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
        )
        .arg(project.name.toHtmlEscaped())
        .arg(projectFilePath.toHtmlEscaped())
        .arg(project.resolutionWidth)
        .arg(project.resolutionHeight)
        .arg(project.stepsPerSecond)
    );

    centralStack->setCurrentIndex(1);

    refreshAssetExplorer();

    assetDock->show();
    assetExplorerAction->setChecked(true);
}

void MainWindow::refreshAssetExplorer()
{
    assetTree->clear();

    auto* sprites = new QTreeWidgetItem(
        assetTree,
        QStringList("Sprites")
    );

    auto* backgrounds = new QTreeWidgetItem(
        assetTree,
        QStringList("Backgrounds")
    );

    auto* sounds = new QTreeWidgetItem(
        assetTree,
        QStringList("Sounds")
    );

    sprites->setData(Qt::UserRole + 1, Qt::UserRole, "sprite");
    backgrounds->setData(Qt::UserRole + 1, Qt::UserRole, "background");
    sounds->setData(Qt::UserRole + 1, Qt::UserRole, "sound");

    for (const ProjectAsset& asset : project.assets)
    {
        QTreeWidgetItem* parent = nullptr;

        if (asset.type == "sprite")
            parent = sprites;
        else if (asset.type == "background")
            parent = backgrounds;
        else if (asset.type == "sound")
            parent = sounds;

        if (!parent)
            continue;

        auto* item = new QTreeWidgetItem(
            parent,
            QStringList(asset.name)
        );

        item->setData(Qt::UserRole, Qt::UserRole, asset.id);
        item->setData(Qt::UserRole + 1, Qt::UserRole, asset.type);
        item->setToolTip(0, asset.path);
    }

    assetTree->expandAll();
}

void MainWindow::showSelectedAsset(
    QTreeWidgetItem* item,
    int column
)
{
    Q_UNUSED(column);

    if (!item)
        return;

    if (previewMovie)
    {
        previewMovie->stop();
        assetPreview->setMovie(nullptr);
        delete previewMovie;
        previewMovie = nullptr;
    }

    const QString assetId =
        item->data(Qt::UserRole, Qt::UserRole).toString();

    if (assetId.isEmpty())
    {
        assetPreview->setPixmap(QPixmap());
        assetPreview->setText("Select an asset to preview it.");
        assetDetails->clear();
        return;
    }

    for (const ProjectAsset& asset : project.assets)
    {
        if (asset.id != assetId)
            continue;

        QDir projectDirectory(
            QFileInfo(projectFilePath).absolutePath()
        );

        const QString absolutePath =
            projectDirectory.filePath(asset.path);

        assetPreview->setPixmap(QPixmap());
        assetPreview->setText("");

        if (asset.type == "sprite"
            || asset.type == "background")
        {
            if (asset.format == "gif")
            {
                previewMovie = new QMovie(
                    absolutePath,
                    QByteArray(),
                    this
                );

                if (previewMovie->isValid())
                {
                    previewMovie->setScaledSize(
                        QSize(380, 260)
                    );

                    assetPreview->setMovie(previewMovie);
                    previewMovie->start();
                }
                else
                {
                    delete previewMovie;
                    previewMovie = nullptr;

                    assetPreview->setText(
                        "Could not load GIF preview."
                    );
                }
            }
            else
            {
                QPixmap pixmap(absolutePath);

                if (!pixmap.isNull())
                {
                    assetPreview->setPixmap(
                        pixmap.scaled(
                            QSize(380, 260),
                            Qt::KeepAspectRatio,
                            Qt::SmoothTransformation
                        )
                    );
                }
                else
                {
                    assetPreview->setText(
                        "Could not load image preview."
                    );
                }
            }
        }
        else
        {
            assetPreview->setText(
                "Sound Asset\n\n"
                + asset.name
                + "\n\nAudio playback will be added separately."
            );
        }

        assetDetails->setText(
            QString(
                "<b>%1</b><br>"
                "Type: %2<br>"
                "Format: %3<br>"
                "File: %4"
            )
            .arg(asset.name.toHtmlEscaped())
            .arg(asset.type.toHtmlEscaped())
            .arg(asset.format.toHtmlEscaped())
            .arg(asset.path.toHtmlEscaped())
        );

        return;
    }
}

void MainWindow::importAssets(const QString& assetType)
{
    if (!projectOpen)
        return;

    QString title;
    QString filter;

    if (assetType == "sprite")
    {
        title = "Import Sprites";
        filter = "Image Files (*.png *.bmp *.gif)";
    }
    else if (assetType == "background")
    {
        title = "Import Backgrounds";
        filter = "Image Files (*.png *.bmp *.gif)";
    }
    else if (assetType == "sound")
    {
        title = "Import Sounds";
        filter = "Audio Files (*.wav *.mp3 *.ogg)";
    }
    else
    {
        return;
    }

    QStringList files = QFileDialog::getOpenFileNames(
        this,
        title,
        QString(),
        filter
    );

    if (files.isEmpty())
        return;

    int importedCount = 0;
    QStringList errors;

    for (const QString& filePath : files)
    {
        QString error;

        if (project.importAsset(
                projectFilePath,
                filePath,
                assetType,
                error))
        {
            ++importedCount;
        }
        else
        {
            errors.append(
                QFileInfo(filePath).fileName()
                + ": " + error
            );
        }
    }

    if (importedCount > 0)
    {
        setModified(true);
        refreshAssetExplorer();

        statusBar()->showMessage(
            QString("Imported %1 asset(s).")
                .arg(importedCount),
            4000
        );
    }

    if (!errors.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Import Errors",
            errors.join("\n\n")
        );
    }
}

void MainWindow::deleteSelectedAsset()
{
    if (!projectOpen)
        return;

    QTreeWidgetItem* item =
        assetTree->currentItem();

    if (!item)
        return;

    const QString assetId =
        item->data(Qt::UserRole, Qt::UserRole).toString();

    if (assetId.isEmpty())
        return;

    QMessageBox::StandardButton result =
        QMessageBox::question(
            this,
            "Delete Asset",
            "Are you sure you want to delete this asset?\n"
            "The copied asset file will also be deleted.",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

    if (result != QMessageBox::Yes)
        return;

    if (previewMovie)
    {
        previewMovie->stop();
        assetPreview->setMovie(nullptr);
        delete previewMovie;
        previewMovie = nullptr;
    }

    QString error;

    if (!project.removeAsset(
            projectFilePath,
            assetId,
            error))
    {
        QMessageBox::critical(
            this,
            "Delete Error",
            error
        );

        return;
    }

    assetPreview->setPixmap(QPixmap());
    assetPreview->setText("Select an asset to preview it.");
    assetDetails->clear();

    setModified(true);
    refreshAssetExplorer();

    statusBar()->showMessage(
        "Asset deleted. Save the project to preserve this change.",
        4000
    );
}

bool MainWindow::confirmDiscardChanges()
{
    if (!modified)
        return true;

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
        return saveProject();

    if (result == QMessageBox::Discard)
        return true;

    return false;
}

bool MainWindow::saveProject()
{
    if (!projectOpen)
        return false;

    if (projectFilePath.isEmpty())
        return saveProjectAs();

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
        return false;

    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Project As",
        projectFilePath.isEmpty()
            ? project.name + ".svproj"
            : projectFilePath,
        "Sao Visual Projects (*.svproj)"
    );

    if (filePath.isEmpty())
        return false;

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

    projectFilePath =
        QFileInfo(filePath).absoluteFilePath();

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
        return;

    QString parentDirectory =
        QFileDialog::getExistingDirectory(
            this,
            "Choose Project Location"
        );

    if (parentDirectory.isEmpty())
        return;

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
        return;

    projectName = projectName.trimmed();

    if (projectName.isEmpty()
        || projectName == "."
        || projectName == ".."
        || projectName.contains(
            QRegularExpression(
                R"([<>:"/\\|?*\x00-\x1F])"
            )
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

    projectFilePath =
        QFileInfo(newFilePath).absoluteFilePath();

    projectOpen = true;

    setModified(false);

    updateWorkspace();
    updateWindowTitle();

    saveAction->setEnabled(true);
    saveAsAction->setEnabled(true);
    assetExplorerAction->setEnabled(true);

    statusBar()->showMessage(
        "New project created successfully.",
        4000
    );
}

void MainWindow::openProject()
{
    if (!confirmDiscardChanges())
        return;

    QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open Sao Visual Project",
        QString(),
        "Sao Visual Projects (*.svproj)"
    );

    if (filePath.isEmpty())
        return;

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

    projectFilePath =
        QFileInfo(filePath).absoluteFilePath();

    projectOpen = true;

    setModified(false);

    updateWorkspace();
    updateWindowTitle();

    saveAction->setEnabled(true);
    saveAsAction->setEnabled(true);
    assetExplorerAction->setEnabled(true);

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
        event->accept();
    else
        event->ignore();
}
