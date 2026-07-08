// ParameterPanel.cpp
#include "ParameterPanel.h"
#include "AppStyle.h"

#include <QCheckBox>
#include <QDoubleValidator>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>
#include <QWheelEvent>
#include <QtMath>

ParameterPanel::ParameterPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    connectInternalSignals();
}

void ParameterPanel::buildUi()
{
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet(
        "QScrollArea{background:transparent; border:none;} QWidget{background:transparent;}");
    pageLayout->addWidget(scrollArea);

    auto *content = new QWidget(scrollArea);
    content->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Minimum);
    scrollArea->setWidget(content);

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    // --- Page header ---
    auto *headerCard = new QFrame(content);
    headerCard->setStyleSheet("QFrame{background:transparent; border:none;}");
    auto *headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(0, 0, 0, 4);
    headerLayout->setSpacing(6);
    auto *title = new QLabel(QStringLiteral("参数控制"), headerCard);
    title->setProperty("styleRole", QStringLiteral("pageTitle"));
    title->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(title);
    layout->addWidget(headerCard);

    // --- Display parameters card ---
    auto *displayCard = new QFrame(content);
    displayCard->setProperty("card", true);
    displayCard->setStyleSheet(AppStyle::card());
    auto *displayLayout = new QVBoxLayout(displayCard);
    displayLayout->setContentsMargins(16, 16, 16, 16);
    displayLayout->setSpacing(12);

    auto *displayTitle = new QLabel(QStringLiteral("显示参数"), displayCard);
    displayTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
    displayTitle->setStyleSheet(AppStyle::sectionTitle());
    displayLayout->addWidget(displayTitle);

    auto *form = new QFormLayout();
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(10);

    m_xRangeEdit = new QLineEdit(displayCard);
    m_yMinEdit   = new QLineEdit(displayCard);
    m_yMaxEdit   = new QLineEdit(displayCard);

    m_xRangeEdit->setText("600");
    m_yMinEdit->setText("-100");
    m_yMaxEdit->setText("100");

    m_xRangeEdit->setValidator(new QIntValidator(1, 1000000, m_xRangeEdit));
    m_yMinEdit->setValidator(new QDoubleValidator(-100000, 100000, 2, m_yMinEdit));
    m_yMaxEdit->setValidator(new QDoubleValidator(-100000, 100000, 2, m_yMaxEdit));

    for (QLineEdit *edit : {m_xRangeEdit, m_yMinEdit, m_yMaxEdit}) {
        edit->setStyleSheet(AppStyle::inputField());
        edit->setMinimumWidth(0);
        edit->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        edit->setAlignment(Qt::AlignCenter);
        edit->installEventFilter(this);
        edit->setToolTip(QStringLiteral("鼠标悬停后可用滚轮微调数值"));
    }

    form->addRow(QStringLiteral("X轴窗口"), m_xRangeEdit);
    form->addRow(QStringLiteral("Y轴下限"), m_yMinEdit);
    form->addRow(QStringLiteral("Y轴上限"), m_yMaxEdit);
    if (auto *lbl = form->labelForField(m_xRangeEdit)) {
        lbl->setProperty("styleRole", QStringLiteral("formLabel"));
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = form->labelForField(m_yMinEdit)) {
        lbl->setProperty("styleRole", QStringLiteral("formLabel"));
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = form->labelForField(m_yMaxEdit)) {
        lbl->setProperty("styleRole", QStringLiteral("formLabel"));
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    displayLayout->addLayout(form);
    layout->addWidget(displayCard);

    // --- Channel visibility card ---
    auto *channelCard = new QFrame(content);
    channelCard->setProperty("card", true);
    channelCard->setStyleSheet(AppStyle::card());
    auto *channelLayout = new QVBoxLayout(channelCard);
    channelLayout->setContentsMargins(16, 16, 16, 16);
    channelLayout->setSpacing(12);

    auto *channelTitle = new QLabel(QStringLiteral("通道显示"), channelCard);
    channelTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
    channelTitle->setStyleSheet(AppStyle::sectionTitle());
    channelLayout->addWidget(channelTitle);

    auto *buttonRow    = new QHBoxLayout();
    auto *showAllBtn   = new QPushButton(QStringLiteral("全部显示"), channelCard);
    auto *hideAllBtn   = new QPushButton(QStringLiteral("全部隐藏"), channelCard);
    m_showAllChannelsButton = showAllBtn;
    m_hideAllChannelsButton = hideAllBtn;
    showAllBtn->setObjectName("showAllButton");
    hideAllBtn->setObjectName("hideAllButton");
    for (QPushButton *btn : {showAllBtn, hideAllBtn}) {
        btn->setStyleSheet(AppStyle::chipButton());
        btn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        buttonRow->addWidget(btn);
    }
    buttonRow->addStretch();
    channelLayout->addLayout(buttonRow);

    auto *channelScroll = new QScrollArea(channelCard);
    channelScroll->setObjectName("channelScrollArea");
    channelScroll->setWidgetResizable(true);
    channelScroll->setFrameShape(QFrame::NoFrame);
    channelScroll->setStyleSheet(
        "QScrollArea{background:transparent; border:none;} QWidget{background:transparent;}");

    m_channelListContainer = new QWidget(channelScroll);
    m_channelListLayout    = new QVBoxLayout(m_channelListContainer);
    m_channelListLayout->setContentsMargins(0, 0, 0, 0);
    m_channelListLayout->setSpacing(8);
    channelScroll->setWidget(m_channelListContainer);

    const QFontMetrics fm(font());
    const int rowHeight = qMax(28, fm.height() + 12);
    channelScroll->setMinimumHeight(rowHeight * 5 + 10);
    channelScroll->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    channelLayout->addWidget(channelScroll, 1);
    layout->addWidget(channelCard, 1);

    // --- Quick actions card ---
    auto *actionCard = new QFrame(content);
    actionCard->setProperty("card", true);
    actionCard->setStyleSheet(AppStyle::card());
    auto *actionLayout = new QVBoxLayout(actionCard);
    actionLayout->setContentsMargins(16, 16, 16, 16);
    actionLayout->setSpacing(12);

    auto *actionTitle = new QLabel(QStringLiteral("快捷操作"), actionCard);
    actionTitle->setProperty("styleRole", QStringLiteral("sectionTitle"));
    actionTitle->setStyleSheet(AppStyle::sectionTitle());
    actionLayout->addWidget(actionTitle);

    auto *buttonsRow = new QHBoxLayout();
    m_saveImageButton        = new QPushButton(QStringLiteral("导出图像"), actionCard);
    m_openExportFolderButton = new QPushButton(QStringLiteral("打开目录"), actionCard);
    for (QPushButton *btn : {m_saveImageButton, m_openExportFolderButton}) {
        btn->setStyleSheet(AppStyle::chipButton());
        btn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        buttonsRow->addWidget(btn);
    }
    buttonsRow->addStretch();
    actionLayout->addLayout(buttonsRow);
    layout->addWidget(actionCard);

    layout->addStretch();

    // Wire show/hide-all buttons
    connect(showAllBtn, &QPushButton::clicked, this, &ParameterPanel::showAllChannels);
    connect(hideAllBtn, &QPushButton::clicked, this, &ParameterPanel::hideAllChannels);

    // Show placeholder immediately
    rebuildChannelList(0, {}, {});
}

