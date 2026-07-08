#include "mainwindow.h"

#include "AcquisitionController.h"
#include "AutoCalibrationController.h"
#include "AppStyle.h"
#include "CScanWidget.h"
#include "ImportController.h"
#include "ImportedSessionData.h"
#include "ImportedSessionService.h"
#include "ImportedSessionState.h"
#include "ChannelModel.h"
#include "ConnectionPanel.h"
#include "DataLoadPanel.h"
#include "DisplayPanel.h"
#include "DisplayRangeController.h"
#include "ExportManager.h"
#include "FeatureListPanel.h"
#include "ParameterPanel.h"
#include "RealTimePlotter.h"
#include "SignalPlotWidget.h"
// #include "PatternConvolutionProcessor.h" //ben
#include "SerialController.h"
#include "SessionDataStore.h"
#include "SettingsCoordinator.h"
#include "SideNavBar.h"
#include "StorageSettingsController.h"
#include "StoragePathManager.h"
#include "TransportSessionService.h"
#include "TransportSessionState.h"
#include "SettingsPanel.h"
#include "ViewStateController.h"

#include "ElaMessageBar.h"
#include "ElaTheme.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShowEvent>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {
constexpr int kParamPanelMinWidth = 160;
constexpr int kNavBarWidth        = 88;
// 预创建图层数量：覆盖 8/16 通道两种典型场景。
// 这样首次采集前就完成图元创建，降低第一次进实时模式时的抖动。
constexpr int kPrewarmSeriesCount = 16;

enum class UnsavedSettingsAction {
    Cancel,
    Discard,
    Save,
};

QString lightMessageBoxStyleSheet()
{
    const auto p = AppStyle::palette(AppTheme::Light);
    return QStringLiteral(
               "QMessageBox{background:%1;}"
               "QMessageBox QLabel{color:%2; background:transparent; min-width:280px;}"
               "QPushButton{background:%3; color:%4; border:1px solid %5; border-radius:8px; min-width:88px; min-height:32px; padding:4px 14px;}"
               "QPushButton:hover{background:%6;}"
               "QPushButton:pressed{background:%7;}"
               ).arg(
            p.surfaceBg.name(QColor::HexArgb),
            p.textPrimary.name(QColor::HexArgb),
            p.inputBg.name(QColor::HexArgb),
            p.textPrimary.name(QColor::HexArgb),
            p.inputBorder.name(QColor::HexArgb),
            p.cardBg.name(QColor::HexArgb),
            p.windowBg.name(QColor::HexArgb));
}

void applyLightMessageBoxStyle(QMessageBox &messageBox)
{
    messageBox.setStyleSheet(lightMessageBoxStyleSheet());
}

QString dialogAccentColor(QMessageBox::Icon icon)
{
    switch (icon) {
    case QMessageBox::Warning:
        return QStringLiteral("#f59e0b");
    case QMessageBox::Critical:
        return QStringLiteral("#ef4444");
    case QMessageBox::Information:
    default:
        return AppStyle::palette().accent.name(QColor::HexArgb);
    }
}

QString dialogIconText(QMessageBox::Icon icon)
{
    switch (icon) {
    case QMessageBox::Warning:
    case QMessageBox::Critical:
        return QStringLiteral("!");
    case QMessageBox::Information:
    default:
        return QStringLiteral("i");
    }
}

