#include "mainwindow.h"
#include "scenecanvas.h"

#include <QAction>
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

    resize(1200, 750);
    setMinimumSize(850, 550);

    updateWindowTitle();
    statusBar()->showMessage("Ready");
}

void MainWindow::setupInterface()
{
    centralStack = new QStackedWidget(this);

    auto* welcomeContainer = new QWidget;
    auto* welcomeLayout = new QVBoxLayout(welcomeContainer);

    welcomePage = new QLabel(
        "<h1>Welcome to Sao Visual</h1>"
        "<p>Create your first game project.</p>"
    );

    welcomePage->setAlignment(Qt::AlignCenter);

    auto* newButton = new QPushButton("New Project");
    auto* openButton = new QPushButton("Open Project");

    welcomeLayout->addStretch();
    welcomeLayout->addWidget(welcomePage, 0, Qt::AlignCenter);
    welcomeLayout->addSpacing(20);
    welcomeLayout->addWidget(newButton, 0, Qt::AlignCenter);
    welcomeLayout->addWidget(openButton, 0, Qt::AlignCenter);
    welcomeLayout->addStretch();

    auto* workspaceContainer = new QWidget;
    auto* workspaceLayout = new QVBoxLayout(workspaceContainer);

    workspacePage = new QLabel;
    workspacePage->setAlignment(Qt::AlignLeft);
    workspacePage->setWordWrap(true);

    sceneCanvas = new SceneCanvas;

    workspaceLayout->addWidget(workspacePage);
    workspaceLayout->addWidget(sceneCanvas, 1);

    centralStack->addWidget(welcomeContainer);
    centralStack->addWidget(workspaceContainer);

    setCentralWidget(centralStack);

    // Asset Explorer
    assetDock = new QDockWidget("Asset Explorer", this);
    assetDock->setObjectName("AssetExplorerDock");

    auto* assetContainer = new QWidget;
    auto* assetLayout = new QVBoxLayout(assetContainer);

    assetTree = new QTreeWidget;
    assetTree->setHeaderHidden(true);

    auto* importSpriteButton = new QPushButton("Import Sprite...");
    auto* importBackgroundButton = new QPushButton("Import Background...");
    auto* importSoundButton = new QPushButton("Import Sound...");
    auto* placeSpriteButton = new QPushButton("Place Selected Sprite");
    auto* deleteAssetButton = new QPushButton("Delete Asset");

    assetLayout->addWidget(assetTree, 1);
    assetLayout->addWidget(importSpriteButton);
    assetLayout->addWidget(importBackgroundButton);
    assetLayout->addWidget(importSoundButton);
    assetLayout->addWidget(placeSpriteButton);
    assetLayout->addWidget(deleteAssetButton);

    assetDock->setWidget(assetContainer);
    addDockWidget(Qt::LeftDockWidgetArea, assetDock);
    assetDock->hide();

    // Scene Explorer
    sceneDock = new QDockWidget("Scene Explorer", this);
    sceneDock->setObjectName("SceneExplorerDock");

    auto* sceneContainer = new QWidget;
    auto* sceneLayout = new QVBoxLayout(sceneContainer);

    sceneTree = new QTreeWidget;
    sceneTree->setHeaderHidden(true);

    auto* addSceneButton = new QPushButton("New Scene...");
    auto* renameSceneButton = new QPushButton("Rename Scene...");
    auto* deleteSceneButton = new QPushButton("Delete Scene");

    sceneLayout->addWidget(sceneTree, 1);
    sceneLayout->addWidget(addSceneButton);
    sceneLayout->addWidget(renameSceneButton);
    sceneLayout->addWidget(deleteSceneButton);

    sceneDock->setWidget(sceneContainer);
    addDockWidget(Qt::LeftDockWidgetArea, sceneDock);
    tabifyDockWidget(assetDock, sceneDock);
    sceneDock->hide();

    // Asset Preview
    previewDock = new QDockWidget("Asset Preview", this);
    previewDock->setObjectName("AssetPreviewDock");

    auto* previewContainer = new QWidget;
    auto* previewLayout = new QVBoxLayout(previewContainer);

    assetPreview = new QLabel("Select an asset to preview it.");
    assetPreview->setAlignment(Qt::AlignCenter);
    assetPreview->setMinimumSize(220, 180);
    assetPreview->setStyleSheet(
        "QLabel { background-color: #FFFFFF;"
        "border: 2px inset #808080; }"
    );

    assetDetails = new QLabel;
    assetDetails->setWordWrap(true);

    previewLayout->addWidget(assetPreview, 1);
    previewLayout->addWidget(assetDetails);

    previewDock->setWidget(previewContainer);
    addDockWidget(Qt::RightDockWidgetArea, previewDock);
    previewDock->hide();

    connect(newButton, &QPushButton::clicked,
            this, &MainWindow::createProject);

    connect(openButton, &QPushButton::clicked,
            this, &MainWindow::openProject);

    connect(importSpriteButton, &QPushButton::clicked,
            this, [this]() { importAssets("sprite"); });

    connect(importBackgroundButton, &QPushButton::clicked,
            this, [this]() { importAssets("background"); });

    connect(importSoundButton, &QPushButton::clicked,
            this, [this]() { importAssets("sound"); });

    connect(placeSpriteButton, &QPushButton::clicked,
            this, &MainWindow::placeSelectedSprite);

    connect(deleteAssetButton, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedAsset);

    connect(addSceneButton, &QPushButton::clicked,
            this, &MainWindow::createScene);

    connect(renameSceneButton, &QPushButton::clicked,
            this, &MainWindow::renameScene);

    connect(deleteSceneButton, &QPushButton::clicked,
            this, &MainWindow::deleteScene);

    connect(assetTree, &QTreeWidget::itemClicked,
            this, &MainWindow::showSelectedAsset);

    connect(sceneTree, &QTreeWidget::itemClicked,
            this, &MainWindow::showSelectedScene);

    connect(sceneCanvas, &SceneCanvas::sceneModified,
            this, [this]()
    {
        setModified(true);
        statusBar()->showMessage("Scene modified.", 2500);
    });

    connect(sceneCanvas, &SceneCanvas::selectionChanged,
            this, [this]()
    {
        // Selection is handled by the canvas.
    });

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

    QAction* newAction = fileMenu->addAction("New Project");
    newAction->setShortcut(QKeySequence::New);

    QAction* openAction = fileMenu->addAction("Open Project...");
    openAction->setShortcut(QKeySequence::Open);

    fileMenu->addSeparator();

    saveAction = fileMenu->addAction("Save");
    saveAction->setShortcut(QKeySequence::Save);
    saveAction->setEnabled(false);

    saveAsAction = fileMenu->addAction("Save As...");
    saveAsAction->setShortcut(QKeySequence("Ctrl+Shift+S"));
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

    QMenu* viewMenu = menuBar()->addMenu("&View");

    assetExplorerAction = viewMenu->addAction("Asset Explorer");
    assetExplorerAction->setCheckable(true);
    assetExplorerAction->setEnabled(false);

    sceneExplorerAction = viewMenu->addAction("Scene Explorer");
    sceneExplorerAction->setCheckable(true);
    sceneExplorerAction->setEnabled(false);

    QAction* previewAction = viewMenu->addAction("Asset Preview");
    previewAction->setCheckable(true);
    previewAction->setEnabled(false);

    connect(assetExplorerAction, &QAction::toggled,
            assetDock, &QDockWidget::setVisible);

    connect(sceneExplorerAction, &QAction::toggled,
            sceneDock, &QDockWidget::setVisible);

    connect(previewAction, &QAction::toggled,
            previewDock, &QDockWidget::setVisible);

    connect(assetDock, &QDockWidget::visibilityChanged,
            assetExplorerAction, &QAction::setChecked);

    connect(sceneDock, &QDockWidget::visibilityChanged,
            sceneExplorerAction, &QAction::setChecked);

    connect(previewDock, &QDockWidget::visibilityChanged,
            previewAction, &QAction::setChecked);

    QMenu* gameMenu = menuBar()->addMenu("&Game");

    QAction* propertiesAction = gameMenu->addAction("Game Properties");
    QAction* runAction = gameMenu->addAction("Run Game");
    QAction* exportAction = gameMenu->addAction("Export");

    propertiesAction->setEnabled(false);
    runAction->setEnabled(false);
    exportAction->setEnabled(false);

    QMenu* helpMenu = menuBar()->addMenu("&Help");

    QAction* aboutAction = helpMenu->addAction("About Sao Visual");

    connect(aboutAction, &QAction::triggered,
            this, &MainWindow::showAbout);
}

