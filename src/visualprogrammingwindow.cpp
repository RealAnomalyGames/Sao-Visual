
#include "visualprogrammingwindow.h"

#include <QComboBox>
#include <QListWidget>
#include <QListWidgetItem>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QInputDialog>
#include <QIcon>
#include <QDir>
#include <QMimeData>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QAbstractItemView>
#include <QListView>
#include <QSize>
#include <QMap>
#include <QJsonValue>
#include <QApplication>
#include <QStyle>
#include <functional>
#include <QAbstractScrollArea>

class BlockPalette : public QListWidget
{
    Q_OBJECT

public:
    explicit BlockPalette(QWidget* parent = nullptr)
        : QListWidget(parent)
    {
        setSelectionMode(QAbstractItemView::SingleSelection);
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
    }

protected:
    void startDrag(Qt::DropActions) override
    {
        QListWidgetItem* item = currentItem();

        if (!item)
            return;

        const QString type =
            item->data(Qt::UserRole).toString();

        if (type.isEmpty())
            return;

        QMimeData* mime = new QMimeData;
        mime->setText(type);

        QDrag* drag = new QDrag(this);
        drag->setMimeData(mime);

        drag->exec(Qt::CopyAction, Qt::CopyAction);
    }
};

class RackBlockList : public QListWidget
{
public:
    explicit RackBlockList(QWidget* parent = nullptr)
        : QListWidget(parent)
    {
        setViewMode(QListView::IconMode);
        setIconSize(QSize(32, 32));
        setGridSize(QSize(76, 72));
        setMovement(QListView::Static);
        setResizeMode(QListView::Adjust);
        setSpacing(3);

        setAcceptDrops(true);
        viewport()->setAcceptDrops(true);

        setDragDropMode(QAbstractItemView::DropOnly);
        setDefaultDropAction(Qt::CopyAction);
        setDropIndicatorShown(true);
    }

    std::function<void(const QString&)> onBlockDropped;

protected:
    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (event->mimeData()->hasText())
        {
            event->setDropAction(Qt::CopyAction);
            event->accept();
            return;
        }

        event->ignore();
    }

    void dragMoveEvent(QDragMoveEvent* event) override
    {
        if (event->mimeData()->hasText())
        {
            event->setDropAction(Qt::CopyAction);
            event->accept();
            return;
        }

        event->ignore();
    }

    void dropEvent(QDropEvent* event) override
    {
        const QString type =
            event->mimeData()->text().trimmed();

        const bool validBlock =
            Project::eventTypes().contains(type) ||
            Project::actionTypes().contains(type);

        if (!validBlock || !onBlockDropped)
        {
            event->ignore();
            return;
        }

        onBlockDropped(type);

        event->setDropAction(Qt::CopyAction);
        event->accept();
    }
};

VisualProgrammingWindow::VisualProgrammingWindow(
    Project* project, QWidget* parent)
    : QMainWindow(parent), project(project)
{
    setWindowTitle("Sao Visual - Visual Programming");
    resize(1100, 700);
    setupInterface();
    refreshSprites();
}

QString VisualProgrammingWindow::iconPath(
    const QString& type) const
{
    return ":/assets/blocks/" + type + ".png";
}

