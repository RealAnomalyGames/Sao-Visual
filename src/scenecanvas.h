
#pragma once

#include "project.h"

#include <QWidget>
#include <QString>

class QPainter;

class SceneCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit SceneCanvas(QWidget* parent = nullptr);

    void setProject(Project* project, const QString& projectFilePath);
    void setScene(const QString& sceneId);
    void setPlacementAsset(const QString& assetId);

    QString selectedInstanceId() const;

    void deleteSelectedInstance();

signals:
    void sceneModified();
    void selectionChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    Project* project = nullptr;
    QString projectFilePath;
    QString sceneId;

    QString placementAssetId;
    QString selectedId;

    bool dragging = false;
    bool dragChanged = false;

    QPoint dragOffset;

    QRect canvasRect() const;
    QRect spriteRect(const SceneSpriteInstance& sprite) const;

    SceneSpriteInstance* findInstance(const QString& id);
    SceneSpriteInstance* instanceAt(const QPoint& position);
    QString absoluteAssetPath(const QString& assetId) const;

    void drawCanvas(QPainter& painter);
};
