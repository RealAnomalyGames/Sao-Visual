
#include "visualprogrammingwindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>
#include <QIcon>
#include <QDir>
#include <QJsonValue>
#include <QSignalBlocker>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QDrag>
#include <QPainter>
#include <QPixmap>
#include <QSet>
#include <QMap>
#include <QLineEdit>
#include <QListView>
#include <QAbstractItemView>
#include <QSize>
#include <functional>

namespace
{
const QStringList eventTypes = {
    "create", "step", "destroy",
    "mouse", "keyboard", "collision"
};

const QStringList actionTypes = {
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

QString iconPath(const QString& type)
{
    return QDir(QCoreApplication::applicationDirPath())
        .filePath("assets/blocks/" + type + ".png");
}

QString displayName(const QString& type)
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

QString description(const QString& type)
{
    static const QMap<QString, QString> descriptions = {
        {"on_create", "Runs when a sprite instance is created."},
        {"on_step", "Runs repeatedly at the project's step rate."},
        {"on_destroy", "Runs when a sprite instance is destroyed."},
        {"on_mouse", "Runs when the assigned mouse button is pressed."},
        {"on_keyboard", "Runs when the assigned keyboard key is pressed."},
        {"on_collision", "Runs when colliding with the assigned sprite."},
        {"set_movement", "Sets movement direction and speed."},
        {"set_horizontal_movement", "Sets horizontal movement speed."},
        {"set_vertical_movement", "Sets vertical movement speed."},
        {"set_position", "Sets the sprite's X and Y position."},
        {"set_random_position", "Moves the sprite to a random position."},
        {"play_sound", "Plays a selected sound asset."},
        {"create_sprite", "Creates an instance of a selected sprite."},
        {"destroy_sprite", "Destroys a selected sprite instance."},
        {"display_message", "Displays a message during gameplay."},
        {"sleep", "Pauses this event for a number of steps."},
        {"change_scene", "Switches to a selected scene."},
        {"stop_game", "Stops the running game."}
    };

    return descriptions.value(type, "Visual programming block.");
}

class BlockPalette : public QListWidget
{
public:
    explicit BlockPalette(QWidget* parent = nullptr)
        : QListWidget(parent)
    {
        setViewMode(QListView::IconMode);
        setIconSize(QSize(32, 32));
        setGridSize(QSize(76, 72));
        setMovement(QListView::Static);
        setResizeMode(QListView::Adjust);
        setDragEnabled(true);
        setSpacing(3);
    }

protected:
    QMimeData* mimeData(const QList<QListWidgetItem*> items) const override
    {
        QMimeData* data = new QMimeData;

        if (!items.isEmpty())
            data->setText(items.first()->data(Qt::UserRole).toString());

        return data;
    }
};

class RackBlockList : public QListWidget
{
public:
    explicit RackBlockList(QWidget* parent = nullptr)
        : QListWidget(parent)
    {
        setAcceptDrops(true);
        setDragDropMode(QAbstractItemView::DropOnly);
        setDropIndicatorShown(true);
    }

    std::function<void(const QString&)> onBlockDropped;

protected:
    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (event->mimeData()->hasText())
            event->acceptProposedAction();
        else
            event->ignore();
    }

    void dragMoveEvent(QDragMoveEvent* event) override
    {
        if (event->mimeData()->hasText())
            event->acceptProposedAction();
        else
            event->ignore();
    }

    void dropEvent(QDropEvent* event) override
    {
        const QString type = event->mimeData()->text();

        if (actionTypes().contains(type))
        {
            if (onBlockDropped)
                onBlockDropped(type);

            event->acceptProposedAction();
        }
        else
        {
            event->ignore();
        }
    }

private:
    QStringList actionTypes() const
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
};

VisualProgrammingWindow::VisualProgrammingWindow(
    Project* projectData,
    QWidget* parent
)
    : QMainWindow(parent),
      project(projectData)
{
    setupInterface();
    refreshSprites();

    resize(1100, 700);
    setWindowTitle("Sao Visual - Visual Programming");
}

QString VisualProgrammingWindow::blockDisplayName(
    const QString& type
) const
{
    return displayName(type);
}

QString VisualProgrammingWindow::blockDescription(
    const QString& type
) const
{
    return description(type);
}

QString VisualProgrammingWindow::eventDisplayName(
    const QString& type
) const
{
    return displayName("on_" + type);
}

void VisualProgrammingWindow::setupInterface()
{
    QWidget* central = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);

