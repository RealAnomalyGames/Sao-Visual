#include "mainwindow.h"
#include "scenecanvas.h"
#include "visualprogrammingwindow.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QMovie>
#include <QPixmap>
#include <QDir>
#include <QUuid>
#include <QMap>

namespace
{
QString actionLabel(const QString& type)
{
    static const QMap<QString, QString> labels = {
        {"set_movement", "Set Movement"},
        {"set_horizontal_movement", "Set Horizontal Movement"},
        {"set_vertical_movement", "Set Vertical Movement"},
        {"set_position", "Set Position"},
        {"set_random_position", "Set Random Position"},
        {"play_sound", "Play Sound"},
        {"create_sprite", "Create Sprite"},
        {"destroy_sprite", "Destroy Sprite"},
        {"display_message", "Display Message"},
        {"sleep", "Sleep"},
        {"change_scene", "Change Scene"},
        {"stop_game", "Stop Game"}
    };

    return labels.value(type, type);
}

QString eventLabel(const QString& type)
{
    static const QMap<QString, QString> labels = {
        {"create", "On Create"},
        {"step", "On Step"},
        {"destroy", "On Destroy"},
        {"mouse", "On Mouse"},
        {"keyboard", "On Keyboard"},
        {"collision", "On Collision"}
    };

    return labels.value(type, type);
}

QString eventFromLabel(const QString& label)
{
    static const QMap<QString, QString> values = {
        {"On Create", "create"},
        {"On Step", "step"},
        {"On Destroy", "destroy"},
        {"On Mouse", "mouse"},
        {"On Keyboard", "keyboard"},
        {"On Collision", "collision"}
    };

    return values.value(label, "create");
}

QStringList actionTypes()
{
    return {
        "set_movement",
        "set_horizontal_movement",
        "set_vertical_movement",
        "set_position",
        "set_random_position",
        "play_sound",
        "create_sprite",
        "destroy_sprite",
        "display_message",
        "sleep",
        "change_scene",
        "stop_game"
    };
}

QString assetTypeLabel(const QString& type)
{
    if (type == "sprite") return "Sprites";
    if (type == "background") return "Backgrounds";
    if (type == "sound") return "Sounds";
    return type;
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupInterface();
    setupMenus();

    resize(1250, 800);
    updateWindowTitle();
}

void MainWindow::setupInterface()
{
    setDockNestingEnabled(true);

    centralStack = new QStackedWidget(this);

    welcomePage = new QLabel(
        "Sao Visual\n\n"
        "Create a project to begin.\n\n"
        "Use File > New Project to get started.",
        centralStack
    );

    welcomePage->setAlignment(Qt::AlignCenter);
    welcomePage->setStyleSheet(
        "font-size: 18px; color: #000080;"
    );

    sceneCanvas = new SceneCanvas(this);

    centralStack->addWidget(welcomePage);
    centralStack->addWidget(sceneCanvas);

    setCentralWidget(centralStack);

    connect(sceneCanvas, &SceneCanvas::sceneModified,
            this, [this]()
    {
        setModified(true);
        refreshSceneExplorer();
    });

    connect(sceneCanvas, &SceneCanvas::selectionChanged,
            this, [this]()
    {
        refreshSceneExplorer();
    });

    setupAssetDock();
    setupSpriteDock();
    setupSceneDock();
    setupProgrammingDock();

    const QString classicStyle = R"(
        QMainWindow, QWidget {
            background-color: #D4D0C8;
            color: #000000;
        }

        QMenuBar {
            background-color: #D4D0C8;
            border-bottom: 1px solid #808080;
        }

        QMenuBar::item:selected {
            background-color: #000080;
            color: white;
        }

        QMenu {
            background-color: #D4D0C8;
            border: 1px solid #404040;
        }

        QMenu::item:selected {
            background-color: #000080;
            color: white;
        }

        QPushButton {
            background-color: #D4D0C8;
            border-top: 2px solid white;
            border-left: 2px solid white;
            border-right: 2px solid #404040;
            border-bottom: 2px solid #404040;
            padding: 4px 8px;
        }

        QPushButton:pressed {
            border-top: 2px solid #404040;
            border-left: 2px solid #404040;
            border-right: 2px solid white;
            border-bottom: 2px solid white;
        }

        QTreeWidget, QListWidget, QPlainTextEdit,
        QLineEdit, QComboBox {
            background-color: white;
            border-top: 2px solid #404040;
            border-left: 2px solid #404040;
            border-right: 2px solid white;
            border-bottom: 2px solid white;
        }

        QTreeWidget::item:selected,
        QListWidget::item:selected {
            background-color: #000080;
            color: white;
        }

        QDockWidget::title {
            background-color: #000080;
            color: white;
            padding: 4px;
        }
    )";

