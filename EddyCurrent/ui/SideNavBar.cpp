// SideNavBar.cpp
#include "SideNavBar.h"
#include "AppStyle.h"

#include <QPainter>
#include <QPixmap>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

SideNavBar::SideNavBar(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void SideNavBar::buildUi()
{
    setFixedWidth(88);
    refreshTheme();

    auto *navLayout = new QVBoxLayout(this);
    navLayout->setContentsMargins(12, 14, 12, 14);
    navLayout->setSpacing(10);

    // Brand / menu-toggle button
    m_menuButton = new QToolButton(this);
    m_menuButton->setText(QStringLiteral("S"));
    m_menuButton->setFixedSize(64, 64);
    m_menuButton->setStyleSheet(AppStyle::brandButton());
    navLayout->addWidget(m_menuButton, 0, Qt::AlignHCenter);
    navLayout->addSpacing(14);

    // Acquire / Connection / Parameter / Feature-list / Data-load buttons
    m_acquireButton    = new QToolButton(this);
    m_connectionButton = new QToolButton(this);
    m_parameterButton  = new QToolButton(this);
    m_featureListButton = new QToolButton(this);
    m_dataLoadButton   = new QToolButton(this);
    m_settingsButton   = new QToolButton(this);

    m_acquireButton->setText(QStringLiteral("▶"));
    m_connectionButton->setText(QStringLiteral("◎"));
    m_parameterButton->setText(QString());
    m_featureListButton->setText(QStringLiteral("☰"));
    m_dataLoadButton->setText(QString());
    m_settingsButton->setText(QStringLiteral("⚙"));

    m_acquireButton->setToolTip(QStringLiteral("采集开关"));
    m_connectionButton->setToolTip(QStringLiteral("连接配置"));
    m_parameterButton->setToolTip(QStringLiteral("参数控制"));
    m_featureListButton->setToolTip(QStringLiteral("功能列表"));
    m_dataLoadButton->setToolTip(QStringLiteral("数据加载"));
    m_settingsButton->setToolTip(QStringLiteral("存储设置"));

    for (QToolButton *btn : {m_acquireButton, m_connectionButton,
                              m_parameterButton, m_featureListButton,
                              m_dataLoadButton}) {
        btn->setCheckable(true);
        btn->setStyleSheet(AppStyle::navButton());
        navLayout->addWidget(btn, 0, Qt::AlignHCenter);
    }

    // Per-button style overrides
    m_acquireButton->setStyleSheet(
        AppStyle::navButton() +
        QStringLiteral("QToolButton{font-size:38px; font-weight:800; text-align:center;}"));
    m_connectionButton->setStyleSheet(
        AppStyle::navButton() +
        QStringLiteral("QToolButton{font-size:40px; font-weight:800; text-align:center;}"));
    m_parameterButton->setStyleSheet(
        AppStyle::navButton() +
        QStringLiteral("QToolButton{font-size:24px; font-weight:700; text-align:center;}"));
    m_featureListButton->setStyleSheet(
        AppStyle::navButton() +
        QStringLiteral("QToolButton{font-size:28px; font-weight:700; text-align:center;}"));

    m_parameterButton->setIcon(AppStyle::parameterControlIcon(AppStyle::palette().textSecondary));
    m_parameterButton->setIconSize(QSize(28, 28));
    m_dataLoadButton->setIcon(AppStyle::dataLoadIcon(AppStyle::palette().textSecondary));
    m_dataLoadButton->setIconSize(QSize(28, 28));

    navLayout->addStretch();
    m_settingsButton->setCheckable(true);
    m_settingsButton->setStyleSheet(
        AppStyle::navButton() +
        QStringLiteral("QToolButton{font-size:28px; font-weight:700; text-align:center;}"));
    navLayout->addWidget(m_settingsButton, 0, Qt::AlignHCenter);

    // Wire button clicks to signals
    connect(m_menuButton,       &QToolButton::clicked, this, &SideNavBar::menuToggleClicked);
    connect(m_acquireButton,    &QToolButton::clicked, this, &SideNavBar::acquireClicked);
    connect(m_connectionButton, &QToolButton::clicked, this, &SideNavBar::connectionClicked);
    connect(m_parameterButton,  &QToolButton::clicked, this, &SideNavBar::parameterClicked);
    connect(m_featureListButton,&QToolButton::clicked, this, &SideNavBar::featureListClicked);
    connect(m_dataLoadButton,   &QToolButton::clicked, this, &SideNavBar::dataLoadClicked);
    connect(m_settingsButton,   &QToolButton::clicked, this, &SideNavBar::settingsClicked);
}

void SideNavBar::refreshTheme()
{
    setStyleSheet(AppStyle::navPanel());
    if (m_menuButton) {
        m_menuButton->setStyleSheet(AppStyle::brandButton());
    }
    if (m_acquireButton) {
        m_acquireButton->setStyleSheet(AppStyle::navAcquireButton(m_running));
    }
    for (QToolButton *btn : {m_connectionButton, m_parameterButton, m_featureListButton, m_dataLoadButton, m_settingsButton}) {
        if (btn) {
            btn->setStyleSheet(AppStyle::navButton());
        }
    }
    if (m_connectionButton) m_connectionButton->setStyleSheet(AppStyle::navButton() + QStringLiteral("QToolButton{font-size:40px; font-weight:800; text-align:center;}"));
    if (m_parameterButton) {
        m_parameterButton->setStyleSheet(AppStyle::navButton() + QStringLiteral("QToolButton{font-size:24px; font-weight:700; text-align:center;}"));
        m_parameterButton->setIcon(AppStyle::parameterControlIcon(AppStyle::palette().textSecondary));
    }
    if (m_featureListButton) m_featureListButton->setStyleSheet(AppStyle::navButton() + QStringLiteral("QToolButton{font-size:28px; font-weight:700; text-align:center;}"));
    if (m_dataLoadButton) {
        m_dataLoadButton->setStyleSheet(AppStyle::navButton());
        m_dataLoadButton->setIcon(AppStyle::dataLoadIcon(AppStyle::palette().textSecondary));
    }
    if (m_settingsButton) m_settingsButton->setStyleSheet(AppStyle::navButton() + QStringLiteral("QToolButton{font-size:28px; font-weight:700; text-align:center;}"));
}

void SideNavBar::setRunningState(bool running)
{
    if (!m_acquireButton) return;
    m_running = running;

    QSignalBlocker blocker(m_acquireButton);
    QFont navFont = m_acquireButton->font();
    navFont.setBold(true);
    navFont.setPixelSize(38);
    m_acquireButton->setFont(navFont);
    m_acquireButton->setChecked(running);

    if (running) {
        QPixmap stopPixmap(18, 18);
        stopPixmap.fill(Qt::transparent);
        QPainter painter(&stopPixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawRoundedRect(QRectF(1.5, 1.5, 15, 15), 1.5, 1.5);
        painter.end();

        m_acquireButton->setText(QString());
        m_acquireButton->setIcon(QIcon(stopPixmap));
        m_acquireButton->setIconSize(QSize(18, 18));
        m_acquireButton->setStyleSheet(AppStyle::navAcquireButton(true));
    } else {
        m_acquireButton->setText(QStringLiteral("▶"));
        m_acquireButton->setIcon(QIcon());
        m_acquireButton->setIconSize(QSize());
        m_acquireButton->setStyleSheet(AppStyle::navAcquireButton(false));
    }

    m_acquireButton->setToolTip(running
        ? QStringLiteral("点击后停止采集")
        : QStringLiteral("点击后开始采集"));
}

void SideNavBar::setActivePanel(int panelIndex)
{
    auto setChecked = [](QToolButton *btn, bool checked) {
        if (btn) { QSignalBlocker b(btn); btn->setChecked(checked); }
    };
    setChecked(m_connectionButton, panelIndex == 0);
    setChecked(m_parameterButton,  panelIndex == 1);
    setChecked(m_featureListButton, panelIndex == 2);
    setChecked(m_dataLoadButton,   panelIndex == 3);
    setChecked(m_settingsButton,   panelIndex == 4);
}