void showLightMessageBox(QWidget *parent,
                         QMessageBox::Icon icon,
                         const QString &title,
                         const QString &text)
{
    const auto p = AppStyle::palette();

    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setModal(true);
    dialog.setFixedSize(420, 188);
    dialog.setStyleSheet(QStringLiteral(
                             "QDialog{background:%1;}"
                             "QFrame#messageCard{background:%2; border:1px solid %3; border-radius:16px;}"
                             "QFrame#divider{background:%3; min-height:1px; max-height:1px; border:none;}"
                             ).arg(
                                 p.windowBg.name(QColor::HexArgb),
                                 p.surfaceBg.name(QColor::HexArgb),
                                 p.cardBorder.name(QColor::HexArgb)));

    auto *rootLayout = new QVBoxLayout(&dialog);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(0);

    auto *card = new QFrame(&dialog);
    card->setObjectName(QStringLiteral("messageCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(0);

    auto *body = new QWidget(card);
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(24, 24, 24, 20);
    bodyLayout->setSpacing(16);

    auto *iconWrap = new QFrame(body);
    iconWrap->setFixedSize(56, 56);
    iconWrap->setStyleSheet(QStringLiteral(
                                "QFrame{background:%1; border:none; border-radius:16px;}"
                                ).arg(dialogAccentColor(icon)));
    auto *iconWrapLayout = new QVBoxLayout(iconWrap);
    iconWrapLayout->setContentsMargins(0, 0, 0, 0);
    auto *iconLabel = new QLabel(dialogIconText(icon), iconWrap);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setStyleSheet(QStringLiteral(
        "QLabel{color:white; background:transparent; font-size:28px; font-weight:700;}"
        ));
    iconWrapLayout->addWidget(iconLabel);

    auto *textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(0, 2, 0, 0);
    textLayout->setSpacing(6);

    auto *titleLabel = new QLabel(title, body);
    titleLabel->setStyleSheet(QStringLiteral(
                                  "QLabel{color:%1; font-size:18px; font-weight:700; background:transparent;}"
                                  ).arg(p.textPrimary.name(QColor::HexArgb)));

    auto *descLabel = new QLabel(text, body);
    descLabel->setWordWrap(true);
    descLabel->setStyleSheet(QStringLiteral(
                                 "QLabel{color:%1; font-size:13px; line-height:1.45; background:transparent; padding-right:6px;}"
                                 ).arg(p.textSecondary.name(QColor::HexArgb)));

    textLayout->addWidget(titleLabel);
    textLayout->addWidget(descLabel);
    textLayout->addStretch();

    bodyLayout->addWidget(iconWrap, 0, Qt::AlignTop);
    bodyLayout->addLayout(textLayout, 1);

    auto *divider = new QFrame(card);
    divider->setObjectName(QStringLiteral("divider"));

    auto *footer = new QWidget(card);
    auto *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(24, 14, 24, 14);
    footerLayout->addStretch();

    auto *okButton = new QPushButton(QStringLiteral("确定"), footer);
    okButton->setCursor(Qt::PointingHandCursor);
    okButton->setFixedSize(96, 36);
    okButton->setDefault(true);
    okButton->setStyleSheet(QStringLiteral(
                                "QPushButton{background:%1; color:white; border:none; border-radius:10px; font-size:13px; font-weight:600;}"
                                "QPushButton:hover{background:%2;}"
                                "QPushButton:pressed{background:%3;}"
                                ).arg(
                                    p.accent.name(QColor::HexArgb),
                                    p.accentHover.name(QColor::HexArgb),
                                    p.accentPressed.name(QColor::HexArgb)));
    QObject::connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    footerLayout->addWidget(okButton);

    cardLayout->addWidget(body);
    cardLayout->addWidget(divider);
    cardLayout->addWidget(footer);
    rootLayout->addWidget(card);

    dialog.exec();
}

UnsavedSettingsAction showUnsavedSettingsDialog(QWidget *parent)
{
    const auto p = AppStyle::palette();

    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("未保存的设置"));
    dialog.setModal(true);
    dialog.setFixedSize(530, 220);
    dialog.setStyleSheet(QStringLiteral(
                             "QDialog{background:%1;}"
                             "QFrame#unsavedCard{background:%2; border:1px solid %3; border-radius:16px;}"
                             "QPushButton{min-width:108px; min-height:38px; border-radius:10px; font-size:13px; font-weight:600;}"
                             ).arg(
                                 p.windowBg.name(QColor::HexArgb),
                                 p.surfaceBg.name(QColor::HexArgb),
                                 p.cardBorder.name(QColor::HexArgb)));

    auto *rootLayout = new QVBoxLayout(&dialog);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(0);

    auto *card = new QFrame(&dialog);
    card->setObjectName(QStringLiteral("unsavedCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 26, 20, 18);
    cardLayout->setSpacing(20);

    auto *topRow = new QWidget(card);
    auto *topLayout = new QHBoxLayout(topRow);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(16);

    auto *iconLabel = new QLabel(QStringLiteral("?"), topRow);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setFixedSize(52, 52);
    iconLabel->setStyleSheet(QStringLiteral(
                                 "QLabel{background:%1; color:white; border-radius:26px; font-size:28px; font-weight:700;}"
                                 ).arg(p.accent.name(QColor::HexArgb)));

    auto *textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(0, 2, 0, 0);
    textLayout->setSpacing(8);

    auto *titleLabel = new QLabel(QStringLiteral("存在未保存的设置"), topRow);
    titleLabel->setStyleSheet(QStringLiteral(
                                  "QLabel{color:%1; font-size:20px; font-weight:700; background:transparent;}"
                                  ).arg(p.textPrimary.name(QColor::HexArgb)));

    auto *descLabel = new QLabel(QStringLiteral("当前设置已修改但尚未保存，是否先保存再继续？"), topRow);
    descLabel->setWordWrap(true);
    descLabel->setStyleSheet(QStringLiteral(
                                 "QLabel{color:%1; font-size:13px; line-height:1.5; background:transparent;}"
                                 ).arg(p.textSecondary.name(QColor::HexArgb)));

    textLayout->addWidget(titleLabel);
    textLayout->addWidget(descLabel);
    textLayout->addStretch();

    topLayout->addWidget(iconLabel, 0, Qt::AlignTop);
    topLayout->addLayout(textLayout, 1);

    auto *buttonRow = new QWidget(card);
    auto *buttonLayout = new QHBoxLayout(buttonRow);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(12);

    auto secondaryButtonStyle = QStringLiteral(
                                    "QPushButton{background:%1; color:%2; border:1px solid %3;}"
                                    "QPushButton:hover{background:%4;}"
                                    "QPushButton:pressed{background:%5;}"
                                    ).arg(
                                        p.inputBg.name(QColor::HexArgb),
                                        p.textPrimary.name(QColor::HexArgb),
                                        p.inputBorder.name(QColor::HexArgb),
                                        p.cardBg.name(QColor::HexArgb),
                                        p.windowBg.name(QColor::HexArgb));

    auto primaryButtonStyle = QStringLiteral(
                                  "QPushButton{background:%1; color:white; border:none;}"
                                  "QPushButton:hover{background:%2;}"
                                  "QPushButton:pressed{background:%3;}"
                                  ).arg(
                                      p.accent.name(QColor::HexArgb),
                                      p.accentHover.name(QColor::HexArgb),
                                      p.accentPressed.name(QColor::HexArgb));

    auto *cancelButton = new QPushButton(QStringLiteral("取消"), buttonRow);
    cancelButton->setStyleSheet(secondaryButtonStyle);
    QObject::connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

    auto *discardButton = new QPushButton(QStringLiteral("不保存"), buttonRow);
    discardButton->setStyleSheet(secondaryButtonStyle);
    QObject::connect(discardButton, &QPushButton::clicked, &dialog, [&dialog]() {
        dialog.done(1001);
    });

    auto *saveButton = new QPushButton(QStringLiteral("保存"), buttonRow);
    saveButton->setDefault(true);
    saveButton->setStyleSheet(primaryButtonStyle);
    QObject::connect(saveButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    buttonLayout->addWidget(cancelButton, 1);
    buttonLayout->addWidget(discardButton, 1);
    buttonLayout->addWidget(saveButton, 1);

    cardLayout->addWidget(topRow);
    cardLayout->addStretch();
    cardLayout->addWidget(buttonRow);
    rootLayout->addWidget(card);

    const int result = dialog.exec();
    if (result == QDialog::Accepted) {
        return UnsavedSettingsAction::Save;
    }
    if (result == 1001) {
        return UnsavedSettingsAction::Discard;
    }
    return UnsavedSettingsAction::Cancel;
}
}

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : ElaWindow(parent)
{
    configureWindow();
    applyStoredThemeMode();
    buildWorkspaceLayout();
    createControllers();
    wireSignals();
    initializeDefaults();
}

MainWindow::~MainWindow() = default;

// ---------------------------------------------------------------------------
// Window configuration
// ---------------------------------------------------------------------------

void MainWindow::configureWindow()
{
    setWindowTitle(QStringLiteral("钢材损伤在线检测系统 - NDT Dashboard v%1").arg(APP_VERSION_STRING));
    setMinimumSize(0, 0);
    resize(1400, 860);
    moveToCenter();
    setUserInfoCardVisible(false);
    setIsNavigationBarEnable(false);
    setNavigationBarDisplayMode(ElaNavigationType::Auto);
    setWindowButtonFlags(ElaAppBarType::NavigationButtonHint |
                         ElaAppBarType::StayTopButtonHint    |
                         ElaAppBarType::ThemeChangeButtonHint|
                         ElaAppBarType::MinimizeButtonHint   |
                         ElaAppBarType::MaximizeButtonHint   |
                         ElaAppBarType::CloseButtonHint);
}

// ---------------------------------------------------------------------------
// UI layout
// ---------------------------------------------------------------------------

void MainWindow::buildWorkspaceLayout()
{
    // Create panel widgets
    m_navBar           = new SideNavBar(this);
    m_connectionPanel  = new ConnectionPanel(this);
    m_parameterPanel   = new ParameterPanel(this);
    m_featureListPanel = new FeatureListPanel(this);
    m_dataLoadPanel    = new DataLoadPanel(this);
    m_settingsPanel    = new SettingsPanel(this);
    m_displayPanel     = new DisplayPanel(this);

    // Stacked panel switcher
    m_paramStack = new QStackedWidget(this);
    m_paramStack->setMinimumHeight(0);
    m_paramStack->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);
    m_paramStack->addWidget(m_connectionPanel);
    m_paramStack->addWidget(m_parameterPanel);
    m_paramStack->addWidget(m_featureListPanel);
    m_paramStack->addWidget(m_dataLoadPanel);

    // Param panel container (gives the stack a frame + collapse target)
    m_paramPanel = new QFrame(this);
    m_paramPanel->setMinimumHeight(0);
    m_paramPanel->setMinimumWidth(kParamPanelMinWidth);
    m_paramPanel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);
    m_paramPanel->setStyleSheet(AppStyle::paramPanel());
    auto *paramLayout = new QVBoxLayout(m_paramPanel);
    paramLayout->setContentsMargins(0, 0, 0, 0);
    paramLayout->setSpacing(0);
    paramLayout->addWidget(m_paramStack);

    // Horizontal splitter: param panel | display panel
    m_workspaceSplitter = new QSplitter(Qt::Horizontal, this);
    m_workspaceSplitter->setObjectName("workspaceSplitter");
    m_workspaceSplitter->setChildrenCollapsible(false);
    m_workspaceSplitter->setHandleWidth(1);
    m_workspaceSplitter->setStyleSheet(AppStyle::splitterHandle(Qt::Horizontal, 1));
    m_workspaceSplitter->addWidget(m_paramPanel);
    m_workspaceSplitter->addWidget(m_displayPanel);
    m_workspaceSplitter->setStretchFactor(0, 1);
    m_workspaceSplitter->setStretchFactor(1, 7);
    m_workspaceSplitter->setSizes({kParamPanelMinWidth, 1120});
    if (QSplitterHandle *h = m_workspaceSplitter->handle(1)) {
        h->setCursor(Qt::SplitHCursor);
    }

    m_contentStack = new QStackedWidget(this);
    m_contentStack->addWidget(m_workspaceSplitter);
    m_contentStack->addWidget(m_settingsPanel);

    // Root page widget registered with ElaWindow
    auto *page = new QWidget(this);
    page->setMinimumHeight(0);
    page->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
    auto *rootLayout = new QHBoxLayout(page);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(m_navBar, 0);
    rootLayout->addWidget(m_contentStack, 1);

    addPageNode(QStringLiteral("工作台"), page, ElaIconType::ChartLine);
    if (statusBar()) {
        statusBar()->showMessage(QStringLiteral("已切换为三栏式工作台布局"), 3000);
    }

    refreshTheme();
}

// ---------------------------------------------------------------------------
// Controller creation
// ---------------------------------------------------------------------------

void MainWindow::createControllers()
{
    m_serialController    = new SerialController(this);
    m_transportSessionService = new TransportSessionService(this);
    m_serialController->setTransportSessionService(m_transportSessionService);
    m_transportSessionState = m_transportSessionService->state();
    m_importedSessionService = new ImportedSessionService(this);
    m_importedSessionState = m_importedSessionService->state();
    m_viewStateController = new ViewStateController(this);
    // m_convProcessor       = new PatternConvolutionProcessor(); // ben
    m_channelModel        = new ChannelModel(this);
    m_sessionStore        = new SessionDataStore(this);
    m_importedSessionData = new ImportedSessionData(this);
    m_sessionStore->setMemoryLimit(100000);

    // Plotter needs the chart widget that DisplayPanel already owns
    const int initialX = m_parameterPanel->xRange();
    m_plotter = new RealTimePlotter(m_displayPanel->chartView(), initialX, 0, this);
    m_plotter->setYRange(m_parameterPanel->yMin(), m_parameterPanel->yMax());
    m_plotter->setCurveLineWidth(StoragePathManager::curveLineWidth());
    m_plotter->setHighQualityRenderingPreferred(StoragePathManager::highQualityRenderingPreferred());
    // 预创建常用通道图元，避免首次采集时动态增图造成额外抖动。
    m_plotter->ensureChannelCount(kPrewarmSeriesCount);

    // 图2 更新内容
    m_patternPlotter = new RealTimePlotter(m_displayPanel->patternChartView(), initialX, 0, this);
    m_patternPlotter->setYRange(m_parameterPanel->yMin(), m_parameterPanel->yMax());
    m_patternPlotter->setCurveLineWidth(StoragePathManager::curveLineWidth());
    m_patternPlotter->setHighQualityRenderingPreferred(StoragePathManager::highQualityRenderingPreferred());
    m_patternPlotter->ensureChannelCount(kPrewarmSeriesCount);



    m_viewStateController->setDependencies(
        m_plotter,
        m_patternPlotter,
        m_displayPanel->cscanWidget(),
        m_sessionStore);
    m_viewStateController->setXRange(initialX);

    // Plot widget is ready, connect plot-rect change signal for C-scan alignment.
    m_displayPanel->connectChartSignals();

    m_acquisition = new AcquisitionController(this);
    m_acquisition->setDependencies(
        m_serialController, m_sessionStore, m_viewStateController,
        m_plotter, m_displayPanel->cscanWidget(), m_channelModel);

    m_viewStateController->setFilterProcessor(&m_acquisition->filterProcessor());

    m_exportManager = new ExportManager(this);
    m_exportManager->setDependencies(m_sessionStore, m_viewStateController);

    m_displayRangeController = new DisplayRangeController(this);
    m_displayRangeController->setDependencies(m_plotter, m_displayPanel->cscanWidget());
    m_displayRangeController->setManualRange(
        m_parameterPanel->yMin(), m_parameterPanel->yMax());

    m_autoCalibrationController = new AutoCalibrationController(this);
    m_autoCalibrationController->setSerialController(m_serialController);

    m_importController = new ImportController(this);
    m_importController->setDependencies(
        m_importedSessionData,
        m_viewStateController,
        m_plotter,
        m_displayPanel->cscanWidget(),
        m_channelModel);
    m_importController->setImportedSessionService(m_importedSessionService);

    m_storageSettingsController = new StorageSettingsController(this);
    m_storageSettingsController->setSessionStore(m_sessionStore);

    m_settingsCoordinator = new SettingsCoordinator(this);
    m_settingsCoordinator->setDependencies(
        m_settingsPanel, m_storageSettingsController, this);

    // Propagate initial axis params to C-scan
    if (m_displayPanel->cscanWidget()) {
        m_displayPanel->cscanWidget()->setValueRange(
            m_parameterPanel->yMin(), m_parameterPanel->yMax());
        m_displayPanel->cscanWidget()->setTimeWindow(initialX);
    }
    if (m_displayPanel && m_plotter) {
        double yMin = 0.0;
        double yMax = 0.0;
        if (m_plotter->currentYRange(yMin, yMax)) {
            m_displayPanel->setYAxisRangeLabels(yMin, yMax);
        }
    }

    if (statusBar()) {
        statusBar()->showMessage(
            QStringLiteral("当前采集文件：%1").arg(m_sessionStore->sessionFilePath()), 5000);
    }

    if (m_settingsCoordinator) {
        m_settingsCoordinator->applyStoredPathsToUi();
    }
    applyStoredStartupFeatureSettings();
}

// ---------------------------------------------------------------------------
// Signal wiring
// ---------------------------------------------------------------------------

void MainWindow::wireSignals()
{
    if (m_transportSessionState && m_displayPanel && m_displayPanel->statusLabel()) {
        connect(m_transportSessionState, &TransportSessionState::statusTextChanged,
                this, [this]() {
                    if (!m_transportSessionState || !m_displayPanel || !m_displayPanel->statusLabel()) {
                        return;
                    }
                    const QString statusText = m_transportSessionState->statusText().trimmed();
                    if (!statusText.isEmpty()) {
                        m_displayPanel->statusLabel()->setText(statusText);
                    }
                });
    }
    if (m_importedSessionState && m_displayPanel && m_displayPanel->statusLabel()) {
        connect(m_importedSessionState, &ImportedSessionState::statusTextChanged,
                this, [this]() {
                    if (!m_importedSessionState || !m_displayPanel || !m_displayPanel->statusLabel()) {
                        return;
                    }
                    if (m_serialController && m_serialController->isRunning()) {
                        return;
                    }
                    const QString statusText = m_importedSessionState->statusText().trimmed();
                    if (!statusText.isEmpty()) {
                        m_displayPanel->statusLabel()->setText(statusText);
                    }
                });
    }

    wireNavigationSignals();
    wireSettingsSignals();
    wireConnectionSignals();
    wireParameterSignals();
    wireDataLoadSignals();
    wireDisplaySignals();
    wireAcquisitionSignals();
    wireImportSignals();
    wireExportSignals();

    connect(eTheme, &ElaTheme::themeModeChanged, this, [this](ElaThemeType::ThemeMode) {
        refreshTheme();
        persistThemeMode();
    });
    if (m_plotter && m_displayPanel) {
        connect(m_plotter, &RealTimePlotter::yRangeChanged,
                m_displayPanel, &DisplayPanel::setYAxisRangeLabels);
    }

    connect(m_displayPanel->chartView(), &SignalPlotWidget::fitToViewRequested,
            this, [this]() {
                if (m_displayRangeController) {
                    m_displayRangeController->applyAdaptiveRange();
                }
            });

    connect(m_displayPanel->chartView(), &SignalPlotWidget::yAxisRangeManuallyChanged,
            this, [this](double min, double max) {
                if (m_displayRangeController) {
                    m_displayRangeController->setAdaptiveEnabled(false);
                    m_displayRangeController->setManualRange(min, max);
                }
                if (m_featureListPanel) {
                    m_featureListPanel->setAdaptiveWindowEnabled(false);
                }
            });

    connect(m_displayPanel->chartView(), &SignalPlotWidget::yAxisManualZoomCancelRequested,
            this, [this]() {
                if (m_displayRangeController) {
                    m_displayRangeController->setAdaptiveEnabled(false);
                    m_displayRangeController->setManualRange(
                        m_parameterPanel->yMin(), m_parameterPanel->yMax());
                    m_displayRangeController->refreshRangeForCurrentMode(
                        m_serialController && m_serialController->isRunning());
                }
                if (m_featureListPanel) {
                    m_featureListPanel->setAdaptiveWindowEnabled(false);
                }
                QTimer::singleShot(0, this, [this]() { m_displayPanel->syncPlotAreas(); });
            });

    // ben
    connect(m_featureListPanel, &FeatureListPanel::filterToggled,
            this, [this](bool enabled) {
                if (m_acquisition) {
                    m_acquisition->setFilterEnabled(enabled); //
                    if (!m_serialController->isRunning() && m_viewStateController) {
                        m_viewStateController->refreshHistoryWindow(true); //
                    }
                }

                // ===========================================================================
                // 🌟 新增联动代码：当实时滤波器开关切换时，图表动态在 2 个和 3 个之间切换
                // ===========================================================================
                if (m_displayPanel) {
                    m_displayPanel->setPatternViewVisible(enabled);
                }
                // ===========================================================================
            });

    // Install event filters for history drag (forwarded to ViewStateController)
    m_displayPanel->chartView()->installEventFilter(this);
    m_displayPanel->cscanWidget()->installEventFilter(this);
}

void MainWindow::wireNavigationSignals()
{
    connect(m_navBar, &SideNavBar::menuToggleClicked, this, &MainWindow::toggleParamPanel);

    connect(m_navBar, &SideNavBar::acquireClicked, this, [this]() {
        executeWithPendingSettingsCheck([this]() {
            if (!validateStoragePaths(true)) {
                return;
            }
            if (!m_acquisition->isRunning()) showPanel(0);
            m_acquisition->toggleAcquisition(m_connectionPanel->currentConfig());
        });
    });

    connect(m_navBar, &SideNavBar::connectionClicked, this, [this]() {
        executeWithPendingSettingsCheck([this]() {
            if (m_activePanelIndex == 0 && !m_paramPanelCollapsed) {
                toggleParamPanel(); return;
            }
            if (m_paramPanelCollapsed) toggleParamPanel();
            showPanel(0);
        });
    });

    connect(m_navBar, &SideNavBar::parameterClicked, this, [this]() {
        executeWithPendingSettingsCheck([this]() {
            if (m_activePanelIndex == 1 && !m_paramPanelCollapsed) {
                toggleParamPanel(); return;
            }
            if (m_paramPanelCollapsed) toggleParamPanel();
            showPanel(1);
        });
    });

    connect(m_navBar, &SideNavBar::featureListClicked, this, [this]() {
        executeWithPendingSettingsCheck([this]() {
            if (m_activePanelIndex == 2 && !m_paramPanelCollapsed) {
                toggleParamPanel(); return;
            }
            if (m_paramPanelCollapsed) toggleParamPanel();
            showPanel(2);
        });
    });

    connect(m_featureListPanel, &FeatureListPanel::adaptiveWindowToggled,
            this, [this](bool enabled) {
                if (m_displayRangeController) {
                    m_displayRangeController->setAdaptiveEnabled(enabled);
                    m_displayRangeController->refreshRangeForCurrentMode(
                        m_serialController && m_serialController->isRunning());
                }
            });

    connect(m_featureListPanel, &FeatureListPanel::autoCalibrationToggled,
            this, [this](bool enabled) {
                if (m_autoCalibrationController) {
                    m_autoCalibrationController->setEnabled(enabled);
                }
            });

    connect(m_featureListPanel, &FeatureListPanel::autoCalibrationThresholdChanged,
            this, [this](double value) {
                if (m_autoCalibrationController) {
                    m_autoCalibrationController->setThreshold(value);
                }
            });

    connect(m_featureListPanel, &FeatureListPanel::autoCalibrationDurationChanged,
            this, [this](int durationMs) {
                if (m_autoCalibrationController) {
                    m_autoCalibrationController->setDurationMs(durationMs);
                }
            });
    connect(m_featureListPanel, &FeatureListPanel::filterToggled,
            this, [this](bool enabled) {
                if (m_acquisition) {
                    m_acquisition->setFilterEnabled(enabled);
                    if (!m_serialController->isRunning() && m_viewStateController) {
                        m_viewStateController->refreshHistoryWindow(true);
                    }
                }
            });
    connect(m_featureListPanel, &FeatureListPanel::filterCutoffChanged,
            this, [this](double value) {
                if (m_acquisition) {
                    m_acquisition->setFilterCutoff(value);
                    if (!m_serialController->isRunning() && m_viewStateController) {
                        m_viewStateController->refreshHistoryWindow(true);
                    }
                }
            });

    connect(m_navBar, &SideNavBar::dataLoadClicked, this, [this]() {
        executeWithPendingSettingsCheck([this]() {
            if (m_activePanelIndex == 3 && !m_paramPanelCollapsed) {
                toggleParamPanel(); return;
            }
            if (m_paramPanelCollapsed) toggleParamPanel();
            showPanel(3);
        });
    });

    connect(m_navBar, &SideNavBar::settingsClicked, this, [this]() {
        if (isSettingsViewActive()) {
            showPanel(m_lastWorkspacePanelIndex);
            if (m_settingsPanel) {
                m_settingsPanel->clearNotice();
            }
            return;
        }
        openSettingsPanel();
    });
}

void MainWindow::wireSettingsSignals()
{
    connect(m_settingsPanel, &SettingsPanel::browseCsvRequested, this, [this]() {
        if (m_settingsCoordinator) {
            m_settingsCoordinator->openCsvDirectoryDialog();
        }
    });

    connect(m_settingsPanel, &SettingsPanel::browseImageRequested, this, [this]() {
        if (m_settingsCoordinator) {
            m_settingsCoordinator->openImageDirectoryDialog();
        }
    });

    connect(m_settingsPanel, &SettingsPanel::curveLineWidthChanged, this, [this](qreal width) {
        if (m_plotter) {
            m_plotter->setCurveLineWidth(width);
        }
        if (m_patternPlotter) {
            m_patternPlotter->setCurveLineWidth(width);
        }
    });
    connect(m_settingsPanel, &SettingsPanel::highQualityRenderingPreferenceChanged, this, [this](bool preferred) {
        if (m_plotter) {
            m_plotter->setHighQualityRenderingPreferred(preferred);
        }
        if (m_patternPlotter) {
            m_patternPlotter->setHighQualityRenderingPreferred(preferred);
        }
    });
    connect(m_settingsPanel, &SettingsPanel::refreshRateChanged,
            this, [this](int fps) {
                if (m_plotter) {
                    m_plotter->setRefreshRate(fps);
                }
                if (m_patternPlotter) {
                    m_patternPlotter->setRefreshRate(fps);
                }
            });

    connect(m_settingsPanel, &SettingsPanel::saveRequested, this, [this](const QString &, const QString &) {
        QString errorMessage;
        QString sessionFilePath;
        if (!saveSettingsFromPanel(&errorMessage, &sessionFilePath, true)) {
            return;
        }

        m_settingsPanel->setNotice(QStringLiteral("设置已保存，后续启动与采集将按当前配置生效。"), false);
        ElaMessageBar::success(ElaMessageBarType::TopRight,
                               QStringLiteral("保存成功"),
                               QStringLiteral("存储路径与启动功能设置已更新。"), 2500, this);
        if (statusBar() && !sessionFilePath.isEmpty()) {
            statusBar()->showMessage(
                QStringLiteral("当前采集文件：%1").arg(sessionFilePath), 5000);
        }
    });

    if (m_storageSettingsController) {
        connect(m_storageSettingsController, &StorageSettingsController::pathsChanged,
                this, [this](const QString &csvPath,
                       const QString &imagePath,
                       const QString &sessionFilePath) {
                    if (m_settingsPanel) {
                        m_settingsPanel->setPaths(csvPath, imagePath);
                    }
                    if (statusBar() && !sessionFilePath.isEmpty()) {
                        statusBar()->showMessage(
                            QStringLiteral("当前采集文件：%1").arg(sessionFilePath), 5000);
                    }
                });
    }

    if (m_settingsCoordinator) {
        connect(m_settingsCoordinator, &SettingsCoordinator::pathsSaved,
                this, [this](const QString &, const QString &, const QString &sessionFilePath) {
                    if (statusBar() && !sessionFilePath.isEmpty()) {
                        statusBar()->showMessage(
                            QStringLiteral("当前采集文件：%1").arg(sessionFilePath), 5000);
                    }
                });
    }

}

void MainWindow::wireConnectionSignals()
{
    connect(m_connectionPanel, &ConnectionPanel::configChanged, this, [this]() {
        if (m_transportSessionService && m_connectionPanel) {
            m_transportSessionService->setConfig(m_connectionPanel->currentConfig());
        }
    });

    connect(m_connectionPanel, &ConnectionPanel::refreshRequested, this, [this]() {
        int preferredIdx = 0;
        QList<QPair<QString, QString>> ports;
        if (m_serialController) {
            ports = m_serialController->availablePorts(QString(), &preferredIdx);
        }
        m_connectionPanel->setAvailablePorts(ports, preferredIdx);
    });

    connect(m_connectionPanel, &ConnectionPanel::refreshLocalIpRequested, this, [this]() {
        int preferredIdx = 0;
        QList<QPair<QString, QString>> addresses;
        if (m_serialController) {
            addresses = m_serialController->availableLocalIpAddresses(
                m_connectionPanel->currentConfig().host, &preferredIdx);
        }
        m_connectionPanel->setAvailableLocalIpAddresses(addresses, preferredIdx);
    });

    connect(m_connectionPanel, &ConnectionPanel::startStopRequested, this, [this]() {
        if (!m_acquisition->isRunning() && !validateStoragePaths(true)) {
            return;
        }
        if (m_transportSessionService) {
            m_transportSessionService->setConfig(m_connectionPanel->currentConfig());
        }
        m_acquisition->toggleAcquisition(m_connectionPanel->currentConfig());
    });

    connect(m_connectionPanel, &ConnectionPanel::dtrToggled, this, [this](bool on) {
        if (!m_serialController->setDtr(on)) {
            showLightMessageBox(this, QMessageBox::Warning,
                                QStringLiteral("错误"),
                                QStringLiteral("设置 DTR 失败。"));
        } else if (statusBar()) {
            statusBar()->showMessage(
                QString("DTR 已%1").arg(on ? "开启" : "关闭"), 2000);
        }
    });

    connect(m_connectionPanel, &ConnectionPanel::rtsToggled, this, [this](bool on) {
        if (!m_serialController->setRts(on)) {
            showLightMessageBox(this, QMessageBox::Warning,
                                QStringLiteral("错误"),
                                QStringLiteral("设置 RTS 失败。"));
        } else if (statusBar()) {
            statusBar()->showMessage(
                QString("RTS 已%1").arg(on ? "开启" : "关闭"), 2000);
        }
    });

    connect(m_connectionPanel, &ConnectionPanel::breakToggled, this, [this](bool on) {
        if (!m_serialController->setBreakSignal(on)) {
            showLightMessageBox(this, QMessageBox::Warning,
                                QStringLiteral("错误"),
                                QStringLiteral("设置 Break 失败。"));
        } else if (statusBar()) {
            statusBar()->showMessage(
                QString("Break 已%1").arg(on ? "开启" : "关闭"), 2000);
        }
    });
}

void MainWindow::wireParameterSignals()
{
    connect(m_parameterPanel, &ParameterPanel::xRangeChanged, this, [this](int xRange) {
        m_plotter->setXRange(xRange);
        if (m_displayPanel->cscanWidget()) m_displayPanel->cscanWidget()->setTimeWindow(xRange);
        if (m_displayPanel->cscanWidget()) m_displayPanel->cscanWidget()->setTimeWindow(xRange); // 加上图2x轴的变化
        const bool enlarged = xRange > m_viewStateController->xRange();
        m_viewStateController->setXRange(xRange);
        const bool running = m_serialController && m_serialController->isRunning();
        const bool followingLatest = m_plotter && m_plotter->isFollowingLatest();
        if (!running) {
            m_viewStateController->refreshHistoryWindow(enlarged);
        } else if (!followingLatest) {
            m_viewStateController->refreshHistoryWindow(false);
        } else if (enlarged) {
            m_plotter->resyncLatestView();
            m_viewStateController->refreshCScanWindowFromStore();
        }
        refreshScrollBarAfterParamChange();
    });

    connect(m_parameterPanel, &ParameterPanel::yRangeChanged,
            this, [this](double mn, double mx) {
                if (m_displayRangeController) {
                    m_displayRangeController->setManualRange(mn, mx);
                    m_displayRangeController->refreshRangeForCurrentMode(
                        m_serialController && m_serialController->isRunning());
                }
                QTimer::singleShot(0, this, [this]() { m_displayPanel->syncPlotAreas(); });
            });

    connect(m_displayPanel, &DisplayPanel::calibrateRequested, this, [this]() {
        if (!m_serialController->isRunning()) {
            showLightMessageBox(this, QMessageBox::Information,
                                QStringLiteral("提示"),
                                QStringLiteral("请先开始采集后再发送校准命令。"));
            return;
        }
        if (!m_serialController->canSendCalibrationCommand()) {
            showLightMessageBox(this, QMessageBox::Information,
                                QStringLiteral("提示"),
                                QStringLiteral("TCP 正在监听中，请在接收到下位机数据后再使用校准功能。"));
            return;
        }
        m_serialController->sendCalibrationCommand();
    });

    connect(m_parameterPanel, &ParameterPanel::saveImageRequested, this, [this]() {
        if (!validateStoragePaths(true)) {
            return;
        }
        m_exportManager->exportCurrentView(
            m_displayPanel->chartView(), m_displayPanel->cscanWidget());
    });

    connect(m_parameterPanel, &ParameterPanel::openExportFolderRequested, this, [this]() {
        if (!m_exportManager->openExportFolder()) {
            ElaMessageBar::warning(ElaMessageBarType::TopRight,
                                   QStringLiteral("打开目录失败"),
                                   QStringLiteral("无法打开图像保存目录，请检查当前路径设置。"),
                                   3500,
                                   this);
        }
    });

    connect(m_parameterPanel, &ParameterPanel::channelVisibilityToggled,
            this, [this](int index, bool visible) {
                m_channelModel->setChannelVisible(index, visible);
                m_plotter->setChannelVisible(index, visible);
                if (m_patternPlotter) {
                    m_patternPlotter->setChannelVisible(index, visible);
                }
            });

    connect(m_parameterPanel, &ParameterPanel::showAllChannels, this, [this]() {
        m_channelModel->setAllVisible(true);
        for (int i = 0; i < m_channelModel->channelCount(); ++i){
            m_plotter->setChannelVisible(i, true);
            if (m_patternPlotter) {
                m_patternPlotter->setChannelVisible(i, true);
            }
        }
        m_parameterPanel->rebuildChannelList(
            m_channelModel->channelCount(),
            m_channelModel->allVisibility(),
            m_channelModel->allColors());
    });

    connect(m_parameterPanel, &ParameterPanel::hideAllChannels, this, [this]() {
        m_channelModel->setAllVisible(false);
        for (int i = 0; i < m_channelModel->channelCount(); ++i)
            m_plotter->setChannelVisible(i, false);
        m_parameterPanel->rebuildChannelList(
            m_channelModel->channelCount(),
            m_channelModel->allVisibility(),
            m_channelModel->allColors());
    });
}

void MainWindow::wireDataLoadSignals()
{
    connect(m_dataLoadPanel, &DataLoadPanel::loadCsvRequested,
            this, [this](const QString &filePath) {
                if (m_serialController->isRunning()) {
                    showLightMessageBox(this, QMessageBox::Information,
                                        QStringLiteral("提示"),
                                        QStringLiteral("请先停止实时采集，再加载历史 CSV 数据。"));
                    return;
                }
                if (m_importController) {
                    m_importController->importCsvFile(filePath);
                }
            });
    connect(m_dataLoadPanel, &DataLoadPanel::importFilterToggled,
            this, [this](bool enabled) {
                if (m_importController) {
                    m_importController->setFilterEnabled(enabled);
                    m_viewStateController->setFilterProcessor(&m_importController->filterProcessor());
                    m_viewStateController->refreshHistoryWindow(true);
                }

                // =================当历史离线回放的滤波器开关切换时，同样动态控制图二显隐=================
                if (m_displayPanel) {
                    m_displayPanel->setPatternViewVisible(enabled);
                }
                // ===========================================================================
            });
    connect(m_dataLoadPanel, &DataLoadPanel::importFilterCutoffChanged,
            this, [this](double value) {
                if (m_importController) {
                    m_importController->setFilterCutoff(value);
                    if (m_importController->isFilterEnabled()) {
                        m_viewStateController->setFilterProcessor(&m_importController->filterProcessor());
                        m_viewStateController->refreshHistoryWindow(true);
                    }
                }
            });
}

void MainWindow::wireDisplaySignals()
{
    connect(m_displayPanel, &DisplayPanel::historyScrollRequested,
            this, [this](qint64 startIndex) {
                const int windowSize = qMax(1, m_viewStateController->xRange());
                m_plotter->setFollowLatest(false);
                m_viewStateController->setViewEndIndex(startIndex + windowSize - 1);
                m_viewStateController->refreshHistoryWindow(false);
            });
}

void MainWindow::wireAcquisitionSignals()
{
    connect(m_serialController, &SerialController::transportConnectedChanged,
            this, [this](bool connected) {
                if (m_displayPanel) {
                    m_displayPanel->setCalibrateButtonEnabled(
                        m_serialController && m_serialController->canSendCalibrationCommand());
                }
            });

    connect(m_serialController, &SerialController::dataParsed,
            this, [this](const QList<double> &values) {
                if (m_acquisition) {
                    m_acquisition->onFrameReceived(values);
                }
            });

    connect(m_acquisition, &AcquisitionController::dualDataReady,
            this, [this](qint64 frameIndex,
                         const QList<double> &rawValues,
                         const QList<double> &processedValues,
                         bool filterEnabled) {
                if (m_displayPanel) {
                    m_displayPanel->appendPatternData(frameIndex, processedValues, filterEnabled);
                    m_displayPanel->setCalibrateButtonEnabled(
                        m_serialController && m_serialController->canSendCalibrationCommand());
                }
                if (m_autoCalibrationController) {
                    m_autoCalibrationController->evaluate(rawValues);
                }
                if (m_displayRangeController) {
                    m_displayRangeController->refreshRangeForCurrentMode(true);
                }

                refreshScrollBarAfterParamChange();

                if (m_transportSessionService) {
                    m_transportSessionService->markFrameUpdated(frameIndex, rawValues.size());
                }
            });

    connect(m_serialController, &SerialController::errorOccurred,
            this, [this](const QString &msg) {
                if (m_transportSessionService) {
                    m_transportSessionService->setTransportError(msg);
                }
                showLightMessageBox(this, QMessageBox::Warning,
                                    QStringLiteral("Communication Error"), msg);
            });

    connect(m_acquisition, &AcquisitionController::acquisitionStarted, this, [this]() {
        m_navBar->setRunningState(true);
        m_connectionPanel->setRunning(true);
        m_featureListPanel->setAutoCalibrationAvailable(true);
        if (m_displayPanel) {
            m_displayPanel->setCalibrateButtonEnabled(
                m_serialController && m_serialController->canSendCalibrationCommand());
        }
        if (m_autoCalibrationController) {
            m_autoCalibrationController->setRunning(true);
            m_autoCalibrationController->triggerInitialCalibrationAfterStart();
        }

        showPanel(1);
        if (m_displayRangeController) {
            m_displayRangeController->refreshRangeForCurrentMode(true);
        }
        refreshScrollBarAfterParamChange();
    });

    connect(m_acquisition, &AcquisitionController::acquisitionStopped, this, [this]() {
        m_navBar->setRunningState(false);
        m_connectionPanel->setRunning(false);
        m_featureListPanel->setAutoCalibrationAvailable(false);
        if (m_displayPanel) {
            m_displayPanel->setCalibrateButtonEnabled(false);
        }
        if (m_autoCalibrationController) {
            m_autoCalibrationController->setRunning(false);
        }
        if (m_displayRangeController) {
            m_displayRangeController->refreshRangeForCurrentMode(false);
        }
        refreshScrollBarAfterParamChange();
    });

    connect(m_autoCalibrationController, &AutoCalibrationController::calibrationTriggered,
            this, [this](const QString &message) {
                if (statusBar()) {
                    statusBar()->showMessage(message, 4000);
                }
            });

    connect(m_autoCalibrationController, &AutoCalibrationController::initialCalibrationTriggered,
            this, [this](const QString &message) {
                if (statusBar()) {
                    statusBar()->showMessage(QStringLiteral("?????????????????????????????????"), 4000);
                }
                ElaMessageBar::success(ElaMessageBarType::TopRight,
                                       QStringLiteral("????????"),
                                       message,
                                       3000,
                                       this);
            });

    connect(m_acquisition, &AcquisitionController::sessionRestored,
            this, [this](bool hasHistory) {
                if (m_transportSessionService) {
                    m_transportSessionService->markSessionRestored(hasHistory);
                }
                refreshScrollBarAfterParamChange();
                if (statusBar() && m_sessionStore) {
                    statusBar()->showMessage(
                        QStringLiteral("?????????: %1").arg(m_sessionStore->sessionFilePath()), 5000);
                }
            });

    connect(m_acquisition, &AcquisitionController::errorOccurred,
            this, [this](const QString &msg) {
                if (m_transportSessionService) {
                    m_transportSessionService->setAcquisitionError(msg);
                }
                showLightMessageBox(this, QMessageBox::Critical,
                                    QStringLiteral("???"), msg);
            });

    connect(m_channelModel, &ChannelModel::channelCountChanged,
            this, [this](int count) {
                for (int i = 0; i < count; ++i) {
                    m_plotter->setChannelVisible(i, m_channelModel->isChannelVisible(i));
                }
                m_parameterPanel->rebuildChannelList(
                    count, m_channelModel->allVisibility(), m_channelModel->allColors());
            });

    connect(m_channelModel, &ChannelModel::channelVisibilityChanged,
            this, [this](int index, bool visible) {
                m_plotter->setChannelVisible(index, visible);
            });

    connect(m_channelModel, &ChannelModel::channelsReset,
            this, [this]() {
                for (int i = 0; i < m_plotter->channelCount(); ++i) {
                    m_plotter->setChannelVisible(i, true);
                }
            });
}

void MainWindow::wireImportSignals()
{
    connect(m_importController, &ImportController::importSucceeded,
            this, [this](const QString &filePath, qint64 frameCount, int channelCount) {
                refreshScrollBarAfterParamChange();
                m_parameterPanel->rebuildChannelList(
                    m_channelModel->channelCount(),
                    m_channelModel->allVisibility(),
                    m_channelModel->allColors());

                if (m_displayPanel->statusLabel()) {
                    m_displayPanel->statusLabel()->setText(
                        QStringLiteral("状态：已加载 CSV 数据，共 %1 帧，通道数 %2")
                            .arg(frameCount)
                            .arg(channelCount));
                }
                if (statusBar()) {
                    statusBar()->showMessage(
                        QStringLiteral("CSV 只读加载完成：%1；当前采集文件仍为：%2")
                            .arg(filePath, m_sessionStore->sessionFilePath()),
                        6000);
                }
                showPanel(3);
            });

    connect(m_importController, &ImportController::errorOccurred,
            this, [this](const QString &message) {
                showLightMessageBox(this, QMessageBox::Warning,
                                    QStringLiteral("CSV 加载失败"), message);
            });

}

void MainWindow::wireExportSignals()
{
    connect(m_exportManager, &ExportManager::exportCompleted,
            this, [this](const QString &dir) {
                if (statusBar())
                    statusBar()->showMessage(
                        QStringLiteral("图像和CSV已导出到: %1").arg(dir), 5000);
            });

    connect(m_exportManager, &ExportManager::errorOccurred,
            this, [this](const QString &msg) {
                ElaMessageBar::warning(ElaMessageBarType::TopRight,
                                       QStringLiteral("导出错误"),
                                       msg,
                                       4000,
                                       this);
            });
}

// ---------------------------------------------------------------------------
// Helper: refresh scrollbar state after any data/param change
// ---------------------------------------------------------------------------
void MainWindow::refreshScrollBarAfterParamChange()
{
    if (!m_viewStateController || !m_displayPanel || !m_serialController) return;

    const qint64 latest = m_viewStateController->latestFrameIndex();
    const int window    = qMax(1, m_viewStateController->xRange());

    if (latest < 0) {
        m_displayPanel->updateHistoryScrollBar(-1, window, 0, m_serialController->isRunning());
        return;
    }

    qint64 viewStart = qMax<qint64>(0, latest - window + 1);
    qint64 viewEnd   = latest;
    m_viewStateController->currentViewRange(viewStart, viewEnd);
    m_displayPanel->updateHistoryScrollBar(
        latest, window, viewStart, m_serialController->isRunning());
}

// ---------------------------------------------------------------------------
// Initialization
// ---------------------------------------------------------------------------

void MainWindow::initializeDefaults()
{
    int preferredIdx = 0;
    QList<QPair<QString, QString>> ports;
    if (m_serialController) {
        ports = m_serialController->availablePorts(QString(), &preferredIdx);
    }
    m_connectionPanel->setAvailablePorts(ports, preferredIdx);

    preferredIdx = 0;
    QList<QPair<QString, QString>> addresses;
    if (m_serialController) {
        addresses = m_serialController->availableLocalIpAddresses(QString(), &preferredIdx);
    }
    m_connectionPanel->setAvailableLocalIpAddresses(addresses, preferredIdx);
    if (m_transportSessionService && m_connectionPanel) {
        m_transportSessionService->setConfig(m_connectionPanel->currentConfig());
    }
    m_featureListPanel->setAutoCalibrationAvailable(false);
    applyStoredStartupFeatureSettings();

    showPanel(0);
    validateStoragePaths(true, QStringLiteral("启动时未能确认 CSV/图像目录，请先完成设置。"));
}

void MainWindow::refreshTheme()
{
    setStyleSheet(QStringLiteral("QWidget{background:%1;}" ).arg(AppStyle::palette().windowBg.name()));
    if (m_paramPanel) m_paramPanel->setStyleSheet(AppStyle::paramPanel());
    if (m_workspaceSplitter) m_workspaceSplitter->setStyleSheet(AppStyle::splitterHandle(Qt::Horizontal, 1));
    if (m_navBar) m_navBar->refreshTheme();
    if (m_connectionPanel) m_connectionPanel->refreshTheme();
    if (m_parameterPanel) m_parameterPanel->refreshTheme();
    if (m_dataLoadPanel) m_dataLoadPanel->refreshTheme();
    if (m_featureListPanel) m_featureListPanel->refreshTheme();
    if (m_settingsPanel) m_settingsPanel->refreshTheme();
    if (m_displayPanel) m_displayPanel->refreshTheme();
    if (m_plotter) m_plotter->applyTheme();
}

void MainWindow::applyStoredThemeMode()
{
    eTheme->setThemeMode(StoragePathManager::themeMode() == QStringLiteral("dark")
                         ? ElaThemeType::Dark
                         : ElaThemeType::Light);
}

void MainWindow::persistThemeMode()
{
    StoragePathManager::setThemeMode(eTheme->getThemeMode() == ElaThemeType::Dark
                                         ? QStringLiteral("dark")
                                         : QStringLiteral("light"));
}

// ---------------------------------------------------------------------------
// Panel visibility
// ---------------------------------------------------------------------------

void MainWindow::showPanel(int index)
{
    if (!m_paramStack || !m_contentStack) return;

    if (index == 4) {
        m_contentStack->setCurrentWidget(m_settingsPanel);
        m_activePanelIndex = index;
        m_navBar->setActivePanel(index);
        return;
    }

    m_contentStack->setCurrentWidget(m_workspaceSplitter);
    m_paramStack->setCurrentIndex(index);
    m_lastWorkspacePanelIndex = index;
    m_activePanelIndex = index;
    m_navBar->setActivePanel(index);
}

void MainWindow::toggleParamPanel()
{
    if (!m_workspaceSplitter || !m_paramPanel) return;

    if (!m_paramPanelCollapsed) {
        m_lastParamPanelWidth = qMax(kParamPanelMinWidth, m_paramPanel->width());
        m_paramPanel->setMinimumWidth(0);
        m_paramPanel->setMaximumWidth(0);
        m_paramPanel->hide();
        m_workspaceSplitter->setSizes({0, qMax(1, width() - kNavBarWidth)});
        m_paramPanelCollapsed = true;
    } else {
        m_paramPanel->show();
        m_paramPanel->setMaximumWidth(QWIDGETSIZE_MAX);
        m_paramPanel->setMinimumWidth(kParamPanelMinWidth);
        m_workspaceSplitter->setSizes(
            {m_lastParamPanelWidth,
             qMax(360, width() - kNavBarWidth - m_lastParamPanelWidth)});
        m_paramPanelCollapsed = false;
    }
    m_navBar->setActivePanel(m_paramPanelCollapsed ? -1 : m_activePanelIndex);
}

bool MainWindow::isPanelVisible() const
{
    return !m_paramPanelCollapsed;
}

// ---------------------------------------------------------------------------
// Qt event overrides
// ---------------------------------------------------------------------------

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_serialController) m_serialController->stop();
    ElaWindow::closeEvent(event);
}