QString VisualProgrammingWindow::blockDisplayName(
    const QString& type) const
{
    static const QMap<QString, QString> names = {
        {"on_create", "On Create"},
        {"on_step", "On Step"},
        {"on_destroy", "On Destroy"},
        {"on_mouse", "On Mouse"},
        {"on_keyboard", "On Keyboard"},
        {"on_collision", "On Collision"},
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

    return names.value(type, type);
}

QString VisualProgrammingWindow::blockDescription(
    const QString& type) const
{
    static const QMap<QString, QString> descriptions = {
        {"on_create", "Runs once when this sprite is created."},
        {"on_step", "Runs every game step."},
        {"on_destroy", "Runs when this sprite is destroyed."},
        {"on_mouse", "Runs when a mouse event occurs."},
        {"on_keyboard", "Runs when a keyboard event occurs."},
        {"on_collision", "Runs when this sprite collides with another sprite."},
        {"set_movement", "Sets movement direction and speed."},
        {"set_horizontal_movement", "Sets horizontal movement speed."},
        {"set_vertical_movement", "Sets vertical movement speed."},
        {"set_position", "Sets the sprite's X and Y position."},
        {"set_random_position", "Moves the sprite to a random position."},
        {"play_sound", "Plays a selected sound asset."},
        {"create_sprite", "Creates a sprite at the specified position."},
        {"destroy_sprite", "Destroys the selected sprite."},
        {"display_message", "Displays a message."},
        {"sleep", "Waits for a number of game steps."},
        {"change_scene", "Changes to another scene."},
        {"stop_game", "Stops the game."}
    };

    return descriptions.value(type, "Visual programming block.");
}

void VisualProgrammingWindow::setupInterface()
{
    QWidget* central = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);

    QVBoxLayout* leftLayout = new QVBoxLayout;
    QVBoxLayout* middleLayout = new QVBoxLayout;
    QVBoxLayout* rightLayout = new QVBoxLayout;

    QGroupBox* spriteGroup = new QGroupBox("Sprites");
    QVBoxLayout* spriteLayout = new QVBoxLayout(spriteGroup);

    spriteSelector = new QComboBox;
    spriteLayout->addWidget(spriteSelector);

    QPushButton* newSpriteButton = new QPushButton("New Sprite");
    QPushButton* renameSpriteButton = new QPushButton("Rename");
    QPushButton* deleteSpriteButton = new QPushButton("Delete");

    spriteLayout->addWidget(newSpriteButton);
    spriteLayout->addWidget(renameSpriteButton);
    spriteLayout->addWidget(deleteSpriteButton);

    leftLayout->addWidget(spriteGroup);

    QGroupBox* rackGroup = new QGroupBox("Programming Racks");
    QVBoxLayout* rackLayout = new QVBoxLayout(rackGroup);

    rackSelector = new QComboBox;
    rackLayout->addWidget(rackSelector);

    QLabel* rackHint = new QLabel(
        "Each sprite has six reusable programming racks.");
    rackHint->setWordWrap(true);
    rackLayout->addWidget(rackHint);

    leftLayout->addWidget(rackGroup);
    leftLayout->addStretch();

    QGroupBox* paletteGroup = new QGroupBox("Block Palette");
    QVBoxLayout* paletteLayout = new QVBoxLayout(paletteGroup);

    blockPalette = new BlockPalette;
    paletteLayout->addWidget(blockPalette);

    QLabel* paletteHint = new QLabel(
        "Drag any event or action block into the selected rack.");
    paletteHint->setWordWrap(true);
    paletteLayout->addWidget(paletteHint);

    middleLayout->addWidget(paletteGroup);

    QGroupBox* rackBlocksGroup = new QGroupBox("Selected Programming Rack");
    QVBoxLayout* rackBlocksLayout = new QVBoxLayout(rackBlocksGroup);

    rackBlocks = new RackBlockList;
    rackBlocksLayout->addWidget(rackBlocks);

    QPushButton* deleteBlockButton =
        new QPushButton("Remove Selected Block");

    QPushButton* upButton = new QPushButton("Move Up");
    QPushButton* downButton = new QPushButton("Move Down");

    QHBoxLayout* orderingLayout = new QHBoxLayout;
    orderingLayout->addWidget(upButton);
    orderingLayout->addWidget(downButton);
    orderingLayout->addWidget(deleteBlockButton);

    rackBlocksLayout->addLayout(orderingLayout);
    rightLayout->addWidget(rackBlocksGroup);

    QGroupBox* parameterGroup = new QGroupBox("Block Parameters");
    QVBoxLayout* parameterOuterLayout =
        new QVBoxLayout(parameterGroup);

    selectedBlockLabel = new QLabel("Select an action block.");
    parameterOuterLayout->addWidget(selectedBlockLabel);

    parameterContainer = new QWidget;
    parameterLayout = new QFormLayout(parameterContainer);
    parameterOuterLayout->addWidget(parameterContainer);

    QPushButton* applyButton = new QPushButton("Apply Parameters");
    parameterOuterLayout->addWidget(applyButton);

    rightLayout->addWidget(parameterGroup);

    mainLayout->addLayout(leftLayout, 1);
    mainLayout->addLayout(middleLayout, 2);
    mainLayout->addLayout(rightLayout, 3);

    setCentralWidget(central);

    const QString style = R"(
        QMainWindow, QWidget {
            background: #D4D0C8;
            color: #000000;
        }
        QGroupBox {
            border: 2px groove #FFFFFF;
            margin-top: 8px;
            padding: 8px;
            font-weight: bold;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 8px;
            padding: 0 3px;
        }
        QPushButton, QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit {
            background: #FFFFFF;
            color: #000000;
            border: 2px solid;
            border-color: #FFFFFF #404040 #404040 #FFFFFF;
            padding: 4px;
            min-height: 22px;
        }
        QListWidget {
            background: #FFFFFF;
            color: #000000;
            border: 2px solid;
            border-color: #404040 #FFFFFF #FFFFFF #404040;
        }
        QListWidget::item:selected {
            background: #000080;
            color: #FFFFFF;
        }
        QLabel {
            color: #000000;
        }
    )";

    setStyleSheet(style);

    connect(spriteSelector,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) {
        selectedSpriteId =
            spriteSelector->currentData().toString();
        refreshRacks();
    });

    connect(rackSelector,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) {
        selectedRackId =
            rackSelector->currentData().toString();
        refreshBlocks();
    });

    connect(newSpriteButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::createSprite);

    connect(renameSpriteButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::renameSprite);

    connect(deleteSpriteButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::deleteSprite);

    connect(deleteBlockButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::deleteBlock);

    connect(upButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::moveBlockUp);

    connect(downButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::moveBlockDown);

    connect(applyButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::saveParameters);

    connect(rackBlocks, &QListWidget::itemClicked,
            this, &VisualProgrammingWindow::selectBlock);

    QStringList allTypes = Project::eventTypes();
    allTypes.append(Project::actionTypes());

    blockPalette->setViewMode(QListView::ListMode);
    blockPalette->setIconSize(QSize(32, 32));
    blockPalette->setSpacing(2);
    blockPalette->setUniformItemSizes(true);

    for (const QString& type : allTypes)
    {
        QListWidgetItem* item = new QListWidgetItem(
            blockDisplayName(type)
        );

        item->setData(Qt::UserRole, type);

        item->setToolTip(
            blockDisplayName(type) + "\n\n" +
            blockDescription(type)
        );

        const QString path = iconPath(type);

        if (QFile::exists(path))
        {
            item->setIcon(QIcon(path));
        }

        blockPalette->addItem(item);
    }
}

