#ifndef SIGNALPLOTWIDGET_H
#define SIGNALPLOTWIDGET_H

#include "qcustomplot/qcustomplot.h"

class QRubberBand;

class SignalPlotWidget : public QCustomPlot
{
    Q_OBJECT
public:
    explicit SignalPlotWidget(QWidget *parent = nullptr);

    QRect plotRect() const;

signals:
    void plotRectChanged();
    void fitToViewRequested();
    void yAxisRangeManuallyChanged(double min, double max);
    void yAxisManualZoomCancelRequested();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void handleCtrlWheelZoom(QWheelEvent *event);
    void startRubberBand(const QPoint &pos);
    void updateRubberBand(const QPoint &pos);
    void finishRubberBand();

    QRubberBand *m_rubberBand = nullptr;
    QPoint m_rubberBandOrigin;
    bool m_rubberBandActive = false;
};

#endif // SIGNALPLOTWIDGET_H