void MainWindow::showEvent(QShowEvent *event)
{
    ElaWindow::showEvent(event);

    if (!m_workspaceSplitInitialized) {
        // Apply initial split proportions once the window is shown and sized
        const int total   = m_workspaceSplitter->width();
        const int handle  = m_workspaceSplitter->handleWidth();
        const int avail   = qMax(0, total - handle);
        int paramW   = qMax(kParamPanelMinWidth, avail / 8);
        int displayW = qMax(360, avail - paramW);
        if (paramW + displayW > avail)
            paramW = qMax(kParamPanelMinWidth, avail - 360);
        m_lastParamPanelWidth = paramW;
        m_workspaceSplitter->setSizes({paramW, displayW});
        m_workspaceSplitInitialized = true;
    }

    QTimer::singleShot(0, this, [this]() { m_displayPanel->syncPlotAreas(); });
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Delegate history-drag events to ViewStateController
    if (m_viewStateController) {
        const bool handled = m_viewStateController->handleHistoryEvent(
            watched, event,
            m_displayPanel->chartView(),
            m_displayPanel->cscanWidget(),
            m_serialController ? m_serialController->isRunning() : false);

        if (handled) {
            refreshScrollBarAfterParamChange();
            return true;
        }
    }

    return ElaWindow::eventFilter(watched, event);
}