    setStyleSheet(classicStyle);
}

void MainWindow::setupMenus()
{
    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* newAction = fileMenu->addAction("&New Project");
    QAction* openAction = fileMenu->addAction("&Open Project");
    fileMenu->addSeparator();

    saveAction = fileMenu->addAction("&Save");
    saveAsAction = fileMenu->addAction("Save &As");

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction("E&xit");

    connect(newAction, &QAction::triggered,
            this, &MainWindow::createProject);

    connect(openAction, &QAction::triggered,
            this, &MainWindow::openProject);

    connect(saveAction, &QAction::triggered,
            this, &MainWindow::saveProject);

    connect(saveAsAction, &QAction::triggered,
            this, &MainWindow::saveProjectAs);

    connect(exitAction, &QAction::triggered,
            this, &QWidget::close);

    QMenu* editMenu = menuBar()->addMenu("&Edit");

    QAction* deleteInstanceAction =
        editMenu->addAction("Delete Selected Scene Object");

    connect(deleteInstanceAction, &QAction::triggered,
            sceneCanvas, &SceneCanvas::deleteSelectedInstance);

    QMenu* viewMenu = menuBar()->addMenu("&View");

    QAction* assetsAction = viewMenu->addAction("Asset Explorer");
    QAction* spritesAction = viewMenu->addAction("Sprite Explorer");
    QAction* scenesAction = viewMenu->addAction("Scene Explorer");
    QAction* programmingAction =
        viewMenu->addAction("Visual Programming");

    connect(assetsAction, &QAction::triggered,
            assetDock, &QDockWidget::show);

    connect(spritesAction, &QAction::triggered,
            spriteDock, &QDockWidget::show);

    connect(scenesAction, &QAction::triggered,
            sceneDock, &QDockWidget::show);

    connect(programmingAction, &QAction::triggered,
            programmingDock, &QDockWidget::show);

    QMenu* gameMenu = menuBar()->addMenu("&Game");

    QAction* newSceneAction = gameMenu->addAction("New Scene");
    connect(newSceneAction, &QAction::triggered,
            this, &MainWindow::createScene);

    QMenu* helpMenu = menuBar()->addMenu("&Help");

    QAction* aboutAction = helpMenu->addAction("&About Sao Visual");

    connect(aboutAction, &QAction::triggered,
            this, &MainWindow::showAbout);

    QMenu* toolsMenu = menuBar()->addMenu("&Tools");

    QAction* visualProgrammingAction =
        toolsMenu->addAction("Visual Programming");

    connect(
        visualProgrammingAction,
        &QAction::triggered,
        this,
        &MainWindow::openVisualProgramming
    );
}

void MainWindow::setupAssetDock()
{
    assetDock = new QDockWidget("Asset Explorer", this);
    assetDock->setObjectName("AssetExplorerDock");

    QWidget* content = new QWidget(assetDock);
    QVBoxLayout* layout = new QVBoxLayout(content);

    assetTree = new QTreeWidget(content);
    assetTree->setHeaderLabel("Project Assets");

    layout->addWidget(assetTree);

    QPushButton* importSprite =
        new QPushButton("Import Sprite Image");

    QPushButton* importBackground =
        new QPushButton("Import Background");

    QPushButton* importSound =
        new QPushButton("Import Sound");

    QPushButton* assignImage =
        new QPushButton("Assign Image to Selected Sprite");

    QPushButton* deleteAsset =
        new QPushButton("Delete Asset");

    layout->addWidget(importSprite);
    layout->addWidget(importBackground);
    layout->addWidget(importSound);
    layout->addWidget(assignImage);
    layout->addWidget(deleteAsset);

    content->setLayout(layout);
    assetDock->setWidget(content);

    addDockWidget(Qt::LeftDockWidgetArea, assetDock);

    connect(importSprite, &QPushButton::clicked,
            this, [this]() { importAssets("sprite"); });

    connect(importBackground, &QPushButton::clicked,
            this, [this]() { importAssets("background"); });

    connect(importSound, &QPushButton::clicked,
            this, [this]() { importAssets("sound"); });

    connect(assignImage, &QPushButton::clicked,
            this, &MainWindow::assignImageToSprite);

    connect(deleteAsset, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedAsset);

    connect(assetTree, &QTreeWidget::itemClicked,
            this, &MainWindow::showSelectedAsset);
}

