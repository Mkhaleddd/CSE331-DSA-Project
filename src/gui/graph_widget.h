#pragma once

#include "../network/graph.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QString>

class QWheelEvent;

namespace gui {

class GraphWidget : public QGraphicsView {
    Q_OBJECT

public:
    explicit GraphWidget(QWidget* parent = nullptr);

    void setGraph(const Graph& graph, int influencerIdx = -1, int activeIdx = -1);
    void clearGraph();

    void zoomInView();
    void zoomOutView();
    void resetView();
    bool exportImage(const QString& filePath);

protected:
    void wheelEvent(QWheelEvent* event) override;

private:
    QGraphicsScene* m_scene = nullptr;
};

} // namespace gui