bool MainWindow::executeWithPendingSettingsCheck(const std::function<void()> &nextAction)
{
    if (!confirmPendingSettingsChanges()) {
        return false;
    }

    if (nextAction) {
        nextAction();
    }
    return true;
}

bool MainWindow::confirmPendingSettingsChanges()
{
    if (!isSettingsViewActive() || !m_settingsCoordinator || !m_settingsCoordinator->hasUnsavedChanges()) {
        return true;
    }

    const UnsavedSettingsAction action = showUnsavedSettingsDialog(this);
    if (action == UnsavedSettingsAction::Cancel) {
        return false;
    }

    if (action == UnsavedSettingsAction::Discard) {
        m_settingsCoordinator->discardUnsavedChanges();
        applyStoredStartupFeatureSettings();
        if (m_settingsPanel) {
            m_settingsPanel->clearNotice();
        }
        return true;
    }

    QString errorMessage;
    QString sessionFilePath;
    if (!saveSettingsFromPanel(&errorMessage, &sessionFilePath, true)) {
        return false;
    }

    if (m_settingsPanel) {
        m_settingsPanel->setNotice(QStringLiteral("设置已保存，后续启动与采集将按当前配置生效。"), false);
    }
    ElaMessageBar::success(ElaMessageBarType::TopRight,
                           QStringLiteral("保存成功"),
                           QStringLiteral("存储路径与启动功能设置已更新。"), 2500, this);
    if (statusBar() && !sessionFilePath.isEmpty()) {
        statusBar()->showMessage(
            QStringLiteral("当前采集文件：%1").arg(sessionFilePath), 5000);
    }
    return true;
}