void MainWindow::setupSpriteDock()
{
    spriteDock = new QDockWidget("Sprite Explorer", this);
    spriteDock->setObjectName("SpriteExplorerDock");

    QWidget* content = new QWidget(spriteDock);
    QVBoxLayout* layout = new QVBoxLayout(content);

    spriteTree = new QTreeWidget(content);
    spriteTree->setHeaderLabel("Sprites");

    layout->addWidget(spriteTree);

    QPushButton* createButton =
        new QPushButton("Create Sprite");

    QPushButton* renameButton =
        new QPushButton("Rename Sprite");

    QPushButton* deleteButton =
        new QPushButton("Delete Sprite");

    QPushButton* placeButton =
        new QPushButton("Place in Scene");

    layout->addWidget(createButton);
    layout->addWidget(renameButton);
    layout->addWidget(deleteButton);
    layout->addWidget(placeButton);

    content->setLayout(layout);
    spriteDock->setWidget(content);

    addDockWidget(Qt::LeftDockWidgetArea, spriteDock);

    connect(createButton, &QPushButton::clicked,
            this, &MainWindow::createSprite);

    connect(renameButton, &QPushButton::clicked,
            this, &MainWindow::renameSprite);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteSprite);

    connect(placeButton, &QPushButton::clicked,
            this, &MainWindow::placeSelectedSprite);

    connect(spriteTree, &QTreeWidget::itemClicked,
            this, &MainWindow::showSelectedSprite);
}

void MainWindow::setupSceneDock()
{
    sceneDock = new QDockWidget("Scene Explorer", this);
    sceneDock->setObjectName("SceneExplorerDock");

    QWidget* content = new QWidget(sceneDock);
    QVBoxLayout* layout = new QVBoxLayout(content);

    sceneTree = new QTreeWidget(content);
    sceneTree->setHeaderLabel("Scenes");

    layout->addWidget(sceneTree);

    QPushButton* createButton =
        new QPushButton("New Scene");

    QPushButton* renameButton =
        new QPushButton("Rename Scene");

    QPushButton* deleteButton =
        new QPushButton("Delete Scene");

    layout->addWidget(createButton);
    layout->addWidget(renameButton);
    layout->addWidget(deleteButton);

    content->setLayout(layout);
    sceneDock->setWidget(content);

    addDockWidget(Qt::LeftDockWidgetArea, sceneDock);

    connect(createButton, &QPushButton::clicked,
            this, &MainWindow::createScene);

    connect(renameButton, &QPushButton::clicked,
            this, &MainWindow::renameScene);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteScene);

    connect(sceneTree, &QTreeWidget::itemClicked,
            this, &MainWindow::showSelectedScene);
}

