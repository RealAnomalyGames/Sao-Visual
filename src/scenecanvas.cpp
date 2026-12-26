
#include "scenecanvas.h"

#include <QDir>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QUuid>
#include <QFontMetrics>

SceneCanvas::SceneCanvas(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(500, 400);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

void SceneCanvas::setProject(
    Project* newProject,
    const QString& filePath
)
{
    project = newProject;
    projectFilePath = filePath;

    selectedId.clear();
    placementSpriteId.clear();

    update();
}

void SceneCanvas::setScene(const QString& id)
{
    sceneId = id;

    selectedId.clear();
    placementSpriteId.clear();

    update();
    emit selectionChanged();
}

void SceneCanvas::setPlacementSprite(const QString& spriteId)
{
    placementSpriteId = spriteId;
    selectedId.clear();

    setFocus();
    update();
}

QString SceneCanvas::selectedInstanceId() const
{
    return selectedId;
}

QRect SceneCanvas::canvasRect() const
{
    if (!project)
        return {};

    const int width =
        project->resolutionWidth * project->gridSize;

    const int height =
        project->resolutionHeight * project->gridSize;

    return QRect(
        (this->width() - width) / 2,
        (this->height() - height) / 2,
        width,
        height
    );
}

QString SceneCanvas::absoluteAssetPath(
    const QString& assetId
) const
{
    if (!project)
        return {};

    const ProjectAsset* asset = project->findAsset(assetId);

    if (!asset)
        return {};

    return QDir(QFileInfo(projectFilePath).absolutePath())
        .filePath(asset->path);
}

QRect SceneCanvas::spriteRect(
    const SceneSpriteInstance& instance
) const
{
    if (!project)
        return {};

    const SpriteDefinition* sprite =
        project->findSprite(instance.spriteId);

    if (!sprite)
        return {};

    const QRect area = canvasRect();
    const int cellSize = project->gridSize;

    int width = cellSize;
    int height = cellSize;

    if (!sprite->imageAssetId.isEmpty())
    {
        const QPixmap pixmap(
            absoluteAssetPath(sprite->imageAssetId)
        );

        if (!pixmap.isNull())
        {
            width = pixmap.width();
            height = pixmap.height();
        }
    }

    return QRect(
        area.left() + instance.x * cellSize,
        area.top() + instance.y * cellSize,
        width,
        height
    );
}

SceneSpriteInstance* SceneCanvas::findInstance(
    const QString& id
)
{
    ProjectScene* scene =
        project ? project->findScene(sceneId) : nullptr;

    if (!scene)
        return nullptr;

    for (SceneSpriteInstance& instance : scene->sprites)
    {
        if (instance.id == id)
            return &instance;
    }

    return nullptr;
}

SceneSpriteInstance* SceneCanvas::instanceAt(
    const QPoint& position
)
{
    ProjectScene* scene =
        project ? project->findScene(sceneId) : nullptr;

    if (!scene)
        return nullptr;

    for (int i = scene->sprites.size() - 1; i >= 0; --i)
    {
        if (spriteRect(scene->sprites[i]).contains(position))
            return &scene->sprites[i];
    }

    return nullptr;
}

void SceneCanvas::paintEvent(QPaintEvent*)
{
    QPainter painter(this);

    painter.fillRect(rect(), QColor("#808080"));

    if (!project)
    {
        painter.drawText(
            rect(),
            Qt::AlignCenter,
            "No project loaded"
        );

        return;
    }

    drawCanvas(painter);
}

void SceneCanvas::drawCanvas(QPainter& painter)
{
    ProjectScene* scene = project->findScene(sceneId);

    if (!scene)
        return;

    const QRect area = canvasRect();

    painter.fillRect(area, Qt::white);

    painter.setPen(QPen(QColor("#C0C0C0"), 1));

    for (int x = 0; x <= project->resolutionWidth; ++x)
    {
        const int px = area.left() + x * project->gridSize;

        painter.drawLine(
            px, area.top(),
            px, area.bottom()
        );
    }

    for (int y = 0; y <= project->resolutionHeight; ++y)
    {
        const int py = area.top() + y * project->gridSize;

        painter.drawLine(
            area.left(), py,
            area.right(), py
        );
    }

    for (const SceneSpriteInstance& instance : scene->sprites)
    {
        const SpriteDefinition* sprite =
            project->findSprite(instance.spriteId);

        if (!sprite)
            continue;

        const QRect destination = spriteRect(instance);

        if (!sprite->imageAssetId.isEmpty())
        {
            const QPixmap pixmap(
                absoluteAssetPath(sprite->imageAssetId)
            );

            if (!pixmap.isNull())
                painter.drawPixmap(destination.topLeft(), pixmap);
        }
        else
        {
            painter.fillRect(
                destination,
                QColor(0, 0, 128, 35)
            );

            painter.setPen(
                QPen(QColor("#000080"), 1, Qt::DashLine)
            );

            painter.drawRect(destination);

            painter.setPen(QColor("#000080"));

            painter.drawText(
                destination.adjusted(2, 2, -2, -2),
                Qt::AlignCenter,
                sprite->name.left(10)
            );
        }

        if (instance.id == selectedId)
        {
            painter.setPen(
                QPen(QColor("#0000FF"), 2, Qt::DashLine)
            );

            painter.setBrush(Qt::NoBrush);

            painter.drawRect(
                destination.adjusted(-2, -2, 2, 2)
            );
        }
    }

    if (!placementSpriteId.isEmpty())
    {
        painter.setPen(QColor("#000080"));

        painter.drawText(
            QRect(
                area.left(),
                area.bottom() + 8,
                area.width(),
                24
            ),
            Qt::AlignLeft,
            "Placement mode: click a grid cell to place the selected sprite."
        );
    }

    painter.setPen(Qt::black);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(area);
}

void SceneCanvas::mousePressEvent(QMouseEvent* event)
{
    if (!project || event->button() != Qt::LeftButton)
        return;

    ProjectScene* scene = project->findScene(sceneId);

    if (!scene)
        return;

    const QPoint position = event->pos();
    const QRect area = canvasRect();

    if (!area.contains(position))
        return;

    if (!placementSpriteId.isEmpty())
    {
        if (!project->findSprite(placementSpriteId))
            return;

        const int x =
            (position.x() - area.left()) / project->gridSize;

        const int y =
            (position.y() - area.top()) / project->gridSize;

        if (x < 0 || y < 0 ||
            x >= project->resolutionWidth ||
            y >= project->resolutionHeight)
            return;

        SceneSpriteInstance instance;

        instance.id = QUuid::createUuid().toString(
            QUuid::WithoutBraces
        );

        instance.spriteId = placementSpriteId;
        instance.x = x;
        instance.y = y;

        scene->sprites.append(instance);

        selectedId = instance.id;
        placementSpriteId.clear();

        emit sceneModified();
        emit selectionChanged();

        update();
        return;
    }

    SceneSpriteInstance* instance = instanceAt(position);

    if (!instance)
    {
        selectedId.clear();

        emit selectionChanged();
        update();

        return;
    }

    selectedId = instance->id;

    dragging = true;
    dragChanged = false;

    dragOffset = position - spriteRect(*instance).topLeft();

    emit selectionChanged();
    update();
}

void SceneCanvas::mouseMoveEvent(QMouseEvent* event)
{
    if (!dragging || !project)
        return;

    SceneSpriteInstance* instance = findInstance(selectedId);

    if (!instance)
        return;

    const QRect area = canvasRect();
    const QRect currentRect = spriteRect(*instance);

    const QPoint desiredPosition =
        event->pos() - dragOffset;

    int x = (desiredPosition.x() - area.left())
        / project->gridSize;

    int y = (desiredPosition.y() - area.top())
        / project->gridSize;

    const int maxX = qMax(
        0,
        project->resolutionWidth -
        qMax(1, (currentRect.width() + project->gridSize - 1)
                 / project->gridSize)
    );

    const int maxY = qMax(
        0,
        project->resolutionHeight -
        qMax(1, (currentRect.height() + project->gridSize - 1)
                 / project->gridSize)
    );

    x = qBound(0, x, maxX);
    y = qBound(0, y, maxY);

    if (instance->x != x || instance->y != y)
    {
        instance->x = x;
        instance->y = y;

        dragChanged = true;
        update();
    }
}

void SceneCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;

    if (dragging && dragChanged)
        emit sceneModified();

    dragging = false;
    dragChanged = false;
}

void SceneCanvas::deleteSelectedInstance()
{
    ProjectScene* scene =
        project ? project->findScene(sceneId) : nullptr;

    if (!scene || selectedId.isEmpty())
        return;

    for (int i = 0; i < scene->sprites.size(); ++i)
    {
        if (scene->sprites[i].id == selectedId)
        {
            scene->sprites.removeAt(i);

            selectedId.clear();

            emit sceneModified();
            emit selectionChanged();

            update();
            return;
        }
    }
}

void SceneCanvas::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Delete)
    {
        deleteSelectedInstance();
        return;
    }

    QWidget::keyPressEvent(event);
}