bool MainWindow::isSettingsViewActive() const
{
    return m_contentStack && m_contentStack->currentWidget() == m_settingsPanel;
}

bool MainWindow::validateStoragePaths(bool forceToSettings, const QString &reason)
{
    QString errorMessage;
    const bool ok = m_storageSettingsController
                        ? m_settingsCoordinator->validateStoragePaths(&errorMessage)
                        : StoragePathManager::ensureAllDirectories(&errorMessage);

    if (!ok || !errorMessage.isEmpty()) {
        const QString finalReason = !reason.isEmpty()
        ? QStringLiteral("%1\n%2").arg(reason, errorMessage)
        : errorMessage;
        if (forceToSettings) {
            openSettingsPanel(finalReason, true);
            ElaMessageBar::warning(ElaMessageBarType::TopRight,
                                   QStringLiteral("需要配置存储路径"),
                                   finalReason, 4500, this);
        }
        return false;
    }

    if (m_settingsPanel && m_activePanelIndex == 4) {
        m_settingsPanel->clearNotice();
    }
    return true;
}

void MainWindow::openSettingsPanel(const QString &notice, bool isError)
{
    if (m_settingsCoordinator) {
        m_settingsCoordinator->applyStoredPathsToUi();
    }
    applyStoredStartupFeatureSettings();
    showPanel(4);
    if (m_settingsPanel) {
        if (notice.trimmed().isEmpty()) {
            m_settingsPanel->clearNotice();
        } else {
            m_settingsPanel->setNotice(notice, isError);
        }
    }
}

