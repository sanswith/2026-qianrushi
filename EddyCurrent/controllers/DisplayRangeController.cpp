#include "DisplayRangeController.h"

#include "CScanWidget.h"
#include "RealTimePlotter.h"

DisplayRangeController::DisplayRangeController(QObject *parent)
    : QObject(parent)
{
}

void DisplayRangeController::setDependencies(RealTimePlotter *plotter, CScanWidget *cscanWidget)
{
    m_plotter = plotter;
    m_cscanWidget = cscanWidget;
}

void DisplayRangeController::setAdaptiveEnabled(bool enabled)
{
    m_adaptiveEnabled = enabled;
}

bool DisplayRangeController::isAdaptiveEnabled() const
{
    return m_adaptiveEnabled;
}

void DisplayRangeController::setManualRange(double minValue, double maxValue)
{
    m_manualMin = minValue;
    m_manualMax = maxValue;
}

void DisplayRangeController::applyManualRange()
{
    if (!m_plotter) {
        return;
    }

    m_plotter->setYRange(m_manualMin, m_manualMax);
    if (m_cscanWidget) {
        m_cscanWidget->setValueRange(m_manualMin, m_manualMax);
    }
}

void DisplayRangeController::applyAdaptiveRange()
{
    if (!m_plotter || !m_cscanWidget) {
        return;
    }

    double minValue = 0.0;
    double maxValue = 0.0;
    if (!m_plotter->currentWindowValueRange(minValue, maxValue)) {
        return;
    }

    double rangeMin = minValue;
    double rangeMax = maxValue;
    const double span = maxValue - minValue;
    if (span <= 1e-9) {
        const double padding = qMax(1.0, qAbs(maxValue) * 0.1 + 1.0);
        rangeMin = minValue - padding;
        rangeMax = maxValue + padding;
    } else {
        const double padding = span * 0.1;
        rangeMin -= padding;
        rangeMax += padding;
    }

    m_plotter->setYRange(rangeMin, rangeMax);
    m_cscanWidget->setValueRange(rangeMin, rangeMax);
}

void DisplayRangeController::refreshRangeForCurrentMode(bool running)
{
    if (m_adaptiveEnabled && running) {
        applyAdaptiveRange();
    } else {
        applyManualRange();
    }
}