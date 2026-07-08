#include "SettingsPanel.h"

#include "AppStyle.h"
#include "ElaLineEdit.h"
#include "ElaPushButton.h"
#include "ElaScrollPage.h"
#include "ElaSlider.h"
#include "ElaToggleSwitch.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QVBoxLayout>

#ifndef APP_AUTHOR_NAME
#define APP_AUTHOR_NAME "宋雨晨"
#endif

SettingsPanel::SettingsPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    connectSignals();
}

void SettingsPanel::setPaths(const QString &csvPath, const QString &imagePath)
{
    m_updatingUi = true;
    if (m_csvPathEdit) {
        m_csvPathEdit->setText(csvPath);
    }
    if (m_imagePathEdit) {
        m_imagePathEdit->setText(imagePath);
    }
    m_updatingUi = false;
}

void SettingsPanel::setStartupOptions(bool adaptiveEnabled, bool autoCalibrationEnabled, bool filterEnabled)
{
    m_updatingUi = true;
    if (m_startupAdaptiveWindowSwitch) {
        const QSignalBlocker blocker(m_startupAdaptiveWindowSwitch);
        m_startupAdaptiveWindowSwitch->setIsToggled(adaptiveEnabled);
    }
    if (m_startupAutoCalibrationSwitch) {
        const QSignalBlocker blocker(m_startupAutoCalibrationSwitch);
        m_startupAutoCalibrationSwitch->setIsToggled(autoCalibrationEnabled);
    }
    if (m_startupFilterSwitch) {
        const QSignalBlocker blocker(m_startupFilterSwitch);
        m_startupFilterSwitch->setIsToggled(filterEnabled);
    }
    m_updatingUi = false;
}

QString SettingsPanel::csvPath() const
{
    return m_csvPathEdit ? m_csvPathEdit->text().trimmed() : QString();
}

QString SettingsPanel::imagePath() const
{
    return m_imagePathEdit ? m_imagePathEdit->text().trimmed() : QString();
}

bool SettingsPanel::startupAdaptiveWindowEnabled() const
{
    return m_startupAdaptiveWindowSwitch && m_startupAdaptiveWindowSwitch->getIsToggled();
}

bool SettingsPanel::startupAutoCalibrationEnabled() const
{
    return m_startupAutoCalibrationSwitch && m_startupAutoCalibrationSwitch->getIsToggled();
}

bool SettingsPanel::startupFilterEnabled() const
{
    return m_startupFilterSwitch && m_startupFilterSwitch->getIsToggled();
}

bool SettingsPanel::highQualityRenderingPreferred() const
{
    return m_highQualityRenderingSwitch && m_highQualityRenderingSwitch->getIsToggled();
}

qreal SettingsPanel::curveLineWidth() const
{
    if (!m_curveLineWidthSlider) {
        return 1.056;
    }
    const int v = m_curveLineWidthSlider->value();
    return 0.5 + (v - 1) * 2.5 / 9.0;
}

void SettingsPanel::setCurveLineWidth(qreal width)
{
    const int sliderValue = qBound(1, qRound((width - 0.5) / 2.5 * 9.0 + 1), 10);
    m_updatingUi = true;
    if (m_curveLineWidthSlider) {
        const QSignalBlocker blocker(m_curveLineWidthSlider);
        m_curveLineWidthSlider->setValue(sliderValue);
    }
    if (m_curveLineWidthValueLabel) {
        m_curveLineWidthValueLabel->setText(QString::number(sliderValue));
    }
    m_updatingUi = false;
}

void SettingsPanel::setHighQualityRenderingPreferred(bool preferred)
{
    m_updatingUi = true;
    if (m_highQualityRenderingSwitch) {
        const QSignalBlocker blocker(m_highQualityRenderingSwitch);
        m_highQualityRenderingSwitch->setIsToggled(preferred);
    }
    m_updatingUi = false;
}

int SettingsPanel::refreshRateFps() const
{
    if (!m_refreshRateSlider) {
        return 20;
    }
    return m_refreshRateSlider->value();
}

void SettingsPanel::setRefreshRateFps(int fps)
{
    const int clamped = qBound(10, fps, 60);
    m_updatingUi = true;
    if (m_refreshRateSlider) {
        const QSignalBlocker blocker(m_refreshRateSlider);
        m_refreshRateSlider->setValue(clamped);
    }
    if (m_refreshRateValueLabel) {
        m_refreshRateValueLabel->setText(QString::number(clamped));
    }
    m_updatingUi = false;
}