void MainWindow::applyStoredStartupFeatureSettings()
{
    applyStartupFeatureSettings(StoragePathManager::startupAdaptiveWindowEnabled(),
                                StoragePathManager::startupAutoCalibrationEnabled(),
                                StoragePathManager::startupFilterEnabled());
    if (m_plotter) {
        m_plotter->setCurveLineWidth(StoragePathManager::curveLineWidth());
        m_plotter->setHighQualityRenderingPreferred(StoragePathManager::highQualityRenderingPreferred());
        m_plotter->setRefreshRate(StoragePathManager::refreshRateFps());
    }
    if (m_settingsPanel) {
        m_settingsPanel->setCurveLineWidth(StoragePathManager::curveLineWidth());
        m_settingsPanel->setHighQualityRenderingPreferred(StoragePathManager::highQualityRenderingPreferred());
    }
}

void MainWindow::applyStartupFeatureSettings(bool adaptiveEnabled,
                                             bool autoCalibrationEnabled,
                                             bool filterEnabled)
{
    if (m_settingsPanel) {
        m_settingsPanel->setStartupOptions(adaptiveEnabled, autoCalibrationEnabled, filterEnabled);
    }
    if (m_featureListPanel) {
        m_featureListPanel->setAdaptiveWindowEnabled(adaptiveEnabled);
        m_featureListPanel->setAutoCalibrationEnabled(autoCalibrationEnabled);
        m_featureListPanel->setFilterEnabled(filterEnabled);
        if (m_acquisition) {
            m_featureListPanel->setFilterCutoff(m_acquisition->filterCutoff());
        }
    }
    if (m_displayRangeController) {
        m_displayRangeController->setAdaptiveEnabled(adaptiveEnabled);
        m_displayRangeController->refreshRangeForCurrentMode(
            m_serialController && m_serialController->isRunning());
    }
    if (m_autoCalibrationController) {
        m_autoCalibrationController->setEnabled(autoCalibrationEnabled);
    }
    if (m_acquisition) {
        m_acquisition->setFilterEnabled(filterEnabled);
    }

    // ben
    if (m_displayPanel) {
        m_displayPanel->setPatternViewVisible(filterEnabled);
    }
}