void ParameterPanel::refreshTheme()
{
    const auto cards = findChildren<QFrame *>();
    for (QFrame *frame : cards) {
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
        } else if (role == QLatin1String("formLabel")) {
            lbl->setStyleSheet(AppStyle::formLabel());
        } else if (role == QLatin1String("mutedHint")) {
            lbl->setStyleSheet(AppStyle::mutedHintText());
        }
    }

    for (QLineEdit *edit : {m_xRangeEdit, m_yMinEdit, m_yMaxEdit}) {
        if (edit) {
            edit->setStyleSheet(AppStyle::inputField());
        }
    }

    if (m_saveImageButton) {
        m_saveImageButton->setStyleSheet(AppStyle::chipButton());
    }
    if (m_openExportFolderButton) {
        m_openExportFolderButton->setStyleSheet(AppStyle::chipButton());
    }
    if (m_showAllChannelsButton) {
        m_showAllChannelsButton->setStyleSheet(AppStyle::chipButton());
    }
    if (m_hideAllChannelsButton) {
        m_hideAllChannelsButton->setStyleSheet(AppStyle::chipButton());
    }

    if (m_channelListContainer) {
        for (QWidget *w : m_channelListContainer->findChildren<QWidget *>()) {
            if (w->property("channelRow").toBool()) {
                w->setStyleSheet(QStringLiteral(
                    "QWidget{background:%1; border:none; border-radius:10px;}")
                    .arg(AppStyle::palette().surfaceBg.name(QColor::HexArgb)));
            }
        }
    }

    for (QCheckBox *cb : m_channelChecks) {
        if (!cb) {
            continue;
        }
        QColor accent = cb->property("channelAccent").value<QColor>();
        if (!accent.isValid()) {
            accent = QColor(QStringLiteral("#6b7280"));
        }
        cb->setStyleSheet(AppStyle::channelCheckBox(accent));
    }
}