void VisualProgrammingWindow::refreshSprites()
{
    spriteSelector->clear();

    if (!project)
        return;

    for (const SpriteDefinition& sprite : project->sprites)
        spriteSelector->addItem(sprite.name, sprite.id);

    if (spriteSelector->count() > 0)
    {
        spriteSelector->setCurrentIndex(0);
        selectedSpriteId =
            spriteSelector->currentData().toString();
    }
    else
    {
        selectedSpriteId.clear();
    }

    refreshRacks();
}

void VisualProgrammingWindow::refreshRacks()
{
    rackSelector->clear();

    const SpriteDefinition* sprite = project ? project->findSprite(selectedSpriteId) : nullptr;
    if (sprite) {
        for (int i = 0; i < sprite->racks.size(); ++i)
            rackSelector->addItem(QString("Rack %1").arg(i + 1), sprite->racks[i].id);
    }

    if (rackSelector->count() > 0)
    {
        rackSelector->setCurrentIndex(0);
        selectedRackId =
            rackSelector->currentData().toString();
    }

    refreshBlocks();
}

void VisualProgrammingWindow::refreshBlocks()
{
    rackBlocks->clear();
    selectedBlockId.clear();

    if (!project || selectedSpriteId.isEmpty() ||
        selectedRackId.isEmpty())
    {
        refreshParameters();
        return;
    }

    SpriteEventRack* rack =
        project->findRack(selectedSpriteId, selectedRackId);

    if (!rack)
    {
        refreshParameters();
        return;
    }

    for (int i = 0; i < rack->blocks.size(); ++i)
    {
        const VisualBlock& block = rack->blocks[i];

        QListWidgetItem* item = new QListWidgetItem(
            QIcon(iconPath(block.type)),
            blockDisplayName(block.type)
        );

        item->setData(Qt::UserRole, block.id);

        item->setToolTip(
            blockDisplayName(block.type) + "\n\n" +
            blockDescription(block.type)
        );

        rackBlocks->addItem(item);
    }

    refreshParameters();
}