    // Left side: sprites and reusable racks.
    QVBoxLayout* leftLayout = new QVBoxLayout;

    leftLayout->addWidget(new QLabel("Sprite"));

    spriteSelector = new QComboBox;
    leftLayout->addWidget(spriteSelector);

    leftLayout->addWidget(new QLabel("Event Racks"));

    rackSelector = new QComboBox;
    leftLayout->addWidget(rackSelector);

    QPushButton* createRackButton =
        new QPushButton("Create Event Rack");

    QPushButton* deleteRackButton =
        new QPushButton("Delete Event Rack");

    leftLayout->addWidget(createRackButton);
    leftLayout->addWidget(deleteRackButton);

    leftLayout->addWidget(new QLabel("Assign Event Rack"));

    eventSelector = new QComboBox;

    for (const QString& event : eventTypes)
    {
        eventSelector->addItem(
            eventDisplayName(event),
            event
        );
    }

    leftLayout->addWidget(eventSelector);

    QPushButton* assignButton =
        new QPushButton("Assign to Sprite");

    QPushButton* unassignButton =
        new QPushButton("Unassign from Sprite");

    leftLayout->addWidget(assignButton);
    leftLayout->addWidget(unassignButton);

    leftLayout->addStretch();

    // Center: blocks inside the selected rack.
    QVBoxLayout* centerLayout = new QVBoxLayout;

    centerLayout->addWidget(new QLabel("Event Rack Blocks"));

    RackBlockList* dropList = new RackBlockList;
    rackList = dropList;

    dropList->setViewMode(QListView::IconMode);
    dropList->setIconSize(QSize(32, 32));
    dropList->setGridSize(QSize(76, 72));
    dropList->setMovement(QListView::Static);
    dropList->setResizeMode(QListView::Adjust);
    dropList->setSpacing(3);

    centerLayout->addWidget(rackList);

    QPushButton* deleteBlockButton =
        new QPushButton("Delete Selected Block");

    centerLayout->addWidget(deleteBlockButton);

    // Right side: icon palette.
    QVBoxLayout* paletteLayout = new QVBoxLayout;

    paletteLayout->addWidget(new QLabel("Action Blocks"));

    BlockPalette* palette = new BlockPalette;
    blockPalette = palette;

    for (const QString& type : actionTypes)
    {
        QListWidgetItem* item =
            new QListWidgetItem(
                QIcon(iconPath(type)),
                "",
                blockPalette
            );

        item->setData(Qt::UserRole, type);
        item->setToolTip(
            blockDisplayName(type) + "\n\n" +
            blockDescription(type)
        );

        if (item->icon().isNull())
        {
            QPixmap placeholder(32, 32);
            placeholder.fill(Qt::transparent);

            QPainter painter(&placeholder);
            painter.setPen(QPen(Qt::black, 1));
            painter.setBrush(QColor("#D4D0C8"));
            painter.drawRect(1, 1, 29, 29);
            painter.drawText(
                placeholder.rect(),
                Qt::AlignCenter,
                "?"
            );

            item->setIcon(QIcon(placeholder));
        }
    }

    paletteLayout->addWidget(blockPalette);

    // Parameter editor.
    QVBoxLayout* parameterSide = new QVBoxLayout;

    parameterSide->addWidget(new QLabel("Block Parameters"));

    parameterContainer = new QWidget;
    parameterLayout = new QFormLayout(parameterContainer);

    parameterSide->addWidget(parameterContainer);
    parameterSide->addStretch();

    QPushButton* saveParametersButton =
        new QPushButton("Apply Parameters");

    parameterSide->addWidget(saveParametersButton);

    QVBoxLayout* rightLayout = new QVBoxLayout;

    rightLayout->addLayout(paletteLayout, 2);
    rightLayout->addLayout(parameterSide, 3);

    mainLayout->addLayout(leftLayout, 1);
    mainLayout->addLayout(centerLayout, 2);
    mainLayout->addLayout(rightLayout, 2);

