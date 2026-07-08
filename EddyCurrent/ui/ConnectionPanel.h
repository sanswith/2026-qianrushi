// ConnectionPanel.h
#ifndef CONNECTIONPANEL_H
#define CONNECTIONPANEL_H

#include <QList>
#include <QPair>
#include <QString>
#include <QWidget>

#include "ConnectionConfig.h"

class QComboBox;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;

class ConnectionPanel : public QWidget
{
    Q_OBJECT
public:
    explicit ConnectionPanel(QWidget *parent = nullptr);

    ConnectionConfig currentConfig() const;
    ConnectionType currentConnectionType() const;

    void setRunning(bool running);
    void setAvailablePorts(const QList<QPair<QString, QString>> &ports, int preferredIndex = 0);
    void setAvailableLocalIpAddresses(const QList<QPair<QString, QString>> &addresses,
                                      int preferredIndex = 0);
    void refreshTheme();

signals:
    void configChanged();
    void refreshRequested();
    void refreshLocalIpRequested();
    void startStopRequested();
    void dtrToggled(bool enabled);
    void rtsToggled(bool enabled);
    void breakToggled(bool enabled);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void populateSerialDefaults();
    void connectInternalSignals();
    void applyButtonState();
    void syncInterfaceUi();

    QComboBox *m_interfaceBox   = nullptr;
    QComboBox *m_serialBox      = nullptr;
    QComboBox *m_ipBox          = nullptr;
    QComboBox *m_baudRateBox    = nullptr;
    QComboBox *m_dataBitsBox    = nullptr;
    QComboBox *m_stopBitsBox    = nullptr;
    QComboBox *m_parityBox      = nullptr;
    QComboBox *m_flowControlBox = nullptr;
    QPushButton *m_dtrButton    = nullptr;
    QPushButton *m_rtsButton    = nullptr;
    QPushButton *m_breakButton  = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QLineEdit *m_portEdit       = nullptr;
    QLabel *m_serialLabel       = nullptr;
    QLabel *m_ipLabel           = nullptr;
    QLabel *m_portLabel         = nullptr;
    QFrame *m_commCard          = nullptr;
    QFrame *m_signalCard        = nullptr;
    bool m_running = false;
};

#endif // CONNECTIONPANEL_H
