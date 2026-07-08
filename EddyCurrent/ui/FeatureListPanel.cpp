#include "FeatureListPanel.h"

#include "AppStyle.h"
#include "ElaDoubleSpinBox.h"
#include "ElaSpinBox.h"
#include "ElaToggleSwitch.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFormLayout>
#include <QAbstractSpinBox>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace {
void applyFeatureListPanelTheme(QWidget *root)
{
    if (!root) {
        return;
    }

    const auto frames = root->findChildren<QFrame *>();
    for (QFrame *frame : frames) {
        if (!frame) {
            continue;
        }
        const QString role = frame->property("appStyleRole").toString();
        if (role == QLatin1String("transparentFrame")) {
            frame->setStyleSheet(AppStyle::transparentFrame());
        } else if (role == QLatin1String("card")) {
            frame->setStyleSheet(AppStyle::card());
        }
    }

    const auto labels = root->findChildren<QLabel *>();
    for (QLabel *label : labels) {
        if (!label) {
            continue;
        }
        const QString role = label->property("appStyleRole").toString();
        if (role == QLatin1String("pageTitle")) {
            label->setStyleSheet(AppStyle::pageTitle());
        } else if (role == QLatin1String("sectionTitle")) {
            label->setStyleSheet(AppStyle::sectionTitle());
        } else if (role == QLatin1String("sectionHint")) {
            label->setStyleSheet(AppStyle::sectionHint());
        } else if (role == QLatin1String("formLabel")) {
            label->setStyleSheet(AppStyle::formLabel());
        }
    }

    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (!widget) {
            continue;
        }
        const QString role = widget->property("appStyleRole").toString();
        if (role == QLatin1String("optionCard")) {
            widget->setStyleSheet(AppStyle::optionCard());
        } else if (role == QLatin1String("insetCard")) {
            widget->setStyleSheet(AppStyle::insetCard());
        }
    }
}
}

FeatureListPanel::FeatureListPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void FeatureListPanel::refreshTheme()
{
    applyFeatureListPanelTheme(this);
    if (m_adaptiveWindowRow) {
        m_adaptiveWindowRow->setStyleSheet(AppStyle::optionCard());
    }
    if (m_autoCalibrationWidget) {
        m_autoCalibrationWidget->setStyleSheet(AppStyle::optionCard());
    }
    if (m_autoCalibrationParamCard) {
        m_autoCalibrationParamCard->setStyleSheet(AppStyle::insetCard());
    }
    if (m_filterWidget) {
        m_filterWidget->setStyleSheet(AppStyle::optionCard());
    }
    if (m_filterParamCard) {
        m_filterParamCard->setStyleSheet(AppStyle::insetCard());
    }
}

void FeatureListPanel::setAutoCalibrationAvailable(bool available)
{
    if (m_autoCalibrationSwitch) {
        m_autoCalibrationSwitch->setEnabled(available);
    }
    if (m_autoCalibrationThreshold) {
        m_autoCalibrationThreshold->setEnabled(available);
    }
    if (m_autoCalibrationDuration) {
        m_autoCalibrationDuration->setEnabled(available);
    }
}

void FeatureListPanel::setAdaptiveWindowEnabled(bool enabled)
{
    if (!m_adaptiveWindowSwitch) {
        return;
    }
    const QSignalBlocker blocker(m_adaptiveWindowSwitch);
    m_adaptiveWindowSwitch->setIsToggled(enabled);
}

void FeatureListPanel::setAutoCalibrationEnabled(bool enabled)
{
    if (!m_autoCalibrationSwitch) {
        return;
    }
    const QSignalBlocker blocker(m_autoCalibrationSwitch);
    m_autoCalibrationSwitch->setIsToggled(enabled);
}

void FeatureListPanel::setFilterEnabled(bool enabled)
{
    if (!m_filterSwitch) {
        return;
    }
    const QSignalBlocker blocker(m_filterSwitch);
    m_filterSwitch->setIsToggled(enabled);
}

void FeatureListPanel::setFilterCutoff(double value)
{
    if (!m_filterCutoff) {
        return;
    }
    const QSignalBlocker blocker(m_filterCutoff);
    m_filterCutoff->setValue(value);
}