void MainWindow::persistStartupFeatureSettingsFromUi()
{
    if (!m_settingsPanel) {
        return;
    }

    const bool adaptiveEnabled = m_settingsPanel->startupAdaptiveWindowEnabled();
    const bool autoCalibrationEnabled = m_settingsPanel->startupAutoCalibrationEnabled();
    const bool filterEnabled = m_settingsPanel->startupFilterEnabled();
    const qreal curveLineWidth = m_settingsPanel->curveLineWidth();
    const bool highQualityRenderingPreferred = m_settingsPanel->highQualityRenderingPreferred();

    StoragePathManager::setStartupAdaptiveWindowEnabled(adaptiveEnabled);
    StoragePathManager::setStartupAutoCalibrationEnabled(autoCalibrationEnabled);
    StoragePathManager::setStartupFilterEnabled(filterEnabled);
    StoragePathManager::setCurveLineWidth(curveLineWidth);
    StoragePathManager::setHighQualityRenderingPreferred(highQualityRenderingPreferred);
    applyStartupFeatureSettings(adaptiveEnabled, autoCalibrationEnabled, filterEnabled);
    if (m_plotter) {
        m_plotter->setCurveLineWidth(curveLineWidth);
        m_plotter->setHighQualityRenderingPreferred(highQualityRenderingPreferred);
    }
}