void ParameterPanel::connectInternalSignals()
{
    // Debounce axis param changes with a 200 ms single-shot timer
    auto *paramTimer = new QTimer(this);
    paramTimer->setSingleShot(true);

    auto emitParams = [this]() {
        bool okX, okMin, okMax;
        const int    x   = m_xRangeEdit->text().toInt(&okX);
        const double mn  = m_yMinEdit->text().toDouble(&okMin);
        const double mx  = m_yMaxEdit->text().toDouble(&okMax);
        if (okX && okMin && okMax && x > 0 && mx > mn) {
            emit xRangeChanged(x);
            emit yRangeChanged(mn, mx);
        }
    };

    auto startTimer = [paramTimer]() { paramTimer->start(200); };
    connect(m_xRangeEdit,  &QLineEdit::textChanged, this, startTimer);
    connect(m_yMinEdit,    &QLineEdit::textChanged, this, startTimer);
    connect(m_yMaxEdit,    &QLineEdit::textChanged, this, startTimer);
    connect(paramTimer, &QTimer::timeout, this, emitParams);

    connect(m_saveImageButton,        &QPushButton::clicked, this, &ParameterPanel::saveImageRequested);
    connect(m_openExportFolderButton, &QPushButton::clicked, this, &ParameterPanel::openExportFolderRequested);
}