void SettingsPanel::setNotice(const QString &message, bool isError)
{
    m_noticeIsError = isError;
    if (!m_noticeLabel) {
        return;
    }
    m_noticeLabel->setText(message);
    m_noticeLabel->setStyleSheet(AppStyle::noticeText(isError));
    const bool show = !message.trimmed().isEmpty();
    m_noticeLabel->setVisible(show);
    if (m_noticeCard) {
        m_noticeCard->setVisible(show);
    }
}

void SettingsPanel::clearNotice()
{
    m_noticeIsError = false;
    if (!m_noticeLabel) {
        return;
    }
    m_noticeLabel->clear();
    m_noticeLabel->hide();
    if (m_noticeCard) {
        m_noticeCard->hide();
    }
}

void SettingsPanel::buildUi()
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *scrollPage = new ElaScrollPage(this);
    scrollPage->setTitleVisible(false);
    rootLayout->addWidget(scrollPage);

    auto *content = new QWidget(scrollPage);
    content->setWindowTitle(QString());
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(18, 18, 18, 18);
    contentLayout->setSpacing(12);

    auto *headerCard = new QFrame(content);
    headerCard->setStyleSheet(AppStyle::transparentFrame());
    auto *headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(0, 0, 0, 4);
    headerLayout->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("存储路径设置"), headerCard);
    title->setProperty("styleRole", QStringLiteral("pageTitle"));
    title->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(title);

    contentLayout->addWidget(headerCard);

    auto *noticeCard = new QFrame(content);
    m_noticeCard = noticeCard;
    noticeCard->setProperty("card", true);
    noticeCard->setStyleSheet(AppStyle::card());
    auto *noticeLayout = new QVBoxLayout(noticeCard);
    noticeLayout->setContentsMargins(16, 14, 16, 14);
    noticeLayout->setSpacing(0);

    m_noticeLabel = new QLabel(noticeCard);
    m_noticeLabel->setWordWrap(true);
    m_noticeLabel->hide();
    noticeLayout->addWidget(m_noticeLabel);
    contentLayout->addWidget(noticeCard);
    noticeCard->hide();

    auto buildPathCard = [content](const QString &titleText,
                                   const QString &tipText,
                                   ElaLineEdit *&edit,
                                   ElaPushButton *&button) {
        auto *card = new QFrame(content);
        card->setProperty("card", true);
        card->setStyleSheet(AppStyle::card());

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 16, 16, 16);
        cardLayout->setSpacing(12);

        auto *cardTitle = new QLabel(titleText, card);
        cardTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
        cardTitle->setStyleSheet(AppStyle::sectionTitle());
        cardLayout->addWidget(cardTitle);

        auto *tip = new QLabel(tipText, card);
        tip->setWordWrap(true);
        tip->setProperty("styleRole", QStringLiteral("sectionHint"));
        tip->setStyleSheet(AppStyle::sectionHint());
        cardLayout->addWidget(tip);

        auto *rowWidget = new QWidget(card);
        rowWidget->setProperty("settingsInputRow", true);
        rowWidget->setStyleSheet(AppStyle::settingsInputRow());
        auto *row = new QHBoxLayout(rowWidget);
        row->setContentsMargins(12, 8, 8, 8);
        row->setSpacing(10);

        edit = new ElaLineEdit(card);
        edit->setProperty("settingsPathEdit", true);
        edit->setPlaceholderText(QStringLiteral("请选择可写入目录"));
        edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        edit->setStyleSheet(QStringLiteral(
            "QLineEdit{background:transparent; border:none; padding:8px 0; color:%1; font-size:13px;}"
            "QLineEdit:focus{border:none; background:transparent;}"
            "QLineEdit:hover{border:none; background:transparent;}"
        ).arg(AppStyle::palette().textPrimary.name(QColor::HexArgb)));

        button = new ElaPushButton(QStringLiteral("浏览..."), card);
        button->setMinimumWidth(96);
        button->setFixedHeight(36);
        row->addWidget(edit, 1);
        row->addWidget(button, 0);
        cardLayout->addWidget(rowWidget);
        return card;
    };

    contentLayout->addWidget(buildPathCard(
        QStringLiteral("CSV 数据目录"),
        QStringLiteral("实时采集过程中产生的 capture_*.csv 以及导出可见区间的 channels_*.csv 将保存到这里。"),
        m_csvPathEdit,
        m_browseCsvButton));

    contentLayout->addWidget(buildPathCard(
        QStringLiteral("图像保存目录"),
        QStringLiteral("导出的曲线图、C 扫图像将保存到这里。"),
        m_imagePathEdit,
        m_browseImageButton));

    auto *startupCard = new QFrame(content);
    startupCard->setProperty("card", true);
    startupCard->setStyleSheet(AppStyle::card());
    auto *startupLayout = new QVBoxLayout(startupCard);
    startupLayout->setContentsMargins(16, 16, 16, 16);
    startupLayout->setSpacing(12);

    auto *startupTitle = new QLabel(QStringLiteral("启动行为设置"), startupCard);
    startupTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
    startupTitle->setStyleSheet(AppStyle::sectionTitle());
    startupLayout->addWidget(startupTitle);

    auto buildToggleRow = [startupCard](const QString &titleText,
                                        const QString &tipText,
                                        ElaToggleSwitch *&toggle) {
        auto *rowWidget = new QWidget(startupCard);
        rowWidget->setProperty("settingsInputRow", true);
        rowWidget->setStyleSheet(AppStyle::settingsInputRow());
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(12, 12, 12, 12);
        rowLayout->setSpacing(12);

        auto *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(4);

        auto *nameLabel = new QLabel(titleText, rowWidget);
        nameLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        nameLabel->setStyleSheet(AppStyle::sectionTitle());
        textLayout->addWidget(nameLabel);

        auto *tipLabel = new QLabel(tipText, rowWidget);
        tipLabel->setWordWrap(true);
        tipLabel->setProperty("styleRole", QStringLiteral("sectionHint"));
        tipLabel->setStyleSheet(AppStyle::sectionHint());
        textLayout->addWidget(tipLabel);

        toggle = new ElaToggleSwitch(rowWidget);
        toggle->setFixedSize(44, 24);
        toggle->setIsToggled(false);

        rowLayout->addLayout(textLayout, 1);
        rowLayout->addWidget(toggle, 0, Qt::AlignVCenter | Qt::AlignRight);
        return rowWidget;
    };

    startupLayout->addWidget(buildToggleRow(
        QStringLiteral("启动时开启自适应窗口"),
        QStringLiteral("保存为开启后，下次启动软件点击采集时将按自适应窗口模式工作。"),
        m_startupAdaptiveWindowSwitch));

    startupLayout->addWidget(buildToggleRow(
        QStringLiteral("启动时开启自动校准"),
        QStringLiteral("保存为开启后，下次启动软件点击采集时将自动启用自动校准流程。"),
        m_startupAutoCalibrationSwitch));

    startupLayout->addWidget(buildToggleRow(
        QStringLiteral("启动时开启滤波器"),
        QStringLiteral("保存为开启后，下次启动软件将默认启用实时滤波显示。"),
        m_startupFilterSwitch));

    contentLayout->addWidget(startupCard);

    auto *displayCard = new QFrame(content);
    displayCard->setProperty("card", true);
    displayCard->setStyleSheet(AppStyle::card());
    auto *displayLayout = new QVBoxLayout(displayCard);
    displayLayout->setContentsMargins(16, 16, 16, 16);
    displayLayout->setSpacing(12);

    auto *displayTitle = new QLabel(QStringLiteral("曲线显示设置"), displayCard);
    displayTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
    displayTitle->setStyleSheet(AppStyle::sectionTitle());
    displayLayout->addWidget(displayTitle);

    auto buildDisplayToggleRow = [displayCard](const QString &titleText,
                                               const QString &tipText,
                                               ElaToggleSwitch *&toggle) {
        auto *rowWidget = new QWidget(displayCard);
        rowWidget->setProperty("settingsInputRow", true);
        rowWidget->setStyleSheet(AppStyle::settingsInputRow());
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(12, 12, 12, 12);
        rowLayout->setSpacing(12);

        auto *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(4);

        auto *nameLabel = new QLabel(titleText, rowWidget);
        nameLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        nameLabel->setStyleSheet(AppStyle::sectionTitle());
        textLayout->addWidget(nameLabel);

        auto *tipLabel = new QLabel(tipText, rowWidget);
        tipLabel->setWordWrap(true);
        tipLabel->setProperty("styleRole", QStringLiteral("sectionHint"));
        tipLabel->setStyleSheet(AppStyle::sectionHint());
        textLayout->addWidget(tipLabel);

        toggle = new ElaToggleSwitch(rowWidget);
        toggle->setFixedSize(44, 24);
        toggle->setIsToggled(true);

        rowLayout->addLayout(textLayout, 1);
        rowLayout->addWidget(toggle, 0, Qt::AlignVCenter | Qt::AlignRight);
        return rowWidget;
    };

    {
        auto *rowWidget = new QWidget(displayCard);
        rowWidget->setProperty("settingsInputRow", true);
        rowWidget->setStyleSheet(AppStyle::settingsInputRow());
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(12, 12, 12, 12);
        rowLayout->setSpacing(12);

        auto *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(4);

        auto *nameLabel = new QLabel(QStringLiteral("曲线粗细"), rowWidget);
        nameLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        nameLabel->setStyleSheet(AppStyle::sectionTitle());
        textLayout->addWidget(nameLabel);

        m_curveLineWidthSlider = new ElaSlider(Qt::Horizontal, rowWidget);
        m_curveLineWidthSlider->setRange(1, 10);
        m_curveLineWidthSlider->setValue(3);
        m_curveLineWidthSlider->setFixedWidth(180);

        m_curveLineWidthValueLabel = new QLabel(QStringLiteral("3"), rowWidget);
        m_curveLineWidthValueLabel->setMinimumWidth(24);
        m_curveLineWidthValueLabel->setAlignment(Qt::AlignCenter);
        m_curveLineWidthValueLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        m_curveLineWidthValueLabel->setStyleSheet(AppStyle::sectionTitle());

        rowLayout->addLayout(textLayout, 1);
        rowLayout->addWidget(m_curveLineWidthSlider, 0, Qt::AlignVCenter);
        rowLayout->addWidget(m_curveLineWidthValueLabel, 0, Qt::AlignVCenter);

        displayLayout->addWidget(rowWidget);
    }

    {
        auto *rowWidget = new QWidget(displayCard);
        rowWidget->setProperty("settingsInputRow", true);
        rowWidget->setStyleSheet(AppStyle::settingsInputRow());
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(12, 12, 12, 12);
        rowLayout->setSpacing(12);

        auto *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(4);

        auto *nameLabel = new QLabel(QStringLiteral("刷新帧率"), rowWidget);
        nameLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        nameLabel->setStyleSheet(AppStyle::sectionTitle());
        textLayout->addWidget(nameLabel);

        auto *tipLabel = new QLabel(QStringLiteral("设置曲线刷新帧率，值越高越流畅但占用更多资源。"), rowWidget);
        tipLabel->setWordWrap(true);
        tipLabel->setProperty("styleRole", QStringLiteral("sectionHint"));
        tipLabel->setStyleSheet(AppStyle::sectionHint());
        textLayout->addWidget(tipLabel);

        m_refreshRateSlider = new ElaSlider(Qt::Horizontal, rowWidget);
        m_refreshRateSlider->setRange(10, 60);
        m_refreshRateSlider->setValue(20);
        m_refreshRateSlider->setFixedWidth(180);

        m_refreshRateValueLabel = new QLabel(QStringLiteral("20"), rowWidget);
        m_refreshRateValueLabel->setMinimumWidth(24);
        m_refreshRateValueLabel->setAlignment(Qt::AlignCenter);
        m_refreshRateValueLabel->setProperty("styleRole", QStringLiteral("sectionTitle"));
        m_refreshRateValueLabel->setStyleSheet(AppStyle::sectionTitle());

        rowLayout->addLayout(textLayout, 1);
        rowLayout->addWidget(m_refreshRateSlider, 0, Qt::AlignVCenter);
        rowLayout->addWidget(m_refreshRateValueLabel, 0, Qt::AlignVCenter);

        displayLayout->addWidget(rowWidget);
    }

    displayLayout->addWidget(buildDisplayToggleRow(
        QStringLiteral("渲染模式：高清优先"),
        QStringLiteral("开启后优先保证曲线边缘清晰；关闭后将优先保证高负载场景下的流畅度。"),
        m_highQualityRenderingSwitch));

    contentLayout->addWidget(displayCard);

    auto *actionRow = new QHBoxLayout();
    actionRow->addStretch();
    m_saveButton = new ElaPushButton(QStringLiteral("保存设置"), content);
    m_saveButton->setMinimumWidth(120);
    m_saveButton->setFixedHeight(38);
    actionRow->addWidget(m_saveButton);
    contentLayout->addLayout(actionRow);

    auto *footerRow = new QHBoxLayout();
    footerRow->setContentsMargins(0, 0, 0, 0);
    footerRow->addStretch();
    m_authorLabel = new QLabel(QStringLiteral("作者：%1").arg(QString::fromUtf8(APP_AUTHOR_NAME)), content);
    m_authorLabel->setProperty("styleRole", QStringLiteral("sectionHint"));
    m_authorLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_authorLabel->setStyleSheet(AppStyle::sectionHint());
    footerRow->addWidget(m_authorLabel, 0, Qt::AlignRight);
    contentLayout->addLayout(footerRow);

    contentLayout->addStretch();

    scrollPage->addCentralWidget(content, true, true, 0.5);

    refreshTheme();
}