    setCentralWidget(central);

    connect(spriteSelector,
            &QComboBox::currentIndexChanged,
            this,
            [this]()
    {
        refreshRacks();
    });

    connect(rackSelector,
            &QComboBox::currentIndexChanged,
            this,
            [this]()
    {
        selectedRackId = rackSelector->currentData().toString();
        refreshBlocks();
    });

    connect(createRackButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::createRack);

    connect(deleteRackButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::deleteRack);

    connect(assignButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::assignRack);

    connect(unassignButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::unassignRack);

    connect(deleteBlockButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::deleteBlock);

    connect(saveParametersButton, &QPushButton::clicked,
            this, &VisualProgrammingWindow::saveParameters);

    connect(blockPalette, &QListWidget::itemDoubleClicked,
            this,
            [this](QListWidgetItem* item)
    {
        addBlock(item->data(Qt::UserRole).toString());
    });

    connect(rackList, &QListWidget::currentItemChanged,
            this,
            [this](QListWidgetItem* item)
    {
        selectBlock(item);
    });

    dropList->onBlockDropped =
        [this](const QString& type)
    {
        addBlock(type);
    };

    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #D4D0C8;
            color: black;
        }

        QLabel {
            color: black;
        }

        QPushButton {
            background-color: #D4D0C8;
            color: black;
            border-top: 2px solid white;
            border-left: 2px solid white;
            border-right: 2px solid #404040;
            border-bottom: 2px solid #404040;
            padding: 4px;
        }

        QPushButton:pressed {
            border-top: 2px solid #404040;
            border-left: 2px solid #404040;
            border-right: 2px solid white;
            border-bottom: 2px solid white;
        }

        QComboBox, QListWidget, QSpinBox, QDoubleSpinBox {
            background-color: white;
            color: black;
            border: 2px inset #808080;
        }

        QListWidget::item:selected {
            background-color: #000080;
            color: white;
        }

        QToolTip {
            background-color: #FFFFE1;
            color: black;
            border: 1px solid black;
        }
    )");
}

void VisualProgrammingWindow::refreshSprites()
{
    QSignalBlocker blocker(spriteSelector);

    spriteSelector->clear();

    if (!project)
        return;

    for (const SpriteDefinition& sprite : project->sprites)
    {
        spriteSelector->addItem(sprite.name, sprite.id);
    }

    refreshRacks();
}

void VisualProgrammingWindow::refreshRacks()
{
    QSignalBlocker blocker(rackSelector);

    rackSelector->clear();

    if (!project)
        return;

    const QString spriteId = spriteSelector->currentData().toString();

    const SpriteDefinition* sprite =
        project->findSprite(spriteId);

    for (const SpriteEventRack& rack : project->eventRacks)
    {
        const bool assigned =
            sprite && rack.assignedSpriteIds.contains(spriteId);

        const QString suffix = assigned
            ? " [Assigned]"
            : " [Not Assigned]";

        rackSelector->addItem(
            rack.name + " (" + eventDisplayName(rack.eventType) +
                ")" + suffix,
            rack.id
        );
    }

    const int index = rackSelector->findData(selectedRackId);

    if (index >= 0)
        rackSelector->setCurrentIndex(index);
    else if (rackSelector->count() > 0)
        rackSelector->setCurrentIndex(0);

    selectedRackId = rackSelector->currentData().toString();

    refreshBlocks();
}

void VisualProgrammingWindow::refreshBlocks()
{
    rackList->clear();
    selectedBlockId.clear();

    if (!project)
        return;

    const SpriteEventRack* rack =
        project->findEventRack(selectedRackId);

    if (!rack)
    {
        refreshParameters();
        return;
    }

    for (const VisualBlock& block : rack->blocks)
    {
        QListWidgetItem* item =
            new QListWidgetItem(
                QIcon(iconPath(block.type)),
                "",
                rackList
            );

        item->setData(Qt::UserRole, block.id);
        item->setToolTip(
            blockDisplayName(block.type) + "\n\n" +
            blockDescription(block.type)
        );
    }

    refreshParameters();
}