void MainWindow::setupProgrammingDock()
{
    programmingDock =
        new QDockWidget("Visual Programming", this);

    programmingDock->setObjectName("VisualProgrammingDock");

    QWidget* content = new QWidget(programmingDock);
    QVBoxLayout* layout = new QVBoxLayout(content);

    QLabel* spriteLabel =
        new QLabel("Selected Sprite Programming");

    QLabel* eventLabelWidget =
        new QLabel("Event Rack");

    eventCombo = new QComboBox(content);

    eventCombo->addItems({
        "On Create",
        "On Step",
        "On Destroy",
        "On Mouse",
        "On Keyboard",
        "On Collision"
    });

    QLabel* targetLabel =
        new QLabel("Event Target (Mouse button, key, or sprite)");

    triggerTargetEdit = new QLineEdit(content);

    blockList = new QListWidget(content);

    QLabel* actionLabelWidget =
        new QLabel("Add Action Block");

    blockTypeCombo = new QComboBox(content);

    for (const QString& type : actionTypes())
        blockTypeCombo->addItem(actionLabel(type), type);

    QLabel* parametersLabel =
        new QLabel("Block Parameters (JSON)");

    parameterEditor = new QPlainTextEdit(content);
    parameterEditor->setPlaceholderText(
        "{\n"
        "    \"speed\": 5,\n"
        "    \"relevant\": false\n"
        "}"
    );

    parameterEditor->setMinimumHeight(120);

    QPushButton* addBlockButton =
        new QPushButton("Add Block");

    QPushButton* saveParametersButton =
        new QPushButton("Save Block Parameters");

    QPushButton* deleteBlockButton =
        new QPushButton("Delete Block");

    QPushButton* moveUpButton =
        new QPushButton("Move Block Up");

    QPushButton* moveDownButton =
        new QPushButton("Move Block Down");

    layout->addWidget(spriteLabel);
    layout->addWidget(eventLabelWidget);
    layout->addWidget(eventCombo);
    layout->addWidget(targetLabel);
    layout->addWidget(triggerTargetEdit);
    layout->addWidget(blockList);
    layout->addWidget(actionLabelWidget);
    layout->addWidget(blockTypeCombo);
    layout->addWidget(parametersLabel);
    layout->addWidget(parameterEditor);
    layout->addWidget(addBlockButton);
    layout->addWidget(saveParametersButton);
    layout->addWidget(deleteBlockButton);
    layout->addWidget(moveUpButton);
    layout->addWidget(moveDownButton);

    content->setLayout(layout);
    programmingDock->setWidget(content);

    addDockWidget(Qt::RightDockWidgetArea, programmingDock);

    connect(eventCombo, &QComboBox::currentTextChanged,
            this, [this](const QString& text)
    {
        selectedEventType = eventFromLabel(text);
        refreshProgrammingEditor();
    });

    connect(blockList, &QListWidget::currentRowChanged,
            this, [this](int row)
    {
        if (!projectOpen || row < 0)
        {
            parameterEditor->clear();
            return;
        }

        SpriteEventRack* rack =
            project.findEventRack(selectedSpriteId, selectedEventType);

        if (!rack || row >= rack->blocks.size())
            return;

        const VisualBlock& block = rack->blocks[row];

        parameterEditor->setPlainText(
            QJsonDocument(block.parameters)
                .toJson(QJsonDocument::Indented)
        );
    });

    connect(addBlockButton, &QPushButton::clicked,
            this, &MainWindow::addProgrammingBlock);

    connect(saveParametersButton, &QPushButton::clicked,
            this, &MainWindow::saveBlockParameters);

    connect(deleteBlockButton, &QPushButton::clicked,
            this, &MainWindow::deleteProgrammingBlock);

    connect(moveUpButton, &QPushButton::clicked,
            this, [this]() { moveProgrammingBlock(-1); });

    connect(moveDownButton, &QPushButton::clicked,
            this, [this]() { moveProgrammingBlock(1); });

    connect(triggerTargetEdit, &QLineEdit::editingFinished,
            this, &MainWindow::saveEventTrigger);
}

void MainWindow::updateWindowTitle()
{
    QString title = "Sao Visual";

    if (projectOpen)
    {
        title += " - " + project.name;

        if (modified)
            title += " *";
    }

    setWindowTitle(title);
}

void MainWindow::setModified(bool value)
{
    modified = value;
    updateWindowTitle();

    if (saveAction)
        saveAction->setEnabled(projectOpen);
}

void MainWindow::updateWorkspace()
{
    if (!projectOpen)
    {
        centralStack->setCurrentWidget(welcomePage);
        return;
    }

    centralStack->setCurrentWidget(sceneCanvas);

    sceneCanvas->setProject(&project, projectFilePath);

    if (!project.scenes.isEmpty())
    {
        if (!project.findScene(currentSceneId))
            currentSceneId = project.scenes.first().id;

        sceneCanvas->setScene(currentSceneId);
    }

    refreshAssetExplorer();
    refreshSpriteExplorer();
    refreshSceneExplorer();
    refreshProgrammingEditor();

    updateWindowTitle();
}

