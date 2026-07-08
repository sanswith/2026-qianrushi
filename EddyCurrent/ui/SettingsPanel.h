#ifndef SETTINGSPANEL_H
#define SETTINGSPANEL_H

#include <QString>
#include <QWidget>

class ElaLineEdit;
class ElaPushButton;
class ElaSlider;
class ElaToggleSwitch;
class QLabel;
class QFrame;

class SettingsPanel : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPanel(QWidget *parent = nullptr);
    void refreshTheme();

    void setPaths(const QString &csvPath, const QString &imagePath);
    void setStartupOptions(bool adaptiveEnabled, bool autoCalibrationEnabled, bool filterEnabled);
    QString csvPath() const;
    QString imagePath() const;
    bool startupAdaptiveWindowEnabled() const;
    bool startupAutoCalibrationEnabled() const;
    bool startupFilterEnabled() const;
    bool highQualityRenderingPreferred() const;
    qreal curveLineWidth() const;
    void setCurveLineWidth(qreal width);
    void setHighQualityRenderingPreferred(bool preferred);
    int refreshRateFps() const;
    void setRefreshRateFps(int fps);
    void setNotice(const QString &message, bool isError);
    void clearNotice();

signals:
    void browseCsvRequested();
    void browseImageRequested();
    void pathsEdited();
    void saveRequested(const QString &csvPath, const QString &imagePath);
    void curveLineWidthChanged(qreal width);
    void highQualityRenderingPreferenceChanged(bool preferred);
    void refreshRateChanged(int fps);

private:
    void buildUi();
    void connectSignals();

    ElaLineEdit *m_csvPathEdit = nullptr;
    ElaLineEdit *m_imagePathEdit = nullptr;
    ElaToggleSwitch *m_startupAdaptiveWindowSwitch = nullptr;
    ElaToggleSwitch *m_startupAutoCalibrationSwitch = nullptr;
    ElaToggleSwitch *m_startupFilterSwitch = nullptr;
    ElaToggleSwitch *m_highQualityRenderingSwitch = nullptr;
    ElaSlider *m_refreshRateSlider = nullptr;
    QLabel *m_refreshRateValueLabel = nullptr;
    ElaPushButton *m_browseCsvButton = nullptr;
    ElaPushButton *m_browseImageButton = nullptr;
    ElaPushButton *m_saveButton = nullptr;
    ElaSlider *m_curveLineWidthSlider = nullptr;
    QLabel *m_curveLineWidthValueLabel = nullptr;
    QLabel *m_noticeLabel = nullptr;
    QLabel *m_authorLabel = nullptr;
    QFrame *m_noticeCard = nullptr;
    bool m_noticeIsError = false;
    bool m_updatingUi = false;
};

#endif // SETTINGSPANEL_H