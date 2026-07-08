#include "SignalPlotWidget.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QRubberBand>
#include <QResizeEvent>

SignalPlotWidget::SignalPlotWidget(QWidget *parent)
    : QCustomPlot(parent)
{
    setBufferDevicePixelRatio(devicePixelRatioF());
    setMouseTracking(true);
    setAutoFillBackground(false);
    setBackground(Qt::NoBrush);
    setInteractions(QCP::Interactions());
    setSelectionRectMode(QCP::srmNone);
    setNoAntialiasingOnDrag(true);
    setPlottingHint(QCP::phImmediateRefresh, false);
    setFocusPolicy(Qt::StrongFocus);

    legend->setVisible(false);
    xAxis2->setVisible(false);
    yAxis->setVisible(false);
    axisRect()->setupFullAxesBox(false);
    axisRect()->setBackground(Qt::NoBrush);
    axisRect()->setRangeDrag(Qt::Horizontal);
    axisRect()->setRangeZoom(Qt::Horizontal);
    axisRect()->setRangeDragAxes(xAxis, yAxis2);
    axisRect()->setRangeZoomAxes(xAxis, yAxis2);

    connect(this, &QCustomPlot::afterReplot, this, &SignalPlotWidget::plotRectChanged);
}

QRect SignalPlotWidget::plotRect() const
{
    if (QCPAxisRect *rect = axisRect()) {
        return rect->rect();
    }
    return this->rect();
}

void SignalPlotWidget::resizeEvent(QResizeEvent *event)
{
    QCustomPlot::resizeEvent(event);
    setBufferDevicePixelRatio(devicePixelRatioF());
    emit plotRectChanged();
}

void SignalPlotWidget::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        setFocus(Qt::MouseFocusReason);
        handleCtrlWheelZoom(event);
        event->accept();
        return;
    }
    QCustomPlot::wheelEvent(event);
}

void SignalPlotWidget::handleCtrlWheelZoom(QWheelEvent *event)
{
    QCPAxis *axis = yAxis2;
    if (!axis || !axis->visible()) return;

    const double center = axis->pixelToCoord(event->position().y());
    const double factor = (event->angleDelta().y() > 0) ? 0.85 : (1.0 / 0.85);

    const double newLower = center - (center - axis->range().lower) * factor;
    const double newUpper = center + (axis->range().upper - center) * factor;

    axis->setRange(newLower, newUpper);
    replot(rpQueuedReplot);
    emit yAxisRangeManuallyChanged(newLower, newUpper);
}

void SignalPlotWidget::mousePressEvent(QMouseEvent *event)
{
    if ((event->modifiers() & Qt::ControlModifier) && event->button() == Qt::LeftButton) {
        startRubberBand(event->pos());
        event->accept();
        return;
    }
    QCustomPlot::mousePressEvent(event);
}

void SignalPlotWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_rubberBandActive) {
        updateRubberBand(event->pos());
        event->accept();
        return;
    }
    QCustomPlot::mouseMoveEvent(event);
}

void SignalPlotWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_rubberBandActive && event->button() == Qt::LeftButton) {
        finishRubberBand();
        event->accept();
        return;
    }
    QCustomPlot::mouseReleaseEvent(event);
}

void SignalPlotWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape && !event->isAutoRepeat()) {
        emit yAxisManualZoomCancelRequested();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        emit fitToViewRequested();
        event->accept();
        return;
    }
    QCustomPlot::keyPressEvent(event);
}

void SignalPlotWidget::startRubberBand(const QPoint &pos)
{
    if (!m_rubberBand) {
        m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    }
    m_rubberBandOrigin = pos;
    m_rubberBand->setGeometry(QRect(pos, QSize()));
    m_rubberBand->show();
    m_rubberBandActive = true;
}

void SignalPlotWidget::updateRubberBand(const QPoint &pos)
{
    const QCPAxisRect *ar = axisRect();
    if (!ar) return;

    QRect rect(m_rubberBandOrigin, pos);
    rect.setLeft(ar->left());
    rect.setRight(ar->right());
    m_rubberBand->setGeometry(rect.normalized());
}

void SignalPlotWidget::finishRubberBand()
{
    if (m_rubberBand) {
        m_rubberBand->hide();
    }
    m_rubberBandActive = false;

    QCPAxis *axis = yAxis2;
    if (!axis || !axis->visible()) return;

    const QRect geom = m_rubberBand->geometry();
    if (geom.height() < 2) return;

    double top = axis->pixelToCoord(geom.top());
    double bottom = axis->pixelToCoord(geom.bottom());

    if (top < bottom) {
        std::swap(top, bottom);
    }

    if (qAbs(top - bottom) > 1e-9) {
        axis->setRange(bottom, top);
        replot(rpQueuedReplot);
        emit yAxisRangeManuallyChanged(bottom, top);
    }
}