bool MainWindow::saveSettingsFromPanel(QString *errorMessage,
                                       QString *sessionFilePath,
                                       bool showErrorMessageBar)
{
    const bool adaptiveEnabled = m_settingsPanel
                                     ? m_settingsPanel->startupAdaptiveWindowEnabled()
                                     : false;
    const bool autoCalibrationEnabled = m_settingsPanel
                                            ? m_settingsPanel->startupAutoCalibrationEnabled()
                                            : false;
    const bool filterEnabled = m_settingsPanel
                                   ? m_settingsPanel->startupFilterEnabled()
                                   : false;
    const qreal curveLineWidth = m_settingsPanel
                                     ? m_settingsPanel->curveLineWidth()
                                     : 1.056;
    const bool highQualityRenderingPreferred = m_settingsPanel
                                                   ? m_settingsPanel->highQualityRenderingPreferred()
                                                   : true;

    if (!m_settingsCoordinator ||
        !m_settingsCoordinator->savePaths(errorMessage, sessionFilePath)) {
        if (m_settingsPanel && errorMessage) {
            m_settingsPanel->setNotice(*errorMessage, true);
        }
        if (showErrorMessageBar && errorMessage) {
            ElaMessageBar::error(ElaMessageBarType::TopRight,
                                 QStringLiteral("设置保存失败"),
                                 *errorMessage,
                                 3500,
                                 this);
        }
        return false;
    }

    StoragePathManager::setStartupAdaptiveWindowEnabled(adaptiveEnabled);
    StoragePathManager::setStartupAutoCalibrationEnabled(autoCalibrationEnabled);
    StoragePathManager::setStartupFilterEnabled(filterEnabled);
    StoragePathManager::setCurveLineWidth(curveLineWidth);
    StoragePathManager::setHighQualityRenderingPreferred(highQualityRenderingPreferred);
    StoragePathManager::setRefreshRateFps(m_settingsPanel->refreshRateFps());

    if (m_settingsCoordinator) {
        m_settingsCoordinator->applyStoredPathsToUi();
    }
    applyStartupFeatureSettings(adaptiveEnabled, autoCalibrationEnabled, filterEnabled);
    if (m_plotter) {
        m_plotter->setCurveLineWidth(curveLineWidth);
        m_plotter->setHighQualityRenderingPreferred(highQualityRenderingPreferred);
    }
    return true;
}