void VisualProgrammingWindow::refreshParameters()
{
    while (QLayoutItem* item = parameterLayout->takeAt(0))
    {
        if (item->widget())
            item->widget()->deleteLater();

        delete item;
    }

    if (!project)
        return;

    SpriteEventRack* rack =
        project->findEventRack(selectedRackId);

    if (!rack)
        return;

    VisualBlock* block = nullptr;

    for (VisualBlock& candidate : rack->blocks)
    {
        if (candidate.id == selectedBlockId)
        {
            block = &candidate;
            break;
        }
    }

    if (!block)
        return;

    const QString type = block->type;

    auto addInteger = [this, block](
        const QString& key,
        const QString& label)
    {
        QSpinBox* control = new QSpinBox;
        control->setRange(-1000000, 1000000);
        control->setValue(block->parameters[key].toInt(0));
        control->setProperty("parameterKey", key);
        parameterLayout->addRow(label, control);
    };

    auto addDecimal = [this, block](
        const QString& key,
        const QString& label)
    {
        QDoubleSpinBox* control = new QDoubleSpinBox;
        control->setRange(-1000000.0, 1000000.0);
        control->setDecimals(3);
        control->setValue(block->parameters[key].toDouble(0.0));
        control->setProperty("parameterKey", key);
        parameterLayout->addRow(label, control);
    };

    if (type == "set_movement")
    {
        addDecimal("direction", "Direction");
        addDecimal("speed", "Speed");
        addInteger("relevant", "Relevant (0 or 1)");
    }
    else if (type == "set_horizontal_movement" ||
             type == "set_vertical_movement")
    {
        addDecimal("speed", "Speed");
        addInteger("relevant", "Relevant (0 or 1)");
    }
    else if (type == "set_position")
    {
        addInteger("x", "X Position");
        addInteger("y", "Y Position");
        addInteger("relevant", "Relevant (0 or 1)");
    }
    else if (type == "set_random_position")
    {
        addInteger("x", "Minimum X");
        addInteger("y", "Minimum Y");
        addInteger("max_x", "Maximum X");
        addInteger("max_y", "Maximum Y");
    }
    else if (type == "sleep")
    {
        addInteger("steps", "Steps");
    }
    else if (type == "play_sound")
    {
        QComboBox* selector = new QComboBox;

        selector->addItem("None", "");

        for (const ProjectAsset& asset : project->assets)
            if (asset.type == "sound")
                selector->addItem(asset.name, asset.id);

        selector->setCurrentIndex(
            selector->findData(
                block->parameters["sound_id"].toString()
            )
        );

        selector->setProperty("parameterKey", "sound_id");
        parameterLayout->addRow("Sound", selector);
    }
    else if (type == "create_sprite" ||
         type == "destroy_sprite")
    {
        QComboBox* selector = new QComboBox;
        selector->addItem("None", "");

        for (const SpriteDefinition& sprite : project->sprites)
            selector->addItem(sprite.name, sprite.id);

        selector->setCurrentIndex(
            selector->findData(
                block->parameters["sprite_id"].toString()
            )
        );

        selector->setProperty("parameterKey", "sprite_id");
        parameterLayout->addRow("Sprite", selector);

        if (type == "create_sprite")
        {
            addInteger("x", "X Position");
            addInteger("y", "Y Position");
        }
    }
    else if (type == "display_message")
    {
        QLineEdit* editor = new QLineEdit;
        editor->setText(
            block->parameters["message"].toString()
        );

        editor->setProperty("parameterKey", "message");
        parameterLayout->addRow("Message", editor);
    }
    else if (type == "change_scene")
    {
        QComboBox* selector = new QComboBox;

        selector->addItem("None", "");

        for (const ProjectScene& scene : project->scenes)
            selector->addItem(scene.name, scene.id);

        selector->setCurrentIndex(
            selector->findData(
                block->parameters["scene_id"].toString()
            )
        );

        selector->setProperty("parameterKey", "scene_id");
        parameterLayout->addRow("Scene", selector);
    }
    else
    {
        parameterLayout->addRow(
            new QLabel("This block has no configurable parameters.")
        );
    }
}

