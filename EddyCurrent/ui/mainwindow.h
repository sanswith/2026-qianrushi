#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCloseEvent>
#include <QElapsedTimer>
#include <QEvent>
#include <QList>
#include <functional>
#include <QVector>

#include "ElaWindow.h"
#include "ElaDef.h"

class AcquisitionController;
class AutoCalibrationController;
class ChannelModel;
class ConnectionPanel;
class DataLoadPanel;
class DisplayPanel;
class DisplayRangeController;
class ExportManager;
class FeatureListPanel;
class ImportedSessionData;
class ImportedSessionService;
class ImportedSessionState;
class ImportController;
class ParameterPanel;
class RealTimePlotter;
class SerialController;
class SessionDataStore;
class SettingsCoordinator;
class SettingsPanel;
class SideNavBar;
class StorageSettingsController;
class TransportSessionService;
class TransportSessionState;
class ViewStateController;
class QSplitter;
class QStackedWidget;
class QWidget;

// Thin coordinator: creates and wires all sub-components.
// Does not build any UI directly — delegates completely to the panel classes.
class MainWindow : public ElaWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event)   override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void refreshTheme();
    void applyStoredThemeMode();
    void persistThemeMode();
    // One-time setup helpers called from the constructor
    void configureWindow();
    void buildWorkspaceLayout();
    void createControllers();
    void wireSignals();
    void wireNavigationSignals();
    void wireSettingsSignals();
    void wireConnectionSignals();
    void wireParameterSignals();
    void wireDataLoadSignals();
    void wireDisplaySignals();
    void wireAcquisitionSignals();
    void wireImportSignals();
    void wireExportSignals();
    void initializeDefaults();
    bool validateStoragePaths(bool forceToSettings, const QString &reason = QString());
    void openSettingsPanel(const QString &notice = QString(), bool isError = false);
    bool executeWithPendingSettingsCheck(const std::function<void()> &nextAction);
    bool confirmPendingSettingsChanges();
    bool isSettingsViewActive() const;
    void applyStoredStartupFeatureSettings();
    void applyStartupFeatureSettings(bool adaptiveEnabled,
                                     bool autoCalibrationEnabled,
                                     bool filterEnabled);
    void persistStartupFeatureSettingsFromUi();
    bool saveSettingsFromPanel(QString *errorMessage = nullptr,
                               QString *sessionFilePath = nullptr,
                               bool showErrorMessageBar = false);

    // Panel-toggle helpers
    void showPanel(int index);  // 0=connection, 1=parameter, 2=feature-list, 3=dataload, 4=settings
    void toggleParamPanel();
    bool isPanelVisible() const;
    void refreshScrollBarAfterParamChange();
    void applyAdaptiveWindowRange();
    void restoreManualYRange();

    // ------- UI structure -------
    SideNavBar       *m_navBar         = nullptr;
    QWidget          *m_paramPanel     = nullptr;  // wraps m_paramStack
    QStackedWidget   *m_paramStack     = nullptr;
    QStackedWidget   *m_contentStack   = nullptr;
    ConnectionPanel  *m_connectionPanel = nullptr;
    ParameterPanel   *m_parameterPanel = nullptr;
    FeatureListPanel *m_featureListPanel = nullptr;
    DataLoadPanel    *m_dataLoadPanel  = nullptr;
    SettingsPanel    *m_settingsPanel  = nullptr;
    DisplayPanel     *m_displayPanel   = nullptr;
    QSplitter        *m_workspaceSplitter = nullptr;

    bool m_paramPanelCollapsed        = false;
    int  m_lastParamPanelWidth        = 280;
    bool m_workspaceSplitInitialized  = false;
    int  m_lastWorkspacePanelIndex    = 0;
    int  m_activePanelIndex           = 0;  // 0=connection, 1=parameter, 2=feature-list, 3=dataload, 4=settings

    // ------- Business objects -------
    SerialController     *m_serialController     = nullptr;
    ViewStateController  *m_viewStateController  = nullptr;
    ChannelModel         *m_channelModel         = nullptr;
    SessionDataStore     *m_sessionStore         = nullptr;
    ImportedSessionData  *m_importedSessionData  = nullptr;
    RealTimePlotter      *m_plotter              = nullptr;
    RealTimePlotter      *m_patternPlotter       = nullptr; // ben
    AcquisitionController *m_acquisition         = nullptr;
    ExportManager        *m_exportManager        = nullptr;
    DisplayRangeController *m_displayRangeController = nullptr;
    AutoCalibrationController *m_autoCalibrationController = nullptr;
    ImportController     *m_importController     = nullptr;
    StorageSettingsController *m_storageSettingsController = nullptr;
    SettingsCoordinator  *m_settingsCoordinator  = nullptr;
    TransportSessionService *m_transportSessionService = nullptr;
    TransportSessionState *m_transportSessionState = nullptr;
    ImportedSessionService *m_importedSessionService = nullptr;
    ImportedSessionState *m_importedSessionState = nullptr;
};

#endif // MAINWINDOW_H
