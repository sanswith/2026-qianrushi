// ConnectionPanel.cpp
#include "ConnectionPanel.h"
#include "AppStyle.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSerialPort>
#include <QSignalBlocker>
#include <QStyle>
#include <QVBoxLayout>

namespace {
void applyConnectionPanelTheme(QWidget *root)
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
        } else if (role == QLatin1String("formLabel")) {
            label->setStyleSheet(AppStyle::formLabel());
        }
    }
}
}

ConnectionPanel::ConnectionPanel(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    populateSerialDefaults();
    connectInternalSignals();
}

void ConnectionPanel::buildUi()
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
    auto *title = new QLabel(QStringLiteral("连接配置"), headerCard);
    title->setProperty("appStyleRole", "pageTitle");
    title->setStyleSheet(AppStyle::pageTitle());
    headerLayout->addWidget(title);
    layout->addWidget(headerCard);

    auto *deviceCard = new QFrame(content);
    deviceCard->setProperty("card", true);
    deviceCard->setProperty("appStyleRole", "card");
    deviceCard->setStyleSheet(AppStyle::card());
    auto *deviceLayout = new QVBoxLayout(deviceCard);
    deviceLayout->setContentsMargins(12, 12, 12, 12);
    deviceLayout->setSpacing(12);

    auto *deviceTitle = new QLabel(QStringLiteral("设备入口"), deviceCard);
    deviceTitle->setProperty("appStyleRole", "sectionTitle");
    deviceTitle->setStyleSheet(AppStyle::sectionTitle());
    deviceLayout->addWidget(deviceTitle);

    m_interfaceBox = new QComboBox(deviceCard);
    m_serialBox    = new QComboBox(deviceCard);
    m_ipBox        = new QComboBox(deviceCard);
    m_portEdit     = new QLineEdit(deviceCard);

    m_serialBox->installEventFilter(this);
    m_ipBox->installEventFilter(this);
    m_portEdit->setStyleSheet(AppStyle::inputField());
    m_portEdit->setPlaceholderText(QStringLiteral("请输入监听端口"));
    m_portEdit->setValidator(new QIntValidator(1, 65535, m_portEdit));

    auto *deviceForm = new QFormLayout();
    deviceForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    deviceForm->setRowWrapPolicy(QFormLayout::WrapLongRows);
    deviceForm->setHorizontalSpacing(8);
    deviceForm->setVerticalSpacing(10);
    deviceForm->addRow(QStringLiteral("数据接口"), m_interfaceBox);
    deviceForm->addRow(QStringLiteral("端口号"),   m_serialBox);
    deviceForm->addRow(QStringLiteral("本机 IP"),  m_ipBox);
    deviceForm->addRow(QStringLiteral("监听端口"), m_portEdit);
    if (auto *lbl = deviceForm->labelForField(m_interfaceBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = deviceForm->labelForField(m_serialBox)) {
        m_serialLabel = qobject_cast<QLabel *>(lbl);
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = deviceForm->labelForField(m_ipBox)) {
        m_ipLabel = qobject_cast<QLabel *>(lbl);
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = deviceForm->labelForField(m_portEdit)) {
        m_portLabel = qobject_cast<QLabel *>(lbl);
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    deviceLayout->addLayout(deviceForm);

    m_commCard = new QFrame(content);
    m_commCard->setProperty("card", true);
    m_commCard->setProperty("appStyleRole", "card");
    m_commCard->setStyleSheet(AppStyle::card());
    auto *commLayout = new QVBoxLayout(m_commCard);
    commLayout->setContentsMargins(12, 12, 12, 12);
    commLayout->setSpacing(12);

    auto *commTitle = new QLabel(QStringLiteral("通信参数"), m_commCard);
    commTitle->setProperty("appStyleRole", "sectionTitle");
    commTitle->setStyleSheet(AppStyle::sectionTitle());
    commLayout->addWidget(commTitle);

    m_baudRateBox    = new QComboBox(m_commCard);
    m_dataBitsBox    = new QComboBox(m_commCard);
    m_stopBitsBox    = new QComboBox(m_commCard);
    m_parityBox      = new QComboBox(m_commCard);
    m_flowControlBox = new QComboBox(m_commCard);

    for (QComboBox *box : {m_interfaceBox, m_serialBox, m_ipBox, m_baudRateBox,
                           m_flowControlBox, m_parityBox, m_dataBitsBox, m_stopBitsBox}) {
        box->setStyleSheet(AppStyle::inputField());
        box->setMinimumWidth(0);
        box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(1);
    }

    auto *formLayout = new QFormLayout();
    formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    formLayout->setRowWrapPolicy(QFormLayout::WrapLongRows);
    formLayout->setHorizontalSpacing(8);
    formLayout->setVerticalSpacing(10);
    formLayout->addRow(QStringLiteral("波特率"),   m_baudRateBox);
    formLayout->addRow(QStringLiteral("数据流控"), m_flowControlBox);
    formLayout->addRow(QStringLiteral("校验位"),   m_parityBox);
    formLayout->addRow(QStringLiteral("数据位数"), m_dataBitsBox);
    formLayout->addRow(QStringLiteral("停止位数"), m_stopBitsBox);
    if (auto *lbl = formLayout->labelForField(m_baudRateBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = formLayout->labelForField(m_flowControlBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = formLayout->labelForField(m_parityBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = formLayout->labelForField(m_dataBitsBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    if (auto *lbl = formLayout->labelForField(m_stopBitsBox)) {
        lbl->setProperty("appStyleRole", "formLabel");
        lbl->setStyleSheet(AppStyle::formLabel());
    }
    commLayout->addLayout(formLayout);

    m_signalCard = new QFrame(content);
    m_signalCard->setProperty("card", true);
    m_signalCard->setProperty("appStyleRole", "card");
    m_signalCard->setStyleSheet(AppStyle::card());
    auto *signalCardLayout = new QVBoxLayout(m_signalCard);
    signalCardLayout->setContentsMargins(12, 12, 12, 12);
    signalCardLayout->setSpacing(10);

    auto *signalTitle = new QLabel(QStringLiteral("流控信号"), m_signalCard);
    signalTitle->setProperty("appStyleRole", "sectionTitle");
    signalTitle->setStyleSheet(AppStyle::sectionTitle());
    signalCardLayout->addWidget(signalTitle);

    auto *signalRow    = new QWidget(m_signalCard);
    auto *signalLayout = new QHBoxLayout(signalRow);
    signalLayout->setContentsMargins(0, 0, 0, 0);
    signalLayout->setSpacing(8);

    m_dtrButton   = new QPushButton(QStringLiteral("DTR"),   signalRow);
    m_rtsButton   = new QPushButton(QStringLiteral("RTS"),   signalRow);
    m_breakButton = new QPushButton(QStringLiteral("Break"), signalRow);

    for (QPushButton *btn : {m_dtrButton, m_rtsButton, m_breakButton}) {
        btn->setCheckable(true);
        btn->setStyleSheet(AppStyle::chipButton());
        btn->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        btn->setEnabled(false);
        signalLayout->addWidget(btn);
    }
    signalLayout->addStretch();
    signalCardLayout->addWidget(signalRow);

    auto *actionRow = new QHBoxLayout();
    m_toggleButton = new QPushButton(QStringLiteral("开始采集"), content);
    m_toggleButton->setCheckable(true);
    m_toggleButton->setStyleSheet(AppStyle::serialToggleButton());
    m_toggleButton->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    actionRow->addWidget(m_toggleButton);
    actionRow->addStretch();

    layout->addWidget(deviceCard);
    layout->addWidget(m_commCard);
    layout->addWidget(m_signalCard);
    layout->addLayout(actionRow);
    layout->addStretch();

    refreshTheme();
    syncInterfaceUi();
}

void ConnectionPanel::refreshTheme()
{
    applyConnectionPanelTheme(this);
    for (QComboBox *box : {m_interfaceBox, m_serialBox, m_ipBox, m_baudRateBox,
                           m_flowControlBox, m_parityBox, m_dataBitsBox, m_stopBitsBox}) {
        if (box) {
            box->setStyleSheet(AppStyle::inputField());
        }
    }
    if (m_portEdit) {
        m_portEdit->setStyleSheet(AppStyle::inputField());
    }
    for (QPushButton *btn : {m_dtrButton, m_rtsButton, m_breakButton}) {
        if (btn) {
            btn->setStyleSheet(AppStyle::chipButton());
        }
    }
    if (m_toggleButton) {
        m_toggleButton->setStyleSheet(AppStyle::serialToggleButton());
    }
    applyButtonState();
}

void ConnectionPanel::applyButtonState()
{
    if (!m_toggleButton) {
        return;
    }
    m_toggleButton->setProperty("running", m_running);
    m_toggleButton->style()->unpolish(m_toggleButton);
    m_toggleButton->style()->polish(m_toggleButton);
}

void ConnectionPanel::populateSerialDefaults()
{
    if (m_interfaceBox && m_interfaceBox->count() <= 0) {
        m_interfaceBox->addItem(QStringLiteral("串口"), static_cast<int>(ConnectionType::Serial));
        m_interfaceBox->addItem(QStringLiteral("网口"), static_cast<int>(ConnectionType::Tcp));
        m_interfaceBox->setCurrentIndex(0);
    }

    if (m_portEdit) {
        m_portEdit->setText(QStringLiteral("6000"));
    }

    m_baudRateBox->clear();
    m_baudRateBox->addItem("9600",    9600);
    m_baudRateBox->addItem("19200",   19200);
    m_baudRateBox->addItem("38400",   38400);
    m_baudRateBox->addItem("57600",   57600);
    m_baudRateBox->addItem("115200",  115200);
    m_baudRateBox->setEditable(true);
    m_baudRateBox->setInsertPolicy(QComboBox::NoInsert);
    if (QLineEdit *edit = m_baudRateBox->lineEdit()) {
        edit->setValidator(new QIntValidator(300, 4000000, edit));
        edit->setPlaceholderText(QStringLiteral("输入自定义波特率"));
    }
    m_baudRateBox->setCurrentText("115200");

    m_dataBitsBox->clear();
    m_dataBitsBox->addItem("5", static_cast<int>(SerialDataBits::Data5));
    m_dataBitsBox->addItem("6", static_cast<int>(SerialDataBits::Data6));
    m_dataBitsBox->addItem("7", static_cast<int>(SerialDataBits::Data7));
    m_dataBitsBox->addItem("8", static_cast<int>(SerialDataBits::Data8));
    m_dataBitsBox->setCurrentIndex(m_dataBitsBox->findData(static_cast<int>(SerialDataBits::Data8)));

    m_stopBitsBox->clear();
    m_stopBitsBox->addItem("1", static_cast<int>(SerialStopBits::One));
    m_stopBitsBox->addItem("1.5", static_cast<int>(SerialStopBits::OneAndHalf));
    m_stopBitsBox->addItem("2", static_cast<int>(SerialStopBits::Two));
    m_stopBitsBox->setCurrentIndex(m_stopBitsBox->findData(static_cast<int>(SerialStopBits::One)));

    m_parityBox->clear();
    m_parityBox->addItem(QStringLiteral("无"), QSerialPort::NoParity);
    m_parityBox->addItem(QStringLiteral("奇"), QSerialPort::OddParity);
    m_parityBox->addItem(QStringLiteral("偶"), QSerialPort::EvenParity);
    m_parityBox->setCurrentIndex(m_parityBox->findData(QSerialPort::NoParity));

    m_flowControlBox->clear();
    m_flowControlBox->addItem("None", static_cast<int>(SerialFlowControl::None));
    m_flowControlBox->addItem("RTS/CTS", static_cast<int>(SerialFlowControl::Hardware));
    m_flowControlBox->addItem("XON/XOFF", static_cast<int>(SerialFlowControl::Software));
    m_flowControlBox->setCurrentIndex(m_flowControlBox->findData(static_cast<int>(SerialFlowControl::None)));
}

void ConnectionPanel::connectInternalSignals()
{
    connect(m_toggleButton, &QPushButton::clicked, this, &ConnectionPanel::startStopRequested);
    connect(m_dtrButton,    &QPushButton::toggled, this, &ConnectionPanel::dtrToggled);
    connect(m_rtsButton,    &QPushButton::toggled, this, &ConnectionPanel::rtsToggled);
    connect(m_breakButton,  &QPushButton::toggled, this, &ConnectionPanel::breakToggled);
    connect(m_interfaceBox, &QComboBox::currentIndexChanged, this, [this]() {
        syncInterfaceUi();
        emit configChanged();
    });

    for (QComboBox *box : {m_serialBox, m_ipBox, m_baudRateBox, m_dataBitsBox,
                           m_stopBitsBox, m_parityBox, m_flowControlBox}) {
        connect(box, &QComboBox::currentIndexChanged, this, [this]() {
            emit configChanged();
        });
        connect(box, &QComboBox::currentTextChanged, this, [this]() {
            emit configChanged();
        });
    }

    connect(m_portEdit, &QLineEdit::textChanged, this, [this]() {
        emit configChanged();
    });
}

bool ConnectionPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        if (watched == m_serialBox) {
            if (m_serialBox && m_serialBox->isEnabled()) {
                emit refreshRequested();
            }
        } else if (watched == m_ipBox) {
            if (m_ipBox && m_ipBox->isEnabled()) {
                emit refreshLocalIpRequested();
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

ConnectionConfig ConnectionPanel::currentConfig() const
{
    ConnectionConfig cfg;
    cfg.kind = currentConnectionType();
    cfg.host = m_ipBox ? m_ipBox->currentData().toString().trimmed() : QString();
    cfg.port = m_portEdit ? static_cast<quint16>(m_portEdit->text().trimmed().toUShort()) : 6000;
    if (m_baudRateBox) {
        bool ok = false;
        qint32 baud = m_baudRateBox->currentText().trimmed().toInt(&ok);
        if (!ok || baud <= 0) baud = m_baudRateBox->currentData().toInt(&ok);
        cfg.serial.baudRate = (ok && baud > 0) ? baud : QSerialPort::Baud115200;
    }
    if (m_dataBitsBox) {
        cfg.serial.dataBits = static_cast<SerialDataBits>(m_dataBitsBox->currentData().toInt());
    }
    if (m_stopBitsBox) {
        cfg.serial.stopBits = static_cast<SerialStopBits>(m_stopBitsBox->currentData().toInt());
    }
    if (m_parityBox) {
        cfg.serial.parity = static_cast<SerialParity>(m_parityBox->currentData().toInt());
    }
    if (m_flowControlBox) {
        cfg.serial.flowControl = static_cast<SerialFlowControl>(m_flowControlBox->currentData().toInt());
    }
    cfg.endpoint = m_serialBox ? m_serialBox->currentData().toString().trimmed() : QString();
    return cfg;
}

ConnectionType ConnectionPanel::currentConnectionType() const
{
    return m_interfaceBox
               ? static_cast<ConnectionType>(m_interfaceBox->currentData().toInt())
               : ConnectionType::Serial;
}

void ConnectionPanel::setRunning(bool running)
{
    m_running = running;
    if (m_toggleButton) {
        QSignalBlocker blocker(m_toggleButton);
        m_toggleButton->setChecked(running);
        m_toggleButton->setText(running
            ? QStringLiteral("● 正在采集 / 点击停止")
            : QStringLiteral("▶ 开始采集"));
        m_toggleButton->setToolTip(running
            ? QStringLiteral("关闭当前连接并停止传输")
            : QStringLiteral("打开当前连接并开始传输"));
        applyButtonState();
        const bool tcpReady = m_ipBox && m_ipBox->count() > 0;
        m_toggleButton->setEnabled(running || (currentConnectionType() == ConnectionType::Tcp ? tcpReady
                                   : (m_serialBox && m_serialBox->count() > 0)));
    }

    if (m_serialBox)      m_serialBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_baudRateBox)    m_baudRateBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_dataBitsBox)    m_dataBitsBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_stopBitsBox)    m_stopBitsBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_parityBox)      m_parityBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_flowControlBox) m_flowControlBox->setEnabled(!running && currentConnectionType() == ConnectionType::Serial);
    if (m_ipBox)          m_ipBox->setEnabled(!running && currentConnectionType() == ConnectionType::Tcp);
    if (m_portEdit)       m_portEdit->setEnabled(!running && currentConnectionType() == ConnectionType::Tcp);
    if (m_interfaceBox)   m_interfaceBox->setEnabled(!running);

    const bool serialRunning = running && currentConnectionType() == ConnectionType::Serial;
    if (m_dtrButton) {
        m_dtrButton->setEnabled(serialRunning);
        if (!running) { QSignalBlocker b(m_dtrButton); m_dtrButton->setChecked(false); }
    }
    if (m_rtsButton) {
        m_rtsButton->setEnabled(serialRunning);
        if (!running) { QSignalBlocker b(m_rtsButton); m_rtsButton->setChecked(false); }
    }
    if (m_breakButton) {
        m_breakButton->setEnabled(serialRunning);
        if (!running) { QSignalBlocker b(m_breakButton); m_breakButton->setChecked(false); }
    }
}

void ConnectionPanel::setAvailablePorts(const QList<QPair<QString, QString>> &ports, int preferredIndex)
{
    if (!m_serialBox) return;

    QSignalBlocker blocker(m_serialBox);
    m_serialBox->clear();
    for (const auto &[portName, description] : ports) {
        const QString display = QString("%1: %2").arg(portName, description);
        m_serialBox->addItem(display, portName);
    }

    if (m_serialBox->count() > 0) {
        m_serialBox->setCurrentIndex(qBound(0, preferredIndex, m_serialBox->count() - 1));
    }

    if (m_toggleButton) {
        const bool tcpReady = m_ipBox && m_ipBox->count() > 0;
        m_toggleButton->setEnabled(currentConnectionType() == ConnectionType::Tcp ? tcpReady : m_serialBox->count() > 0);
    }
}

void ConnectionPanel::setAvailableLocalIpAddresses(const QList<QPair<QString, QString>> &addresses,
                                                   int preferredIndex)
{
    if (!m_ipBox) {
        return;
    }

    QSignalBlocker blocker(m_ipBox);
    m_ipBox->clear();
    for (const auto &[ip, display] : addresses) {
        m_ipBox->addItem(display, ip);
    }

    if (m_ipBox->count() > 0) {
        m_ipBox->setCurrentIndex(qBound(0, preferredIndex, m_ipBox->count() - 1));
    }

    if (m_toggleButton) {
        m_toggleButton->setEnabled(currentConnectionType() == ConnectionType::Tcp
                                   ? m_ipBox->count() > 0
                                   : (m_serialBox && m_serialBox->count() > 0));
    }
}

void ConnectionPanel::syncInterfaceUi()
{
    const bool isTcp = currentConnectionType() == ConnectionType::Tcp;
    if (m_serialLabel) {
        m_serialLabel->setVisible(!isTcp);
    }
    if (m_serialBox) {
        m_serialBox->setVisible(!isTcp);
    }
    if (m_ipLabel) {
        m_ipLabel->setVisible(isTcp);
    }
    if (m_ipBox) {
        m_ipBox->setVisible(isTcp);
    }
    if (m_portLabel) {
        m_portLabel->setVisible(isTcp);
    }
    if (m_portEdit) {
        m_portEdit->setVisible(isTcp);
    }
    if (m_commCard) {
        m_commCard->setVisible(!isTcp);
    }
    if (m_signalCard) {
        m_signalCard->setVisible(!isTcp);
    }
    setRunning(m_running);
}