void SettingsPanel::refreshTheme()
{
    for (QFrame *frame : findChildren<QFrame *>()) {
        if (frame && frame->property("card").toBool()) {
            frame->setStyleSheet(AppStyle::card());
        }
    }

    for (QLabel *lbl : findChildren<QLabel *>()) {
        const QString role = lbl->property("styleRole").toString();
        if (role == QLatin1String("pageTitle")) {
            lbl->setStyleSheet(AppStyle::pageTitle());
        } else if (role == QLatin1String("sectionTitle")) {
            lbl->setStyleSheet(AppStyle::sectionTitle());
        } else if (role == QLatin1String("sectionHint")) {
            lbl->setStyleSheet(AppStyle::sectionHint());
        }
    }

    for (QWidget *w : findChildren<QWidget *>()) {
        if (w->property("settingsInputRow").toBool()) {
            w->setStyleSheet(AppStyle::settingsInputRow());
        }
    }

    const QString pathEditSs = QStringLiteral(
        "QLineEdit{background:transparent; border:none; padding:8px 0; color:%1; font-size:13px;}"
        "QLineEdit:focus{border:none; background:transparent;}"
        "QLineEdit:hover{border:none; background:transparent;}"
    ).arg(AppStyle::palette().textPrimary.name(QColor::HexArgb));

    for (ElaLineEdit *edit : findChildren<ElaLineEdit *>()) {
        if (edit->property("settingsPathEdit").toBool()) {
            edit->setStyleSheet(pathEditSs);
        }
    }

    if (m_noticeLabel && !m_noticeLabel->text().trimmed().isEmpty()) {
        setNotice(m_noticeLabel->text(), m_noticeIsError);
    }
}

