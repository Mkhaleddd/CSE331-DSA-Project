#include "graph_widget.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsSimpleTextItem>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <vector>

namespace gui {

namespace {

constexpr double kPi = 3.14159265358979323846;

bool hasEdge(const Graph& graph, int from, int to) {
    const auto& following = graph.user(from).following;
    return std::find(following.begin(), following.end(), to) != following.end();
}

} // namespace

GraphWidget::GraphWidget(QWidget* parent)
    : QGraphicsView(parent),
      m_scene(new QGraphicsScene(this)) {
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::TextAntialiasing, true);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setBackgroundBrush(QColor("#F8FAFC"));
}

void GraphWidget::clearGraph() {
    m_scene->clear();
    m_scene->setSceneRect(QRectF());
}

void GraphWidget::setGraph(const Graph& graph, int influencerIdx, int activeIdx) {
    m_scene->clear();

    const int n = graph.size();
    if (n == 0) {
        auto* emptyText = m_scene->addSimpleText("No users to display. Load valid XML and click Refresh Graph.");
        emptyText->setBrush(QColor("#64748B"));
        QFont f = emptyText->font();
        f.setPointSize(11);
        emptyText->setFont(f);
        m_scene->setSceneRect(emptyText->boundingRect().adjusted(-40, -40, 40, 40));
        resetView();
        return;
    }

    const double nodeRadius = 46.0;
    const double layoutRadius = (n == 1) ? 0.0 : std::max(165.0, n * 42.0);
    std::vector<QPointF> positions(n);

    for (int i = 0; i < n; ++i) {
        double angle = -kPi / 2.0 + (2.0 * kPi * i) / n;
        positions[i] = QPointF(layoutRadius * std::cos(angle),
                               layoutRadius * std::sin(angle));
    }

    // Draw directed edges first (behind nodes)
    const QColor edgeColor("#475569");
    const QPen edgePen(edgeColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    const double arrowSize = 11.0;

    for (int from = 0; from < n; ++from) {
        const User& u = graph.user(from);
        for (int to : u.following) {
            if (to < 0 || to >= n || to == from) continue;

            const QPointF p1 = positions[from];
            const QPointF p2 = positions[to];
            const QPointF diff = p2 - p1;
            const double dist = std::hypot(diff.x(), diff.y());
            if (dist < 1e-3) continue;

            const QPointF unit(diff.x() / dist, diff.y() / dist);
            const QPointF normal(-unit.y(), unit.x());
            const bool bidirectional = hasEdge(graph, to, from);

            QPainterPath path;
            QPointF endPoint;
            QPointF tangentDir;

            if (bidirectional) {
                const double curveOffset = std::min(48.0, dist * 0.18);
                const QPointF mid = (p1 + p2) * 0.5 + normal * curveOffset;

                const QPointF startDir = mid - p1;
                const double startLen = std::hypot(startDir.x(), startDir.y());
                const QPointF startPt = p1 + (startDir / startLen) * nodeRadius;

                const QPointF endDir = p2 - mid;
                const double endLen = std::hypot(endDir.x(), endDir.y());
                tangentDir = endDir / endLen;
                endPoint = p2 - tangentDir * (nodeRadius + 2.0);

                path.moveTo(startPt);
                path.quadTo(mid, endPoint);
            } else {
                const QPointF startPt = p1 + unit * nodeRadius;
                endPoint = p2 - unit * (nodeRadius + 2.0);
                tangentDir = unit;

                path.moveTo(startPt);
                path.lineTo(endPoint);
            }

            auto* edgeItem = m_scene->addPath(path, edgePen);
            edgeItem->setZValue(1);

            // Arrowhead
            const double angle = std::atan2(tangentDir.y(), tangentDir.x());
            const QPointF a1 = endPoint - QPointF(std::cos(angle - kPi / 6.0) * arrowSize,
                                                  std::sin(angle - kPi / 6.0) * arrowSize);
            const QPointF a2 = endPoint - QPointF(std::cos(angle + kPi / 6.0) * arrowSize,
                                                  std::sin(angle + kPi / 6.0) * arrowSize);
            QPolygonF arrowHead;
            arrowHead << endPoint << a1 << a2;
            auto* arrowItem = m_scene->addPolygon(arrowHead, QPen(edgeColor), QBrush(edgeColor));
            arrowItem->setZValue(2);
        }
    }

    // Draw nodes
    QFont nameFont("Segoe UI", 9, QFont::DemiBold);
    QFont idFont("Segoe UI", 8);

    for (int i = 0; i < n; ++i) {
        const User& u = graph.user(i);
        const QPointF pos = positions[i];

        QColor fillColor("#DBEAFE");
        QColor borderColor("#2563EB");
        double borderWidth = 2.2;

        if (i == influencerIdx && i == activeIdx) {
            fillColor = QColor("#FEF3C7");
            borderColor = QColor("#D97706");
            borderWidth = 3.2;
        } else if (i == influencerIdx) {
            fillColor = QColor("#FEF9C3");
            borderColor = QColor("#CA8A04");
            borderWidth = 3.0;
        } else if (i == activeIdx) {
            fillColor = QColor("#DCFCE7");
            borderColor = QColor("#16A34A");
            borderWidth = 3.0;
        }

        auto* circle = m_scene->addEllipse(
            pos.x() - nodeRadius, pos.y() - nodeRadius,
            nodeRadius * 2.0, nodeRadius * 2.0,
            QPen(borderColor, borderWidth),
            QBrush(fillColor)
        );
        circle->setZValue(3);

        QString tooltip = QString("Name: %1\nID: %2\nFollowers: %3\nFollowing: %4")
                              .arg(QString::fromStdString(u.name))
                              .arg(QString::fromStdString(u.id))
                              .arg(u.followers.size())
                              .arg(u.following.size());
        if (i == influencerIdx) tooltip += "\n★ Most Influencer";
        if (i == activeIdx) tooltip += "\n⚡ Most Active";
        circle->setToolTip(tooltip);

        QString displayName = QString::fromStdString(u.name);
        if (displayName.size() > 14) {
            displayName = displayName.left(12) + "...";
        }
        auto* nameItem = m_scene->addSimpleText(displayName, nameFont);
        nameItem->setBrush(QColor("#0F172A"));
        QRectF nb = nameItem->boundingRect();
        nameItem->setPos(pos.x() - nb.width() / 2.0, pos.y() - nb.height() - 1.0);
        nameItem->setZValue(4);
        nameItem->setToolTip(tooltip);

        auto* idItem = m_scene->addSimpleText("ID: " + QString::fromStdString(u.id), idFont);
        idItem->setBrush(QColor("#334155"));
        QRectF ib = idItem->boundingRect();
        idItem->setPos(pos.x() - ib.width() / 2.0, pos.y() + 3.0);
        idItem->setZValue(4);
        idItem->setToolTip(tooltip);
    }

    QRectF bounds = m_scene->itemsBoundingRect();
    m_scene->setSceneRect(bounds.adjusted(-60, -60, 60, 60));
    resetView();
}

void GraphWidget::zoomInView() {
    scale(1.2, 1.2);
}

void GraphWidget::zoomOutView() {
    scale(1.0 / 1.2, 1.0 / 1.2);
}

void GraphWidget::resetView() {
    resetTransform();
    if (!m_scene->sceneRect().isNull()) {
        fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
    }
}

bool GraphWidget::exportImage(const QString& filePath) {
    QRectF rect = m_scene->itemsBoundingRect().adjusted(-40, -40, 40, 40);
    if (rect.isEmpty()) return false;

    const double scaleFactor = 2.0;
    QImage image(static_cast<int>(rect.width() * scaleFactor),
                 static_cast<int>(rect.height() * scaleFactor),
                 QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    m_scene->render(&painter, QRectF(0, 0, image.width(), image.height()), rect);
    painter.end();

    return image.save(filePath);
}

void GraphWidget::wheelEvent(QWheelEvent* event) {
    if (event->angleDelta().y() > 0) {
        zoomInView();
    } else if (event->angleDelta().y() < 0) {
        zoomOutView();
    }
    event->accept();
}

} // namespace gui