bool ParameterPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Wheel) {
        return QWidget::eventFilter(watched, event);
    }

    auto *edit = qobject_cast<QLineEdit *>(watched);
    if (!edit || (edit != m_xRangeEdit && edit != m_yMinEdit && edit != m_yMaxEdit)) {
        return QWidget::eventFilter(watched, event);
    }

    auto *wheelEvent = static_cast<QWheelEvent *>(event);
    const int dy = wheelEvent->angleDelta().y();
    if (dy == 0) {
        return QWidget::eventFilter(watched, event);
    }

    const int steps = qRound(static_cast<double>(dy) / 120.0);
    if (steps == 0) {
        wheelEvent->accept();
        return true;
    }

    if (edit == m_xRangeEdit) {
        bool ok = false;
        int x = m_xRangeEdit->text().toInt(&ok);
        if (!ok || x <= 0) {
            x = 600;
        }
        constexpr int kStepPerNotch = 10;
        const int nx = qBound(1, x + steps * kStepPerNotch, 1000000);
        m_xRangeEdit->setText(QString::number(nx));
        wheelEvent->accept();
        return true;
    }

    if (edit == m_yMinEdit) {
        bool okMin = false;
        bool okMax = false;
        double mn = m_yMinEdit->text().toDouble(&okMin);
        double mx = m_yMaxEdit->text().toDouble(&okMax);
        if (!okMin) {
            mn = -100.0;
        }
        if (!okMax) {
            mx = 100.0;
        }
        constexpr double kStepPerNotch = 10.0;
        double nn = qBound(-100000.0, mn + double(steps) * kStepPerNotch, 100000.0);
        if (nn >= mx) {
            nn = qMax(-100000.0, mx - 0.01);
        }
        m_yMinEdit->setText(QString::number(nn, 'f', 2));
        wheelEvent->accept();
        return true;
    }

    if (edit == m_yMaxEdit) {
        bool okMin = false;
        bool okMax = false;
        double mn = m_yMinEdit->text().toDouble(&okMin);
        double mx = m_yMaxEdit->text().toDouble(&okMax);
        if (!okMin) {
            mn = -100.0;
        }
        if (!okMax) {
            mx = 100.0;
        }
        constexpr double kStepPerNotch = 10.0;
        double nx = qBound(-100000.0, mx + double(steps) * kStepPerNotch, 100000.0);
        if (nx <= mn) {
            nx = qMin(100000.0, mn + 0.01);
        }
        m_yMaxEdit->setText(QString::number(nx, 'f', 2));
        wheelEvent->accept();
        return true;
    }

    return QWidget::eventFilter(watched, event);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

int ParameterPanel::xRange() const
{
    bool ok;
    const int v = m_xRangeEdit->text().toInt(&ok);
    return (ok && v > 0) ? v : 600;
}

double ParameterPanel::yMin() const
{
    bool ok;
    const double v = m_yMinEdit->text().toDouble(&ok);
    return ok ? v : -100.0;
}

double ParameterPanel::yMax() const
{
    bool ok;
    const double v = m_yMaxEdit->text().toDouble(&ok);
    return ok ? v : 100.0;
}

void ParameterPanel::rebuildChannelList(int count,
                                        const QList<bool>   &visibility,
                                        const QList<QColor> &colors)
{
    if (!m_channelListLayout) return;

    while (QLayoutItem *item = m_channelListLayout->takeAt(0)) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    m_channelChecks.clear();

    if (count <= 0) {
        auto *emptyLabel = new QLabel(
            QStringLiteral("等待采样数据后自动生成通道..."), m_channelListContainer);
        emptyLabel->setProperty("styleRole", QStringLiteral("mutedHint"));
        emptyLabel->setStyleSheet(AppStyle::mutedHintText());
        m_channelListLayout->addWidget(emptyLabel);
        m_channelListLayout->addStretch();
        return;
    }

    for (int i = 0; i < count; ++i) {
        auto *rowWidget = new QWidget(m_channelListContainer);
        rowWidget->setProperty("channelRow", true);
        rowWidget->setStyleSheet(QStringLiteral(
            "QWidget{background:%1; border:none; border-radius:10px;}")
            .arg(AppStyle::palette().surfaceBg.name(QColor::HexArgb)));

        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(8, 3, 8, 3);
        rowLayout->setSpacing(4);

        const QColor color = (i < colors.size()) ? colors[i] : QColor("#6b7280");
        const bool   vis   = (i < visibility.size()) ? visibility[i] : true;

        auto *check = new QCheckBox(QString("CH%1").arg(i + 1), rowWidget);
        check->setProperty("channelAccent", QVariant::fromValue(color));
        check->setStyleSheet(AppStyle::channelCheckBox(color));
        check->setChecked(vis);

        rowLayout->addWidget(check, 1);

        connect(check, &QCheckBox::toggled, this, [this, i](bool checked) {
            emit channelVisibilityToggled(i, checked);
        });

        m_channelChecks.append(check);
        m_channelListLayout->addWidget(rowWidget);
    }
    m_channelListLayout->addStretch();
}
