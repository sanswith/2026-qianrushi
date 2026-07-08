#ifndef DISPLAYRANGECONTROLLER_H
#define DISPLAYRANGECONTROLLER_H

#include <QObject>

class CScanWidget;
class RealTimePlotter;

class DisplayRangeController : public QObject
{
    Q_OBJECT
public:
    explicit DisplayRangeController(QObject *parent = nullptr);

    void setDependencies(RealTimePlotter *plotter, CScanWidget *cscanWidget);

    void setAdaptiveEnabled(bool enabled);
    bool isAdaptiveEnabled() const;

    void setManualRange(double minValue, double maxValue);
    void applyManualRange();
    void applyAdaptiveRange();
    void refreshRangeForCurrentMode(bool running);

private:
    RealTimePlotter *m_plotter = nullptr;
    CScanWidget *m_cscanWidget = nullptr;
    bool m_adaptiveEnabled = false;
    double m_manualMin = 0.0;
    double m_manualMax = 100.0;
};

#endif // DISPLAYRANGECONTROLLER_H