void SettingsPanel::connectSignals()
{
    connect(m_browseCsvButton, &ElaPushButton::clicked, this, &SettingsPanel::browseCsvRequested);
    connect(m_browseImageButton, &ElaPushButton::clicked, this, &SettingsPanel::browseImageRequested);
    connect(m_csvPathEdit, &QLineEdit::textChanged, this, [this]() {
        if (!m_updatingUi) {
            emit pathsEdited();
        }
    });
    connect(m_imagePathEdit, &QLineEdit::textChanged, this, [this]() {
        if (!m_updatingUi) {
            emit pathsEdited();
        }
    });
    connect(m_startupAdaptiveWindowSwitch, &ElaToggleSwitch::toggled, this, [this](bool) {
        if (!m_updatingUi) {
            emit pathsEdited();
        }
    });
    connect(m_startupAutoCalibrationSwitch, &ElaToggleSwitch::toggled, this, [this](bool) {
        if (!m_updatingUi) {
            emit pathsEdited();
        }
    });
    connect(m_startupFilterSwitch, &ElaToggleSwitch::toggled, this, [this](bool) {
        if (!m_updatingUi) {
            emit pathsEdited();
        }
    });
    connect(m_curveLineWidthSlider, &QSlider::valueChanged, this, [this](int value) {
        const qreal lineWidth = 0.5 + (value - 1) * 2.5 / 9.0;
        if (m_curveLineWidthValueLabel) {
            m_curveLineWidthValueLabel->setText(QString::number(value));
        }
        if (!m_updatingUi) {
            emit pathsEdited();
            emit curveLineWidthChanged(lineWidth);
        }
    });
    connect(m_highQualityRenderingSwitch, &ElaToggleSwitch::toggled, this, [this](bool enabled) {
        if (!m_updatingUi) {
            emit pathsEdited();
            emit highQualityRenderingPreferenceChanged(enabled);
        }
    });
    connect(m_refreshRateSlider, &QSlider::valueChanged, this, [this](int fps) {
        if (m_refreshRateValueLabel) {
            m_refreshRateValueLabel->setText(QString::number(fps));
        }
        if (!m_updatingUi) {
            emit pathsEdited();
            emit refreshRateChanged(fps);
        }
    });
    connect(m_saveButton, &ElaPushButton::clicked, this, [this]() {
        emit saveRequested(csvPath(), imagePath());
    });
}