void FeatureListPanel::buildUi()
{
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet(AppStyle::scrollArea());
    pageLayout->addWidget(scrollArea);

    auto *content = new QWidget(scrollArea);
    content->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Minimum);
    scrollArea->setWidget(content);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    auto *headerCard = new QFrame(content);
    headerCard->setProperty("appStyleRole", "transparentFrame");
    headerCard->setStyleSheet(AppStyle::transparentFrame());
    auto *headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(0, 0, 0, 4);
    headerLayout->setSpacing(6);

    auto *titleLabel = new QLabel(QStringLiteral("功能列表"), headerCard);
    titleLabel->setProperty("appStyleRole", "pageTitle");
    titleLabel->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(titleLabel);
    layout->addWidget(headerCard);

    auto *featureCard = new QFrame(content);
    featureCard->setProperty("card", true);
    featureCard->setProperty("appStyleRole", "card");
    featureCard->setStyleSheet(AppStyle::card());
    auto *cardLayout = new QVBoxLayout(featureCard);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(12);

    auto *featureTitle = new QLabel(QStringLiteral("显示增强"), featureCard);
    featureTitle->setProperty("appStyleRole", "sectionTitle");
    featureTitle->setStyleSheet(AppStyle::sectionTitle());

    m_adaptiveWindowRow = new QWidget(featureCard);
    m_adaptiveWindowRow->setProperty("appStyleRole", "optionCard");
    auto *rowLayout = new QHBoxLayout(m_adaptiveWindowRow);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(12);

    m_adaptiveWindowRow->setStyleSheet(AppStyle::optionCard());

    auto *textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(12, 12, 0, 12);
    textLayout->setSpacing(4);

    auto *nameLabel = new QLabel(QStringLiteral("自适应窗口"), m_adaptiveWindowRow);
    nameLabel->setProperty("appStyleRole", "sectionTitle");
    nameLabel->setStyleSheet(AppStyle::sectionTitle());

    textLayout->addWidget(nameLabel);

    m_adaptiveWindowSwitch = new ElaToggleSwitch(m_adaptiveWindowRow);
    m_adaptiveWindowSwitch->setFixedSize(44, 24);
    m_adaptiveWindowSwitch->setIsToggled(false);

    rowLayout->addLayout(textLayout, 1);
    rowLayout->addWidget(m_adaptiveWindowSwitch, 0, Qt::AlignVCenter | Qt::AlignRight);
    rowLayout->setContentsMargins(0, 0, 12, 0);

    cardLayout->addWidget(featureTitle);
    cardLayout->addWidget(m_adaptiveWindowRow);

    m_autoCalibrationWidget = new QWidget(featureCard);
    m_autoCalibrationWidget->setProperty("appStyleRole", "optionCard");
    auto *autoCalibrationLayout = new QVBoxLayout(m_autoCalibrationWidget);
    auto *autoCalibrationHeader = new QWidget(m_autoCalibrationWidget);
    auto *autoCalibrationHeaderLayout = new QHBoxLayout(autoCalibrationHeader);
    auto *autoCalibrationName = new QLabel(QStringLiteral("自动校准"), autoCalibrationHeader);

    m_autoCalibrationWidget->setStyleSheet(AppStyle::optionCard());
    autoCalibrationLayout->setContentsMargins(12, 12, 12, 12);
    autoCalibrationLayout->setSpacing(12);
    autoCalibrationHeader->setObjectName(QStringLiteral("autoCalibrationHeader"));
    autoCalibrationHeaderLayout->setContentsMargins(0, 0, 0, 0);
    autoCalibrationHeaderLayout->setSpacing(12);

    autoCalibrationName->setProperty("appStyleRole", "sectionTitle");
    autoCalibrationName->setStyleSheet(AppStyle::sectionTitle());

    m_autoCalibrationSwitch = new ElaToggleSwitch(autoCalibrationHeader);
    m_autoCalibrationSwitch->setFixedSize(44, 24);
    m_autoCalibrationSwitch->setIsToggled(false);

    autoCalibrationHeaderLayout->addWidget(autoCalibrationName, 1);
    autoCalibrationHeaderLayout->addWidget(
        m_autoCalibrationSwitch, 0, Qt::AlignVCenter | Qt::AlignRight);

    m_autoCalibrationParamCard = new QWidget(m_autoCalibrationWidget);
    m_autoCalibrationParamCard->setObjectName(QStringLiteral("autoCalibrationParamCard"));
    m_autoCalibrationParamCard->setProperty("appStyleRole", "insetCard");
    m_autoCalibrationParamCard->setStyleSheet(AppStyle::insetCard());
    auto *paramForm = new QFormLayout(m_autoCalibrationParamCard);
    paramForm->setContentsMargins(12, 12, 12, 12);
    paramForm->setHorizontalSpacing(12);
    paramForm->setVerticalSpacing(12);
    paramForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_autoCalibrationThreshold = new ElaDoubleSpinBox(m_autoCalibrationParamCard);
    m_autoCalibrationThreshold->setRange(0.0, 10000.0);
    m_autoCalibrationThreshold->setDecimals(1);
    m_autoCalibrationThreshold->setSingleStep(1.0);
    m_autoCalibrationThreshold->setValue(20.0);
    m_autoCalibrationThreshold->setSuffix(QStringLiteral(""));
    m_autoCalibrationThreshold->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_autoCalibrationThreshold->setFixedHeight(36);
    m_autoCalibrationThreshold->setMinimumWidth(140);
    m_autoCalibrationThreshold->setToolTip(
        QStringLiteral("任意通道绝对值超过该阈值，或通道间差值超过该阈值时开始计时"));

    m_autoCalibrationDuration = new ElaSpinBox(m_autoCalibrationParamCard);
    m_autoCalibrationDuration->setRange(100, 10000);
    m_autoCalibrationDuration->setSingleStep(100);
    m_autoCalibrationDuration->setValue(1000);
    m_autoCalibrationDuration->setSuffix(QStringLiteral(" ms"));
    m_autoCalibrationDuration->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_autoCalibrationDuration->setFixedHeight(36);
    m_autoCalibrationDuration->setMinimumWidth(140);
    m_autoCalibrationDuration->setToolTip(
        QStringLiteral("单通道或通道间差值超过阈值后，持续多久触发自动校准"));

    paramForm->addRow(QStringLiteral("阈值"), m_autoCalibrationThreshold);
    paramForm->addRow(QStringLiteral("触发时间"), m_autoCalibrationDuration);
    if (auto *lbl = paramForm->labelForField(m_autoCalibrationThreshold)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = paramForm->labelForField(m_autoCalibrationDuration)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }

    autoCalibrationLayout->addWidget(autoCalibrationHeader);
    autoCalibrationLayout->addWidget(m_autoCalibrationParamCard);

    m_filterWidget = new QWidget(featureCard);
    m_filterWidget->setProperty("appStyleRole", "optionCard");
    auto *filterLayout = new QVBoxLayout(m_filterWidget);
    auto *filterHeader = new QWidget(m_filterWidget);
    auto *filterHeaderLayout = new QHBoxLayout(filterHeader);
    auto *filterName = new QLabel(QStringLiteral("滤波器"), filterHeader);

    m_filterWidget->setStyleSheet(AppStyle::optionCard());
    filterLayout->setContentsMargins(12, 12, 12, 12);
    filterLayout->setSpacing(12);
    filterHeaderLayout->setContentsMargins(0, 0, 0, 0);
    filterHeaderLayout->setSpacing(12);

    filterName->setProperty("appStyleRole", "sectionTitle");
    filterName->setStyleSheet(AppStyle::sectionTitle());

    m_filterSwitch = new ElaToggleSwitch(filterHeader);
    m_filterSwitch->setFixedSize(44, 24);
    m_filterSwitch->setIsToggled(false);

    filterHeaderLayout->addWidget(filterName, 1);
    filterHeaderLayout->addWidget(m_filterSwitch, 0, Qt::AlignVCenter | Qt::AlignRight);

    m_filterParamCard = new QWidget(m_filterWidget);
    m_filterParamCard->setProperty("appStyleRole", "insetCard");
    m_filterParamCard->setStyleSheet(AppStyle::insetCard());
    auto *filterForm = new QFormLayout(m_filterParamCard);
    filterForm->setContentsMargins(12, 12, 12, 12);
    filterForm->setHorizontalSpacing(12);
    filterForm->setVerticalSpacing(12);
    filterForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_filterCutoff = new ElaDoubleSpinBox(m_filterParamCard);
    m_filterCutoff->setRange(1.0, 95.0);
    m_filterCutoff->setDecimals(1);
    m_filterCutoff->setSingleStep(1.0);
    m_filterCutoff->setValue(20.0);
    m_filterCutoff->setSuffix(QStringLiteral(""));
    m_filterCutoff->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_filterCutoff->setFixedHeight(36);
    m_filterCutoff->setMinimumWidth(140);

    filterForm->addRow(QStringLiteral("滤波系数"), m_filterCutoff);
    if (auto *lbl = filterForm->labelForField(m_filterCutoff)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }

    filterLayout->addWidget(filterHeader);
    filterLayout->addWidget(m_filterParamCard);

    m_filterHint = new QLabel(QStringLiteral("范围 1~95，值越小滤波越强（平滑程度越高）"), m_filterWidget);
    m_filterHint->setProperty("appStyleRole", "sectionHint");
    m_filterHint->setWordWrap(true);
    m_filterHint->setStyleSheet(AppStyle::sectionHint());
    filterLayout->addWidget(m_filterHint);

    connect(m_adaptiveWindowSwitch, &ElaToggleSwitch::toggled, this, [this](bool checked) {
        emit adaptiveWindowToggled(checked);
    });
    connect(m_autoCalibrationSwitch, &ElaToggleSwitch::toggled, this, [this](bool checked) {
        emit autoCalibrationToggled(checked);
    });
    connect(m_autoCalibrationThreshold,
            qOverload<double>(&ElaDoubleSpinBox::valueChanged),
            this,
            [this](double value) { emit autoCalibrationThresholdChanged(value); });
    connect(m_autoCalibrationDuration,
            qOverload<int>(&ElaSpinBox::valueChanged),
            this,
            [this](int value) { emit autoCalibrationDurationChanged(value); });
    connect(m_filterSwitch, &ElaToggleSwitch::toggled, this, [this](bool checked) {
        emit filterToggled(checked);
    });
    connect(m_filterCutoff,
            qOverload<double>(&ElaDoubleSpinBox::valueChanged),
            this,
            [this](double value) { emit filterCutoffChanged(value); });

    setAutoCalibrationAvailable(false);

    layout->addWidget(featureCard);
    cardLayout->addWidget(m_autoCalibrationWidget);
    cardLayout->addWidget(m_filterWidget);
    layout->addStretch();

    refreshTheme();
}