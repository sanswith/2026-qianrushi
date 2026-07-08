#ifndef FEATURELISTPANEL_H
#define FEATURELISTPANEL_H

#include <QWidget>

class ElaToggleSwitch;
class QLabel;
class ElaDoubleSpinBox;
class ElaSpinBox;

class FeatureListPanel : public QWidget
{
    Q_OBJECT
public:
    explicit FeatureListPanel(QWidget *parent = nullptr);

    void setAutoCalibrationAvailable(bool available);
    void setAdaptiveWindowEnabled(bool enabled);
    void setAutoCalibrationEnabled(bool enabled);
    void setFilterEnabled(bool enabled);
    void setFilterCutoff(double value);
    void refreshTheme();

signals:
    void adaptiveWindowToggled(bool enabled);
    void autoCalibrationToggled(bool enabled);
    void autoCalibrationThresholdChanged(double value);
    void autoCalibrationDurationChanged(int durationMs);
    void filterToggled(bool enabled);
    void filterCutoffChanged(double value);

private:
    void buildUi();

    QWidget *m_adaptiveWindowRow               = nullptr;
    QWidget *m_autoCalibrationWidget           = nullptr;
    QWidget *m_autoCalibrationParamCard        = nullptr;
    QWidget *m_filterWidget                    = nullptr;
    QWidget *m_filterParamCard                 = nullptr;
    ElaToggleSwitch *m_adaptiveWindowSwitch     = nullptr;
    ElaToggleSwitch *m_autoCalibrationSwitch    = nullptr;
    ElaToggleSwitch *m_filterSwitch             = nullptr;
    ElaDoubleSpinBox *m_autoCalibrationThreshold = nullptr;
    ElaDoubleSpinBox *m_filterCutoff            = nullptr;
    QLabel           *m_filterHint              = nullptr;
    ElaSpinBox       *m_autoCalibrationDuration  = nullptr;
};

#endif // FEATURELISTPANEL_H