void MainWindow::updateWindowTitle()
{
    QString title = "Sao Visual";

    if (projectOpen)
        title += " - " + project.name;

    if (modified)
        title += " *";

    setWindowTitle(title);
}

void MainWindow::updateWorkspace()
{
    workspacePage->setText(
        QString(
            "<b>%1</b> | %2 × %3 cells | Cell size: %4 px | %5 steps/sec"
        )
        .arg(project.name.toHtmlEscaped())
        .arg(project.resolutionWidth)
        .arg(project.resolutionHeight)
        .arg(project.gridSize)
        .arg(project.stepsPerSecond)
    );

    centralStack->setCurrentIndex(1);

    sceneCanvas->setProject(&project, projectFilePath);

    if (project.scenes.isEmpty())
    {
        ProjectScene scene;
        scene.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        scene.name = "Main";
        project.scenes.append(scene);
    }

    currentSceneId = project.scenes.first().id;

    refreshAssetExplorer();
    refreshSceneExplorer();

    sceneCanvas->setScene(currentSceneId);

    assetDock->show();
    sceneDock->show();

    assetExplorerAction->setChecked(true);
    sceneExplorerAction->setChecked(true);
}

void MainWindow::refreshAssetExplorer()
{
    assetTree->clear();

    auto* sprites = new QTreeWidgetItem(assetTree, {"Sprites"});
    auto* backgrounds = new QTreeWidgetItem(assetTree, {"Backgrounds"});
    auto* sounds = new QTreeWidgetItem(assetTree, {"Sounds"});

    sprites->setData(0, Qt::UserRole + 1, "sprite");
    backgrounds->setData(0, Qt::UserRole + 1, "background");
    sounds->setData(0, Qt::UserRole + 1, "sound");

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

        auto* item = new QTreeWidgetItem(parent, {asset.name});
        item->setData(0, Qt::UserRole, asset.id);
        item->setData(0, Qt::UserRole + 1, asset.type);
        item->setToolTip(0, asset.path);
    }

    assetTree->expandAll();
}