void MainWindow::refreshAssetExplorer()
{
    assetTree->clear();

    if (!projectOpen)
        return;

    QTreeWidgetItem* spriteRoot =
        new QTreeWidgetItem(assetTree, {"Sprites"});

    QTreeWidgetItem* backgroundRoot =
        new QTreeWidgetItem(assetTree, {"Backgrounds"});

    QTreeWidgetItem* soundRoot =
        new QTreeWidgetItem(assetTree, {"Sounds"});

    for (const ProjectAsset& asset : project.assets)
    {
        QTreeWidgetItem* item = nullptr;

        if (asset.type == "sprite")
            item = new QTreeWidgetItem(spriteRoot, {asset.name});
        else if (asset.type == "background")
            item = new QTreeWidgetItem(backgroundRoot, {asset.name});
        else if (asset.type == "sound")
            item = new QTreeWidgetItem(soundRoot, {asset.name});

        if (item)
        {
            item->setData(0, Qt::UserRole, asset.id);
            item->setData(0, Qt::UserRole + 1, asset.type);
            item->setToolTip(0, asset.path);
        }
    }

    assetTree->expandAll();
}

void MainWindow::refreshSpriteExplorer()
{
    spriteTree->clear();

    if (!projectOpen)
        return;

    for (const SpriteDefinition& sprite : project.sprites)
    {
        const QString imageStatus =
            sprite.imageAssetId.isEmpty()
                ? " [No Image]"
                : "";

        QTreeWidgetItem* item =
            new QTreeWidgetItem(spriteTree, {
                sprite.name + imageStatus
            });

        item->setData(0, Qt::UserRole, sprite.id);
        item->setData(0, Qt::UserRole + 1, sprite.name);
    }

    for (int i = 0; i < spriteTree->topLevelItemCount(); ++i)
    {
        if (spriteTree->topLevelItem(i)->data(
                0, Qt::UserRole).toString() == selectedSpriteId)
        {
            spriteTree->setCurrentItem(
                spriteTree->topLevelItem(i)
            );
            break;
        }
    }
}

void MainWindow::refreshSceneExplorer()
{
    sceneTree->clear();

    if (!projectOpen)
        return;

    for (const ProjectScene& scene : project.scenes)
    {
        QTreeWidgetItem* item =
            new QTreeWidgetItem(sceneTree, {scene.name});

        item->setData(0, Qt::UserRole, scene.id);

        if (scene.id == currentSceneId)
            sceneTree->setCurrentItem(item);
    }
}

void MainWindow::refreshProgrammingEditor()
{
    blockList->clear();
    triggerTargetEdit->clear();

    if (!projectOpen || selectedSpriteId.isEmpty())
    {
        parameterEditor->clear();
        return;
    }

    SpriteDefinition* sprite =
        project.findSprite(selectedSpriteId);

    if (!sprite)
    {
        parameterEditor->clear();
        return;
    }

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (!rack)
        return;

    triggerTargetEdit->setText(rack->triggerTarget);

    for (const VisualBlock& block : rack->blocks)
    {
        const QString label =
            actionLabel(block.type);

        QListWidgetItem* item =
            new QListWidgetItem(label, blockList);

        item->setData(Qt::UserRole, block.id);
    }

    parameterEditor->clear();
}

void MainWindow::showSelectedAsset(
    QTreeWidgetItem* item,
    int
)
{
    if (!item || !projectOpen)
        return;

    const QString id = item->data(0, Qt::UserRole).toString();

    if (id.isEmpty())
        return;

    const ProjectAsset* asset = project.findAsset(id);

    if (!asset)
        return;

    statusBar()->showMessage(
        asset->name + " — " + asset->path,
        5000
    );
}

void MainWindow::showSelectedSprite(
    QTreeWidgetItem* item,
    int
)
{
    if (!item || !projectOpen)
        return;

    selectedSpriteId =
        item->data(0, Qt::UserRole).toString();

    refreshProgrammingEditor();
}

void MainWindow::showSelectedScene(
    QTreeWidgetItem* item,
    int
)
{
    if (!item || !projectOpen)
        return;

    currentSceneId =
        item->data(0, Qt::UserRole).toString();

    sceneCanvas->setScene(currentSceneId);
    refreshSceneExplorer();
}

