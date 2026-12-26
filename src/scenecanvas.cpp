
#include "scenecanvas.h"

#include <QDir>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QUuid>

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
    placementAssetId.clear();
    update();
}

void SceneCanvas::setScene(const QString& id)
{
    sceneId = id;
    selectedId.clear();
    placementAssetId.clear();
    update();
    emit selectionChanged();
}

void SceneCanvas::setPlacementAsset(const QString& assetId)
{
    placementAssetId = assetId;
    selectedId.clear();
    setFocus();
    update();
}

QString SceneCanvas::selectedInstanceId() const
{
    return selectedId;
}

ProjectScene* SceneCanvas::findScene()
{
    return project ? project->findScene(sceneId) : nullptr;
}

QRect SceneCanvas::canvasRect() const
{
    if (!project)
        return {};

    const int width = project->resolutionWidth * project->gridSize;
    const int height = project->resolutionHeight * project->gridSize;

    return QRect(
        (this->width() - width) / 2,
        (this->height() - height) / 2,
        width,
        height
    );
}

QString SceneCanvas::absoluteAssetPath(const QString& assetId) const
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
    const SceneSpriteInstance& sprite
) const
{
    if (!project)
        return {};

    const ProjectAsset* asset = project->findAsset(sprite.assetId);

    if (!asset)
        return {};

    QPixmap pixmap(absoluteAssetPath(sprite.assetId));

    if (pixmap.isNull())
        return {};

    const QRect canvas = canvasRect();

    return QRect(
        canvas.left() + sprite.x * project->gridSize,
        canvas.top() + sprite.y * project->gridSize,
        pixmap.width(),
        pixmap.height()
    );
}

SceneSpriteInstance* SceneCanvas::findInstance(const QString& id)
{
    ProjectScene* scene = project ? project->findScene(sceneId) : nullptr;

    if (!scene)
        return nullptr;

    for (SceneSpriteInstance& sprite : scene->sprites)
    {
        if (sprite.id == id)
            return &sprite;
    }

    return nullptr;
}

SceneSpriteInstance* SceneCanvas::instanceAt(const QPoint& position)
{
    ProjectScene* scene = project ? project->findScene(sceneId) : nullptr;

    if (!scene)
        return nullptr;

    // Later instances are drawn on top, so check them first.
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
        painter.drawText(rect(), Qt::AlignCenter, "No project loaded");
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
        painter.drawLine(px, area.top(), px, area.bottom());
    }

    for (int y = 0; y <= project->resolutionHeight; ++y)
    {
        const int py = area.top() + y * project->gridSize;
        painter.drawLine(area.left(), py, area.right(), py);
    }

    for (const SceneSpriteInstance& sprite : scene->sprites)
    {
        QPixmap pixmap(absoluteAssetPath(sprite.assetId));

        if (pixmap.isNull())
            continue;

        const QRect destination = spriteRect(sprite);

        painter.drawPixmap(destination.topLeft(), pixmap);

        if (sprite.id == selectedId)
        {
            painter.setPen(QPen(Qt::blue, 2, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(destination.adjusted(-2, -2, 2, 2));
        }
    }

    if (!placementAssetId.isEmpty())
    {
        painter.setPen(QPen(Qt::blue, 1, Qt::DashLine));
        painter.drawText(
            QRect(area.left(), area.bottom() + 8, area.width(), 24),
            Qt::AlignLeft,
            "Placement mode: click a grid cell to place the selected sprite."
        );
    }

    painter.setPen(QPen(Qt::black, 1));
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

    if (!placementAssetId.isEmpty())
    {
        const ProjectAsset* asset = project->findAsset(placementAssetId);

        if (!asset || asset->type != "sprite")
            return;

        const int x = (position.x() - area.left()) / project->gridSize;
        const int y = (position.y() - area.top()) / project->gridSize;

        if (x < 0 || y < 0
            || x >= project->resolutionWidth
            || y >= project->resolutionHeight)
            return;

        SceneSpriteInstance instance;
        instance.id = QUuid::createUuid().toString(
            QUuid::WithoutBraces
        );
        instance.assetId = placementAssetId;
        instance.x = x;
        instance.y = y;

        scene->sprites.append(instance);

        selectedId = instance.id;
        placementAssetId.clear();

        emit sceneModified();
        emit selectionChanged();

        update();
        return;
    }

    SceneSpriteInstance* sprite = instanceAt(position);

    if (!sprite)
    {
        selectedId.clear();
        emit selectionChanged();
        update();
        return;
    }

    selectedId = sprite->id;
    dragging = true;
    dragChanged = false;

    const QRect spriteArea = spriteRect(*sprite);
    dragOffset = position - spriteArea.topLeft();

    emit selectionChanged();
    update();
}

void SceneCanvas::mouseMoveEvent(QMouseEvent* event)
{
    if (!dragging || !project)
        return;

    SceneSpriteInstance* sprite = findInstance(selectedId);

    if (!sprite)
        return;

    const QRect area = canvasRect();
    const QPoint desiredPosition = event->pos() - dragOffset;

    int x = (desiredPosition.x() - area.left()) / project->gridSize;
    int y = (desiredPosition.y() - area.top()) / project->gridSize;

    x = qBound(0, x, project->resolutionWidth - 1);
    y = qBound(0, y, project->resolutionHeight - 1);

    if (sprite->x != x || sprite->y != y)
    {
        sprite->x = x;
        sprite->y = y;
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
    ProjectScene* scene = project ? project->findScene(sceneId) : nullptr;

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