void MainWindow::refreshSceneExplorer()
{
    sceneTree->clear();

    for (const ProjectScene& scene : project.scenes)
    {
        auto* item = new QTreeWidgetItem(sceneTree, {scene.name});
        item->setData(0, Qt::UserRole, scene.id);

        if (scene.id == currentSceneId)
            sceneTree->setCurrentItem(item);
    }
}

void MainWindow::showSelectedScene(
    QTreeWidgetItem* item,
    int column
)
{
    Q_UNUSED(column);

    if (!item)
        return;

    const QString id = item->data(0, Qt::UserRole).toString();

    if (!project.findScene(id))
        return;

    currentSceneId = id;
    sceneCanvas->setScene(id);

    statusBar()->showMessage(
        "Scene: " + project.findScene(id)->name,
        2500
    );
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

    const QString assetId = item->data(0, Qt::UserRole).toString();

    if (assetId.isEmpty())
    {
        assetPreview->setPixmap(QPixmap());
        assetPreview->setText("Select an asset to preview it.");
        assetDetails->clear();
        return;
    }

    const ProjectAsset* asset = project.findAsset(assetId);

    if (!asset)
        return;

    const QString absolutePath =
        QDir(QFileInfo(projectFilePath).absolutePath()).filePath(asset->path);

    assetPreview->setPixmap(QPixmap());
    assetPreview->setText("");

    if (asset->type == "sprite" || asset->type == "background")
    {
        if (asset->format == "gif")
        {
            previewMovie = new QMovie(absolutePath, QByteArray(), this);

            if (previewMovie->isValid())
            {
                previewMovie->setScaledSize(QSize(300, 220));
                assetPreview->setMovie(previewMovie);
                previewMovie->start();
            }
            else
            {
                delete previewMovie;
                previewMovie = nullptr;
                assetPreview->setText("Could not load GIF preview.");
            }
        }
        else
        {
            QPixmap pixmap(absolutePath);

            if (!pixmap.isNull())
            {
                assetPreview->setPixmap(
                    pixmap.scaled(
                        QSize(300, 220),
                        Qt::KeepAspectRatio,
                        Qt::SmoothTransformation
                    )
                );
            }
            else
            {
                assetPreview->setText("Could not load image preview.");
            }
        }
    }
    else
    {
        assetPreview->setText(
            "Sound Asset\n\n" + asset->name
            + "\n\nAudio playback will be added separately."
        );
    }

    assetDetails->setText(
        QString(
            "<b>%1</b><br>Type: %2<br>Format: %3<br>File: %4"
        )
        .arg(asset->name.toHtmlEscaped())
        .arg(asset->type.toHtmlEscaped())
        .arg(asset->format.toHtmlEscaped())
        .arg(asset->path.toHtmlEscaped())
    );

    previewDock->show();
}