void VisualProgrammingWindow::selectBlock(QListWidgetItem* item)
{
    if (!item)
        return;

    selectedBlockId = item->data(Qt::UserRole).toString();
    refreshParameters();
}

void VisualProgrammingWindow::refreshParameters()
{
    while (QLayoutItem* item = parameterLayout->takeAt(0))
    {
        if (item->widget())
            delete item->widget();

        delete item;
    }

    if (!project || selectedBlockId.isEmpty())
    {
        selectedBlockLabel->setText("Select an action block.");
        return;
    }

    VisualBlock* block = project->findBlock(
        selectedSpriteId, selectedRackId, selectedBlockId);

    if (!block)
        return;

    if (Project::eventTypes().contains(block->type)) {
        selectedBlockLabel->setText(blockDisplayName(block->type) + " — Event block (no parameters)");
        return;
    }

    selectedBlockLabel->setText(blockDisplayName(block->type));

    auto addSpin = [this, block](const QString& key,
                                const QString& label,
                                int minimum = -999999,
                                int maximum = 999999)
    {
        QSpinBox* spin = new QSpinBox;
        spin->setRange(minimum, maximum);
        spin->setValue(block->parameters[key].toInt(0));
        spin->setObjectName(key);
        parameterLayout->addRow(label, spin);
    };

    auto addText = [this, block](const QString& key,
                                const QString& label)
    {
        QLineEdit* edit = new QLineEdit;
        edit->setText(block->parameters[key].toString());
        edit->setObjectName(key);
        parameterLayout->addRow(label, edit);
    };

    const QString& type = block->type;

    if (type == "set_movement")
    {
        addSpin("direction", "Direction");
        addSpin("speed", "Speed");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "set_horizontal_movement" ||
             type == "set_vertical_movement")
    {
        addSpin("speed", "Speed");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "set_position")
    {
        addSpin("x", "X");
        addSpin("y", "Y");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "set_random_position")
    {
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "play_sound")
    {
        addText("sound", "Sound asset");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "create_sprite")
    {
        addText("sprite", "Sprite");
        addSpin("x", "X");
        addSpin("y", "Y");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "destroy_sprite")
    {
        addText("sprite", "Sprite");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "display_message")
    {
        addText("message", "Message");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "sleep")
    {
        addSpin("steps", "Steps", 0, 999999);
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "change_scene")
    {
        addText("scene", "Scene");
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
    else if (type == "stop_game")
    {
        addSpin("relevant", "Relevant (0/1)", 0, 1);
    }
}

void VisualProgrammingWindow::saveParameters()
{
    if (!project || selectedBlockId.isEmpty())
        return;

    VisualBlock* block = project->findBlock(
        selectedSpriteId, selectedRackId, selectedBlockId);

    if (!block || Project::eventTypes().contains(block->type))
        return;

    for (int i = 0; i < parameterLayout->rowCount(); ++i)
    {
        QLayoutItem* labelItem = parameterLayout->itemAt(
            i, QFormLayout::LabelRole);

        QLayoutItem* fieldItem = parameterLayout->itemAt(
            i, QFormLayout::FieldRole);

        if (!labelItem || !fieldItem || !fieldItem->widget())
            continue;

        QWidget* widget = fieldItem->widget();
        const QString key = widget->objectName();

        if (auto* spin = qobject_cast<QSpinBox*>(widget))
            block->parameters[key] = spin->value();
        else if (auto* edit = qobject_cast<QLineEdit*>(widget))
            block->parameters[key] = edit->text();
    }

    emit projectModified();
}

void VisualProgrammingWindow::addBlock(const QString& type)
{
    if (!project || selectedSpriteId.isEmpty() ||
        selectedRackId.isEmpty())
    {
        return;
    }

    if (project->addBlock(
            selectedSpriteId,
            selectedRackId,
            type))
    {
        refreshBlocks();
        emit projectModified();
    }
    else
    {
        QMessageBox::warning(
            this,
            "Unable to Add Block",
            "The block could not be added to the selected rack."
        );
    }
}

void VisualProgrammingWindow::deleteBlock()
{
    if (selectedBlockId.isEmpty())
        return;

    if (project->removeBlock(
            selectedSpriteId, selectedRackId, selectedBlockId))
    {
        refreshBlocks();
        emit projectModified();
    }
}

void VisualProgrammingWindow::moveBlockUp()
{
    const int row = rackBlocks->currentRow();

    if (row <= 0)
        return;

    if (project->moveActionBlock(
            selectedSpriteId, selectedRackId, row, row - 1))
    {
        refreshBlocks();
        rackBlocks->setCurrentRow(row - 1);
        if (rackBlocks->currentItem()) selectBlock(rackBlocks->currentItem());
        emit projectModified();
    }
}

void VisualProgrammingWindow::moveBlockDown()
{
    const int row = rackBlocks->currentRow();

    if (row < 0 || row >= rackBlocks->count() - 1)
        return;

    if (project->moveActionBlock(
            selectedSpriteId, selectedRackId, row, row + 1))
    {
        refreshBlocks();
        rackBlocks->setCurrentRow(row + 1);
        if (rackBlocks->currentItem()) selectBlock(rackBlocks->currentItem());
        emit projectModified();
    }
}

void VisualProgrammingWindow::createSprite()
{
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, "New Sprite", "Sprite name:",
        QLineEdit::Normal, "Sprite", &ok);

    if (!ok || name.trimmed().isEmpty())
        return;

    project->createSprite(name.trimmed());
    refreshSprites();
    emit projectModified();
}

void VisualProgrammingWindow::renameSprite()
{
    SpriteDefinition* sprite =
        project->findSprite(selectedSpriteId);

    if (!sprite)
        return;

    bool ok = false;
    const QString name = QInputDialog::getText(
        this, "Rename Sprite", "Sprite name:",
        QLineEdit::Normal, sprite->name, &ok);

    if (!ok || name.trimmed().isEmpty())
        return;

    sprite->name = name.trimmed();
    refreshSprites();
    emit projectModified();
}

void VisualProgrammingWindow::deleteSprite()
{
    SpriteDefinition* sprite =
        project->findSprite(selectedSpriteId);

    if (!sprite)
        return;

    if (QMessageBox::question(
            this, "Delete Sprite",
            "Delete this sprite and all its scene instances?") !=
        QMessageBox::Yes)
        return;

    project->removeSprite(selectedSpriteId);
    selectedSpriteId.clear();
    refreshSprites();
    emit projectModified();
}

#include "visualprogrammingwindow.moc"