void MainWindow::importAssets(const QString& assetType)
{
    if (!projectOpen)
        return;

    QString filter;

    if (assetType == "sprite" || assetType == "background")
    {
        filter = "Images (*.png *.bmp *.gif)";
    }
    else
    {
        filter = "Audio (*.wav *.mp3 *.ogg)";
    }

    const QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Import Assets",
        QString(),
        filter
    );

    for (const QString& file : files)
    {
        QString error;

        if (!project.importAsset(
                projectFilePath,
                file,
                assetType,
                error))
        {
            QMessageBox::warning(this, "Import Failed", error);
            continue;
        }
    }

    refreshAssetExplorer();
    setModified(true);
}

void MainWindow::deleteSelectedAsset()
{
    if (!projectOpen)
        return;

    QTreeWidgetItem* item = assetTree->currentItem();

    if (!item)
        return;

    const QString id = item->data(0, Qt::UserRole).toString();

    if (id.isEmpty())
        return;

    QString error;

    if (!project.removeAsset(projectFilePath, id, error))
    {
        QMessageBox::warning(this, "Cannot Delete Asset", error);
        return;
    }

    refreshAssetExplorer();
    refreshSpriteExplorer();
    setModified(true);
}

void MainWindow::assignImageToSprite()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
    {
        QMessageBox::information(
            this,
            "Assign Image",
            "Select a sprite in the Sprite Explorer first."
        );
        return;
    }

    QTreeWidgetItem* item = assetTree->currentItem();

    if (!item)
        return;

    const QString assetId =
        item->data(0, Qt::UserRole).toString();

    const ProjectAsset* asset = project.findAsset(assetId);

    if (!asset || asset->type != "sprite")
    {
        QMessageBox::warning(
            this,
            "Assign Image",
            "Select an image from the Sprites asset category."
        );
        return;
    }

    SpriteDefinition* sprite =
        project.findSprite(selectedSpriteId);

    if (!sprite)
        return;

    sprite->imageAssetId = assetId;

    refreshSpriteExplorer();

    sceneCanvas->update();
    setModified(true);
}

void MainWindow::createSprite()
{
    if (!projectOpen)
        return;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        "Create Sprite",
        "Sprite name:",
        QLineEdit::Normal,
        QString(),
        &accepted
    );

    if (!accepted)
        return;

    SpriteDefinition* sprite = project.createSprite(name);

    if (!sprite)
    {
        QMessageBox::warning(
            this,
            "Create Sprite",
            "The name is empty or already in use."
        );
        return;
    }

    selectedSpriteId = sprite->id;

    refreshSpriteExplorer();
    refreshProgrammingEditor();

    setModified(true);
}

void MainWindow::renameSprite()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    SpriteDefinition* sprite =
        project.findSprite(selectedSpriteId);

    if (!sprite)
        return;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        "Rename Sprite",
        "New name:",
        QLineEdit::Normal,
        sprite->name,
        &accepted
    );

    if (!accepted)
        return;

    const QString cleanName = name.trimmed();

    if (cleanName.isEmpty())
        return;

    for (const SpriteDefinition& other : project.sprites)
    {
        if (other.id != sprite->id
            && other.name.compare(
                cleanName,
                Qt::CaseInsensitive
            ) == 0)
        {
            QMessageBox::warning(
                this,
                "Rename Sprite",
                "Another sprite already uses that name."
            );
            return;
        }
    }

    sprite->name = cleanName;

    refreshSpriteExplorer();
    sceneCanvas->update();

    setModified(true);
}

void MainWindow::deleteSprite()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    const auto result = QMessageBox::question(
        this,
        "Delete Sprite",
        "Delete this sprite definition?"
    );

    if (result != QMessageBox::Yes)
        return;

    if (!project.removeSprite(selectedSpriteId))
    {
        QMessageBox::warning(
            this,
            "Delete Sprite",
            "This sprite is still used in a scene. Remove its scene instances first."
        );
        return;
    }

    selectedSpriteId.clear();

    refreshSpriteExplorer();
    refreshProgrammingEditor();

    setModified(true);
}

void MainWindow::placeSelectedSprite()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    if (!project.findSprite(selectedSpriteId))
        return;

    sceneCanvas->setPlacementSprite(selectedSpriteId);
    centralStack->setCurrentWidget(sceneCanvas);

    statusBar()->showMessage(
        "Click a grid cell to place the selected sprite."
    );
}