void MainWindow::placeSelectedSprite()
{
    if (!projectOpen)
        return;

    QTreeWidgetItem* item = assetTree->currentItem();

    if (!item)
        return;

    const QString assetId = item->data(0, Qt::UserRole).toString();
    const ProjectAsset* asset = project.findAsset(assetId);

    if (!asset || asset->type != "sprite")
    {
        QMessageBox::information(
            this,
            "Place Sprite",
            "Select a sprite from the Sprites section first."
        );
        return;
    }

    sceneCanvas->setPlacementAsset(assetId);
    centralStack->setCurrentIndex(1);

    statusBar()->showMessage(
        "Click a grid cell to place " + asset->name + ".",
        5000
    );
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

    const QStringList files = QFileDialog::getOpenFileNames(
        this, title, QString(), filter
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
            errors.append(QFileInfo(filePath).fileName() + ": " + error);
        }
    }

    if (importedCount > 0)
    {
        setModified(true);
        refreshAssetExplorer();

        statusBar()->showMessage(
            QString("Imported %1 asset(s).").arg(importedCount),
            4000
        );
    }

    if (!errors.isEmpty())
    {
        QMessageBox::warning(
            this, "Import Errors", errors.join("\n\n")
        );
    }
}

void MainWindow::deleteSelectedAsset()
{
    if (!projectOpen)
        return;

    QTreeWidgetItem* item = assetTree->currentItem();

    if (!item)
        return;

    const QString assetId = item->data(0, Qt::UserRole).toString();

    if (assetId.isEmpty())
        return;

    if (QMessageBox::question(
            this,
            "Delete Asset",
            "Are you sure you want to delete this asset and its copied file?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes)
    {
        return;
    }

    if (previewMovie)
    {
        previewMovie->stop();
        assetPreview->setMovie(nullptr);
        delete previewMovie;
        previewMovie = nullptr;
    }

    QString error;

    if (!project.removeAsset(projectFilePath, assetId, error))
    {
        QMessageBox::critical(this, "Delete Error", error);
        return;
    }

    assetPreview->setPixmap(QPixmap());
    assetPreview->setText("Select an asset to preview it.");
    assetDetails->clear();

    setModified(true);
    refreshAssetExplorer();
}

void MainWindow::createScene()
{
    if (!projectOpen)
        return;

    bool accepted = false;

    QString name = QInputDialog::getText(
        this,
        "New Scene",
        "Scene Name:",
        QLineEdit::Normal,
        "Scene " + QString::number(project.scenes.size() + 1),
        &accepted
    );

    if (!accepted)
        return;

    name = name.trimmed();

    if (name.isEmpty())
        return;

    for (const ProjectScene& scene : project.scenes)
    {
        if (scene.name.compare(name, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this, "Scene Exists", "A scene with that name already exists."
            );
            return;
        }
    }

    ProjectScene scene;
    scene.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    scene.name = name;

    project.scenes.append(scene);
    currentSceneId = scene.id;

    refreshSceneExplorer();
    sceneCanvas->setScene(currentSceneId);

    setModified(true);
}

void MainWindow::renameScene()
{
    if (!projectOpen)
        return;

    ProjectScene* scene = project.findScene(currentSceneId);

    if (!scene)
        return;

    bool accepted = false;

    QString name = QInputDialog::getText(
        this,
        "Rename Scene",
        "Scene Name:",
        QLineEdit::Normal,
        scene->name,
        &accepted
    );

    if (!accepted)
        return;

    name = name.trimmed();

    if (name.isEmpty())
        return;

    for (const ProjectScene& other : project.scenes)
    {
        if (other.id != scene->id
            && other.name.compare(name, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this, "Scene Exists", "A scene with that name already exists."
            );
            return;
        }
    }

    scene->name = name;
    refreshSceneExplorer();
    setModified(true);
}

void MainWindow::deleteScene()
{
    if (!projectOpen)
        return;

    if (project.scenes.size() <= 1)
    {
        QMessageBox::information(
            this, "Delete Scene", "A project must contain at least one scene."
        );
        return;
    }

    ProjectScene* scene = project.findScene(currentSceneId);

    if (!scene)
        return;

    if (QMessageBox::question(
            this,
            "Delete Scene",
            "Delete scene \"" + scene->name + "\"?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes)
    {
        return;
    }

    for (int i = 0; i < project.scenes.size(); ++i)
    {
        if (project.scenes[i].id == currentSceneId)
        {
            project.scenes.removeAt(i);
            break;
        }
    }

    currentSceneId = project.scenes.first().id;

    refreshSceneExplorer();
    sceneCanvas->setScene(currentSceneId);

    setModified(true);
}

bool MainWindow::confirmDiscardChanges()
{
    if (!modified)
        return true;

    const auto result = QMessageBox::warning(
        this,
        "Unsaved Changes",
        "This project has unsaved changes.\n"
        "Do you want to save them before continuing?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save
    );

    if (result == QMessageBox::Save)
        return saveProject();

    return result == QMessageBox::Discard;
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
        QMessageBox::critical(this, "Save Error", error);
        return false;
    }

    setModified(false);
    statusBar()->showMessage("Project saved successfully.", 3000);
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

    if (!filePath.endsWith(".svproj", Qt::CaseInsensitive))
        filePath += ".svproj";

    QString error;

    if (!project.save(filePath, error))
    {
        QMessageBox::critical(this, "Save Error", error);
        return false;
    }

    projectFilePath = QFileInfo(filePath).absoluteFilePath();
    sceneCanvas->setProject(&project, projectFilePath);

    setModified(false);
    statusBar()->showMessage("Project saved successfully.", 3000);
    return true;
}

void MainWindow::createProject()
{
    if (!confirmDiscardChanges())
        return;

    QString parentDirectory = QFileDialog::getExistingDirectory(
        this, "Choose Project Location"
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

    const QString projectDirectory = parent.filePath(projectName);

    if (!parent.mkdir(projectName))
    {
        QMessageBox::critical(
            this, "Project Error", "Could not create the project directory."
        );
        return;
    }

    Project newProject;
    newProject.name = projectName;

    const QString newFilePath =
        QDir(projectDirectory).filePath(projectName + ".svproj");

    QString error;

    if (!newProject.save(newFilePath, error))
    {
        QMessageBox::critical(this, "Project Error", error);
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
    assetExplorerAction->setEnabled(true);
    sceneExplorerAction->setEnabled(true);

    statusBar()->showMessage("New project created successfully.", 4000);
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

    if (!filePath.isEmpty())
        loadProject(filePath);
}

void MainWindow::loadProject(const QString& filePath)
{
    Project loadedProject;
    QString error;

    if (!Project::load(filePath, loadedProject, error))
    {
        QMessageBox::critical(this, "Project Loading Error", error);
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
    assetExplorerAction->setEnabled(true);
    sceneExplorerAction->setEnabled(true);

    statusBar()->showMessage("Project opened successfully.", 4000);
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