void VisualProgrammingWindow::createRack()
{
    if (!project)
        return;

    bool accepted = false;

    const QString name = QInputDialog::getText(
        this,
        "Create Event Rack",
        "Rack name:",
        QLineEdit::Normal,
        "New Event Rack",
        &accepted
    );

    if (!accepted || name.trimmed().isEmpty())
        return;

    const QString eventType =
        eventSelector->currentData().toString();

    SpriteEventRack* rack =
        project->createEventRack(name, eventType);

    if (!rack)
        return;

    emit projectModified();

    refreshRacks();
}

void VisualProgrammingWindow::deleteRack()
{
    if (!project || selectedRackId.isEmpty())
        return;

    if (QMessageBox::question(
            this,
            "Delete Event Rack",
            "Delete this reusable event rack and all its blocks?"
        ) != QMessageBox::Yes)
    {
        return;
    }

    project->removeEventRack(selectedRackId);
    selectedRackId.clear();

    emit projectModified();

    refreshRacks();
}

void VisualProgrammingWindow::assignRack()
{
    if (!project)
        return;

    const QString spriteId =
        spriteSelector->currentData().toString();

    const QString rackId =
        rackSelector->currentData().toString();

    if (spriteId.isEmpty() || rackId.isEmpty())
    {
        QMessageBox::information(
            this,
            "Assign Event Rack",
            "Select a sprite and an existing event rack."
        );
        return;
    }

    if (project->assignRackToSprite(rackId, spriteId))
    {
        emit projectModified();
        refreshRacks();
    }
}

void VisualProgrammingWindow::unassignRack()
{
    if (!project)
        return;

    const QString spriteId =
        spriteSelector->currentData().toString();

    if (spriteId.isEmpty() || selectedRackId.isEmpty())
        return;

    project->unassignRackFromSprite(selectedRackId, spriteId);

    emit projectModified();
    refreshRacks();
}

void VisualProgrammingWindow::addBlock(const QString& type)
{
    if (!project || selectedRackId.isEmpty())
    {
        QMessageBox::information(
            this,
            "Add Block",
            "Select a sprite and an assigned event rack first."
        );
        return;
    }

    if (!project->addBlock(selectedRackId, type))
        return;

    emit projectModified();
    refreshBlocks();

    if (rackList->count() > 0)
        rackList->setCurrentRow(rackList->count() - 1);
}

void VisualProgrammingWindow::deleteBlock()
{
    if (!project || selectedRackId.isEmpty() ||
        selectedBlockId.isEmpty())
        return;

    project->removeBlock(selectedRackId, selectedBlockId);

    emit projectModified();
    refreshBlocks();
}

void VisualProgrammingWindow::selectBlock(QListWidgetItem* item)
{
    selectedBlockId = item
        ? item->data(Qt::UserRole).toString()
        : QString();

    refreshParameters();
}

void VisualProgrammingWindow::saveParameters()
{
    if (!project || selectedRackId.isEmpty() ||
        selectedBlockId.isEmpty())
        return;

    SpriteEventRack* rack =
        project->findEventRack(selectedRackId);

    if (!rack)
        return;

    VisualBlock* block = nullptr;

    for (VisualBlock& candidate : rack->blocks)
    {
        if (candidate.id == selectedBlockId)
        {
            block = &candidate;
            break;
        }
    }

    if (!block)
        return;

    for (int i = 0; i < parameterLayout->count(); ++i)
    {
        QLayoutItem* layoutItem = parameterLayout->itemAt(i);
        QWidget* widget = layoutItem ? layoutItem->widget() : nullptr;

        if (!widget)
            continue;

        const QString key =
            widget->property("parameterKey").toString();

        if (key.isEmpty())
            continue;

        if (auto* spin = qobject_cast<QSpinBox*>(widget))
        {
            block->parameters[key] = spin->value();
        }
        else if (auto* decimal =
                 qobject_cast<QDoubleSpinBox*>(widget))
        {
            block->parameters[key] = decimal->value();
        }
        else if (auto* combo = qobject_cast<QComboBox*>(widget))
        {
            block->parameters[key] = combo->currentData().toString();
        }
        else if (auto* editor = qobject_cast<QLineEdit*>(widget))
        {
            block->parameters[key] = editor->text();
        }
    }

    emit projectModified();

    QMessageBox::information(
        this,
        "Parameters",
        "Block parameters updated."
    );
}