void MainWindow::createScene()
{
    if (!projectOpen)
        return;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        "New Scene",
        "Scene name:",
        QLineEdit::Normal,
        "New Scene",
        &accepted
    );

    if (!accepted || name.trimmed().isEmpty())
        return;

    for (const ProjectScene& existing : project.scenes)
    {
        if (existing.name.compare(
            name.trimmed(),
            Qt::CaseInsensitive
        ) == 0)
        {
            QMessageBox::warning(
                this,
                "New Scene",
                "A scene with that name already exists."
            );
            return;
        }
    }

    ProjectScene scene;
    scene.id = QUuid::createUuid().toString(
        QUuid::WithoutBraces
    );
    scene.name = name.trimmed();

    project.scenes.append(scene);

    currentSceneId = scene.id;

    sceneCanvas->setScene(currentSceneId);

    refreshSceneExplorer();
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

    const QString name = QInputDialog::getText(
        this,
        "Rename Scene",
        "New name:",
        QLineEdit::Normal,
        scene->name,
        &accepted
    );

    if (!accepted || name.trimmed().isEmpty())
        return;

    for (const ProjectScene& other : project.scenes)
    {
        if (other.id != scene->id
            && other.name.compare(
                name.trimmed(),
                Qt::CaseInsensitive
            ) == 0)
        {
            QMessageBox::warning(
                this,
                "Rename Scene",
                "Another scene already uses that name."
            );
            return;
        }
    }

    scene->name = name.trimmed();

    refreshSceneExplorer();
    setModified(true);
}

void MainWindow::deleteScene()
{
    if (!projectOpen)
        return;

    if (project.scenes.size() <= 1)
    {
        QMessageBox::warning(
            this,
            "Delete Scene",
            "A project must contain at least one scene."
        );
        return;
    }

    const auto result = QMessageBox::question(
        this,
        "Delete Scene",
        "Delete the selected scene and all its instances?"
    );

    if (result != QMessageBox::Yes)
        return;

    for (int i = 0; i < project.scenes.size(); ++i)
    {
        if (project.scenes[i].id == currentSceneId)
        {
            project.scenes.removeAt(i);
            break;
        }
    }

    currentSceneId = project.scenes.first().id;

    sceneCanvas->setScene(currentSceneId);

    refreshSceneExplorer();
    setModified(true);
}

void MainWindow::addProgrammingBlock()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    const QString type =
        blockTypeCombo->currentData().toString();

    if (!project.addBlock(
            selectedSpriteId,
            selectedEventType,
            type))
    {
        QMessageBox::warning(
            this,
            "Visual Programming",
            "Could not add the selected block."
        );
        return;
    }

    refreshProgrammingEditor();

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (rack && !rack->blocks.isEmpty())
    {
        blockList->setCurrentRow(rack->blocks.size() - 1);
    }

    setModified(true);
}

void MainWindow::deleteProgrammingBlock()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    const int row = blockList->currentRow();

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (!rack || row < 0 || row >= rack->blocks.size())
        return;

    const QString id = rack->blocks[row].id;

    if (!project.removeBlock(
            selectedSpriteId,
            selectedEventType,
            id))
    {
        return;
    }

    refreshProgrammingEditor();
    setModified(true);
}

void MainWindow::moveProgrammingBlock(int direction)
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    const int row = blockList->currentRow();

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (!rack || row < 0 || row >= rack->blocks.size())
        return;

    const QString id = rack->blocks[row].id;

    if (!project.moveBlock(
            selectedSpriteId,
            selectedEventType,
            id,
            direction))
    {
        return;
    }

    refreshProgrammingEditor();

    blockList->setCurrentRow(row + (direction < 0 ? -1 : 1));

    setModified(true);
}

void MainWindow::saveBlockParameters()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    const int row = blockList->currentRow();

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (!rack || row < 0 || row >= rack->blocks.size())
        return;

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            parameterEditor->toPlainText().toUtf8(),
            &parseError
        );

    if (parseError.error != QJsonParseError::NoError
        || !document.isObject())
    {
        QMessageBox::warning(
            this,
            "Invalid Parameters",
            "Enter a valid JSON object for the block parameters."
        );
        return;
    }

    rack->blocks[row].parameters = document.object();

    setModified(true);
    statusBar()->showMessage("Block parameters saved.", 3000);
}

void MainWindow::saveEventTrigger()
{
    if (!projectOpen || selectedSpriteId.isEmpty())
        return;

    SpriteEventRack* rack =
        project.findEventRack(selectedSpriteId, selectedEventType);

    if (!rack)
        return;

    const QString value = triggerTargetEdit->text().trimmed();

    if (rack->triggerTarget != value)
    {
        rack->triggerTarget = value;
        setModified(true);
    }
}

bool MainWindow::confirmDiscardChanges()
{
    if (!modified)
        return true;

    const auto result = QMessageBox::question(
        this,
        "Unsaved Changes",
        "Save changes before continuing?",
        QMessageBox::Save
            | QMessageBox::Discard
            | QMessageBox::Cancel
    );

    if (result == QMessageBox::Cancel)
        return false;

    if (result == QMessageBox::Save)
        return saveProject();

    return true;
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
        QMessageBox::critical(this, "Save Failed", error);
        return false;
    }

    setModified(false);

    statusBar()->showMessage("Project saved.", 3000);
    return true;
}

bool MainWindow::saveProjectAs()
{
    if (!projectOpen)
        return false;

    const QString path = QFileDialog::getSaveFileName(
        this,
        "Save Sao Visual Project",
        QString(),
        "Sao Visual Project (*.svproj)"
    );

    if (path.isEmpty())
        return false;

    projectFilePath = path.endsWith(
        ".svproj",
        Qt::CaseInsensitive
    ) ? path : path + ".svproj";

    QString error;

    if (!project.save(projectFilePath, error))
    {
        QMessageBox::critical(this, "Save Failed", error);
        return false;
    }

    setModified(false);
    updateWorkspace();

    return true;
}

void MainWindow::createProject()
{
    if (!confirmDiscardChanges())
        return;

    Project newProject;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        "New Project",
        "Project name:",
        QLineEdit::Normal,
        "Untitled",
        &accepted
    );

    if (!accepted)
        return;

    newProject.name =
        name.trimmed().isEmpty() ? "Untitled" : name.trimmed();

    project = newProject;
    projectFilePath.clear();

    projectOpen = true;
    modified = true;

    currentSceneId = project.scenes.first().id;
    selectedSpriteId.clear();

    updateWorkspace();
}

void MainWindow::openProject()
{
    if (!confirmDiscardChanges())
        return;

    const QString path = QFileDialog::getOpenFileName(
        this,
        "Open Sao Visual Project",
        QString(),
        "Sao Visual Project (*.svproj)"
    );

    if (path.isEmpty())
        return;

    loadProject(path);
}

void MainWindow::loadProject(const QString& filePath)
{
    Project loaded;
    QString error;

    if (!Project::load(filePath, loaded, error))
    {
        QMessageBox::critical(this, "Open Failed", error);
        return;
    }

    project = loaded;
    projectFilePath = filePath;

    projectOpen = true;
    modified = false;

    currentSceneId = project.scenes.first().id;
    selectedSpriteId.clear();

    updateWorkspace();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (confirmDiscardChanges())
        event->accept();
    else
        event->ignore();
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        "About Sao Visual",
        "Sao Visual 1.0\n"
        "Visual Game Development Application\n\n"
        "Neptune Corporation"
    );
}

void MainWindow::openVisualProgramming()
{
    if (!projectOpen)
    {
        QMessageBox::information(
            this,
            "Visual Programming",
            "Open or create a project first."
        );
        return;
    }

    if (visualProgrammingWindow)
    {
        visualProgrammingWindow->show();
        visualProgrammingWindow->raise();
        visualProgrammingWindow->activateWindow();
        return;
    }

    visualProgrammingWindow =
        new VisualProgrammingWindow(&project, this);

    visualProgrammingWindow->setAttribute(
        Qt::WA_DeleteOnClose
    );

    connect(
        visualProgrammingWindow,
        &VisualProgrammingWindow::projectModified,
        this,
        [this]()
        {
            setModified(true);
        }
    );

    connect(
        visualProgrammingWindow,
        &QObject::destroyed,
        this,
        [this]()
        {
            visualProgrammingWindow = nullptr;
        }
    );

    visualProgrammingWindow->show();
}
